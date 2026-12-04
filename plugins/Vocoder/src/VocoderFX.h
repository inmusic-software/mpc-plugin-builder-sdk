// VocoderFX.h - Modular real-time DSP blocks for Vocoder v1.2.0
//
// SPDX-License-Identifier: MIT
//
// Zero heap allocations, zero locks, zero per-sample transcendentals.
// Contains:
//   - Band routing matrix tables (Normal, Reverse, Odd/Even, Scramble)
//   - Carrier harmonic exciter / soft saturator
//   - Lightweight 4x-decimated monophonic vocal PitchTracker + scale quantizer
//   - Roland VP-330 3-phase dual-rate BBD EnsembleChorus
//   - Classic 1978 Cylon RingModulator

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
    // 0: Normal (1:1)
    {  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 },
    // 1: Reverse (low formants drive high carrier bands & vice versa)
    { 15, 14, 13, 12, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1,  0 },
    // 2: Odd/Even pair swap
    {  1,  0,  3,  2,  5,  4,  7,  6,  9,  8, 11, 10, 13, 12, 15, 14 },
    // 3: Alien Scramble (deterministic cross-register permutation)
    {  5, 11,  2, 14,  8,  0, 13,  4, 10,  1, 15,  7,  3, 12,  6,  9 },
};

// Asymmetric harmonic exciter for external/internal carriers before synthesis bank.
// Adds warm 2nd & 3rd harmonics so dark pads/EPs articulate vocoded speech clearly.
inline float carrierExciter(float x, float drive01)
{
    if (drive01 <= 1.0e-4f)
        return x;
    const float gain = 1.0f + 5.5f * drive01;
    const float bias = 0.14f * drive01;
    const float d = x * gain + bias;
    // Fast Pade-like soft saturator
    const float d2 = d * d;
    const float sat = (d >= 3.0f) ? 1.0f : ((d <= -3.0f) ? -1.0f : d * (27.0f + d2) / (27.0f + 9.0f * d2));
    // Remove DC bias introduced by asymmetry and compensate level
    const float b2 = bias * bias;
    const float satBias = bias * (27.0f + b2) / (27.0f + 9.0f * b2);
    const float norm = 1.0f / (1.0f + 1.35f * drive01);
    return (sat - satBias) * norm * (1.0f + 0.5f * drive01);
}

// Fast sine approximation on phase in [0, 1) (max error < 0.001, zero transcendentals)
inline float fastSin01(float phase01)
{
    // Map [0, 1) -> [-1, 1)
    float x = phase01 * 2.0f - 1.0f;
    // Parabolic sine approximation: 4x(1 - |x|), refined with Pade polish
    float y = 4.0f * x * (1.0f - std::fabs(x));
    return 0.225f * (y * std::fabs(y) - y) + y;
}

// Lightweight 4x-decimated AMDF monophonic vocal pitch tracker (75..550 Hz)
// Evaluates once every 256 audio samples (~5.8 ms at 44.1 kHz) -> < 0.15% ARMv7 CPU.
struct PitchTracker
{
    static constexpr int kDecim    = 4;
    static constexpr int kBufSize  = 256; // 256 decimated samples = 1024 audio (~23 ms at 44.1 kHz)
    static constexpr int kEvalHop  = 64;  // Evaluate every 64 decimated = 256 audio samples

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
        // ~600 Hz pre-LPF on decimated stream to isolate vocal fundamental
        const float dSr = sr / (float)kDecim;
        lpCoeff = 1.0f - std::exp(-2.0f * mpc::dsp::kPi * 600.0f / dSr);
        reset(48.0f);
    }

    void setGlideMs(float glideMs)
    {
        const float hopSec = (float)(kDecim * kEvalHop) / sr;
        if (glideMs <= 0.5f)
            glideCoeff = 1.0f;
        else
            glideCoeff = 1.0f - std::exp(-hopSec / (glideMs * 0.001f));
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

    // Quantize MIDI note to scale relative to rootKey (0..11)
    // mode: 1=Free, 2=Chromatic, 3=Minor, 4=Major
    static float quantizeNote(float note, int mode, int rootMidi)
    {
        if (mode <= 1)
            return note;
        if (mode == 2)
            return std::round(note);

        // Scale degree bitmasks (Natural Minor vs Major)
        static constexpr int kMinor[7] = { 0, 2, 3, 5, 7, 8, 10 };
        static constexpr int kMajor[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const int* scale = (mode == 3) ? kMinor : kMajor;

        const int key = ((rootMidi % 12) + 12) % 12;
        const float rel = note - (float)key;
        const float oct = std::floor(rel / 12.0f);
        const float rem = rel - oct * 12.0f; // [0, 12)

        float bestDist = 99.0f;
        float bestDeg  = 0.0f;
        for (int i = 0; i < 7; ++i)
        {
            const float d0 = std::fabs(rem - (float)scale[i]);
            if (d0 < bestDist) { bestDist = d0; bestDeg = (float)scale[i]; }
        }
        // Check octave wrap (degree 0 of next octave = 12)
        if (std::fabs(rem - 12.0f) < bestDist)
            bestDeg = 12.0f;

        return (float)key + oct * 12.0f + bestDeg;
    }

    inline void pushSample(float x, int trackMode, int rootMidi)
    {
        decimAcc += x;
        if (++decimCount < kDecim)
            return;
        decimCount = 0;

        const float ds = decimAcc * (1.0f / (float)kDecim);
        decimAcc = 0.0f;

        lpState += lpCoeff * (ds - lpState);
        buf[writePos] = lpState;
        writePos = (writePos + 1) & (kBufSize - 1);

        if (++hopCount < kEvalHop)
            return;
        hopCount = 0;

        // Compute energy over most recent 128 decimated samples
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

        // Normalized AMDF search over lag range [minLag..maxLag] corresponding to 550 Hz..75 Hz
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
            for (int i = 0; i < kWin; i += 2) // stride 2 for 2x speed
            {
                const float a = buf[(writePos - 1 - i) & (kBufSize - 1)];
                const float b = buf[(writePos - 1 - i - lag) & (kBufSize - 1)];
                diff += std::fabs(a - b);
                norm += std::fabs(a) + std::fabs(b);
            }
            const float score = diff / norm;
            if (lag == bestLag + 1)
                bestNext = score;
            if (score < bestScore)
            {
                bestScore = score;
                bestLag   = lag;
                bestPrev  = prevScore;
                bestNext  = score;
            }
            prevScore = score;
        }

        // Accept pitch only when periodicity is clear (voiced vowel, not unvoiced hiss)
        if (bestLag > minLag && bestScore < 0.38f)
        {
            // Parabolic interpolation around bestLag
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
struct EnsembleChorus
{
    static constexpr int kDelaySize = 2048; // ~46 ms at 44.1 kHz
    static constexpr int kDelayMask = kDelaySize - 1;

    float bufL[kDelaySize] = {};
    float bufR[kDelaySize] = {};
    int   writePos = 0;
    float sr       = 44100.0f;
    float phSlow   = 0.0f;
    float phFast   = 0.0f;
    float incSlow  = 0.0f;
    float incFast  = 0.0f;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        incSlow = 0.62f / sr; // Classic VP-330 slow sweep (~0.6 Hz)
        incFast = 5.75f / sr; // Classic VP-330 fast shimmer (~5.8 Hz)
        reset();
    }

    void reset()
    {
        std::memset(bufL, 0, sizeof(bufL));
        std::memset(bufR, 0, sizeof(bufR));
        writePos = 0;
        phSlow   = 0.0f;
        phFast   = 0.0f;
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

    // mode: 0=Off, 1=Soft, 2=Lush, 3=Deep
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

        // Depth scaling per mode (in ms)
        const float baseMs = (mode == 1) ? 7.5f : ((mode == 2) ? 9.5f : 12.0f);
        const float slowMs = (mode == 1) ? 1.8f : ((mode == 2) ? 3.2f : 4.8f);
        const float fastMs = (mode == 1) ? 0.25f : ((mode == 2) ? 0.55f : 0.85f);
        const float msToSmp = 0.001f * sr;

        // 3 phases separated by 120 degrees (0, 1/3, 2/3)
        float p0s = phSlow;
        float p1s = phSlow + 0.3333333f; if (p1s >= 1.0f) p1s -= 1.0f;
        float p2s = phSlow + 0.6666667f; if (p2s >= 1.0f) p2s -= 1.0f;

        float p0f = phFast;
        float p1f = phFast + 0.3333333f; if (p1f >= 1.0f) p1f -= 1.0f;
        float p2f = phFast + 0.6666667f; if (p2f >= 1.0f) p2f -= 1.0f;

        const float d0 = (baseMs + slowMs * fastSin01(p0s) + fastMs * fastSin01(p0f)) * msToSmp;
        const float d1 = (baseMs + slowMs * fastSin01(p1s) + fastMs * fastSin01(p1f)) * msToSmp;
        const float d2 = (baseMs + slowMs * fastSin01(p2s) + fastMs * fastSin01(p2f)) * msToSmp;

        const float t0L = readInterp(bufL, d0);
        const float t1L = readInterp(bufL, d1);
        const float t2R = readInterp(bufR, d2);
        const float t0R = readInterp(bufR, d0);
        const float t1R = readInterp(bufR, d1);
        const float t2L = readInterp(bufL, d2);

        const float wetL = (t0L + 0.85f * t1L + 0.65f * t2R) * 0.48f;
        const float wetR = (t0R + 0.85f * t1R + 0.65f * t2L) * 0.48f;

        const float dry = 1.0f - 0.5f * mix;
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
        if (mix <= 1.0e-4f)
            return;
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        const float mod = fastSin01(phase);
        const float dry = 1.0f - mix;
        // Blend ring-modulated carrier with dry signal (slight makeup so ring-mod stays punchy)
        l = dry * l + mix * (l * mod * 1.25f);
        r = dry * r + mix * (r * mod * 1.25f);
    }
};

} // namespace vocfx
