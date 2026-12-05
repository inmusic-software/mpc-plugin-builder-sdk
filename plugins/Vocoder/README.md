# Vocoder (PhilippeBack) — v1.2.0

Cylon-themed **16-band 4th-order Cytomic TPT SVF Channel Vocoder** built for Akai MPC standalone hardware (MPC OS 3.10.1+) and **MPC Sample** Knob FX (Firmware 1.4.0+).

- **User Manual:** [`doc/MANUAL.md`](doc/MANUAL.md)
- **v1.2.0 Improvements & Macro Architecture:** [`doc/improvementS.md`](doc/improvementS.md)
- **Core DSP Specification (`SPEC-VOC-001`):** [`doc/SPEC.md`](doc/SPEC.md)

## Highlights

- **Dual-Mode Architecture:** `L->R` / `R->L` dual-mono submix split for polyphonic external synth carriers, plus an **Internal 4-Voice Chord Synthesizer** with live monophonic **Vocal Pitch Tracking** (`Off` / `Free` / `Chromatic` / `Minor` / `Major` + `Glide`, no MIDI required).
- **8 Animated Cylon Robot Performance Macros (`MACROS` tab):** `CYLON`, `VP CHORUS`, `CLARITY`, `MONSTER`, `ANGEL`, `WOBBLE`, `ALIEN`, and `STUTTER` — non-destructive bidirectional parameter projection with `"VOCB"` baseline chunk persistence and 22-frame themed robot animations.
- **Classic & Sci-Fi FX (`FX & MOD` tab):** Roland VP-330 3-phase BBD stereo **Ensemble Chorus**, 1978 Cylon metallic **Ring Modulator**, tempo-synced rhythmic **Stutter Chopper**, EMS-style 16-band **Routing Matrix**, **Carrier Exciter**, **Envelope Depth/Contrast**, **Spectral Tilt**, **Modulator Noise Gate**, and tempo-synced **Formant/Vibrato LFO**.
- **32 Factory Presets:** Covering external submix pop/funk/choir/Cylon setups, single-track internal robots, live pitch-tracked singing, and creative drum resonators.
- **44 Permanent Parameters** across 4 Cylon-themed tabs (`MACROS`, `VOCODER`, `CARRIER`, `FX & MOD`).

## Quick Install

1. Copy `build/PhilippeBack - VST - Vocoder/` into `VST2 Plugins/` on your MPC drive.
2. On MPC standalone (OS 3.10.1+): enable **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**, then restart the MPC.
3. On MPC Sample (Firmware 1.4.0+): enable **MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support**, copy via **SD Card Access** mode, and find Vocoder at the bottom of **FX Select** (Normal Knobs: `Formant` / `Root` / `Mix`; SHIFT Knobs: `Chord` / `Release` / `Mode`).

## Rebuilding Skins & Binaries

```bash
powershell -ExecutionPolicy Bypass -File plugins/Vocoder/bin/gen_robot_strips.ps1
python plugins/Vocoder/bin/make_cylon_skin.py
python tools/build.py plugins/Vocoder
```

## Licence

MIT. Built entirely on the MIT-licensed MPC Plugin SDK (`framework/mpc_plugin.h` and `framework/dsp/`).
