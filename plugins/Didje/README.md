# Didje (v1.3.0 — Aether Edition)

Physical-modeling, circular-breathing, and vocal-tract formant-morphing didgeridoo synthesizer for Akai MPC standalone hardware (`MPC OS 3.10.1+`).

## Architecture & Signal Path

```text
MIDI (16-Note Mono Legato + Velocity + Pitch Bend ±2 st + Mod Wheel CC 1 + Poly/Channel Aftertouch + CC 64 Sustain Latch)
  ──▶ [48-Pattern Circular-Breathing Engine (PPQ-Locked + 70 ms Division Debounce + Pocket Offset + Tongue Snap + Sniff Chuff)]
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

## 5-Key / 8-Page Touchscreen Layout (`F1`–`F5`, `"qlinkGroups": "rows"`)

- **`PERFORM` (`F1`):** Live performance rig — `Vowel Morph`, `Vowel Peak`, `Breath Growl`, `Lip Drive` | `Phrase Pat`, `Wobble Rate`, `Wobble Depth`, `Pocket Offs` | `Drone Tune`, `Bore Damp`, `Sub Weight`, `Toot / Overb` | `Throat Growl`, `Space Mix`, `Body Width`, `Out Gain`.
- **`GROOVE` (`F2`):** Circular-breathing lab (`Phrase Pat` 48 patterns, `Wobble Rate`, `Wobble Depth`, `Pocket Offs`, `Tongue Snap`, `Sniff Chuff`, `Wood Drift`, `Vel Expr`, `Glide`) + live **30 Hz Aether Bore & Formant Resonance** visualizer bay.
- **`BORE+VOX` (`F3`):** Tube physics, vocal roar & groove utility (`Bore Model`: `Eucalypt/Cylinder/Bell Horn/Deep Log`, `Throat Tune`: `Sub 0.5x/Unison/Fifth/Bark`, `Toot Harm`: `10th/11th/12th/2nd Hoot`, `Sub Weight`, `Vowel Peak`, `Lip Drive`, `Pocket Offs`).
- **`SPACE` (`F4`):** Acoustic diffuser (`Space Type`: `Dry/Wood/Cave/Aether`, `Space Size`, `Space Mix`), full `Attack / Decay / Sustain / Release` fader row, pitch/velocity controls, and live **Aether Bore & Formant Resonance** bay.
- **`PAT TRAD` / `PAT CLUB` / `PAT POLY` / `PAT VOW` (`F5`, `SubTab 1–4`):** **48-Pattern Direct Phrase Launcher** (`4 × 3 = 12` expressive tiles per sub-page across 4 musical banks: **Traditional & Rolls**, **Club / Psy / Techno**, **Euclidean & Dub**, **Vowel Seq & Gates**), **9 Direct-Tap Rate Division Buttons** (`1/2..1/16D`, zero interim sweep glitches), **Live 16-Step Playhead + Formant Vowel Cursor**, and bottom-row **`Vowel Morph`, `Vowel Peak`, `Wobble Depth`, `Tongue Snap`** Q-Links.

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

- **Host Simulator (`host_sim`):** `19 passed, 0 warnings, 0 failures`, `644`-byte state chunk round-trip across all `33` parameters (`0..32`), `~0.30%` average desktop CPU / 128-frame block (well within single-digit Cortex-A17 budget on 32-bit MPC hardware).
- **96-Preset, 48-Pattern & Expressiveness Audit:** `0` flagged presets across `0..95`; all `48` patterns verified; `+12.7 dB` high-frequency formant/lip snarl lift under both Poly (`0xA0`) and Channel (`0xD0`) Aftertouch; CC64 footswitch drone latch and 70 ms division debounce verified.
- **Not Implemented (By Design):** Monophonic coupled waveguide instrument (polyphony intentionally omitted because real circular-breathing glides and single-bore resonances are monophonic); downstream multi-FX (trance gate, M/S dual filters, 5-mode echo) live in companion effect **`Mushin`**.

## Regenerating Skin & Building

```powershell
python plugins/Didje/bin/make_didje_skin.py
python tools/build.py plugins/Didje
python plugins/Didje/bin/preview_ui.py
```

## Licence Notes

Built with the MIT-licensed MPC Plugin SDK framework and DSP helpers (`mpc_plugin.h`, `framework/dsp/*`).
