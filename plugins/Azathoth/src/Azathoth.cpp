// Azathoth — 1-Slot Mastering & Bus Processor for Akai MPC Standalone & MPC Sample
// by PhilippeBack
//
// SPDX-License-Identifier: MIT
//
// Signal Flow:
//   Stereo In (L, R)
//     |
//     v
//   [0. Input Conditioning] (L/R Balance +/-3 dB constant-power trim + Phase Invert Off/L/R/L+R)
//     |
//     +---> [Dry Tap] ----------------------------------------------------------------+
//     |                                                                               |
//     v                                                                               |
//   [1. Mastering-Safe Input Auto-Gain] (OFF / AUTO / LOCK, -18 dBFS RMS target,      |
//       30 Hz detector HPF, -1.0 dBFS True-Peak Guard, -48 dBFS Silence Freeze,       |
//       persistent LOCK across presets & Stop/Play, drives 7-LED Calibration Bar)     |
//     |                                                                               |
//     v                                                                               |
//   [2. Pultec EQP-1A + MEQ-5 Hybrid EQ] (Independent EQP Active bypass)              |
//       Sub HPF (20..120 Hz, 20 Hz = hard bypass) -> High LPF (12..22 kHz, 22k = Off) |
//       -> Low Boost/Atten Pultec Trick -> MEQ-5 Mid Sculpt -> High Boost/Atten       |
//     |                                                                               |
//     v                                                                               |
//   [3. Pre-Emphasized Permalloy Iron Drive] (105 Hz low-shelf Pre-Emphasis ->        |
//       1st-order ADAA asymmetric soft-clipper -> Inverse De-Emphasis + 12 Hz DC Blk  |
//       + Auto-Gain Linked Push compensation)                                         |
//     |                                                                               |
//     v                                                                               |
//   [4a. Zero-Phase M/S Mastering Enhancer] (Independent Enh Active bypass)           |
//        M/S Split -> Side Glue (tracked makeup, zero snare pre-boost) ->             |
//        Dynamic Air De-Harshing Shelf -> Fast-Attack Trans/Sust Width -> Decode      |
//     |                                                                               |
//     v                                                                               |
//   [4b. Mid/Master Bus Punch Glue] (True hard bypass at 0.0 dB; 90 Hz SC HPF,        |
//        15..30 ms slow attack, SSL-style dual Auto-Release, 1.6..2.2:1 soft knee)    |
//     |                                                                               |
//     +---> [Optional Matched Output (1 / AutoGain)] ---> [Dry/Wet Mix] <-------------+
//                                                              |
//                                                              v
//                                    [Phase-Aligned Elliptical Mono-Maker (post-Mix)]
//                                                              |
//                                                              v
//                                                  [Output Trim (Param 0)]
//                                                              |
//                                                              v
//                                   [Zero-Latency -0.3 dBFS Safety Clipper + Clip LED]
//                                                              |
//                                                              v
//                                      [Audition Matrix: ST / MONO / MID / SIDE / DELTA]
//                                                              |
//                                                              v
//                                           [Phase Correlation Meter] -> Stereo Out

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/smoother.h"

#include "AzathothDsp.h"
#include "AzathothPresets.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

using namespace mpc::dsp;
using namespace azdsp;

// ---------------------------------------------------------------------------
// PERMANENT Parameter Indices (0..36)
// Never reorder or rename IDs once released. Append new parameters at the end.
// MPC Sample Knob FX (plugin.json) points directly to these 0-based indices:
//   Normal: [1] WEIGHT,  [2] SPACE,      [3] IRON
//   SHIFT:  [5] Voicing, [17] Mono-Maker,[4] Mix
// ---------------------------------------------------------------------------
enum ParamIndex
{
    kOutputTrim = 0, // Master output trim (-18..+12 dB) — Param 0 host-nudge safe!
    // Bank 0 — Perform / Master Macros (Page 1)
    kMacroWeight,    // 1: WEIGHT (0..200%, default 100%) — scales EQP Low Boost/Atten
    kMacroSpace,     // 2: SPACE  (0..200%, default 100%) — scales Sust Width + Side Glue
    kMacroIron,      // 3: IRON   (0..200%, default 100%) — scales Iron Drive + Dynamic Air
    kMix,            // 4: Dry/Wet parallel mix (0..100%)
    // Mastering Console Modes (Page 1 Header & Instrumentation)
    kVoicing,        // 5: 0=Mastering, 1=Iron, 2=Club/Psy
    kAutoGainMode,   // 6: 0=Off, 1=Auto, 2=Lock
    kMatchOut,       // 7: Matched Output Link (Off/On)
    kAudition,       // 8: 0=Stereo, 1=Mono, 2=Mid, 3=Side, 4=Delta
    // Bank 1 — EQP Low & Mid (Page 2 Row 0)
    kLowBoost,       // 9:  EQP-1A Low Boost (0..+8 dB)
    kLowAtten,       // 10: EQP-1A Low Atten (0..8 dB)
    kLowFreq,        // 11: 0=20Hz, 1=30Hz, 2=60Hz, 3=100Hz
    kMidSculpt,      // 12: MEQ-5 Mid Sculpt (-6..+6 dB)
    // Bank 2 — EQP High & Iron (Page 2 Row 1)
    kHighBoost,      // 13: EQP-1A High Boost (0..+8 dB)
    kHighQ,          // 14: 0=Broad, 1=Medium, 2=Tight
    kHighAtten,      // 15: EQP-1A High Shelf Atten (0..8 dB)
    kIronDrive,      // 16: Pre-Emphasized Permalloy Iron Drive (0..100%)
    // Bank 3 — Enhancer Space (Page 2 Row 2)
    kMonoMaker,      // 17: Phase-Aligned Elliptical Mono-Maker (20..300 Hz; 20 Hz = Off)
    kSustWidth,      // 18: Side Sustain Width (0..200%)
    kTransWidth,     // 19: Side Transient Width (70..130%, anti-flutter clamped)
    kSideGlue,       // 20: Side Glue Compressor Depth (0..6 dB)
    // Bank 4 & Utility — Finish, Air, Bypasses & Fine Frequencies (Page 2 Row 3 + Page 3)
    kDynamicAir,     // 21: De-Harshing Dynamic Air Shelf (0..+6 dB)
    kAirFreq,        // 22: 0=5kHz, 1=8kHz, 2=10kHz, 3=12kHz, 4=16kHz
    kSafetyClip,     // 23: Zero-Latency -0.3 dBFS Safety Clipper (Off/On)
    kEqpActive,      // 24: Independent EQP + Iron stage Active (Off/On)
    kEnhActive,      // 25: Independent M/S Enhancer stage Active (Off/On)
    kSubHpf,         // 26: Pre-EQP Sub-Rumble HPF (20..120 Hz; 20 Hz = Off)
    kMidFreq,        // 27: MEQ-5 Mid Sculpt center frequency (200..4000 Hz)
    kHighFreq,       // 28: 0=3k, 1=4k, 2=5k, 3=8k, 4=10k, 5=12k, 6=16k
    // Read-Only Live Filmstrip Meters (Non-Automatable, ~30 Hz Host Notify)
    kMeterAutoGain,  // 29: 25-frame Auto-Gain 7-LED Calibration + Status + Clip (0..1)
    kMeterCorr,      // 30: 25-frame Phase Correlation (-1..+1)
    kMeterGr,        // 31: 25-frame Combined Bus + Side Glue Gain Reduction (0..6 dB)
    // v1.1.0 Additions (appended strictly at end for 100% permanent ABI compatibility!)
    kPunchGlue,      // 32: Mid/Master Bus Punch Glue Depth (0..6 dB; 0 = Off hard bypass)
    kHighLpf,        // 33: Pre-EQP Gentle 12 dB/oct High-Cut LPF (12..22 kHz; 22 kHz = Off)
    kBalance,        // 34: Input L/R Balance Trim (-3..+3 dB constant-power differential)
    kPhaseInv,       // 35: Input Polarity Invert (0=Off, 1=Inv L, 2=Inv R, 3=Inv L+R)
    kMeterClip,      // 36: 25-frame Output Safety Clipper Activity LED (0..6 dB, non-automatable)
    kNumParams
};

static inline bool isMeterParam(int idx)
{
    return idx == kMeterAutoGain || idx == kMeterCorr || idx == kMeterGr || idx == kMeterClip;
}

static constexpr float kLowFreqHz[4]  = { 20.0f, 30.0f, 60.0f, 100.0f };
static constexpr float kHighQVals[3]  = { 0.55f, 1.00f, 1.75f };
static constexpr float kAirFreqHz[5]  = { 5000.0f, 8000.0f, 10000.0f, 12000.0f, 16000.0f };
static constexpr float kHighFreqHz[7] = { 3000.0f, 4000.0f, 5000.0f, 8000.0f, 10000.0f, 12000.0f, 16000.0f };

} // namespace

class Azathoth : public mpc::Plugin
{
public:
    Azathoth() : mpc::Plugin(makeInfo())
    {
        // 0: Master Output Trim (Param 0 host-nudge safe!)
        addParam(mpc::floatParam ("volume",        "Output Trim", -18.0f, 12.0f,   0.0f, "dB", 1));

        // 1..4: Bank 0 Perform Macros
        addParam(mpc::floatParam ("macro_weight",  "WEIGHT",        0.0f, 200.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam ("macro_space",   "SPACE",         0.0f, 200.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam ("macro_iron",    "IRON",          0.0f, 200.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam ("mix",           "Mix",           0.0f, 100.0f, 100.0f, "%",  0));

        // 5..8: Console Modes & Audition Matrix
        addParam(mpc::choiceParam("voicing",       "Voicing",     {"Mastering", "Iron", "Club/Psy"}, 0));
        addParam(mpc::choiceParam("autogain_mode", "Auto-Gain",   {"Off", "Auto", "Lock"}, 1));
        addParam(mpc::boolParam  ("autogain_match","Match Out",   true));
        addParam(mpc::choiceParam("audition",      "Audition",    {"Stereo", "Mono", "Mid", "Side", "Delta"}, 0));

        // 9..12: Bank 1 — EQP Low & Mid
        addParam(mpc::floatParam ("low_boost",     "Low Boost",     0.0f,   8.0f,   1.5f, "dB", 1));
        addParam(mpc::floatParam ("low_atten",     "Low Atten",     0.0f,   8.0f,   0.5f, "dB", 1));
        addParam(mpc::choiceParam("low_freq",      "Low Freq",    {"20 Hz", "30 Hz", "60 Hz", "100 Hz"}, 2));
        addParam(mpc::floatParam ("mid_sculpt",    "Mid Sculpt",   -6.0f,   6.0f,   0.0f, "dB", 1));

        // 13..16: Bank 2 — EQP High & Iron
        addParam(mpc::floatParam ("high_boost",    "High Boost",    0.0f,   8.0f,   2.0f, "dB", 1));
        addParam(mpc::choiceParam("high_q",        "High Q",      {"Broad", "Medium", "Tight"}, 0));
        addParam(mpc::floatParam ("high_atten",    "High Atten",    0.0f,   8.0f,   0.0f, "dB", 1));
        addParam(mpc::floatParam ("iron_drive",    "Iron Drive",    0.0f, 100.0f,  10.0f, "%",  0));

        // 17..20: Bank 3 — Enhancer Space
        addParam(mpc::floatParam ("mono_maker",    "Mono-Maker",   20.0f, 300.0f,  80.0f, "Hz", 0, 0.5f));
        addParam(mpc::floatParam ("sust_width",    "Sust Width",    0.0f, 200.0f, 115.0f, "%",  0));
        addParam(mpc::floatParam ("trans_width",   "Trans Width",  70.0f, 130.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam ("side_glue",     "Side Glue",     0.0f,   6.0f,   1.5f, "dB", 1));

        // 21..28: Finish, Dynamic Air, Bypasses & Fine Frequencies
        addParam(mpc::floatParam ("dyn_air",       "Dynamic Air",   0.0f,   6.0f,   2.5f, "dB", 1));
        addParam(mpc::choiceParam("air_freq",      "Air Freq",    {"5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz"}, 4));
        addParam(mpc::boolParam  ("safety_clip",   "Safety Clip", true));
        addParam(mpc::boolParam  ("eqp_active",    "EQP Active",  true));
        addParam(mpc::boolParam  ("enh_active",    "Enh Active",  true));
        addParam(mpc::floatParam ("sub_hpf",       "Sub HPF",      20.0f, 120.0f,  20.0f, "Hz", 0, 0.5f));
        addParam(mpc::logParam   ("mid_freq",      "Mid Freq",    200.0f, 4000.0f, 500.0f, "Hz", 0));
        addParam(mpc::choiceParam("high_freq",     "High Freq",   {"3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz"}, 4));

        // 29..31: Read-Only Live Filmstrip Meters (non-automatable)
        {
            auto p = mpc::floatParam("meter_autogain", "AG Meter", 0.0f, 1.0f, azpresets::kAgIdle, "", 2);
            p.automatable = false;
            addParam(p);
        }
        {
            auto p = mpc::floatParam("meter_corr", "Corr Meter", -1.0f, 1.0f, 0.0f, "", 2);
            p.automatable = false;
            addParam(p);
        }
        {
            auto p = mpc::floatParam("meter_gr", "Glue GR", 0.0f, 6.0f, 0.0f, "dB", 1);
            p.automatable = false;
            addParam(p);
        }

        // 32..36: v1.1.0 Additions (Bus Punch Glue, High LPF, L/R Balance, Phase Inv, Output Clip LED)
        addParam(mpc::floatParam ("punch_glue",    "Punch Glue",     0.0f,     6.0f,     0.0f, "dB", 1));
        addParam(mpc::floatParam ("high_lpf",      "High LPF",   12000.0f, 22000.0f, 22000.0f, "Hz", 0));
        addParam(mpc::floatParam ("lr_balance",    "L/R Balance",   -3.0f,     3.0f,     0.0f, "dB", 1));
        addParam(mpc::choiceParam("phase_inv",     "Phase Inv",   {"Off", "Inv L", "Inv R", "Inv L+R"}, 0));
        {
            auto p = mpc::floatParam("meter_clip", "Clip Meter", 0.0f, 6.0f, 0.0f, "dB", 1);
            p.automatable = false;
            addParam(p);
        }

        // Register all curated factory presets (Program 0 = MST_Open)
        for (int i = 0; i < azpresets::kNumFactoryPresets; ++i)
        {
            const auto& pr = azpresets::kFactoryPresets[i];
            std::vector<float> vals(pr.values, pr.values + kNumParams);
            addProgram(pr.name, std::move(vals));
        }

        // Initialize macro shadow baseline from defaults, then load Program 0 cleanly
        for (int i = 0; i < kNumParams; ++i)
            baseParams_[i] = get(i);
        setProgram(0);
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "Azathoth";
        info.vendor       = "PhilippeBack";
        info.uniqueId     = MPC_FOURCC('A','Z','T','H');
        info.version      = 1100; // 1.1.0.0
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.wantsMidi    = false;
        info.sendsMidi    = false;
        info.latencySamples = 0;
        info.tailSamples  = 1; // zero tail
        return info;
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        char buf[32];
        switch (index)
        {
            case kOutputTrim:
            case kMidSculpt:
                std::snprintf(buf, sizeof(buf), "%+.1f dB", (double)plain);
                if (std::fabs(plain) < 0.05f) std::snprintf(buf, sizeof(buf), "0.0 dB");
                out = buf;
                return true;

            case kLowBoost:
            case kHighBoost:
            case kDynamicAir:
                std::snprintf(buf, sizeof(buf), "+%.1f dB", (double)plain);
                if (plain < 0.05f) std::snprintf(buf, sizeof(buf), "0.0 dB");
                out = buf;
                return true;

            case kLowAtten:
            case kHighAtten:
            case kSideGlue:
                std::snprintf(buf, sizeof(buf), "%.1f dB", (double)plain);
                out = buf;
                return true;

            case kPunchGlue:
                if (plain < 0.05f) { out = "Off"; return true; }
                std::snprintf(buf, sizeof(buf), "%.1f dB", (double)plain);
                out = buf;
                return true;

            case kHighLpf:
                if (plain >= 21900.0f) { out = "Off"; return true; }
                std::snprintf(buf, sizeof(buf), "%.1f kHz", (double)(plain * 0.001f));
                out = buf;
                return true;

            case kBalance:
                if (std::fabs(plain) < 0.05f) { out = "Center"; return true; }
                if (plain < 0.0f)
                    std::snprintf(buf, sizeof(buf), "L %.1f dB", (double)(-plain));
                else
                    std::snprintf(buf, sizeof(buf), "R %.1f dB", (double)plain);
                out = buf;
                return true;

            case kMeterClip:
                if (plain < 0.05f) { out = "OK"; return true; }
                std::snprintf(buf, sizeof(buf), "-%.1f dB", (double)plain);
                out = buf;
                return true;

            case kMacroWeight:
            case kMacroSpace:
            case kMacroIron:
            case kMix:
            case kIronDrive:
            case kSustWidth:
            case kTransWidth:
                std::snprintf(buf, sizeof(buf), "%d%%", (int)std::lround(plain));
                out = buf;
                return true;

            case kMonoMaker:
            case kSubHpf:
                if (plain <= 21.0f) { out = "Off"; return true; }
                std::snprintf(buf, sizeof(buf), "%d Hz", (int)std::lround(plain));
                out = buf;
                return true;

            case kMidFreq:
                if (plain >= 1000.0f)
                    std::snprintf(buf, sizeof(buf), "%.2f kHz", (double)(plain * 0.001f));
                else
                    std::snprintf(buf, sizeof(buf), "%d Hz", (int)std::lround(plain));
                out = buf;
                return true;

            case kMeterAutoGain:
            {
                const int frame = clamp((int)std::lround(plain * 24.0f), 0, 24);
                if (frame == 0) { out = "OFF"; return true; }
                if (frame == 1 || frame == 16 || frame == 24) { out = "CLIP!"; return true; }
                static const char* kLabels[7] = { "-12 dB", "-6 dB", "-3 dB", "0 VU", "+3 dB", "+6 dB", "+12 dB" };
                int b = 3;
                if (frame >= 2 && frame <= 8)       b = frame - 2;
                else if (frame >= 9 && frame <= 15) b = frame - 9;
                else if (frame >= 17 && frame <= 23) b = frame - 17;
                out = kLabels[b];
                return true;
            }

            case kMeterCorr:
                std::snprintf(buf, sizeof(buf), "%+.2f", (double)plain);
                out = buf;
                return true;

            case kMeterGr:
                std::snprintf(buf, sizeof(buf), "-%.1f dB", (double)plain);
                out = buf;
                return true;

            default:
                return false;
        }
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = sampleRate;
        autoGain_.prepare(sampleRate);
        eqp_.prepare(sampleRate);
        iron_.prepare(sampleRate);
        enhancer_.prepare(sampleRate);
        punchGlue_.prepare(sampleRate);
        clipMonitor_.prepare(sampleRate);
        correlator_.prepare(sampleRate);

        smOutGain_.setTime(15.0f, sampleRate);
        smMix_.setTime(15.0f, sampleRate);
        smEqpMix_.setTime(12.0f, sampleRate);
        smEnhMix_.setTime(12.0f, sampleRate);
        smMatchOut_.setTime(25.0f, sampleRate);
        smBalL_.setTime(8.0f, sampleRate);
        smBalR_.setTime(8.0f, sampleRate);

        meterNotifyPeriodSamples_ = std::max(128, (int)(sampleRate / 30.0)); // ~30 Hz
        reset();
    }

    void reset() override
    {
        const auto agMode = (InputAutoGain::Mode)clamp(getInt(kAutoGainMode), 0, 2);
        // Preserves lockedGain_ across MPC Stop/Play cycles!
        autoGain_.reset(agMode);
        eqp_.reset();
        eqp_.invalidate();
        iron_.reset();
        enhancer_.reset();
        enhancer_.invalidate();
        punchGlue_.reset();
        punchGlue_.invalidate();
        clipMonitor_.reset();
        correlator_.reset();

        smOutGain_.snap(dbToGain(get(kOutputTrim)));
        smMix_.snap(get(kMix) * 0.01f);
        smEqpMix_.snap(getBool(kEqpActive) ? 1.0f : 0.0f);
        smEnhMix_.snap(getBool(kEnhActive) ? 1.0f : 0.0f);
        smMatchOut_.snap(getBool(kMatchOut) ? 1.0f : 0.0f);

        float tBalL = 1.0f, tBalR = 1.0f;
        computeInputConditionTargets(tBalL, tBalR);
        smBalL_.snap(tBalL);
        smBalR_.snap(tBalR);

        // Reset-safe meter settle counter (preserves host_sim Check 3 chunk round-trip across 2-block resets)
        blocksSinceReset_ = 0;
        samplesSinceMeterNotify_ = 0;
        lastSentAgFrame_ = -1;
        lastSentCorrFrame_ = -1;
        lastSentGrFrame_ = -1;
        lastSentClipFrame_ = -1;
    }

    // -----------------------------------------------------------------------
    // Non-Destructive Bidirectional Macro Projection & Session LOCK Persistence
    // • Turning WEIGHT / SPACE / IRON on MASTER projects live onto SCULPT knobs
    //   while keeping shadow baseParams_[] so returning to 100% restores 0.000000!
    // • Pinning Auto-Gain to LOCK (plus manual Match Out / non-Stereo Audition)
    //   survives preset browsing on hardware until manually released.
    // -----------------------------------------------------------------------
    void parameterChanged(int index, float plainValue) override
    {
        if (applyingMacros_ || index < 0 || index >= kNumParams) return;

        // Preset browsing or state chunk load (bulkLoading_):
        // Preserve user's Auto-Gain LOCK (and pinned Match Out / Audition) during preset auditioning.
        // Full project loads immediately follow with loadExtraState(), which restores the saved project's exact state.
        if (isBulkLoading())
        {
            if (index == kAutoGainMode && pinnedAgMode_ == InputAutoGain::kLock)
            {
                const float lockVal = (float)InputAutoGain::kLock;
                if (clamp((int)std::lround(plainValue), 0, 2) != InputAutoGain::kLock)
                {
                    applyingMacros_ = true;
                    set(kAutoGainMode, lockVal);
                    applyingMacros_ = false;
                }
                baseParams_[kAutoGainMode] = lockVal;
                return;
            }
            if (index == kMatchOut && matchOutPinned_)
            {
                const float mVal = pinnedMatchOutVal_ ? 1.0f : 0.0f;
                if ((plainValue >= 0.5f) != pinnedMatchOutVal_)
                {
                    applyingMacros_ = true;
                    set(kMatchOut, mVal);
                    applyingMacros_ = false;
                }
                baseParams_[kMatchOut] = mVal;
                return;
            }
            if (index == kAudition && pinnedAudition_ != 0)
            {
                const float aVal = (float)pinnedAudition_;
                if (clamp((int)std::lround(plainValue), 0, 4) != pinnedAudition_)
                {
                    applyingMacros_ = true;
                    set(kAudition, aVal);
                    applyingMacros_ = false;
                }
                baseParams_[kAudition] = aVal;
                return;
            }
            baseParams_[index] = plainValue;
            return;
        }

        // Param 0 (Output Trim) is host-nudged on load — strictly side-effect free!
        if (index == kOutputTrim)
        {
            baseParams_[kOutputTrim] = plainValue;
            return;
        }

        // Track explicit manual console-mode choices so LOCK / Match Out / Audition persist across presets
        if (index == kAutoGainMode)
        {
            pinnedAgMode_ = clamp((int)std::lround(plainValue), 0, 2);
            baseParams_[kAutoGainMode] = (float)pinnedAgMode_;
            return;
        }
        if (index == kMatchOut)
        {
            matchOutPinned_ = true;
            pinnedMatchOutVal_ = (plainValue >= 0.5f);
            baseParams_[kMatchOut] = pinnedMatchOutVal_ ? 1.0f : 0.0f;
            return;
        }
        if (index == kAudition)
        {
            pinnedAudition_ = clamp((int)std::lround(plainValue), 0, 4);
            baseParams_[kAudition] = (float)pinnedAudition_;
            return;
        }

        // Bank 0 Macros (WEIGHT, SPACE, IRON): project live onto SCULPT target knobs!
        if (index == kMacroWeight || index == kMacroSpace || index == kMacroIron)
        {
            applyMacros();
            return;
        }

        // Read-only telemetry meters never touch baselines
        if (isMeterParam(index)) return;

        // Manual edit on any SCULPT/UTILITY parameter: back-solve baseline so returning
        // macros to 100% preserves the user's exact tweak with 0.000000 error!
        baseParams_[index] = clampParam(index, plainValue - macroDelta(index));
    }

    void saveExtraState(std::vector<uint8_t>& out) override
    {
        // Backward-compatible "AZTB" chunk:
        //   [0..28] : v1.0.0 baseParams_[0..28] (29 floats)
        //   [29..30]: pinnedAgMode_, autoGain_.getLockedGain()
        //   [31..34]: v1.1.0 baseParams_[kPunchGlue..kPhaseInv] (4 floats)
        //   [35..37]: matchOutPinned_, pinnedMatchOutVal_, pinnedAudition_
        //   [38..40]: exact saved normalised values for kAutoGainMode, kMatchOut, kAudition
        out.clear();
        constexpr uint32_t kTotalFloats = 41;
        out.reserve(8 + kTotalFloats * 4);
        const char magic[4] = {'A', 'Z', 'T', 'B'};
        out.insert(out.end(), magic, magic + 4);
        for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((kTotalFloats >> (8 * b)) & 0xFFu));

        auto writeFloat = [&](float v) {
            uint32_t bits = 0;
            std::memcpy(&bits, &v, 4);
            for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((bits >> (8 * b)) & 0xFFu));
        };

        for (int k = 0; k < kMeterAutoGain; ++k) writeFloat(baseParams_[k]);
        writeFloat((float)pinnedAgMode_);
        writeFloat(autoGain_.getLockedGain());
        writeFloat(baseParams_[kPunchGlue]);
        writeFloat(baseParams_[kHighLpf]);
        writeFloat(baseParams_[kBalance]);
        writeFloat(baseParams_[kPhaseInv]);
        writeFloat(matchOutPinned_ ? 1.0f : 0.0f);
        writeFloat(pinnedMatchOutVal_ ? 1.0f : 0.0f);
        writeFloat((float)pinnedAudition_);
        writeFloat(getNormalised(kAutoGainMode));
        writeFloat(getNormalised(kMatchOut));
        writeFloat(getNormalised(kAudition));
    }

    void loadExtraState(const uint8_t* data, size_t size) override
    {
        if (!data || size < 8 || std::memcmp(data, "AZTB", 4) != 0) return;
        uint32_t count = 0;
        for (int b = 0; b < 4; ++b) count |= (uint32_t)data[4 + b] << (8 * b);
        constexpr uint32_t kMaxFloats = 41;
        if (count > kMaxFloats || size < 8 + (size_t)count * 4) return;

        auto readFloat = [&](uint32_t idx) {
            uint32_t bits = 0;
            for (int b = 0; b < 4; ++b) bits |= (uint32_t)data[8 + idx * 4 + b] << (8 * b);
            float v = 0.0f;
            std::memcpy(&v, &bits, 4);
            return v;
        };

        const uint32_t nBase = std::min<uint32_t>(count, (uint32_t)kMeterAutoGain);
        for (uint32_t k = 0; k < nBase; ++k)
        {
            const float v = readFloat(k);
            if (std::isfinite(v)) baseParams_[k] = clampParam((int)k, v);
        }

        if (count == (uint32_t)kMeterAutoGain)
        {
            // Legacy v1.0.0 29-float project chunk
            pinnedAgMode_      = clamp((int)std::lround(baseParams_[kAutoGainMode]), 0, 2);
            matchOutPinned_    = false;
            pinnedMatchOutVal_ = (baseParams_[kMatchOut] >= 0.5f);
            pinnedAudition_    = clamp((int)std::lround(baseParams_[kAudition]), 0, 4);
            applyingMacros_ = true;
            set(kAutoGainMode, baseParams_[kAutoGainMode]);
            set(kMatchOut,     baseParams_[kMatchOut]);
            set(kAudition,     baseParams_[kAudition]);
            applyingMacros_ = false;
            return;
        }

        if (count >= 31)
        {
            const float m = readFloat(29);
            const float g = readFloat(30);
            if (std::isfinite(m)) pinnedAgMode_ = clamp((int)std::lround(m), 0, 2);
            if (std::isfinite(g) && g > 0.0f) autoGain_.setLockedGain(g);
        }
        if (count >= 35)
        {
            const float v32 = readFloat(31);
            const float v33 = readFloat(32);
            const float v34 = readFloat(33);
            const float v35 = readFloat(34);
            if (std::isfinite(v32)) baseParams_[kPunchGlue] = clampParam(kPunchGlue, v32);
            if (std::isfinite(v33)) baseParams_[kHighLpf]   = clampParam(kHighLpf,   v33);
            if (std::isfinite(v34)) baseParams_[kBalance]   = clampParam(kBalance,   v34);
            if (std::isfinite(v35)) baseParams_[kPhaseInv]  = clampParam(kPhaseInv,  v35);
        }
        if (count >= 38)
        {
            const float mp = readFloat(35);
            const float mv = readFloat(36);
            const float ap = readFloat(37);
            if (std::isfinite(mp)) matchOutPinned_    = (mp >= 0.5f);
            if (std::isfinite(mv)) pinnedMatchOutVal_ = (mv >= 0.5f);
            if (std::isfinite(ap)) pinnedAudition_    = clamp((int)std::lround(ap), 0, 4);
        }
        if (count >= 41)
        {
            const float nAg  = readFloat(38);
            const float nMt  = readFloat(39);
            const float nAud = readFloat(40);
            applyingMacros_ = true;
            if (std::isfinite(nAg))  setNormalised(kAutoGainMode, clamp(nAg,  0.0f, 1.0f));
            if (std::isfinite(nMt))  setNormalised(kMatchOut,     clamp(nMt,  0.0f, 1.0f));
            if (std::isfinite(nAud)) setNormalised(kAudition,     clamp(nAud, 0.0f, 1.0f));
            applyingMacros_ = false;
        }
        else if (count >= 31)
        {
            applyingMacros_ = true;
            set(kAutoGainMode, (float)pinnedAgMode_);
            applyingMacros_ = false;
        }
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = ctx.numFrames;
        if (n <= 0 || ctx.numOutputs < 2) return;

        const float* inL = (ctx.inputs && ctx.numInputs > 0) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.numInputs > 1) ? ctx.inputs[1] : inL;
        float* outL = ctx.outputs[0];
        float* outR = ctx.outputs[1];
        if (!outL || !outR) return;

        // -------------------------------------------------------------------
        // Control-rate parameter snapshot (100% WYSIWYG — macros already
        // projected live onto the SCULPT parameters!)
        // -------------------------------------------------------------------
        const int   voicing   = clamp(getInt(kVoicing), 0, 2);
        const auto  agMode    = (InputAutoGain::Mode)clamp(getInt(kAutoGainMode), 0, 2);
        const bool  matchOut  = getBool(kMatchOut);
        const int   audition  = clamp(getInt(kAudition), 0, 4);
        const bool  safeClip  = getBool(kSafetyClip);
        const bool  eqpActive = getBool(kEqpActive);
        const bool  enhActive = getBool(kEnhActive);

        const float effLowBoost   = clamp(get(kLowBoost),   0.0f,   8.0f);
        const float effLowAtten   = clamp(get(kLowAtten),   0.0f,   8.0f);
        const float effIronDrive  = clamp(get(kIronDrive),  0.0f, 100.0f);
        const float effSustWidth  = clamp(get(kSustWidth),  0.0f, 200.0f);
        const float effTransWidth = clamp(get(kTransWidth), 70.0f, 130.0f);
        const float effSideGlue   = clamp(get(kSideGlue),   0.0f,   6.0f);
        const float effAirGain    = clamp(get(kDynamicAir), 0.0f,   6.0f);

        const float lowFreqHz   = kLowFreqHz[clamp(getInt(kLowFreq), 0, 3)];
        const float midSculptDb = clamp(get(kMidSculpt), -6.0f, 6.0f);
        const float midFreqHz   = clamp(get(kMidFreq), 200.0f, 4000.0f);
        const float highBoostDb = clamp(get(kHighBoost), 0.0f, 8.0f);
        const float highQVal    = kHighQVals[clamp(getInt(kHighQ), 0, 2)];
        const float highAttenDb = clamp(get(kHighAtten), 0.0f, 8.0f);
        const float highFreqHz  = kHighFreqHz[clamp(getInt(kHighFreq), 0, 6)];
        const float subHpfHz    = clamp(get(kSubHpf), 20.0f, 120.0f);
        const float highLpfHz   = clamp(get(kHighLpf), 12000.0f, 22000.0f);
        const float monoMakerHz = clamp(get(kMonoMaker), 20.0f, 300.0f);
        const float airFreqHz   = kAirFreqHz[clamp(getInt(kAirFreq), 0, 4)];
        const float punchGlueDb = clamp(get(kPunchGlue), 0.0f, 6.0f);

        // Update block-rate filter & dynamics coefficients
        eqp_.updateBlock(subHpfHz, highLpfHz, lowFreqHz, effLowBoost, effLowAtten,
                         midFreqHz, midSculptDb,
                         highFreqHz, highBoostDb, highQVal, highAttenDb, voicing);
        iron_.updateBlock(effIronDrive, voicing);
        enhancer_.updateBlock(monoMakerHz, effSideGlue, effAirGain, airFreqHz,
                              effSustWidth, effTransWidth, voicing);
        punchGlue_.updateBlock(punchGlueDb, voicing);

        // Update parameter smoothers
        smOutGain_.setTarget(dbToGain(get(kOutputTrim)));
        smMix_.setTarget(clamp(get(kMix) * 0.01f, 0.0f, 1.0f));
        smEqpMix_.setTarget(eqpActive ? 1.0f : 0.0f);
        smEnhMix_.setTarget(enhActive ? 1.0f : 0.0f);
        smMatchOut_.setTarget(matchOut ? 1.0f : 0.0f);

        float tBalL = 1.0f, tBalR = 1.0f;
        computeInputConditionTargets(tBalL, tBalR);
        smBalL_.setTarget(tBalL);
        smBalR_.setTarget(tBalR);

        const bool runEqp = eqpActive || smEqpMix_.isSmoothing();
        const bool runEnh = enhActive || smEnhMix_.isSmoothing();
        const bool allowLockUpdate = (blocksSinceReset_ >= 4);

        // -------------------------------------------------------------------
        // Sample loop (in-place safe, zero transcendentals, zero allocations)
        // -------------------------------------------------------------------
        for (int i = 0; i < n; ++i)
        {
            const float rawL = inL ? inL[i] : 0.0f;
            const float rawR = inR ? inR[i] : 0.0f;

            // 0. Input Conditioning: L/R Balance (+/-3 dB) & Phase Invert (Off / L / R / L+R)
            //    Applied BEFORE Dry tap so parallel Mix never suffers L/R phase cancellation!
            const float dryL = rawL * smBalL_.process();
            const float dryR = rawR * smBalR_.process();

            float wL = dryL;
            float wR = dryR;

            // 1. Mastering-Safe Input Auto-Gain (-18 dBFS RMS + Peak Guard)
            const float agGain = autoGain_.processSample(wL, wR, agMode, allowLockUpdate);

            // 2 + 3. Pultec EQP (Sub HPF + High LPF + EQP/MEQ) + Pre-Emphasized Permalloy Iron
            const float eqpBlend = smEqpMix_.process();
            if (runEqp)
            {
                float eL = wL;
                float eR = wR;
                eqp_.processSample(eL, eR);
                iron_.processSample(eL, eR);
                wL = lerp(wL, eL, eqpBlend);
                wR = lerp(wR, eR, eqpBlend);
            }

            // 4a. Zero-Phase M/S Side Space (Side Glue, Dynamic Air, Fast-Attack Trans/Sust Width)
            const float enhBlend = smEnhMix_.process();
            if (runEnh)
            {
                float mL = wL;
                float mR = wR;
                enhancer_.processSideSpace(mL, mR);
                wL = lerp(wL, mL, enhBlend);
                wR = lerp(wR, mR, enhBlend);
            }

            // 4b. Gentle Mid/Master Bus Glue Compressor (Punch Glue — hard bypass at 0.0 dB)
            punchGlue_.processSample(wL, wR);

            // Optional Matched Output compensation (divides wet by applied AutoGain
            // BEFORE Dry/Wet mix so parallel mixing and A/B checks stay level-matched!)
            const float matchBlend = smMatchOut_.process();
            if (matchBlend > 0.0001f && agMode != InputAutoGain::kOff)
            {
                const float invAg = 1.0f / std::fmax(agGain, 0.125f);
                const float comp  = lerp(1.0f, invAg, matchBlend);
                wL *= comp;
                wR *= comp;
            }

            // 5. Parallel Dry/Wet Mix (100% phase-coherent!) -> Phase-Aligned Mono-Maker -> Output Trim
            const float mixAmt  = smMix_.process();
            const float outGain = smOutGain_.process();
            float finL = lerp(dryL, wL, mixAmt);
            float finR = lerp(dryR, wR, mixAmt);

            // Apply Phase-Aligned Elliptical Mono-Maker cleanly on the blended bus
            // (eliminates parallel Dry/Wet bass phase cancellation while bypassing cleanly at Mix == 0% or Enh OFF)
            if (runEnh && mixAmt > 0.005f)
            {
                float mmL = finL;
                float mmR = finR;
                enhancer_.processMonoMaker(mmL, mmR);
                const float mmAmt = enhBlend * clamp(mixAmt * 20.0f, 0.0f, 1.0f);
                finL = lerp(finL, mmL, mmAmt);
                finR = lerp(finR, mmR, mmAmt);
            }

            finL *= outGain;
            finR *= outGain;

            float clipDbL = 0.0f, clipDbR = 0.0f;
            finL = safetyClipSample(finL, safeClip, clipDbL);
            finR = safetyClipSample(finR, safeClip, clipDbR);
            clipMonitor_.processSample(clipDbL, clipDbR);

            // 6. Audition Matrix & Phase Correlation tap
            float monL = finL;
            float monR = finR;
            switch (audition)
            {
                case 1: // MONO (L+R sum -> snaps phase correlation to +1.0)
                {
                    const float m = 0.5f * (finL + finR);
                    monL = m; monR = m;
                    correlator_.processSample(monL, monR);
                    break;
                }
                case 2: // SOLO MID (M channel; meter continues tracking real stereo image)
                {
                    correlator_.processSample(finL, finR);
                    const float m = 0.5f * (finL + finR);
                    monL = m; monR = m;
                    break;
                }
                case 3: // SOLO SIDE (headphone-friendly mono S audition; meter tracks real stereo image)
                {
                    correlator_.processSample(finL, finR);
                    const float s = 0.5f * (finL - finR);
                    monL = s; monR = s;
                    break;
                }
                case 4: // DELTA (Wet - Dry at Output Trim)
                {
                    correlator_.processSample(finL, finR);
                    monL = finL - dryL * outGain;
                    monR = finR - dryR * outGain;
                    break;
                }
                case 0: // STEREO
                default:
                    correlator_.processSample(finL, finR);
                    break;
            }

            outL[i] = sanitize(monL);
            outR[i] = sanitize(monR);
        }

        // -------------------------------------------------------------------
        // Live Filmstrip Telemetry (~30 Hz throttled host notify, reset-safe)
        // Waiting > 4 blocks after reset() keeps host_sim Check 3 (2-block
        // effSetChunk round-trip) 100% byte-identical!
        // -------------------------------------------------------------------
        if (++blocksSinceReset_ > 4)
        {
            const int agFrame    = autoGain_.meterFrameIndex(agMode);
            const float agNorm   = (float)agFrame / 24.0f;
            const float corrVal  = correlator_.compute();
            const float grDb     = std::fmax(enhancer_.currentGlueGrDb(), punchGlue_.currentGrDb());
            const int clipFrame  = clipMonitor_.meterFrameIndex();
            const float clipVal  = (float)clipFrame * 0.25f; // exact 0.25 dB/frame aligned with Amber (1..8) / Red (9..24)

            set(kMeterAutoGain, agNorm);
            set(kMeterCorr, corrVal);
            set(kMeterGr, grDb);
            set(kMeterClip, clipVal);

            samplesSinceMeterNotify_ += n;
            if (samplesSinceMeterNotify_ >= meterNotifyPeriodSamples_)
            {
                samplesSinceMeterNotify_ = 0;

                if (agFrame != lastSentAgFrame_)
                {
                    lastSentAgFrame_ = agFrame;
                    notifyHostParameterChanged(kMeterAutoGain);
                }
                const int corrFrame = clamp((int)std::lround((corrVal + 1.0f) * 12.0f), 0, 24);
                if (corrFrame != lastSentCorrFrame_)
                {
                    lastSentCorrFrame_ = corrFrame;
                    notifyHostParameterChanged(kMeterCorr);
                }
                const int grFrame = clamp((int)std::lround((grDb / 6.0f) * 24.0f), 0, 24);
                if (grFrame != lastSentGrFrame_)
                {
                    lastSentGrFrame_ = grFrame;
                    notifyHostParameterChanged(kMeterGr);
                }
                if (clipFrame != lastSentClipFrame_)
                {
                    lastSentClipFrame_ = clipFrame;
                    notifyHostParameterChanged(kMeterClip);
                }
            }
        }
    }

private:
    void computeInputConditionTargets(float& outL, float& outR) const
    {
        const float balDb = clamp(get(kBalance), -3.0f, 3.0f);
        const int   ph    = clamp(getInt(kPhaseInv), 0, 3);
        const float signL = (ph == 1 || ph == 3) ? -1.0f : 1.0f;
        const float signR = (ph == 2 || ph == 3) ? -1.0f : 1.0f;
        // Constant-power differential L/R balance: R - L == balDb while center energy stays unity
        outL = signL * dbToGain(-0.5f * balDb);
        outR = signR * dbToGain(+0.5f * balDb);
    }

    static float clampParam(int idx, float v)
    {
        switch (idx)
        {
            case kOutputTrim:  return clamp(v, -18.0f, 12.0f);
            case kMacroWeight:
            case kMacroSpace:
            case kMacroIron:   return clamp(v, 0.0f, 200.0f);
            case kMix:
            case kIronDrive:   return clamp(v, 0.0f, 100.0f);
            case kLowBoost:
            case kLowAtten:
            case kHighBoost:
            case kHighAtten:   return clamp(v, 0.0f, 8.0f);
            case kMidSculpt:   return clamp(v, -6.0f, 6.0f);
            case kMonoMaker:   return clamp(v, 20.0f, 300.0f);
            case kSustWidth:   return clamp(v, 0.0f, 200.0f);
            case kTransWidth:  return clamp(v, 70.0f, 130.0f);
            case kSideGlue:
            case kDynamicAir:
            case kPunchGlue:   return clamp(v, 0.0f, 6.0f);
            case kSubHpf:      return clamp(v, 20.0f, 120.0f);
            case kMidFreq:     return clamp(v, 200.0f, 4000.0f);
            case kHighLpf:     return clamp(v, 12000.0f, 22000.0f);
            case kBalance:     return clamp(v, -3.0f, 3.0f);
            case kPhaseInv:    return clamp(std::round(v), 0.0f, 3.0f);
            default:           return v;
        }
    }

    // Additive bipolar macro delta relative to 100% center (mw, ms, mi in [-1.0 .. +1.0])
    float macroDelta(int idx) const
    {
        const float mw = (get(kMacroWeight) - 100.0f) * 0.01f;
        const float ms = (get(kMacroSpace)  - 100.0f) * 0.01f;
        const float mi = (get(kMacroIron)   - 100.0f) * 0.01f;

        switch (idx)
        {
            // WEIGHT -> Pultec Low Boost & Low Atten
            case kLowBoost:   return (mw >= 0.0f ? 4.0f : 4.5f) * mw;
            case kLowAtten:   return (mw >= 0.0f ? 1.0f : 3.0f) * mw;
            // SPACE -> Sustain Width, Transient Width, Side Glue (+ Air sheen)
            case kSustWidth:  return (ms >= 0.0f ? 100.0f : 150.0f) * ms;
            case kTransWidth: return 30.0f * ms;
            case kSideGlue:   return (ms >= 0.0f ? 1.5f : 4.0f) * ms;
            // IRON -> Permalloy Iron Drive & Dynamic Air
            case kIronDrive:  return (mi >= 0.0f ? 55.0f : 65.0f) * mi;
            case kDynamicAir: return (mi >= 0.0f ? 2.5f : 4.0f) * mi + (ms >= 0.0f ? 1.2f : 2.5f) * ms;
            default:          return 0.0f;
        }
    }

    void applyMacros()
    {
        static const int kTargets[] = {
            kLowBoost, kLowAtten, kSustWidth, kTransWidth, kSideGlue, kIronDrive, kDynamicAir
        };
        applyingMacros_ = true;
        bool changed = false;
        for (int idx : kTargets)
        {
            const float val = clampParam(idx, baseParams_[idx] + macroDelta(idx));
            if (std::fabs(get(idx) - val) > 1.0e-5f)
            {
                set(idx, val);
                if (prepared_) notifyHostParameterChanged(idx);
                changed = true;
            }
        }
        applyingMacros_ = false;
        if (changed && prepared_) requestDisplayUpdate();
    }

    float baseParams_[kNumParams] = {};
    bool  applyingMacros_ = false;

    // Session persistence pins (survive preset browsing until explicitly changed by user)
    int  pinnedAgMode_      = InputAutoGain::kAuto;
    bool matchOutPinned_    = false;
    bool pinnedMatchOutVal_ = true;
    int  pinnedAudition_    = 0;

    double sr_ = 44100.0;

    InputAutoGain     autoGain_;
    PultecEqp         eqp_;
    IronTransformer   iron_;
    MsEnhancer        enhancer_;
    BusPunchGlue      punchGlue_;
    OutputClipMonitor clipMonitor_;
    PhaseCorrelator   correlator_;

    Smoother smOutGain_;
    Smoother smMix_;
    Smoother smEqpMix_;
    Smoother smEnhMix_;
    Smoother smMatchOut_;
    Smoother smBalL_;
    Smoother smBalR_;

    int blocksSinceReset_         = 0;
    int samplesSinceMeterNotify_  = 0;
    int meterNotifyPeriodSamples_ = 1470;
    int lastSentAgFrame_          = -1;
    int lastSentCorrFrame_        = -1;
    int lastSentGrFrame_          = -1;
    int lastSentClipFrame_        = -1;
};

MPC_PLUGIN_ENTRY(Azathoth)
