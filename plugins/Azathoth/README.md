# Azathoth — 1-Slot Mastering & Bus Processor for Akai MPC

**By PhilippeBack · Version 1.1.0 · UID `AZTH` · Standalone MPC & MPC Sample (Knob FX)**

> *"The nuclear core locked at the dead center of the universe while everything else orbits wide around it."*

![Azathoth Master Console](doc/master_preview.png)

## What Azathoth Is

Standalone Akai MPC tracks and master buses give you only **4 insert slots**. **Azathoth v1.1.0** consolidates an entire mastering & bus-finishing chain—**Input L/R Balance & Phase Invert**, **persistent-LOCK -18 dBFS Input Auto-Gain**, a **Pultec EQP-1A / MEQ-5 hybrid equalizer** (with **Sub HPF** & gentle **12–22 kHz High LPF**), a **Pre-Emphasized Permalloy Iron transformer drive**, a **zero-phase Mid/Side mastering enhancer**, an **SSL-style Mid/Master Bus Punch Glue compressor**, a **-0.3 dBFS zero-latency Safety Clipper with live Output Peak/Clip LED**, an **Audition Matrix**, and **4 live hardware telemetry meters**—into **one single insert slot** at **~0.6% desktop CPU (~2–3.5% of one ARMv7 core)** with zero online DRM or activation servers.

---

## Core Architecture

1. **Input Conditioning (`L/R Balance` & `Phase Inv`)**
   - Constant-power differential **L/R Balance (`±3.0 dB`)** and **Phase Invert (`Off / Inv L / Inv R / Inv L+R`)** applied cleanly *before* the Dry tap so off-center vinyl/synth samples and polarity-inverted stems re-center without Dry/Wet phase cancellation.
2. **Mastering-Safe Input Auto-Gain (`OFF / AUTO / LOCK`) — Persistent Across Presets & Stop/Play**
   - Calibrates incoming stems and buses to **-18.0 dBFS RMS (0 VU)** so saturation, Side Glue, Punch Glue, and Dynamic Air hit their exact nonlinear sweet spot on every project.
   - Uses a **30 Hz 1st-order detector HPF** (DC/infrasonic rejection—immune to the 80 Hz sub-breakdown trap), a **True-Peak Guard (-1.0 dBFS)**, **300 ms RMS / 1.5 s attack / 2.5 s release** mastering ballistics, and a **-48 dBFS Silence Freeze** gate.
   - **Session Lock Persistence**: Once calibrated and switched to `LOCK`, both `LOCK` mode and the exact calibrated `lockedGain` survive preset browsing, MPC Stop/Play resets, and saved MPC projects (`"AZTB"` chunk) until you manually switch back to `AUTO` or `OFF` (manual `Match Out` and active non-Stereo `Audition` modes persist across preset auditioning too).
   - **Match Out** toggle divides the processed wet path by the applied Auto-Gain before Dry/Wet mixing so A/B bypass checks and parallel blends stay 100% level-matched.
3. **Pultec EQP-1A + MEQ-5 Hybrid EQ** *(independent `EQP Active` bypass)*
   - Pre-EQP **12 dB/oct Butterworth Sub HPF** (`20..120 Hz`, true hard bypass at `20 Hz`) and **Gentle 12 dB/oct High LPF** (`12..22 kHz`, true hard bypass at `22 kHz` `Off` — tames harsh 12-bit/FM aliasing *before* Iron Drive and Dynamic Air).
   - Authentic **EQP-1A Low Trick** (`20 / 30 / 60 / 100 Hz`): simultaneous `Low Boost` + offset `Low Atten` delivers sub-bass weight (`+2.53 dB @ 55 Hz`) paired with a surgical low-mid mud carve (`-2.58 dB @ 170 Hz`).
   - **MEQ-5 Proportional-Q Mid Sculpt** (`200..4000 Hz`, `-6..+6 dB`).
   - **EQP-1A High Band**: variable-Q `High Boost` (`3..16 kHz`, `Broad / Medium / Tight`) + separate silky `High Atten` roll-off shelf.
4. **Pre-Emphasized Permalloy Iron Drive**
   - **105 Hz low-shelf Pre-Emphasis** before a zero-transcendental **1st-order ADAA asymmetric soft-clipper** (`f(u) = u / sqrt(1 + u^2)`), followed by exact inverse **De-Emphasis** and a 12 Hz DC blocker.
   - Bass hits the transformer core earlier than hi-hats, generating warm 2nd & 3rd bass harmonics that translate on small speakers without making cymbals brittle, complete with **Auto-Gain Linked Push** trim compensation.
5. **Zero-Phase M/S Mastering Enhancer** *(independent `Enh Active` bypass)*
   - **Phase-Aligned Elliptical Mono-Maker (`20..300 Hz`)**: Linkwitz-Riley 12 dB/oct HPF on Side paired with an exact bilinear 1st-order All-Pass on Mid (**0.003° max M/S phase error**), applied post-parallel-mix so parallel buses never suffer low-end phase cancellation, with **true hard bypass at `20 Hz`**.
   - **Side Glue Compressor (`0..6 dB`)**: gentle feed-forward soft-knee RMS/peak compressor on Side with program-dependent release and **smoothed tracked auto-makeup** (eliminates uncompressed transient pre-boost on stereo snares!).
   - **Dynamic Air (`5..16 kHz`, `0..+6 dB`)**: parallel high-shelf shimmer on Side coupled with a fast 5 kHz HF de-harshing detector so quiet pads bloom while loud cymbals stay silky.
   - **Fast-Attack Transient vs. Sustain Width**: dual envelope follower with **asymmetric slew limiting** (`1.5 ms` fast attack clamp on snare/kick cracks, smooth voicing-calibrated release back to wide pads/reverbs).
6. **Gentle Mid / Master Bus Punch Glue (`0..6 dB`)**
   - Stereo-linked Mid-weighted feed-forward VCA bus compressor with a **90 Hz sidechain HPF**, slow mastering attack (`15–30 ms` per Voicing so kick/snare snap punches straight through), authentic **dual-stage SSL-style Auto-Release**, soft-knee `1.6:1–2.2:1` ratio, tracked auto-makeup, and **true hard bypass at `0.0 dB`**. Drives the combined `GLUE GR` (`BUS + SIDE`) meter on Page 1.
7. **Zero-Latency Safety Clipper (`-0.3 dBFS`), Output Peak/Clip LED & Audition Matrix**
   - Linear below `-2.16 dBFS`, C1-smooth rational ceiling strictly bounded below `-0.30 dBFS`.
   - **Dedicated `OUT CLIP` LED Pill** on Page 1 (280 ms peak hold): dark **`OUT OK`** at `0 dB`, glowing **Amber (`CLIP`)** when biting `0.05–2.0 dB`, and bright **Red (`CLIP!`)** above `2.0 dB` so kick-punch loss never slips past small MPC Live II speakers.
   - One-tap Audition Matrix (`STEREO / MONO / MID / SIDE / DELTA`).
8. **3 Calibrated Voicing Circuits** (`MASTER`, `IRON`, `CLUB`)
   - Gain-matched within **0.03 dB** for zero-jump live auditioning.

---

## Touchscreen Pages & Q-Link Architecture

| Tab | Purpose | Controls |
|---|---|---|
| **`MASTER`** | Perform / Master Console | Direct-tap **Voicing** (`MASTER / IRON / CLUB`), **Audition Matrix** (`ST / MONO / MID / SIDE / DELTA`), **Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`), **4 Live Telemetry Meters** (7-LED Calibration Bar, Phase Correlation, Bus+Side Glue GR, Amber/Red **OUT CLIP LED**), and **Bank 0 Macros** (`WEIGHT`, `SPACE`, `IRON`, `MIX`) |
| **`SCULPT`** | Full 4×4 Mastering Rack | **Row 1 (EQP LO)**: `Low Boost`, `Low Atten`, `Low Freq`, `Mid Sculpt` · **Row 2 (EQP HI)**: `High Boost`, `High Q`, `High Atten`, `Iron Drive` · **Row 3 (SPACE)**: `Mono-Maker`, `Sust Width`, `Trans Width`, `Side Glue` · **Row 4 (FINISH)**: `Dynamic Air`, `Air Freq`, `Mix`, `Output Trim` |
| **`UTILITY`** | Input, Bus Glue, Stages & Routing | **Row 1 (INPUT)**: `L/R Balance`, `Phase Inv`, `Sub HPF`, `High LPF` · **Row 2 (BUS)**: `Mid Freq`, `High Freq`, `Punch Glue`, `Safety Clip` · **Row 3 (STAGE)**: `EQP Active`, `Enh Active`, `Auto-Gain`, `Match Out` · **Row 4 (ROUTE)**: `Voicing`, `Audition`, `Output Trim`, `Mix` |

---

## MPC Sample Knob FX Mapping

Azathoth runs on **MPC Sample** (firmware **v1.4.0+**) as a **Knob FX** effect, loading Program 0 (`MST_Open`) by default:

| Knob | Normal | Parameter | SHIFT Held | Parameter |
|---|---|---|---|---|
| **Knob 1** | `Weight` | `[1] WEIGHT` (0–200%) | `Voicing` | `[5] Voicing` (Mastering / Iron / Club/Psy) |
| **Knob 2** | `Space` | `[2] SPACE` (0–200%) | `MonoHz` | `[17] Mono-Maker` (Off / 21–300 Hz) |
| **Knob 3** | `Iron` | `[3] IRON` (0–200%) | `Mix` | `[4] Mix` (0–100%) |

---

## Factory Presets (18 RMS-Calibrated Programs, `0.11 dB` Spread)

| # | Preset | Voicing | Intent |
|---|---|---|---|
| 0 | `MST_Open` | Mastering | Transparent mastering glass sheen (`10 kHz` High + `16 kHz` Air), `0.8 dB` gentle bus glue, zero center smear *(Program 0 / MPC Sample default)* |
| 1 | `INIT_Flat` | Mastering | 100% neutral zero-coloration template (`SafeClip Off` → bit-exact null in `DELTA` even on hot `>0 dBFS` stems) |
| 2 | `MST_Iron` | Iron | Heavy analog console cohesion with tight 60 Hz Pultec low-end trick, `35%` Iron & `1.8 dB` Punch Glue |
| 3 | `PSY_Laser` | Club/Psy | Rolling 16th-note bassline clarity; carves 150–250 Hz mud, `140 Hz` Mono-Maker, `2.2 dB` Punch Glue, `20 kHz` LPF |
| 4 | `PSY_Wide` | Club/Psy | Massive 3D psychedelic width on leads, FM zaps, and reverb tails (`160 Hz` Mono-Maker, `145%` Sustain Width) |
| 5 | `BUS_Drums` | Iron | Snappy centered kick/snare transients (`80%`), SSL-style `2.8 dB` Punch Glue, wide room tails, `85%` parallel mix |
| 6 | `BUS_Bass` | Club/Psy | Collapses bass bus to laser-tight mono (`220 Hz`) with Iron 2nd-harmonic growl, `2.0 dB` Punch Glue & `18 kHz` LPF |
| 7 | `BUS_Synths` | Mastering | Carves space for bass (`180 Hz` Mono-Maker) while wrapping airy wide synth halos (`8 kHz` High + `16 kHz` Air) |
| 8 | `HH_SP1200` | Iron | Heavy Permalloy grit (`60%`), `15.5 kHz` anti-aliasing High LPF, `2.5 dB` Punch Glue & `100 Hz` boom-bap thump |
| 9 | `SYN_Tape_80s` | Iron | Warm neon synthwave sheen, thick `60 Hz` bottom, `18.5 kHz` tape LPF & smooth `1.5 dB` bus cohesion |
| 10 | `FX_Smash` | Iron | Parallel Permalloy destruction (`85%` drive, `3.5 dB` Punch Glue, `65%` mix) & wide industrial/darkpsy stereo bloom |
| 11 | `UTL_Mono_Check` | Mastering | Instant zero-coloration mono sum for phase and balance verification |
| 12 | `MST_Club_PA` | Club/Psy | Big-system club/techno translation: `28 Hz` Sub HPF + `30 Hz` Pultec lift, `85%` focused transients, `3.5 dB` Side + `2.2 dB` Punch Glue |
| 13 | `PSY_Dark_Forest` | Iron | Dense darkpsy/forest weight: `50%` Iron Drive, `280 Hz` chest body, rolled-off `8 kHz` harshness (`2.5 dB`), `18 kHz` LPF |
| 14 | `HH_808_Translate` | Club/Psy | Deep `30 Hz` sub-bass authority (`30 Hz` HPF) + `42%` Iron 2nd/3rd harmonics that cut through small monitors & headphones |
| 15 | `AMB_Abyss_Halo` | Mastering | Inverse transient shaping (`75%` recessed attacks) + maximum `170%` sustain bloom, `4.0 dB` Side Glue, `16 kHz` air (`SafeClip/Punch Off`) |
| 16 | `BUS_Inst_Pocket` | Mastering | Carves `-2.0 dB @ 2.4 kHz` center pocket + `160 Hz` Mono-Maker + `135%` sustain width so vocals, vocoders & leads sit cleanly on top |
| 17 | `UTL_DeHarsh_Fix` | Iron | Corrective digital-harshness rescue: `-2.0 dB @ 3.2 kHz`, `3.0 dB` `8 kHz` roll-off, `16.5 kHz` LPF, `35%` Iron + `3.0 dB` Side Glue |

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
- **CPU**: Measured **0.62% desktop CPU** at 128 frames / 44.1 kHz, translating to **~2–3.5% of one core** on 32-bit ARMv7 MPC hardware. Idle EQ bands, High LPF at `Off`, Iron Drive at `0%`, Punch Glue at `0 dB`, Safety Clip at `Off`, and Mono-Maker at `20 Hz` auto-bypass cleanly.
- **What Is Intentionally Excluded**: Per the tightened mastering spec, there is no redundant bandpass rectifier sub-exciter (pre-emphasized Permalloy Iron handles 2nd/3rd bass harmonic translation cleanly) and no hidden global `DEPTH` multiplier (replaced with transparent `MIX` + 3 calibrated Voicings).
- **License**: Original MIT-licensed C++ DSP built cleanly against the Akai MPC Plugin SDK (`framework/mpc_plugin.h`, `framework/dsp/*.h`). No proprietary firmware or third-party licensed DSP code is used.
