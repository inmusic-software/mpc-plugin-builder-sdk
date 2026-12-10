# Azathoth — Complete User & Engineering Manual

**PhilippeBack Azathoth v1.1.0 · UID `AZTH` · Standalone Akai MPC & MPC Sample**

---

## Table of Contents

1. [Overview & Philosophy](#1-overview--philosophy)
2. [Signal Flow Architecture](#2-signal-flow-architecture)
3. [Stage-by-Stage DSP Reference](#3-stage-by-stage-dsp-reference)
4. [Bank 0 Performance Macros & Voicing Circuits](#4-bank-0-performance-macros--voicing-circuits)
5. [Live Telemetry Meters & Audition Matrix](#5-live-telemetry-meters--audition-matrix)
6. [Complete Parameter Reference (0..36)](#6-complete-parameter-reference-036)
7. [Factory Preset Directory (13 Calibrated Programs)](#7-factory-preset-directory-13-calibrated-programs)
8. [Practical MPC & MPC Sample Workflows](#8-practical-mpc--mpc-sample-workflows)
9. [Troubleshooting](#9-troubleshooting)

---

## 1. Overview & Philosophy

**Azathoth** is a zero-latency, 1-slot mastering and bus-finishing processor built natively in C++ for standalone Akai MPC hardware and the MPC Sample. It unites two classic studio mastering topologies—a passive-style **Pultec EQP-1A / MEQ-5 hybrid equalizer with Permalloy transformer saturation** and a **zero-phase Mid/Side psychoacoustic mastering enhancer**—while solving the four practical bottlenecks of standalone MPC mixing:

1. **Insert Slot Conservation**: Fits EQ, transformer iron, M/S width, Mono-Maker, Side Glue, Dynamic Air, and safety clipping into **1 of your 4 insert slots** (with independent `EQP Active` and `Enh Active` bypasses).
2. **Gain-Staging Drift Across Projects**: Mastering-safe **-18 dBFS RMS Input Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`) guarantees every preset hits its exact nonlinear sweet spot regardless of how hot or quiet a track or bus runs.
3. **Low-End Phase Smear**: The **Elliptical Mono-Maker** pairs a Linkwitz-Riley 12 dB/oct Side HPF with an exact bilinear 1st-order Mid All-Pass (`0.003°` max M/S phase error), applied cleanly post-parallel-mix, and hard-bypasses at `20 Hz`.
4. **High-Contrast Touchscreen Legibility**: Matte anodized obsidian panels, bone-white labels, thick luminous LED bars, and unmistakable active-state buttons stay crystal clear on a 7-inch glossy MPC touchscreen under studio lights.

---

## 2. Signal Flow Architecture

```text
Stereo In (L, R)
  ▼
[0. Input Conditioning] (L/R Balance ±3.0 dB constant-power + Phase Invert Off/L/R/L+R)
  │
  ├───────────────────────────────► [Dry Tap] ─────────────────────────────────────┐
  ▼                                                                                │
[1. Mastering-Safe Input Auto-Gain] (OFF / AUTO / LOCK — Persistent LOCK!)         │
    • Target: -18.0 dBFS RMS | 30 Hz Detector HPF | -1.0 dBFS Peak Guard           │
    • Ballistics: 300 ms RMS, 1.5 s Atk / 2.5 s Rel | -48 dBFS Silence Freeze      │
    • LOCK & lockedGain survive preset browsing, MPC Stop/Play, & project reload   │
  ▼                                                                                │
[2. Pultec EQP-1A + MEQ-5 Hybrid EQ] ◄── (Clickless EQP Active Bypass)             │
    • Pre-EQP Sub HPF (20..120 Hz; 20 Hz = Off) & High LPF (12..22 kHz; 22k = Off) │
    • EQP-1A Low Trick: Boost Shelf (1.45×f0) + Offset Atten Shelf & Mud Dip       │
    • MEQ-5 Mid Sculpt: Proportional-Q Peaking (200..4000 Hz, -6..+6 dB)           │
    • EQP-1A High Band: Variable-Q High Boost (3..16 kHz) + High-Shelf Atten       │
  ▼                                                                                │
[3. Pre-Emphasized Permalloy Iron Drive] (inside EQP Active block)                 │
    • +105 Hz Pre-Emphasis Low-Shelf -> 1st-Order ADAA Asymmetric Soft-Clipper     │
    • Exact Inverse -105 Hz De-Emphasis + 12 Hz DC Blocker + Linked Push Trim      │
  ▼                                                                                │
[4a. Zero-Phase M/S Side Space] ◄── (Clickless Enh Active Bypass)                  │
    • Algebraic Split: M = 0.5*(L+R), S = 0.5*(L-R)                                │
    • Side Glue Compressor (S only, tracked auto-makeup — zero snare pre-boost!)   │
    • Dynamic Air Shelf (S only, 5..16 kHz + fast 5 kHz HF de-harsh detector)      │
    • Asymmetric Trans/Sust Width Split (1.5 ms fast clamp -> smooth release)      │
    • Algebraic Decode: L = M + S, R = M - S                                       │
  ▼                                                                                │
[4b. Mid/Master Bus Punch Glue] (True hard bypass at 0.0 dB)                       │
    • 90 Hz SC HPF | 15..30 ms slow attack | Dual-Stage SSL Auto-Release | 1.6-2.2:1
  ▼                                                                                │
[Optional Matched Output Link (wet *= 1 / AutoGain)]                               │
  ▼                                                                                │
[5. Phase-Coherent Parallel Dry/Wet Mix] ◄─────────────────────────────────────────┘
  ▼
[6. Phase-Aligned Elliptical Mono-Maker] (20..300 Hz; 20 Hz = true hard bypass!)
    • Side: LR2 12 dB/oct HPF | Mid: Exact Bilinear 1st-Order All-Pass (0.003 deg)
  ▼
[7. Output Trim (Param 0, -18..+12 dB)] -> [8. Safety Clipper (-0.3 dBFS) + Clip LED]
  ▼
[9. Audition Matrix (STEREO / MONO / MID / SIDE / DELTA)] -> [Phase Corr Meter] -> Out
```

---

## 3. Stage-by-Stage DSP Reference

### Stage 0: Input Conditioning (`L/R Balance` & `Phase Inv`)
- **`L/R Balance` (`-3.0 .. +3.0 dB`)**: Constant-power differential trim (`L = -bal/2`, `R = +bal/2`) so off-center vinyl rips or external analog synths re-center cleanly before Mid/Side processing with zero loudness shift.
- **`Phase Inv` (`Off / Inv L / Inv R / Inv L+R`)**: Click-smoothed input polarity inverter positioned *before* the Dry tap so fixing an out-of-phase channel stays 100% phase-coherent even during parallel `Mix` blending.

### Stage 1: Mastering-Safe Input Auto-Gain (Persistent `LOCK`)
- **Modes**:
  - `Off`: 0 dB trim (smooth 15 ms transition).
  - `Auto`: Continuously tracks macro RMS across bars (`300 ms` RMS window, `1.5 s` downward attack, `2.5 s` upward release) toward `-18.0 dBFS`, freezing whenever RMS drops below `-48 dBFS`.
  - `Lock`: Freezes the currently tracked gain offset indefinitely. **Session Persistence (v1.1.0)**: Once calibrated on your drop and switched to `LOCK`, both `LOCK` mode and the exact calibrated `lockedGain` survive preset browsing, MPC Stop/Play resets, and saved MPC projects (`"AZTB"` state block) until you manually tap `AUTO` or `OFF`! Manual `Match Out` toggles and active non-Stereo `Audition` modes also stay pinned while auditioning presets.
- **30 Hz HPF + True-Peak Guard**: Unlike an 80 Hz detector HPF (which misreads sparse sub-heavy 808/psytrance breakdowns and slams the sub into clipping), the 30 Hz HPF only rejects DC/infrasonics while a fast peak follower caps Auto-Gain so raw peaks never exceed `-1.0 dBFS`.
- **Match Out (`On / Off`)**: When `On`, divides the processed wet bus by the applied Auto-Gain before Dry/Wet mixing. Turn `Off` only when you intentionally want Auto-Gain to normalize a quiet stem upward to 0 VU.

### Stage 2: Pultec EQP-1A + MEQ-5 Hybrid EQ (with `Sub HPF` & `High LPF`)
- **Pre-EQP `Sub HPF` (`Off / 21..120 Hz`) & `High LPF` (`12..22 kHz / Off`)**: Pair of 12 dB/oct Butterworth edge filters with true hard bypass at their ends (`20 Hz` / `22 kHz`). Use `High LPF` at `14–19 kHz` to remove harsh 12-bit sampler aliasing or brittle FM hiss *before* it excites Iron Drive or Dynamic Air.
- **EQP-1A Low Trick (`Low Freq`, `Low Boost`, `Low Atten`)**: Select `20`, `30`, `60`, or `100 Hz`. Simultaneous `Low Boost` (+4.0 dB) and `Low Atten` (3.5 dB) at `60 Hz` produces a tight `+2.53 dB` sub/kick punch at `55 Hz` paired with a clean `-2.58 dB` mud dip around `170 Hz` while keeping `1 kHz` flat. Setting `Low Boost = 0` with `Low Atten > 0` cleans up muddy synth/reverb returns smoothly.
- **MEQ-5 Mid Sculpt (`Mid Freq`, `Mid Sculpt`)**: Proportional-Q bell that stays broad and gentle on `±1 dB` master moves and gently tightens on deeper cuts/boosts.
- **EQP-1A High Band (`High Freq`, `High Boost`, `High Q`, `High Atten`)**: Boost presence/sheen at `3..16 kHz` with selectable `Broad / Medium / Tight` Q while independently rolling off brittle top-end edge via the separate `High Atten` high-shelf.

### Stage 3: Pre-Emphasized Permalloy Iron Drive
- Places a `+5.5` to `+7.5 dB` low-shelf boost at **105 Hz** ahead of an algebraic asymmetric soft-clipper (`f(u) = u / sqrt(1 + u^2)`) antialiased with **1st-order ADAA** (`F1(u) = sqrt(1 + u^2) - 1`), followed by the exact inverse `-105 Hz` low-shelf cut and a 12 Hz DC blocker.
- Sub and kick fundamentals drive the Permalloy core into rich **2nd and 3rd harmonics** (`120 Hz` & `180 Hz` sail above the `105 Hz` de-emphasis corner!), giving deep basses authority on small monitors and headphones while `4 kHz+` hi-hats stay clean and fizz-free.
- **Linked Push Compensation**: Automatically compensates output RMS as you drive Iron from `0%` to `100%`.

### Stage 4a: Zero-Phase M/S Enhancer & Phase-Aligned Mono-Maker
- **Elliptical Mono-Maker (`20..300 Hz`)**: At `20 Hz` (`Off`), both Side HPF and Mid All-Pass are hard-bypassed (`< 1e-8` residual) so tightly phase-aligned kick/bass transients keep zero crest-factor shift. Above `21 Hz`, Side receives a 12 dB/oct Linkwitz-Riley HPF while Mid receives its exact phase-matched 1st-order bilinear All-Pass (`0.003°` phase delta from 50 Hz to Nyquist).
- **Side Glue (`0..6 dB`)**: Feed-forward soft-knee compressor strictly on the Side channel with program-dependent release (`80 / 280 ms`) and **smoothed tracked auto-makeup** (`250 ms` average GR tracking — zero pre-boost on quiet-to-transient stereo snare hits!).
- **Dynamic Air (`0..+6 dB`, `5..16 kHz`)**: Parallel high-shelf delta on Side coupled to a fast `5 kHz` HF de-harshing detector—quiet passages receive the full air lift while loud cymbal spikes gently duck and velvety soft-clip.
- **Fast-Attack Transient vs. Sustain Width (`Trans Width 70..130%`, `Sust Width 0..200%`)**: Dual envelope follower with **asymmetric slew limiting** (`1.5 ms` fast attack clamp on drum cracks so stereo snares never overshoot into negative phase correlation, paired with smooth `8–14 ms` release back to wide pads/reverbs).

### Stage 4b: Mid / Master Bus Punch Glue (`0.0 .. 6.0 dB`, `Off` at `0.0`)
- Stereo-linked Mid-weighted feed-forward VCA bus compressor positioned right after M/S Space (inside the `-18 dBFS` calibrated wet path so parallel `Mix` becomes NY-style parallel bus compression automatically).
- **90 Hz sidechain HPF** keeps deep sub-bass from pumping cymbals; slow mastering attack (`30 ms` Mastering, `22 ms` Iron, `15 ms` Club/Psy) lets kick/snare transients punch through; authentic **dual-stage SSL-style Auto-Release** (`max(fastGR, slowGR)`) + gentle `1.6:1–2.2:1` soft-knee ratio + slow tracked auto-makeup weld transients before the Safety Clipper.

### Stage 5: Safety Clipper (`-0.3 dBFS`) & Output Clip LED
- Strictly linear below `-2.16 dBFS` (`0.78`), transitioning via a C1-smooth rational knee asymptotically capped at `-0.30 dBFS` (`0.96605`). Zero latency, zero overshoot, zero harsh digital clipping.
- Every clipped sample computes exact instantaneous attenuation (`dB`) into a **280 ms peak-hold `OutputClipMonitor`**, driving the dedicated **OUT CLIP LED pill** on Page 1 (`OUT OK` at `0 dB`, **Amber** `0.05–2.0 dB`, **Red** `> 2.0 dB`).

---

## 4. Bank 0 Performance Macros & Voicing Circuits

### Bank 0 Macros (Page 1 `MASTER`, Q-Links 1–4)
All three performance macros default to **`100%`** on every preset and use **non-destructive bidirectional parameter projection** (persisted in an `"AZTB"` baseline chunk): turning a macro visibly moves its target knobs on `SCULPT` live, returning to `100%` restores the exact preset/manual baseline with `0.000000` error, and manual edits on `SCULPT` back-solve cleanly into the baseline:

| Macro | Range | Default | Targets Projected Live on `SCULPT` |
|---|---|---|---|
| **`WEIGHT`** | `0..200%` | `100%` | Projects onto `Low Boost` & `Low Atten` while keeping `Mono-Maker` locked |
| **`SPACE`** | `0..200%` | `100%` | Projects onto `Sust Width` (`0%` mono → `200%` wide halo), `Trans Width`, `Side Glue`, and Side `Dynamic Air` |
| **`IRON`** | `0..200%` | `100%` | Projects onto `Iron Drive` and `Dynamic Air` with linked gain compensation |
| **`MIX`** | `0..100%` | `100%` | Phase-coherent parallel Dry/Wet blend |

### 3 Calibrated Voicing Circuits (Direct-Tap Page 1 Header)

| Voicing | Low Dip Q | High Atten Hz | Iron Pre-Emph & Bias | Side Glue Atk / Ratio | Punch Glue Atk / Ratio | Character |
|---|---|---|---|---|---|---|
| **`MASTER`** | `0.72` (wide) | `12.0 kHz` | `+5.5 dB` / subtle `0.10` | `30 ms` / `1.8:1` | `30 ms` / `1.6:1` | Ultra-clean, open mastering sheen |
| **`IRON`** | `0.90` (tight) | `8.5 kHz` | `+7.5 dB` / rich `0.30` | `18 ms` / `2.2:1` | `22 ms` / `2.0:1` | Heavy analog console Permalloy cohesion |
| **`CLUB`** | `1.05` (laser) | `10.0 kHz` | `+6.2 dB` / punchy `0.18` | `8 ms` / `2.6:1` | `15 ms` / `2.2:1` | Taut club PA & psytrance translation |

All three voicings are internally gain-matched within **`0.03 dB`**.

---

## 5. Live Telemetry Meters & Audition Matrix

![Azathoth Sculpt Console](sculpt_preview.png)

### 4 Live Filmstrip Meters (Page 1 `MASTER`, ~30 Hz Update)
1. **Auto-Gain 7-LED Calibration Bar + Status LED**:
   - **Status LED**: Dark = `OFF`, Dim Green (`HOLD`) = `AUTO` frozen below `-48 dBFS`, Bright Green (`AUTO`) = actively tracking, Solid Amber (`LOCK`) = gain offset frozen (persists across presets & Stop/Play!).
   - **7 LEDs (`-12 | -6 | -3 | 0 VU | +3 | +6 | +12`)**: Amber (left) = padding hot signal down; Green (`0 VU`) = within `±1.5 dB` sweet spot; Cyan (right) = lifting quiet signal up.
   - **Input Overload Override**: Leftmost LED flashes bright **Red (`CLIP`)** for 250 ms if raw input exceeds `-0.5 dBFS`.
2. **Phase Correlation (`-1 .. 0 .. +1`)**:
   - Crimson below `0` (phase cancellation warning!), Amber `0..+0.35`, Emerald Green `+0.35..+0.70`, Cyan `+0.70..+1.0`.
3. **Glue GR — `BUS + SIDE` (`0 .. 6 dB`)**:
   - Displays combined peak gain reduction (`max(Punch Glue GR, Side Glue GR)`): Amber (`0..3 dB`), Warm Orange (`3..5 dB`), Crimson (`5..6 dB`).
4. **Output Safety Clipper Activity LED (`OUT CLIP`, `0 .. 6 dB`, 280 ms peak hold)**:
   - Recessed hardware LED pill in the top-right telemetry bay: Dark/Safe **`OUT OK`** (`0 dB`), glowing **Amber (`CLIP`)** when clipper bites `0.05–2.0 dB`, and bright **Crimson Red (`CLIP!`)** above `2.0 dB` (alerts you to kick-punch loss even on tiny built-in MPC Live II speakers!).

### Audition Matrix (Direct-Tap Page 1 Header)
- **`STEREO`**: Normal stereo output.
- **`MONO`**: Instant `0.5*(L+R)` mono sum (snaps Phase Correlation meter to `+1.0`).
- **`MID`**: Solos Mid channel while Phase Correlation keeps tracking the real stereo image.
- **`SIDE`**: Headphone-friendly mono audition of the Side channel—ideal for dialing in `Mono-Maker`, `Side Glue`, and `Dynamic Air` surgically.
- **`DELTA`**: Outputs `Wet - Dry` at the current Output Trim—hear *only* the EQ, harmonics, and spatial halo injected by Azathoth.

---

## 6. Complete Parameter Reference (0..36)

| Idx | Name | ID | Range / Choices | Default | Page |
|---|---|---|---|---|---|
| 0 | `Output Trim` | `volume` | `-18.0 .. +12.0 dB` | `-0.2 dB` | SCULPT / UTILITY |
| 1 | `WEIGHT` | `macro_weight` | `0 .. 200%` | `100%` | MASTER *(Knob 1)* |
| 2 | `SPACE` | `macro_space` | `0 .. 200%` | `100%` | MASTER *(Knob 2)* |
| 3 | `IRON` | `macro_iron` | `0 .. 200%` | `100%` | MASTER *(Knob 3)* |
| 4 | `Mix` | `mix` | `0 .. 100%` | `100%` | MASTER / SCULPT / UTILITY *(SHIFT 3)* |
| 5 | `Voicing` | `voicing` | `Mastering`, `Iron`, `Club/Psy` | `Mastering` | MASTER / UTILITY *(SHIFT 1)* |
| 6 | `Auto-Gain` | `autogain_mode` | `Off`, `Auto`, `Lock` | `Auto` | MASTER / UTILITY |
| 7 | `Match Out` | `autogain_match` | `Off`, `On` | `On` | MASTER / UTILITY |
| 8 | `Audition` | `audition` | `Stereo`, `Mono`, `Mid`, `Side`, `Delta` | `Stereo` | MASTER / UTILITY |
| 9 | `Low Boost` | `low_boost` | `0.0 .. +8.0 dB` | `+1.5 dB` | SCULPT Row 1 |
| 10 | `Low Atten` | `low_atten` | `0.0 .. 8.0 dB` | `0.5 dB` | SCULPT Row 1 |
| 11 | `Low Freq` | `low_freq` | `20 Hz`, `30 Hz`, `60 Hz`, `100 Hz` | `60 Hz` | SCULPT Row 1 |
| 12 | `Mid Sculpt` | `mid_sculpt` | `-6.0 .. +6.0 dB` | `0.0 dB` | SCULPT Row 1 |
| 13 | `High Boost` | `high_boost` | `0.0 .. +8.0 dB` | `+2.0 dB` | SCULPT Row 2 |
| 14 | `High Q` | `high_q` | `Broad`, `Medium`, `Tight` | `Broad` | SCULPT Row 2 |
| 15 | `High Atten` | `high_atten` | `0.0 .. 8.0 dB` | `0.0 dB` | SCULPT Row 2 |
| 16 | `Iron Drive` | `iron_drive` | `0 .. 100%` | `10%` | SCULPT Row 2 |
| 17 | `Mono-Maker` | `mono_maker` | `Off (20) .. 300 Hz` | `80 Hz` | SCULPT Row 3 *(SHIFT 2)* |
| 18 | `Sust Width` | `sust_width` | `0 .. 200%` | `115%` | SCULPT Row 3 |
| 19 | `Trans Width` | `trans_width` | `70 .. 130%` | `100%` | SCULPT Row 3 |
| 20 | `Side Glue` | `side_glue` | `0.0 .. 6.0 dB` | `1.5 dB` | SCULPT Row 3 |
| 21 | `Dynamic Air` | `dyn_air` | `0.0 .. +6.0 dB` | `+2.5 dB` | SCULPT Row 4 |
| 22 | `Air Freq` | `air_freq` | `5`, `8`, `10`, `12`, `16 kHz` | `16 kHz` | SCULPT Row 4 |
| 23 | `Safety Clip` | `safety_clip` | `Off`, `On` | `On` | UTILITY Row 2 |
| 24 | `EQP Active` | `eqp_active` | `Off`, `On` | `On` | UTILITY Row 3 |
| 25 | `Enh Active` | `enh_active` | `Off`, `On` | `On` | UTILITY Row 3 |
| 26 | `Sub HPF` | `sub_hpf` | `Off (20) .. 120 Hz` | `Off` | UTILITY Row 1 |
| 27 | `Mid Freq` | `mid_freq` | `200 .. 4000 Hz` (log) | `500 Hz` | UTILITY Row 2 |
| 28 | `High Freq` | `high_freq` | `3`, `4`, `5`, `8`, `10`, `12`, `16 kHz` | `10 kHz` | UTILITY Row 2 |
| 29 | `AG Meter` | `meter_autogain` | Read-only 25-frame telemetry | — | MASTER |
| 30 | `Corr Meter` | `meter_corr` | Read-only `-1..+1` telemetry | — | MASTER |
| 31 | `Glue GR` | `meter_gr` | Read-only `0..6 dB` Bus+Side GR | — | MASTER |
| 32 | `Punch Glue` | `punch_glue` | `Off (0.0) .. 6.0 dB` | `0.8 dB` *(P0)* | UTILITY Row 2 |
| 33 | `High LPF` | `high_lpf` | `12.0 .. 22.0 kHz (Off)` | `Off` | UTILITY Row 1 |
| 34 | `L/R Balance` | `lr_balance` | `L 3.0 dB .. Center .. R 3.0 dB` | `Center` | UTILITY Row 1 |
| 35 | `Phase Inv` | `phase_inv` | `Off`, `Inv L`, `Inv R`, `Inv L+R` | `Off` | UTILITY Row 1 |
| 36 | `Clip Meter` | `meter_clip` | Read-only `0..6 dB` Output Clip LED | — | MASTER |

---

## 7. Factory Preset Directory (18 Calibrated Programs)

All 18 presets are closed-loop calibrated to **-14.0 dBFS unity (`0.11 dB` spread, `-14.05..-13.94 dBFS`)** with `-200.0 dBFS` silence floors:

- **`MST_Open` (Program 0)**: Mastering voicing, `+1.5 / 0.5 @ 60 Hz`, `+2.0 dB @ 10 kHz` Broad, `10%` Iron, `80 Hz` Mono-Maker, `115%` Sust / `100%` Trans, `1.5 dB` Side Glue, `0.8 dB` Punch Glue, `+2.5 dB` Air @ `16 kHz`.
- **`INIT_Flat` (Program 1)**: True zero-coloration starting point (`Auto-Gain Off`, `Mono-Maker Off`, `Punch Glue Off`, `High LPF Off`, `Safety Clip Off` — bit-exact `-200 dBFS` Delta null even on hot `>0 dBFS` stems).
- **`MST_Iron` (Program 2)**: Iron Console voicing, `+2.5 / 1.5 @ 60 Hz`, `-0.5 dB @ 420 Hz`, `35%` Iron, `100 Hz` Mono-Maker, `2.5 dB` Side Glue, `1.8 dB` Punch Glue.
- **`PSY_Laser` (Program 3)**: Club/Psy voicing, `+4.0 / 3.5 @ 60 Hz`, `-1.5 dB @ 320 Hz`, `140 Hz` Mono-Maker, `85%` Trans / `120%` Sust, `2.2 dB` Punch Glue, `20 kHz` High LPF.
- **`PSY_Wide` (Program 4)**: Club/Psy voicing, `160 Hz` Mono-Maker, `145%` Sust Width, `3.5 dB` Side Glue, `1.0 dB` Punch Glue, `+3.5 dB` Air @ `16 kHz`.
- **`BUS_Drums` (Program 5)**: Iron voicing, `+4.5 / 3.5 @ 60 Hz`, `40%` Iron, `80%` Trans / `115%` Sust, `2.8 dB` Punch Glue, `85%` parallel mix.
- **`BUS_Bass` (Program 6)**: Club/Psy voicing, `+3.0 / 1.5 @ 60 Hz`, `45%` Iron, `220 Hz` Mono-Maker, `70%` Trans / `85%` Sust, `2.0 dB` Punch Glue, `18 kHz` High LPF.
- **`BUS_Synths` (Program 7)**: Mastering voicing, `45 Hz` Sub HPF, `0 / 2.0 @ 100 Hz`, `+3.0 dB @ 8 kHz` Broad, `180 Hz` Mono-Maker, `140%` Sust, `1.0 dB` Punch Glue, `+4.0 dB` Air @ `16 kHz`, `Safety Clip Off`.
- **`HH_SP1200` (Program 8)**: Iron voicing, `+4.0 / 2.0 @ 100 Hz`, `3.5 dB` High Atten, `60%` Iron grit, `2.5 dB` Punch Glue, `15.5 kHz` anti-aliasing High LPF.
- **`SYN_Tape_80s` (Program 9)**: Iron voicing, `+3.0 / 1.5 @ 60 Hz`, `45%` Iron, `90 Hz` Mono-Maker, `125%` Sust, `3.0 dB` Side Glue, `1.5 dB` Punch Glue, `18.5 kHz` High LPF.
- **`FX_Smash` (Program 10)**: Iron voicing, `85%` Iron Drive, `5.0 dB` Side Glue, `3.5 dB` Punch Glue, `135%` Sust, `19 kHz` High LPF, `65%` parallel mix.
- **`UTL_Mono_Check` (Program 11)**: Instant mono verification (`Audition = Mono`, EQP & Enh bypassed, Punch Glue Off, Safety Clip Off).
- **`MST_Club_PA` (Program 12)**: Club/Psy voicing, `28 Hz` Sub HPF + `+3.0 / 2.0 @ 30 Hz`, `-1.0 dB @ 380 Hz`, `25%` Iron, `135 Hz` Mono-Maker, `85%` Trans / `120%` Sust, `3.5 dB` Side Glue, `2.2 dB` Punch Glue, `19.5 kHz` High LPF.
- **`PSY_Dark_Forest` (Program 13)**: Iron voicing, `26 Hz` Sub HPF, `+3.5 / 2.0 @ 60 Hz`, `+1.0 dB @ 280 Hz` body, `2.5 dB` High Atten @ `8 kHz`, `50%` Iron, `125 Hz` Mono-Maker, `3.0 dB` Side Glue, `2.0 dB` Punch Glue, `18 kHz` LPF, `+1.5 dB` Air @ `16 kHz`.
- **`HH_808_Translate` (Program 14)**: Club/Psy voicing, `30 Hz` Sub HPF + `+3.5 / 1.5 @ 30 Hz`, `42%` pre-emphasized Iron Drive for small-speaker 60–120 Hz translation, `130 Hz` Mono-Maker, `2.0 dB` Punch Glue, `20 kHz` LPF.
- **`AMB_Abyss_Halo` (Program 15)**: Mastering voicing, `35 Hz` Sub HPF, `190 Hz` Mono-Maker, inverse transient shaping (`75%` recessed attacks / `170%` sustain curtain), `4.0 dB` Side Glue, `+3.5 dB` Air @ `16 kHz`, `Punch Glue Off`, `Safety Clip Off`.
- **`BUS_Inst_Pocket` (Program 16)**: Mastering voicing, `35 Hz` Sub HPF, `-2.0 dB @ 2.4 kHz` vocal/vocoder/lead center pocket, `160 Hz` Mono-Maker, `135%` sustain bloom, `1.2 dB` Punch Glue, `+2.5 dB` Air @ `16 kHz`.
- **`UTL_DeHarsh_Fix` (Program 17)**: Iron voicing, `-2.0 dB @ 3.2 kHz` fatigue notch, `3.0 dB` High Atten @ `8 kHz`, `16.5 kHz` High LPF, `35%` Iron edge-rounding, `3.0 dB` Side Glue, `1.0 dB` Punch Glue, Safety Clipper on.

---

## 8. Practical MPC & MPC Sample Workflows

![Azathoth Utility Console](utility_preview.png)

### Master Bus Finishing (2-Minute Workflow)
1. Insert **Azathoth** in **Master Slot 3 or 4** (after corrective EQ / bus compression, right before your final brickwall limiter—or let Azathoth's `-0.3 dBFS` Safety Clipper act as your final ceiling).
2. Load **`MST_Open`** or **`MST_Iron`**, play 2 bars of the loudest section in `AUTO`, then tap **`LOCK`**.
3. Tap **`SIDE`** in the Audition Matrix and sweep **`Mono-Maker`** (`SCULPT` Row 3) until kick/bass rumble vanishes cleanly from the Side channel.
4. Return to **`STEREO`** and fine-tune **`WEIGHT`**, **`SPACE`**, and **`IRON`** on Page 1 (`MASTER`).
5. Tap **`DELTA`** briefly to verify you aren't over-hyping harmonics, and check **`MONO`** to verify bass punch translates cleanly.

### Crucial Psychoacoustic Guardrail
Because our ears adapt quickly to brightness and harmonic density, keep `MATCH OUT` engaged and periodically bypass Azathoth (or toggle `EQP Active` / `Enh Active`) at equal perceived loudness. If the mix sounds small, thin, or fatiguing on bypass, pull `IRON` or `Dynamic Air` back by 15–20%.

---

## 9. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Mix sounds weirdly hollow or quiet | Left `AUDITION` on `SIDE` or `DELTA` | Tap **`STEREO`** in the top-right Audition Matrix on Page 1 |
| Quiet breakdown rises in volume unexpectedly | `Auto-Gain` left in `AUTO` with `Match Out = Off` | Keep **`MATCH OUT`** ON, or play the drop and tap **`LOCK`** |
| Bass phase feels slightly different on tightly phase-aligned psy kick/bass | `Mono-Maker` active | Set **`Mono-Maker`** to **`Off` (`20 Hz`)** for true hard bypass (zero phase rotation) |
| Plugin doesn't appear on MPC | External Plugin Support disabled, MPC OS < 3.10.1, or SD card mounted `noexec` | Enable **Preferences → Enhancements (Beta) → External Plugin Support** and install to internal storage (`az01-internal-sd`) |
| Plugin doesn't appear on MPC Sample | Firmware < v1.4.0 or Custom Plug-In Support off | Enable **MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support** and eject SD card cleanly before exiting SD Card Access mode |
