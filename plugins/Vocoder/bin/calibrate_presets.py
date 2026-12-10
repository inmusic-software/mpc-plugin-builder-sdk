#!/usr/bin/env python3
"""Measure and RMS-calibrate all 100 presets of Vocoder via the compiled VST2 DLL.

Loads plugins/Vocoder/build/native/vocoder.dll directly via ctypes, renders a
standardized realistic vocal-modulator + sawtooth-chord-carrier signal (each at
-14.0 dBFS RMS) through every factory preset (routing L/R appropriately for
L->R, R->L, Internal, and Self modes), and reports per-preset RMS & Peak.

With --apply, writes calibrated Volume (param 0) trims back into
plugins/Vocoder/src/VocoderPresets.h so every preset sits in the same RMS pocket.
"""

import argparse
import ctypes
import math
import os
import re
import sys

BIN_DIR     = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR  = os.path.dirname(BIN_DIR)
DLL_PATH    = os.path.join(PLUGIN_DIR, "build", "native", "vocoder.dll")
PRESETS_H   = os.path.join(PLUGIN_DIR, "src", "VocoderPresets.h")

SR          = 44100
BLOCK       = 128
SECONDS     = 2.0
SKIP_SMP    = int(0.25 * SR)
TOTAL_SMP   = int(SECONDS * SR)

# VST2 opcodes
effOpen           = 0
effClose          = 1
effSetProgram     = 2
effGetProgramName = 5
effSetSampleRate  = 10
effSetBlockSize   = 11
effMainsChanged   = 12
effGetProgramNameIndexed = 29
effStartProcess   = 71
effStopProcess    = 72

c_intptr = ctypes.c_longlong if ctypes.sizeof(ctypes.c_void_p) == 8 else ctypes.c_long


class AEffect(ctypes.Structure):
    pass


AUDIO_MASTER_CB = ctypes.CFUNCTYPE(
    c_intptr, ctypes.POINTER(AEffect), ctypes.c_int32, ctypes.c_int32,
    c_intptr, ctypes.c_void_p, ctypes.c_float
)
DISPATCHER_PROC = ctypes.CFUNCTYPE(
    c_intptr, ctypes.POINTER(AEffect), ctypes.c_int32, ctypes.c_int32,
    c_intptr, ctypes.c_void_p, ctypes.c_float
)
PROCESS_PROC = ctypes.CFUNCTYPE(
    None, ctypes.POINTER(AEffect),
    ctypes.POINTER(ctypes.POINTER(ctypes.c_float)),
    ctypes.POINTER(ctypes.POINTER(ctypes.c_float)),
    ctypes.c_int32
)
SET_PARAM_PROC = ctypes.CFUNCTYPE(None, ctypes.POINTER(AEffect), ctypes.c_int32, ctypes.c_float)
GET_PARAM_PROC = ctypes.CFUNCTYPE(ctypes.c_float, ctypes.POINTER(AEffect), ctypes.c_int32)

AEffect._fields_ = [
    ("magic", ctypes.c_int32),
    ("dispatcher", DISPATCHER_PROC),
    ("process", PROCESS_PROC),
    ("setParameter", SET_PARAM_PROC),
    ("getParameter", GET_PARAM_PROC),
    ("numPrograms", ctypes.c_int32),
    ("numParams", ctypes.c_int32),
    ("numInputs", ctypes.c_int32),
    ("numOutputs", ctypes.c_int32),
    ("flags", ctypes.c_int32),
    ("resvd1", c_intptr),
    ("resvd2", c_intptr),
    ("initialDelay", ctypes.c_int32),
    ("realQualities", ctypes.c_int32),
    ("offQualities", ctypes.c_int32),
    ("ioRatio", ctypes.c_float),
    ("object", ctypes.c_void_p),
    ("user", ctypes.c_void_p),
    ("uniqueID", ctypes.c_int32),
    ("version", ctypes.c_int32),
    ("processReplacing", PROCESS_PROC),
    ("processDoubleReplacing", ctypes.c_void_p),
    ("future", ctypes.c_char * 56),
]


def host_callback(effect, opcode, index, value, ptr, opt):
    if opcode == 1:  # audioMasterVersion
        return 2400
    return 0


def build_test_signals():
    """Synthesize realistic vocal modulator and bright polyphonic synth carrier at -14 dBFS RMS."""
    vocal = [0.0] * TOTAL_SMP
    synth = [0.0] * TOTAL_SMP

    ph_v = 0.0
    # 3-voice C minor sawtooth chord carrier (C3, Eb3, G3, C4)
    car_freqs = [130.81, 155.56, 196.00, 261.63]
    car_ph = [0.0, 0.23, 0.51, 0.77]

    # Simple 1-pole vocal tilt filter state to match human voice -6 dB/oct + formant energy
    lp = 0.0
    seed = 0x12345678

    for n in range(TOTAL_SMP):
        t = n / SR
        # Vocal melody gliding across C3..G3 with phrasing envelope (active syllables)
        f0 = 165.0 + 35.0 * math.sin(2.0 * math.pi * 0.85 * t)
        ph_v = (ph_v + f0 / SR) % 1.0
        # Glottal buzz (rich harmonics) + formant bumps (F1 ~ 650 Hz, F2 ~ 1700 Hz, F3 ~ 2800 Hz)
        glottal = 2.0 * ph_v - 1.0
        lp = lp + 0.18 * (glottal - lp)
        f1 = 0.45 * math.sin(2.0 * math.pi * (600.0 + 180.0 * math.sin(2.0 * math.pi * 1.7 * t)) * t)
        f2 = 0.30 * math.sin(2.0 * math.pi * (1750.0 + 420.0 * math.sin(2.0 * math.pi * 2.3 * t)) * t)
        f3 = 0.16 * math.sin(2.0 * math.pi * 2850.0 * t)
        # Mild syllabic modulation (keeps RMS realistic, never silent long)
        syl = 0.55 + 0.45 * math.sin(2.0 * math.pi * 3.0 * t)
        # Light consonant hiss burst
        seed = (1664525 * seed + 1013904223) & 0xFFFFFFFF
        noi = ((seed / 2147483648.0) - 1.0) * 0.06
        vocal[n] = (0.75 * lp + f1 + f2 + f3 + noi) * syl

        # Bright 4-voice polyphonic sawtooth chord carrier
        s = 0.0
        for i, cf in enumerate(car_freqs):
            car_ph[i] = (car_ph[i] + cf / SR) % 1.0
            s += (2.0 * car_ph[i] - 1.0)
        synth[n] = s * 0.25

    def norm_rms(buf, target_db=-14.0):
        rms = math.sqrt(sum(x * x for x in buf) / len(buf))
        gain = (10.0 ** (target_db / 20.0)) / max(rms, 1e-9)
        return [x * gain for x in buf]

    return norm_rms(vocal, -14.0), norm_rms(synth, -14.0)


def parse_modes_from_header():
    with open(PRESETS_H, "r", encoding="utf-8") as f:
        text = f.read()
    # Match rows: { "NAME", vol, mode, mix, makeup, ...
    pat = re.compile(
        r'\{\s*"([^"]+)"\s*,\s*([-+]?\d+(?:\.\d+)?f)\s*,\s*(\d+)\s*,\s*(\d+(?:\.\d+)?f?)\s*,\s*([-+]?\d+(?:\.\d+)?f)\s*,'
    )
    rows = []
    for m in pat.finditer(text):
        rows.append((m.group(1), float(m.group(2).rstrip("f")), int(m.group(3)), float(m.group(5).rstrip("f"))))
    return rows


def measure_all():
    if not os.path.isfile(DLL_PATH):
        raise FileNotFoundError(f"Build native DLL first: {DLL_PATH}")

    rows_meta = parse_modes_from_header()
    vocal, synth = build_test_signals()

    lib = ctypes.CDLL(DLL_PATH)
    lib.VSTPluginMain.argtypes = [AUDIO_MASTER_CB]
    lib.VSTPluginMain.restype = ctypes.POINTER(AEffect)

    cb = AUDIO_MASTER_CB(host_callback)
    eff_ptr = lib.VSTPluginMain(cb)
    eff = eff_ptr.contents

    eff.dispatcher(eff_ptr, effOpen, 0, 0, None, 0.0)
    eff.dispatcher(eff_ptr, effSetSampleRate, 0, 0, None, float(SR))
    eff.dispatcher(eff_ptr, effSetBlockSize, 0, BLOCK, None, 0.0)
    eff.dispatcher(eff_ptr, effMainsChanged, 0, 1, None, 0.0)
    eff.dispatcher(eff_ptr, effStartProcess, 0, 0, None, 0.0)

    inL_buf  = (ctypes.c_float * BLOCK)()
    inR_buf  = (ctypes.c_float * BLOCK)()
    outL_buf = (ctypes.c_float * BLOCK)()
    outR_buf = (ctypes.c_float * BLOCK)()
    in_ptrs  = (ctypes.POINTER(ctypes.c_float) * 2)(inL_buf, inR_buf)
    out_ptrs = (ctypes.POINTER(ctypes.c_float) * 2)(outL_buf, outR_buf)

    n_progs = eff.numPrograms
    assert n_progs == len(rows_meta), f"DLL has {n_progs} programs, header has {len(rows_meta)}"

    results = []
    name_buf = ctypes.create_string_buffer(64)

    for p in range(n_progs):
        eff.dispatcher(eff_ptr, effSetProgram, 0, p, None, 0.0)
        eff.dispatcher(eff_ptr, effGetProgramName, 0, 0, name_buf, 0.0)
        pname = name_buf.value.decode("utf-8", errors="replace")
        _, cur_vol, mode, cur_mkp = rows_meta[p]

        # Reset DSP state cleanly between presets
        eff.dispatcher(eff_ptr, effMainsChanged, 0, 0, None, 0.0)
        eff.dispatcher(eff_ptr, effMainsChanged, 0, 1, None, 0.0)

        sum_sq = 0.0
        peak = 0.0
        counted = 0

        for pos in range(0, TOTAL_SMP - BLOCK + 1, BLOCK):
            if mode == 0:  # L->R
                for i in range(BLOCK):
                    inL_buf[i] = vocal[pos + i]
                    inR_buf[i] = synth[pos + i]
            elif mode == 1:  # R->L
                for i in range(BLOCK):
                    inL_buf[i] = synth[pos + i]
                    inR_buf[i] = vocal[pos + i]
            else:  # Internal (2) or Self (3)
                for i in range(BLOCK):
                    inL_buf[i] = vocal[pos + i]
                    inR_buf[i] = vocal[pos + i]

            eff.processReplacing(eff_ptr, in_ptrs, out_ptrs, BLOCK)

            if pos >= SKIP_SMP:
                for i in range(BLOCK):
                    ol = outL_buf[i]
                    or_ = outR_buf[i]
                    sum_sq += 0.5 * (ol * ol + or_ * or_)
                    a = abs(ol) if abs(ol) >= abs(or_) else abs(or_)
                    if a > peak:
                        peak = a
                counted += BLOCK

        rms = math.sqrt(sum_sq / max(counted, 1))
        rms_db  = 20.0 * math.log10(max(rms, 1e-10))
        peak_db = 20.0 * math.log10(max(peak, 1e-10))
        results.append((p, pname, mode, cur_vol, cur_mkp, rms_db, peak_db))

    eff.dispatcher(eff_ptr, effStopProcess, 0, 0, None, 0.0)
    eff.dispatcher(eff_ptr, effMainsChanged, 0, 0, None, 0.0)
    eff.dispatcher(eff_ptr, effClose, 0, 0, None, 0.0)
    return results


def apply_trims(results, target_rms_db):
    with open(PRESETS_H, "r", encoding="utf-8") as f:
        text = f.read()

    new_vals = {}
    for p, pname, mode, cur_vol, cur_mkp, rms_db, peak_db in results:
        delta = target_rms_db - rms_db
        # Keep factory preset Volume <= 0.0 dB so no preset ever digitally clips even on hot 0 dBFS inputs;
        # put any needed positive lift into Makeup (up to +15.0 dB) before the soft clipper!
        nv = cur_vol + delta
        nm = cur_mkp
        if nv > 0.0:
            extra = nv
            add_m = min(extra, 15.0 - nm)
            nm += add_m
            nv -= add_m
        if (peak_db + (nv - cur_vol)) > -0.8:
            nv = cur_vol + (-0.8 - peak_db)
        nv = round(max(-15.0, min(0.0, nv)), 1)
        nm = round(max(0.0, min(16.0, nm)), 1)
        new_vals[pname] = (nv, nm)

    pat = re.compile(
        r'(\{\s*"([^"]+)"\s*,\s*)([-+]?\d+(?:\.\d+)?f)(\s*,\s*\d+\s*,\s*\d+(?:\.\d+)?f?\s*,\s*)([-+]?\d+(?:\.\d+)?f)(\s*,)'
    )

    def repl(m):
        pname = m.group(2)
        if pname in new_vals:
            v, mk = new_vals[pname]
            return f"{m.group(1)}{v:5.1f}f{m.group(4)}{mk:4.1f}f{m.group(6)}"
        return m.group(0)

    updated, count = pat.subn(repl, text)
    assert count == len(results), f"Replaced {count} rows, expected {len(results)}"
    with open(PRESETS_H, "w", encoding="utf-8") as f:
        f.write(updated)
    print(f"Applied RMS-calibrated Volume + Makeup trims to {count} presets (target {target_rms_db:.1f} dBFS).")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--target", type=float, default=-17.5, help="Target RMS in dBFS (default -17.5)")
    ap.add_argument("--apply", action="store_true", help="Patch VocoderPresets.h with calibrated trims")
    args = ap.parse_args()

    results = measure_all()
    rms_vals = [r[5] for r in results]
    peak_vals = [r[6] for r in results]
    min_r, max_r = min(rms_vals), max(rms_vals)
    avg_r = sum(rms_vals) / len(rms_vals)
    max_p = max(peak_vals)

    print(f"Measured {len(results)} presets:")
    print(f"  RMS  range: {min_r:6.2f} .. {max_r:6.2f} dBFS  (spread {max_r - min_r:.2f} dB, avg {avg_r:.2f} dBFS)")
    print(f"  Peak max  : {max_p:6.2f} dBFS")

    outliers = [r for r in results if abs(r[5] - args.target) > 1.0]
    print(f"  Outliers (>1.0 dB from {args.target:.1f} dBFS): {len(outliers)}")
    for p, pname, mode, cur_vol, cur_mkp, rms_db, peak_db in outliers[:25]:
        print(f"    [{p:2d}] {pname:<22s} mode={mode} vol={cur_vol:+5.1f} mkp={cur_mkp:4.1f} rms={rms_db:6.2f} peak={peak_db:6.2f}")

    if args.apply:
        apply_trims(results, args.target)


if __name__ == "__main__":
    main()
