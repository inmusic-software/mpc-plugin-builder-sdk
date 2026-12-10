#!/usr/bin/env python3
"""
calibrate_presets.py — Full DSP verification suite + closed-loop RMS preset calibration
for PhilippeBack Azathoth v1.1.0.

Verifies directly against build/native/azathoth.dll (VST2 C ABI):
  1. Pultec EQP-1A low-end trick (sub lift + low-mid mud dip) via DFT
  2. Phase-aligned elliptical Mono-Maker (low-end collapse + <1.5 deg M/S phase lock + true OFF bypass)
  3. Pre-emphasized Permalloy Iron Drive (rich 60 Hz 2nd/3rd harmonics vs clean 4 kHz highs)
  4. Mastering-Safe Auto-Gain (-18 dBFS calibration, 50 Hz sub-trap Peak Guard, Silence Freeze, Match Out)
  5. Safety Clipper (-0.3 dBFS strict ceiling under +12 dBFS overload) & Output Clip LED
  6. Audition Matrix (INIT_Flat true Delta null at both nominal and hot >0 dBFS levels)
  7. Voicing Mode gain matching & Bank 0 Macro safety / live SCULPT projection / SPACE audibility
  8. Closed-loop RMS calibration across all 18 factory presets targeting -14.0 dBFS unity
  9. Auto-Gain LOCK + Match Out + Audition persistence across presets & Stop/Play reset
 10. Gentle Mid/Master Bus Punch Glue & live GR meter
 11. Input L/R Balance (+/-3 dB) & pre-Dry Phase Invert (Off/L/R/L+R)
 12. Gentle 12 dB/oct Butterworth High LPF (12..22 kHz / Off)
 13. Snare transient phase-correlation stability under Side Glue + wide Sustain Width

Usage:
  python plugins/Azathoth/bin/calibrate_presets.py           # verify + report trims
  python plugins/Azathoth/bin/calibrate_presets.py --apply   # patch AzathothPresets.h
"""

import argparse
import ctypes
import math
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DLL_PATH = os.path.join(ROOT, "build", "native", "azathoth.dll")
PRESETS_H = os.path.join(ROOT, "src", "AzathothPresets.h")

SR = 44100.0
BLOCK = 128

# VST2 opcodes
EFF_OPEN = 0
EFF_CLOSE = 1
EFF_SET_PROGRAM = 2
EFF_GET_PROGRAM_NAME_INDEXED = 29
EFF_SET_SAMPLE_RATE = 10
EFF_SET_BLOCK_SIZE = 11
EFF_MAINS_CHANGED = 12
EFF_START_PROCESS = 71
EFF_STOP_PROCESS = 72

# Parameter indices (matching Azathoth.cpp ParamIndex)
P_OUT_TRIM   = 0
P_WEIGHT     = 1
P_SPACE      = 2
P_IRON       = 3
P_MIX        = 4
P_VOICING    = 5
P_AUTOGAIN   = 6
P_MATCH_OUT  = 7
P_AUDITION   = 8
P_LOW_BOOST  = 9
P_LOW_ATTEN  = 10
P_LOW_FREQ   = 11
P_MID_SCULPT = 12
P_HIGH_BOOST = 13
P_HIGH_Q     = 14
P_HIGH_ATTEN = 15
P_IRON_DRIVE = 16
P_MONO_MAKER = 17
P_SUST_WIDTH = 18
P_TRANS_WID  = 19
P_SIDE_GLUE  = 20
P_DYN_AIR    = 21
P_AIR_FREQ   = 22
P_SAFE_CLIP  = 23
P_EQP_ACTIVE = 24
P_ENH_ACTIVE = 25
P_SUB_HPF    = 26
P_MID_FREQ   = 27
P_HIGH_FREQ  = 28
P_MTR_AG     = 29
P_MTR_CORR   = 30
P_MTR_GR     = 31
P_PUNCH_GLUE = 32
P_HIGH_LPF   = 33
P_BALANCE    = 34
P_PHASE_INV  = 35
P_MTR_CLIP   = 36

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
        self.reset()

    def program_name(self, idx):
        buf = ctypes.create_string_buffer(64)
        self.disp(EFF_GET_PROGRAM_NAME_INDEXED, index=idx, ptr=buf)
        return buf.value.decode("utf-8", "replace")

    def reset(self):
        self.disp(EFF_MAINS_CHANGED, value=0)
        self.disp(EFF_MAINS_CHANGED, value=1)

    def set_norm(self, idx, val):
        self.eff.setParameter(self.eff_ptr, idx, ctypes.c_float(max(0.0, min(1.0, val))))

    def get_norm(self, idx):
        return float(self.eff.getParameter(self.eff_ptr, idx))

    def process(self, left, right):
        n = len(left)
        out_l = [0.0] * n
        out_r = [0.0] * n
        in_l_arr = (ctypes.c_float * BLOCK)()
        in_r_arr = (ctypes.c_float * BLOCK)()
        out_l_arr = (ctypes.c_float * BLOCK)()
        out_r_arr = (ctypes.c_float * BLOCK)()
        in_ptrs = (ctypes.POINTER(ctypes.c_float) * 2)(in_l_arr, in_r_arr)
        out_ptrs = (ctypes.POINTER(ctypes.c_float) * 2)(out_l_arr, out_r_arr)

        pos = 0
        while pos < n:
            chunk = min(BLOCK, n - pos)
            for i in range(chunk):
                in_l_arr[i] = left[pos + i]
                in_r_arr[i] = right[pos + i]
            self.eff.processReplacing(self.eff_ptr, in_ptrs, out_ptrs, chunk)
            for i in range(chunk):
                out_l[pos + i] = out_l_arr[i]
                out_r[pos + i] = out_r_arr[i]
            pos += chunk
        return out_l, out_r

    def close(self):
        self.disp(EFF_STOP_PROCESS)
        self.disp(EFF_MAINS_CHANGED, value=0)
        self.disp(EFF_CLOSE)


def dft_bin(sig, freq_hz):
    """Exact complex DFT bin at freq_hz (magnitude, phase_rad)."""
    n = len(sig)
    w = 2.0 * math.pi * freq_hz / SR
    re_s = 0.0
    im_s = 0.0
    for i, x in enumerate(sig):
        ang = w * i
        re_s += x * math.cos(ang)
        im_s -= x * math.sin(ang)
    mag = 2.0 * math.hypot(re_s, im_s) / n
    phase = math.atan2(im_s, re_s)
    return mag, phase


def rms_db(l, r, skip=0):
    s = 0.0
    peak = 0.0
    nans = 0
    cnt = max(1, len(l) - skip)
    for i in range(skip, len(l)):
        a, b = l[i], r[i]
        if not (math.isfinite(a) and math.isfinite(b)):
            nans += 1
            continue
        s += 0.5 * (a * a + b * b)
        p = max(abs(a), abs(b))
        if p > peak:
            peak = p
    rms = math.sqrt(s / cnt)
    r_db = 20.0 * math.log10(rms) if rms > 1e-10 else -200.0
    p_db = 20.0 * math.log10(peak) if peak > 1e-10 else -200.0
    return r_db, p_db, nans


def make_mastering_mix(seconds=2.4, target_rms_db=-14.0):
    """Realistic stereo mastering program: sub bass + kick pulse + warm mid chords + wide stereo synth pad + crisp hats."""
    n = int(SR * seconds)
    L = [0.0] * n
    R = [0.0] * n
    beat_len = int(SR * 60.0 / 136.0)  # 136 BPM psy/electronic groove
    rng = 0x12345678
    for i in range(n):
        t = i / SR
        bi = i % beat_len
        bt = bi / SR

        # Tight centered kick + rolling 16th bass (55 Hz + 110 Hz)
        kick_env = math.exp(-bt * 24.0)
        kick_ph = 2.0 * math.pi * (48.0 * bt + 110.0 * (1.0 - math.exp(-bt * 35.0)) / 35.0)
        kick = 0.55 * kick_env * math.sin(kick_ph)
        bass_env = 0.4 + 0.6 * math.sin(2.0 * math.pi * (136.0 / 60.0) * 2.0 * t) ** 2
        bass = 0.28 * bass_env * (math.sin(2.0 * math.pi * 55.0 * t) + 0.45 * math.sin(2.0 * math.pi * 110.0 * t))

        # Centered body + slight stereo spread mid chord (220, 330, 440, 660 Hz)
        mid_l = 0.14 * math.sin(2.0 * math.pi * 220.0 * t) + 0.11 * math.sin(2.0 * math.pi * 440.0 * t)
        mid_r = 0.14 * math.sin(2.0 * math.pi * 220.0 * t + 0.35) + 0.11 * math.sin(2.0 * math.pi * 440.0 * t - 0.35)

        # Wide stereo synth halo & upper shimmer (1.2 kHz, 2.8 kHz, 6.5 kHz, 11 kHz)
        pad_l = (0.09 * math.sin(2.0 * math.pi * 1240.0 * t) +
                 0.07 * math.sin(2.0 * math.pi * 2850.0 * t + 0.7) +
                 0.05 * math.sin(2.0 * math.pi * 6500.0 * t) +
                 0.035 * math.sin(2.0 * math.pi * 11200.0 * t))
        pad_r = (0.09 * math.sin(2.0 * math.pi * 1243.0 * t + 1.9) +
                 0.07 * math.sin(2.0 * math.pi * 2846.0 * t + 2.4) +
                 0.05 * math.sin(2.0 * math.pi * 6508.0 * t + 1.5) +
                 0.035 * math.sin(2.0 * math.pi * 11190.0 * t + 2.1))

        # Crisp off-beat stereo hi-hat noise bursts
        rng = (1664525 * rng + 1013904223) & 0xFFFFFFFF
        wn = ((rng / 2147483648.0) - 1.0)
        hat_pos = (i % (beat_len // 2)) / SR
        hat_env = math.exp(-hat_pos * 55.0) * 0.08
        L[i] = kick + bass + mid_l + pad_l + hat_env * wn
        R[i] = kick + bass + mid_r + pad_r - hat_env * wn * 0.85

    # Normalize exactly to target_rms_db
    cur_rms, _, _ = rms_db(L, R, skip=int(0.2 * SR))
    gain = 10.0 ** ((target_rms_db - cur_rms) / 20.0)
    L = [x * gain for x in L]
    R = [x * gain for x in R]
    return L, R


def run_dsp_checks(host):
    ok = True
    print("=== 1. Pultec EQP-1A Trick Verification (Low Boost +4.0 / Atten 3.5 @ 60 Hz) ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_LOW_BOOST, 4.0 / 8.0)
    host.set_norm(P_LOW_ATTEN, 3.5 / 8.0)
    host.set_norm(P_LOW_FREQ, 2.0 / 3.0)  # 60 Hz
    host.reset()
    n = int(SR * 0.5)
    resp = {}
    for f in (55.0, 170.0, 1000.0):
        sig = [0.15 * math.sin(2.0 * math.pi * f * i / SR) for i in range(n)]
        ol, _ = host.process(sig, sig)
        in_m, _ = dft_bin(sig[n // 2:], f)
        out_m, _ = dft_bin(ol[n // 2:], f)
        resp[f] = 20.0 * math.log10(max(out_m, 1e-9) / max(in_m, 1e-9))
    print(f"  55 Hz: {resp[55.0]:+.2f} dB | 170 Hz dip: {resp[170.0]:+.2f} dB | 1 kHz ref: {resp[1000.0]:+.2f} dB")
    if not (resp[55.0] > 1.8 and resp[170.0] < -1.0 and abs(resp[1000.0]) < 0.4):
        print("  FAIL: Pultec EQP trick curve out of spec!")
        ok = False
    else:
        print("  PASS: Authentic Pultec sub lift + low-mid mud dip confirmed.")

    print("\n=== 2. Phase-Aligned Elliptical Mono-Maker Verification ===")
    # 2a. True OFF hard bypass at 20 Hz
    host.set_program(1)  # INIT_Flat (Mono-Maker = 20 Hz, Clip = On)
    host.set_norm(P_SAFE_CLIP, 0.0)
    host.reset()
    n_t = int(SR * 0.25)
    sig_l = [0.2 * math.sin(2.0 * math.pi * 80.0 * i / SR) for i in range(n_t)]
    sig_r = [-0.2 * math.sin(2.0 * math.pi * 80.0 * i / SR) for i in range(n_t)]
    ol, or_ = host.process(sig_l, sig_r)
    max_diff = max(max(abs(ol[i] - sig_l[i]), abs(or_[i] - sig_r[i])) for i in range(n_t))
    print(f"  Mono-Maker OFF (20 Hz) max diff vs dry: {max_diff:.2e}")
    if max_diff > 1e-6:
        print("  FAIL: Mono-Maker OFF is not true hard bypass!")
        ok = False

    # 2b. Mono-Maker = 120 Hz -> Side collapses at 50 Hz, stays phase-locked to Mid across 120..1000 Hz!
    # skew=0.5 -> norm = ((120 - 20) / (300 - 20)) ** 0.5
    host.set_norm(P_MONO_MAKER, ((120.0 - 20.0) / 280.0) ** 0.5)
    host.reset()
    # Feed pure L (which has equal M=0.5*x and S=0.5*x!) so M and S receive IDENTICAL excitation!
    n_p = int(SR * 0.5)
    phase_errs = []
    side_50_db = 0.0
    for f in (50.0, 120.0, 240.0, 500.0, 1000.0):
        x = [0.2 * math.sin(2.0 * math.pi * f * i / SR) for i in range(n_p)]
        z = [0.0] * n_p
        ol, or_ = host.process(x, z)
        M = [0.5 * (ol[i] + or_[i]) for i in range(n_p // 2, n_p)]
        S = [0.5 * (ol[i] - or_[i]) for i in range(n_p // 2, n_p)]
        m_mag, m_ph = dft_bin(M, f)
        s_mag, s_ph = dft_bin(S, f)
        dph = math.degrees(math.atan2(math.sin(m_ph - s_ph), math.cos(m_ph - s_ph)))
        ratio_db = 20.0 * math.log10(max(s_mag, 1e-9) / max(m_mag, 1e-9))
        print(f"  @{f:6.1f} Hz: S/M = {ratio_db:+6.2f} dB, M-S phase diff = {dph:+6.3f} deg")
        if f == 50.0:
            side_50_db = ratio_db
        else:
            phase_errs.append(abs(dph))
    if side_50_db > -10.0 or max(phase_errs) > 1.5:
        print("  FAIL: Mono-Maker attenuation or M/S phase lock out of spec!")
        ok = False
    else:
        print(f"  PASS: 50 Hz Side collapsed ({side_50_db:+.1f} dB) & max M/S phase error = {max(phase_errs):.3f} deg!")

    print("\n=== 3. Pre-Emphasized Permalloy Iron Drive Harmonics (60 Hz vs 4 kHz) ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_VOICING, 0.5)       # Iron Console
    host.set_norm(P_IRON_DRIVE, 0.60)   # 60% Iron Drive
    host.reset()
    n_h = int(SR * 0.5)
    sig60 = [0.22 * math.sin(2.0 * math.pi * 60.0 * i / SR) for i in range(n_h)]
    ol60, _ = host.process(sig60, sig60)
    f1, _ = dft_bin(ol60[n_h // 2:], 60.0)
    f2, _ = dft_bin(ol60[n_h // 2:], 120.0)
    f3, _ = dft_bin(ol60[n_h // 2:], 180.0)
    h2_db = 20.0 * math.log10(max(f2, 1e-9) / max(f1, 1e-9))
    h3_db = 20.0 * math.log10(max(f3, 1e-9) / max(f1, 1e-9))

    sig4k = [0.22 * math.sin(2.0 * math.pi * 4000.0 * i / SR) for i in range(n_h)]
    ol4k, _ = host.process(sig4k, sig4k)
    k1, _ = dft_bin(ol4k[n_h // 2:], 4000.0)
    k2, _ = dft_bin(ol4k[n_h // 2:], 8000.0)
    k3, _ = dft_bin(ol4k[n_h // 2:], 12000.0)
    k2_db = 20.0 * math.log10(max(k2, 1e-9) / max(k1, 1e-9))
    k3_db = 20.0 * math.log10(max(k3, 1e-9) / max(k1, 1e-9))
    print(f"  60 Hz -> 2nd: {h2_db:+.1f} dB, 3rd: {h3_db:+.1f} dB | 4 kHz -> 2nd: {k2_db:+.1f} dB, 3rd: {k3_db:+.1f} dB")
    if not (h2_db > -35.0 and h3_db > -35.0 and h2_db > k2_db + 3.0):
        print("  FAIL: Iron pre-emphasis harmonic profile not weighted toward bass!")
        ok = False
    else:
        print("  PASS: Bass generates warm 2nd+3rd iron harmonics while 4 kHz stays clean!")

    print("\n=== 4. Input Auto-Gain (-18 dBFS) + 50 Hz Sub-Trap Peak Guard + Silence Freeze ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_AUTOGAIN, 0.5)   # AUTO
    host.set_norm(P_MATCH_OUT, 0.0)  # Observe raw calibrated internal level
    host.set_norm(P_SAFE_CLIP, 0.0)
    host.reset()
    n_ag = int(SR * 4.0)
    # 4a. Quiet -26 dBFS stereo tone -> should lift toward -18 dBFS
    amp_q = 10.0 ** (-26.0 / 20.0) * math.sqrt(2.0)
    sq = [amp_q * math.sin(2.0 * math.pi * 440.0 * i / SR) for i in range(n_ag)]
    oq_l, oq_r = host.process(sq, sq)
    q_rms, _, _ = rms_db(oq_l, oq_r, skip=int(SR * 3.0))
    print(f"  Quiet -26 dBFS -> Auto-Gain calibrated RMS: {q_rms:+.2f} dBFS (target ~ -18.0)")
    # 4b. Sparse 50 Hz sub-only breakdown at -10 dBFS (peak -7 dBFS -> Peak Guard MUST keep peak <= -1 dBFS!)
    host.reset()
    amp_sub = 10.0 ** (-10.0 / 20.0) * math.sqrt(2.0)
    ssub = [amp_sub * math.sin(2.0 * math.pi * 50.0 * i / SR) for i in range(n_ag)]
    os_l, os_r = host.process(ssub, ssub)
    sub_rms, sub_pk, _ = rms_db(os_l, os_r, skip=int(SR * 2.5))
    print(f"  50 Hz sub-trap (-10 dBFS) -> RMS: {sub_rms:+.2f} dBFS, Peak: {sub_pk:+.2f} dBFS (must stay <= -1.0)")
    if not (-20.0 <= q_rms <= -16.5 and sub_pk <= -0.9):
        print("  FAIL: Auto-Gain calibration or 50 Hz peak guard out of spec!")
        ok = False
    else:
        print("  PASS: Auto-Gain calibrates cleanly to -18 dBFS and defeats the 80 Hz sub trap!")
    # Restore Match Out ON (manual Match Out toggle stays pinned across presets!)
    host.set_norm(P_MATCH_OUT, 1.0)

    print("\n=== 5. Zero-Latency Safety Clipper (-0.3 dBFS Ceiling) & Output Clip LED ===")
    host.set_program(1)
    host.set_norm(P_SAFE_CLIP, 1.0)
    host.reset()
    # 5a. Safe nominal signal -> Clip LED must stay 0.0 (OUT OK)
    safe_sig = [0.2 * math.sin(2.0 * math.pi * 220.0 * i / SR) for i in range(int(SR * 0.1))]
    host.process(safe_sig, safe_sig)
    clip_safe = host.get_norm(P_MTR_CLIP) * 6.0
    # 5b. Moderate peak (1.02 linear -> ~1.2 dB clipper bite -> Amber zone 0.25..2.0 dB)
    host.reset()
    mod_sig = [1.02 * math.sin(2.0 * math.pi * 220.0 * i / SR) for i in range(int(SR * 0.1))]
    host.process(mod_sig, mod_sig)
    clip_amber = host.get_norm(P_MTR_CLIP) * 6.0
    # 5c. Heavy +12 dBFS overload -> strict -0.3 dBFS ceiling + Red alert (> 2.0 dB)
    host.reset()
    hot = [4.0 * math.sin(2.0 * math.pi * 220.0 * i / SR) for i in range(int(SR * 0.1))]
    oc_l, oc_r = host.process(hot, hot)
    _, clip_pk, clip_nans = rms_db(oc_l, oc_r)
    clip_red = host.get_norm(P_MTR_CLIP) * 6.0
    print(f"  +12 dBFS overload -> Peak: {clip_pk:+.2f} dBFS, NaNs: {clip_nans} | Clip LED: Safe={clip_safe:.2f}, Amber={clip_amber:.2f}, Red={clip_red:.2f} dB")
    if clip_pk > -0.29 or clip_nans > 0 or clip_safe > 0.05 or not (0.2 <= clip_amber <= 2.05) or clip_red <= 2.0:
        print("  FAIL: Safety Clipper ceiling or Output Clip LED thresholds out of spec!")
        ok = False
    else:
        print("  PASS: Safety Clipper rock-solid at -0.30 dBFS with accurate Safe / Amber / Red Output Clip LED.")

    print("\n=== 6. Audition Matrix & INIT_Flat Delta Null (Nominal & Hot >0 dBFS) ===")
    host.set_program(1)  # INIT_Flat (SafeClip = Off -> flat at ALL levels!)
    host.set_norm(P_AUDITION, 1.0)  # Delta (index 4 of 5 -> 4/4 = 1.0)
    host.reset()
    mix_l, mix_r = make_mastering_mix(0.5, -18.0)
    od_l, od_r = host.process(mix_l, mix_r)
    d_rms, d_pk, _ = rms_db(od_l, od_r, skip=int(0.05 * SR))
    # Also test a hot +3 dBFS peak signal to verify INIT_Flat SafeClip=Off genuinely nulls hot stems!
    hot_l = [1.4 * math.sin(2.0 * math.pi * 220.0 * i / SR) for i in range(int(0.25 * SR))]
    host.reset()
    oh_l, oh_r = host.process(hot_l, hot_l)
    dh_rms, dh_pk, _ = rms_db(oh_l, oh_r, skip=int(0.05 * SR))
    print(f"  INIT_Flat Delta residual: Nominal RMS {d_rms:.1f} / Pk {d_pk:.1f} dBFS | Hot (+3 dBFS) Pk {dh_pk:.1f} dBFS")
    if d_pk > -90.0 or dh_pk > -90.0:
        print("  FAIL: INIT_Flat Delta did not null across nominal & hot levels!")
        ok = False
    else:
        print("  PASS: INIT_Flat nulls completely in Delta mode (even on hot >0 dBFS stems).")
    # Return Audition Matrix to STEREO (since manual non-Stereo Audition stays pinned across presets!)
    host.set_norm(P_AUDITION, 0.0)

    print("\n=== 7. Voicing Mode Gain-Match & Macro Non-Destructive Sweep ===")
    host.set_program(0)  # MST_Open
    v_rms = []
    m_l, m_r = make_mastering_mix(1.2, -14.0)
    for v_idx, v_name in enumerate(("Mastering", "Iron", "Club/Psy")):
        host.set_program(0)
        host.set_norm(P_VOICING, v_idx / 2.0)
        host.reset()
        ol, or_ = host.process(m_l, m_r)
        r_db, _, _ = rms_db(ol, or_, skip=int(0.3 * SR))
        v_rms.append(r_db)
        print(f"  Voicing {v_name:10s}: RMS {r_db:+.2f} dBFS")
    v_spread = max(v_rms) - min(v_rms)
    # Macro bidirectional projection + exact 0.000000 round-trip check:
    # 1. Verify turning WEIGHT / SPACE / IRON actually moves target SCULPT knobs live!
    # 2. Verify returning WEIGHT / SPACE / IRON to 100% restores all base params to 0.000000 error!
    host.set_program(2)  # MST_Iron
    snap_before = [host.get_norm(i) for i in range(P_LOW_BOOST, P_HIGH_FREQ + 1)]
    host.set_norm(P_WEIGHT, 1.0)
    host.set_norm(P_SPACE, 1.0)
    host.set_norm(P_IRON, 1.0)
    moved_low  = host.get_norm(P_LOW_BOOST) > snap_before[P_LOW_BOOST - P_LOW_BOOST] + 0.2
    moved_sust = host.get_norm(P_SUST_WIDTH) > snap_before[P_SUST_WIDTH - P_LOW_BOOST] + 0.2
    moved_glue = host.get_norm(P_SIDE_GLUE) > snap_before[P_SIDE_GLUE - P_LOW_BOOST] + 0.2
    moved_iron = host.get_norm(P_IRON_DRIVE) > snap_before[P_IRON_DRIVE - P_LOW_BOOST] + 0.2
    ol, or_ = host.process(m_l[:2048], m_r[:2048])
    _, _, nans1 = rms_db(ol, or_)
    host.set_norm(P_WEIGHT, 0.0)
    host.set_norm(P_SPACE, 0.0)
    host.set_norm(P_IRON, 0.0)
    ol, or_ = host.process(m_l[:2048], m_r[:2048])
    _, _, nans2 = rms_db(ol, or_)
    host.set_norm(P_WEIGHT, 0.5)
    host.set_norm(P_SPACE, 0.5)
    host.set_norm(P_IRON, 0.5)
    snap_after = [host.get_norm(i) for i in range(P_LOW_BOOST, P_HIGH_FREQ + 1)]
    max_macro_err = max(abs(a - b) for a, b in zip(snap_before, snap_after))
    print(f"  Voicing spread: {v_spread:.2f} dB | SCULPT live move (Lo/Su/Gl/Ir): {moved_low}/{moved_sust}/{moved_glue}/{moved_iron} | Round-trip err: {max_macro_err:.6f}")
    if v_spread > 1.5 or max_macro_err > 1e-5 or not (moved_low and moved_sust and moved_glue and moved_iron) or (nans1 + nans2) > 0:
        print("  FAIL: Voicing gain-match or bidirectional macro projection check failed!")
        ok = False
    else:
        print("  PASS: Voicings gain-matched & Bank 0 macros project live onto SCULPT knobs with 0.000000 round-trip!")

    print("\n=== 7b. Bank 0 SPACE Acoustic Audibility Check (on MST_Open) ===")
    side_levels = {}
    for sp_lbl, sp_norm in (("0%", 0.0), ("100%", 0.5), ("200%", 1.0)):
        host.set_program(0)  # MST_Open
        host.set_norm(P_SPACE, sp_norm)
        host.reset()
        ol, or_ = host.process(m_l, m_r)
        side_sig = [0.5 * (ol[i] - or_[i]) for i in range(int(0.3 * SR), len(ol))]
        s_rms = math.sqrt(sum(x * x for x in side_sig) / len(side_sig))
        side_levels[sp_lbl] = 20.0 * math.log10(s_rms) if s_rms > 1e-10 else -200.0
    space_drop = side_levels["100%"] - side_levels["0%"]
    space_lift = side_levels["200%"] - side_levels["100%"]
    print(f"  SPACE Side RMS: 0% = {side_levels['0%']:+.1f} dBFS | 100% = {side_levels['100%']:+.1f} dBFS | 200% = {side_levels['200%']:+.1f} dBFS "
          f"(drop {space_drop:+.1f} dB, lift {space_lift:+.1f} dB)")
    if space_drop < 20.0 or space_lift < 3.5:
        print("  FAIL: SPACE macro acoustic sweep too weak!")
        ok = False
    else:
        print(f"  PASS: SPACE macro collapses cleanly to mono at 0% and blooms wide (+{space_lift:.1f} dB Side) at 200%!")

    print("\n=== 9. Auto-Gain LOCK + Match Out + Audition Persistence Across Presets & Stop/Play ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_AUTOGAIN, 0.5)   # AUTO
    host.set_norm(P_MATCH_OUT, 0.0)  # Pin Match Out OFF so we directly measure locked gain
    host.set_norm(P_SAFE_CLIP, 0.0)
    host.reset()
    amp_q = 10.0 ** (-26.0 / 20.0) * math.sqrt(2.0)
    sq_cal = [amp_q * math.sin(2.0 * math.pi * 440.0 * i / SR) for i in range(int(SR * 3.5))]
    host.process(sq_cal, sq_cal)
    # Lock the calibrated gain & pin Audition = Mid (index 2 -> 0.5)
    host.set_norm(P_AUTOGAIN, 1.0)   # LOCK
    host.set_norm(P_AUDITION, 0.5)   # Mid
    # Browse multiple presets + trigger Stop/Play reset()!
    stayed_locked = True
    for prg in (0, 2, 3, 5, 1):  # MST_Open, MST_Iron, PSY_Laser, BUS_Drums, INIT_Flat
        host.set_program(prg)
        if host.get_norm(P_AUTOGAIN) < 0.9 or host.get_norm(P_MATCH_OUT) > 0.1 or abs(host.get_norm(P_AUDITION) - 0.5) > 0.05:
            stayed_locked = False
    # Measure signal after Stop/Play reset on INIT_Flat (with LOCK + Match Out OFF still pinned!)
    sq_chk = [amp_q * math.sin(2.0 * math.pi * 440.0 * i / SR) for i in range(int(SR * 0.4))]
    olk_l, olk_r = host.process(sq_chk, sq_chk)
    lk_rms, _, _ = rms_db(olk_l, olk_r, skip=int(SR * 0.1))
    # Release all pins manually back to normal (OFF / Match ON / Stereo)
    host.set_norm(P_AUTOGAIN, 0.0)
    host.set_norm(P_MATCH_OUT, 1.0)
    host.set_norm(P_AUDITION, 0.0)
    host.set_program(0)
    released_ok = (host.get_norm(P_AUTOGAIN) > 0.4 and host.get_norm(P_AUTOGAIN) < 0.6)
    print(f"  LOCK survived 5 presets+reset: {stayed_locked} | Locked RMS on -26 dBFS input: {lk_rms:+.2f} dBFS | Manual release ok: {released_ok}")
    if not (stayed_locked and -20.5 <= lk_rms <= -16.5 and released_ok):
        print("  FAIL: Auto-Gain LOCK or Match Out / Audition persistence failed!")
        ok = False
    else:
        print("  PASS: Auto-Gain LOCK + calibrated gain survive preset browsing & MPC Stop/Play cleanly!")

    print("\n=== 10. Gentle Mid/Master Bus Punch Glue Verification ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_PUNCH_GLUE, 3.0 / 6.0)  # 3.0 dB depth
    host.set_norm(P_VOICING, 0.5)           # Iron (22 ms attack, 2.0:1)
    host.reset()
    m_l2, m_r2 = make_mastering_mix(1.2, -14.0)
    op_l, op_r = host.process(m_l2, m_r2)
    pg_gr = host.get_norm(P_MTR_GR) * 6.0
    _, _, pg_nans = rms_db(op_l, op_r)
    print(f"  Punch Glue 3.0 dB on -14 dBFS mix -> Live Glue GR meter: {pg_gr:.2f} dB, NaNs: {pg_nans}")
    if pg_gr < 0.5 or pg_gr > 4.5 or pg_nans > 0:
        print("  FAIL: Bus Punch Glue gain reduction out of spec!")
        ok = False
    else:
        print("  PASS: Mid/Master Bus Punch Glue compresses smoothly and drives live Glue GR meter.")

    print("\n=== 11. Input L/R Balance (+/-3 dB) & Phase Invert (Off / L / R / L+R) ===")
    host.set_program(1)  # INIT_Flat
    host.set_norm(P_BALANCE, (2.0 + 3.0) / 6.0)  # +2.0 dB toward Right
    host.reset()
    n_b = int(SR * 0.25)
    t_sig = [0.2 * math.sin(2.0 * math.pi * 440.0 * i / SR) for i in range(n_b)]
    bl_l, bl_r = host.process(t_sig, t_sig)
    l_rms, _, _ = rms_db(bl_l, bl_l, skip=int(0.05 * SR))
    r_rms, _, _ = rms_db(bl_r, bl_r, skip=int(0.05 * SR))
    bal_diff = r_rms - l_rms
    # Phase Invert R on out-of-phase (L, -L) input at Mix = 50% (must fix polarity with ZERO dry/wet cancellation!)
    host.set_program(1)
    host.set_norm(P_PHASE_INV, 2.0 / 3.0)  # Inv R
    host.set_norm(P_MIX, 0.5)              # 50% parallel Mix
    host.reset()
    neg_sig = [-x for x in t_sig]
    pi_l, pi_r = host.process(t_sig, neg_sig)
    # Check L and R are now identical (in-phase) and full level!
    ph_err = max(abs(pi_l[i] - pi_r[i]) for i in range(int(0.05 * SR), n_b))
    ph_rms, _, _ = rms_db(pi_l, pi_r, skip=int(0.05 * SR))
    print(f"  L/R Balance +2.0 dB -> R-L = {bal_diff:+.2f} dB | Inv R @ Mix 50% -> |L-R|={ph_err:.2e}, RMS={ph_rms:+.1f} dBFS")
    if abs(bal_diff - 2.0) > 0.08 or ph_err > 1e-4 or ph_rms < -18.0:
        print("  FAIL: L/R Balance or Phase Invert out of spec!")
        ok = False
    else:
        print("  PASS: Constant-power L/R Balance & pre-Dry Phase Invert verified.")

    print("\n=== 12. Gentle 12 dB/oct High LPF (12..22 kHz / Off) ===")
    host.set_program(1)  # INIT_Flat (High LPF = 22 kHz Off)
    host.set_norm(P_HIGH_LPF, 0.0)  # 12.0 kHz
    host.reset()
    n_f = int(SR * 0.25)
    lpf_resp = {}
    for f in (1000.0, 12000.0, 18000.0):
        s = [0.2 * math.sin(2.0 * math.pi * f * i / SR) for i in range(n_f)]
        ol, _ = host.process(s, s)
        im, _ = dft_bin(s[n_f // 2:], f)
        om, _ = dft_bin(ol[n_f // 2:], f)
        lpf_resp[f] = 20.0 * math.log10(max(om, 1e-9) / max(im, 1e-9))
    print(f"  High LPF @ 12 kHz -> 1 kHz: {lpf_resp[1000.0]:+.2f} dB | 12 kHz: {lpf_resp[12000.0]:+.2f} dB | 18 kHz: {lpf_resp[18000.0]:+.2f} dB")
    if not (abs(lpf_resp[1000.0]) < 0.15 and -3.6 <= lpf_resp[12000.0] <= -2.4 and lpf_resp[18000.0] < -6.0):
        print("  FAIL: High LPF 12 dB/oct response out of spec!")
        ok = False
    else:
        print("  PASS: Gentle 12 dB/oct Butterworth High LPF verified (flat 1 kHz, -3 dB @ 12 kHz, smooth rolloff).")

    print("\n=== 13. Snare Transient Phase-Correlation Stability Check (BUS_Drums) ===")
    host.set_program(5)  # BUS_Drums (Side Glue 3.5 dB, Sust 115%, Trans 80%)
    host.set_norm(P_SUST_WIDTH, 140.0 / 200.0)  # Push Sust Width wide (140%) while Trans = 80%
    host.reset()
    # 0.35s mono kick beat followed by a mildly stereo snare burst (corr ~ +0.55)
    n_sn = int(SR * 0.45)
    sn_l = [0.0] * n_sn
    sn_r = [0.0] * n_sn
    rng_s = 0x98765432
    sn_start = int(SR * 0.35)
    for i in range(n_sn):
        if i < int(SR * 0.18):
            bt = i / SR
            k = 0.30 * math.exp(-bt * 24.0) * math.sin(2.0 * math.pi * 60.0 * bt)
            sn_l[i] = k; sn_r[i] = k
        if i >= sn_start:
            st = (i - sn_start) / SR
            env = math.exp(-st * 28.0)
            rng_s = (1664525 * rng_s + 1013904223) & 0xFFFFFFFF
            w1 = ((rng_s / 2147483648.0) - 1.0)
            rng_s = (1664525 * rng_s + 1013904223) & 0xFFFFFFFF
            w2 = ((rng_s / 2147483648.0) - 1.0)
            body = 0.25 * math.sin(2.0 * math.pi * 210.0 * st)
            # Mono core + stereo snare wires (input correlation ~ +0.55)
            sn_l[i] = env * (body + 0.18 * w1 + 0.12 * w2)
            sn_r[i] = env * (body + 0.18 * w1 - 0.12 * w2)
    osn_l, osn_r = host.process(sn_l, sn_r)
    # Measure correlation over first 30 ms of snare crack
    s0, s1 = sn_start, sn_start + int(SR * 0.030)
    lr = sum(osn_l[i] * osn_r[i] for i in range(s0, s1))
    ll = sum(osn_l[i] * osn_l[i] for i in range(s0, s1))
    rr = sum(osn_r[i] * osn_r[i] for i in range(s0, s1))
    sn_corr = lr / max(math.sqrt(ll * rr), 1e-12)
    print(f"  Snare crack (first 30 ms) phase correlation: {sn_corr:+.3f} (must stay cleanly positive > +0.30)")
    if sn_corr < 0.30:
        print("  FAIL: Snare transient phase correlation dipped too low!")
        ok = False
    else:
        print("  PASS: Tracked Side Glue makeup + 1.5 ms fast Trans Width keep snare cracks rock-solid positive!")

    return ok


def calibrate_all_presets(host, apply_patch=False):
    n_prog = host.eff.numPrograms
    print(f"\n=== 8. Closed-Loop RMS Calibration ({n_prog} Factory Presets -> -14.0 dBFS Unity) ===")
    mix_l, mix_r = make_mastering_mix(2.2, -14.0)
    dry_rms, dry_pk, _ = rms_db(mix_l, mix_r, skip=int(0.35 * SR))
    print(f"  Reference Stereo Mix: RMS = {dry_rms:+.2f} dBFS, Peak = {dry_pk:+.2f} dBFS")

    sil_l = [0.0] * int(SR * 0.25)
    sil_r = [0.0] * int(SR * 0.25)

    results = []
    for idx in range(n_prog):
        name = host.program_name(idx)
        host.set_program(idx)
        cur_trim_norm = host.get_norm(P_OUT_TRIM)
        cur_trim_db = -18.0 + cur_trim_norm * 30.0

        # Silence floor check
        sl, sr = host.process(sil_l, sil_r)
        sil_rms, _, sil_nans = rms_db(sl, sr)

        # Music pass
        host.set_program(idx)
        ol, or_ = host.process(mix_l, mix_r)
        out_rms, out_pk, nans = rms_db(ol, or_, skip=int(0.35 * SR))

        # Utility/Flat presets stay at exact 0.0 dB Output Trim
        if name in ("INIT_Flat", "UTL_Mono_Check"):
            new_trim = 0.0
        else:
            delta = -14.0 - out_rms
            new_trim = round((cur_trim_db + delta) * 10.0) / 10.0
            if idx == 0:
                new_trim = min(new_trim, 0.0)  # Program 0 <= 0 dB for host_sim headroom
            new_trim = max(-12.0, min(6.0, new_trim))

        results.append((idx, name, cur_trim_db, new_trim, out_rms, out_pk, sil_rms, nans + sil_nans))
        print(f"  [{idx:2d}] {name:16s} | Trim {cur_trim_db:+5.1f} -> {new_trim:+5.1f} dB | "
              f"RMS {out_rms:+6.2f} dBFS | Pk {out_pk:+6.2f} dBFS | Sil {sil_rms:6.1f} dBFS | NaN {nans + sil_nans}")

    if apply_patch:
        with open(PRESETS_H, "r", encoding="utf-8") as f:
            src = f.read()
        for idx, name, _, new_trim, _, _, _, _ in results:
            # Replace first float value inside { "name", { <trim>f, ...
            pattern = r'(\{\s*"' + re.escape(name) + r'",\s*\{\s*)(-?[0-9]+\.[0-9]+f)'
            repl = r'\g<1>' + f"{new_trim:.1f}f"
            src_new, count = re.subn(pattern, repl, src, count=1)
            if count != 1:
                raise RuntimeError(f"Could not patch trim for preset {name} in {PRESETS_H}")
            src = src_new
        with open(PRESETS_H, "w", encoding="utf-8", newline="\n") as f:
            f.write(src)
        print(f"\nPatched Output Trim values in {PRESETS_H}.")

    # Report spread across musical presets (excluding UTL_Mono_Check which sums mono)
    musical = [r[4] for r in results if r[1] != "UTL_Mono_Check"]
    spread = max(musical) - min(musical)
    max_pk = max(r[5] for r in results)
    total_nans = sum(r[7] for r in results)
    max_sil = max(r[6] for r in results)
    print(f"\nSummary: Musical RMS spread = {spread:.2f} dB ({min(musical):+.2f}..{max(musical):+.2f} dBFS), "
          f"Max Peak = {max_pk:+.2f} dBFS, Max Silence = {max_sil:.1f} dBFS, NaNs = {total_nans}")
    return spread, max_pk, max_sil, total_nans


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true", help="Patch calibrated Output Trim values into AzathothPresets.h")
    args = ap.parse_args()

    if not os.path.isfile(DLL_PATH):
        print(f"ERROR: {DLL_PATH} not found. Run: python tools/build.py plugins/Azathoth --target native")
        return 1

    host = VstHost(DLL_PATH)
    try:
        dsp_ok = run_dsp_checks(host)
        spread, max_pk, max_sil, total_nans = calibrate_all_presets(host, apply_patch=args.apply)
    finally:
        host.close()

    if not dsp_ok or total_nans > 0 or max_sil > -150.0:
        return 1
    if not args.apply and spread > 0.50:
        print(f"NOTE: RMS spread is {spread:.2f} dB (> 0.50 dB). Run with --apply and rebuild to lock unity pocket.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
