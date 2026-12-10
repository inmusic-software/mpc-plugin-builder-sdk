#!/usr/bin/env python3
"""gen_starter_samples.py - Synthesize 8 curated, royalty-free mono starter WAVs
into plugins/Didje/Content/Samples/ using Python stdlib only.

All generated audio is original procedural synthesis (MIT license, zero third-party assets).
"""

import math
import os
import random
import struct
import wave

SR = 44100
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR = os.path.dirname(SCRIPT_DIR)
OUT_DIR = os.path.join(PLUGIN_DIR, "Content", "Samples")


def write_mono_wav(filename, samples, sr=SR):
    os.makedirs(OUT_DIR, exist_ok=True)
    # Peak-normalize to -1.5 dBFS
    peak = max((abs(x) for x in samples), default=0.0)
    scale = (0.84 / peak) if peak > 1e-6 else 1.0
    # 5 ms fade-in and fade-out for clean boundaries
    fade_n = min(int(0.005 * sr), len(samples) // 4)
    pcm = bytearray(len(samples) * 2)
    for i, x in enumerate(samples):
        g = 1.0
        if i < fade_n:
            g = i / float(fade_n)
        elif i >= len(samples) - fade_n:
            g = (len(samples) - 1 - i) / float(fade_n)
        v = max(-1.0, min(1.0, x * scale * g))
        struct.pack_into("<h", pcm, i * 2, int(round(v * 32767.0)))

    path = os.path.join(OUT_DIR, filename)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(bytes(pcm))
    print(f"  [wav] wrote {filename} ({len(samples)} frames, {len(samples)/sr:.2f}s)")


class SVF:
    """Simple Chamberlin-style bandpass/lowpass filter for procedural synthesis."""
    def __init__(self, sr=SR):
        self.sr = float(sr)
        self.low = 0.0
        self.band = 0.0

    def process_bp(self, x, freq, q=4.0):
        f = min(0.85, 2.0 * math.sin(math.pi * max(20.0, min(freq, self.sr * 0.42)) / self.sr))
        damp = max(0.08, 1.0 / max(0.5, q))
        self.low += f * self.band
        high = x - self.low - damp * self.band
        self.band += f * high
        return self.band

    def process_lp(self, x, freq, q=1.0):
        self.process_bp(x, freq, q)
        return self.low


def gen_01_breath_chant():
    """Warm organic Aaa-Ooo vocal formant breath chant (2.0 s, C2 = 65.41 Hz base)."""
    n = int(2.0 * SR)
    rng = random.Random(101)
    f1, f2, f3 = SVF(), SVF(), SVF()
    nz_f = SVF()
    out = [0.0] * n
    ph = 0.0
    for i in range(n):
        t = i / float(SR)
        # Slow organic pitch vibrato around C2 (65.41 Hz * 2 = 130.81 Hz vocal fundamental)
        f0 = 130.81 * (1.0 + 0.008 * math.sin(2.0 * math.pi * 4.5 * t))
        ph = (ph + f0 / SR) % 1.0
        # Glottal pulse-like source
        glottal = (2.0 * ph - 1.0) + 0.5 * math.sin(2.0 * math.pi * ph)
        breath = nz_f.process_bp(rng.uniform(-1.0, 1.0), 1400.0 + 300.0 * math.sin(2.0 * math.pi * 0.5 * t), 2.5)
        src = 0.72 * glottal + 0.28 * breath
        # Morph A -> O -> U -> A
        m = 0.5 - 0.5 * math.cos(2.0 * math.pi * 0.5 * t)
        fc1 = 700.0 * (1.0 - m) + 340.0 * m
        fc2 = 1150.0 * (1.0 - m) + 820.0 * m
        fc3 = 2450.0 * (1.0 - m) + 2250.0 * m
        v = 1.2 * f1.process_bp(src, fc1, 6.0) + 0.85 * f2.process_bp(src, fc2, 7.5) + 0.4 * f3.process_bp(src, fc3, 9.0)
        out[i] = math.tanh(v * 0.9)
    return out


def gen_02_tribal_syllables():
    """Rhythmic percussive vocal syllables 'Wa-Ka-Ta-Hoo' (1.5 s)."""
    n = int(1.5 * SR)
    rng = random.Random(202)
    f1, f2, f3 = SVF(), SVF(), SVF()
    cons_f = SVF()
    out = [0.0] * n
    # 4 syllables: (start_s, dur_s, f0_hz, F1, F2, cons_hz)
    syls = [
        (0.00, 0.34, 130.8, 520.0, 920.0, 1800.0),   # Wa
        (0.37, 0.28, 146.8, 740.0, 1280.0, 3200.0),  # Ka
        (0.70, 0.30, 130.8, 680.0, 1650.0, 4200.0),  # Ta
        (1.04, 0.44, 110.0, 340.0, 820.0, 1400.0),   # Hoo
    ]
    ph = 0.0
    for i in range(n):
        t = i / float(SR)
        val = 0.0
        for st, dur, f0, c1, c2, chz in syls:
            if st <= t < st + dur:
                u = (t - st) / dur
                # Consonant burst in first 25 ms
                c_env = math.exp(-u * 22.0)
                v_env = min(1.0, u / 0.08) * math.exp(-max(0.0, u - 0.12) * 3.8)
                ph = (ph + (f0 * (1.0 + 0.12 * math.exp(-u * 14.0))) / SR) % 1.0
                glottal = (2.0 * ph - 1.0)
                nz = rng.uniform(-1.0, 1.0)
                cons = cons_f.process_bp(nz, chz, 3.0) * c_env * 1.4
                vox = (1.1 * f1.process_bp(glottal, c1 * (0.85 + 0.3 * u), 5.5)
                       + 0.85 * f2.process_bp(glottal, c2, 7.0)
                       + 0.35 * f3.process_bp(glottal, 2500.0, 8.0)) * v_env
                val += vox + cons
        out[i] = math.tanh(val * 1.1)
    return out


def gen_03_throat_overtone():
    """Harmonic-rich Tuvan/Khoomei overtone shimmer pitched at C2 (65.41 Hz, 2.0 s)."""
    n = int(2.0 * SR)
    f_ov = SVF()
    out = [0.0] * n
    ph = 0.0
    for i in range(n):
        t = i / float(SR)
        f0 = 65.40639
        ph = (ph + f0 / SR) % 1.0
        # Narrow pulse + saw for rich overtone series
        pulse = 1.0 if ph < 0.14 else -0.16
        saw = 2.0 * ph - 1.0
        src = 0.65 * pulse + 0.35 * saw
        # Sweep resonant harmonic overtone from 6th to 12th harmonic
        harm = 6.0 + 6.0 * (0.5 - 0.5 * math.cos(2.0 * math.pi * 0.5 * t))
        ov = f_ov.process_bp(src, f0 * harm, 14.0)
        out[i] = math.tanh(0.45 * src + 0.95 * ov)
    return out


def gen_04_wind_whisper():
    """Filtered airy breath & sibilant consonant texture (1.8 s)."""
    n = int(1.8 * SR)
    rng = random.Random(404)
    f1, f2, f3 = SVF(), SVF(), SVF()
    out = [0.0] * n
    for i in range(n):
        t = i / float(SR)
        nz = rng.uniform(-1.0, 1.0)
        swell = 0.45 + 0.55 * (0.5 - 0.5 * math.cos(2.0 * math.pi * t / 0.9))
        a = f1.process_bp(nz, 900.0 + 350.0 * math.sin(2.0 * math.pi * 1.1 * t), 3.0)
        b = f2.process_bp(nz, 2400.0 + 700.0 * math.cos(2.0 * math.pi * 0.7 * t), 4.5)
        c = f3.process_bp(nz, 5200.0, 3.5) * 0.45
        out[i] = math.tanh((a + 0.8 * b + c) * swell * 1.2)
    return out


def gen_05_wood_claves():
    """Crisp eucalyptus hardwood percussive knock transients (0.6 s)."""
    n = int(0.6 * SR)
    rng = random.Random(505)
    f1, f2 = SVF(), SVF()
    out = [0.0] * n
    hits = [0.0, 0.18, 0.34]
    for i in range(n):
        t = i / float(SR)
        v = 0.0
        for h in hits:
            dt = t - h
            if 0.0 <= dt < 0.16:
                # Dual hardwood modal resonance + short click
                env1 = math.exp(-dt * 42.0)
                env2 = math.exp(-dt * 95.0)
                click = rng.uniform(-1.0, 1.0) * math.exp(-dt * 320.0)
                mode = (math.sin(2.0 * math.pi * 680.0 * dt) * env1
                        + 0.7 * math.sin(2.0 * math.pi * 1490.0 * dt) * env2
                        + 0.4 * math.sin(2.0 * math.pi * 2680.0 * dt) * env2)
                v += mode + f1.process_bp(click, 1850.0, 4.0) * 1.8
        out[i] = math.tanh(v * 0.95)
    return out


def gen_06_shaman_pulse():
    """Formant-swept ceremonial vocal pulse (1.6 s, 4 rhythmic swells)."""
    n = int(1.6 * SR)
    rng = random.Random(606)
    f1, f2 = SVF(), SVF()
    out = [0.0] * n
    ph = 0.0
    for i in range(n):
        t = i / float(SR)
        beat = (t / 0.4) % 1.0
        env = (min(1.0, beat / 0.06) * math.exp(-max(0.0, beat - 0.06) * 4.2))
        f0 = 98.0 * (1.0 + 0.06 * math.exp(-beat * 12.0))
        ph = (ph + f0 / SR) % 1.0
        src = (2.0 * ph - 1.0) + 0.25 * rng.uniform(-1.0, 1.0)
        fc1 = 420.0 + 460.0 * env
        fc2 = 950.0 + 1150.0 * env
        v = (1.1 * f1.process_bp(src, fc1, 6.0) + 0.9 * f2.process_bp(src, fc2, 8.0)) * env
        out[i] = math.tanh(v * 1.1)
    return out


def gen_07_sub_growl_tex():
    """Gritty vocal-fry & lip-reed rasp texture (1.5 s, C2 = 65.41 Hz)."""
    n = int(1.5 * SR)
    rng = random.Random(707)
    lp = SVF()
    bp = SVF()
    out = [0.0] * n
    ph1 = 0.0
    ph2 = 0.0
    for i in range(n):
        t = i / float(SR)
        # Vocal fry sub-harmonic modulation
        ph1 = (ph1 + 65.40639 / SR) % 1.0
        ph2 = (ph2 + 32.70320 / SR) % 1.0
        fry = 1.0 if ph2 < 0.25 else -0.35
        reed = (1.0 if ph1 < 0.12 else -0.15) * (0.55 + 0.45 * fry)
        rasp = bp.process_bp(rng.uniform(-1.0, 1.0), 1600.0, 2.2) * 0.35
        v = lp.process_lp(reed + rasp, 2400.0 + 600.0 * math.sin(2.0 * math.pi * 1.3 * t), 1.4)
        out[i] = math.tanh(v * 1.6)
    return out


def gen_08_aether_choir():
    """Shimmering harmonic vocal pad texture pitched on C2/G2/C3/E3 (2.4 s)."""
    n = int(2.4 * SR)
    rng = random.Random(808)
    f1, f2, f3 = SVF(), SVF(), SVF()
    out = [0.0] * n
    freqs = [130.81, 196.00, 261.63, 329.63]
    phases = [0.0, 0.23, 0.51, 0.79]
    for i in range(n):
        t = i / float(SR)
        src = 0.0
        for idx, base_f in enumerate(freqs):
            vib = 1.0 + 0.005 * math.sin(2.0 * math.pi * (4.1 + idx * 0.37) * t + idx)
            phases[idx] = (phases[idx] + (base_f * vib) / SR) % 1.0
            src += (2.0 * phases[idx] - 1.0) * (0.32 if idx < 2 else 0.22)
        src += 0.10 * rng.uniform(-1.0, 1.0)
        m = 0.5 - 0.5 * math.cos(2.0 * math.pi * t / 2.4)
        v = (1.0 * f1.process_bp(src, 420.0 + 260.0 * m, 5.5)
             + 0.85 * f2.process_bp(src, 1100.0 + 820.0 * m, 7.0)
             + 0.55 * f3.process_bp(src, 2450.0 + 380.0 * m, 8.5))
        out[i] = math.tanh(v * 0.85)
    return out


def main():
    print(f"Generating 8 curated starter WAVs into {OUT_DIR} ...")
    write_mono_wav("01_Breath_Chant.wav",     gen_01_breath_chant())
    write_mono_wav("02_Tribal_Syllables.wav", gen_02_tribal_syllables())
    write_mono_wav("03_Throat_Overtone.wav",  gen_03_throat_overtone())
    write_mono_wav("04_Wind_Whisper.wav",     gen_04_wind_whisper())
    write_mono_wav("05_Wood_Claves.wav",      gen_05_wood_claves())
    write_mono_wav("06_Shaman_Pulse.wav",     gen_06_shaman_pulse())
    write_mono_wav("07_Sub_Growl_Tex.wav",    gen_07_sub_growl_tex())
    write_mono_wav("08_Aether_Choir.wav",     gen_08_aether_choir())
    print("Done.")


if __name__ == "__main__":
    main()
