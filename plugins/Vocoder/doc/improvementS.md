# Vocoder v1.2.0 — DSP Improvements & Performance Macros Specification

This document specifies the complete v1.2.0 feature expansion for **PhilippeBack - VST - Vocoder**:
all 9 classic/modern vocoder DSP enhancements, the **8-Macro Performance Engine (`MACROS` tab)** built on the architectural principles of `MACROS_FUNDAMENTALS.md`, the permanent parameter ABI (`0..41`), and the 4-tab Cylon hardware UI.

---

## 1. New DSP Features (Appended at Parameters `20..33`)

All original parameters `0..19` remain untouched in index, ID, and range so existing MPC projects stay 100% compatible.

### 1.1 Intelligibility & Spectral Sculpting
- **Envelope Depth / Contrast (`Depth`, `0..200%`, default `100%`)**:
  - `0..100%`: interpolates each band's envelope between unity (`1.0`) and the tracked vocal envelope for subtle filter-bank coloration.
  - `100..200%`: applies peak-to-valley power expansion (`pow`-free fast rational curve `g * (1 + k * g)`) to exaggerate formant peaks and deepen valleys for razor-sharp pop/electro articulation.
- **Spectral Tilt (`Tilt`, `-12..+12 dB`, default `0.0 dB`)**:
  - Linear-in-log-frequency tilt pivoted around `1 kHz` across the 16 synthesis bands (zero extra filters—folded into `bandGain_[k]` at control rate). Sweeps smoothly from dark vintage tape warmth to bright modern pop presence.
- **Modulator Noise Gate (`Gate`, `-72..-12 dB`, default `-60 dB`)**:
  - Smooth soft-knee gate on the modulator envelope (`modAgcEnv_`) with fast open (`2 ms`) and musical close (`60 ms`) so room noise and mic bleed between vocal phrases stay dead silent.
- **Band Routing Matrix (`Matrix`: `Normal`, `Reverse`, `Odd/Even`, `Scramble`)**:
  - EMS 2000-style analysis-to-synthesis envelope routing table (`matrixMap_[16]`):
    - `Normal`: band `k → k`
    - `Reverse`: band `k → 15 - k` (low voice drives high synth bands)
    - `Odd/Even`: swaps adjacent pairs `(0↔1, 2↔3, ...)`
    - `Scramble`: deterministic non-adjacent permutation for alien/sci-fi vocal textures at zero extra CPU.

### 1.2 Carrier Exciter, Voice Pitch-Tracking & Tempo-Synced LFO
- **Carrier Exciter / Drive (`Car Drive`, `0..100%`, default `0%`)**:
  - Asymmetric soft-clipping harmonic exciter applied to `xCar` *before* the synthesis bank (with automatic level compensation). Gives dark external carriers (Rhodes, warm pads, sub basses) crisp 1–6 kHz overtones so words stay intelligible.
- **Voice Pitch-Tracking (`Pitch Trk`: `Off`, `Free`, `Chromatic`, `Minor`, `Major`; `Glide`, `0..250 ms`)**:
  - Lightweight zero-allocation monophonic pitch detector running on the 80 Hz–600 Hz vocal fundamental (downsampled 4× ring buffer + normalized lag-difference/AMDF pitch estimator evaluated every 256 samples, ~0.2% CPU).
  - Active in `Internal` mode when `Pitch Trk != Off`: overrides the internal carrier root pitch with the singer's live vocal pitch (optionally quantized to Chromatic, Natural Minor, or Major scale relative to the `Root` key, smoothed by `Glide`).
  - Lets a performer sing melodies and auto-harmonized chords on a **single audio track** with no submix split and no MIDI.
- **Tempo-Synced LFO (`LFO Rate`: `Off`, `1/16`, `1/8`, `1/4`, `1/2`, `1 Bar`, `2 Bars`; `LFO Form`, `-12..+12 st`; `LFO Vib`, `0..100 ct`)**:
  - Phase-locked to `ctx.transport.ppqPos` when transport is playing (or free-running at `ctx.transport.bpm` / `120 BPM` when stopped).
  - Modulates synthesis-bank `Formant` shift and/or internal carrier pitch vibrato rhythmically in sync with the MPC sequence.

### 1.3 Classic Hardware & Cylon FX
- **Roland VP-330 3-Phase BBD Ensemble Chorus (`Ensemble`: `Off`, `Soft`, `Lush`, `Deep`; `Ens Mix`, `0..100%`)**:
  - Authentic 3-phase (`0°`, `120°`, `240°`) dual-rate (slow ~0.6 Hz + fast ~5.8 Hz) modulated short delay line (`~7–14 ms` stereo taps, linear interpolation, fixed pre-allocated ring buffer) placed right after the synthesis bank.
  - Instantly delivers the lush, swirling 80s analog string-machine / VP-330 / Daft Punk vocoder sheen.
- **Cylon Ring Modulator (`Ring Mod`, `0..100%`; `Ring Hz`, `20..600 Hz`, log, default `85 Hz`)**:
  - Classic 1978 *Battlestar Galactica* Cylon Centurion metallic ring modulator (`wet * (1 - m + m * sin(2π f t))` with fast phase-accumulator sine) applied to the vocoded signal for instant metallic robot timbre.

---

## 2. Performance Macros (`MACROS` Tab — Philosophy & Architecture)

Following the four architectural principles from `MACROS_FUNDAMENTALS.md`:

1. **Parameter-Level Projection (Zero Hidden DSP Offsets):**
   `process()` never reads `kMacroCylon..kMacroChop` directly. Moving any macro runs `applyMacros()`, which projects deterministic target values from `baseValues_[]` into real parameters via `setTargetParam()` and notifies the host (`audioMasterAutomate`). Every detail tab updates live and stays 100% decoupled from macro math.
2. **Non-Destructive & Reversible (`baseValues_[]`):**
   A shadow array `baseValues_[kNumParams]` stores the un-modulated dry patch. Sweeping any macro to `100%` and returning it to `0%` restores the exact original preset—including mode switches, LFO rates, Ensemble mode, and Band Matrix routing.
3. **Bidirectional Editing (`updateBaseFromTarget()`):**
   Tweaking a detail knob while a macro is non-zero algebraically inverts the active macro offset so `baseValues_[]` updates cleanly instead of fighting or snapping back on the next macro move.
4. **Full-Bank Recomputation & `"VOCB"` Persistence:**
   Every macro move recomputes all macro targets in a single deterministic pass from `baseValues_[]` (commutative, drift-free stacking). `saveExtraState()` / `loadExtraState()` persist `baseValues_[]` in a binary `"VOCB"` chunk (`magic "VOCB"`, `uint32 version = 1`, `float32[kNumParams]`), and `isBulkLoading()` in `framework/mpc_plugin.h` prevents recursion during chunk/preset loads.

### 2.1 The 8 Cylon Performance Macros (Params `34..41`)

Arranged on the lead **`MACROS`** tab as **2 hardware Q-Link columns of 4**:

| Param | ID | Label | Column / Role | Projected Targets (from `baseValues_[]`) |
|---:|---|---|---|---|
| 34 | `macro_cylon` | `CYLON` | Col 1 · Metallic Robot | `Ring Mod` (`+65%`), `Ring Hz` (`85→115 Hz`), `Band W` (`×0.72`), `Car Drive` (`+40%`), `Formant` (`-2.5 st`) |
| 35 | `macro_ensemble` | `VP CHORUS` | Col 1 · Lush 80s Choir | `Ensemble` (`Soft`/`Lush`/`Deep`), `Ens Mix` (`→80%`), `Width` (`→100%`), `Release` (`+120 ms`) |
| 36 | `macro_clarity` | `CLARITY` | Col 1 · Pop Articulation | `Depth` (`+65%`), `Tilt` (`+5 dB`), `Attack` (`→1.5 ms`), `Car Drive` (`+50%`), `Sibilance` (`+20%`) |
| 37 | `macro_monster` | `MONSTER` | Col 1 · Deep Demon | `Formant` (`-9.5 st`), `Sub` (`+60%`), `Car Drive` (`+45%`), `Tilt` (`-4 dB`) |
| 38 | `macro_angel` | `ANGEL` | Col 2 · High Ethereal | `Formant` (`+7.5 st`), `Width` (`→100%`), `Release` (`+180 ms`), `Tilt` (`+4 dB`), `Ensemble` (`Lush` >10%) |
| 39 | `macro_wobble` | `WOBBLE` | Col 2 · Synced Motion | `LFO Rate` (`1/8` >5%, `1/16` >70%), `LFO Form` (`+6.0 st`), `LFO Vib` (`+35 ct`), `Band W` (`×0.80`) |
| 40 | `macro_alien` | `ALIEN` | Col 2 · Spectral Scramble | `Matrix` (`Odd/Even` >15%, `Reverse` >50%, `Scramble` >80%), `Band W` (`×0.45`), `Ring Mod` (`+40%`), `Makeup` (`+3 dB`) |
| 41 | `macro_chop` | `STUTTER` | Col 2 · Percussive Gate | `Attack` (`→0.5 ms`), `Release` (`→15 ms`), `Gate` (`-60→-28 dB`), `Depth` (`+80%`) |

### 2.2 Multi-Macro Stacking
Shared targets (`Formant`, `Band W`, `Width`, `Attack`, `Release`, `Tilt`, `Depth`, `Car Drive`, `Ring Mod`, `Ensemble`) combine commutatively in `applyMacros()` (additive offsets for linear/dB/semitone parameters, multiplicative factors for `Band W`, priority latches for discrete modes) and invert cleanly in `updateBaseFromTarget()`.

---

## 3. UI Layout & Cylon Visual Theme (4 Tabs, `"qlinkGroups": "columns"`)

All 4 tabs use the **Cylon Brushed Gunmetal & Crimson Red** (`#18191c` / `#ff1e28`) theme with custom `1280 × 628` backgrounds:

1. **`MACROS`** (`bg_macros.png`): 8 macro knobs in Cols 1–2; Cylon command visor & glowing red telemetry matrix across Cols 3–4.
2. **`VOCODER`** (`bg_vocoder.png`): 12 core vocoder controls in Cols 1–3; 90%-height Cylon Centurion helmet with smooth fade under Col 3.
3. **`CARRIER`** (`bg_carrier.png`): 12 carrier controls in Cols 1–3 (Pitch/Chord, Osc Tone, Pitch Track + Glide + Car Drive + LFO Vib); Cylon visor laser waveforms on Col 4.
4. **`FX & MOD`** (`bg_fx.png`): 10 sculpting & FX controls in Cols 1–3 (Depth/Tilt/Gate/Matrix, LFO Rate/LFO Form/Ensemble/Ens Mix, Ring Mod/Ring Hz); Cylon metallic ring-mod & spectral grid art on Col 4.

---

## 4. Verification Plan
- `python tools/build.py plugins/Vocoder`: 0 errors, 0 warnings across native, arm32, arm64, `TUI.json`, `Q-Links.json`, and Knob FX mapping.
- `.sdk-tools/host_sim.exe plugins/Vocoder/build/native/vocoder.dll test`: 20/20 PASS, verifying chunk round-trip (`"MPCP"` + `"VOCB"`), 32 programs, parameter sweeps, silence floor, variable block sizes, and ARMv7-safe CPU budget.
