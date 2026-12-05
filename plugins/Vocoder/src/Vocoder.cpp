// Vocoder.cpp - Cylon 16-Band 4th-Order TPT SVF Channel Vocoder v2.0.0
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   Stereo In (L, R)
//     -> [SYS-01] Input Routing Matrix:
//          Mode 0 (L->R):     Mod = L,           Car = R,               Dry = (L, L)
//          Mode 1 (R->L):     Mod = R,           Car = L,               Dry = (R, R)
//          Mode 2 (Internal): Mod = 0.5*(L + R), Car = 4-Voice Synth,   Dry = (L, R)
//          Mode 3 (Self):     Mod = 0.5*(L + R), Car = 0.5*(L + R),     Dry = (L, R)
//     -> Modulator Conditioning: 80 Hz Rumble HPF -> Soft Noise Gate -> Noise-Gated AGC
//        + 4x-Decimated Pitch Tracker (Free/Chromatic/Minor/Major/Diat Min/Diat Maj)
//        + 4-Chord Progression Stepper (Bar-Synced or Phrase/Gate-Triggered)
//     -> Carrier Exciter: Asymmetric Soft-Saturation Drive (adds upper harmonics to dark carriers)
//     -> [SYS-02] Analysis Bank: 16x 4th-order cascaded Cytomic TPT SVF (100..7500 Hz)
//     -> [SYS-03] Band-Scaled 2-Stage Asymmetric Envelopes + Smooth 45 ms Freeze Crossfade
//     -> [SYS-04] Unvoiced Sibilance (4th-order 6.5 kHz HPF) + Plosive Transient Detector (2.4 kHz BP)
//     -> [SYS-05] Synthesis Bank (Formant + Tempo-Synced LFO) + Band Routing Matrix
//                 + Envelope Depth + Spectral Tilt + (-1)^k Polarity
//                 + Odd/Even Stereo Pan + Tempo-Synced Cylon Visor Pan (Bands 0..2 mono-anchored)
//                 + Broadband Sub-Oscillator (outside filter bank, phase-pure mono)
//     -> [SYS-07] Makeup Gain + Sibilance/Plosives -> Pade Soft Clipper
//     -> [SYS-08] Cylon Ring Modulator -> Rhythmic Stutter Chopper -> VP-330 Ensemble (180 Hz wet HPF)
//     -> Dry/Wet Mix -> Master Output Volume (Param 0)
//
// Performance Macros (MACROS tab, Params 34..41):
//   Parameter-level projection from shadow baseValues_[] (process() never reads kMacro*).
//   Bidirectional updateBaseFromTarget() + "VOCB" extra-state chunk persistence.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/noise.h"
#include "dsp/oscillator.h"
#include "dsp/smoother.h"
#include "VocoderFX.h"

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
    // Original v1.0 / v1.1 ABI (0..19)
    kOutputVol = 0,     // Master output level (-60..+6 dB, harmless host-nudge param)
    kInputMode,         // 0: L->R, 1: R->L, 2: Internal, 3: Self
    kMix,               // Dry/Wet mix (0..100 %)
    kMakeupGain,        // Band-sum makeup gain (0..18 dB)
    kFormant,           // Synthesis bank formant shift (-12..+12 st)
    kBandwidth,         // Filter Q bandwidth multiplier gamma (0.25..2.50x)
    kWidth,             // Odd/even stereo width (0..100 %, bands 0..2 mono-anchored)
    kFreeze,            // Spectral envelope freeze (Off / On, 45 ms smooth crossfade)
    kAttack,            // Envelope follower attack time (0.5..100 ms, log, band-scaled floor)
    kRelease,           // Envelope follower release time (5..1000 ms, log, band-scaled floor)
    kSibilance,         // Unvoiced consonant + plosive clarity amount (0..100 %)
    kSibMode,           // 0: Noise (env-gated air), 1: Dry HP (gated 24 dB/oct HP)
    kCarrierNote,       // Internal carrier root / scale tonic MIDI note (24..84, C1..C6)
    kCarrierChord,      // 0:Unison..7:Sus4, 8:Min9, 9:Dim7, 10:Phryg
    kCarrierFine,       // Internal carrier fine tune (-50..+50 ct)
    kCarrierDetune,     // Internal carrier voice detune spread (0..100 %)
    kCarrierWave,       // 0:Saw, 1:Pulse, 2:Saw+Pls, 3:Super, 4:Sync, 5:FM 2-Op
    kCarrierPW,         // Pulse width / Sync slave ratio / FM index (10..90 %)
    kCarrierSub,        // Broadband -1 oct sub level outside filter bank (0..100 %)
    kCarrierNoise,      // Internal carrier breath/noise level (0..100 %)

    // v1.2.0 DSP Features (20..33)
    kEnvDepth,          // Envelope depth / contrast (0..200 %)
    kSpecTilt,          // Spectral brightness tilt (-12..+12 dB)
    kModGate,           // Modulator noise gate threshold (-72..-12 dB)
    kBandMatrix,        // 0: Normal, 1: Reverse, 2: Odd/Even, 3: Scramble
    kCarDrive,          // Carrier harmonic exciter drive (0..100 %)
    kPitchTrack,        // 0:Off, 1:Free, 2:Chromatic, 3:Minor, 4:Major, 5:Diat Min, 6:Diat Maj
    kPitchGlide,        // Pitch tracker glide (0..250 ms)
    kLfoRate,           // 0:Off, 1:1/16, 2:1/8, 3:1/4, 4:1/2, 5:1 Bar, 6:2 Bars
    kLfoFormant,        // Tempo-synced LFO -> Formant (-12..+12 st)
    kLfoVibrato,        // Tempo-synced LFO -> Carrier Vibrato (0..100 ct)
    kEnsembleMode,      // 0:Off, 1:Soft, 2:Lush, 3:Deep (VP-330 BBD chorus + 180 Hz wet HPF)
    kEnsembleMix,       // Ensemble wet/dry mix (0..100 %)
    kRingModMix,        // Cylon Ring Modulator mix (0..100 %)
    kRingModFreq,       // Cylon Ring Modulator frequency (20..600 Hz, log)

    // v1.2.0 Performance Macros (34..41)
    kMacroCylon,        // 0..100 % — Classic metallic Cylon Centurion + stereo Visor Pan
    kMacroEnsemble,     // 0..100 % — Roland VP-330 lush 80s choir/strings
    kMacroClarity,      // 0..100 % — Pop vocal intelligibility & harmonic bite
    kMacroMonster,      // 0..100 % — Deep demonic formant & broadband sub bass
    kMacroAngel,        // 0..100 % — High ethereal wide choir
    kMacroWobble,       // 0..100 % — Tempo-synced formant + vibrato motion
    kMacroAlien,        // 0..100 % — EMS spectral scramble + resonant ring
    kMacroChop,         // 0..100 % — Tempo-synced rhythmic stutter / chopper gate

    // v1.2.1 Rhythmic Stutter Chopper (42..43)
    kChopDepth,         // Tempo-synced stutter gate depth (0..100 %)
    kChopRate,          // 0: 1/4, 1: 1/8, 2: 1/16, 3: 1/8T, 4: 1/32

    // v2.0.0 Zero-MIDI Song Mode & Cylon Visor Scanner (44..46)
    kChordProg,         // 0:Off, 1..9: 4-chord progressions
    kProgAdvance,       // 0:1 Bar, 1:2 Bars, 2:4 Bars, 3:Phrase (Gate trigger), 4:2 Beats
    kVisorPan,          // Tempo-synced Cylon stereo visor pan sweep (0..100 %)

    kNumParams
};

struct ChordDef
{
    int count;
    int semis[4];
};

// Fixed semitone voicings (0..10)
static constexpr ChordDef kChords[11] = {
    { 2, { 0,  0,  0,  0 } }, // 0: Unison
    { 2, { 0, 12,  0,  0 } }, // 1: Octave
    { 2, { 0,  7,  0,  0 } }, // 2: 5th
    { 3, { 0,  3,  7,  0 } }, // 3: Minor
    { 3, { 0,  4,  7,  0 } }, // 4: Major
    { 4, { 0,  3,  7, 10 } }, // 5: Min7
    { 4, { 0,  4,  7, 11 } }, // 6: Maj7
    { 3, { 0,  5,  7,  0 } }, // 7: Sus4
    { 4, { 0,  3,  7, 14 } }, // 8: Min9 (dark lush 9th)
    { 4, { 0,  3,  6,  9 } }, // 9: Dim7 (sinister tension)
    { 3, { 0,  1,  7,  0 } }, // 10: Phryg (b2 + 5th Cylon sci-fi)
};

// Diatonic scale-step voicings (used when Pitch Trk is Diat Min or Diat Maj)
// Values are scale degrees above the sung note (0=root, 2=3rd, 4=5th, 6=7th, 7=octave, 8=9th, 9=10th)
static constexpr ChordDef kDiatonicChords[11] = {
    { 2, { 0,  0,  0,  0 } }, // 0: Unison
    { 2, { 0,  7,  0,  0 } }, // 1: Octave
    { 2, { 0,  4,  0,  0 } }, // 2: Diatonic 5th
    { 3, { 0,  2,  4,  0 } }, // 3: Diatonic Triad (i, ii°, III, iv, v, VI, VII)
    { 3, { 0,  4,  9,  0 } }, // 4: Open Spread Triad (1, 5, 10th — Imogen Heap style)
    { 4, { 0,  2,  4,  6 } }, // 5: Diatonic 7th (i7, iiø7, IIImaj7, ...)
    { 4, { 0,  2,  4,  8 } }, // 6: Diatonic Add9 (1, 3, 5, 9)
    { 3, { 0,  3,  4,  0 } }, // 7: Diatonic Sus4 (1, 4, 5)
    { 4, { 0,  2,  6,  8 } }, // 8: Diatonic 9th (1, 3, 7, 9)
    { 4, { 0,  2,  4,  6 } }, // 9: Diatonic 7th (falls back to fixed Dim7 if non-diatonic)
    { 3, { 0,  1,  4,  0 } }, // 10: Diatonic Cluster (1, 2, 5)
};

// Cycles per beat for kLfoRate (0=Off, 1=1/16, 2=1/8, 3=1/4, 4=1/2, 5=1 Bar, 6=2 Bars)
static constexpr float kLfoCyclesPerBeat[7] = {
    0.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f
};

// Cycles per beat for kChopRate (0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/32)
static constexpr float kChopCyclesPerBeat[5] = {
    1.0f, 2.0f, 4.0f, 3.0f, 8.0f
};

// Branchless Pade rational soft clipper (C1 at |x| = 3, unity slope at 0)
inline float padeSat(float x)
{
    if (x >= 3.0f)  return  1.0f;
    if (x <= -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Transparent post-FX soft ceiling: 100% linear below 0.85, smoothly approaches +/- 1.0 above 0.85
inline float softCeil(float x)
{
    const float ax = std::fabs(x);
    if (ax <= 0.85f) return x;
    const float over = ax - 0.85f;
    const float shaped = 0.85f + 0.15f * (over / (over + 0.15f));
    return (x >= 0.0f) ? shaped : -shaped;
}

// 16-band Structure-of-Arrays (SoA) 4th-order cascaded Cytomic TPT SVF bank.
struct alignas(16) SVFBank16
{
    float a1[kNumBands];
    float a2[kNumBands];
    float a3[kNumBands];
    float d[kNumBands];

    float s1_a[kNumBands];
    float s2_a[kNumBands];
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

    inline void processSample(float x, float* out)
    {
        // Band 0: LP4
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

        // Bands 1..14: BP4 (0 dB peak normalized: y = d * v1)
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

        // Band 15: HP4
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

// 4th-order cascaded Cytomic TPT SVF HPF (24 dB/oct) for sibilance extraction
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
        float v3 = x - s2a;
        float v1 = a1 * s1a + a2 * v3;
        float v2 = s2a + a2 * s1a + a3 * v3;
        s1a = 2.0f * v1 - s1a;
        s2a = 2.0f * v2 - s2a;
        const float y1 = x - kSqrt2 * v1 - v2;

        v3 = y1 - s2b;
        v1 = a1 * s1b + a2 * v3;
        v2 = s2b + a2 * s1b + a3 * v3;
        s1b = 2.0f * v1 - s1b;
        s2b = 2.0f * v2 - s2b;
        return y1 - kSqrt2 * v1 - v2;
    }
};

// 2nd-order Cytomic TPT SVF HPF (12 dB/oct) for sibilance air shaping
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
        addParam(mpc::choiceParam("input_mode",   "Mode",     { "L->R", "R->L", "Internal", "Self" }, 0));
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
                 { "Unison", "Octave", "5th", "Minor", "Major", "Min7", "Maj7", "Sus4", "Min9", "Dim7", "Phryg" }, 3));
        addParam(mpc::floatParam ("carrier_fine",   "Fine",   -50.0f, 50.0f,  0.0f, "ct", 0));
        addParam(mpc::floatParam ("carrier_detune", "Detune",   0.0f, 100.0f, 25.0f, "%",  0));

        // Block 5: Internal Carrier Tone (Params 16..19)
        addParam(mpc::choiceParam("carrier_wave",   "Wave",
                 { "Saw", "Pulse", "Saw+Pls", "Super", "Sync", "FM 2-Op" }, 0));
        addParam(mpc::floatParam ("carrier_pw",     "Pulse W", 10.0f,  90.0f, 50.0f, "%",  0));
        addParam(mpc::floatParam ("carrier_sub",    "Sub",      0.0f, 100.0f, 30.0f, "%",  0));
        addParam(mpc::floatParam ("carrier_noise",  "Noise",    0.0f, 100.0f,  5.0f, "%",  0));

        // Block 6: Sculpting & Matrix (Params 20..23)
        addParam(mpc::floatParam ("env_depth",     "Depth",     0.0f, 200.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam ("spec_tilt",     "Tilt",    -12.0f,  12.0f,   0.0f, "dB", 1));
        addParam(mpc::floatParam ("mod_gate",      "Gate",    -72.0f, -12.0f, -60.0f, "dB", 0));
        addParam(mpc::choiceParam("band_matrix",   "Matrix",  { "Normal", "Reverse", "Odd/Even", "Scramble" }, 0));

        // Block 7: Carrier Exciter, Pitch Tracking & Tempo LFO (Params 24..29)
        addParam(mpc::floatParam ("car_drive",     "Car Drive", 0.0f, 100.0f,   0.0f, "%",  0));
        addParam(mpc::choiceParam("pitch_track",   "Pitch Trk",
                 { "Off", "Free", "Chromatic", "Minor", "Major", "Diat Min", "Diat Maj" }, 0));
        addParam(mpc::floatParam ("pitch_glide",   "Glide",     0.0f, 250.0f,  35.0f, "ms", 0));
        addParam(mpc::choiceParam("lfo_rate",      "LFO Rate",  { "Off", "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars" }, 0));
        addParam(mpc::floatParam ("lfo_formant",   "LFO Form", -12.0f, 12.0f,   0.0f, "st", 1));
        addParam(mpc::floatParam ("lfo_vibrato",   "LFO Vib",    0.0f, 100.0f,  0.0f, "ct", 0));

        // Block 8: VP-330 Ensemble Chorus & Cylon Ring Mod (Params 30..33)
        addParam(mpc::choiceParam("ensemble_mode", "Ensemble", { "Off", "Soft", "Lush", "Deep" }, 0));
        addParam(mpc::floatParam ("ensemble_mix",  "Ens Mix",    0.0f, 100.0f,  50.0f, "%",  0));
        addParam(mpc::floatParam ("ring_mod_mix",  "Ring Mod",   0.0f, 100.0f,   0.0f, "%",  0));
        addParam(mpc::logParam   ("ring_mod_freq", "Ring Hz",   20.0f, 600.0f,  85.0f, "Hz", 0));

        // Block 9: 8 Cylon Performance Macros (Params 34..41 — MACROS lead tab)
        addParam(mpc::floatParam("macro_cylon",    "CYLON",     0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_ensemble", "VP CHORUS", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_clarity",  "CLARITY",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_monster",  "MONSTER",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_angel",    "ANGEL",     0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_wobble",   "WOBBLE",    0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_alien",    "ALIEN",     0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::floatParam("macro_chop",     "STUTTER",   0.0f, 100.0f, 0.0f, "%", 0));

        // Block 10: Tempo-Synced Rhythmic Stutter Chopper (Params 42..43)
        addParam(mpc::floatParam ("chop_depth",    "Chop Mix",  0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("chop_rate",     "Chop Rate", { "1/4", "1/8", "1/16", "1/8T", "1/32" }, 1));

        // Block 11: v2.0.0 4-Chord Progression Stepper & Stereo Cylon Visor Pan (Params 44..46)
        addParam(mpc::choiceParam("chord_prog",    "Prog",
                 { "Off", "Cylon Dark", "Daft Funk", "Cyber Phryg", "Pop Anthem",
                   "Neo Soul", "Synthwave", "Imogen Lift", "Blade Runner", "Trance Rise" }, 0));
        addParam(mpc::choiceParam("prog_step",     "Prog Adv",
                 { "1 Bar", "2 Bars", "4 Bars", "Phrase", "2 Beats" }, 0));
        addParam(mpc::floatParam ("visor_pan",     "Visor Pan", 0.0f, 100.0f, 0.0f, "%", 0));

        // Initialize shadow baseValues_[] from parameter defaults
        for (int i = 0; i < kNumParams; ++i)
            baseValues_[i] = get(i);

        // Precompute geometric analysis frequencies, base Q, and vocal formant base gains
        const float ratio = std::pow(kMaxFreqHz / kMinFreqHz, 1.0f / (float)(kNumBands - 1));
        const float sqrtR = std::sqrt(ratio);
        baseFracBW_ = sqrtR - (1.0f / sqrtR);
        for (int k = 0; k < kNumBands; ++k)
        {
            const float fc = kMinFreqHz * std::pow(ratio, (float)k);
            analysisFreqs_[k] = fc;
            bandTiltPos_[k] = (2.0f * (float)k / (float)(kNumBands - 1)) - 1.0f;

            float preEmph = 1.0f;
            if (fc < 150.0f)
                preEmph = 0.70f;
            else if (fc > 350.0f)
                preEmph = std::min(2.6f, std::pow(fc / 350.0f, 0.45f));
            baseBandGain_[k] = 4.5f * preEmph;
            bandGain_[k]     = baseBandGain_[k];
        }

        // Helper to register a 47-parameter preset (macros 34..41 always 0)
        auto addVocPreset = [&](const char* name,
            float vol, int mode, float mix, float makeup,
            float formant, float bandW, float width, int freeze,
            float atk, float rel, float sib, int sibMode,
            int root, int chord, float fine, float detune,
            int wave, float pw, float sub, float noise,
            float depth = 100.0f, float tilt = 0.0f, float gate = -60.0f, int matrix = 0,
            float carDrive = 0.0f, int pitchTrk = 0, float glide = 35.0f,
            int lfoRate = 0, float lfoForm = 0.0f, float lfoVib = 0.0f,
            int ensMode = 0, float ensMix = 50.0f, float ringMix = 0.0f, float ringHz = 85.0f,
            float chopMix = 0.0f, int chopRate = 1,
            int prog = 0, int progAdv = 0, float visorPan = 0.0f)
        {
            addProgram(name, {
                vol, (float)mode, mix, makeup,
                formant, bandW, width, (float)freeze,
                atk, rel, sib, (float)sibMode,
                (float)root, (float)chord, fine, detune,
                (float)wave, pw, sub, noise,
                depth, tilt, gate, (float)matrix,
                carDrive, (float)pitchTrk, glide,
                (float)lfoRate, lfoForm, lfoVib,
                (float)ensMode, ensMix, ringMix, ringHz,
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                chopMix, (float)chopRate,
                (float)prog, (float)progAdv, visorPan
            });
        };

        // Core 0..7 (original order preserved for project compatibility)
        addVocPreset("Init Submix L->R",     0.0f, 0, 100, 6.0f,  0.0f, 1.00f,  50, 0,  5.0f,  60.0f, 25, 0, 48, 3, 0, 25, 0, 50, 30,  5);
        addVocPreset("Classic Robot (Int)",  0.0f, 2, 100, 5.5f,  0.0f, 1.00f,  40, 0,  3.0f,  45.0f, 30, 0, 48, 0, 0, 20, 0, 50, 40, 10, 115, 1.5f, -58, 0, 25);
        addVocPreset("Lush Minor Pad",      -1.0f, 2, 100, 5.0f,  2.0f, 1.15f,  85, 0, 15.0f, 180.0f, 20, 0, 48, 5, 0, 35, 3, 50, 25,  5, 100, 0.0f, -60, 0, 10, 0, 35, 0, 0, 0, 2, 60);
        addVocPreset("Tight Drum Talk",      0.0f, 0, 100, 6.0f,  0.0f, 0.85f,  60, 0,  1.0f,  25.0f, 15, 0, 36, 2, 0, 15, 1, 50, 50,  0, 130, 2.0f, -48, 0, 30);
        addVocPreset("Monster Bass",        -0.5f, 2, 100, 5.5f, -7.0f, 1.00f,  25, 0,  4.0f,  70.0f, 15, 0, 36, 1, 0, 20, 2, 35, 70,  0, 115, -2.5f, -56, 0, 40);
        addVocPreset("Chipmunk Choir",      -0.5f, 0, 100, 6.0f,  8.0f, 0.90f,  90, 0,  8.0f,  90.0f, 25, 0, 60, 4, 0, 30, 3, 50, 10,  5, 100, 2.0f, -60, 0, 15, 0, 35, 0, 0, 0, 1, 45);
        addVocPreset("Whisper Ghost",       -1.0f, 2,  90, 6.0f,  3.0f, 1.30f, 100, 0, 12.0f, 250.0f, 45, 0, 48, 7, 0, 25, 1, 50,  0, 85, 100, 1.0f, -60, 0,  0, 0, 35, 0, 0, 0, 2, 55);
        addVocPreset("Submix Reverse R->L",  0.0f, 1, 100, 6.0f,  0.0f, 1.00f,  50, 0,  5.0f,  60.0f, 25, 0, 48, 3, 0, 25, 0, 50, 30,  5);

        // External Submix (L->R) vocal, synth & percussion specialties (8..15)
        addVocPreset("L->R Crisp Pop Vocal", 0.0f, 0, 100, 6.5f,  1.5f, 0.90f,  65, 0,  2.0f,  40.0f, 30, 0, 48, 3, 0, 25, 0, 50, 30,  5, 135, 3.5f, -52, 0, 35);
        addVocPreset("L->R VP-330 Warm",     0.0f, 0, 100, 5.5f, -1.0f, 1.25f,  65, 0, 10.0f, 110.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,  5, 100, -1.5f, -60, 0, 15, 0, 35, 0, 0, 0, 2, 65);
        addVocPreset("L->R Daft Funk",       0.0f, 0, 100, 7.5f,  2.0f, 0.75f,  35, 0,  1.5f,  35.0f, 30, 0, 48, 3, 0, 25, 0, 50, 30,  5, 145, 3.0f, -50, 0, 55, 0, 35, 0, 0, 0, 1, 35);
        addVocPreset("L->R Cylon Centurion", 0.0f, 0, 100, 6.5f, -2.5f, 0.75f,  30, 0,  2.5f,  50.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,  5, 130, 1.0f, -54, 0, 40, 0, 35, 0, 0, 0, 0,  0, 55, 105, 0, 1, 0, 0, 60);
        addVocPreset("L->R Ethereal Choir", -1.0f, 0, 100, 5.5f,  3.0f, 1.35f, 100, 0, 25.0f, 320.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,  5,  90, 2.0f, -60, 0, 10, 0, 35, 0, 0, 0, 3, 75);
        addVocPreset("L->R Glassy Metallic",-0.5f, 0, 100, 8.5f,  4.0f, 0.35f,  90, 0,  4.0f, 120.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,  5, 120, 3.0f, -55, 2, 20, 0, 35, 0, 0, 0, 1, 40, 25, 190);
        addVocPreset("L->R Percussive Chop", 0.0f, 0, 100, 7.0f,  0.0f, 0.80f,  55, 0,  0.5f,  15.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,  5, 150, 2.0f, -42, 0, 35);
        addVocPreset("L->R Parallel Glue",   0.0f, 0,  55, 6.0f,  2.5f, 1.10f,  80, 0,  5.0f,  75.0f, 15, 0, 48, 3, 0, 25, 0, 50, 30,  5,  95, 2.5f, -58, 0, 20, 0, 35, 0, 0, 0, 1, 45);

        // Internal Carrier: classic vocoders, harmonies & pitch tracking (16..23)
        addVocPreset("Int: C3 Electro Saw",  0.0f, 2, 100, 6.0f,  0.0f, 0.80f,  20, 0,  2.0f,  35.0f, 30, 0, 48, 0, 0, 12, 0, 50, 35,  8, 130, 2.5f, -55, 0, 30);
        addVocPreset("Int: A2 Dark Min7",   -1.0f, 2, 100, 5.0f, -1.0f, 1.15f,  85, 0, 12.0f, 160.0f, 20, 0, 45, 5, 0, 40, 3, 50, 30,  5, 100, -1.0f, -60, 0, 15, 0, 35, 0, 0, 0, 2, 60);
        addVocPreset("Int: F2 Warm Maj7",   -1.0f, 2, 100, 5.0f,  1.0f, 1.20f,  90, 0, 18.0f, 220.0f, 20, 0, 41, 6, 0, 30, 2, 35, 25,  5, 100,  0.5f, -60, 0, 10, 0, 35, 0, 0, 0, 2, 70);
        addVocPreset("Int: Sing-Along Min",  0.0f, 2, 100, 5.5f,  0.5f, 0.95f,  70, 0,  4.0f,  65.0f, 25, 0, 48, 3, 0, 25, 3, 50, 25,  5, 115,  1.5f, -52, 0, 20, 5, 35, 0, 0, 0, 2, 50);
        addVocPreset("Int: Auto-Tune Bot",   0.0f, 2, 100, 6.0f,  1.0f, 0.85f,  40, 0,  2.5f,  45.0f, 25, 0, 48, 0, 0, 18, 0, 50, 35,  5, 135,  2.5f, -50, 0, 30, 2, 15, 0, 0, 0, 1, 30);
        addVocPreset("Int: G3 Bright Major",-1.0f, 2, 100, 5.0f,  2.5f, 1.10f,  95, 0, 10.0f, 140.0f, 25, 0, 55, 4, 0, 35, 3, 50, 15,  5, 100,  2.0f, -60, 0, 10, 0, 35, 0, 0, 0, 2, 65);
        addVocPreset("Int: Synced Wobble",  -0.5f, 2, 100, 5.5f,  0.0f, 0.85f,  80, 0,  4.0f,  75.0f, 20, 0, 48, 5, 0, 30, 2, 42, 20,  8, 120,  1.0f, -58, 0, 25, 0, 35, 2, 5.5f, 20, 1, 40);
        addVocPreset("Int: G2 Sub Growl",    0.0f, 2, 100, 6.0f, -5.0f, 0.95f,  15, 0,  3.0f,  50.0f, 15, 0, 43, 0, 0, 15, 2, 30, 90,  5, 125, -3.0f, -54, 0, 45);

        // Creative, Cylon Sci-Fi, FX & reverse submix (24..31)
        addVocPreset("Int: C4 Angel Voices",-1.0f, 2, 100, 5.0f,  4.5f, 1.15f, 100, 0, 16.0f, 240.0f, 20, 0, 60, 6, 0, 35, 3, 50,  0,  8, 100,  3.0f, -60, 0,  0, 0, 35, 0, 0, 0, 3, 75);
        addVocPreset("Int: Cylon Commander",-0.5f, 2, 100, 6.0f, -3.5f, 0.72f,  35, 0,  3.0f,  55.0f, 20, 0, 43,10, 0, 20, 4, 48, 60, 10, 135,  1.0f, -54, 0, 45, 0, 35, 0, 0, 0, 0,  0, 65, 95, 0, 1, 0, 0, 70);
        addVocPreset("Int: Alien Scramble", -0.5f, 2, 100, 7.5f,  2.0f, 0.55f,  95, 0,  5.0f, 110.0f, 20, 0, 48, 9, 0, 30, 5, 58, 20, 15, 125,  2.0f, -58, 3, 20, 0, 35, 3, 4.0f, 25, 1, 45, 35, 160);
        addVocPreset("Int: Drum Resonator",  0.0f, 2, 100, 7.0f,  0.0f, 0.65f,  70, 0,  0.8f,  30.0f, 15, 0, 38, 3, 0, 22, 0, 50, 40,  0, 140,  1.5f, -45, 0, 35);
        addVocPreset("Int: Metallic Bell",  -0.5f, 2, 100, 8.5f,  6.0f, 0.30f,  90, 0,  3.0f, 260.0f, 15, 0, 52, 7, 0, 15, 5, 65,  0,  5, 125,  3.0f, -58, 1, 15, 0, 35, 0, 0, 0, 2, 50, 40, 240);
        addVocPreset("Int: Lo-Fi Radio Bot", 0.0f, 2, 100, 7.5f,  1.5f, 0.55f,  10, 0,  2.5f,  35.0f, 35, 1, 45, 0, 0,  8, 1, 25, 20, 15, 140,  4.0f, -48, 0, 60, 0, 35, 0, 0, 0, 0,  0, 20, 130);
        addVocPreset("R->L Crisp Pop Vocal", 0.0f, 1, 100, 6.5f,  1.5f, 0.90f,  65, 0,  2.0f,  40.0f, 30, 0, 48, 3, 0, 25, 0, 50, 30,  5, 135,  3.5f, -52, 0, 35);
        addVocPreset("R->L VP-330 Choir",   -1.0f, 1, 100, 5.5f,  3.0f, 1.35f, 100, 0, 25.0f, 320.0f, 20, 0, 48, 3, 0, 25, 0, 50, 30,  5,  90,  2.0f, -60, 0, 10, 0, 35, 0, 0, 0, 3, 75);

        // v2.0.0 GOAT Showcase Presets (32..39)
        addVocPreset("Self: Drum Shifter",   0.0f, 3, 100, 6.0f,  3.5f, 0.90f,  70, 0,  1.0f,  35.0f, 20, 0, 48, 3, 0, 25, 0, 50,  0,  0, 135,  2.0f, -54, 0, 35);
        addVocPreset("Self: Cylon Glitch",   0.0f, 3, 100, 7.0f, -2.0f, 0.65f,  60, 0,  1.5f,  45.0f, 20, 0, 48, 3, 0, 25, 0, 50,  0,  0, 140,  1.5f, -52, 2, 40, 0, 35, 0, 0, 0, 1, 35, 50, 115, 75, 2, 0, 0, 65);
        addVocPreset("Int: Imogen Diatonic",-1.0f, 2, 100, 5.0f,  1.0f, 1.10f,  95, 0,  8.0f, 140.0f, 20, 0, 48, 4, 0, 30, 3, 50, 20,  5, 105,  1.5f, -54, 0, 15, 5, 30, 0, 0, 0, 2, 65);
        addVocPreset("Int: Major Choir Trk",-1.0f, 2, 100, 5.0f,  2.0f, 1.15f, 100, 0, 10.0f, 160.0f, 20, 0, 48, 6, 0, 35, 3, 50, 15,  5, 100,  2.0f, -54, 0, 10, 6, 35, 0, 0, 0, 3, 70);
        addVocPreset("Int: Daft Hard-Sync",  0.0f, 2, 100, 6.0f,  1.5f, 0.80f,  55, 0,  2.0f,  45.0f, 25, 0, 48, 8, 0, 25, 4, 62, 45,  5, 135,  2.5f, -54, 0, 40, 0, 35, 0, 0, 0, 1, 35);
        addVocPreset("Int: Cyberpunk FM",   -0.5f, 2, 100, 6.0f, -2.5f, 0.72f,  60, 0,  2.5f,  55.0f, 20, 0, 43,10, 0, 25, 5, 55, 55,  8, 135,  2.0f, -54, 0, 35, 0, 35, 0, 0, 0, 1, 30, 35, 105, 0, 1, 0, 0, 55);
        addVocPreset("Int: Cylon Song Bar", -0.5f, 2, 100, 5.5f,  0.0f, 1.00f,  85, 0,  6.0f, 110.0f, 25, 0, 48, 3, 0, 30, 3, 50, 40,  5, 115,  1.0f, -56, 0, 25, 0, 35, 0, 0, 0, 2, 55, 15, 90, 0, 1, 1, 0, 35);
        addVocPreset("Int: Phrase Choir",   -1.0f, 2, 100, 5.0f,  1.5f, 1.15f,  95, 0, 10.0f, 180.0f, 20, 0, 48, 8, 0, 35, 2, 42, 45,  5, 105,  1.0f, -48, 0, 15, 0, 35, 0, 0, 0, 3, 65, 0, 85, 0, 1, 8, 3, 0);
    }

    // =========================================================================
    // Bidirectional Macro Projection & Persistence (MACROS_FUNDAMENTALS.md)
    // =========================================================================
    void parameterChanged(int index, float plainValue) override
    {
        if (index < 0 || index >= kNumParams)
            return;

        if (isBulkLoading())
        {
            baseValues_[index] = plainValue;
            return;
        }

        if (updatingFromMacro_)
            return;

        if (index >= kMacroCylon && index <= kMacroChop)
        {
            baseValues_[index] = plainValue;
            applyMacros();
            return;
        }

        updateBaseFromTarget(index, plainValue);
    }

    void saveExtraState(std::vector<uint8_t>& out) override
    {
        // Append "VOCB" v1 block storing shadow baseValues_[0..kNumParams-1]
        const char magic[4] = { 'V', 'O', 'C', 'B' };
        out.insert(out.end(), magic, magic + 4);
        const uint32_t ver = 1u;
        for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((ver >> (8 * b)) & 0xFFu));
        for (int i = 0; i < kNumParams; ++i)
        {
            uint32_t bits = 0;
            std::memcpy(&bits, &baseValues_[i], 4);
            for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((bits >> (8 * b)) & 0xFFu));
        }
    }

    void loadExtraState(const uint8_t* data, size_t size) override
    {
        if (!data || size < 8 || std::memcmp(data, "VOCB", 4) != 0)
            return;
        uint32_t ver = 0;
        for (int b = 0; b < 4; ++b) ver |= (uint32_t)data[4 + (size_t)b] << (8 * b);
        if (ver != 1u)
            return;
        const size_t count = std::min((size_t)kNumParams, (size - 8) / 4);
        for (size_t i = 0; i < count; ++i)
        {
            uint32_t bits = 0;
            for (int b = 0; b < 4; ++b) bits |= (uint32_t)data[8 + i * 4 + (size_t)b] << (8 * b);
            float v = 0.0f;
            std::memcpy(&v, &bits, 4);
            if (std::isfinite(v))
                baseValues_[i] = v;
        }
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
        if (index == kFormant || index == kLfoFormant)
        {
            std::snprintf(buf, sizeof(buf), "%+.1f st", (double)plain);
            out = buf;
            return true;
        }
        if (index == kSpecTilt)
        {
            std::snprintf(buf, sizeof(buf), "%+.1f dB", (double)plain);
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
        smDepth_.setTime(12.0f, ctrlRate);
        smTilt_.setTime(15.0f, ctrlRate);
        smCarDrive_.setTime(12.0f, ctrlRate);
        smEnsMix_.setTime(15.0f, ctrlRate);
        smRingMix_.setTime(12.0f, ctrlRate);
        smRingHz_.setTime(15.0f, ctrlRate);
        smChopDepth_.setTime(10.0f, ctrlRate);
        smVisorPan_.setTime(15.0f, ctrlRate);

        chopGateAlpha_ = 1.0f - std::exp(-1.0f / (0.0025f * sr_));
        freezeStep_    = 1.0f / std::max(1.0f, 0.045f * sr_); // Smooth 45 ms Freeze crossfade

        sibHpf_.set(kSibFreqHz, sr_);
        sibNoiseHpf_.set(7200.0f, sr_);
        sibAlphaA_    = 1.0f - std::exp(-1.0f / (0.002f * sr_));
        sibAlphaR_    = 1.0f - std::exp(-1.0f / (0.018f * sr_));
        sibGateAlpha_ = 1.0f - std::exp(-1.0f / (0.005f * sr_));

        modHpCoeff_    = std::exp(-2.0f * mpc::dsp::kPi * 80.0f / sr_);
        modAgcAlphaA_  = 1.0f - std::exp(-1.0f / (0.015f * sr_));
        modAgcAlphaR_  = 1.0f - std::exp(-1.0f / (0.180f * sr_));
        modGateAlphaA_ = 1.0f - std::exp(-1.0f / (0.002f * sr_));
        modGateAlphaR_ = 1.0f - std::exp(-1.0f / (0.060f * sr_));

        // Band-scaled 2nd-stage envelope post-smoother (silky low end 12 ms, dry sharp highs 1.5 ms)
        for (int k = 0; k < kNumBands; ++k)
        {
            const float periodMs = 1000.0f / analysisFreqs_[k];
            const float smoothMs = mpc::clamp(1.2f * periodMs, 1.5f, 12.0f);
            envSmoothAlpha_[k] = 1.0f - std::exp(-1.0f / (smoothMs * 0.001f * sr_));
        }

        modeFadeStep_ = 1.0f / std::max(1.0f, 0.005f * sr_);

        for (int i = 0; i < 8; ++i)
            osc_[i].setSampleRate(sr_);
        for (int i = 0; i < 4; ++i)
        {
            syncOsc_[i].setSampleRate(sr_);
            fmOsc_[i].setSampleRate(sr_);
        }
        subOsc_.setSampleRate(sr_);
        subOsc_.setWave(mpc::dsp::Wave::Square);
        subOsc_.setPulseWidth(0.5f);
        subLpf_.prepare(240.0f, sr_);

        pitchTracker_.prepare(sr_);
        ensemble_.prepare(sr_);
        plosive_.prepare(sr_);
        ringMod_.reset();

        // Force full coefficient refresh
        lastBandW_     = -1.0f;
        lastFormant_   = -999.0f;
        lastTilt_      = -999.0f;
        lastWidth_     = -1.0f;
        lastVisorOffset_ = -999.0f;
        lastAttack_    = -1.0f;
        lastRelease_   = -1.0f;
        lastGlide_     = -1.0f;
        lastCarPitch_  = -999.0f;
        lastCarChord_  = -1;
        lastCarDetune_ = -1.0f;
        lastCarWave_   = -1;
        lastPitchMode_ = -1;
        lastRootKey_   = -1;
        lastProgStep_  = -1;
        lastUseDiatonic_ = false;

        reset();
    }

    void reset() override
    {
        analysisBank_.reset();
        synthesisBank_.reset();
        std::memset(env_, 0, sizeof(env_));
        std::memset(envSmooth_, 0, sizeof(envSmooth_));
        std::memset(frozenEnv_, 0, sizeof(frozenEnv_));
        broadbandEnv_   = 0.0f;
        frozenBroadEnv_ = 0.0f;
        freezeBlend_    = getBool(kFreeze) ? 1.0f : 0.0f;
        freezePrev_     = getBool(kFreeze);

        modHpX1_ = 0.0f;
        modHpY1_ = 0.0f;
        modAgcEnv_ = 0.0f;
        modGateState_ = 0.0f;
        phraseWasClosed_ = false;
        phraseSilenceSmp_ = 0;
        progStepIdx_ = 0;
        progFreeBeats_ = 0.0;

        sibHpf_.reset();
        sibNoiseHpf_.reset();
        sibEnv_ = 0.0f;
        sibGateSmooth_ = 0.0f;
        sibNoise_.reseed(0x51B1A4CEu);
        carNoise_.reseed(0xCA771E75u);
        lfoPhase_    = 0.0f;
        visorPhase_  = 0.0f;
        chopPhase_   = 0.0f;
        chopGateEnv_ = 1.0f;

        for (int i = 0; i < 8; ++i)
            osc_[i].resetPhase((float)i * 0.137f);
        for (int i = 0; i < 4; ++i)
        {
            syncOsc_[i].resetPhase((float)i * 0.191f);
            fmOsc_[i].resetPhase((float)i * 0.213f);
        }
        subOsc_.resetPhase(0.0f);
        subLpf_.reset();

        pitchTracker_.reset(get(kCarrierNote));
        ensemble_.reset();
        plosive_.reset();
        ringMod_.reset();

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
        smDepth_.snap(get(kEnvDepth) * 0.01f);
        smTilt_.snap(get(kSpecTilt));
        smCarDrive_.snap(get(kCarDrive) * 0.01f);
        smEnsMix_.snap(get(kEnsembleMix) * 0.01f);
        smRingMix_.snap(get(kRingModMix) * 0.01f);
        smRingHz_.snap(get(kRingModFreq));
        smChopDepth_.snap(get(kChopDepth) * 0.01f);
        smVisorPan_.snap(get(kVisorPan) * 0.01f);

        activeMode_ = mpc::clamp(getInt(kInputMode), 0, 3);
        modeFade_   = 1.0f;
        blocksSinceReset_ = 0;

        updateControlBlock(120.0, 0.0, false);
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

        const double bpm = (ctx.transport.bpm > 20.0 && ctx.transport.bpm < 400.0) ? ctx.transport.bpm : 120.0;
        const double ppqBase = ctx.transport.ppqPos;
        const bool   playing = ctx.transport.playing;

        int offset = 0;
        while (offset < nFrames)
        {
            const int subLen = (nFrames - offset < kCtrlBlock) ? (nFrames - offset) : kCtrlBlock;
            const double ppqNow = ppqBase + ((double)offset / (double)sr_) * (bpm / 60.0);
            updateControlBlock(bpm, ppqNow, playing);

            const int   mode       = activeMode_;
            const bool  freeze     = getBool(kFreeze);
            const int   sibMode    = mpc::clamp(getInt(kSibMode), 0, 1);
            const int   carWave    = mpc::clamp(getInt(kCarrierWave), 0, 5);
            const int   numVoices  = activeNumVoices_;
            const float voiceNorm  = (numVoices == 4) ? 0.50f : ((numVoices == 3) ? 0.57735027f : 0.70710678f);
            const int   matrixIdx  = mpc::clamp(getInt(kBandMatrix), 0, 3);
            const int*  matrixMap  = vocfx::kBandMatrices[matrixIdx];
            const int   pitchMode  = mpc::clamp(getInt(kPitchTrack), 0, 6);
            const int   rootMidi   = mpc::clamp(getInt(kCarrierNote), 24, 84);
            const int   ensMode    = mpc::clamp(getInt(kEnsembleMode), 0, 3);
            const int   progIdx    = mpc::clamp(getInt(kChordProg), 0, 9);
            const int   progAdv    = mpc::clamp(getInt(kProgAdvance), 0, 4);

            const float outGain    = smOutGain_.value();
            const float mix        = smMix_.value();
            const float dryMix     = 1.0f - mix;
            const float makeup     = smMakeup_.value();
            const float sibAmt     = smSib_.value();
            const float pwVal      = smPW_.value();
            const float subAmt     = smSub_.value();
            const float noiAmt     = smNoise_.value();
            const float depth      = smDepth_.value();
            const float carDrive   = smCarDrive_.value();
            const float ensMix     = smEnsMix_.value();
            const float ringMix    = smRingMix_.value();
            const float chopDepth  = smChopDepth_.value();
            const float chopInc    = chopPhaseInc_;
            const float chopDuty   = 0.60f - 0.25f * chopDepth;
            const float gateThresh = modGateThresh_;
            const int   phraseMinSilence = (int)(0.12f * sr_);

            // Capture snapshot on Off->On edge of Freeze for seamless 45 ms crossfade
            if (freeze && !freezePrev_)
            {
                std::memcpy(frozenEnv_, envSmooth_, sizeof(frozenEnv_));
                frozenBroadEnv_ = broadbandEnv_;
            }
            freezePrev_ = freeze;

            for (int i = 0; i < subLen; ++i)
            {
                const int idx = offset + i;
                const float xL = inL ? inL[idx] : 0.0f;
                const float xR = inR ? inR[idx] : 0.0f;

                // SYS-01: Input Routing Matrix (L->R, R->L, Internal, Self)
                float xMod   = 0.0f;
                float xCar   = 0.0f;
                float subSig = 0.0f;
                float dryL   = xL;
                float dryR   = xR;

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
                else if (mode == 2) // Internal Carrier (SYS-06)
                {
                    xMod = 0.5f * (xL + xR);
                    dryL = xL;
                    dryR = xR;

                    float oscSum = 0.0f;
                    if (carWave == 4) // Hard-Sync
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += syncOsc_[v].process(pwVal);
                    }
                    else if (carWave == 5) // Metallic FM 2-Op
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += fmOsc_[v].process(pwVal);
                    }
                    else if (carWave == 2 || carWave == 3) // Saw+Pls or Super
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += 0.5f * (osc_[v].process() + osc_[v + 4].process());
                    }
                    else // Saw or Pulse
                    {
                        for (int v = 0; v < numVoices; ++v)
                            oscSum += osc_[v].process();
                    }

                    xCar = oscSum * voiceNorm + 0.4f * noiAmt * carNoise_.process();

                    // Broadband Sub-Oscillator kept OUTSIDE the 16-band filter bank for phase-pure sub punch!
                    if (subAmt > 1.0e-4f)
                        subSig = subLpf_.process(subOsc_.process());
                }
                else // Mode 3: Self (single-track spectral formant shifter / robotizer)
                {
                    const float mono = 0.5f * (xL + xR);
                    xMod = mono;
                    xCar = mono;
                    dryL = xL;
                    dryR = xR;
                }

                // Carrier harmonic exciter
                if (carDrive > 1.0e-4f)
                    xCar = vocfx::carrierExciter(xCar, carDrive);

                // Mode-switch click guard (5 ms fade-in)
                if (modeFade_ < 1.0f)
                {
                    modeFade_ += modeFadeStep_;
                    if (modeFade_ > 1.0f) modeFade_ = 1.0f;
                }

                // Smooth 45 ms Freeze crossfade ramp
                if (freeze)
                {
                    if (freezeBlend_ < 1.0f)
                    {
                        freezeBlend_ += freezeStep_;
                        if (freezeBlend_ > 1.0f) freezeBlend_ = 1.0f;
                    }
                }
                else
                {
                    if (freezeBlend_ > 0.0f)
                    {
                        freezeBlend_ -= freezeStep_;
                        if (freezeBlend_ < 0.0f) freezeBlend_ = 0.0f;
                    }
                }

                // Modulator conditioning: 80 Hz rumble HPF -> Soft Noise Gate -> Noise-Gated AGC
                const float xModHp = modHpCoeff_ * (modHpY1_ + xMod - modHpX1_);
                modHpX1_ = xMod;
                modHpY1_ = xModHp;

                const float modAbs = std::fabs(xModHp);
                const float agcAlpha = (modAbs > modAgcEnv_) ? modAgcAlphaA_ : modAgcAlphaR_;
                modAgcEnv_ += agcAlpha * (modAbs - modAgcEnv_);
                if (modAgcEnv_ < kEnvFloor) modAgcEnv_ = 0.0f;

                // Soft-knee modulator noise gate
                const float gateTarget = (gateThresh <= 0.0003f)
                    ? 1.0f
                    : mpc::clamp((modAgcEnv_ - gateThresh * 0.7f) / std::max(gateThresh * 0.6f, 1.0e-5f), 0.0f, 1.0f);
                const float gAlpha = (gateTarget > modGateState_) ? modGateAlphaA_ : modGateAlphaR_;
                modGateState_ += gAlpha * (gateTarget - modGateState_);
                if (modGateState_ < kEnvFloor) modGateState_ = 0.0f;

                // Phrase-triggered 4-chord progression advance (Phrase 1 plays Chord 1; >=120 ms silence arms next chord)
                if (mode == 2 && progIdx > 0 && progAdv == 3)
                {
                    if (modAgcEnv_ < std::max(gateThresh, 0.012f))
                    {
                        if (phraseSilenceSmp_ < phraseMinSilence)
                            ++phraseSilenceSmp_;
                        else
                            phraseWasClosed_ = true;
                    }
                    else
                    {
                        phraseSilenceSmp_ = 0;
                        if (phraseWasClosed_ && modAgcEnv_ > std::max(gateThresh * 1.5f, 0.024f))
                        {
                            phraseWasClosed_ = false;
                            progStepIdx_ = (progStepIdx_ + 1) & 3;
                        }
                    }
                }

                const float xModGated = xModHp * modGateState_;

                // Live vocal pitch tracker (Internal mode only)
                if (mode == 2 && pitchMode > 0)
                    pitchTracker_.pushSample(xModGated, pitchMode, rootMidi);

                const float agcGate = mpc::clamp((modAgcEnv_ - 0.003f) / 0.012f, 0.0f, 1.0f);
                const float rawAgcGain = mpc::clamp(0.35f / std::max(modAgcEnv_, 0.04f), 0.5f, 6.0f);
                const float modLevelGain = 1.0f + agcGate * (rawAgcGain - 1.0f);
                const float xModNorm = xModGated * modLevelGain;

                // Broadband envelope for phase-pure Broadband Sub-Oscillator
                const float bbAbs = std::fabs(xModNorm);
                const float bbAlpha = (bbAbs > broadbandEnv_) ? envAlphaA_[0] : envAlphaR_[0];
                broadbandEnv_ += bbAlpha * (bbAbs - broadbandEnv_);
                if (broadbandEnv_ < kEnvFloor) broadbandEnv_ = 0.0f;

                // SYS-02: Analysis Filter Bank
                float yMod[kNumBands];
                analysisBank_.processSample(xModNorm, yMod);

                // SYS-03: Band-Scaled 2-Stage Asymmetric Envelopes (always track live; Freeze crossfades smoothly!)
                for (int k = 0; k < kNumBands; ++k)
                {
                    const float m = std::fabs(yMod[k]);
                    const float prev = env_[k];
                    const float a = (m > prev) ? envAlphaA_[k] : envAlphaR_[k];
                    float next = prev + a * (m - prev);
                    if (next < kEnvFloor) next = 0.0f;
                    env_[k] = next;

                    float sm = envSmooth_[k] + envSmoothAlpha_[k] * (next - envSmooth_[k]);
                    if (sm < kEnvFloor) sm = 0.0f;
                    envSmooth_[k] = sm;
                }

                // SYS-04: Unvoiced Sibilance (6.5 kHz HPF) + Plosive Transient Detector (2.4 kHz BP)
                float uSib = 0.0f;
                if (sibAmt > 1.0e-5f)
                {
                    const float xHp = sibHpf_.process(xModGated);
                    if (!freeze)
                    {
                        const float mSib = std::fabs(xHp);
                        const float aSib = (mSib > sibEnv_) ? sibAlphaA_ : sibAlphaR_;
                        sibEnv_ += aSib * (mSib - sibEnv_);
                        if (sibEnv_ < kEnvFloor) sibEnv_ = 0.0f;
                    }

                    const float voicedEnergy = (envSmooth_[1] + envSmooth_[2] + envSmooth_[3]
                                              + envSmooth_[4] + envSmooth_[5] + envSmooth_[6]) * (1.0f / 6.0f);
                    const float sibLevelGate = mpc::clamp((sibEnv_ - 0.012f) / 0.025f, 0.0f, 1.0f);
                    const float sibRatio = sibEnv_ / (sibEnv_ + 1.5f * voicedEnergy + 0.02f);
                    const float rawGate  = sibLevelGate * mpc::clamp((sibRatio - 0.35f) * 2.5f, 0.0f, 1.0f);
                    sibGateSmooth_ += sibGateAlpha_ * (rawGate - sibGateSmooth_);
                    if (sibGateSmooth_ < kEnvFloor) sibGateSmooth_ = 0.0f;

                    const float white = sibNoise_.process();
                    if (sibMode == 0)
                    {
                        const float hpNoise = sibNoiseHpf_.process(white);
                        uSib = sibAmt * sibEnv_ * sibGateSmooth_ * hpNoise * 0.85f;
                    }
                    else
                    {
                        uSib = (1.0f - freezeBlend_) * (sibAmt * sibGateSmooth_ * xHp * 0.30f);
                    }

                    // Add crisp p/b/k plosive transient bursts (faded out when frozen)
                    uSib += (1.0f - freezeBlend_) * plosive_.process(xModGated, white, sibAmt, freeze);
                }

                // SYS-05: Synthesis Filter Bank + Band Matrix + Smooth Freeze + Depth + Tilt + Stereo/Visor Pan
                float yCar[kNumBands];
                synthesisBank_.processSample(xCar, yCar);

                float sumL = 0.0f;
                float sumR = 0.0f;
                for (int k = 0; k < kNumBands; ++k)
                {
                    const float sign = (k & 1) ? -1.0f : 1.0f;
                    const int srcBand = matrixMap[k];
                    const float activeEnv = envSmooth_[srcBand] + freezeBlend_ * (frozenEnv_[srcBand] - envSmooth_[srcBand]);
                    const float rawEnv = activeEnv * bandGain_[k];
                    float gBand = rawEnv / (1.0f + 0.35f * rawEnv);

                    if (depth < 1.0f)
                    {
                        gBand = (1.0f - depth) * 0.35f + depth * gBand;
                    }
                    else if (depth > 1.0f)
                    {
                        const float ex = depth - 1.0f;
                        gBand = gBand * (1.0f - ex + ex * gBand * 1.65f);
                    }

                    const float z = sign * gBand * yCar[k];
                    sumL += panL_[k] * z;
                    sumR += panR_[k] * z;
                }

                // Inject Broadband Sub-Oscillator (phase-pure mono outside the 16-band filter bank)
                if (mode == 2 && subAmt > 1.0e-4f)
                {
                    const float activeBroad = broadbandEnv_ + freezeBlend_ * (frozenBroadEnv_ - broadbandEnv_);
                    const float subDrive = std::min(activeBroad * 1.6f, 0.95f) * subAmt * 0.45f * subSig;
                    sumL += subDrive;
                    sumR += subDrive;
                }

                // SYS-07: Makeup Gain -> Sibilance/Plosives Inject -> Pade Soft Clipper
                float wetL = padeSat(makeup * sumL + uSib) * modeFade_;
                float wetR = padeSat(makeup * sumR + uSib) * modeFade_;

                // SYS-08: Cylon Ring Modulator -> Rhythmic Stutter Chopper -> VP-330 Ensemble (180 Hz wet HPF)
                ringMod_.process(wetL, wetR, ringMix);

                if (chopDepth > 1.0e-4f)
                {
                    chopPhase_ += chopInc;
                    if (chopPhase_ >= 1.0f) chopPhase_ -= 1.0f;
                    const float targetGate = (chopPhase_ < chopDuty) ? 1.0f : 0.0f;
                    chopGateEnv_ += chopGateAlpha_ * (targetGate - chopGateEnv_);
                    const float chopGain = (1.0f - chopDepth) + chopDepth * chopGateEnv_;
                    wetL *= chopGain;
                    wetR *= chopGain;
                }

                ensemble_.process(wetL, wetR, ensMode, ensMix);

                // Transparent soft ceiling protects headroom when stacking CYLON + VP CHORUS + high Makeup
                wetL = softCeil(wetL);
                wetR = softCeil(wetR);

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
        info.version      = 2000;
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

    void setTargetParam(int idx, float val)
    {
        if (idx < 0 || idx >= kNumParams)
            return;
        const mpc::Param& pr = param(idx);
        const float clamped = mpc::clamp(val, pr.min, pr.max);
        if (std::fabs(clamped - get(idx)) <= 1.0e-5f)
            return;
        set(idx, clamped);
        notifyHostParameterChanged(idx);
    }

    // Forward projection: recompute all macro-controlled targets deterministically from baseValues_[]
    void applyMacros()
    {
        updatingFromMacro_ = true;

        const float mCyl = get(kMacroCylon)    * 0.01f;
        const float mEns = get(kMacroEnsemble) * 0.01f;
        const float mClr = get(kMacroClarity)  * 0.01f;
        const float mMon = get(kMacroMonster)  * 0.01f;
        const float mAng = get(kMacroAngel)    * 0.01f;
        const float mWob = get(kMacroWobble)   * 0.01f;
        const float mAli = get(kMacroAlien)    * 0.01f;
        const float mChp = get(kMacroChop)     * 0.01f;

        // Formant (shared: CYLON -2.5, MONSTER -9.5, ANGEL +7.5)
        setTargetParam(kFormant, baseValues_[kFormant] - 2.5f * mCyl - 9.5f * mMon + 7.5f * mAng);

        // Band W (shared multiplicative: CYLON x0.72, WOBBLE x0.80, ALIEN x0.45)
        const float bwScale = (1.0f - 0.28f * mCyl) * (1.0f - 0.20f * mWob) * (1.0f - 0.55f * mAli);
        setTargetParam(kBandwidth, baseValues_[kBandwidth] * bwScale);

        // Width (shared lerp toward 100%: VP CHORUS, ANGEL)
        const float mWide = std::max(mEns, mAng);
        setTargetParam(kWidth, baseValues_[kWidth] + (100.0f - baseValues_[kWidth]) * mWide);

        // Attack (CLARITY -> 1.5 ms; STUTTER -> 0.5 ms)
        float atk = baseValues_[kAttack];
        if (mClr > 0.01f) atk = std::min(atk, 5.0f - 3.5f * mClr);
        if (mChp > 0.01f) atk = std::min(atk, 4.0f - 3.5f * mChp);
        setTargetParam(kAttack, atk);

        // Release (VP CHORUS +120 ms, ANGEL +180 ms; STUTTER clamps tight)
        float rel = baseValues_[kRelease] + 120.0f * mEns + 180.0f * mAng;
        if (mChp > 0.02f)
            rel = std::min(rel, 120.0f - 105.0f * mChp);
        setTargetParam(kRelease, rel);

        // Sibilance (CLARITY +20%)
        setTargetParam(kSibilance, baseValues_[kSibilance] + 20.0f * mClr);

        // Makeup (ALIEN +3.0 dB)
        setTargetParam(kMakeupGain, baseValues_[kMakeupGain] + 3.0f * mAli);

        // Sub (MONSTER +60%)
        setTargetParam(kCarrierSub, baseValues_[kCarrierSub] + 60.0f * mMon);

        // Depth (CLARITY +65%, STUTTER +80%)
        setTargetParam(kEnvDepth, baseValues_[kEnvDepth] + 65.0f * mClr + 80.0f * mChp);

        // Tilt (CLARITY +5 dB, ANGEL +4 dB, MONSTER -4 dB)
        setTargetParam(kSpecTilt, baseValues_[kSpecTilt] + 5.0f * mClr + 4.0f * mAng - 4.0f * mMon);

        // Gate (STUTTER raises toward -28 dB)
        float gate = baseValues_[kModGate];
        if (mChp > 0.02f)
            gate = std::max(gate, -60.0f + 32.0f * mChp);
        setTargetParam(kModGate, gate);

        // Band Matrix (ALIEN)
        float mat = baseValues_[kBandMatrix];
        if (mAli > 0.80f)      mat = 3.0f;
        else if (mAli > 0.50f) mat = 1.0f;
        else if (mAli > 0.15f) mat = 2.0f;
        setTargetParam(kBandMatrix, mat);

        // Car Drive (CYLON +40%, CLARITY +50%, MONSTER +45%)
        setTargetParam(kCarDrive, baseValues_[kCarDrive] + 40.0f * mCyl + 50.0f * mClr + 45.0f * mMon);

        // LFO Rate / Formant / Vibrato (WOBBLE)
        float lfoRate = baseValues_[kLfoRate];
        if (mWob > 0.70f)      lfoRate = 1.0f;
        else if (mWob > 0.05f) lfoRate = (baseValues_[kLfoRate] >= 1.0f) ? baseValues_[kLfoRate] : 2.0f;
        setTargetParam(kLfoRate, lfoRate);
        setTargetParam(kLfoFormant, baseValues_[kLfoFormant] + 6.0f * mWob);
        setTargetParam(kLfoVibrato, baseValues_[kLfoVibrato] + 35.0f * mWob);

        // VP-330 Ensemble (VP CHORUS + ANGEL)
        float ensMode = baseValues_[kEnsembleMode];
        if (mEns > 0.65f)      ensMode = 3.0f;
        else if (mEns > 0.25f) ensMode = 2.0f;
        else if (mEns > 0.03f) ensMode = 1.0f;
        else if (mAng > 0.10f) ensMode = std::max(ensMode, 2.0f);
        setTargetParam(kEnsembleMode, ensMode);

        const float ensMixFloor = std::max(80.0f * mEns, 65.0f * mAng);
        setTargetParam(kEnsembleMix, std::max(baseValues_[kEnsembleMix], ensMixFloor));

        // Cylon Ring Mod (CYLON +65%, ALIEN +40%) + Stereo Visor Pan Sweep (CYLON -> +75%)
        setTargetParam(kRingModMix, baseValues_[kRingModMix] + 65.0f * mCyl + 40.0f * mAli);
        if (mCyl > 0.02f)
            setTargetParam(kRingModFreq, 85.0f + 30.0f * mCyl);
        else
            setTargetParam(kRingModFreq, baseValues_[kRingModFreq]);

        const float mVis = 0.75f * mCyl;
        setTargetParam(kVisorPan, baseValues_[kVisorPan] + (100.0f - baseValues_[kVisorPan]) * mVis);

        // Rhythmic Stutter Chopper (STUTTER)
        setTargetParam(kChopDepth, baseValues_[kChopDepth] + (100.0f - baseValues_[kChopDepth]) * mChp);
        float chopRate = baseValues_[kChopRate];
        if (mChp > 0.70f)      chopRate = 4.0f;
        else if (mChp > 0.35f) chopRate = 2.0f;
        else if (mChp > 0.02f) chopRate = (baseValues_[kChopDepth] > 1.0f) ? baseValues_[kChopRate] : 1.0f;
        setTargetParam(kChopRate, chopRate);

        updatingFromMacro_ = false;
    }

    // Bidirectional editing: invert active macro formulas so manual detail tweaks stick cleanly
    void updateBaseFromTarget(int idx, float val)
    {
        const float mCyl = get(kMacroCylon)    * 0.01f;
        const float mEns = get(kMacroEnsemble) * 0.01f;
        const float mClr = get(kMacroClarity)  * 0.01f;
        const float mMon = get(kMacroMonster)  * 0.01f;
        const float mAng = get(kMacroAngel)    * 0.01f;
        const float mWob = get(kMacroWobble)   * 0.01f;
        const float mAli = get(kMacroAlien)    * 0.01f;
        const float mChp = get(kMacroChop)     * 0.01f;

        const mpc::Param& pr = param(idx);

        switch (idx)
        {
            case kFormant:
                baseValues_[idx] = mpc::clamp(val + 2.5f * mCyl + 9.5f * mMon - 7.5f * mAng, pr.min, pr.max);
                break;
            case kBandwidth:
            {
                const float s = (1.0f - 0.28f * mCyl) * (1.0f - 0.20f * mWob) * (1.0f - 0.55f * mAli);
                baseValues_[idx] = (s > 0.01f) ? mpc::clamp(val / s, pr.min, pr.max) : val;
                break;
            }
            case kWidth:
            {
                const float mWide = std::max(mEns, mAng);
                const float d = 1.0f - mWide;
                baseValues_[idx] = (d > 0.01f) ? mpc::clamp((val - 100.0f * mWide) / d, pr.min, pr.max) : val;
                break;
            }
            case kRelease:
                baseValues_[idx] = (mChp > 0.02f) ? val : mpc::clamp(val - 120.0f * mEns - 180.0f * mAng, pr.min, pr.max);
                break;
            case kSibilance:
                baseValues_[idx] = mpc::clamp(val - 20.0f * mClr, pr.min, pr.max);
                break;
            case kMakeupGain:
                baseValues_[idx] = mpc::clamp(val - 3.0f * mAli, pr.min, pr.max);
                break;
            case kCarrierSub:
                baseValues_[idx] = mpc::clamp(val - 60.0f * mMon, pr.min, pr.max);
                break;
            case kEnvDepth:
                baseValues_[idx] = mpc::clamp(val - 65.0f * mClr - 80.0f * mChp, pr.min, pr.max);
                break;
            case kSpecTilt:
                baseValues_[idx] = mpc::clamp(val - 5.0f * mClr - 4.0f * mAng + 4.0f * mMon, pr.min, pr.max);
                break;
            case kCarDrive:
                baseValues_[idx] = mpc::clamp(val - 40.0f * mCyl - 50.0f * mClr - 45.0f * mMon, pr.min, pr.max);
                break;
            case kLfoFormant:
                baseValues_[idx] = mpc::clamp(val - 6.0f * mWob, pr.min, pr.max);
                break;
            case kLfoVibrato:
                baseValues_[idx] = mpc::clamp(val - 35.0f * mWob, pr.min, pr.max);
                break;
            case kRingModMix:
                baseValues_[idx] = mpc::clamp(val - 65.0f * mCyl - 40.0f * mAli, pr.min, pr.max);
                break;
            case kChopDepth:
            {
                const float d = 1.0f - mChp;
                baseValues_[idx] = (d > 0.01f) ? mpc::clamp((val - 100.0f * mChp) / d, pr.min, pr.max) : val;
                break;
            }
            case kVisorPan:
            {
                const float mVis = 0.75f * mCyl;
                const float d = 1.0f - mVis;
                baseValues_[idx] = (d > 0.01f) ? mpc::clamp((val - 100.0f * mVis) / d, pr.min, pr.max) : val;
                break;
            }
            default:
                baseValues_[idx] = val;
                break;
        }
    }

    void updateControlBlock(double bpm, double ppqNow, bool playing)
    {
        const int targetMode = mpc::clamp(getInt(kInputMode), 0, 3);
        if (targetMode != activeMode_)
        {
            activeMode_  = targetMode;
            modeFade_    = 0.0f;
            lastCarWave_ = -1; // Force clean oscillator & voice-count refresh when entering Internal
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
        smDepth_.setTarget(get(kEnvDepth) * 0.01f);         smDepth_.process();
        smTilt_.setTarget(get(kSpecTilt));                  smTilt_.process();
        smCarDrive_.setTarget(get(kCarDrive) * 0.01f);      smCarDrive_.process();
        smEnsMix_.setTarget(get(kEnsembleMix) * 0.01f);     smEnsMix_.process();
        smRingMix_.setTarget(get(kRingModMix) * 0.01f);     smRingMix_.process();
        smRingHz_.setTarget(get(kRingModFreq));             smRingHz_.process();
        smChopDepth_.setTarget(get(kChopDepth) * 0.01f);    smChopDepth_.process();
        smVisorPan_.setTarget(get(kVisorPan) * 0.01f);      smVisorPan_.process();

        // Update Rhythmic Stutter Chopper phase (tempo-locked when playing)
        const int chopIdx = mpc::clamp(getInt(kChopRate), 0, 4);
        const float chopCpb = kChopCyclesPerBeat[chopIdx];
        const float chopHz  = (float)(bpm / 60.0) * chopCpb;
        chopPhaseInc_ = chopHz / sr_;
        if (playing)
        {
            const double ccyc = ppqNow * (double)chopCpb;
            chopPhase_ = (float)(ccyc - std::floor(ccyc));
        }

        // Update Ring Modulator frequency & Modulator Noise Gate threshold
        ringMod_.setFreq(smRingHz_.value(), sr_);
        const float gateDb = get(kModGate);
        modGateThresh_ = (gateDb <= -71.5f) ? 0.0f : mpc::dsp::dbToGain(gateDb);

        // Update Tempo-Synced LFO
        const int lfoRateIdx = mpc::clamp(getInt(kLfoRate), 0, 6);
        float lfoVal = 0.0f;
        if (lfoRateIdx > 0)
        {
            const float cpb = kLfoCyclesPerBeat[lfoRateIdx];
            if (playing)
            {
                const double cyc = ppqNow * (double)cpb;
                lfoPhase_ = (float)(cyc - std::floor(cyc));
            }
            else
            {
                const float hz = (float)(bpm / 60.0) * cpb;
                lfoPhase_ += hz * ((float)kCtrlBlock / sr_);
                if (lfoPhase_ >= 1.0f) lfoPhase_ -= std::floor(lfoPhase_);
            }
            lfoVal = vocfx::fastSin01(lfoPhase_);
        }

        // Update Tempo-Synced Cylon Stereo Visor Scanner (1 scan per 2 bars = 0.125 cyc/beat)
        const float visorAmt = smVisorPan_.value();
        float visorOffset = 0.0f;
        if (visorAmt > 1.0e-4f)
        {
            constexpr float kVisorCpb = 0.125f;
            if (playing)
            {
                const double vcyc = ppqNow * (double)kVisorCpb;
                visorPhase_ = (float)(vcyc - std::floor(vcyc));
            }
            else
            {
                const float vhz = (float)(bpm / 60.0) * kVisorCpb;
                visorPhase_ += vhz * ((float)kCtrlBlock / sr_);
                if (visorPhase_ >= 1.0f) visorPhase_ -= std::floor(visorPhase_);
            }
            visorOffset = vocfx::fastSin01(visorPhase_) * visorAmt * 0.85f;
        }

        const float effFormant = mpc::clamp(smFormant_.value() + lfoVal * get(kLfoFormant), -18.0f, 18.0f);
        const float lfoVibSemi = lfoVal * get(kLfoVibrato) * 0.01f;

        // Update Spectral Tilt band gains only when Tilt changed
        const float tiltDb = smTilt_.value();
        if (std::fabs(tiltDb - lastTilt_) > 1.0e-4f)
        {
            lastTilt_ = tiltDb;
            for (int k = 0; k < kNumBands; ++k)
                bandGain_[k] = baseBandGain_[k] * mpc::dsp::dbToGain(0.5f * tiltDb * bandTiltPos_[k]);
        }

        // Update Analysis & Synthesis SVF coefficients only when changed
        const float bandW   = smBandW_.value();
        const bool  bwDirty = std::fabs(bandW - lastBandW_) > 1.0e-5f;
        const bool  fmDirty = std::fabs(effFormant - lastFormant_) > 1.0e-4f;

        if (bwDirty)
        {
            lastBandW_ = bandW;
            const float dBP = bandW * baseFracBW_;
            analysisBank_.updateCoeffs(analysisFreqs_, sr_, dBP);
        }

        if (bwDirty || fmDirty)
        {
            lastFormant_ = effFormant;
            const float sigma = std::pow(2.0f, effFormant / 12.0f);
            float synFreqs[kNumBands];
            for (int k = 0; k < kNumBands; ++k)
                synFreqs[k] = analysisFreqs_[k] * sigma;
            const float dBP = bandW * baseFracBW_;
            synthesisBank_.updateCoeffs(synFreqs, sr_, dBP);
        }

        // Update Band-Scaled Envelope Attack & Release (prevents AM ripple buzz on low bands 80..300 Hz!)
        const float atkMs = get(kAttack);
        const float relMs = get(kRelease);
        const float glideMs = get(kPitchGlide);
        if (std::fabs(atkMs - lastAttack_) > 1.0e-4f)
        {
            lastAttack_ = atkMs;
            for (int k = 0; k < kNumBands; ++k)
            {
                const float minAtkMs = 0.8f * (1000.0f / analysisFreqs_[k]);
                const float effAtk = std::max(atkMs, minAtkMs);
                envAlphaA_[k] = 1.0f - std::exp(-1.0f / (effAtk * 0.001f * sr_));
            }
        }
        if (std::fabs(relMs - lastRelease_) > 1.0e-4f)
        {
            lastRelease_ = relMs;
            for (int k = 0; k < kNumBands; ++k)
            {
                const float minRelMs = 2.8f * (1000.0f / analysisFreqs_[k]);
                const float effRel = std::max(relMs, minRelMs);
                envAlphaR_[k] = 1.0f - std::exp(-1.0f / (effRel * 0.001f * sr_));
            }
        }
        if (std::fabs(glideMs - lastGlide_) > 1.0e-3f)
        {
            lastGlide_ = glideMs;
            pitchTracker_.setGlideMs(glideMs);
        }

        // Update odd/even linear pan + Cylon stereo visor pan (bands 0..2 always stay mono-anchored!)
        const float width = smWidth_.value();
        if (std::fabs(width - lastWidth_) > 1.0e-5f || std::fabs(visorOffset - lastVisorOffset_) > 1.0e-4f)
        {
            lastWidth_       = width;
            lastVisorOffset_ = visorOffset;
            for (int k = 0; k < kNumBands; ++k)
            {
                const float pkWidth = (k < 3) ? 0.0f : (((k & 1) ? -1.0f : 1.0f) * width);
                const float pkVisor = (k < 3) ? 0.0f : visorOffset;
                const float pk = mpc::clamp(pkWidth + pkVisor, -1.0f, 1.0f);
                panL_[k] = 0.5f * (1.0f + pk);
                panR_[k] = 0.5f * (1.0f - pk);
            }
        }

        // Update Internal Carrier oscillators, Diatonic Harmonizer, & 4-Chord Progression Stepper
        if (activeMode_ == 2)
        {
            const int progIdx = mpc::clamp(getInt(kChordProg), 0, 9);
            const int progAdv = mpc::clamp(getInt(kProgAdvance), 0, 4);

            // Advance bar-based 4-chord progression when Prog > 0 and Prog Adv != Phrase (3)
            if (progIdx > 0 && progAdv != 3)
            {
                static constexpr double kStepBeats[5] = { 4.0, 8.0, 16.0, 4.0, 2.0 };
                const double stepBeats = kStepBeats[progAdv];
                if (playing)
                {
                    const long long stepNum = (long long)std::floor(std::max(0.0, ppqNow) / stepBeats);
                    progStepIdx_ = (int)(stepNum & 3);
                }
                else
                {
                    progFreeBeats_ += (bpm / 60.0) * ((double)kCtrlBlock / (double)sr_);
                    const long long stepNum = (long long)std::floor(progFreeBeats_ / stepBeats);
                    progStepIdx_ = (int)(stepNum & 3);
                }
            }

            const int   pitchMode = mpc::clamp(getInt(kPitchTrack), 0, 6);
            const int   rootMidi  = mpc::clamp(getInt(kCarrierNote), 24, 84);
            const int   rootKey   = ((rootMidi % 12) + 12) % 12;
            const float detune    = smDetune_.value();
            const int   wave      = mpc::clamp(getInt(kCarrierWave), 0, 5);
            const float pw        = smPW_.value();

            float pitch = smRoot_.value();
            int   chord = mpc::clamp(getInt(kCarrierChord), 0, 10);
            bool  useDiatonic = false;

            if (progIdx > 0)
            {
                const vocfx::ProgStep& ps = vocfx::kProgressions[progIdx].steps[progStepIdx_ & 3];
                pitch = smRoot_.value() + (float)ps.rootOffset;
                chord = mpc::clamp((int)ps.chordIdx, 0, 10);
            }
            else if (pitchMode > 0)
            {
                pitch = pitchTracker_.smoothedNote + get(kCarrierFine) * 0.01f;
                useDiatonic = (pitchMode == 5 || pitchMode == 6);
            }
            pitch += lfoVibSemi;

            const bool waveDirty = (wave != lastCarWave_);
            if (waveDirty)
            {
                lastCarWave_ = wave;
                if (wave == 0)
                {
                    for (int v = 0; v < 4; ++v) osc_[v].setWave(mpc::dsp::Wave::Saw);
                }
                else if (wave == 1)
                {
                    for (int v = 0; v < 4; ++v) osc_[v].setWave(mpc::dsp::Wave::Square);
                }
                else if (wave == 2)
                {
                    for (int v = 0; v < 4; ++v)
                    {
                        osc_[v].setWave(mpc::dsp::Wave::Saw);
                        osc_[v + 4].setWave(mpc::dsp::Wave::Square);
                    }
                }
                else if (wave == 3)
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
                                 || std::fabs(detune - lastCarDetune_) > 1.0e-4f
                                 || pitchMode != lastPitchMode_
                                 || rootKey != lastRootKey_
                                 || progStepIdx_ != lastProgStep_
                                 || useDiatonic != lastUseDiatonic_;
            if (pitchDirty)
            {
                lastCarPitch_    = pitch;
                lastCarChord_    = chord;
                lastCarDetune_   = detune;
                lastPitchMode_   = pitchMode;
                lastRootKey_     = rootKey;
                lastProgStep_    = progStepIdx_;
                lastUseDiatonic_ = useDiatonic;

                const ChordDef& cd = useDiatonic ? kDiatonicChords[chord] : kChords[chord];
                activeNumVoices_   = cd.count;

                const float rootHz = mpc::noteToHz(pitch);
                subOsc_.setFrequency(0.5f * rootHz);

                const int isMajor = (pitchMode == 6) ? 1 : 0;

                for (int v = 0; v < cd.count; ++v)
                {
                    const float normIdx = (cd.count > 1)
                        ? (2.0f * (float)v / (float)(cd.count - 1) - 1.0f)
                        : 0.0f;
                    const float spreadSt = detune * 0.35f * normIdx;

                    float noteA = 0.0f;
                    if (useDiatonic && chord != 9)
                        noteA = vocfx::diatonicNoteOffset(pitch, cd.semis[v], isMajor, rootKey) + spreadSt;
                    else
                        noteA = pitch + (float)kChords[chord].semis[v] + spreadSt;

                    const float freqA = mpc::noteToHz(noteA);
                    osc_[v].setFrequency(freqA);
                    syncOsc_[v].setFrequency(freqA);
                    // Metallic FM 2-Op uses alternating 2x / 3x ratios + slight detune shimmer
                    const float fmRatio = ((v & 1) ? 3.0f : 2.0f) + 0.015f * detune * normIdx;
                    fmOsc_[v].setFrequency(freqA, fmRatio);

                    const float superOffset = (wave == 3) ? (0.06f + detune * 0.22f) : (detune * 0.08f);
                    osc_[v + 4].setFrequency(mpc::noteToHz(noteA + superOffset));
                }
            }
        }
    }

    // Macro shadow baseline & re-entrancy guard
    float baseValues_[kNumParams] = {};
    bool  updatingFromMacro_      = false;

    // Filter banks & envelope state (L1d hot set)
    SVFBank16 analysisBank_;
    SVFBank16 synthesisBank_;
    alignas(16) float analysisFreqs_[kNumBands]  = {};
    alignas(16) float baseBandGain_[kNumBands]   = {};
    alignas(16) float bandTiltPos_[kNumBands]    = {};
    alignas(16) float bandGain_[kNumBands]       = {};
    alignas(16) float env_[kNumBands]            = {};
    alignas(16) float envSmooth_[kNumBands]      = {};
    alignas(16) float frozenEnv_[kNumBands]      = {};
    alignas(16) float envAlphaA_[kNumBands]      = {};
    alignas(16) float envAlphaR_[kNumBands]      = {};
    alignas(16) float envSmoothAlpha_[kNumBands] = {};
    alignas(16) float panL_[kNumBands]           = {};
    alignas(16) float panR_[kNumBands]           = {};

    // Broadband sub envelope & smooth 45 ms Freeze crossfade
    float broadbandEnv_   = 0.0f;
    float frozenBroadEnv_ = 0.0f;
    float freezeBlend_    = 0.0f;
    float freezeStep_     = 0.0005f;
    bool  freezePrev_     = false;

    // Modulator conditioning (80 Hz rumble HPF + noise gate + noise-gated AGC + phrase detector)
    float modHpCoeff_      = 0.988f;
    float modHpX1_         = 0.0f;
    float modHpY1_         = 0.0f;
    float modAgcEnv_       = 0.0f;
    float modAgcAlphaA_    = 0.0015f;
    float modAgcAlphaR_    = 0.00012f;
    float modGateThresh_   = 0.001f;
    float modGateState_    = 0.0f;
    float modGateAlphaA_   = 0.01f;
    float modGateAlphaR_   = 0.0004f;
    bool  phraseWasClosed_ = true;
    int   phraseSilenceSmp_ = 0;
    int   progStepIdx_     = 0;
    double progFreeBeats_  = 0.0;

    // Sibilance & plosive path
    SingleSVFHP4          sibHpf_;
    SingleSVFHP2          sibNoiseHpf_;
    vocfx::PlosiveDetector plosive_;
    float                 sibEnv_        = 0.0f;
    float                 sibGateSmooth_ = 0.0f;
    float                 sibGateAlpha_  = 0.0045f;
    float                 sibAlphaA_     = 0.02f;
    float                 sibAlphaR_     = 0.001f;
    mpc::dsp::WhiteNoise  sibNoise_{ 0x51B1A4CEu };

    // Internal carrier (Standard + Hard-Sync + FM 2-Op + Broadband Sub) & modular FX
    mpc::dsp::PolyBlepOsc osc_[8];
    vocfx::HardSyncOsc    syncOsc_[4];
    vocfx::Fm2OpOsc       fmOsc_[4];
    mpc::dsp::PolyBlepOsc subOsc_;
    vocfx::SubLPF         subLpf_;
    mpc::dsp::WhiteNoise  carNoise_{ 0xCA771E75u };
    vocfx::PitchTracker   pitchTracker_;
    vocfx::EnsembleChorus ensemble_;
    vocfx::RingModulator  ringMod_;

    // Parameter smoothers
    mpc::dsp::Smoother smOutGain_, smMix_, smMakeup_;
    mpc::dsp::Smoother smFormant_, smBandW_, smWidth_, smSib_;
    mpc::dsp::Smoother smRoot_, smDetune_, smPW_, smSub_, smNoise_;
    mpc::dsp::Smoother smDepth_, smTilt_, smCarDrive_, smEnsMix_, smRingMix_, smRingHz_;
    mpc::dsp::Smoother smChopDepth_, smVisorPan_;

    // Cached control-rate values & dirty trackers
    float sr_              = 44100.0f;
    float baseFracBW_      = 0.28878f;
    float lfoPhase_        = 0.0f;
    float visorPhase_      = 0.0f;
    float chopPhase_       = 0.0f;
    float chopPhaseInc_    = 0.0f;
    float chopGateEnv_     = 1.0f;
    float chopGateAlpha_   = 0.01f;
    float lastBandW_       = -1.0f;
    float lastFormant_     = -999.0f;
    float lastTilt_        = -999.0f;
    float lastWidth_       = -1.0f;
    float lastVisorOffset_ = -999.0f;
    float lastAttack_      = -1.0f;
    float lastRelease_     = -1.0f;
    float lastGlide_       = -1.0f;
    float lastCarPitch_    = -999.0f;
    int   lastCarChord_    = -1;
    float lastCarDetune_   = -1.0f;
    int   lastCarWave_     = -1;
    int   lastPitchMode_   = -1;
    int   lastRootKey_     = -1;
    int   lastProgStep_    = -1;
    bool  lastUseDiatonic_ = false;
    int   activeNumVoices_ = 3;

    int      activeMode_       = 0;
    float    modeFade_         = 1.0f;
    float    modeFadeStep_     = 0.005f;
    uint32_t blocksSinceReset_ = 0;
};

MPC_PLUGIN_ENTRY(VocoderPlugin)
