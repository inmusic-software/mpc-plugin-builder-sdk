# Didje (v1.4.0 — Aether Edition + OPx4-Style Sample Layer)

Physical-modeling, circular-breathing, vocal-tract formant-morphing, and sample-excited didgeridoo synthesizer for Akai MPC standalone hardware (`MPC OS 3.10.1+`).

## Architecture & Signal Path

```text
MIDI (16-Note Mono Legato + Velocity + Pitch Bend ±2 st + Mod Wheel CC 1 + Poly/Channel Aftertouch + CC 64 Sustain Latch)
  ──▶ [48-Pattern Circular-Breathing Engine (PPQ-Locked + 45 ms Division Debounce + Pocket Offset + Tongue Snap + Sniff Chuff)]
  ──▶ [OPx4-Style Sample Layer (16 WAV Slots from Content/Samples/, One-Shot / Loop / Step-Trig, Fixed / Track)]
        ├── Route = Exciter ──▶ Blends into Lip-Reed before Waveshaper to excite the tuned Conical Bore
        └── Route = Layer   ──▶ 60 Hz HPF into Stereo A-E-I-O-U Formants, Rhythm Gate & AetherSpace
  ──▶ [Lip-Reed & Throat Exciter]
        ├── PolyBLEP Narrow Pulse (PW 6–14%) + 15% Saw + Irrational (1 : 1/π) Wood DriftLFO
        ├── Vocal-Cord Throat Oscillator (Sub 0.5x Kargyraa / Unison / Fifth 1.5x / Dingo Bark)
        ├── Bandpass Pink Breath + Nasal Inhale Sniff Chuff + Asymmetric Lip-Reed Waveshaper + 20 Hz DC Block
        └── Velocity/Accent Physical Tongue-Slap Impulse injected into the Waveguide
  ──▶ [1D Closed-Open / Conical Waveguide Bore (Eucalypt / Cylinder / Bell Horn / Deep Log)]
        └── Half-Period DelayLine (Per-Sample Ramped + Linear/Allpass Crossfaded on Fast Sweeps) + OnePoleLP + Post-Loop 20 Hz DC Block
  ──▶ [Post-Bore Overblow Toot (10th / 11th / 12th / 2nd Hoot) + Soft Saturation + Drone Ducking]
  ──▶ [160 Hz Mono Sub / 100% Wet Stereo Formant Split]
        ├── Mono Center SubDrone + Zero-Crossing PLL Phase-Locked -1 Oct Sub Weight Reinforcement
        └── Dual L/R 3-Band SVF Formants (A → E → I → O → U) with +3–5% R-Channel F2/F3 Spread
  ──▶ [Stereo Acoustic Body Space (>180 Hz HPF: Dry / Wood / Cave / Aether)]
  ──▶ [ADSR Contour + Out Gain (Param 0) + Stereo-Linked 2 ms Lookahead-Aligned -0.5 dBFS Safety Limiter]
  ──▶ Output L/R + [Live Telemetry: ~30 Hz Viz Breath & Viz Vowel + 16-Step Viz Step Playhead]
```

## 5-Key / 9-Page Touchscreen Layout (`F1`–`F5`, `"qlinkGroups": "rows"`)

- **`PERFORM` (`F1`):** Live performance rig — `Vowel Morph`, `Vowel Peak`, `Breath Growl`, `Lip Drive` | `Phrase Pat`, `Wobble Rate`, `Wobble Depth`, `Pocket Offs` | `Drone Tune`, `Bore Damp`, `Sub Weight`, `Toot / Overb` | `Throat Growl`, `Space Mix`, `Body Width`, `Out Gain`.
- **`GROOVE` (`F2`):** Circular-breathing lab (`Phrase Pat` 48 patterns, `Wobble Rate`, `Wobble Depth`, `Pocket Offs`, `Tongue Snap`, `Sniff Chuff`, `Wood Drift`, `Vel Expr`, `Glide`) + live **30 Hz Aether Bore & Formant Resonance** visualizer bay.
- **`BORE+VOX` (`F3`):** Tube physics, vocal roar & groove utility (`Bore Model`: `Eucalypt/Cylinder/Bell Horn/Deep Log`, `Throat Tune`: `Sub 0.5x/Unison/Fifth/Bark`, `Toot Harm`: `10th/11th/12th/2nd Hoot`, `Sub Weight`, `Vowel Peak`, `Lip Drive`, `Pocket Offs`).
- **`SPACE` / `SAMPLE` (`F4`, `SubTab 1–2`):**
  - **`SPACE` (`SubTab 1`):** Acoustic diffuser (`Space Type`: `Dry/Wood/Cave/Aether`, `Space Size`, `Space Mix`), full `Attack / Decay / Sustain / Release` fader row, pitch/velocity controls, and live **Aether Bore & Formant Resonance** bay.
  - **`SAMPLE` (`SubTab 2`):** OPx4-style Sample Layer — full-height **`OFF`** bypass bar + **`4 × 4` Direct-Tap Slot Matrix** (`Slot 1..16`), direct-tap **`EXCITER` / `LAYER`**, **`ONE-SHOT` / `LOOP` / `STEP-TRIG`**, and **`FIXED` / `TRACK`** switches, plus bottom-row **`Sample Slot`**, **`Sample Mix`**, **`Sample Tune`**, and **`Out Gain`** Q-Links.
- **`PAT TRAD` / `PAT CLUB` / `PAT POLY` / `PAT VOW` (`F5`, `SubTab 1–4`):** **48-Pattern Direct Phrase Launcher** (`4 × 3 = 12` expressive tiles per sub-page across 4 musical banks), **9 Direct-Tap Rate Division Buttons** (`1/2..1/16D`), **Live 16-Step Playhead + Formant Vowel Cursor**, and bottom-row **`Vowel Morph`, `Vowel Peak`, `Wobble Depth`, `Tongue Snap`** Q-Links.

## OPx4-Style Sample Layer (`Content/Samples/`)

- **Drop-In WAV Bank:** Place up to `16` WAV files in `PhilippeBack - VST - Didje/Content/Samples/` on your MPC drive (sorted lexicographically — prefix with `01_`, `02_`, … for deterministic slot order). Ships with `8` curated, royalty-free procedurally synthesized starter WAVs (`01_Breath_Chant.wav` .. `08_Aether_Choir.wav`).
- **Supported Formats:** PCM 8/16/24/32-bit, IEEE Float 32-bit, and `WAVE_FORMAT_EXTENSIBLE`, any channel count (downmixed to mono and peak-normalized to `-1.0 dBFS` on load; capped at `15 s @ 48 kHz` per slot and `32 MB` total RAM).
- **Parameters (`33..38`, strictly appended after frozen `0..32`):** `Sample Slot` (`Off`, `Slot 1..16`), `Sample Mix` (`0..100%`), `Sample Route` (`Exciter`, `Layer`), `Sample Mode` (`One-Shot`, `Loop`, `Step-Trig`), `Sample Pitch` (`Fixed`, `Track` @ C2), `Sample Tune` (`-24..+24 st`).

## Built-in Factory Library (`96` Programs across `10` Banks)

| Bank | Programs | Character |
|---|---|---|
| **Core** | `0–7` (`8`) | `Init Eucalyptus`, `Earth Drone`, `Aether Digiridood`, `Hollow Eucalyptus`, `Overblow Toot`, `Psy Acid Didge`, `Campfire Ironbark`, `Pure Sub Cylinder` |
| **`AETH:`** | `8–19` (`12`) | Aether Elf-inspired rolling circular grooves, wakata rolls, inhale sniffs, Bristol trip-hop mist & forest dub |
| **`PSY:`** | `20–31` (`12`) | Rolling `K-B-B-B` psytrance gallops, kick-pocket sidechain offsets (`+26..+36%`), Goa 303 tubes, darkpsy & forest |
| **`TRAD:`** | `32–41` (`10`) | Arnhem Yidaki, Maguk Mago, bloodwood, agave quiote, bamboo/PVC, dingo howl & kookaburra |
| **`ROAR:`** | `42–51` (`10`) | Tuvan `0.5x` Kargyraa sub-throat, `1.5x` fifth chants, dingo pack barks, bullroarer & `DidjeZilla` |
| **`POLY:`** | `52–61` (`10`) | `3:4` polyrhythm, `5:8` Euclidean, `7:16` shamanic, UK broken beat, 16-step turnarounds & stepped formants |
| **`SUB:`** | `62–71` (`10`) | Sound-system `D1` subs, DnB reece didge, `1/8T` dub wobble, neurofunk bore, reverse vacuum & wood `808` |
| **`PLUK:`** | `72–79` (`8`) | Percussive tongue-slaps, hollow log knocks, jaw-harp bounce, overblow trumpet & screaming `2nd Hoot` leads |
| **`ATMO:`** | `80–89` (`10`) | Bioluminescent forest pads, Uluru sandstone caves, astral throat choirs & void drones |
| **`FX:`** | `90–95` (`6`) | Sci-fi alien spaceships, swamp creatures, talkbox, wind tunnel, laser didge & `Full Aether Chaos` |

Full manual: [`doc/Didje - User Guide.md`](doc/Didje%20-%20User%20Guide.md).

## CPU & Verification

- **Host Simulator (`host_sim`):** `19 passed, 0 warnings, 0 failures`, `765`-byte state chunk round-trip across all `39` parameters (`0..38`), `~0.32–0.35%` average desktop CPU / 128-frame block (well within single-digit Cortex-A17 budget on 32-bit MPC hardware).
- **Sample Layer Functional Suite:** Verified `Sample Slot = Off` regression, missing `Content/Samples/` graceful degradation, 16-bit mono 44.1 kHz / 24-bit stereo 48 kHz / 32-bit float WAV decoding, `Exciter` bore resonance, `Layer` 60 Hz HPF sub isolation, `Step-Trig` accented re-triggering with 2.5 ms anti-click ramp, and `Fixed` vs `Track` pitch tracking.
- **Not Implemented (By Design):** Monophonic coupled waveguide instrument; waveform editors, sample slicing, and multi-velocity zones are intentionally omitted from the Sample Layer (use the MPC's native Sampler/Keygroup engine for full sample editing); downstream multi-FX live in companion effect **`Mushin`**.

## Regenerating Skin & Building

```powershell
python plugins/Didje/bin/make_didje_skin.py
python tools/build.py plugins/Didje
python plugins/Didje/bin/preview_ui.py
```

## Licence Notes

Built with the MIT-licensed MPC Plugin SDK framework and DSP helpers (`mpc_plugin.h`, `framework/dsp/*`).
