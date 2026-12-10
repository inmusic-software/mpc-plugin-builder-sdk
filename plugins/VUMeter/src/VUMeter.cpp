// VUMeter.cpp - Klanghelm-class standalone VU / PPM / Correlation / Crest meter
//               and monitor utility for Akai MPC standalone hardware.
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   Stereo In (L, R)
//     -> [1] Input Trim Gain (-24..+24 dB, smoothed; bypassed at 0.0 dB)
//     -> [2] Analysis Tap Matrix (Stereo / M-S / Sum L+R / Diff L-R)
//     -> [3] Optional 2nd-order Butterworth Filter (Off / Sub <120 Hz / Mid 300..3k / Air >3k)
//     -> [4] Parallel Block-Rate Metering Detectors:
//              * IEC 60268-17 2nd-order damped VU ballistics (300 ms / 150 ms)
//              * DIN 45406 / BBC / Digital Peak PPM envelopes + Peak/Clip LED latch
//              * Dynamic Density / Crest Factor (PPM dB - VU dB)
//              * 4x-decimated Phase Correlation integrator (-1 .. +1)
//     -> [5] Monitor Output Stage (Normal pass-through or Audition / Mono / Dim -20 dB)
//     -> [6] Gated Telemetry Dispatcher (blocksSinceReset_ > 4, ~30 Hz, 0.006 deadband)
//
// Hardware invariants (Akai MPC Live II / MPC OS 3.10.1+):
//   * Zero allocations, locks, logging, or I/O in process().
//   * Zero per-sample transcendental calls in inner audio loops.
//   * Parameter 0 (Trim) is host-nudge safe with no side effects.
//   * Telemetry updates gated after blocksSinceReset_ > 4 so chunk round-trip passes.
//   * Parameter 20 (Theme) is excluded from factory presets so switching programs
//     never alters the user's chosen faceplate theme.

#include "mpc_plugin.h"
#include "dsp/biquad.h"
#include "dsp/smoother.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

constexpr float kSqrt2 = 1.41421356237309504880f;
constexpr float kEpsilon = 1.0e-12f;

// Sifam AL29 / Klanghelm VUMT analog VU scale taper (sqrt power-law from -20 VU to +3 VU):
//   -20 VU -> 0.00, -10 VU -> 0.28, -5 VU -> 0.50, -3 VU -> 0.60, 0 VU -> 0.78, +3 VU -> 1.00
constexpr float kVuMinSqrt = 0.31622777f; // sqrt(10^(-20/20))
constexpr float kVuMaxSqrt = 1.18850223f; // sqrt(10^(+3/20))
constexpr float kVuInvSpan = 1.0f / (kVuMaxSqrt - kVuMinSqrt);

// 2nd-order mechanical needle model:
//   VU:      zeta = 0.8125 (~1.25% overshoot), wn = 14.27 rad/s (300 ms IEC 60268-17)
//   VU Fast: zeta = 0.8500 (~0.6% overshoot),  wn = 71.35 rad/s (60 ms snappy analog VU)
constexpr float kVuZeta = 0.8125f;
constexpr float kVuZetaFast = 0.8500f;
constexpr float kVuWnStandard = 14.27f;
constexpr float kVuWnFast = 71.35f;

inline float dbToLinear(float db)
{
    return std::pow(10.0f, db * 0.05f);
}

inline float linearToDb(float lin)
{
    return 20.0f * std::log10(lin > 1.0e-6f ? lin : 1.0e-6f);
}

inline float sanitize(float x)
{
    return std::isfinite(x) ? x : 0.0f;
}

// 2nd-order damped mechanical VU needle integrator (block-rate / sub-stepped).
struct VuBallistic
{
    float y = 0.0f; // needle linear deflection (1.0 == 0 VU)
    float v = 0.0f; // angular velocity

    void reset() { y = 0.0f; v = 0.0f; }

    void step(float targetRect, float dtSec, float wn, float zeta)
    {
        // Sub-step if block duration exceeds 2 ms so wn*h <= 0.14 even for 60 ms VU Fast.
        int subSteps = 1;
        if (dtSec > 0.002f)
            subSteps = static_cast<int>(std::ceil(dtSec / 0.002f));
        const float h = dtSec / static_cast<float>(subSteps);
        const float wn2 = wn * wn;
        const float twoZetaWn = 2.0f * zeta * wn;

        for (int s = 0; s < subSteps; ++s)
        {
            const float acc = wn2 * (targetRect - y) - twoZetaWn * v;
            v += h * acc;
            y += h * v;
            if (y < 0.0f) { y = 0.0f; if (v < 0.0f) v = 0.0f; }
        }
    }
};

// Asymmetric 1-pole PPM / Peak envelope follower (block-rate).
struct PpmEnvelope
{
    float env = 0.0f;

    void reset() { env = 0.0f; }

    void step(float blockPeak, float dtSec, float atkSec, float relSec)
    {
        if (blockPeak >= env)
        {
            if (atkSec <= 0.0001f)
                env = blockPeak;
            else
                env = blockPeak + std::exp(-dtSec / atkSec) * (env - blockPeak);
        }
        else
        {
            env = blockPeak + std::exp(-dtSec / relSec) * (env - blockPeak);
        }
        if (env < 1.0e-7f) env = 0.0f;
    }
};

} // namespace

class VUMeter : public mpc::Plugin
{
public:
    enum Params
    {
        // --- Interactive User Parameters (0..11) ---
        kTrim = 0,        // Param 0: Input/Output gain trim (-24..+24 dB) - host-nudge safe
        kRefLevel,        // 1: 0 VU reference (-24..-6 dBFS, default -18)
        kMeterMode,       // 2: VU / VU Fast / PPM DIN / PPM BBC / Peak
        kChanMode,        // 3: Stereo / M/S / Sum / Diff
        kMonFilter,       // 4: Off / Sub <120 / Mid / Air >3k
        kMonAudition,     // 5: Audition channel matrix & filter on audio output
        kPeakThresh,      // 6: Peak/Clip LED trigger threshold (-6..0 dBFS)
        kPeakHold,        // 7: Off / 1.5s / 3.0s / Inf
        kPeakReset,       // 8: Reset latched Peak/Clip LEDs
        kMonoCheck,       // 9: Quick mono sum audition on output
        kDim20,           // 10: Monitor -20 dB output pad (does not affect metering)
        kCorrEnable,      // 11: Enable/disable phase correlation detector

        // --- Read-Only Telemetry Parameters (12..19) ---
        kVuL,             // 12: Left needle position [0..1]
        kVuR,             // 13: Right needle position [0..1]
        kPeakL,           // 14: Left peak/clip LED [0..1]
        kPeakR,           // 15: Right peak/clip LED [0..1]
        kCorrVal,         // 16: Phase correlation [0..1] (0=-1, 0.5=0, 1=+1)
        kCrestVal,        // 17: Dynamic crest factor [0..1] (0..24 dB)
        kVuLDb,           // 18: Left readout (-20..+3 VU/dB)
        kVuRDb,           // 19: Right readout (-20..+3 VU/dB)

        // --- UI-Only Preference Parameter (20) - Excluded from Presets ---
        kUiTheme,         // 20: Cream / Dark / Amber / Neon

        kNumParams
    };

    VUMeter()
        : mpc::Plugin(makeInfo())
    {
        // 0..11: User controls
        addParam(mpc::floatParam("trim", "Trim", -24.0f, 24.0f, 0.0f, "dB", 1));
        addParam(mpc::intParam("ref_level", "Ref Level", -30, -6, -18, "dBFS"));
        addParam(mpc::choiceParam("meter_mode", "Meter Mode",
                                  {"VU", "VU Fast", "PPM DIN", "PPM BBC", "Peak"}, 0));
        addParam(mpc::choiceParam("chan_mode", "Chan Mode",
                                  {"Stereo", "M/S", "Sum", "Diff"}, 0));
        addParam(mpc::choiceParam("mon_filter", "Filter",
                                  {"Off", "Sub <120", "Mid", "Air >3k"}, 0));
        addParam(mpc::boolParam("mon_audition", "Audition", false));
        addParam(mpc::floatParam("peak_thresh", "Peak LED", -6.0f, 0.0f, -0.5f, "dBFS", 1));
        addParam(mpc::choiceParam("peak_hold", "Peak Hold",
                                  {"Off", "1.5s", "3.0s", "Inf"}, 1));
        addParam(mpc::boolParam("peak_reset", "Clip Rst", false));
        addParam(mpc::boolParam("mono_check", "Mono", false));
        addParam(mpc::boolParam("dim_20", "Dim -20", false));
        addParam(mpc::boolParam("corr_enable", "Corr Mtr", true));

        // 12..19: Read-only telemetry (driven by process(), gated after blocksSinceReset_ > 4)
        addParam(mpc::floatParam("vu_l", "Meter L", 0.0f, 1.0f, 0.0f, "", 3));
        addParam(mpc::floatParam("vu_r", "Meter R", 0.0f, 1.0f, 0.0f, "", 3));
        addParam(mpc::boolParam("peak_l", "Peak L", false));
        addParam(mpc::boolParam("peak_r", "Peak R", false));
        addParam(mpc::floatParam("corr_val", "Corr", 0.0f, 1.0f, 0.5f, "", 2));
        addParam(mpc::floatParam("crest_val", "Crest", 0.0f, 1.0f, 0.0f, "", 2));
        addParam(mpc::floatParam("vu_l_db", "Read L", -20.0f, 3.0f, -20.0f, "VU", 1));
        addParam(mpc::floatParam("vu_r_db", "Read R", -20.0f, 3.0f, -20.0f, "VU", 1));

        // 20: UI-only theme switcher (excluded from factory presets)
        addParam(mpc::choiceParam("ui_theme", "Theme",
                                  {"Cream", "Dark", "Amber", "Neon"}, 0));

        // Factory presets: exactly 12 values (indices 0..11) so telemetry & Theme are untouched.
        // Order: Trim, Ref, MeterMode, ChanMode, Filter, Audition, PeakLED, PeakHold, ClipRst, Mono, Dim, Corr
        addProgram("Init (-18 VU)",    { 0.0f, -18.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Modern (-14 VU)",  { 0.0f, -14.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.3f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Master (-12 VU)",  { 0.0f, -12.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.1f, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Drum Bus (DIN)",   { 0.0f, -18.0f, 2.0f, 0.0f, 0.0f, 0.0f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Mid / Side Width", { 0.0f, -18.0f, 0.0f, 1.0f, 0.0f, 0.0f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Sub Check (<120)", { 0.0f, -18.0f, 0.0f, 0.0f, 1.0f, 1.0f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("Mono Compat",      { 0.0f, -18.0f, 0.0f, 2.0f, 0.0f, 0.0f, -0.5f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f });
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "VUMeter";
        info.vendor = "PhilippeBack";
        info.uniqueId = MPC_FOURCC('P', 'Q', 'f', 'f');
        info.version = 1000;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.wantsMidi = false;
        info.sendsMidi = false;
        info.latencySamples = 0;
        info.tailSamples = 1;
        return info;
    }

    bool formatValue(int index, float plainValue, std::string& out) override
    {
        char buf[32];
        if (index == kTrim)
        {
            if (std::fabs(plainValue) < 0.05f) { out = "0.0 dB"; return true; }
            std::snprintf(buf, sizeof(buf), "%+.1f dB", (double)plainValue);
            out = buf;
            return true;
        }
        if (index == kRefLevel)
        {
            std::snprintf(buf, sizeof(buf), "%d dB", (int)std::lround(plainValue));
            out = buf;
            return true;
        }
        if (index == kCorrVal)
        {
            const float rho = plainValue * 2.0f - 1.0f;
            std::snprintf(buf, sizeof(buf), "%+.2f", (double)rho);
            out = buf;
            return true;
        }
        if (index == kCrestVal)
        {
            const float db = plainValue * 24.0f;
            std::snprintf(buf, sizeof(buf), "%.1f dB", (double)db);
            out = buf;
            return true;
        }
        if (index == kVuLDb || index == kVuRDb)
        {
            if (plainValue <= -19.95f) { out = "-20 VU"; return true; }
            std::snprintf(buf, sizeof(buf), "%+.1f VU", (double)plainValue);
            out = buf;
            return true;
        }
        return false;
    }

    void prepare(double sr, int /*maxBlockSize*/) override
    {
        sr_ = sr > 1000.0 ? sr : 44100.0;
        trimSmoother_.setTime(15.0f, sr_);
        dimSmoother_.setTime(15.0f, sr_);

        // Precompute monitor/analysis Butterworth filters once per sample rate.
        subLpf_.setCoeffs(mpc::dsp::BiquadCoeffs::lowpass(sr_, 120.0f, 0.7071f));
        midHpf_.setCoeffs(mpc::dsp::BiquadCoeffs::highpass(sr_, 300.0f, 0.7071f));
        midLpf_.setCoeffs(mpc::dsp::BiquadCoeffs::lowpass(sr_, 3000.0f, 0.7071f));
        airHpf_.setCoeffs(mpc::dsp::BiquadCoeffs::highpass(sr_, 3000.0f, 0.7071f));

        telemetryIntervalSamples_ = static_cast<int>(sr_ / 30.0);
        if (telemetryIntervalSamples_ < 256) telemetryIntervalSamples_ = 256;

        reset();
    }

    void reset() override
    {
        trimSmoother_.snap(dbToLinear(get(kTrim)));
        dimSmoother_.snap(getBool(kDim20) ? 0.1f : 1.0f);

        subLpf_.reset();
        midHpf_.reset();
        midLpf_.reset();
        airHpf_.reset();

        vuL_.reset();
        vuR_.reset();
        ppmL_.reset();
        ppmR_.reset();
        crestPpmL_.reset();
        crestPpmR_.reset();

        peakHoldTimerL_ = 0.0f;
        peakHoldTimerR_ = 0.0f;
        peakLatchedL_ = false;
        peakLatchedR_ = false;

        corrLR_ = 0.0f;
        corrLL_ = 0.0f;
        corrRR_ = 0.0f;

        lastNotifiedVuL_ = -1.0f;
        lastNotifiedVuR_ = -1.0f;
        lastNotifiedPeakL_ = -1.0f;
        lastNotifiedPeakR_ = -1.0f;
        lastNotifiedCorr_ = -1.0f;
        lastNotifiedCrest_ = -1.0f;
        lastNotifiedDbL_ = -99.0f;
        lastNotifiedDbR_ = -99.0f;

        samplesSinceTelemetry_ = 0;
        blocksSinceReset_ = 0;
        lastPeakResetState_ = getBool(kPeakReset);
        lastFilterMode_ = getInt(kMonFilter);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = ctx.numFrames;
        if (n <= 0 || ctx.outputs == nullptr || ctx.outputs[0] == nullptr || ctx.outputs[1] == nullptr)
            return;

        const float* inL = (ctx.inputs && ctx.inputs[0]) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.inputs[1]) ? ctx.inputs[1] : inL;
        float* outL = ctx.outputs[0];
        float* outR = ctx.outputs[1];

        if (inL == nullptr)
        {
            std::memset(outL, 0, sizeof(float) * static_cast<size_t>(n));
            std::memset(outR, 0, sizeof(float) * static_cast<size_t>(n));
            return;
        }

        // Read block parameters once per block.
        const float trimDb = get(kTrim);
        const float refDb = get(kRefLevel);
        const int meterMode = getInt(kMeterMode);
        const int chanMode = getInt(kChanMode);
        const int filterMode = getInt(kMonFilter);
        const bool audition = getBool(kMonAudition);
        const float peakThreshLin = dbToLinear(get(kPeakThresh));
        const int peakHoldMode = getInt(kPeakHold);
        const bool peakResetNow = getBool(kPeakReset);
        const bool monoCheck = getBool(kMonoCheck);
        const bool dim20 = getBool(kDim20);
        const bool corrEnable = getBool(kCorrEnable);

        // Reset filters cleanly if filter mode switched.
        if (filterMode != lastFilterMode_)
        {
            subLpf_.reset();
            midHpf_.reset();
            midLpf_.reset();
            airHpf_.reset();
            lastFilterMode_ = filterMode;
        }

        // Handle peak/clip LED reset toggle (triggers on any state flip or while On).
        if (peakResetNow != lastPeakResetState_ || peakResetNow)
        {
            peakHoldTimerL_ = 0.0f;
            peakHoldTimerR_ = 0.0f;
            peakLatchedL_ = false;
            peakLatchedR_ = false;
            lastPeakResetState_ = peakResetNow;
        }

        const float trimTarget = dbToLinear(trimDb);
        trimSmoother_.setTarget(trimTarget);
        dimSmoother_.setTarget(dim20 ? 0.1f : 1.0f);

        // Fast-path detection: bit-exact pass-through when all audio modifiers are idle.
        const bool trimIdle = (!trimSmoother_.isSmoothing() && std::fabs(trimDb) < 0.001f);
        const bool dimIdle = (!dimSmoother_.isSmoothing() && !dim20);
        const bool audioPassThrough = (trimIdle && dimIdle && !audition && !monoCheck);

        // Block accumulators (pure linear float math in inner loop).
        float sumSqA = 0.0f;
        float sumSqB = 0.0f;
        float maxPeakA = 0.0f;
        float maxPeakB = 0.0f;
        float blockLR = 0.0f;
        float blockLL = 0.0f;
        float blockRR = 0.0f;
        int corrSamples = 0;

        for (int i = 0; i < n; ++i)
        {
            const float rawL = sanitize(inL[i]);
            const float rawR = sanitize(inR[i]);

            const float gTrim = trimIdle ? 1.0f : trimSmoother_.process();
            const float tL = rawL * gTrim;
            const float tR = rawR * gTrim;

            // Phase correlation always measured on stereo (L, R), 4x decimated.
            if (corrEnable && ((i & 3) == 0))
            {
                blockLR += tL * tR;
                blockLL += tL * tL;
                blockRR += tR * tR;
                ++corrSamples;
            }

            // Channel matrix for analysis (and optional audition).
            float mA = tL;
            float mB = tR;
            switch (chanMode)
            {
                case 1: // M/S
                    mA = 0.5f * (tL + tR);
                    mB = 0.5f * (tL - tR);
                    break;
                case 2: // Sum (L+R)
                    mA = 0.5f * (tL + tR);
                    mB = mA;
                    break;
                case 3: // Diff (L-R)
                    mA = 0.5f * (tL - tR);
                    mB = mA;
                    break;
                default:
                    break;
            }

            // Optional 2nd-order Butterworth analysis/audition filter.
            if (filterMode == 1) // Sub <120 Hz
            {
                subLpf_.process(mA, mB);
            }
            else if (filterMode == 2) // Mid 300 Hz .. 3 kHz
            {
                midHpf_.process(mA, mB);
                midLpf_.process(mA, mB);
            }
            else if (filterMode == 3) // Air >3 kHz
            {
                airHpf_.process(mA, mB);
            }

            const float absA = std::fabs(mA);
            const float absB = std::fabs(mB);
            sumSqA += mA * mA;
            sumSqB += mB * mB;
            if (absA > maxPeakA) maxPeakA = absA;
            if (absB > maxPeakB) maxPeakB = absB;

            // Write audio output.
            if (audioPassThrough)
            {
                if (outL != inL) outL[i] = rawL;
                if (outR != inR) outR[i] = rawR;
            }
            else
            {
                float oL = audition ? mA : tL;
                float oR = audition ? mB : tR;
                if (monoCheck)
                {
                    const float mono = 0.5f * (oL + oR);
                    oL = mono;
                    oR = mono;
                }
                const float gDim = dimIdle ? 1.0f : dimSmoother_.process();
                outL[i] = oL * gDim;
                outR[i] = oR * gDim;
            }
        }

        // --- Block-Rate Ballistics & Envelope Updates ---
        const float dt = static_cast<float>(n) / static_cast<float>(sr_);
        const float invN = 1.0f / static_cast<float>(n);

        // AES17 calibration: 1 kHz sine at peak = 10^(refDb/20) has RMS = peak / sqrt(2).
        // Multiplying block RMS by sqrt(2) * 10^(-refDb/20) yields 1.0000 (= 0.00 VU)
        // while tracking drums and complex music energy accurately.
        const float calGain = kSqrt2 * dbToLinear(-refDb);
        const float rmsA = std::sqrt(sumSqA * invN) * calGain;
        const float rmsB = std::sqrt(sumSqB * invN) * calGain;

        // Always advance VU ballistics (used for VU mode and Crest Factor).
        const float wn = (meterMode == 1) ? kVuWnFast : kVuWnStandard;
        const float zeta = (meterMode == 1) ? kVuZetaFast : kVuZeta;
        vuL_.step(rmsA, dt, wn, zeta);
        vuR_.step(rmsB, dt, wn, zeta);

        // Advance PPM envelope according to selected mode.
        float ppmAtk = 0.005f;
        float ppmRel = 1.500f;
        if (meterMode == 3) { ppmAtk = 0.010f; ppmRel = 2.800f; } // BBC
        else if (meterMode == 4) { ppmAtk = 0.0f; ppmRel = 0.600f; } // Digital Peak
        ppmL_.step(maxPeakA, dt, ppmAtk, ppmRel);
        ppmR_.step(maxPeakB, dt, ppmAtk, ppmRel);

        // Crest factor always compares fast peak against VU.
        crestPpmL_.step(maxPeakA, dt, 0.0017f, 0.600f);
        crestPpmR_.step(maxPeakB, dt, 0.0017f, 0.600f);

        // Peak/Clip LED latch timers.
        const float holdDur = (peakHoldMode == 0) ? 0.0f :
                              (peakHoldMode == 1) ? 1.5f :
                              (peakHoldMode == 2) ? 3.0f : 1.0e9f;

        auto updatePeakLed = [&](float peakLin, float& timer, bool& latched) {
            if (peakLin >= peakThreshLin)
            {
                latched = true;
                timer = holdDur;
            }
            else if (latched)
            {
                if (peakHoldMode == 0)
                {
                    latched = false;
                }
                else if (peakHoldMode < 3)
                {
                    timer -= dt;
                    if (timer <= 0.0f) { timer = 0.0f; latched = false; }
                }
            }
        };
        updatePeakLed(maxPeakA, peakHoldTimerL_, peakLatchedL_);
        updatePeakLed(maxPeakB, peakHoldTimerR_, peakLatchedR_);

        // Phase correlation leaky integrator (tau = 250 ms).
        if (corrEnable && corrSamples > 0)
        {
            const float invC = 1.0f / static_cast<float>(corrSamples);
            const float alphaC = 1.0f - std::exp(-dt / 0.250f);
            corrLR_ += alphaC * (blockLR * invC - corrLR_);
            corrLL_ += alphaC * (blockLL * invC - corrLL_);
            corrRR_ += alphaC * (blockRR * invC - corrRR_);
        }

        // --- Gated Telemetry Dispatch (~30 Hz, deadbanded, blocksSinceReset_ > 4) ---
        ++blocksSinceReset_;
        samplesSinceTelemetry_ += n;

        if (blocksSinceReset_ > 4 && samplesSinceTelemetry_ >= telemetryIntervalSamples_)
        {
            samplesSinceTelemetry_ = 0;

            float normL = 0.0f;
            float normR = 0.0f;
            float dispDbL = -20.0f;
            float dispDbR = -20.0f;

            if (meterMode <= 1) // VU / VU Fast: Sifam AL29 sqrt power-law arc (-20..+3 VU)
            {
                normL = mpc::clamp((std::sqrt(vuL_.y) - kVuMinSqrt) * kVuInvSpan, 0.0f, 1.0f);
                normR = mpc::clamp((std::sqrt(vuR_.y) - kVuMinSqrt) * kVuInvSpan, 0.0f, 1.0f);
                dispDbL = mpc::clamp(linearToDb(vuL_.y), -20.0f, 3.0f);
                dispDbR = mpc::clamp(linearToDb(vuR_.y), -20.0f, 3.0f);
            }
            else // PPM DIN / PPM BBC / Digital Peak: mapped relative to Ref Level (-20..+3 VU)
            {
                const float refLin = dbToLinear(refDb);
                const float relL = ppmL_.env / (refLin + kEpsilon);
                const float relR = ppmR_.env / (refLin + kEpsilon);
                normL = mpc::clamp((std::sqrt(relL) - kVuMinSqrt) * kVuInvSpan, 0.0f, 1.0f);
                normR = mpc::clamp((std::sqrt(relR) - kVuMinSqrt) * kVuInvSpan, 0.0f, 1.0f);
                dispDbL = mpc::clamp(linearToDb(relL), -20.0f, 3.0f);
                dispDbR = mpc::clamp(linearToDb(relR), -20.0f, 3.0f);
            }

            // Phase correlation [-1..+1] -> [0..1]
            float corrNorm = 0.5f;
            if (corrEnable && (corrLL_ + corrRR_ > 1.0e-9f))
            {
                const float denom = std::sqrt(corrLL_ * corrRR_) + kEpsilon;
                const float rho = mpc::clamp(corrLR_ / denom, -1.0f, 1.0f);
                corrNorm = 0.5f * (rho + 1.0f);
            }

            // Dynamic Crest Factor = Peak(dBFS) - VU(dBFS) mapped [0..24 dB] -> [0..1]
            float crestNorm = 0.0f;
            const float peakMax = (crestPpmL_.env > crestPpmR_.env) ? crestPpmL_.env : crestPpmR_.env;
            const float vuMax = (vuL_.y > vuR_.y) ? vuL_.y : vuR_.y;
            if (peakMax > 1.0e-5f && vuMax > 1.0e-5f)
            {
                const float peakDb = linearToDb(peakMax);
                const float vuAbsDb = linearToDb(vuMax) + refDb;
                const float crestDb = mpc::clamp(peakDb - vuAbsDb, 0.0f, 24.0f);
                crestNorm = crestDb / 24.0f;
            }

            notifyIfChanged(kVuL, normL, lastNotifiedVuL_, 0.004f);
            notifyIfChanged(kVuR, normR, lastNotifiedVuR_, 0.004f);
            notifyIfChanged(kPeakL, peakLatchedL_ ? 1.0f : 0.0f, lastNotifiedPeakL_, 0.5f);
            notifyIfChanged(kPeakR, peakLatchedR_ ? 1.0f : 0.0f, lastNotifiedPeakR_, 0.5f);
            notifyIfChanged(kCorrVal, corrNorm, lastNotifiedCorr_, 0.01f);
            notifyIfChanged(kCrestVal, crestNorm, lastNotifiedCrest_, 0.01f);
            notifyPlainIfChanged(kVuLDb, dispDbL, lastNotifiedDbL_, 0.15f);
            notifyPlainIfChanged(kVuRDb, dispDbR, lastNotifiedDbR_, 0.15f);
        }
    }

private:
    void notifyIfChanged(int paramIndex, float normVal, float& lastVal, float deadband)
    {
        if (lastVal < 0.0f || std::fabs(normVal - lastVal) >= deadband)
        {
            lastVal = normVal;
            setNormalised(paramIndex, normVal);
            notifyHostParameterChanged(paramIndex);
        }
    }

    void notifyPlainIfChanged(int paramIndex, float plainVal, float& lastVal, float deadband)
    {
        if (lastVal < -50.0f || std::fabs(plainVal - lastVal) >= deadband)
        {
            lastVal = plainVal;
            set(paramIndex, plainVal);
            notifyHostParameterChanged(paramIndex);
        }
    }

    double sr_ = 44100.0;
    mpc::dsp::Smoother trimSmoother_;
    mpc::dsp::Smoother dimSmoother_;

    mpc::dsp::StereoBiquad subLpf_;
    mpc::dsp::StereoBiquad midHpf_;
    mpc::dsp::StereoBiquad midLpf_;
    mpc::dsp::StereoBiquad airHpf_;

    VuBallistic vuL_, vuR_;
    PpmEnvelope ppmL_, ppmR_;
    PpmEnvelope crestPpmL_, crestPpmR_;

    float peakHoldTimerL_ = 0.0f;
    float peakHoldTimerR_ = 0.0f;
    bool peakLatchedL_ = false;
    bool peakLatchedR_ = false;

    float corrLR_ = 0.0f;
    float corrLL_ = 0.0f;
    float corrRR_ = 0.0f;

    float lastNotifiedVuL_ = -1.0f;
    float lastNotifiedVuR_ = -1.0f;
    float lastNotifiedPeakL_ = -1.0f;
    float lastNotifiedPeakR_ = -1.0f;
    float lastNotifiedCorr_ = -1.0f;
    float lastNotifiedCrest_ = -1.0f;
    float lastNotifiedDbL_ = -99.0f;
    float lastNotifiedDbR_ = -99.0f;

    int telemetryIntervalSamples_ = 1470;
    int samplesSinceTelemetry_ = 0;
    int blocksSinceReset_ = 0;
    bool lastPeakResetState_ = false;
    int lastFilterMode_ = 0;
};

MPC_PLUGIN_ENTRY(VUMeter)
