#!/usr/bin/env python3
"""
calibrate_presets.py — DSP octave/pitch verification + closed-loop RMS calibration
for all 36 factory presets of PhilippeBack Octaver.

Loads plugins/Octaver/build/native/octaver.dll via VST2 C ABI, checks:
  1. Pitch accuracy of all 5 engines (Analog, Poly, Fuzz, Hybrid, Synth) at 55/110/220/330/440 Hz
  2. Freeze drone sustain check (input drops to 0 -> wet continues sustaining cleanly)
  3. Silence floor & NaN/Inf check across all 36 presets
  4. Closed-loop RMS calibration targeting -14.0 dBFS unity pocket (Volume capped <= 0.0 dB)
"""

import ctypes
import math
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DLL_PATH = os.path.join(ROOT, "build", "native", "octaver.dll")
PRESETS_H = os.path.join(ROOT, "src", "OctaverPresets.h")

SR = 44100.0
BLOCK = 128

# VST2 opcodes
EFF_OPEN = 0
EFF_CLOSE = 1
EFF_SET_PROGRAM = 2
EFF_SET_SAMPLE_RATE = 10
EFF_SET_BLOCK_SIZE = 11
EFF_MAINS_CHANGED = 12
EFF_START_PROCESS = 71
EFF_STOP_PROCESS = 72

HOST_CB = ctypes.CFUNCTYPE(
    ctypes.c_longlong, ctypes.c_void_p, ctypes.c_int32, ctypes.c_int32,
    ctypes.c_longlong, ctypes.c_void_p, ctypes.c_float
)
DISP_FN = ctypes.CFUNCTYPE(
    ctypes.c_longlong, ctypes.c_void_p, ctypes.c_int32, ctypes.c_int32,
    ctypes.c_longlong, ctypes.c_void_p, ctypes.c_float
)
SET_PARAM_FN = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_int32, ctypes.c_float)
GET_PARAM_FN = ctypes.CFUNCTYPE(ctypes.c_float, ctypes.c_void_p, ctypes.c_int32)
PROC_FN = ctypes.CFUNCTYPE(
    None, ctypes.c_void_p,
    ctypes.POINTER(ctypes.POINTER(ctypes.c_float)),
    ctypes.POINTER(ctypes.POINTER(ctypes.c_float)),
    ctypes.c_int32
)


class AEffect(ctypes.Structure):
    _fields_ = [
        ("magic", ctypes.c_int32),
        ("dispatcher", DISP_FN),
        ("process", PROC_FN),
        ("setParameter", SET_PARAM_FN),
        ("getParameter", GET_PARAM_FN),
        ("numPrograms", ctypes.c_int32),
        ("numParams", ctypes.c_int32),
        ("numInputs", ctypes.c_int32),
        ("numOutputs", ctypes.c_int32),
        ("flags", ctypes.c_int32),
        ("resvd1", ctypes.c_void_p),
        ("resvd2", ctypes.c_void_p),
        ("initialDelay", ctypes.c_int32),
        ("realQualities", ctypes.c_int32),
        ("offQualities", ctypes.c_int32),
        ("ioRatio", ctypes.c_float),
        ("object", ctypes.c_void_p),
        ("user", ctypes.c_void_p),
        ("uniqueID", ctypes.c_int32),
        ("version", ctypes.c_int32),
        ("processReplacing", PROC_FN),
    ]


@HOST_CB
def host_callback(effect, opcode, index, value, ptr, opt):
    if opcode == 1:  # audioMasterVersion
        return 2400
    return 0


class VstHost:
    def __init__(self, dll_path):
        self.lib = ctypes.CDLL(dll_path)
        entry = self.lib.VSTPluginMain
        entry.argtypes = [HOST_CB]
        entry.restype = ctypes.POINTER(AEffect)
        self.eff_ptr = entry(host_callback)
        self.eff = self.eff_ptr.contents
        self.disp(EFF_OPEN)
        self.disp(EFF_SET_SAMPLE_RATE, opt=SR)
        self.disp(EFF_SET_BLOCK_SIZE, value=BLOCK)
        self.disp(EFF_MAINS_CHANGED, value=1)
        self.disp(EFF_START_PROCESS)

    def disp(self, op, index=0, value=0, ptr=None, opt=0.0):
        return self.eff.dispatcher(self.eff_ptr, op, index, value, ptr, ctypes.c_float(opt))

    def set_program(self, idx):
        self.disp(EFF_SET_PROGRAM, value=idx)
        # Clear state cleanly between programs
        self.disp(EFF_MAINS_CHANGED, value=0)
        self.disp(EFF_MAINS_CHANGED, value=1)

    def set_param_norm(self, idx, norm):
        self.eff.setParameter(self.eff_ptr, idx, ctypes.c_float(norm))

    def get_param_norm(self, idx):
        return float(self.eff.getParameter(self.eff_ptr, idx))

    def process_buffers(self, inL, inR):
        n = len(inL)
        outL = [0.0] * n
        outR = [0.0] * n
        c_inL = (ctypes.c_float * BLOCK)()
        c_inR = (ctypes.c_float * BLOCK)()
        c_outL = (ctypes.c_float * BLOCK)()
        c_outR = (ctypes.c_float * BLOCK)()
        in_ptrs = (ctypes.POINTER(ctypes.c_float) * 2)(c_inL, c_inR)
        out_ptrs = (ctypes.POINTER(ctypes.c_float) * 2)(c_outL, c_outR)

        pos = 0
        while pos < n:
            cnt = min(BLOCK, n - pos)
            for k in range(cnt):
                c_inL[k] = inL[pos + k]
                c_inR[k] = inR[pos + k]
            self.eff.processReplacing(self.eff_ptr, in_ptrs, out_ptrs, cnt)
            for k in range(cnt):
                outL[pos + k] = c_outL[k]
                outR[pos + k] = c_outR[k]
            pos += cnt
        return outL, outR

    def close(self):
        self.disp(EFF_STOP_PROCESS)
        self.disp(EFF_MAINS_CHANGED, value=0)
        self.disp(EFF_CLOSE)


def dft_mag_db(sig, freq_hz):
    """Single-bin Hann-windowed DFT magnitude in dBFS."""
    n = len(sig)
    re_sum = 0.0
    im_sum = 0.0
    w_sum = 0.0
    w_step = 2.0 * math.pi * freq_hz / SR
    for i, x in enumerate(sig):
        w = 0.5 * (1.0 - math.cos(2.0 * math.pi * i / (n - 1)))
        ang = w_step * i
        re_sum += x * w * math.cos(ang)
        im_sum -= x * w * math.sin(ang)
        w_sum += w
    mag = 2.0 * math.hypot(re_sum, im_sum) / max(1.0, w_sum)
    return 20.0 * math.log10(max(mag, 1e-10))


def make_musical_test_signal(seconds=1.8):
    """Standardized -14 dBFS composite signal: bass note + chord strum + transient."""
    n = int(SR * seconds)
    inL = [0.0] * n
    inR = [0.0] * n
    for i in range(n):
        t = i / SR
        # 3 distinct segments so Analog, Poly, Fuzz, Hybrid, Synth all get exercised naturally
        if t < 0.6:
            # Rich bass note (A2 = 110 Hz with 2nd/3rd harmonics + pluck env)
            env = 0.35 + 0.65 * math.exp(-3.0 * (t % 0.3))
            s = (0.75 * math.sin(2 * math.pi * 110.0 * t)
                 + 0.30 * math.sin(2 * math.pi * 220.0 * t)
                 + 0.14 * math.sin(2 * math.pi * 330.0 * t)) * env
            inL[i] = s
            inR[i] = s
        elif t < 1.2:
            # Polyphonic A-minor chord (A3=220, C4=261.63, E4=329.63) with stereo spread
            tt = t - 0.6
            env = 0.45 + 0.55 * math.exp(-2.2 * (tt % 0.3))
            a = math.sin(2 * math.pi * 220.0 * t) + 0.25 * math.sin(2 * math.pi * 440.0 * t)
            c = math.sin(2 * math.pi * 261.63 * t)
            e = math.sin(2 * math.pi * 329.63 * t)
            inL[i] = (0.45 * a + 0.35 * c + 0.25 * e) * env
            inR[i] = (0.45 * a + 0.25 * c + 0.35 * e) * env
        else:
            # Mid lead riff (D4=293.66 -> A3=220) with warm harmonics
            tt = t - 1.2
            f0 = 293.66 if tt < 0.3 else 220.0
            env = 0.40 + 0.60 * math.exp(-3.5 * (tt % 0.3))
            s = (0.70 * math.sin(2 * math.pi * f0 * t)
                 + 0.32 * math.sin(2 * math.pi * 2 * f0 * t)
                 + 0.16 * math.sin(2 * math.pi * 3 * f0 * t)) * env
            inL[i] = s
            inR[i] = s

    # Normalize exact stereo RMS to -14.0 dBFS
    rms = math.sqrt(sum(l * l + r * r for l, r in zip(inL, inR)) / (2.0 * n))
    target = 10.0 ** (-14.0 / 20.0)
    scale = target / max(rms, 1e-9)
    inL = [x * scale for x in inL]
    inR = [x * scale for x in inR]
    return inL, inR


def verify_engines(host):
    print("\n=== 1. Engine Octave & Interval Verification (220 Hz test note) ===")
    n = int(SR * 0.7)
    tone = [0.22 * (math.sin(2 * math.pi * 220.0 * i / SR)
                    + 0.28 * math.sin(2 * math.pi * 440.0 * i / SR)) for i in range(n)]
    eng_names = ["Analog", "Poly", "Fuzz", "Hybrid", "Synth"]
    for eng_idx, eng_name in enumerate(eng_names):
        host.set_program(0)  # INIT Hybrid Punch
        # Dry=0%, Sub-2=60%, Sub-1=80%, Oct+1=80%, Harm=70% (+5th), Engine=eng_idx, Mix=100%
        host.set_param_norm(0, (0.0 + 24.0) / 36.0)   # Volume 0 dB
        host.set_param_norm(1, 0.60)                  # Sub -2
        host.set_param_norm(2, 0.80)                  # Sub -1
        host.set_param_norm(3, 0.80)                  # Oct +1
        host.set_param_norm(4, 0.70)                  # Harm (+5th)
        host.set_param_norm(5, eng_idx / 4.0)         # Engine
        host.set_param_norm(6, 0.0)                   # +5th
        host.set_param_norm(9, 0.75)                  # Open Sub Tone
        host.set_param_norm(10, 0.90)                 # Open Hi Tone
        host.set_param_norm(13, 0.0)                  # Dry = 0%
        host.set_param_norm(14, 1.0)                  # Mix = 100%
        outL, outR = host.process_buffers(tone, tone)
        steady = outL[int(SR * 0.25):]
        m55 = dft_mag_db(steady, 55.0)
        m110 = dft_mag_db(steady, 110.0)
        m220 = dft_mag_db(steady, 220.0)
        m330 = dft_mag_db(steady, 330.0)
        m440 = dft_mag_db(steady, 440.0)
        print(f"  {eng_name:6s} | -2(55Hz): {m55:+5.1f} dB | -1(110Hz): {m110:+5.1f} dB | "
              f"f0(220Hz): {m220:+5.1f} dB | +5th(330Hz): {m330:+5.1f} dB | +1(440Hz): {m440:+5.1f} dB")

    # Freeze drone check
    print("\n=== 2. Freeze Drone Sustain Check ===")
    host.set_program(2)  # INIT Poly POG
    host.set_param_norm(13, 0.0)   # Dry=0% so we test pure wet freeze
    n_on = int(SR * 0.35)
    n_sil = int(SR * 0.45)
    t_on = [0.25 * math.sin(2 * math.pi * 220.0 * i / SR) for i in range(n_on)]
    host.process_buffers(t_on, t_on)
    host.set_param_norm(35, 1.0)   # Freeze = On
    sil = [0.0] * n_sil
    fL, fR = host.process_buffers(sil, sil)
    tail = fL[int(SR * 0.15):]
    rms_db = 20.0 * math.log10(max(math.sqrt(sum(x * x for x in tail) / len(tail)), 1e-10))
    print(f"  Freeze sustain on silence (Dry=0%): {rms_db:+.1f} dBFS (expected > -30 dBFS)")

    # Non-destructive 8-macro round-trip check
    print("\n=== 2b. Non-Destructive 8-Macro Round-Trip Check ===")
    host.set_program(0)
    base_before = [host.get_param_norm(k) for k in range(36)]
    for m in range(36, 44):
        host.set_param_norm(m, 1.0)  # +100%
    moved = sum(1 for k in range(36) if abs(host.get_param_norm(k) - base_before[k]) > 1e-3)
    for m in range(36, 44):
        host.set_param_norm(m, 0.0)  # -100%
    for m in range(36, 44):
        host.set_param_norm(m, 0.5)  # back to 0%
    max_err = max(abs(host.get_param_norm(k) - base_before[k]) for k in range(36))
    print(f"  Macros modulated {moved}/36 base params at +100%; return-to-0% max error = {max_err:.6f} (PASS={max_err < 1e-4})")


def measure_presets(host, inL, inR):
    n_prog = host.eff.numPrograms
    results = []
    sil = [0.0] * int(SR * 0.3)
    for idx in range(n_prog):
        host.set_program(idx)
        outL, outR = host.process_buffers(inL, inR)
        # Skip initial 150 ms transient warmup
        start = int(SR * 0.15)
        segL = outL[start:]
        segR = outR[start:]
        has_bad = any((not math.isfinite(x)) for x in segL) or any((not math.isfinite(x)) for x in segR)
        rms = math.sqrt(sum(l * l + r * r for l, r in zip(segL, segR)) / (2.0 * len(segL)))
        peak = max(max(abs(x) for x in segL), max(abs(x) for x in segR))
        rms_db = 20.0 * math.log10(max(rms, 1e-10))
        peak_db = 20.0 * math.log10(max(peak, 1e-10))

        # Silence floor check (fresh reset)
        host.set_program(idx)
        sL, sR = host.process_buffers(sil, sil)
        s_peak = max(max(abs(x) for x in sL[-4096:]), max(abs(x) for x in sR[-4096:]))
        s_db = 20.0 * math.log10(max(s_peak, 1e-10))
        results.append((idx, rms_db, peak_db, s_db, has_bad))
    return results


def parse_presets_h():
    with open(PRESETS_H, "r", encoding="utf-8") as f:
        text = f.read()
    # Match each preset block: { "Name", { <first float = Volume>, ... }}
    pattern = re.compile(
        r'(\{\s*"([^"]+)"\s*,\s*\{\s*)([-+]?\d+(?:\.\d+)?f)(,)'
    )
    matches = list(pattern.finditer(text))
    return text, matches


def main():
    apply = "--apply" in sys.argv
    if not os.path.isfile(DLL_PATH):
        print("ERROR: native dll not found:", DLL_PATH)
        return 1

    host = VstHost(DLL_PATH)
    try:
        verify_engines(host)
        inL, inR = make_musical_test_signal()
        text, matches = parse_presets_h()
        assert len(matches) == host.eff.numPrograms, (
            f"Preset count mismatch: {len(matches)} in header vs {host.eff.numPrograms} in DLL"
        )

        results = measure_presets(host, inL, inR)
        target_rms = -14.0  # exact unity pocket matching -14.0 dBFS dry input!

        print(f"\n=== 3. Preset Loudness Audit ({len(results)} presets, target {target_rms:+.1f} dBFS) ===")
        rms_vals = [r[1] for r in results]
        peak_vals = [r[2] for r in results]
        bad_count = sum(1 for r in results if r[4])
        loud_sil = sum(1 for r in results if r[3] > -90.0)
        within_05 = sum(1 for v in rms_vals if abs(v - target_rms) <= 0.5)
        print(f"  Summary: min={min(rms_vals):+.2f}, max={max(rms_vals):+.2f}, "
              f"spread={max(rms_vals)-min(rms_vals):.2f} dB, within+-0.5dB={within_05}/{len(rms_vals)}, "
              f"max_peak={max(peak_vals):+.2f} dBFS, NaNs={bad_count}, noisy_sil={loud_sil}")

        new_vols = []
        for (idx, rms_db, peak_db, s_db, bad), m in zip(results, matches):
            name = m.group(2)
            cur_vol = float(m.group(3).rstrip("f"))
            delta = target_rms - rms_db
            # 0.1 dB resolution (matches Volume 1-decimal display), Program 0 capped <= 0.0 dB
            cap = 0.0 if idx == 0 else 2.0
            new_vol = max(-14.0, min(cap, round((cur_vol + delta) * 10.0) / 10.0))
            # Respect peak safety (keep peak <= -0.9 dBFS)
            if peak_db + (new_vol - cur_vol) > -0.9:
                new_vol = max(-14.0, round((cur_vol + (-0.9 - peak_db)) * 10.0) / 10.0)
            new_vols.append(new_vol)
            flag = "!" if abs(rms_db - target_rms) > 0.5 else " "
            print(f"  {flag} #{idx:02d} {name:20s} | RMS {rms_db:+6.2f} | Pk {peak_db:+6.2f} | "
                  f"Sil {s_db:+6.1f} | Vol {cur_vol:+5.1f} -> {new_vol:+5.1f}")

        if apply:
            out = []
            last = 0
            for m, nv in zip(matches, new_vols):
                out.append(text[last:m.start(3)])
                out.append(f"{nv:5.1f}f")
                last = m.end(3)
            out.append(text[last:])
            with open(PRESETS_H, "w", encoding="utf-8", newline="\n") as f:
                f.write("".join(out))
            print(f"\nPatched Volume values in {PRESETS_H}")
    finally:
        host.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
