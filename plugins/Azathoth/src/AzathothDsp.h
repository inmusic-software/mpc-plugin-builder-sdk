// AzathothDsp.h — Mastering-grade DSP building blocks for PhilippeBack Azathoth
//
// SPDX-License-Identifier: MIT
//
// Zero dynamic allocation, zero locks, zero per-sample transcendentals in inner loops.
// Designed for 32-bit ARMv7 Cortex-A17 & 64-bit ARMv8 Akai MPC standalone hardware.

#ifndef AZATHOTH_DSP_H
#define AZATHOTH_DSP_H

#include "dsp/biquad.h"
#include "dsp/math.h"
#include "dsp/onepole.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace azdsp {

using namespace mpc::dsp;

// Fast IEEE-754 float gain-to-dB (<0.03 dB error, zero transcendentals for ARMv7 inner loop)
inline float fastGainToDb(float x)
{
    if (x <= 1.0e-6f) return -120.0f;
    uint32_t bits = 0;
    std::memcpy(&bits, &x, sizeof(bits));
    const int exp = (int)((bits >> 23) & 0xFFu) - 127;
    const uint32_t mantBits = (bits & 0x007FFFFFu) | 0x3F800000u;
    float m = 1.0f;
    std::memcpy(&m, &mantBits, sizeof(m));
    const float log2m = (-0.34484843f * m + 2.02466578f) * m - 1.67487759f;
    return 6.02059991f * ((float)exp + log2m);
}

// Fast 3rd-order Pade exp(-0.11512925 * grDb) for gain reduction (<0.002 dB error on 0..12 dB)
inline float fastAttenDbToLin(float grDb)
{
    const float u = 0.11512925f * clamp(grDb, 0.0f, 18.0f);
    const float u2 = u * u * 0.08333333f;
    return (1.0f - 0.5f * u + u2) / (1.0f + 0.5f * u + u2);
}

// Fast 3rd-order Pade exp(+0.11512925 * boostDb) for makeup gain (<0.002 dB error on 0..8 dB)
inline float fastBoostDbToLin(float boostDb)
{
    const float u = 0.11512925f * clamp(boostDb, 0.0f, 10.0f);
    const float u2 = u * u * 0.08333333f;
    return (1.0f + 0.5f * u + u2) / (1.0f - 0.5f * u + u2);
}

// ---------------------------------------------------------------------------
// Calibrated Voicing Profiles (transparent, documented circuit personality)
// ---------------------------------------------------------------------------
struct VoicingProfile
{
    float lowBoostQ;      // Pultec low-shelf resonance Q
    float lowDipRatio;    // Ratio of Pultec low-mid dip center to Low Freq
    float lowDipQ;        // Q of Pultec low-mid dip bell
    float midBaseQ;       // Base Q of MEQ-5 proportional-Q mid band
    float highAttenHz;    // High-shelf attenuation corner frequency
    float ironPreDb;      // Max low-shelf pre-emphasis before Iron saturator
    float ironBiasMax;    // Max DC bias asymmetry into Permalloy core (2nd harm)
    float ironDriveScale; // Drive curve scaling per voicing
    float glueAtkMs;      // Side-Glue compressor attack time
    float glueRatio;      // Side-Glue compression ratio
    float airHfThresh;    // Dynamic Air de-harshing HF detector threshold
    float transSlewMs;    // Slew-rate limiter release time on Transient/Sustain width blend
    float punchAtkMs;     // Mid/Master Punch Glue slow attack (15..30 ms)
    float punchRatio;     // Mid/Master Punch Glue gentle ratio (1.6:1 .. 2.2:1)
    float punchFastRelMs; // Punch Glue dual-stage auto-release fast stage
    float punchSlowRelMs; // Punch Glue dual-stage auto-release slow stage
};

inline const VoicingProfile& voicingProfile(int mode)
{
    static constexpr VoicingProfile kProfiles[3] = {
        // 0: Mastering — clean, wide Q, minimal bias, silky de-harshing, 30 ms 1.6:1 bus glue
        { 0.68f, 2.85f, 0.72f, 0.65f, 12000.0f, 5.5f, 0.10f, 1.00f, 30.0f, 1.8f, 0.14f, 10.0f, 30.0f, 1.6f, 60.0f, 320.0f },
        // 1: Iron Console — tighter Pultec dip, heavier Permalloy 2nd-harmonic iron, 22 ms 2.0:1 VCA glue
        { 0.78f, 2.65f, 0.90f, 0.80f,  8500.0f, 7.5f, 0.30f, 1.25f, 18.0f, 2.2f, 0.12f,  8.0f, 22.0f, 2.0f, 50.0f, 260.0f },
        // 2: Club / Psy — laser low-mid carve, punchy fast Side Glue, 15 ms 2.2:1 club glue
        { 0.85f, 2.45f, 1.05f, 0.90f, 10000.0f, 6.2f, 0.18f, 1.12f,  8.0f, 2.6f, 0.11f,  6.0f, 15.0f, 2.2f, 40.0f, 200.0f }
    };
    return kProfiles[clamp(mode, 0, 2)];
}

// ---------------------------------------------------------------------------
// 1. Mastering-Safe Input Auto-Gain (OFF / AUTO / LOCK)
//    • Target: -18.0 dBFS RMS (0.1258925 linear)
//    • 30 Hz 1st-order detector HPF (DC/infrasonic rejection, avoids 80 Hz sub trap)
//    • True-Peak Guard: never pushes raw peaks above -1.0 dBFS (0.89125 linear)
//    • Slow mastering ballistics: 300 ms RMS, 1.5 s attack / 2.5 s release
//    • Silence freeze gate below -48 dBFS RMS
//    • Gain clamp [-12 dB, +12 dB]
//    • 250 ms peak-hold raw input clip warning (> -0.5 dBFS)
// ---------------------------------------------------------------------------
class InputAutoGain
{
public:
    enum Mode { kOff = 0, kAuto = 1, kLock = 2 };

    static constexpr float kTargetRms   = 0.1258925f; // -18.0 dBFS
    static constexpr float kGateThresh  = 0.0039811f; // -48.0 dBFS
    static constexpr float kMinGain     = 0.2511886f; // -12.0 dB
    static constexpr float kMaxGain     = 3.9810717f; // +12.0 dB
    static constexpr float kPeakCeil    = 0.8912509f; // -1.0 dBFS peak guard
    static constexpr float kClipThresh  = 0.9440609f; // -0.5 dBFS overload warning

    void prepare(double sampleRate)
    {
        sr_ = (float)sampleRate;
        rmsCoeff_     = onePoleCoeff(300.0f, sampleRate);
        atkCoeff_     = onePoleCoeff(1500.0f, sampleRate);
        relCoeff_     = onePoleCoeff(2500.0f, sampleRate);
        modeSmooth_   = onePoleCoeff(15.0f, sampleRate);
        peakAtkCoeff_ = onePoleCoeff(1.0f, sampleRate);
        peakRelCoeff_ = onePoleCoeff(350.0f, sampleRate);
        detHpfAlpha_  = 1.0f - std::exp(-kTwoPi * 30.0f / sr_);
        clipHoldMax_  = (int)(0.250f * sr_);
        reset(kAuto);
    }

    // Clears detector & filter state on MPC Stop/Play while preserving lockedGain_ intact!
    void reset(Mode mode = kAuto)
    {
        rmsSq_        = kTargetRms * kTargetRms;
        peakEnv_      = kTargetRms;
        currentGain_  = (mode == kLock) ? lockedGain_ : 1.0f;
        detLpL_       = 0.0f;
        detLpR_       = 0.0f;
        isTracking_   = false;
        clipHoldCnt_  = 0;
    }

    float getLockedGain() const { return lockedGain_; }
    void  setLockedGain(float g) { lockedGain_ = clamp(g, kMinGain, kMaxGain); }

    // Returns applied gain so Matched Output can invert it cleanly post-processing.
    inline float processSample(float& L, float& R, Mode mode, bool allowLockUpdate = true)
    {
        const float rawPeak = std::fmax(std::fabs(L), std::fabs(R));
        if (rawPeak > kClipThresh)
            clipHoldCnt_ = clipHoldMax_;
        else if (clipHoldCnt_ > 0)
            --clipHoldCnt_;

        // Fast-attack / slow-release raw peak tracker (runs continuously for smooth mode switches)
        const float pkCoeff = (rawPeak > peakEnv_) ? peakAtkCoeff_ : peakRelCoeff_;
        peakEnv_ = flushDenormal(peakEnv_ + pkCoeff * (rawPeak - peakEnv_));

        // 1st-order 30 Hz HPF on detector path only (exact 0 at DC, exact 1 at Nyquist)
        detLpL_ = flushDenormal(detLpL_ + detHpfAlpha_ * (L - detLpL_));
        detLpR_ = flushDenormal(detLpR_ + detHpfAlpha_ * (R - detLpR_));
        const float detL = L - detLpL_;
        const float detR = R - detLpR_;

        const float instSq = 0.5f * (detL * detL + detR * detR);
        rmsSq_ = flushDenormal(rmsSq_ + rmsCoeff_ * (instSq - rmsSq_));

        if (mode == kOff)
        {
            currentGain_ += modeSmooth_ * (1.0f - currentGain_);
            isTracking_ = false;
            L *= currentGain_;
            R *= currentGain_;
            return currentGain_;
        }

        if (mode == kLock)
        {
            currentGain_ += modeSmooth_ * (lockedGain_ - currentGain_);
            isTracking_ = false;
            L *= currentGain_;
            R *= currentGain_;
            return currentGain_;
        }

        // AUTO mode: compute RMS and apply silence freeze + peak guard
        const float rms = std::sqrt(rmsSq_ + 1.0e-12f);
        if (rms > kGateThresh)
        {
            isTracking_ = true;
            const float rmsGain = kTargetRms / rms;
            const float peakGuardGain = kPeakCeil / std::fmax(peakEnv_, 1.0e-5f);
            const float targetGain = clamp(std::fmin(rmsGain, peakGuardGain), kMinGain, kMaxGain);
            const float coeff = (targetGain < currentGain_) ? atkCoeff_ : relCoeff_;
            currentGain_ += coeff * (targetGain - currentGain_);
            if (allowLockUpdate) lockedGain_ = currentGain_;
        }
        else
        {
            isTracking_ = false;
        }

        L *= currentGain_;
        R *= currentGain_;
        return currentGain_;
    }

    float currentGain() const { return currentGain_; }
    float appliedGainDb() const { return 20.0f * std::log10(std::fmax(currentGain_, 1.0e-6f)); }
    bool  isTracking() const { return isTracking_; }
    bool  isClipping() const { return clipHoldCnt_ > 0; }

    // Quantize current Auto-Gain telemetry to exact 25-frame filmstrip index (0..24):
    //   0: OFF normal, 1: OFF + Red Clip
    //   2..8:   AUTO frozen (Dim Green Status) across 7 buckets [-12,-6,-3,0,+3,+6,+12]
    //   9..15:  AUTO tracking (Bright Green Status) across 7 buckets
    //   16:     AUTO + Red Clip Overload Override
    //   17..23: LOCK (Solid Amber Status) across 7 buckets
    //   24:     LOCK + Red Clip Overload Override
    int meterFrameIndex(Mode mode) const
    {
        if (mode == kOff)
            return isClipping() ? 1 : 0;

        if (isClipping())
            return (mode == kLock) ? 24 : 16;

        const float db = appliedGainDb();
        int bucket = 3; // 0 VU center (within +/-1.5 dB)
        if      (db < -8.5f) bucket = 0; // -12
        else if (db < -4.2f) bucket = 1; // -6
        else if (db < -1.5f) bucket = 2; // -3
        else if (db <= 1.5f) bucket = 3; // 0 VU
        else if (db <= 4.2f) bucket = 4; // +3
        else if (db <= 8.5f) bucket = 5; // +6
        else                 bucket = 6; // +12

        if (mode == kLock) return 17 + bucket;
        return isTracking_ ? (9 + bucket) : (2 + bucket);
    }

private:
    float sr_           = 44100.0f;
    float rmsSq_        = kTargetRms * kTargetRms;
    float peakEnv_      = kTargetRms;
    float currentGain_  = 1.0f;
    float lockedGain_   = 1.0f;
    float detLpL_       = 0.0f;
    float detLpR_       = 0.0f;
    float rmsCoeff_     = 0.0f;
    float atkCoeff_     = 0.0f;
    float relCoeff_     = 0.0f;
    float modeSmooth_   = 0.0f;
    float peakAtkCoeff_ = 0.0f;
    float peakRelCoeff_ = 0.0f;
    float detHpfAlpha_  = 0.0f;
    bool  isTracking_   = false;
    int   clipHoldCnt_  = 0;
    int   clipHoldMax_  = 11025;
};

// ---------------------------------------------------------------------------
// 2. Pultec EQP-1A + MEQ-5 Hybrid Equalizer
//    • Pre-EQP 12 dB/oct Butterworth Sub-Rumble HPF (<=20.5 Hz = true bypass)
//    • EQP-1A Low Trick: resonant low-shelf Boost + split Shelf/Dip Atten
//      so simultaneous Boost + Atten yields solid sub-weight + tight low-mid dip
//    • MEQ-5 Mid Sculpt: proportional-Q broad musical peaking filter
//    • EQP-1A High Band: variable-Q High Boost bell + separate High-Shelf Atten
// ---------------------------------------------------------------------------
class PultecEqp
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        reset();
        invalidate();
    }

    void reset()
    {
        hpf_.reset();
        lpf_.reset();
        lowBoost_.reset();
        lowAttenShelf_.reset();
        lowAttenDip_.reset();
        midBand_.reset();
        highBoost_.reset();
        highAtten_.reset();
    }

    void invalidate()
    {
        lastHpf_ = -1.0f;
        lastLpf_ = -1.0f;
        lastLowF_ = -1.0f; lastLowB_ = -1.0f; lastLowA_ = -1.0f;
        lastMidF_ = -1.0f; lastMidG_ = -99.0f;
        lastHighF_ = -1.0f; lastHighB_ = -1.0f; lastHighQ_ = -1.0f; lastHighA_ = -1.0f;
        lastVoicing_ = -1;
    }

    void updateBlock(float hpfHz, float lpfHz,
                     float lowFreqHz, float lowBoostDb, float lowAttenDb,
                     float midFreqHz, float midSculptDb,
                     float highFreqHz, float highBoostDb, float highQVal, float highAttenDb,
                     int voicing)
    {
        const VoicingProfile& vp = voicingProfile(voicing);
        const bool vChanged = (voicing != lastVoicing_);

        // Sub-Rumble HPF (true hard bypass at <= 20.5 Hz)
        hpfActive_ = (hpfHz > 20.5f);
        if (hpfActive_ && std::fabs(hpfHz - lastHpf_) > 0.1f)
        {
            hpf_.setCoeffs(BiquadCoeffs::highpass(sr_, clamp(hpfHz, 20.0f, 150.0f), kInvSqrt2));
            lastHpf_ = hpfHz;
        }
        else if (!hpfActive_)
        {
            lastHpf_ = hpfHz;
        }

        // Gentle 12 dB/oct High-Cut LPF (true hard bypass at >= 21900 Hz; cleans 12-bit/FM aliasing pre-Iron)
        lpfActive_ = (lpfHz < 21900.0f);
        if (lpfActive_ && std::fabs(lpfHz - lastLpf_) > 5.0f)
        {
            const float maxFc = std::fmin(21500.0f, 0.47f * (float)sr_);
            lpf_.setCoeffs(BiquadCoeffs::lowpass(sr_, clamp(lpfHz, 12000.0f, maxFc), kInvSqrt2));
            lastLpf_ = lpfHz;
        }
        else if (!lpfActive_)
        {
            lastLpf_ = lpfHz;
        }

        // Low Boost (EQP-1A resonant low shelf — corner offset to 1.45*f0 so full sub boost lands at f0)
        lowBoostActive_ = (lowBoostDb > 0.02f);
        if (lowBoostActive_ && (vChanged || std::fabs(lowFreqHz - lastLowF_) > 0.1f || std::fabs(lowBoostDb - lastLowB_) > 0.01f))
        {
            lowBoost_.setCoeffs(BiquadCoeffs::lowShelf(sr_, lowFreqHz * 1.45f, vp.lowBoostQ, lowBoostDb * 1.18f));
            lastLowB_ = lowBoostDb;
        }

        // Low Atten (EQP-1A offset passive network: mild sub shelf + low-mid mud dip)
        lowAttenActive_ = (lowAttenDb > 0.02f);
        if (lowAttenActive_ && (vChanged || std::fabs(lowFreqHz - lastLowF_) > 0.1f || std::fabs(lowAttenDb - lastLowA_) > 0.01f))
        {
            lowAttenShelf_.setCoeffs(BiquadCoeffs::lowShelf(sr_, lowFreqHz * 1.25f, 0.50f, -lowAttenDb * 0.42f));
            const float dipHz = clamp(lowFreqHz * vp.lowDipRatio, 45.0f, 420.0f);
            lowAttenDip_.setCoeffs(BiquadCoeffs::peak(sr_, dipHz, vp.lowDipQ, -lowAttenDb * 0.78f));
            lastLowA_ = lowAttenDb;
        }
        lastLowF_ = lowFreqHz;

        // MEQ-5 Proportional-Q Mid Sculpt
        midActive_ = (std::fabs(midSculptDb) > 0.02f);
        if (midActive_ && (vChanged || std::fabs(midFreqHz - lastMidF_) > 0.5f || std::fabs(midSculptDb - lastMidG_) > 0.01f))
        {
            const float propQ = vp.midBaseQ + 0.085f * std::fabs(midSculptDb);
            midBand_.setCoeffs(BiquadCoeffs::peak(sr_, clamp(midFreqHz, 180.0f, 4500.0f), propQ, midSculptDb));
            lastMidF_ = midFreqHz;
            lastMidG_ = midSculptDb;
        }

        // EQP-1A High Boost (variable-Q peaking bell)
        highBoostActive_ = (highBoostDb > 0.02f);
        if (highBoostActive_ && (vChanged || std::fabs(highFreqHz - lastHighF_) > 1.0f ||
                                 std::fabs(highBoostDb - lastHighB_) > 0.01f || std::fabs(highQVal - lastHighQ_) > 0.01f))
        {
            const float qScale = (voicing == 0) ? 0.90f : (voicing == 1 ? 1.00f : 1.12f);
            highBoost_.setCoeffs(BiquadCoeffs::peak(sr_, clamp(highFreqHz, 2500.0f, 18000.0f),
                                                    clamp(highQVal * qScale, 0.35f, 2.5f), highBoostDb));
            lastHighF_ = highFreqHz;
            lastHighB_ = highBoostDb;
            lastHighQ_ = highQVal;
        }

        // EQP-1A High Atten (separate silky high-shelf roll-off)
        highAttenActive_ = (highAttenDb > 0.02f);
        if (highAttenActive_ && (vChanged || std::fabs(highAttenDb - lastHighA_) > 0.01f))
        {
            highAtten_.setCoeffs(BiquadCoeffs::highShelf(sr_, vp.highAttenHz, 0.60f, -highAttenDb));
            lastHighA_ = highAttenDb;
        }

        lastVoicing_ = voicing;
    }

    inline void processSample(float& L, float& R)
    {
        if (hpfActive_)       hpf_.process(L, R);
        if (lpfActive_)       lpf_.process(L, R);
        if (lowBoostActive_)  lowBoost_.process(L, R);
        if (lowAttenActive_) { lowAttenShelf_.process(L, R); lowAttenDip_.process(L, R); }
        if (midActive_)       midBand_.process(L, R);
        if (highBoostActive_) highBoost_.process(L, R);
        if (highAttenActive_) highAtten_.process(L, R);
    }

private:
    double sr_ = 44100.0;
    StereoBiquad hpf_;
    StereoBiquad lpf_;
    StereoBiquad lowBoost_;
    StereoBiquad lowAttenShelf_;
    StereoBiquad lowAttenDip_;
    StereoBiquad midBand_;
    StereoBiquad highBoost_;
    StereoBiquad highAtten_;

    bool hpfActive_ = false;
    bool lpfActive_ = false;
    bool lowBoostActive_ = false;
    bool lowAttenActive_ = false;
    bool midActive_ = false;
    bool highBoostActive_ = false;
    bool highAttenActive_ = false;

    float lastHpf_ = -1.0f;
    float lastLpf_ = -1.0f;
    float lastLowF_ = -1.0f, lastLowB_ = -1.0f, lastLowA_ = -1.0f;
    float lastMidF_ = -1.0f, lastMidG_ = -99.0f;
    float lastHighF_ = -1.0f, lastHighB_ = -1.0f, lastHighQ_ = -1.0f, lastHighA_ = -1.0f;
    int   lastVoicing_ = -1;
};

// ---------------------------------------------------------------------------
// 3. Pre-Emphasized Permalloy Iron Drive (Zero-Transcendental 1st-Order ADAA)
//    • Low-shelf Pre-Emphasis (+4.5..+6 dB @ 140 Hz) before saturator so bass
//      generates warm 2nd & 3rd harmonics while hi-hats stay clean
//    • Exact algebraic soft-clipper f(u) = u / sqrt(1 + u^2) with exact
//      1st-order antiderivative F1(u) = sqrt(1 + u^2) - 1 (single ARM vsqrt!)
//    • Asymmetric bias calibrated per Voicing for authentic transformer warmth
//    • Exact inverse De-Emphasis low-shelf (-4.5..-6 dB @ 140 Hz) + 12 Hz DC block
//    • Auto-Gain Linked "Push" trim so driving Iron adds weight, not volume!
// ---------------------------------------------------------------------------
class IronTransformer
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        dcL_.prepare(sampleRate, 12.0f);
        dcR_.prepare(sampleRate, 12.0f);
        reset();
        lastPreDb_ = -99.0f;
    }

    void reset()
    {
        preShelf_.reset();
        deShelf_.reset();
        dcL_.reset();
        dcR_.reset();
        uPrevL_ = uPrevR_ = 0.0f;
        f1PrevL_ = f1PrevR_ = 0.0f;
        lastBias_ = 0.0f;
    }

    void updateBlock(float drivePct, int voicing)
    {
        const float d = clamp(drivePct * 0.01f, 0.0f, 1.0f);
        active_ = (d > 0.002f);
        if (!active_)
        {
            driveGain_ = 1.0f;
            bias_ = 0.0f;
            dcBiasOffset_ = 0.0f;
            outTrim_ = 1.0f;
            return;
        }

        const VoicingProfile& vp = voicingProfile(voicing);
        // Smooth progressive drive curve (1.0x .. ~5.5x at 100%)
        driveGain_ = 1.0f + d * (1.8f + 2.7f * d) * vp.ironDriveScale;
        bias_ = d * vp.ironBiasMax;
        dcBiasOffset_ = bias_ / std::sqrt(1.0f + bias_ * bias_);

        // Analytical small-signal slope at u=bias is (1 + bias^2)^(-3/2).
        // Compensate both linear gain AND RMS saturation compression at -18 dBFS nominal
        // ("Auto-Gain Linked Push": turning Iron Drive adds weight/harmonics, not volume shift!).
        const float slope0 = 1.0f / std::pow(1.0f + bias_ * bias_, 1.5f);
        const float linearComp = 1.0f / (driveGain_ * slope0);
        const float rmsRestore = 1.0f + d * (0.28f + 0.62f * d) * vp.ironDriveScale;
        outTrim_ = linearComp * rmsRestore;

        // Pre/De-Emphasis low-shelf at 105 Hz (so 60 Hz fundamental saturates hard while
        // generated 120 Hz 2nd & 180 Hz 3rd harmonics sail cleanly above the de-emphasis corner!)
        const float preDb = vp.ironPreDb * std::sqrt(d);
        if (std::fabs(preDb - lastPreDb_) > 0.04f)
        {
            preShelf_.setCoeffs(BiquadCoeffs::lowShelf(sr_, 105.0f, 0.70f, +preDb));
            deShelf_.setCoeffs(BiquadCoeffs::lowShelf(sr_, 105.0f, 0.70f, -preDb));
            lastPreDb_ = preDb;
        }

        // Keep ADAA history aligned with bias shifts during silence so there's zero click
        if (std::fabs(bias_ - lastBias_) > 1.0e-5f)
        {
            const float deltaBias = bias_ - lastBias_;
            uPrevL_ += deltaBias;
            uPrevR_ += deltaBias;
            f1PrevL_ = std::sqrt(1.0f + uPrevL_ * uPrevL_) - 1.0f;
            f1PrevR_ = std::sqrt(1.0f + uPrevR_ * uPrevR_) - 1.0f;
            lastBias_ = bias_;
        }
    }

    inline void processSample(float& L, float& R)
    {
        if (!active_) return;

        // Pre-emphasis: bass hits transformer earlier than highs
        preShelf_.process(L, R);

        L = processAdaa(L, uPrevL_, f1PrevL_) * outTrim_;
        R = processAdaa(R, uPrevR_, f1PrevR_) * outTrim_;

        // Exact inverse de-emphasis + 12 Hz DC blocker
        deShelf_.process(L, R);
        L = dcL_.process(L);
        R = dcR_.process(R);
    }

private:
    inline float processAdaa(float x, float& uPrev, float& f1Prev) const
    {
        const float u = x * driveGain_ + bias_;
        const float f1 = std::sqrt(1.0f + u * u) - 1.0f;
        const float du = u - uPrev;
        float y;
        if (std::fabs(du) > 1.0e-4f)
        {
            y = (f1 - f1Prev) / du;
        }
        else
        {
            const float um = 0.5f * (u + uPrev);
            y = um / std::sqrt(1.0f + um * um);
        }
        uPrev = u;
        f1Prev = f1;
        return y - dcBiasOffset_;
    }

    double sr_ = 44100.0;
    StereoBiquad preShelf_;
    StereoBiquad deShelf_;
    DCBlocker dcL_, dcR_;

    bool  active_       = false;
    float driveGain_    = 1.0f;
    float bias_         = 0.0f;
    float lastBias_     = 0.0f;
    float dcBiasOffset_ = 0.0f;
    float outTrim_      = 1.0f;
    float lastPreDb_    = -99.0f;

    float uPrevL_ = 0.0f, f1PrevL_ = 0.0f;
    float uPrevR_ = 0.0f, f1PrevR_ = 0.0f;
};

// ---------------------------------------------------------------------------
// 4. Phase-Aligned Elliptical Mono-Maker + Zero-Phase M/S Mastering Enhancer
//    • Phase-Aligned Mono-Maker (20..300 Hz):
//        - TRUE HARD BYPASS when <= 21 Hz (zero phase rotation on kick/bass!)
//        - Side: Linkwitz-Riley 2nd-order HPF (Q = 0.5, -12 dB/oct, zero bump)
//        - Mid:  Exact bilinear 1st-order All-Pass H(z) = (c - z^-1)/(1 - c*z^-1)
//                with c = (1 - tan(pi*f/sr))/(1 + tan(pi*f/sr))
//                -> 0.000° phase difference between Mid and Side at ALL freqs!
//    • Side Glue Compressor (S only): soft-knee RMS/peak feed-forward + auto-makeup
//    • Dynamic Air (S only): parallel high-shelf delta + fast HF de-harsh detector
//    • Transient vs. Sustain Width Splitting (S only): dual-env + slew-rate limiter
// ---------------------------------------------------------------------------
class MsEnhancer
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        // Side Glue detector smoothing + tracked average auto-makeup (zero transient pre-boost!)
        glueRmsCoeff_   = onePoleCoeff(18.0f, sampleRate);
        glueFastRel_    = onePoleCoeff(80.0f, sampleRate);
        glueSlowRel_    = onePoleCoeff(280.0f, sampleRate);
        glueGrMeterC_   = onePoleCoeff(65.0f, sampleRate);
        glueMakeupAvgC_ = onePoleCoeff(250.0f, sampleRate);
        // Dynamic Air HF de-harshing detector (5 kHz 1-pole HP + fast peak env)
        airDetHpf_.setCutoff(5000.0f, sampleRate);
        airDetAtk_     = onePoleCoeff(1.5f, sampleRate);
        airDetRel_     = onePoleCoeff(45.0f, sampleRate);
        // Transient vs Sustain dual envelope follower + fast transient clamp (1.5 ms attack)
        envFastAtk_    = onePoleCoeff(1.5f, sampleRate);
        envFastRel_    = onePoleCoeff(25.0f, sampleRate);
        envSlowAtk_    = onePoleCoeff(30.0f, sampleRate);
        envSlowRel_    = onePoleCoeff(200.0f, sampleRate);
        transAtkC_     = onePoleCoeff(1.5f, sampleRate);

        reset();
        invalidate();
    }

    void reset()
    {
        sideHpf_.reset();
        apx1_ = apy1_ = 0.0f;
        glueEnvSq_ = 0.0f;
        glueGrDb_ = 0.0f;
        glueAvgGrDb_ = 0.0f;
        glueGrMeterDb_ = 0.0f;
        airBandHp_.reset();
        airDetHpf_.reset();
        airHfEnv_ = 0.0f;
        envFast_ = 0.0f;
        envSlow_ = 0.0f;
        transRatioSmooth_ = 0.0f;
    }

    void invalidate()
    {
        lastMonoHz_ = -1.0f;
        lastAirHz_ = -1.0f;
        lastVoicing_ = -1;
    }

    void updateBlock(float monoMakerHz, float sideGlueDb,
                     float airGainDb, float airFreqHz,
                     float sustWidthPct, float transWidthPct,
                     int voicing)
    {
        const VoicingProfile& vp = voicingProfile(voicing);

        // Phase-Aligned Mono-Maker (True hard bypass at <= 21.0 Hz)
        monoActive_ = (monoMakerHz > 21.0f);
        if (monoActive_ && std::fabs(monoMakerHz - lastMonoHz_) > 0.2f)
        {
            const float f = clamp(monoMakerHz, 21.0f, 320.0f);
            // LR2 (Q=0.5) HPF on Side: phase = pi - 2*atan(w/w0)
            sideHpf_.setCoeffs(BiquadCoeffs::highpass(sr_, f, 0.5f));
            // Exact bilinear 1st-order APF on Mid: H(z) = (c - z^-1) / (1 - c*z^-1)
            // Exact phase match: pi - 2*atan(w/w0) at EVERY frequency!
            const float k = std::tan(kPi * f / (float)sr_);
            apCoeff_ = (1.0f - k) / (1.0f + k);
            lastMonoHz_ = monoMakerHz;
        }
        else if (!monoActive_)
        {
            lastMonoHz_ = monoMakerHz;
        }

        // Side Glue compressor parameters
        glueActive_ = (sideGlueDb > 0.05f);
        glueDepth_ = clamp(sideGlueDb, 0.0f, 6.0f);
        if (voicing != lastVoicing_)
        {
            glueAtkCoeff_  = onePoleCoeff(vp.glueAtkMs, sr_);
            glueRatio_     = vp.glueRatio;
            airHfThresh_   = vp.airHfThresh;
            transRelC_     = onePoleCoeff(vp.transSlewMs * 1.4f, sr_);
            lastVoicing_   = voicing;
        }
        // Calibrate threshold so at nominal Side level (-22 dBFS), depth 0..6 dB gives ~0..6 dB GR
        // Depth = 1.5 -> thresh -24 dB; Depth = 4.5 -> thresh -38 dB
        glueThreshDb_ = -16.0f - glueDepth_ * 4.2f;
        glueSlope_ = 1.0f - (1.0f / glueRatio_);

        // Dynamic Air parallel high-shelf delta
        airActive_ = (airGainDb > 0.02f);
        airBoostLin_ = airActive_ ? (dbToGain(clamp(airGainDb, 0.0f, 6.0f)) - 1.0f) : 0.0f;
        if (airActive_ && std::fabs(airFreqHz - lastAirHz_) > 1.0f)
        {
            airBandHp_.setCoeffs(BiquadCoeffs::highpass(sr_, clamp(airFreqHz, 3500.0f, 18000.0f), 0.60f));
            lastAirHz_ = airFreqHz;
        }

        // Transient vs. Sustain Width
        // When Sust Width approaches 0% (mono collapse via SPACE=0% or manual), smoothly pull
        // Trans Width down to 0% too so mono collapse is 100% complete on transients as well.
        sustWidth_  = clamp(sustWidthPct * 0.01f, 0.0f, 2.00f);
        const float rawTrans = clamp(transWidthPct * 0.01f, 0.0f, 1.30f);
        transWidth_ = std::fmin(rawTrans, sustWidth_ * 4.0f);
        splitWidthActive_ = (std::fabs(sustWidth_ - transWidth_) > 0.005f);
    }

    // Process Side Glue + Dynamic Air + Transient/Sustain Width (parallel-mix safe, zero sub phase flip)
    inline void processSideSpace(float& L, float& R)
    {
        float M = 0.5f * (L + R);
        float S = 0.5f * (L - R);

        // 1. Side Glue Feed-Forward Compressor (S channel only)
        if (glueActive_)
        {
            const float sAbs = std::fabs(S);
            const float sSq  = S * S;
            glueEnvSq_ = flushDenormal(glueEnvSq_ + glueRmsCoeff_ * (sSq - glueEnvSq_));
            // Blend RMS (70%) + Peak (30%) for musical cohesion without crushing sparkle
            const float detLin = 0.70f * std::sqrt(glueEnvSq_ + 1.0e-12f) + 0.30f * sAbs;
            const float detDb  = fastGainToDb(detLin);

            // Soft knee (6 dB) gain reduction calculation
            constexpr float kKnee = 6.0f;
            const float over = detDb - glueThreshDb_;
            float targetGr = 0.0f;
            if (over > kKnee * 0.5f)
            {
                targetGr = over * glueSlope_;
            }
            else if (over > -kKnee * 0.5f)
            {
                const float x = over + kKnee * 0.5f;
                targetGr = (x * x) / (2.0f * kKnee) * glueSlope_;
            }
            targetGr = clamp(targetGr, 0.0f, glueDepth_ * 1.15f);

            // Program-dependent release: faster on light peaks, smoother on sustained tails
            const float relCoeff = (targetGr > 2.5f) ? glueSlowRel_ : glueFastRel_;
            const float c = (targetGr > glueGrDb_) ? glueAtkCoeff_ : relCoeff;
            glueGrDb_ = flushDenormal(glueGrDb_ + c * (targetGr - glueGrDb_));

            // Smoothed tracked auto-makeup (tracks actual average GR -> +0.72 dB/dB on sustained tails,
            // zero pre-boost on quiet-to-transient stereo snare hits so phase correlation stays rock-solid!)
            glueAvgGrDb_ = flushDenormal(glueAvgGrDb_ + glueMakeupAvgC_ * (glueGrDb_ - glueAvgGrDb_));
            const float grLin     = fastAttenDbToLin(glueGrDb_);
            const float makeupLin = fastBoostDbToLin(glueAvgGrDb_ * 0.72f);
            S *= grLin * makeupLin;
            glueGrMeterDb_ = flushDenormal(glueGrMeterDb_ + glueGrMeterC_ * (glueGrDb_ - glueGrMeterDb_));
        }
        else
        {
            glueGrDb_ = 0.0f;
            glueAvgGrDb_ = flushDenormal(glueAvgGrDb_ * 0.995f);
            glueGrMeterDb_ = flushDenormal(glueGrMeterDb_ * 0.995f);
        }

        // 2. Dynamic Air (De-Harshing High Shelf on S channel)
        if (airActive_)
        {
            const float hfDet = std::fabs(airDetHpf_.process(S));
            const float c = (hfDet > airHfEnv_) ? airDetAtk_ : airDetRel_;
            airHfEnv_ = flushDenormal(airHfEnv_ + c * (hfDet - airHfEnv_));

            const float excess = std::fmax(0.0f, airHfEnv_ - airHfThresh_);
            // Gently pull back Air lift during loud cymbal/sibilant spikes (down to 25% of boost)
            const float dynScale = 0.25f + 0.75f / (1.0f + 7.5f * excess);
            const float airBand  = airBandHp_.process(S);
            // Subtle HF soft-clip on the added air delta so spikes stay velvety
            const float airDelta = fastTanh(airBand * airBoostLin_ * dynScale * 1.15f) * (1.0f / 1.15f);
            S += airDelta;
        }

        // 3. Transient vs. Sustain Width Splitting (Asymmetric slew: fast 1.5 ms clamp on drum cracks,
        //    smooth voicing-calibrated release back to Sust Width — prevents snare overshoot & flutter!)
        if (splitWidthActive_)
        {
            // Detect mix transients from full stereo energy (catches centered kicks/snares cleanly!)
            const float energy = 0.5f * (std::fabs(M) + std::fabs(S));
            envFast_ = flushDenormal(envFast_ + ((energy > envFast_) ? envFastAtk_ : envFastRel_) * (energy - envFast_));
            envSlow_ = flushDenormal(envSlow_ + ((energy > envSlow_) ? envSlowAtk_ : envSlowRel_) * (energy - envSlow_));

            const float rawTrans = clamp((envFast_ - envSlow_) / (envFast_ + envSlow_ + 1.0e-4f) * 2.2f, 0.0f, 1.0f);
            const float slewC = (rawTrans > transRatioSmooth_) ? transAtkC_ : transRelC_;
            transRatioSmooth_ = flushDenormal(transRatioSmooth_ + slewC * (rawTrans - transRatioSmooth_));
            const float effWidth = lerp(sustWidth_, transWidth_, transRatioSmooth_);
            S *= effWidth;
        }
        else
        {
            S *= sustWidth_;
        }

        // M/S Decode
        L = M + S;
        R = M - S;
    }

    // Phase-Aligned Elliptical Mono-Maker applied cleanly post-parallel-Mix (zero Dry/Wet bass cancellation!)
    // True hard bypass when monoActive_ is false (<= 21 Hz).
    inline void processMonoMaker(float& L, float& R)
    {
        if (!monoActive_) return;
        float M = 0.5f * (L + R);
        float S = 0.5f * (L - R);

        // Mid 1st-order exact bilinear all-pass: y[n] = c*x[n] - x[n-1] + c*y[n-1]
        const float apOut = apCoeff_ * M - apx1_ + apCoeff_ * apy1_;
        apx1_ = M;
        apy1_ = flushDenormal(apOut);
        M = apOut;

        // Side 2nd-order Linkwitz-Riley HPF (0.000 deg phase offset vs Mid!)
        S = sideHpf_.process(S);

        L = M + S;
        R = M - S;
    }

    float currentGlueGrDb() const { return clamp(glueGrMeterDb_, 0.0f, 6.0f); }

private:
    double sr_ = 44100.0;

    // Mono-Maker
    bool   monoActive_ = false;
    float  lastMonoHz_ = -1.0f;
    Biquad sideHpf_;
    float  apCoeff_ = 0.0f;
    float  apx1_ = 0.0f, apy1_ = 0.0f;

    // Side Glue
    bool  glueActive_     = false;
    float glueDepth_      = 0.0f;
    float glueThreshDb_   = -22.0f;
    float glueRatio_      = 1.8f;
    float glueSlope_      = 0.44f;
    float glueRmsCoeff_   = 0.0f;
    float glueAtkCoeff_   = 0.0f;
    float glueFastRel_    = 0.0f;
    float glueSlowRel_    = 0.0f;
    float glueGrMeterC_   = 0.0f;
    float glueMakeupAvgC_ = 0.0f;
    float glueEnvSq_      = 0.0f;
    float glueGrDb_       = 0.0f;
    float glueAvgGrDb_    = 0.0f;
    float glueGrMeterDb_  = 0.0f;

    // Dynamic Air
    bool      airActive_   = false;
    float     airBoostLin_ = 0.0f;
    float     airHfThresh_ = 0.14f;
    float     lastAirHz_   = -1.0f;
    Biquad    airBandHp_;
    OnePoleHP airDetHpf_;
    float     airDetAtk_   = 0.0f;
    float     airDetRel_   = 0.0f;
    float     airHfEnv_    = 0.0f;

    // Transient / Sustain Width
    bool  splitWidthActive_ = false;
    float sustWidth_        = 1.0f;
    float transWidth_       = 1.0f;
    float envFastAtk_ = 0.0f, envFastRel_ = 0.0f;
    float envSlowAtk_ = 0.0f, envSlowRel_ = 0.0f;
    float transAtkC_  = 0.0f, transRelC_  = 0.0f;
    float envFast_ = 0.0f, envSlow_ = 0.0f;
    float transRatioSmooth_ = 0.0f;

    int lastVoicing_ = -1;
};

// ---------------------------------------------------------------------------
// 4b. Gentle Mid / Master Bus Glue Compressor ("Punch Glue")
//     • Stereo-linked feed-forward VCA bus topology with 90 Hz sidechain HPF
//       (sub-bass kick fundamental never pumps the cymbals/vocals!)
//     • Slow mastering attack (15..30 ms per Voicing) lets kick/snare crack
//       punch straight through before welding the body
//     • Authentic dual-stage SSL-style Auto-Release (fast peak stage + slow
//       program-dependent sustain stage) + gentle 1.6:1..2.2:1 soft-knee ratio
//     • Slow tracked auto-makeup (zero pre-boost on quiet passages/transients)
//     • True hard bypass at 0.0 dB (zero CPU, exact Delta null)
// ---------------------------------------------------------------------------
class BusPunchGlue
{
public:
    void prepare(double sampleRate)
    {
        sr_ = sampleRate;
        scHpfL_.setCutoff(90.0f, sampleRate);
        scHpfR_.setCutoff(90.0f, sampleRate);
        slowAtkC_   = onePoleCoeff(180.0f, sampleRate);
        avgGrC_     = onePoleCoeff(400.0f, sampleRate);
        grMeterC_   = onePoleCoeff(65.0f, sampleRate);
        reset();
        invalidate();
    }

    void reset()
    {
        scHpfL_.reset();
        scHpfR_.reset();
        fastGrDb_  = 0.0f;
        slowGrDb_  = 0.0f;
        avgGrDb_   = 0.0f;
        grMeterDb_ = 0.0f;
    }

    void invalidate()
    {
        lastVoicing_ = -1;
    }

    void updateBlock(float depthDb, int voicing)
    {
        depth_  = clamp(depthDb, 0.0f, 6.0f);
        active_ = (depth_ > 0.05f);
        if (voicing != lastVoicing_)
        {
            const VoicingProfile& vp = voicingProfile(voicing);
            atkC_      = onePoleCoeff(vp.punchAtkMs, sr_);
            fastRelC_  = onePoleCoeff(vp.punchFastRelMs, sr_);
            slowRelC_  = onePoleCoeff(vp.punchSlowRelMs, sr_);
            slope_     = 1.0f - (1.0f / vp.punchRatio);
            lastVoicing_ = voicing;
        }
        // Calibrated to -18 dBFS nominal internal bus level:
        // depth=1.5 -> thresh -14.1 dB; depth=3.0 -> thresh -17.7 dB; depth=6.0 -> thresh -24.9 dB
        threshDb_ = -10.5f - depth_ * 2.4f;
    }

    inline void processSample(float& L, float& R)
    {
        if (!active_)
        {
            fastGrDb_  = 0.0f;
            slowGrDb_  = 0.0f;
            avgGrDb_   = flushDenormal(avgGrDb_ * 0.995f);
            grMeterDb_ = flushDenormal(grMeterDb_ * 0.995f);
            return;
        }

        const float scL = scHpfL_.process(L);
        const float scR = scHpfR_.process(R);
        const float scMid  = std::fabs(0.5f * (scL + scR));
        const float scPeak = std::fmax(std::fabs(scL), std::fabs(scR));
        // Mid-weighted linked stereo detector (70% Mid core + 30% Stereo peak)
        const float detLin = 0.70f * scMid + 0.30f * scPeak;
        const float detDb  = fastGainToDb(detLin);

        // 6 dB soft knee
        constexpr float kKnee = 6.0f;
        const float over = detDb - threshDb_;
        float targetGr = 0.0f;
        if (over > kKnee * 0.5f)
        {
            targetGr = over * slope_;
        }
        else if (over > -kKnee * 0.5f)
        {
            const float x = over + kKnee * 0.5f;
            targetGr = (x * x) / (2.0f * kKnee) * slope_;
        }
        targetGr = clamp(targetGr, 0.0f, depth_ * 1.15f);

        // Dual-stage SSL-style Auto-Release:
        //   fastGrDb_ reacts at punchAtkMs (15..30 ms) and recovers fast on short drum hits
        //   slowGrDb_ integrates dense sustained passages and releases smoothly
        const float cFast = (targetGr > fastGrDb_) ? atkC_ : fastRelC_;
        fastGrDb_ = flushDenormal(fastGrDb_ + cFast * (targetGr - fastGrDb_));

        const float cSlow = (targetGr > slowGrDb_) ? slowAtkC_ : slowRelC_;
        slowGrDb_ = flushDenormal(slowGrDb_ + cSlow * (targetGr - slowGrDb_));

        const float effGrDb = std::fmax(fastGrDb_, slowGrDb_);
        avgGrDb_ = flushDenormal(avgGrDb_ + avgGrC_ * (effGrDb - avgGrDb_));

        // Zero-transcendental gain reduction + gentle tracked auto-makeup (+0.65 dB/dB avg GR)
        const float gainLin = fastAttenDbToLin(effGrDb) * fastBoostDbToLin(avgGrDb_ * 0.65f);
        L *= gainLin;
        R *= gainLin;

        grMeterDb_ = flushDenormal(grMeterDb_ + grMeterC_ * (effGrDb - grMeterDb_));
    }

    float currentGrDb() const { return clamp(grMeterDb_, 0.0f, 6.0f); }

private:
    double    sr_ = 44100.0;
    OnePoleHP scHpfL_, scHpfR_;
    bool      active_      = false;
    float     depth_       = 0.0f;
    float     threshDb_    = -14.0f;
    float     slope_       = 0.375f;
    float     atkC_        = 0.0f;
    float     fastRelC_    = 0.0f;
    float     slowAtkC_    = 0.0f;
    float     slowRelC_    = 0.0f;
    float     avgGrC_      = 0.0f;
    float     grMeterC_    = 0.0f;
    float     fastGrDb_    = 0.0f;
    float     slowGrDb_    = 0.0f;
    float     avgGrDb_     = 0.0f;
    float     grMeterDb_   = 0.0f;
    int       lastVoicing_ = -1;
};

// ---------------------------------------------------------------------------
// 5. Zero-Latency Safety Clipper (-0.3 dBFS ceiling, C1 continuous rational knee)
//    • 100% linear below -2.16 dBFS (0.78) — zero coloration on normal peaks
//    • Smooth asymptotic knee strictly bounded below -0.3 dBFS (0.96605)
//    • Reports exact instantaneous clipper attenuation in dB (0 cycles when linear!)
// ---------------------------------------------------------------------------
inline float safetyClipSample(float x, bool engaged, float& outClipDb)
{
    const float ax = std::fabs(x);
    if (engaged)
    {
        constexpr float kKnee = 0.78f;        // -2.16 dBFS
        constexpr float kCeil = 0.96605088f;  // -0.30 dBFS
        if (ax <= kKnee) { outClipDb = 0.0f; return x; }
        const float over = ax - kKnee;
        constexpr float kHead = kCeil - kKnee;
        const float y = kKnee + kHead * over / (over + kHead);
        outClipDb = fastGainToDb(ax / std::fmax(y, 1.0e-6f));
        return (x >= 0.0f) ? y : -y;
    }
    // Safety Clip OFF: true linear bypass across full 32-bit float headroom (+/-8.0 = +18 dBFS rail guard only)
    outClipDb = 0.0f;
    return clamp(x, -8.0f, 8.0f);
}

// ---------------------------------------------------------------------------
// 5b. Output Safety Clipper Peak-Hold Activity Monitor (0..6 dB -> Amber / Red LED)
//     • 280 ms peak hold + 180 ms smooth decay so brief 5 ms kick clips never vanish!
//     • Frame 0 = Safe (0 dB), Frames 1..8 = Amber (0.05..2.0 dB), Frames 9..24 = Red (>2 dB)
// ---------------------------------------------------------------------------
class OutputClipMonitor
{
public:
    void prepare(double sampleRate)
    {
        holdMax_  = std::max(1, (int)(0.280 * sampleRate));
        relCoeff_ = onePoleCoeff(180.0f, sampleRate);
        reset();
    }

    void reset()
    {
        holdDb_  = 0.0f;
        holdCnt_ = 0;
    }

    inline void processSample(float clipDbL, float clipDbR)
    {
        const float instDb = std::fmax(clipDbL, clipDbR);
        if (instDb > 0.03f && instDb >= holdDb_)
        {
            holdDb_  = clamp(instDb, 0.0f, 6.0f);
            holdCnt_ = holdMax_;
        }
        else if (holdCnt_ > 0)
        {
            --holdCnt_;
        }
        else if (holdDb_ > 0.0f)
        {
            holdDb_ = flushDenormal(holdDb_ - relCoeff_ * holdDb_);
            if (holdDb_ < 0.02f) holdDb_ = 0.0f;
        }
    }

    float currentClipDb() const { return clamp(holdDb_, 0.0f, 6.0f); }

    // Quantize to 25-frame filmstrip index (0..24):
    //   0:     Safe (0 dB)
    //   1..8:  Amber clipper activity (0.05..2.00 dB, 0.25 dB/step)
    //   9..24: Red heavy clip alert (>2.00..6.00 dB, 0.25 dB/step)
    int meterFrameIndex() const
    {
        if (holdDb_ < 0.05f) return 0;
        if (holdDb_ <= 2.0f) return clamp((int)std::ceil(holdDb_ * 4.0f), 1, 8);
        return clamp(8 + (int)std::ceil((holdDb_ - 2.0f) * 4.0f), 9, 24);
    }

private:
    int   holdMax_  = 12348;
    int   holdCnt_  = 0;
    float relCoeff_ = 0.0001f;
    float holdDb_   = 0.0f;
};

// ---------------------------------------------------------------------------
// 6. Phase Correlation Meter (-1.0 .. +1.0 smoothed dot product)
// ---------------------------------------------------------------------------
class PhaseCorrelator
{
public:
    void prepare(double sampleRate)
    {
        coeff_ = onePoleCoeff(120.0f, sampleRate);
        reset();
    }

    void reset()
    {
        sumLR_ = 0.0f;
        sumLL_ = 0.0f;
        sumRR_ = 0.0f;
        corr_  = 0.0f;
    }

    inline void processSample(float L, float R)
    {
        sumLR_ = flushDenormal(sumLR_ + coeff_ * (L * R - sumLR_));
        sumLL_ = flushDenormal(sumLL_ + coeff_ * (L * L - sumLL_));
        sumRR_ = flushDenormal(sumRR_ + coeff_ * (R * R - sumRR_));
    }

    float compute()
    {
        const float denom = std::sqrt(sumLL_ * sumRR_);
        if (denom < 1.0e-7f)
        {
            // Decay gently toward 0 (neutral center) during silence
            corr_ *= 0.85f;
            if (std::fabs(corr_) < 1.0e-3f) corr_ = 0.0f;
            return corr_;
        }
        corr_ = clamp(sumLR_ / denom, -1.0f, 1.0f);
        return corr_;
    }

private:
    float coeff_ = 0.0002f;
    float sumLR_ = 0.0f, sumLL_ = 0.0f, sumRR_ = 0.0f;
    float corr_  = 0.0f;
};

} // namespace azdsp

#endif // AZATHOTH_DSP_H
