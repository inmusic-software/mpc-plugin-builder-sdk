# Vocoder (PhilippeBack) — v2.0.0

Cylon-themed **16-band 4th-order Cytomic TPT SVF Channel Vocoder** built for Akai MPC standalone hardware (MPC OS 3.10.1+) and **MPC Sample** Knob FX (Firmware 1.4.0+).

- **User Manual & Technical Specs:** [`doc/MANUAL.md`](doc/MANUAL.md)
- **Marp Masterclass Course (32 Slides):** [`doc/COURSE.marp.md`](doc/COURSE.marp.md)
- **v2.0.0 Killer Features Roadmap:** [`doc/KILLER_FEATURES.md`](doc/KILLER_FEATURES.md)
- **v1.2.0 Improvements & Macro Architecture:** [`doc/improvementS.md`](doc/improvementS.md)
- **Core DSP Specification (`SPEC-VOC-001`):** [`doc/SPEC.md`](doc/SPEC.md)

## Highlights (v2.0.0)

- **4 Modes (`L->R`, `R->L`, `Internal`, `Self`):** External polyphonic submix split, single-track internal 4-voice chord synth, and **`Self`** mode for instant single-track drum/sample formant shifting and spectral mangling without a Submix.
- **Zero-MIDI Song Playability:**
  - **Smart Diatonic Harmonizer (`Diat Min` / `Diat Maj`)**: Sing any melody on one audio track and harmonize automatically with scale-aware chords (`i, ii°, III, iv, v, VI, VII` / `I, ii, iii, IV, V, vi, vii°`).
  - **4-Chord Progression Stepper (`Prog` + `Prog Adv`)**: 9 curated progressions advancing by bar (`2 Beats`..`4 Bars`) or **triggered automatically on every new vocal phrase** (`Phrase` mode).
- **Dirty Oscillators & Dark Cylon Chords:** `Saw`, `Pulse`, `Saw+Pls`, `Super`, **`Sync`** (Hard-Sync master/slave), and **`FM 2-Op`** (metallic 2-operator FM); 11 chords including **`Min9`**, **`Dim7`**, and **`Phryg`**.
- **Hardware-Legend DSP Finish:** Band-scaled low-end envelope floors, **Broadband Sub-Oscillator** outside the filter bank, **plosive (`p, b, k`) + sibilance (`s, t, f`)** transient extraction, smooth **45 ms `Freeze` crossfade**, **`180 Hz` HPF** on the VP-330 Ensemble wet return, and tempo-synced stereo **`Visor Pan`** scanning.
- **8 Animated Cylon Robot Performance Macros (`MACROS` tab):** `CYLON`, `VP CHORUS`, `CLARITY`, `MONSTER`, `ANGEL`, `WOBBLE`, `ALIEN`, and `STUTTER` — bidirectional non-destructive parameter projection with `"VOCB"` chunk persistence and bespoke 22-frame robot animations.
- **100 RMS-Calibrated Factory Presets & 47 Permanent Parameters** across 10 categories (`INIT`, `VOCAL`, `CYLON`, `CHORD`, `HARM`, `SONG`, `DIRTY`, `BASS`, `DRUM`, `SFX`) and 4 Cylon-themed tabs (`MACROS`, `VOCODER`, `CARRIER`, `FX & MOD`).

## Quick Install

1. Copy `build/PhilippeBack - VST - Vocoder/` into `VST2 Plugins/` on your MPC drive.
2. **MPC Standalone (OS 3.10.1+):** Enable **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**, then restart the MPC.
3. **MPC Sample (Firmware 1.4.0+):** Enable **MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support**, copy via **SD Card Access** mode, and select Vocoder in **FX Select** (Normal Knobs: `Formant` / `Root` / `Mix`; SHIFT Knobs: `Chord` / **`Cylon`** / `Mode`).

## Rebuilding Skins & Binaries

```bash
python tools/build.py plugins/Vocoder --target native
powershell -ExecutionPolicy Bypass -File plugins/Vocoder/bin/gen_robot_strips.ps1
python plugins/Vocoder/bin/make_cylon_skin.py
python tools/build.py plugins/Vocoder
```

## Licence

MIT. Built entirely on the MIT-licensed MPC Plugin SDK (`framework/mpc_plugin.h` and `framework/dsp/`).
