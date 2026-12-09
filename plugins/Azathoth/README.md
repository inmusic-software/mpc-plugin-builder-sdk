# Azathoth — 1-Slot Mastering & Bus Processor for Akai MPC

**By PhilippeBack · Version 1.0.0 · UID `AZTH` · Standalone MPC & MPC Sample (Knob FX)**

> *"The nuclear core locked at the dead center of the universe while everything else orbits wide around it."*

![Azathoth Master Console](doc/master_preview.png)

## What Azathoth Is

Standalone Akai MPC tracks and master buses give you only **4 insert slots**. **Azathoth** consolidates an entire mastering & bus-finishing chain—a **Pultec EQP-1A / MEQ-5 hybrid equalizer**, a **Pre-Emphasized Permalloy Iron transformer drive**, a **zero-phase Mid/Side mastering enhancer**, **mastering-safe -18 dBFS Input Auto-Gain**, a **-0.3 dBFS zero-latency Safety Clipper**, an **Audition Matrix**, and **3 live hardware telemetry meters**—into **one single insert slot** at **~0.5% desktop CPU (~1.5–3% of one ARMv7 core)** with zero online DRM or activation servers.

---

## Core Architecture

1. **Mastering-Safe Input Auto-Gain (`OFF / AUTO / LOCK`)**
   - Calibrates incoming stems and buses to **-18.0 dBFS RMS (0 VU)** so saturation, Side Glue, and Dynamic Air hit their exact nonlinear sweet spot on every project.
   - Uses a **30 Hz 1st-order detector HPF** (DC/infrasonic rejection—immune to the 80 Hz sub-breakdown trap), a **True-Peak Guard (-1.0 dBFS)**, **300 ms RMS / 1.5 s attack / 2.5 s release** mastering ballistics, and a **-48 dBFS Silence Freeze** gate.
   - **Match Out** toggle divides the processed wet path by the applied Auto-Gain before Dry/Wet mixing so A/B bypass checks and parallel blends stay 100% level-matched.
2. **Pultec EQP-1A + MEQ-5 Hybrid EQ** *(independent `EQP Active` bypass)*
   - Pre-EQP **12 dB/oct Butterworth Sub HPF** (`20..120 Hz`, true hard bypass at `20 Hz`).
   - Authentic **EQP-1A Low Trick** (`20 / 30 / 60 / 100 Hz`): simultaneous `Low Boost` + offset `Low Atten` delivers sub-bass weight (`+2.5 dB @ 55 Hz`) paired with a surgical low-mid mud carve (`-2.6 dB @ 170 Hz`).
   - **MEQ-5 Proportional-Q Mid Sculpt** (`200..4000 Hz`, `-6..+6 dB`).
   - **EQP-1A High Band**: variable-Q `High Boost` (`3..16 kHz`, `Broad / Medium / Tight`) + separate silky `High Atten` roll-off shelf.
3. **Pre-Emphasized Permalloy Iron Drive**
   - **105 Hz low-shelf Pre-Emphasis** before a zero-transcendental **1st-order ADAA asymmetric soft-clipper** (`f(u) = u / sqrt(1 + u^2)`), followed by exact inverse **De-Emphasis** and a 12 Hz DC blocker.
   - Bass hits the transformer core earlier than hi-hats, generating warm 2nd & 3rd bass harmonics that translate on small speakers without making cymbals brittle, complete with **Auto-Gain Linked Push** trim compensation.
4. **Zero-Phase M/S Mastering Enhancer** *(independent `Enh Active` bypass)*
   - **Phase-Aligned Elliptical Mono-Maker (`20..300 Hz`)**: Linkwitz-Riley 12 dB/oct HPF on Side paired with an exact bilinear 1st-order All-Pass on Mid (**0.003° max M/S phase error**), applied post-parallel-mix so parallel buses never suffer low-end phase cancellation, with **true hard bypass at `20 Hz`**.
   - **Side Glue Compressor (`0..6 dB`)**: gentle feed-forward soft-knee RMS/peak compressor on Side with program-dependent release and cohesive auto-makeup.
   - **Dynamic Air (`5..16 kHz`, `0..+6 dB`)**: parallel high-shelf shimmer on Side coupled with a fast 5 kHz HF de-harshing detector so quiet pads bloom while loud cymbals stay silky.
   - **Slew-Limited Transient vs. Sustain Width**: dual envelope follower separates centered drum hits (`Trans Width 70..130%`) from blooming pads/reverbs (`Sust Width 0..200%`) with an anti-flutter slew limiter.
5. **Zero-Latency Safety Clipper (`-0.3 dBFS`) & Audition Matrix (`ST / MONO / MID / SIDE / DELTA`)**
   - Linear below `-2.16 dBFS`, C1-smooth rational ceiling strictly bounded below `-0.30 dBFS`.
   - One-tap monitoring on Page 1 for Stereo, Mono sum, Mid solo, headphone-friendly Side solo, and Wet-Dry Delta.
6. **3 Calibrated Voicing Circuits** (`MASTER`, `IRON`, `CLUB`)
   - Gain-matched within **0.05 dB** for zero-jump live auditioning.

---

## Touchscreen Pages & Q-Link Architecture

| Tab | Purpose | Controls |
|---|---|---|
| **`MASTER`** | Perform / Master Console | Direct-tap **Voicing** (`MASTER / IRON / CLUB`), **Audition Matrix** (`ST / MONO / MID / SIDE / DELTA`), **Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`), **3 Live Telemetry Meters** (7-LED Calibration Bar, Phase Correlation, Side Glue GR), and **Bank 0 Macros** (`WEIGHT`, `SPACE`, `IRON`, `MIX`) |
| **`SCULPT`** | Full 4×4 Mastering Rack | **Row 1 (EQP LO)**: `Low Boost`, `Low Atten`, `Low Freq`, `Mid Sculpt` · **Row 2 (EQP HI)**: `High Boost`, `High Q`, `High Atten`, `Iron Drive` · **Row 3 (SPACE)**: `Mono-Maker`, `Sust Width`, `Trans Width`, `Side Glue` · **Row 4 (FINISH)**: `Dynamic Air`, `Air Freq`, `Mix`, `Output Trim` |
| **`UTILITY`** | Frequencies, Bypasses & Routing | **Row 1 (TONE)**: `Sub HPF`, `Mid Freq`, `High Freq`, `Safety Clip` · **Row 2 (STAGE)**: `EQP Active`, `Enh Active`, `Auto-Gain`, `Match Out` · **Row 3 (ROUTE)**: `Voicing`, `Audition`, `Output Trim`, `Mix` |

---

## MPC Sample Knob FX Mapping

Azathoth runs on **MPC Sample** (firmware **v1.4.0+**) as a **Knob FX** effect, loading Program 0 (`MST_Open`) by default:

| Knob | Normal | Parameter | SHIFT Held | Parameter |
|---|---|---|---|---|
| **Knob 1** | `Weight` | `[1] WEIGHT` (0–200%) | `Voicing` | `[5] Voicing` (Mastering / Iron / Club/Psy) |
| **Knob 2** | `Space` | `[2] SPACE` (0–200%) | `MonoHz` | `[17] Mono-Maker` (Off / 21–300 Hz) |
| **Knob 3** | `Iron` | `[3] IRON` (0–200%) | `Mix` | `[4] Mix` (0–100%) |

---

## Factory Presets (12 RMS-Calibrated Programs, `0.10 dB` Spread)

| # | Preset | Voicing | Intent |
|---|---|---|---|
| 0 | `MST_Open` | Mastering | Transparent mastering glass sheen, gentle tail bloom, zero center smear *(Program 0 / MPC Sample default)* |
| 1 | `INIT_Flat` | Mastering | 100% neutral zero-coloration starting template (nulls cleanly in `DELTA`) |
| 2 | `MST_Iron` | Iron | Heavy analog console cohesion with tight 60 Hz Pultec low-end trick & Permalloy drive |
| 3 | `PSY_Laser` | Club/Psy | Rolling 16th-note bassline clarity; carves 150–250 Hz mud, 140 Hz Mono-Maker |
| 4 | `PSY_Wide` | Club/Psy | Massive 3D psychedelic width on leads, FM zaps, and reverb tails (`160 Hz` Mono-Maker, `145%` Sustain Width) |
| 5 | `BUS_Drums` | Iron | Snappy centered kick/snare transients (`80%`) with wide cymbal/room tails (`115%`), `85%` parallel mix |
| 6 | `BUS_Bass` | Club/Psy | Collapses bass bus to laser-tight mono (`220 Hz`) with pre-emphasized Iron 2nd-harmonic growl |
| 7 | `BUS_Synths` | Mastering | Carves space for bass (`180 Hz` Mono-Maker) while wrapping airy wide synth halos around the mix |
| 8 | `HH_SP1200` | Iron | Heavy Permalloy transformer grit (`60%`), rolled-off highs, knocking `100 Hz` boom-bap thump |
| 9 | `SYN_Tape_80s` | Iron | Warm neon synthwave sheen, thick 60 Hz bottom, smooth top-end compression |
| 10 | `FX_Smash` | Iron | Parallel Permalloy destruction (`85%` drive, `65%` mix) & wide industrial/darkpsy stereo bloom |
| 11 | `UTL_Mono_Check` | Mastering | Instant zero-coloration mono sum for phase and balance verification |

---

## Installation Requirements

### Standalone Akai MPC (MPC X, X SE, Live, Live II, Live III, One, One+, Key 61, Key 37, Force, XL)
- Requires **MPC OS 3.10.1 or later**.
- Enable external plugins on the MPC: **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**.
- Copy `build/PhilippeBack - VST - Azathoth/` into a top-level `VST2 Plugins` folder on an MPC drive (internal storage recommended over `noexec` removable SD cards), or install over your network via `tools/mpc_remote.py`.

### Akai MPC Sample (Knob FX)
- Requires **MPC Sample firmware v1.4.0 or later**.
- Enable **MIDI Config → Dev Enhancements (Beta) → Dev Enhancements (Beta)** and **Custom Plug-In Support**.
- Enter **Project → SD Card Access** mode over USB, copy `build/PhilippeBack - VST - Azathoth/` into `VST2 Plugins/` on the microSD card, safely eject on the computer, then exit SD Card Access mode.

---

## Documentation & Verification

- **Complete Reference Manual**: [doc/MANUAL.md](doc/MANUAL.md)
- **Visual Training Course (Marp)**: [doc/COURSE.marp.md](doc/COURSE.marp.md)
- **UI Tab Previews**: [MASTER](doc/master_preview.png) · [SCULPT](doc/sculpt_preview.png) · [UTILITY](doc/utility_preview.png)
- **DSP Verification & Calibration**: `python plugins/Azathoth/bin/calibrate_presets.py`

### Honest Notes & Performance Expectations
- **Latency**: **0 samples** (zero lookahead).
- **CPU**: Measured **0.49% desktop CPU** at 128 frames / 44.1 kHz (`0.51%` at 32 frames, `0.48%` at 512 frames), translating to **~1.5–3% of one core** on 32-bit ARMv7 MPC hardware. Idle EQ bands, Iron Drive at 0%, and Mono-Maker at 20 Hz auto-bypass cleanly.
- **What Is Intentionally Excluded**: Per the tightened mastering spec, there is no redundant bandpass rectifier sub-exciter (pre-emphasized Permalloy Iron handles 2nd/3rd bass harmonic translation cleanly) and no hidden global `DEPTH` multiplier (replaced with transparent `MIX` + 3 calibrated Voicings).
- **License**: Original MIT-licensed C++ DSP built cleanly against the Akai MPC Plugin SDK (`framework/mpc_plugin.h`, `framework/dsp/*.h`). No proprietary firmware or third-party licensed DSP code is used.
