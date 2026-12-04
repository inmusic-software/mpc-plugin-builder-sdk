// Vocoder.cpp - Dual-Mode 16-Band 4th-Order TPT SVF Channel Vocoder (SPEC-VOC-001)
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   Stereo In (L, R)
//     -> [SYS-01] Input Routing Matrix:
//          Mode 0 (L->R):     Mod = L,           Car = R,           Dry = (L, L)
//          Mode 1 (R->L):     Mod = R,           Car = L,           Dry = (R, R)
//          Mode 2 (Internal): Mod = 0.5*(L + R), Car = SYS-06 Oscs, Dry = (L, R)
//     -> [SYS-02] Analysis Bank: 16x 4th-order cascaded Cytomic TPT SVF (100..7500 Hz)
//                 Band 0 = LP4 (LR4), Bands 1..14 = BP4 (0 dB peak, d*v1), Band 15 = HP4 (LR4)
//     -> [SYS-03] 16x Asymmetric Envelope Followers (|y| -> Attack/Release + Freeze)
//     -> [SYS-04] Sibilance Path: 6.5 kHz HPF -> Env-Gated White Noise or Direct Dry HP
//     -> [SYS-05] Synthesis Bank: 16x 4th-order cascaded TPT SVF (formant-shifted f_k,syn)
//                 -> Multiply by e_k[n] * (-1)^k (crossover phase correction)
//                 -> Odd/Even Linear Stereo Pan (Bands 0..2 anchored mono; L+R = flat)
//     -> [SYS-07] Makeup Gain + Sibilance Inject -> Branchless Pade Soft Clipper sat(x)
//                 -> Dry/Wet Mix -> Master Output Volume (Param 0)
//
// Real-time & hardware guarantees:
//   - Zero heap allocations, zero locks, zero I/O, zero per-sample transcendental calls.
//   - 16-sample control-rate sub-blocks for coefficient updates (proven on 32-bit ARMv7 MPC).
//   - Structure-of-Arrays (SoA) 16-byte aligned filter banks (< 2 KB total L1d working set).
//   - Variable block size safe (1..maxBlockSize) and in-place buffer safe.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/noise.h"
#include "dsp/oscillator.h"
#include "dsp/smoother.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

constexpr int   kNumBands      = 16;
constexpr int   kCtrlBlock     = 16;
constexpr float kMinFreqHz     = 100.0f;
constexpr float kMaxFreqHz     = 7500.0f;
constexpr float kSibFreqHz     = 6500.0f;
constexpr float kSqrt2         = 1.4142135623730950488f;
constexpr float kEnvFloor      = 1.0e-12f;

// Permanent 0-based parameter indices (ABI contract — never reorder; append only)
enum ParamIndex
{
    kOutputVol = 0,     // Master output level (-60..+6 dB, harmless host-nudge param)
    kInputMode,         // 0: L->R, 1: R->L, 2: Internal
    kMix,               // Dry/Wet mix (0..100 %)
    kMakeupGain,        // Band-sum makeup gain (0..18 dB)
    kFormant,           // Synthesis bank formant shift (-12..+12 st -> 0.5x..2.0x)
    kBandwidth,         // Filter Q bandwidth multiplier gamma (0.25..2.50x)
    kWidth,             // Odd/even stereo width (0..100 %, bands 0..2 mono-anchored)
    kFreeze,            // Spectral envelope freeze (Off / On)
    kAttack,            // Envelope follower attack time (0.5..100 ms, log)
    kRelease,           // Envelope follower release time (5..1000 ms, log)
    kSibilance,         // Unvoiced consonant bypass amount (0..100 %)
    kSibMode,           // 0: Noise (env-gated white), 1: Dry HP (direct HP bleed)
    kCarrierNote,       // Internal carrier root MIDI note (24..84, C1..C6)
    kCarrierChord,      // 0:Unison, 1:Octave, 2:5th, 3:Minor, 4:Major, 5:Min7, 6:Maj7, 7:Sus4
    kCarrierFine,       // Internal carrier fine tune (-50..+50 ct)
    kCarrierDetune,     // Internal carrier voice detune spread (0..100 %)
    kCarrierWave,       // 0: Saw, 1: Pulse, 2: Saw+Pls, 3: Super
    kCarrierPW,         // Internal carrier pulse width (10..90 %)
    kCarrierSub,        // Internal carrier -1 oct sub level (0..100 %)
    kCarrierNoise,      // Internal carrier breath/noise level (0..100 %)
    kNumParams
};

struct ChordDef
{
    int count;
    int semis[4];
};

static constexpr ChordDef kChords[8] = {
    { 2, { 0,  0,  0,  0 } }, // 0: Unison (detuned pair)
    { 2, { 0, 12,  0,  0 } }, // 1: Octave
    { 2, { 0,  7,  0,  0 } }, // 2: 5th
    { 3, { 0,  3,  7,  0 } }, // 3: Minor
    { 3, { 0,  4,  7,  0 } }, // 4: Major
    { 4, { 0,  3,  7, 10 } }, // 5: Min7
    { 4, { 0,  4,  7, 11 } }, // 6: Maj7
    { 3, { 0,  5,  7,  0 } }, // 7: Sus4
};

// Branchless Pade rational soft clipper (C1 at |x| = 3, unity slope at 0)
inline float padeSat(float x)
{
    if (x >= 3.0f)  return  1.0f;
    if (x <= -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// 16-band Structure-of-Arrays (SoA) 4th-order cascaded Cytomic TPT SVF bank.
// Band 0: LP4 (LR4, d = sqrt(2))
// Bands 1..14: BP4 (0 dB peak normalized: y = d * v1)
// Band 15: HP4 (LR4, d = sqrt(2))
struct alignas(16) SVFBank16
{
    float a1[kNumBands];
    float a2[kNumBands];
    float a3[kNumBands];
    float d[kNumBands];

    // Stage 1 states
    float s1_a[kNumBands];
    float s2_a[kNumBands];
    // Stage 2 states
    float s1_b[kNumBands];
    float s2_b[kNumBands];

    void reset()
    {
        std::memset(s1_a, 0, sizeof(s1_a));
        std::memset(s2_a, 0, sizeof(s2_a));
        std::memset(s1_b, 0, sizeof(s1_b));
        std::memset(s2_b, 0, sizeof(s2_b));
    }

    void updateCoeffs(const float* freqsHz, float sr, float dBP)
    {
        const float maxFc = 0.45f * sr;
        const float invSrPi = mpc::dsp::kPi / sr;
        const float dClamped = mpc::clamp(dBP, 0.05f, 4.0f);

        for (int k = 0; k < kNumBands; ++k)
        {
            const float fc = mpc::clamp(freqsHz[k], 20.0f, maxFc);
            const float dk = (k == 0 || k == kNumBands - 1) ? kSqrt2 : dClamped;
            const float g  = std::tan(fc * invSrPi);
            const float a1v = 1.0f / (1.0f + g * (g + dk));
            const float a2v = g * a1v;
            const float a3v = g * a2v;

            d[k]  = dk;
            a1[k] = a1v;
            a2[k] = a2v;
            a3[k] = a3v;
        }
    }

    // Process one mono sample x through all 16 4th-order bands into out[16].
    inline void processSample(float x, float* out)
    {
        // Band 0: LP4 (y = v2)
        {
            const float A1 = a1[0], A2 = a2[0], A3 = a3[0];
            float v3 = x - s2_a[0];
            float v1 = A1 * s1_a[0] + A2 * v3;
            float v2 = s2_a[0] + A2 * s1_a[0] + A3 * v3;
            s1_a[0] = 2.0f * v1 - s1_a[0];
            s2_a[0] = 2.0f * v2 - s2_a[0];

            const float x2 = v2;
            v3 = x2 - s2_b[0];
            v1 = A1 * s1_b[0] + A2 * v3;
            v2 = s2_b[0] + A2 * s1_b[0] + A3 * v3;
            s1_b[0] = 2.0f * v1 - s1_b[0];
            s2_b[0] = 2.0f * v2 - s2_b[0];
            out[0] = v2;
        }

        // Bands 1..14: BP4 (normalized 0 dB peak: y = d * v1)
        for (int k = 1; k < kNumBands - 1; ++k)
        {
            const float A1 = a1[k], A2 = a2[k], A3 = a3[k], D = d[k];
            float v3 = x - s2_a[k];
            float v1 = A1 * s1_a[k] + A2 * v3;
            float v2 = s2_a[k] + A2 * s1_a[k] + A3 * v3;
            s1_a[k] = 2.0f * v1 - s1_a[k];
            s2_a[k] = 2.0f * v2 - s2_a[k];

            const float x2 = D * v1;
            v3 = x2 - s2_b[k];
            v1 = A1 * s1_b[k] + A2 * v3;
            v2 = s2_b[k] + A2 * s1_b[k] + A3 * v3;
            s1_b[k] = 2.0f * v1 - s1_b[k];
            s2_b[k] = 2.0f * v2 - s2_b[k];
            out[k] = D * v1;
        }

        // Band 15: HP4 (y = v0 - d*v1 - v2)
        {
            constexpr int k = kNumBands - 1;
            const float A1 = a1[k], A2 = a2[k], A3 = a3[k], D = d[k];
            float v3 = x - s2_a[k];
            float v1 = A1 * s1_a[k] + A2 * v3;
            float v2 = s2_a[k] + A2 * s1_a[k] + A3 * v3;
            s1_a[k] = 2.0f * v1 - s1_a[k];
            s2_a[k] = 2.0f * v2 - s2_a[k];

            const float x2 = x - D * v1 - v2;
            v3 = x2 - s2_b[k];
            v1 = A1 * s1_b[k] + A2 * v3;
            v2 = s2_b[k] + A2 * s1_b[k] + A3 * v3;
            s1_b[k] = 2.0f * v1 - s1_b[k];
            s2_b[k] = 2.0f * v2 - s2_b[k];
            out[k] = x2 - D * v1 - v2;
        }
    }
};

// Single 4th-order cascaded Cytomic TPT SVF HPF (24 dB/oct) for sibilance extraction
struct SingleSVFHP4
{
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float s1a = 0.0f, s2a = 0.0f;
    float s1b = 0.0f, s2b = 0.0f;

    void reset() { s1a = s2a = s1b = s2b = 0.0f; }

    void set(float fcHz, float sr)
    {
        const float fc = mpc::clamp(fcHz, 20.0f, 0.45f * sr);
        const float g  = std::tan(mpc::dsp::kPi * fc / sr);
        a1 = 1.0f / (1.0f + g * (g + kSqrt2));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline float process(float x)
    {
        // Stage 1
        float v3 = x - s2a;
        float v1 = a1 * s1a + a2 * v3;
        float v2 = s2a + a2 * s1a + a3 * v3;
        s1a = 2.0f * v1 - s1a;
        s2a = 2.0f * v2 - s2a;
        const float y1 = x - kSqrt2 * v1 - v2;

        // Stage 2
        v3 = y1 - s2b;
        v1 = a1 * s1b + a2 * v3;
        v2 = s2b + a2 * s1b + a3 * v3;
        s1b = 2.0f * v1 - s1b;
        s2b = 2.0f * v2 - s2b;
        return y1 - kSqrt2 * v1 - v2;
    }
};

// Single 2nd-order Cytomic TPT SVF HPF (12 dB/oct) for sibilance noise shaping
struct SingleSVFHP2
{
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float s1 = 0.0f, s2 = 0.0f;

    void reset() { s1 = s2 = 0.0f; }

    void set(float fcHz, float sr)
    {
        const float fc = mpc::clamp(fcHz, 20.0f, 0.45f * sr);
        const float g  = std::tan(mpc::dsp::kPi * fc / sr);
        a1 = 1.0f / (1.0f + g * (g + kSqrt2));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline float process(float x)
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return x - kSqrt2 * v1 - v2;
    }
};

} // namespace

class VocoderPlugin : public mpc::Plugin
{
public:
    VocoderPlugin() : mpc::Plugin(makeInfo())
    {
        // Block 1: Output & Routing (Params 0..3)
        addParam(mpc::floatParam("output_vol",    "Volume",   -60.0f,    6.0f,   0.0f, "dB", 1));
        addParam(mpc::choiceParam("input_mode",   "Mode",     { "L->R", "R->L", "Internal" }, 0));
        addParam(mpc::floatParam("mix",           "Mix",        0.0f,  100.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam("makeup_gain",   "Makeup",     0.0f,   18.0f,   6.0f, "dB", 1));

        // Block 2: Filter Bank (Params 4..7)
        addParam(mpc::floatParam("formant",       "Formant",  -12.0f,   12.0f,   0.0f, "st", 1));
        addParam(mpc::logParam  ("bandwidth",     "Band W",     0.25f,   2.50f,  1.00f, "x", 2));
        addParam(mpc::floatParam("width",         "Width",      0.0f,  100.0f,  50.0f, "%",  0));
        addParam(mpc::boolParam ("freeze",        "Freeze",    false));

        // Block 3: Envelope & Intelligibility (Params 8..11)
        addParam(mpc::logParam  ("attack",        "Attack",     0.5f,  100.0f,   5.0f, "ms", 1));
        addParam(mpc::logParam  ("release",       "Release",    5.0f, 1000.0f,  60.0f, "ms", 0));
        addParam(mpc::floatParam("sibilance",     "Sibilance",  0.0f,  100.0f,  25.0f, "%",  0));
        addParam(mpc::choiceParam("sib_mode",     "Sib Mode", { "Noise", "Dry HP" }, 0));

        // Block 4: Internal Carrier Pitch & Chord (Params 12..15)
        addParam(mpc::intParam   ("carrier_note",   "Root",     24,   84,  48, ""));
        addParam(mpc::choiceParam("carrier_chord",  "Chord",
                 { "Unison", "Octave", "5th", "Minor", "Major", "Min7", "Maj7", "Sus4" }, 3));
        addParam(mpc::floatParam ("carrier_fine",   "Fine",   -50.0f, 50.0f,  0.0f, "ct", 0));
        addParam(mpc::floatParam ("carrier_detune", "Detune",   0.0f, 100.0f, 25.0f, "%",  0));

        // Block 5: Internal Carrier Tone (Params 16..19)
        addParam(mpc::choiceParam("carrier_wave",   "Wave",   { "Saw", "Pulse", "Saw+Pls", "Super" }, 0));
        addParam(mpc::floatParam ("carrier_pw",     "Pulse W", 10.0f,  90.0f, 50.0f, "%",  0));
        addParam(mpc::floatParam ("carrier_sub",    "Sub",      0.0f, 100.0f, 30.0f, "%",  0));
        addParam(mpc::floatParam ("carrier_noise",  "Noise",    0.0f, 100.0f,  5.0f, "%",  0));

        // Precompute geometric analysis frequencies, base Q, and vocal formant pre-emphasis gains
        const float ratio = std::pow(kMaxFreqHz / kMinFreqHz, 1.0f / (float)(kNumBands - 1));
        const float sqrtR = std::sqrt(ratio);
        baseFracBW_ = sqrtR - (1.0f / sqrtR); // d_base = 1 / Q_base
        for (int k = 0; k < kNumBands; ++k)
        {
            const float fc = kMinFreqHz * std::pow(ratio, (float)k);
            analysisFreqs_[k] = fc;

            // Band gain compensation:
            //   - Compensates for 16-band energy split, rectifier 2/pi mean, and 0.5 linear pan factor.
            //   - Applies classic vocal formant pre-emphasis (+3 dB/oct above 350 Hz, gentle sub-150 Hz tame)
            //     so 1..5 kHz vowel/consonant formants articulate clearly instead of getting buried by low end.
            float tilt = 1.0f;
            if (fc < 150.0f)
                tilt = 0.70f;
            else if (fc > 350.0f)
                tilt = std::min(2.6f, std::pow(fc / 350.0f, 0.45f));
            bandGain_[k] = 4.5f * tilt;
        }

        // 32 gain-staged factory presets (order matches ParamIndex 0..19)
        // Fields: vol, mode, mix, makeup, formant, bandW, width, freeze,
        //         atk, rel, sib, sibMode, root, chord, fine, detune, wave, pw, sub, noise
        //
        // Core 0..7 (original order preserved for project compatibility)
        addProgram("Init Submix L->R",     {  0.0f, 0, 100,  6.0f,   0.0f, 1.00f,  50, 0,  5.0f,  60.0f, 25, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("Classic Robot (Int)",  {  0.0f, 2, 100,  5.5f,   0.0f, 1.00f,  40, 0,  3.0f,  45.0f, 35, 0, 48, 0, 0, 20, 0, 50, 40,  10 });
        addProgram("Lush Minor Pad",       { -1.0f, 2, 100,  5.0f,   2.0f, 1.15f,  85, 0, 15.0f, 180.0f, 20, 0, 48, 5, 0, 35, 3, 50, 25,   5 });
        addProgram("Tight Drum Talk",      {  0.0f, 0, 100,  6.0f,   0.0f, 0.85f,  60, 0,  1.0f,  25.0f, 15, 0, 36, 2, 0, 15, 1, 50, 50,   0 });
        addProgram("Monster Bass",         { -0.5f, 2, 100,  5.5f,  -7.0f, 1.00f,  25, 0,  4.0f,  70.0f, 15, 0, 36, 1, 0, 20, 2, 35, 70,   0 });
        addProgram("Chipmunk Choir",       { -0.5f, 0, 100,  6.0f,   8.0f, 0.90f,  90, 0,  8.0f,  90.0f, 30, 0, 60, 4, 0, 30, 3, 50, 10,   5 });
        addProgram("Whisper Ghost",        { -1.0f, 2,  90,  6.0f,   3.0f, 1.30f, 100, 0, 12.0f, 250.0f, 55, 0, 48, 7, 0, 25, 1, 50,  0,  85 });
        addProgram("Submix Reverse R->L",  {  0.0f, 1, 100,  6.0f,   0.0f, 1.00f,  50, 0,  5.0f,  60.0f, 25, 0, 48, 3, 0, 25, 0, 50, 30,   5 });

        // External Submix (L->R) vocal, synth & percussion specialties (8..15)
        addProgram("L->R Crisp Pop Vocal", {  0.0f, 0, 100,  6.5f,   1.5f, 0.90f,  65, 0,  2.0f,  40.0f, 35, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Warm Analog",     {  0.0f, 0, 100,  5.5f,  -1.0f, 1.25f,  45, 0, 10.0f, 110.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Daft Funk",       {  0.0f, 0, 100,  7.5f,   2.0f, 0.75f,  30, 0,  1.5f,  35.0f, 40, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Deep Baritone",   {  0.0f, 0, 100,  6.5f,  -5.5f, 1.05f,  20, 0,  6.0f,  80.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Ethereal Choir",  { -1.0f, 0, 100,  5.5f,   3.0f, 1.35f, 100, 0, 25.0f, 320.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Glassy Metallic", { -0.5f, 0, 100,  8.5f,   4.0f, 0.35f,  90, 0,  4.0f, 120.0f, 25, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Percussive Chop", {  0.0f, 0, 100,  7.0f,   0.0f, 0.80f,  55, 0,  0.5f,  15.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("L->R Parallel Glue",   {  0.0f, 0,  55,  6.0f,   2.5f, 1.10f,  80, 0,  5.0f,  75.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,   5 });

        // Internal Carrier: classic vocoders & musical chords (16..23)
        addProgram("Int: C3 Electro Saw",  {  0.0f, 2, 100,  6.0f,   0.0f, 0.80f,  20, 0,  2.0f,  35.0f, 40, 0, 48, 0, 0, 12, 0, 50, 35,   8 });
        addProgram("Int: A2 Dark Min7",    { -1.0f, 2, 100,  5.0f,  -1.0f, 1.15f,  85, 0, 12.0f, 160.0f, 20, 0, 45, 5, 0, 40, 3, 50, 30,   5 });
        addProgram("Int: F2 Warm Maj7",    { -1.0f, 2, 100,  5.0f,   1.0f, 1.20f,  90, 0, 18.0f, 220.0f, 20, 0, 41, 6, 0, 30, 2, 35, 25,   5 });
        addProgram("Int: D3 5th Power",    {  0.0f, 2, 100,  5.5f,   0.5f, 0.95f,  55, 0,  4.0f,  55.0f, 30, 0, 50, 2, 0, 30, 3, 50, 35,   5 });
        addProgram("Int: E2 Acid Pulse",   {  0.0f, 2, 100,  6.5f,   1.0f, 0.75f,  35, 0,  3.0f,  40.0f, 35, 0, 40, 1, 0, 18, 1, 18, 50,   5 });
        addProgram("Int: G3 Bright Major", { -1.0f, 2, 100,  5.0f,   2.5f, 1.10f,  95, 0, 10.0f, 140.0f, 25, 0, 55, 4, 0, 35, 3, 50, 15,   5 });
        addProgram("Int: C3 Sus4 Tension", { -1.0f, 2, 100,  5.0f,   0.0f, 1.20f, 100, 0, 20.0f, 280.0f, 20, 0, 48, 7, 0, 45, 2, 42, 20,   8 });
        addProgram("Int: G2 Sub Growl",    {  0.0f, 2, 100,  6.0f,  -5.0f, 0.95f,  15, 0,  3.0f,  50.0f, 20, 0, 43, 0, 0, 15, 2, 30, 90,   5 });

        // Creative, FX, drums & reverse submix (24..31)
        addProgram("Int: C4 Angel Voices", { -1.0f, 2, 100,  5.0f,   4.5f, 1.15f, 100, 0, 16.0f, 240.0f, 25, 0, 60, 6, 0, 35, 3, 50,  0,   8 });
        addProgram("Int: C2 Cyber Demon",  { -0.5f, 2, 100,  6.0f, -11.0f, 0.90f,  35, 0,  4.0f,  75.0f, 20, 0, 36, 2, 0, 25, 2, 28, 85,  20 });
        addProgram("Int: Breath & Wind",   { -1.0f, 2, 100,  6.5f,   2.0f, 1.40f, 100, 0, 25.0f, 350.0f, 70, 0, 48, 0, 0, 10, 1, 50,  0, 100 });
        addProgram("Int: Drum Resonator",  {  0.0f, 2, 100,  7.0f,   0.0f, 0.65f,  70, 0,  0.8f,  30.0f, 45, 0, 38, 3, 0, 22, 0, 50, 40,   0 });
        addProgram("Int: Metallic Bell",   { -0.5f, 2, 100,  8.5f,   6.0f, 0.30f,  90, 0,  3.0f, 260.0f, 20, 0, 52, 7, 0, 15, 1, 15,  0,   5 });
        addProgram("Int: Lo-Fi Radio Bot", {  0.0f, 2, 100,  7.5f,   1.5f, 0.55f,  10, 0,  2.5f,  35.0f, 45, 1, 45, 0, 0,  8, 1, 25, 20,  15 });
        addProgram("R->L Crisp Pop Vocal", {  0.0f, 1, 100,  6.5f,   1.5f, 0.90f,  65, 0,  2.0f,  40.0f, 35, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
        addProgram("R->L Ethereal Choir",  { -1.0f, 1, 100,  5.5f,   3.0f, 1.35f, 100, 0, 25.0f, 320.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,   5 });
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        char buf[32];
        if (index == kOutputVol && plain <= -59.9f)
        {
            out = "-inf dB";
            return true;
        }
        if (index == kCarrierNote)
        {
            static const char* kNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            int note = mpc::clamp((int)std::lround(plain), 0, 127);
            int oct  = (note / 12) - 1;
            std::snprintf(buf, sizeof(buf), "%s%d", kNames[note % 12], oct);
            out = buf;
            return true;
        }
        if (index == kMakeupGain)
        {
            std::snprintf(buf, sizeof(buf), "+%.1f dB", (double)plain);
            out = buf;
            return true;
        }
        if (index == kFormant)
        {
            std::snprintf(buf, sizeof(buf), "%+.1f st", (double)plain);
            out = buf;
            return true;
        }
        if (index == kCarrierFine)
        {
            std::snprintf(buf, sizeof(buf), "%+d ct", (int)std::lround(plain));
            out = buf;
            return true;
        }
        return false;
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = (float)mpc::clamp(sampleRate, 8000.0, 192000.0);

        // Configure parameter smoothers (evaluated at control rate sr / kCtrlBlock)
        const double ctrlRate = (double)sr_ / (double)kCtrlBlock;
        smOutGain_.setTime(10.0f, ctrlRate);
        smMix_.setTime(10.0f, ctrlRate);
        smMakeup_.setTime(10.0f, ctrlRate);
        smFormant_.setTime(15.0f, ctrlRate);
        smBandW_.setTime(15.0f, ctrlRate);
        smWidth_.setTime(10.0f, ctrlRate);
        smSib_.setTime(10.0f, ctrlRate);
        smRoot_.setTime(5.0f, ctrlRate);
        smDetune_.setTime(10.0f, ctrlRate);
        smPW_.setTime(10.0f, ctrlRate);
        smSub_.setTime(10.0f, ctrlRate);
        smNoise_.setTime(10.0f, ctrlRate);

        // Fixed 4th-order sibilance HPF, noise shaper HPF, and fast envelope coefficients (2 ms atk / 18 ms rel)
        sibHpf_.set(kSibFreqHz, sr_);
        sibNoiseHpf_.set(7200.0f, sr_);
        sibAlphaA_ = 1.0f - std::exp(-1.0f / (0.002f * sr_));
        sibAlphaR_ = 1.0f - std::exp(-1.0f / (0.018f * sr_));
        sibGateAlpha_ = 1.0f - std::exp(-1.0f / (0.005f * sr_));

        // Modulator DC/rumble blocker (~80 Hz 1-pole HPF), AGC envelope (15 ms atk / 180 ms rel),
        // and 2nd-stage envelope post-smoother (3.5 ms, removes low-band audio-rate ripple)
        modHpCoeff_   = std::exp(-2.0f * mpc::dsp::kPi * 80.0f / sr_);
        modAgcAlphaA_ = 1.0f - std::exp(-1.0f / (0.015f * sr_));
        modAgcAlphaR_ = 1.0f - std::exp(-1.0f / (0.180f * sr_));
        envSmoothAlpha_ = 1.0f - std::exp(-1.0f / (0.0035f * sr_));

        // Mode switch crossfade step (~5 ms)
        modeFadeStep_ = 1.0f / std::max(1.0f, 0.005f * sr_);

        // Prepare internal carrier oscillators
        for (int i = 0; i < 8; ++i)
            osc_[i].setSampleRate(sr_);
        subOsc_.setSampleRate(sr_);
        subOsc_.setWave(mpc::dsp::Wave::Square);
        subOsc_.setPulseWidth(0.5f);

        // Force full coefficient refresh on next block
        lastBandW_   = -1.0f;
        lastFormant_ = -999.0f;
        lastWidth_   = -1.0f;
        lastAttack_  = -1.0f;
        lastRelease_ = -1.0f;
        lastCarPitch_  = -999.0f;
        lastCarChord_  = -1;
        lastCarDetune_ = -1.0f;
        lastCarWave_   = -1;

        reset();
    }

    void reset() override
    {
        analysisBank_.reset();
        synthesisBank_.reset();
        std::memset(env_, 0, sizeof(env_));
        std::memset(envSmooth_, 0, sizeof(envSmooth_));
        modHpX1_ = 0.0f;
        modHpY1_ = 0.0f;
        modAgcEnv_ = 0.0f;
        sibHpf_.reset();
        sibNoiseHpf_.reset();
        sibEnv_ = 0.0f;
        sibGateSmooth_ = 0.0f;
        sibNoise_.reseed(0x51B1A4CEu);
        carNoise_.reseed(0xCA771E75u);

        // Deterministic staggered initial phases to avoid initial coherent spike
        for (int i = 0; i < 8; ++i)
            osc_[i].resetPhase((float)i * 0.137f);
        subOsc_.resetPhase(0.0f);

        // Snap smoothers to current parameters
        smOutGain_.snap(volToGain(get(kOutputVol)));
        smMix_.snap(get(kMix) * 0.01f);
        smMakeup_.snap(mpc::dsp::dbToGain(get(kMakeupGain)));
        smFormant_.snap(get(kFormant));
        smBandW_.snap(get(kBandwidth));
        smWidth_.snap(get(kWidth) * 0.01f);
        smSib_.snap(get(kSibilance) * 0.01f);
        smRoot_.snap(get(kCarrierNote) + get(kCarrierFine) * 0.01f);
        smDetune_.snap(get(kCarrierDetune) * 0.01f);
        smPW_.snap(get(kCarrierPW) * 0.01f);
        smSub_.snap(get(kCarrierSub) * 0.01f);
        smNoise_.snap(get(kCarrierNoise) * 0.01f);

        activeMode_ = mpc::clamp(getInt(kInputMode), 0, 2);
        modeFade_   = 1.0f;
        blocksSinceReset_ = 0;

        // Immediately compute valid coefficients for current snapped state
        updateControlBlock();
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int nFrames = ctx.numFrames;
        if (nFrames <= 0 || ctx.numOutputs < 2 || !ctx.outputs[0] || !ctx.outputs[1])
            return;

        const float* inL = (ctx.numInputs > 0 && ctx.inputs && ctx.inputs[0]) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.numInputs > 1 && ctx.inputs && ctx.inputs[1]) ? ctx.inputs[1] : inL;
        float* outL = ctx.outputs[0];
        float* outR = ctx.outputs[1];

        ++blocksSinceReset_;

        int offset = 0;
        while (offset < nFrames)
        {
            const int subLen = (nFrames - offset < kCtrlBlock) ? (nFrames - offset) : kCtrlBlock;
            updateControlBlock();

            const int  mode    = activeMode_;
            const bool freeze  = getBool(kFreeze);
            const int  sibMode = mpc::clamp(getInt(kSibMode), 0, 1);
            const int  carWave = mpc::clamp(getInt(kCarrierWave), 0, 3);
            const int  carChord = mpc::clamp(getInt(kCarrierChord), 0, 7);
            const int  numVoices = kChords[carChord].count;
            const float voiceNorm = (numVoices == 4) ? 0.50f : ((numVoices == 3) ? 0.57735027f : 0.70710678f);

            const float outGain = smOutGain_.value();
            const float mix     = smMix_.value();
            const float dryMix  = 1.0f - mix;
            const float makeup  = smMakeup_.value();
            const float sibAmt  = smSib_.value();
            const float subAmt  = smSub_.value();
            const float noiAmt  = smNoise_.value();
            const float alphaA  = envAlphaA_;
            const float alphaR  = envAlphaR_;

            for (int i = 0; i < subLen; ++i)
            {
                const int idx = offset + i;
                // Read inputs first (in-place safe)
                const float xL = inL ? inL[idx] : 0.0f;
                const float xR = inR ? inR[idx] : 0.0f;

                // SYS-01: Input Routing Matrix
                float xMod = 0.0f;
                float xCar = 0.0f;
                float dryL = xL;
                float dryR = xR;

                if (mode == 0) // L->R
                {
                    xMod = xL;
                    xCar = xR;
                    dryL = xL;
                    dryR = xL;
                }
                else if (mode == 1) // R->L
                {
                    xMod = xR;
                    xCar = xL;
                    dryL = xR;
                    dryR = xR;
                }
                else // Internal Carrier (SYS-06)
                {
                    xMod = 0.5f * (xL + xR);
                    dryL = xL;
                    dryR = xR;

                    float oscSum = 0.0f;
                    if (carWave == 2) // Saw+Pls
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += 0.5f * (osc_[v].process() + osc_[v + 4].process());
                    }
                    else if (carWave == 3) // Super (dual detuned saws per voice)
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += 0.5f * (osc_[v].process() + osc_[v + 4].process());
                    }
                    else // Saw or Pulse
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += osc_[v].process();
                    }

                    xCar = oscSum * voiceNorm
                         + 0.5f * subAmt * subOsc_.process()
                         + 0.4f * noiAmt * carNoise_.process();
                }

                // Mode-switch click guard (5 ms fade-in after switching modes)
                if (modeFade_ < 1.0f)
                {
                    modeFade_ += modeFadeStep_;
                    if (modeFade_ > 1.0f) modeFade_ = 1.0f;
                }

                // Modulator conditioning: 80 Hz DC/rumble blocker + soft noise-gated AGC
                const float xModHp = modHpCoeff_ * (modHpY1_ + xMod - modHpX1_);
                modHpX1_ = xMod;
                modHpY1_ = xModHp;

                const float modAbs = std::fabs(xModHp);
                const float agcAlpha = (modAbs > modAgcEnv_) ? modAgcAlphaA_ : modAgcAlphaR_;
                modAgcEnv_ += agcAlpha * (modAbs - modAgcEnv_);
                if (modAgcEnv_ < kEnvFloor) modAgcEnv_ = 0.0f;

                // Noise-gated leveling: silence below -50 dBFS stays at 1.0x (never boosts room noise);
                // active vocal smoothly levels toward 0.35 nominal so quiet & loud syllables vocode evenly.
                const float agcGate = mpc::clamp((modAgcEnv_ - 0.003f) / 0.012f, 0.0f, 1.0f);
                const float rawAgcGain = mpc::clamp(0.35f / std::max(modAgcEnv_, 0.04f), 0.5f, 6.0f);
                const float modLevelGain = 1.0f + agcGate * (rawAgcGain - 1.0f);
                const float xModNorm = xModHp * modLevelGain;

                // SYS-02: Analysis Filter Bank (16x 4th-order TPT SVF)
                float yMod[kNumBands];
                analysisBank_.processSample(xModNorm, yMod);

                // SYS-03: 2-Stage Asymmetric Envelope Followers + Freeze
                if (!freeze)
                {
                    for (int k = 0; k < kNumBands; ++k)
                    {
                        const float m = std::fabs(yMod[k]);
                        const float prev = env_[k];
                        const float a = (m > prev) ? alphaA : alphaR;
                        float next = prev + a * (m - prev);
                        if (next < kEnvFloor) next = 0.0f;
                        env_[k] = next;

                        // 2nd-stage 3.5 ms smoother removes low-band audio-rate rectifier ripple
                        float sm = envSmooth_[k] + envSmoothAlpha_ * (next - envSmooth_[k]);
                        if (sm < kEnvFloor) sm = 0.0f;
                        envSmooth_[k] = sm;
                    }
                }

                // SYS-04: Unvoiced Sibilance Path (4th-order 6.5 kHz HPF + Voiced/Unvoiced Gate)
                float uSib = 0.0f;
                if (sibAmt > 1.0e-5f)
                {
                    // Use pre-AGC modulator (xModHp) so quiet breaths/room hiss never get boosted into shaker noise
                    const float xHp = sibHpf_.process(xModHp);
                    if (!freeze)
                    {
                        const float mSib = std::fabs(xHp);
                        const float aSib = (mSib > sibEnv_) ? sibAlphaA_ : sibAlphaR_;
                        sibEnv_ += aSib * (mSib - sibEnv_);
                        if (sibEnv_ < kEnvFloor) sibEnv_ = 0.0f;
                    }

                    // Estimate voiced energy from low-mid bands (1..6, ~133..750 Hz) and require a real
                    // sibilant level above noise floor (0.015) so breaths/transients don't trigger shaker bursts.
                    const float voicedEnergy = (envSmooth_[1] + envSmooth_[2] + envSmooth_[3]
                                              + envSmooth_[4] + envSmooth_[5] + envSmooth_[6]) * (1.0f / 6.0f);
                    const float sibLevelGate = mpc::clamp((sibEnv_ - 0.012f) / 0.025f, 0.0f, 1.0f);
                    const float sibRatio = sibEnv_ / (sibEnv_ + 1.5f * voicedEnergy + 0.02f);
                    const float rawGate  = sibLevelGate * mpc::clamp((sibRatio - 0.35f) * 2.5f, 0.0f, 1.0f);
                    sibGateSmooth_ += sibGateAlpha_ * (rawGate - sibGateSmooth_);
                    if (sibGateSmooth_ < kEnvFloor) sibGateSmooth_ = 0.0f;

                    if (sibMode == 0) // High-passed air noise gated by unvoiced detector (zero raw vocal bleed)
                    {
                        const float hpNoise = sibNoiseHpf_.process(sibNoise_.process());
                        uSib = sibAmt * sibEnv_ * sibGateSmooth_ * hpNoise * 0.85f;
                    }
                    else // Unvoiced-gated 24 dB/oct Dry HP consonant air (muted when frozen)
                    {
                        uSib = freeze ? 0.0f : (sibAmt * sibGateSmooth_ * xHp * 0.30f);
                    }
                }

                // SYS-05: Synthesis Filter Bank + Formant-Weighted Envelopes + (-1)^k Polarity + Stereo Pan
                float yCar[kNumBands];
                synthesisBank_.processSample(xCar, yCar);

                float sumL = 0.0f;
                float sumR = 0.0f;
                for (int k = 0; k < kNumBands; ++k)
                {
                    const float sign = (k & 1) ? -1.0f : 1.0f;
                    // Formant-weighted envelope with soft per-band ceiling so single resonances don't clip
                    const float rawEnv = envSmooth_[k] * bandGain_[k];
                    const float gBand  = rawEnv / (1.0f + 0.35f * rawEnv);
                    const float z = sign * gBand * yCar[k];
                    sumL += panL_[k] * z;
                    sumR += panR_[k] * z;
                }

                // SYS-07: Makeup Gain -> Independent Sibilance Inject -> Pade Soft Clipper -> Dry/Wet -> Master Vol
                const float wetL = padeSat(makeup * sumL + uSib) * modeFade_;
                const float wetR = padeSat(makeup * sumR + uSib) * modeFade_;

                outL[idx] = outGain * (dryMix * dryL + mix * wetL);
                outR[idx] = outGain * (dryMix * dryR + mix * wetR);
            }

            offset += subLen;
        }
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "Vocoder";
        info.vendor       = "PhilippeBack";
        info.uniqueId     = MPC_FOURCC('V','o','c','1');
        info.version      = 1100;
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.wantsMidi    = false;
        info.sendsMidi    = false;
        info.tailSamples  = 44100;
        return info;
    }

    static float volToGain(float dB)
    {
        return (dB <= -59.9f) ? 0.0f : mpc::dsp::dbToGain(dB);
    }

    void updateControlBlock()
    {
        // Track mode switches for click-free fade-in
        const int targetMode = mpc::clamp(getInt(kInputMode), 0, 2);
        if (targetMode != activeMode_)
        {
            activeMode_ = targetMode;
            modeFade_   = 0.0f;
        }

        // Advance control-rate parameter smoothers
        smOutGain_.setTarget(volToGain(get(kOutputVol)));   smOutGain_.process();
        smMix_.setTarget(get(kMix) * 0.01f);                smMix_.process();
        smMakeup_.setTarget(mpc::dsp::dbToGain(get(kMakeupGain))); smMakeup_.process();
        smFormant_.setTarget(get(kFormant));                smFormant_.process();
        smBandW_.setTarget(get(kBandwidth));                smBandW_.process();
        smWidth_.setTarget(get(kWidth) * 0.01f);            smWidth_.process();
        smSib_.setTarget(get(kSibilance) * 0.01f);          smSib_.process();
        smRoot_.setTarget(get(kCarrierNote) + get(kCarrierFine) * 0.01f); smRoot_.process();
        smDetune_.setTarget(get(kCarrierDetune) * 0.01f);   smDetune_.process();
        smPW_.setTarget(get(kCarrierPW) * 0.01f);           smPW_.process();
        smSub_.setTarget(get(kCarrierSub) * 0.01f);         smSub_.process();
        smNoise_.setTarget(get(kCarrierNoise) * 0.01f);     smNoise_.process();

        // Update Analysis & Synthesis SVF coefficients only when changed
        const float bandW   = smBandW_.value();
        const float formant = smFormant_.value();
        const bool  bwDirty = std::fabs(bandW - lastBandW_) > 1.0e-5f;
        const bool  fmDirty = std::fabs(formant - lastFormant_) > 1.0e-5f;

        if (bwDirty)
        {
            lastBandW_ = bandW;
            const float dBP = bandW * baseFracBW_;
            analysisBank_.updateCoeffs(analysisFreqs_, sr_, dBP);
        }

        if (bwDirty || fmDirty)
        {
            lastFormant_ = formant;
            const float sigma = std::pow(2.0f, formant / 12.0f);
            float synFreqs[kNumBands];
            for (int k = 0; k < kNumBands; ++k)
                synFreqs[k] = analysisFreqs_[k] * sigma;
            const float dBP = bandW * baseFracBW_;
            synthesisBank_.updateCoeffs(synFreqs, sr_, dBP);
        }

        // Update envelope follower time constants only when changed
        const float atkMs = get(kAttack);
        const float relMs = get(kRelease);
        if (std::fabs(atkMs - lastAttack_) > 1.0e-4f)
        {
            lastAttack_ = atkMs;
            envAlphaA_  = 1.0f - std::exp(-1.0f / (atkMs * 0.001f * sr_));
        }
        if (std::fabs(relMs - lastRelease_) > 1.0e-4f)
        {
            lastRelease_ = relMs;
            envAlphaR_   = 1.0f - std::exp(-1.0f / (relMs * 0.001f * sr_));
        }

        // Update odd/even linear pan gains (bands 0..2 anchored mono)
        const float width = smWidth_.value();
        if (std::fabs(width - lastWidth_) > 1.0e-5f)
        {
            lastWidth_ = width;
            for (int k = 0; k < kNumBands; ++k)
            {
                const float pk = (k < 3) ? 0.0f : (((k & 1) ? -1.0f : 1.0f) * width);
                panL_[k] = 0.5f * (1.0f + pk);
                panR_[k] = 0.5f * (1.0f - pk);
            }
        }

        // Update Internal Carrier oscillators only when in Internal mode
        if (activeMode_ == 2)
        {
            const float pitch  = smRoot_.value();
            const int   chord  = mpc::clamp(getInt(kCarrierChord), 0, 7);
            const float detune = smDetune_.value();
            const int   wave   = mpc::clamp(getInt(kCarrierWave), 0, 3);
            const float pw     = smPW_.value();

            const bool waveDirty = (wave != lastCarWave_);
            if (waveDirty)
            {
                lastCarWave_ = wave;
                if (wave == 0) // Saw
                {
                    for (int v = 0; v < 4; ++v) osc_[v].setWave(mpc::dsp::Wave::Saw);
                }
                else if (wave == 1) // Pulse
                {
                    for (int v = 0; v < 4; ++v) osc_[v].setWave(mpc::dsp::Wave::Square);
                }
                else if (wave == 2) // Saw+Pls
                {
                    for (int v = 0; v < 4; ++v)
                    {
                        osc_[v].setWave(mpc::dsp::Wave::Saw);
                        osc_[v + 4].setWave(mpc::dsp::Wave::Square);
                    }
                }
                else // Super (8 saws)
                {
                    for (int v = 0; v < 8; ++v) osc_[v].setWave(mpc::dsp::Wave::Saw);
                }
            }

            if (wave == 1 || wave == 2)
            {
                for (int v = 0; v < 4; ++v)
                {
                    osc_[v].setPulseWidth(pw);
                    osc_[v + 4].setPulseWidth(pw);
                }
            }

            const bool pitchDirty = waveDirty
                                 || std::fabs(pitch - lastCarPitch_) > 1.0e-4f
                                 || chord != lastCarChord_
                                 || std::fabs(detune - lastCarDetune_) > 1.0e-4f;
            if (pitchDirty)
            {
                lastCarPitch_  = pitch;
                lastCarChord_  = chord;
                lastCarDetune_ = detune;

                const ChordDef& cd = kChords[chord];
                const float rootHz = mpc::noteToHz(pitch);
                subOsc_.setFrequency(0.5f * rootHz);

                for (int v = 0; v < cd.count; ++v)
                {
                    const float normIdx = (cd.count > 1)
                        ? (2.0f * (float)v / (float)(cd.count - 1) - 1.0f)
                        : 0.0f;
                    const float spreadSt = detune * 0.35f * normIdx;
                    const float noteA = pitch + (float)cd.semis[v] + spreadSt;
                    osc_[v].setFrequency(mpc::noteToHz(noteA));

                    // Secondary oscillator pair (for Super detune or Saw+Pls)
                    const float superOffset = (wave == 3) ? (0.06f + detune * 0.22f) : (detune * 0.08f);
                    osc_[v + 4].setFrequency(mpc::noteToHz(noteA + superOffset));
                }
            }
        }
    }

    // Filter banks & envelope state (L1d hot set)
    SVFBank16 analysisBank_;
    SVFBank16 synthesisBank_;
    alignas(16) float analysisFreqs_[kNumBands] = {};
    alignas(16) float bandGain_[kNumBands] = {};
    alignas(16) float env_[kNumBands] = {};
    alignas(16) float envSmooth_[kNumBands] = {};
    alignas(16) float panL_[kNumBands] = {};
    alignas(16) float panR_[kNumBands] = {};

    // Modulator conditioning (80 Hz rumble HPF + noise-gated AGC + 2nd-stage env smoother)
    float modHpCoeff_     = 0.988f;
    float modHpX1_        = 0.0f;
    float modHpY1_        = 0.0f;
    float modAgcEnv_      = 0.0f;
    float modAgcAlphaA_   = 0.0015f;
    float modAgcAlphaR_   = 0.00012f;
    float envSmoothAlpha_ = 0.0065f;

    // Sibilance path
    SingleSVFHP4       sibHpf_;
    SingleSVFHP2       sibNoiseHpf_;
    float              sibEnv_        = 0.0f;
    float              sibGateSmooth_ = 0.0f;
    float              sibGateAlpha_  = 0.0045f;
    float              sibAlphaA_     = 0.02f;
    float              sibAlphaR_     = 0.001f;
    mpc::dsp::WhiteNoise sibNoise_{ 0x51B1A4CEu };

    // Internal carrier (up to 4 chord voices x 2 oscs + sub + noise)
    mpc::dsp::PolyBlepOsc osc_[8];
    mpc::dsp::PolyBlepOsc subOsc_;
    mpc::dsp::WhiteNoise  carNoise_{ 0xCA771E75u };

    // Parameter smoothers
    mpc::dsp::Smoother smOutGain_, smMix_, smMakeup_;
    mpc::dsp::Smoother smFormant_, smBandW_, smWidth_, smSib_;
    mpc::dsp::Smoother smRoot_, smDetune_, smPW_, smSub_, smNoise_;

    // Cached control-rate values & dirty trackers
    float sr_           = 44100.0f;
    float baseFracBW_   = 0.28878f;
    float envAlphaA_    = 0.01f;
    float envAlphaR_    = 0.001f;
    float lastBandW_    = -1.0f;
    float lastFormant_  = -999.0f;
    float lastWidth_    = -1.0f;
    float lastAttack_   = -1.0f;
    float lastRelease_  = -1.0f;
    float lastCarPitch_ = -999.0f;
    int   lastCarChord_ = -1;
    float lastCarDetune_= -1.0f;
    int   lastCarWave_  = -1;

    int   activeMode_       = 0;
    float modeFade_         = 1.0f;
    float modeFadeStep_     = 0.005f;
    uint32_t blocksSinceReset_ = 0;
};

MPC_PLUGIN_ENTRY(VocoderPlugin)
