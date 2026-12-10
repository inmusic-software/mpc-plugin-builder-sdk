// VocoderFX.h - Modular real-time DSP blocks for Vocoder v2.0.0
//
// SPDX-License-Identifier: MIT
//
// Zero heap allocations, zero locks, zero per-sample transcendentals.
// Contains:
//   - Band routing matrix tables (Normal, Reverse, Odd/Even, Scramble)
//   - Carrier harmonic exciter / soft saturator
//   - Fast sine approximation (zero std::sin in audio loop)
//   - Dirty Carrier Oscillators: HardSyncOsc (master/slave) & Fm2OpOsc (metallic 2-op FM)
//   - Diatonic scale harmonizer helpers & 4-chord progression tables (10 progressions)
//   - Lightweight 4x-decimated monophonic vocal PitchTracker + scale degree output
//   - Roland VP-330 3-phase dual-rate BBD EnsembleChorus with 180 Hz wet-return HPF
//   - Classic 1978 Cylon RingModulator
//   - Plosive transient bandpass + noise burst detector (p, b, k)

#pragma once

#include "mpc_plugin.h"
#include "dsp/math.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace vocfx {

// EMS 2000-style analysis-to-synthesis 16-band routing matrices
static constexpr int kBandMatrices[4][16] = {
    {  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 }, // 0: Normal
    { 15, 14, 13, 12, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1,  0 }, // 1: Reverse
    {  1,  0,  3,  2,  5,  4,  7,  6,  9,  8, 11, 10, 13, 12, 15, 14 }, // 2: Odd/Even
    {  5, 11,  2, 14,  8,  0, 13,  4, 10,  1, 15,  7,  3, 12,  6,  9 }, // 3: Scramble
};

// Natural Minor & Major 7-note scale intervals (semitones from tonic)
static constexpr int kMinorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };
static constexpr int kMajorScale[7] = { 0, 2, 4, 5, 7, 9, 11 };

// 4-Chord Progression Stepper definitions (0 = Off, 1..9 = curated 4-chord progressions)
// Each step stores { rootOffsetSemis, chordIndex (matches kChords 0..10) }
struct ProgStep
{
    int8_t rootOffset;
    int8_t chordIdx;
};

struct ProgressionDef
{
    ProgStep steps[4];
};

// Chord indices: 0=Unison, 1=Oct, 2=5th, 3=Min, 4=Maj, 5=Min7, 6=Maj7, 7=Sus4, 8=Min9, 9=Dim7, 10=Phryg
static constexpr ProgressionDef kProgressions[10] = {
    // 0: Off (unused)
    { { { 0, 3}, { 0, 3}, { 0, 3}, { 0, 3} } },
    // 1: Cylon Dark (i -> VI -> III -> VII)
    { { { 0, 3}, { 8, 4}, { 3, 4}, {10, 4} } },
    // 2: Daft Funk (i7 -> iv7 -> VII7 -> IIImaj7)
    { { { 0, 5}, { 5, 5}, {10, 5}, { 3, 6} } },
    // 3: Cyber Phryg (i Phryg -> bII Maj -> bVII Min -> i Phryg)
    { { { 0,10}, { 1, 4}, {10, 3}, { 0,10} } },
    // 4: Pop Anthem (I -> V -> vi -> IV)
    { { { 0, 4}, { 7, 4}, { 9, 3}, { 5, 4} } },
    // 5: Neo Soul (ii7 -> V7(sus4) -> Imaj7 -> vi7)
    { { { 2, 5}, { 7, 7}, { 0, 6}, { 9, 5} } },
    // 6: Synthwave (i -> VII -> VI -> V)
    { { { 0, 3}, {10, 4}, { 8, 4}, { 7, 4} } },
    // 7: Imogen Lift (I -> iii -> IV -> V)
    { { { 0, 4}, { 4, 3}, { 5, 6}, { 7, 4} } },
    // 8: Blade Runner (i9 -> VI maj7 -> iv9 -> dim7)
    { { { 0, 8}, { 8, 6}, { 5, 8}, {11, 9} } },
    // 9: Trance Rise (vi -> IV -> I -> V)
    { { { 9, 3}, { 5, 4}, { 0, 4}, { 7, 4} } },
};

// Asymmetric harmonic exciter for external/internal carriers before synthesis bank.
inline float carrierExciter(float x, float drive01)
{
    if (drive01 <= 1.0e-4f)
        return x;
    const float gain = 1.0f + 5.5f * drive01;
    const float bias = 0.14f * drive01;
    const float d = x * gain + bias;
    const float d2 = d * d;
    const float sat = (d >= 3.0f) ? 1.0f : ((d <= -3.0f) ? -1.0f : d * (27.0f + d2) / (27.0f + 9.0f * d2));
    const float b2 = bias * bias;
    const float satBias = bias * (27.0f + b2) / (27.0f + 9.0f * b2);
    const float norm = 1.0f / (1.0f + 1.35f * drive01);
    return (sat - satBias) * norm * (1.0f + 0.5f * drive01);
}

// Fast sine approximation on phase in [0, 1) (max error < 0.001, zero transcendentals)
inline float fastSin01(float phase01)
{
    phase01 -= std::floor(phase01);
    float x = phase01 * 2.0f - 1.0f;
    float y = 4.0f * x * (1.0f - std::fabs(x));
    return 0.225f * (y * std::fabs(y) - y) + y;
}

// PolyBLEP residual helper for dirty oscillator anti-aliasing
inline float polyBlep(float t, float dt)
{
    if (dt <= 0.0f) return 0.0f;
    if (t < dt)
    {
        float x = t / dt;
        return x + x - x * x - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        float x = (t - 1.0f) / dt;
        return x * x + x + x + 1.0f;
    }
    return 0.0f;
}

// Hard-Sync Master/Slave Saw Oscillator (Pulse W sweeps slave harmonic ratio 1.5x..7.5x)
struct HardSyncOsc
{
    float masterPh = 0.0f;
    float slavePh  = 0.0f;
    float masterDt = 0.003f;
    float sr       = 44100.0f;

    void setSampleRate(float sampleRate) { sr = sampleRate; }
    void resetPhase(float ph) { masterPh = ph - std::floor(ph); slavePh = masterPh; }
    void setFrequency(float hz) { masterDt = mpc::clamp(hz, 16.0f, 0.42f * sr) / sr; }

    inline float process(float pw01)
    {
        // Map Pulse W [0.1..0.9] -> slave ratio [1.5..7.5]
        const float ratio = 1.0f + 7.2f * pw01;
        const float slaveDt = std::min(masterDt * ratio, 0.45f);

        masterPh += masterDt;
        slavePh  += slaveDt;

        if (masterPh >= 1.0f)
        {
            masterPh -= 1.0f;
            // Fractional sub-sample slave reset for cleaner sync harmonics
            slavePh = masterPh * ratio;
            slavePh -= std::floor(slavePh);
        }
        else if (slavePh >= 1.0f)
        {
            slavePh -= 1.0f;
        }

        float y = 2.0f * slavePh - 1.0f;
        y -= polyBlep(slavePh, slaveDt);
        // Subtle window near master reset softens harsh foldback at high ratios
        const float win = (masterPh < 0.04f) ? (masterPh * 25.0f) : 1.0f;
        return y * (0.25f + 0.75f * win);
    }
};

// Metallic 2-Op FM Carrier Oscillator (Pulse W controls modulation index 0.3..6.5)
struct Fm2OpOsc
{
    float carPh = 0.0f;
    float modPh = 0.0f;
    float carDt = 0.003f;
    float modDt = 0.009f;
    float sr    = 44100.0f;

    void setSampleRate(float sampleRate) { sr = sampleRate; }
    void resetPhase(float ph) { carPh = ph - std::floor(ph); modPh = carPh; }

    void setFrequency(float hz, float modRatio = 3.0f)
    {
        const float c = mpc::clamp(hz, 16.0f, 0.40f * sr);
        carDt = c / sr;
        modDt = mpc::clamp(c * modRatio, 16.0f, 0.45f * sr) / sr;
    }

    inline float process(float pw01)
    {
        carPh += carDt; if (carPh >= 1.0f) carPh -= 1.0f;
        modPh += modDt; if (modPh >= 1.0f) modPh -= 1.0f;

        // Index in cycles (0.05 .. 1.05 cycles ~= 0.3 .. 6.6 radians)
        const float modIndexCycles = 0.05f + 1.00f * pw01;
        const float modSig = fastSin01(modPh);
        return fastSin01(carPh + modIndexCycles * modSig);
    }
};

// Compute diatonic scale-step offset in semitones from (noteMidi, scaleType: 0=Minor, 1=Major, rootKey: 0..11)
inline float diatonicNoteOffset(float baseMidi, int scaleSteps, int isMajor, int rootKey)
{
    const int* scale = isMajor ? kMajorScale : kMinorScale;
    const int noteInt = (int)std::lround(baseMidi);
    const int rel = ((noteInt - rootKey) % 12 + 12) % 12;

    // Find nearest scale degree [0..6]
    int deg = 0;
    int bestDist = 99;
    for (int i = 0; i < 7; ++i)
    {
        int d = std::abs(rel - scale[i]);
        if (d > 6) d = 12 - d;
        if (d < bestDist) { bestDist = d; deg = i; }
    }

    const int targetDeg = deg + scaleSteps;
    const int octShift  = (targetDeg >= 0) ? (targetDeg / 7) : ((targetDeg - 6) / 7);
    const int wrapped   = ((targetDeg % 7) + 7) % 7;
    const int semiDelta = (octShift * 12 + scale[wrapped]) - scale[deg];
    return baseMidi + (float)semiDelta;
}

// Lightweight 4x-decimated AMDF monophonic vocal pitch tracker (75..550 Hz)
struct PitchTracker
{
    static constexpr int kDecim   = 4;
    static constexpr int kBufSize = 256;
    static constexpr int kEvalHop = 64;

    float buf[kBufSize] = {};
    int   writePos      = 0;
    int   decimCount    = 0;
    int   hopCount      = 0;
    float decimAcc      = 0.0f;
    float lpState       = 0.0f;
    float lpCoeff       = 0.35f;
    float sr            = 44100.0f;
    float detectedNote  = 48.0f;
    float smoothedNote  = 48.0f;
    float glideCoeff    = 0.05f;
    bool  voiced        = false;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        const float dSr = sr / (float)kDecim;
        lpCoeff = 1.0f - std::exp(-2.0f * mpc::dsp::kPi * 600.0f / dSr);
        reset(48.0f);
    }

    void setGlideMs(float glideMs)
    {
        const float hopSec = (float)(kDecim * kEvalHop) / sr;
        glideCoeff = (glideMs <= 0.5f) ? 1.0f : (1.0f - std::exp(-hopSec / (glideMs * 0.001f)));
    }

    void reset(float initialNote)
    {
        std::memset(buf, 0, sizeof(buf));
        writePos     = 0;
        decimCount   = 0;
        hopCount     = 0;
        decimAcc     = 0.0f;
        lpState      = 0.0f;
        detectedNote = initialNote;
        smoothedNote = initialNote;
        voiced       = false;
    }

    // mode: 1=Free, 2=Chromatic, 3=Minor, 4=Major, 5=Diat Min, 6=Diat Maj
    static float quantizeNote(float note, int mode, int rootMidi)
    {
        if (mode <= 1) return note;
        if (mode == 2) return std::round(note);

        const bool isMajor = (mode == 4 || mode == 6);
        const int* scale = isMajor ? kMajorScale : kMinorScale;

        const int key = ((rootMidi % 12) + 12) % 12;
        const float rel = note - (float)key;
        const float oct = std::floor(rel / 12.0f);
        const float rem = rel - oct * 12.0f;

        float bestDist = 99.0f;
        float bestDeg  = 0.0f;
        for (int i = 0; i < 7; ++i)
        {
            const float d0 = std::fabs(rem - (float)scale[i]);
            if (d0 < bestDist) { bestDist = d0; bestDeg = (float)scale[i]; }
        }
        if (std::fabs(rem - 12.0f) < bestDist)
            bestDeg = 12.0f;

        return (float)key + oct * 12.0f + bestDeg;
    }

    inline void pushSample(float x, int trackMode, int rootMidi)
    {
        decimAcc += x;
        if (++decimCount < kDecim) return;
        decimCount = 0;

        const float ds = decimAcc * (1.0f / (float)kDecim);
        decimAcc = 0.0f;

        lpState += lpCoeff * (ds - lpState);
        buf[writePos] = lpState;
        writePos = (writePos + 1) & (kBufSize - 1);

        if (++hopCount < kEvalHop) return;
        hopCount = 0;

        float energy = 0.0f;
        constexpr int kWin = 96;
        for (int i = 0; i < kWin; ++i)
        {
            const float s = buf[(writePos - 1 - i) & (kBufSize - 1)];
            energy += s * s;
        }
        if (energy < 1.5e-4f)
        {
            voiced = false;
            return;
        }

        const float dSr = sr / (float)kDecim;
        const int minLag = std::max(16, (int)(dSr / 550.0f));
        const int maxLag = std::min(kBufSize - kWin - 2, (int)(dSr / 75.0f));

        float bestScore = 1.0e9f;
        int   bestLag   = -1;
        float prevScore = 1.0e9f;
        float bestPrev  = 1.0e9f;
        float bestNext  = 1.0e9f;

        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            float diff = 0.0f;
            float norm = 1.0e-6f;
            for (int i = 0; i < kWin; i += 2)
            {
                const float a = buf[(writePos - 1 - i) & (kBufSize - 1)];
                const float b = buf[(writePos - 1 - i - lag) & (kBufSize - 1)];
                diff += std::fabs(a - b);
                norm += std::fabs(a) + std::fabs(b);
            }
            const float score = diff / norm;
            if (lag == bestLag + 1) bestNext = score;
            if (score < bestScore)
            {
                bestScore = score;
                bestLag   = lag;
                bestPrev  = prevScore;
                bestNext  = score;
            }
            prevScore = score;
        }

        if (bestLag > minLag && bestScore < 0.38f)
        {
            float fracLag = (float)bestLag;
            const float denom = 2.0f * (bestPrev - 2.0f * bestScore + bestNext);
            if (std::fabs(denom) > 1.0e-6f)
                fracLag += mpc::clamp((bestPrev - bestNext) / denom, -0.5f, 0.5f);

            const float hz = dSr / fracLag;
            const float midi = mpc::clamp(69.0f + 12.0f * std::log2(hz / 440.0f), 24.0f, 84.0f);
            detectedNote = quantizeNote(midi, trackMode, rootMidi);
            voiced = true;
        }

        smoothedNote += glideCoeff * (detectedNote - smoothedNote);
    }
};

// Roland VP-330 inspired 3-phase dual-rate BBD stereo ensemble chorus
// Includes a 180 Hz high-pass filter on the wet return so sub-bass stays 100% phase-pure & mono!
struct EnsembleChorus
{
    static constexpr int kDelaySize = 2048;
    static constexpr int kDelayMask = kDelaySize - 1;

    float bufL[kDelaySize] = {};
    float bufR[kDelaySize] = {};
    int   writePos = 0;
    float sr       = 44100.0f;
    float phSlow   = 0.0f;
    float phFast   = 0.0f;
    float incSlow  = 0.0f;
    float incFast  = 0.0f;

    // 180 Hz 1-pole HPF on wet chorus return (keeps bass mono & punchy)
    float hpCoeff  = 0.974f;
    float hpX1L = 0.0f, hpY1L = 0.0f;
    float hpX1R = 0.0f, hpY1R = 0.0f;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        incSlow = 0.62f / sr;
        incFast = 5.75f / sr;
        hpCoeff = std::exp(-2.0f * mpc::dsp::kPi * 180.0f / sr);
        reset();
    }

    void reset()
    {
        std::memset(bufL, 0, sizeof(bufL));
        std::memset(bufR, 0, sizeof(bufR));
        writePos = 0;
        phSlow   = 0.0f;
        phFast   = 0.0f;
        hpX1L = hpY1L = hpX1R = hpY1R = 0.0f;
    }

    inline float readInterp(const float* buf, float delaySamples) const
    {
        const float rPos = (float)writePos - delaySamples;
        int i0 = (int)std::floor(rPos);
        const float frac = rPos - (float)i0;
        const int idx0 = i0 & kDelayMask;
        const int idx1 = (i0 + 1) & kDelayMask;
        return buf[idx0] + frac * (buf[idx1] - buf[idx0]);
    }

    inline void process(float& l, float& r, int mode, float mix)
    {
        bufL[writePos] = l;
        bufR[writePos] = r;

        phSlow += incSlow; if (phSlow >= 1.0f) phSlow -= 1.0f;
        phFast += incFast; if (phFast >= 1.0f) phFast -= 1.0f;

        if (mode == 0 || mix <= 1.0e-4f)
        {
            writePos = (writePos + 1) & kDelayMask;
            return;
        }

        const float baseMs  = (mode == 1) ? 7.5f : ((mode == 2) ? 9.5f : 12.0f);
        const float slowMs  = (mode == 1) ? 1.8f : ((mode == 2) ? 3.2f : 4.8f);
        const float fastMs  = (mode == 1) ? 0.25f : ((mode == 2) ? 0.55f : 0.85f);
        const float msToSmp = 0.001f * sr;

        float p0s = phSlow;
        float p1s = phSlow + 0.3333333f; if (p1s >= 1.0f) p1s -= 1.0f;
        float p2s = phSlow + 0.6666667f; if (p2s >= 1.0f) p2s -= 1.0f;

        float p0f = phFast;
        float p1f = phFast + 0.3333333f; if (p1f >= 1.0f) p1f -= 1.0f;
        float p2f = phFast + 0.6666667f; if (p2f >= 1.0f) p2f -= 1.0f;

        const float d0 = (baseMs + slowMs * fastSin01(p0s) + fastMs * fastSin01(p0f)) * msToSmp;
        const float d1 = (baseMs + slowMs * fastSin01(p1s) + fastMs * fastSin01(p1f)) * msToSmp;
        const float d2 = (baseMs + slowMs * fastSin01(p2s) + fastMs * fastSin01(p2f)) * msToSmp;

        const float rawWetL = (readInterp(bufL, d0) + 0.85f * readInterp(bufL, d1) + 0.65f * readInterp(bufR, d2)) * 0.48f;
        const float rawWetR = (readInterp(bufR, d0) + 0.85f * readInterp(bufR, d1) + 0.65f * readInterp(bufL, d2)) * 0.48f;

        // 180 Hz HPF on wet chorus return preserves mono sub-bass punch
        const float wetL = hpCoeff * (hpY1L + rawWetL - hpX1L);
        hpX1L = rawWetL; hpY1L = wetL;
        const float wetR = hpCoeff * (hpY1R + rawWetR - hpX1R);
        hpX1R = rawWetR; hpY1R = wetR;

        // Dry keeps full bass intact while mids/highs crossfade smoothly into wet ensemble
        const float dry = 1.0f - 0.35f * mix;
        l = dry * l + mix * wetL;
        r = dry * r + mix * wetR;

        writePos = (writePos + 1) & kDelayMask;
    }
};

// Classic 1978 Cylon metallic ring modulator
struct RingModulator
{
    float phase = 0.0f;
    float inc   = 0.0f;

    void reset() { phase = 0.0f; }

    void setFreq(float hz, float sr)
    {
        inc = mpc::clamp(hz, 10.0f, 0.4f * sr) / sr;
    }

    inline void process(float& l, float& r, float mix)
    {
        if (mix <= 1.0e-4f) return;
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        const float mod = fastSin01(phase);
        const float dry = 1.0f - mix;
        l = dry * l + mix * (l * mod * 1.25f);
        r = dry * r + mix * (r * mod * 1.25f);
    }
};

// Plosive transient detector (p, b, k, d) — fires a crisp 6..12 ms bandpass-noise click on
// rapid mid-band vocal/drum attacks while staying 100% silent on sustained vowels & pauses.
struct PlosiveDetector
{
    // 2nd-order SVF BP at 2.4 kHz (Q = 1.1 -> d = 0.91) for input detection & noise shaping
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    static constexpr float kD = 0.91f;
    float inS1 = 0.0f, inS2 = 0.0f;
    float noiS1 = 0.0f, noiS2 = 0.0f;

    float fastEnv = 0.0f;
    float slowEnv = 0.0f;
    float alphaFastA = 0.02f, alphaFastR = 0.003f;
    float alphaSlowA = 0.002f, alphaSlowR = 0.0005f;

    void prepare(float sr)
    {
        const float fc = mpc::clamp(2400.0f, 200.0f, 0.40f * sr);
        const float g  = std::tan(mpc::dsp::kPi * fc / sr);
        a1 = 1.0f / (1.0f + g * (g + kD));
        a2 = g * a1;
        a3 = g * a2;

        alphaFastA = 1.0f - std::exp(-1.0f / (0.001f * sr));
        alphaFastR = 1.0f - std::exp(-1.0f / (0.009f * sr));
        alphaSlowA = 1.0f - std::exp(-1.0f / (0.014f * sr));
        alphaSlowR = 1.0f - std::exp(-1.0f / (0.050f * sr));
        reset();
    }

    void reset()
    {
        inS1 = inS2 = noiS1 = noiS2 = 0.0f;
        fastEnv = slowEnv = 0.0f;
    }

    inline float process(float xModGated, float whiteNoise, float amount, bool frozen)
    {
        if (frozen || amount <= 1.0e-4f)
            return 0.0f;

        // Bandpass input around 2.4 kHz
        float v3 = xModGated - inS2;
        float v1 = a1 * inS1 + a2 * v3;
        float v2 = inS2 + a2 * inS1 + a3 * v3;
        inS1 = 2.0f * v1 - inS1;
        inS2 = 2.0f * v2 - inS2;
        const float bpIn = std::fabs(kD * v1);

        fastEnv += ((bpIn > fastEnv) ? alphaFastA : alphaFastR) * (bpIn - fastEnv);
        slowEnv += ((bpIn > slowEnv) ? alphaSlowA : alphaSlowR) * (bpIn - slowEnv);
        if (fastEnv < 1.0e-12f) fastEnv = 0.0f;
        if (slowEnv < 1.0e-12f) slowEnv = 0.0f;

        // Transient excess above slow envelope (zero on sustained vowels, sharp pulse on p/b/k!)
        const float excess = std::max(0.0f, fastEnv - 1.75f * slowEnv - 0.014f);
        if (excess <= 1.0e-6f)
            return 0.0f;

        // Shape white noise through matching 2.4 kHz bandpass
        v3 = whiteNoise - noiS2;
        v1 = a1 * noiS1 + a2 * v3;
        v2 = noiS2 + a2 * noiS1 + a3 * v3;
        noiS1 = 2.0f * v1 - noiS1;
        noiS2 = 2.0f * v2 - noiS2;
        const float bpNoi = kD * v1;

        const float pulse = std::min(excess * 3.5f, 0.55f);
        return amount * pulse * bpNoi;
    }
};

// 2nd-order SVF LPF (~240 Hz) to keep the Broadband Sub-Oscillator pure, warm & phase-tight
struct SubLPF
{
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float s1 = 0.0f, s2 = 0.0f;
    static constexpr float kD = 1.4142135623730950488f;

    void prepare(float fcHz, float sr)
    {
        const float fc = mpc::clamp(fcHz, 40.0f, 0.40f * sr);
        const float g  = std::tan(mpc::dsp::kPi * fc / sr);
        a1 = 1.0f / (1.0f + g * (g + kD));
        a2 = g * a1;
        a3 = g * a2;
        reset();
    }

    void reset() { s1 = s2 = 0.0f; }

    inline float process(float x)
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return v2;
    }
};

} // namespace vocfx
