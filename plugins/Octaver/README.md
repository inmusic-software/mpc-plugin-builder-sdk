# Octaver by PhilippeBack (v1.1.0 — Cosmos 1999 / Moonbase Alpha Edition)

A **5-engine multi-mode octaver effect** with a bespoke **1975 Space: 1999 (Moonbase Alpha)** animated macro skin, built for standalone Akai MPC hardware (MPC X, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL) and **MPC Sample** (Knob FX).

## Five Distinct Engines

| Engine | Inspiration | Best For |
|---|---|---|
| **Analog** | Boss OC-2 / Mu-Tron Octave Divider | Zero-latency woody flip-flop `-1`/`-2` sub-octaves, organic full-wave Ringer `+1`, and tracked PLL `Harm` voice |
| **Poly** | EHX POG2 / Boss OC-5 | Full chords, Rhodes, guitar strums, vocals, and drum loops — 4-voice Hermite + SOLA-lite phase-aligned stereo pitch shifter |
| **Fuzz** | Tycobrahe Octavia / Super-Fuzz / MXR Blue Box | Full-wave diode-rectified `+1` octave fuzz, CMOS velcro `-1`/`-2` sub-fuzz, `Fuzz Bias` starve, and `720 Hz` `Fuzz Scoop` |
| **Hybrid** | OC-2 + POG Beast Mode (Default) | Zero-latency analog punch on `Sub -2` & `Sub -1` fused with shimmering polyphonic `Oct +1` & `Harm` |
| **Synth** | Akai Deep Impact / Boss SYB-3 | Pitch-tracking PolyBLEP morphing oscillators (Sine → Tri → Saw → Pulse) with `Glide` portamento and Mu-Tron `Env Filt` |

## Pages & Parameters (44 Parameters, Row Q-Link Groups)

### Page 1 — `MACROS` (8 Animated Moonbase Alpha Gauges + 5 Direct-Tap Engine Buttons)
Top header pairs the **`OCTAVER` (`-2 · -1 · 0 · +1 · +5`)** pitch scale placard with **5 backlit Space: 1999 direct-tap `ENGINE SELECT` buttons** (`ANA` · `POL` · `FUZ` · `HYBRID` · `SYNTH`) — single-tap any engine straight from Tab 1. All 8 macros are **bipolar (`-100%` to `+100%`) and non-destructive** — returning any macro to `0%` restores the exact underlying preset baseline (persisted in projects via `"OCTB"` extra state):
- **Row 1:** `SUB -1/-2` (Eagle booster sub-octave weight & tone), `OCT +1/HM` (upper `+1`/`Harm` & shimmer bloom), `FUZZ CORE` (drive, sub shape, fuzz bias/scoop with auto volume trim), `ENV WAH` (Mu-Tron resonant envelope filter positive/reverse sweep)
- **Row 2:** `PAD SWELL` (POG2 bowed attack swell vs tight percussive punch), `ROTARY` (Leslie rotary / modulation swirl vs locked steady), `SPACE WID` (widescreen detune, stereo spread & shimmer cloud vs tight mono), `FREEZE PAD` (latches `Freeze` drone above `+35%` + shimmer bloom vs clamped gate)

### Page 2 — `OCTAVER`
- **Row 1 (Voices):** `Sub -2` (`0–100%`), `Sub -1` (`0–100%`), `Oct +1` (`0–100%`), `Harm` (`0–100%`)
- **Row 2 (Engine):** `Engine` (`Analog`, `Poly`, `Fuzz`, `Hybrid`, `Synth`), `Harm Int` (`+5th`, `+2 Oct`, `+12th`, `-4th`, `Sub 5th`, `Detune`), `Sub Shape` (`0–100%`), `Drive` (`0–100%`)
- **Row 3 (Sculpt):** `Sub Tone` (`80–2500 Hz`), `Hi Tone` (`800–16000 Hz`), `Detune` (`0–50 ct`), `Swell` (`0–500 ms` POG2-style wet attack swell)
- **Row 4 (Output):** `Dry` (`0–100%`), `Mix` (`0–100%`), `Width` (`0–200%`), `Volume` (`-24 to +12 dB`)

### Page 3 — `SHAPER`
- **Row 1 (Filter & Mu-Tron Env):** `Resonance` (`0–90%`), `Env Filt` (`-100 to +100%`), `Env Decay` (`20–600 ms`), `Tilt EQ` (`-6 to +6 dB`)
- **Row 2 (Fuzz & Dynamics):** `Fuzz Bias` (`-100 to +100%`), `Fuzz Scoop` (`0–100%`), `Gate` (`-80 to -20 dB`), `Sub Mono` (`Off`/`On`)
- **Row 3 (Tracking & Split):** `Range` (`Full`, `Low<250`, `Low<450`, `Split`), `Tightness` (`0–100%`), `Glide` (`0–250 ms`), `Fine Tune` (`-50 to +50 ct`)

### Page 4 — `MOD & FX`
- **Row 1 (Modulation):** `Mod Mode` (`Chorus`, `Rotary`, `Vibrato`, `Tremolo`), `Mod Rate` (`0.1–10.0 Hz`), `Mod Depth` (`0–100%`), `Mod Sync` (`Free`, `1/2`, `1/4`, `1/8`, `1/16`, `1/8T`)
- **Row 2 (Space & Drone):** `Shimmer` (`0–85%`), `Shim Time` (`20–400 ms`), `Shim Tone` (`800–14000 Hz`), `Freeze` (`Off`/`On` — 95 ms seamless frozen drone while dry stays live)

## MPC Sample Knob FX Mapping

Runs on **MPC Sample** (firmware v1.4.0+; enable **MIDI Config → Dev Enhancements (Beta)** → **Custom Plug-In Support**):

| Knob | Normal | SHIFT |
|---|---|---|
| **Knob 1** | `Sub -1` | `Engine` |
| **Knob 2** | `Oct +1` | `Drive` |
| **Knob 3** | `Mix` | `Sub -2` |

## Factory Presets (50 Categorized, RMS-Calibrated)

50 presets across 7 uppercase category prefixes (`INIT`, `BASS`, `ORGAN`, `FUZZ`, `SYNTH`, `BEAT`, `SHIM`) closed-loop calibrated to **`-14.0 ± 0.05 dBFS`** (`0.10 dB` total spread, max peak `-1.33 dBFS`, `-200 dBFS` silence floor) so scrolling presets live matches dry unity with zero volume spikes.

## Documentation & Training

- **Complete User Manual:** [`doc/MANUAL.md`](doc/MANUAL.md)
- **Interactive Marp Masterclass Course (Space: 1999 Theme):** [`doc/COURSE.marp.md`](doc/COURSE.marp.md)
- **Macro Screen Preview:** [`doc/macros_preview.png`](doc/macros_preview.png)

## Installation (Standalone MPC)

1. Requires **MPC OS 3.10.1 or later**.
2. On the MPC, enable **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**.
3. Copy `PhilippeBack - VST - Octaver` into a top-level `VST2 Plugins` folder on your MPC drive, USB stick, or SD card.
4. Load from **External Plugins** as an insert effect on any track, drum program, pad, or submix.

## Limitations & CPU Notes

- As a VST2 effect on MPC, Octaver processes audio only (no MIDI input).
- `Analog` and `Synth` tracking engines are monophonic fundamental trackers (best on bass, leads, vocals, kicks, or with `Range = Low<250` on chords/loops). Use `Poly` or `Hybrid` for full chords and complex polyphonic samples.
- Designed for low ARMv7/ARM64 CPU: inactive poly voices, `Mod`, and `Shimmer` are auto-bypassed when at `0%`.

## License

MIT License. Built with the MPC Plugin SDK (`framework/dsp/` Cytomic TPT SVF, RBJ biquad, delay line, smoothers).
