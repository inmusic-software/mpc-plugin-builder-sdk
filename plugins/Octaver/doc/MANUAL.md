# Octaver v1.1.0 — User Manual

**Cosmos 1999 (Moonbase Alpha) Multi-Mode Octaver for Akai MPC Standalone & MPC Sample**
**Manufacturer:** PhilippeBack · **Format:** VST2 Insert Effect (`uid: PsPJ`) · **License:** MIT

---

## Table of Contents

1. [Overview & Philosophy](#1-overview--philosophy)
2. [Compatibility & Installation](#2-compatibility--installation)
3. [Signal Flow](#3-signal-flow)
4. [The 5 Octaver Engines](#4-the-5-octaver-engines)
5. [Tab 1 — MACROS (8 Moonbase Alpha Performance Controls)](#5-tab-1--macros-8-moonbase-alpha-performance-controls)
6. [Tab 2 — OCTAVER (Voices, Engine, Tone & Mix)](#6-tab-2--octaver-voices-engine-tone--mix)
7. [Tab 3 — SHAPER (Filter, Fuzz, Dynamics & Tracking)](#7-tab-3--shaper-filter-fuzz-dynamics--tracking)
8. [Tab 4 — MOD & FX (Modulation, Shimmer & Freeze)](#8-tab-4--mod--fx-modulation-shimmer--freeze)
9. [MPC Sample Knob FX Mode](#9-mpc-sample-knob-fx-mode)
10. [50-Preset RMS-Calibrated Factory Bank](#10-50-preset-rms-calibrated-factory-bank)
11. [Practical MPC Workflows & Signature Recipes](#11-practical-mpc-workflows--signature-recipes)
12. [Troubleshooting & CPU Tips](#12-troubleshooting--cpu-tips)

---

## 1. Overview & Philosophy

**Octaver** is not a single-trick pitch shifter—it is a **5-engine multi-mode octaver workstation** designed specifically for Akai MPC standalone hardware and the MPC Sample. It combines:

- **Zero-latency analog frequency dividers** (Boss OC-2 / Mu-Tron Octave Divider style) for seismic sub-bass punch with zero delay smear.
- **Phase-aligned stereo polyphonic pitch shifting** (EHX POG2 / Boss OC-5 style) with SOLA-lite grain splicing and 4-point Hermite interpolation for chords, Rhodes, vocals, guitars, and drum loops.
- **Authentic diode-rectified & CMOS octave fuzz** (Tycobrahe Octavia, Univox Super-Fuzz, MXR Blue Box) with bias starvation and classic `720 Hz` mid scoop.
- **Hybrid beast mode** fusing zero-latency analog sub-octaves with sparkling polyphonic upper voices.
- **Pitch-tracking PolyBLEP Octa-Synth** (Akai Deep Impact / Boss SYB-3 style) with portamento `Glide` and Mu-Tron resonant `Env Filt`.
- **8 animated Space: 1999 (Moonbase Alpha) non-destructive performance macros** for instant one-knob sound morphing live on Q-Links 1–8.
- **50 categorized factory presets** closed-loop RMS-calibrated to `-14.0 dBFS` (`0.10 dB` total spread across all 50 presets!) so scrolling presets live never spikes your ears or monitors.

---

## 2. Compatibility & Installation

### Standalone MPC (MPC X, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL)

- **Requirements:** **MPC OS 3.10.1 or later** (check **Preferences → Info**).
- **Enable External Plugins (one-time):**
  1. Open **Preferences → Enhancements (Beta)**.
  2. Turn ON **Enable Enhancements** and **External Plugin Support**.
- **Install:**
  1. Copy the folder `PhilippeBack - VST - Octaver` into a top-level folder named exactly `VST2 Plugins` on your MPC's internal storage, SD card, or USB drive (`<drive>/VST2 Plugins/PhilippeBack - VST - Octaver/`).
  2. Restart the MPC so it rescans plugins.
  3. Load **Octaver** from **External Plugins** as an insert effect on any Audio Track, Drum Program, Pad, Keygroup, Plugin Track, or Submix.

### MPC Sample (Knob FX)

- **Requirements:** **Firmware v1.4.0 or later**.
- **Enable Custom Plug-Ins (one-time):** Open **MIDI Config → Dev Enhancements (Beta)** → enable **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
- **Install:** Put a microSD card in the MPC Sample, connect via USB, enter **Project → SD Card Access**, copy `PhilippeBack - VST - Octaver` into `<SD Card>/VST2 Plugins/`, safely eject on your computer, and exit SD Card Access. Octaver appears at the bottom of the **FX Select** (Knob FX / Input FX) list.

---

## 3. Signal Flow

```text
Stereo In (L, R) ──► 10 Hz DC Block ──► Dynamics Envelope + Noise Gate + Attack Swell
      │
      ├──────────────────────────────────────────► [Dry Level] ──────────────────────────┐
      │                                                                                   │
      └──► [Freeze Looper (95 ms Hann seamless loop, 45 ms crossfade)]                    │
                 │                                                                        │
                 └──► [Boss OC-5 Range Router: Full / Low<250 / Low<450 / Split]          │
                           ├──► Sub Input Bus ──┐                                         │
                           └──► High Input Bus ─┤                                         │
                                                ▼                                         │
                   ┌───────────────────────────────────────────────────────┐              │
                   │              5 SELECTABLE OCTAVER ENGINES             │              │
                   │  0. Analog : Flip-Flop -2/-1, Ringer +1, PLL Harm     │              │
                   │  1. Poly   : 4-Voice SOLA-Lite Hermite Shifter        │              │
                   │  2. Fuzz   : Blue Box CMOS -2/-1, Octavia +1, SF Harm │              │
                   │  3. Hybrid : Zero-Latency Analog -2/-1 + Poly +1/Harm │              │
                   │  4. Synth  : 4-Voice Tracked PolyBLEP Synth + Glide   │              │
                   └───────────────────────────────────────────────────────┘              │
                           ├──► Sub Bus: Sub Tone LP + Sub Mono ──┐                       │
                           └──► High Bus: Hi Tone LP + M/S Width ─┤                       │
                                                                  ▼                       │
                   Wet Bus ──► Swell Gain ──► Warm Drive / 720 Hz Fuzz Scoop              │
                           ──► Cytomic SVF + Mu-Tron Env Filt (Resonance)                 │
                           ──► Wet Tilt EQ (650 Hz pivot)                                 │
                           ──► 4-Mode Mod (Chorus / Leslie Rotary / Vibrato / Tremolo)    │
                           ──► Diffused Stereo Octave-Up Shimmer Cloud                    │
                           ──────────────────────────────────────────────────► [Dry + Wet Mix]
                                                                                     │
                                                                           Volume ──► SoftCeil ──► Out
```

---

## 4. The 5 Octaver Engines

Switch engines anytime with a single tap on the **5 backlit `ENGINE SELECT` buttons** (`ANA` / `POL` / `FUZ` / `HYBRID` / `SYNTH`) in the top-right corner of Tab 1 (`MACROS`), via `Engine` (Tab 2 `OCTAVER`, Row 2, Col 1), or **SHIFT + Knob 1** on MPC Sample. All five engines are gain-matched so flipping modes live stays smooth.

| Mode | Inspiration | Best Sources | Signature Character |
|---|---|---|---|
| **Analog** | Boss OC-2 / Mu-Tron Octave Divider | Bass, mono synth leads, 808s, kicks, single-note melodies | Zero latency. 4th-order fundamental isolation feeds `/2` and `/4` flip-flop dividers waveshaped via `Sub Shape` (woody sine → triangle → square), plus wide-band full-wave **Ringer `+1`** and tracked PLL `Harm`. |
| **Poly** | EHX POG2 / Boss OC-5 | Full chords, Rhodes, pianos, vocal chops, guitars, full drum loops | 4-voice stereo pitch shifter using 4-point Hermite interpolation, precomputed Hann windows, and sparse **SOLA-lite** zero-crossing splice alignment to minimize comb artifacts. Locked stereo center when `Detune = 0`; true dual-ratio stereo spread when `Detune > 0`. |
| **Fuzz** | Tycobrahe Octavia / Univox Super-Fuzz / MXR Blue Box | Guitars, synth basses, breakbeats, stoner riffs | Full-wave diode-rectified **`+1` Octavia** screamer (`120 Hz–3 kHz` pre-focus), CMOS gated **`-1`/`-2` Blue Box** sub-fuzz, and Super-Fuzz intermod `Harm`. Sculpt with **`Fuzz Bias`** (`+` upper harmonic bite, `-` starved velcro sputter) and **`Fuzz Scoop`** (`720 Hz` cut). |
| **Hybrid** *(Default)* | OC-2 + POG Beast Mode | Everything! Basslines, guitars, keys, drum loops | Zero-latency **Analog** weight on `Sub -2` & `Sub -1` fused with lush **Poly** pitch-shifted `Oct +1` & `Harm`. Pair with `Range = Split` so subs lock only to lows while uppers shimmer the highs! |
| **Synth** | Akai Deep Impact / Boss SYB-3 | Bass guitars, vocal hums, mono leads, percussion | 3-point median fundamental pitch tracker drives 4 stereo-detuned bandlimited **PolyBLEP** oscillators (`Sub Shape` morphs Sine → Tri → Saw → Pulse) with **`Glide`** portamento and Mu-Tron resonant **`Env Filt`**. |

---

## 5. Tab 1 — MACROS (8 Moonbase Alpha Performance Controls + 5 Direct-Tap Engine Buttons)

Tab 1 pairs the iconic 1975 Space: 1999 Eagle Transporter viewport with an **`OCTAVER` (`-2 · -1 · 0 · +1 · +5`)** octave scale placard on the top-left and **5 backlit Moonbase Alpha `ENGINE SELECT` radio buttons** (`ANA` · `POL` · `FUZ` · `HYBRID` · `SYNTH`) on the top-right — single-tap any button to switch engines instantaneously directly from `MACROS`.

All 8 macros on the **MACROS** page (`RowTopDown` Q-Links: Top Row = Q-Links 13–16 / Bank 1, Bottom Row = Q-Links 9–12 / Bank 2) are **bipolar (`-100%` to `+100%`) and 100% non-destructive**:

- At **`0%`** (center 12 o'clock detent), every preset plays its exact calibrated sound.
- Sweeping any macro modulates multiple underlying parameters simultaneously in real time (updating the other tabs live!).
- Returning a macro to **`0%`** restores the exact baseline (`0.000000` error).
- Editing any parameter directly on `OCTAVER`, `SHAPER`, or `MOD & FX` updates the stored baseline cleanly, and your project saves the baseline inside the `"OCTB"` state chunk.

| # | Macro | Visual Gauge | Turning Right (`0 → +100%`) | Turning Left (`0 → -100%`) |
|---|---|---|---|---|
| 1 | **`SUB -1/-2`** | Eagle Twin Thrusters (`-2 -1`) | Boosts `Sub -1` (`+45%`) & `Sub -2` (`+55%`), deepens `Sub Tone` (`-180 Hz`), thickens `Sub Shape` (`+30%`), tilts darker (`-2.5 dB`), auto-trims `Volume` (`-0.8 dB`). | Thins subs (`Sub -1` `-60%`, `Sub -2` `-70%`), opens `Sub Tone`, brightens tilt. |
| 2 | **`OCT +1/HM`** | Eagle Orbital Halo (`+1 +5`) | Blooms `Oct +1` (`+55%`), `Harm` (`+50%`), opens `Hi Tone` (`+4.5 kHz`), adds `Shimmer` (`+45%`) & `Width` (`+55%`). | Pulls back upper voices (`-65%`), darkens `Hi Tone`, strips `Shimmer`. |
| 3 | **`FUZZ CORE`** | Nuclear Trefoil Core (hazard trim) | Slams `Drive` (`+65%`), `Sub Shape` (`+55%`), `Fuzz Bias` (`+45%`), `Fuzz Scoop` (`+45%`), with `-2.4 dB` automatic `Volume` compensation. | Purifies & cleans (`Drive` `-50%`, `Sub Shape` `-45%`, `Fuzz Scoop` `-40%`). |
| 4 | **`ENV WAH`** | CRT Oscilloscope | Engages positive Mu-Tron funk auto-wah (`Env Filt` `+75%`, `Resonance` `+48%`, `Env Decay` `+60 ms`, `Drive` `+18%`). | Engages dark reverse ducking filter (`Env Filt` `-75%`, `Resonance` `+35%`, darkens `Hi Tone`). |
| 5 | **`PAD SWELL`** | Lunar Trajectory Arc | Bowed POG2 pad swell (`Swell` `+340 ms`, ducks `Dry` `-55%`, blooms `Shimmer` `+38%` & `Detune` `+16 ct`). | Tight percussive punch (`Swell` `-300 ms`, boosts `Dry` `+30%`, `Tightness` `+35%`, shortens `Env Decay`). |
| 6 | **`ROTARY`** | Rotating Gravity Ring | Spins up `Mod Depth` (`+78%`), accelerates `Mod Rate` (`+4.2 Hz`), widens stereo (`+55%`), adds warm rotary `Drive` (`+14%`). | Locks modulation dead-steady (`Mod Depth` `-70%`, reduces `Detune` `-20 ct`). |
| 7 | **`SPACE WID`** | Stereo Radar Horizon | Colossal panorama (`Width` `+85%`, `Detune` `+30 ct`, `Shimmer` `+52%`, `Shim Time` `+110 ms`, `+8 ct` drift). | Tight mono focus (`Width` `-95%`, `Detune` `-30 ct`, cuts `Shimmer` `-60%`, increases `Tightness`). |
| 8 | **`FREEZE PAD`** | Hexagonal Stasis Field | Above **`+35%`** latches **`Freeze = On`** + blooms `Shimmer` (`+45%`), `Swell` (`+150 ms`), `Width` (`+50%`) while your dry input stays live! | Releases `Freeze = Off`, clamps `Gate` (`+14 dB`), strips `Shimmer` (`-65%`), tightens grain response. |

---

## 6. Tab 2 — OCTAVER (Voices, Engine, Tone & Mix)

Controls are grouped in **4 horizontal Q-Link rows**:

### Row 1 — Voice Drawbars (Faders)
- **`Sub -2`** (`0–100%`): Two octaves below input (`-24 st`).
- **`Sub -1`** (`0–100%`): One octave below input (`-12 st`).
- **`Oct +1`** (`0–100%`): One octave above input (`+12 st`).
- **`Harm`** (`0–100%`): 4th voice pitched to **`Harm Int`**.

### Row 2 — Engine & Character
- **`Engine`** (`Analog`, `Poly`, `Fuzz`, `Hybrid`, `Synth`): Core pitch/divider engine (double-tap for full menu).
- **`Harm Int`** (`+5th`, `+2 Oct`, `+12th`, `-4th`, `Sub 5th`, `Detune`): Interval for the `Harm` voice (`+7`, `+24`, `+19`, `-5`, `-19` semitones, or stereo unison detune chorus).
- **`Sub Shape`** (`0–100%`):
  - `Analog` / `Hybrid`: OC-2 round woody sine (`0%`) → warm triangle (`50%`) → Blue Box square (`100%`).
  - `Poly`: Warm odd/even sub-harmonic saturation.
  - `Fuzz`: CMOS sub-fuzz square intensity.
  - `Synth`: Continuous PolyBLEP morph Sine → Triangle → Saw → 35% Pulse!
- **`Drive`** (`0–100%`): Warm tube/tape overdrive in `Analog`/`Poly`/`Hybrid`/`Synth`; heavy Octavia/CMOS fuzz gain in `Fuzz`.

### Row 3 — Quick Sculpt
- **`Sub Tone`** (`80–2500 Hz`): 12 dB/oct Cytomic SVF low-pass filter on the `Sub -2` + `Sub -1` bus.
- **`Hi Tone`** (`800–16000 Hz`): 12 dB/oct Cytomic SVF low-pass filter on the `Oct +1` + `Harm` bus.
- **`Detune`** (`0–50 ct`): Stereo pitch detuning across L/R on upper/synth voices (12-string & POG organ lushness).
- **`Swell`** (`0–500 ms`): POG2-style wet attack envelope ramp on note onsets (creates bowed strings/organ pads).

### Row 4 — Master Output
- **`Dry`** (`0–100%`): Direct clean signal level inside the voice mixer.
- **`Mix`** (`0–100%`): Global crossfade between bypassed dry input and the complete Octaver mix.
- **`Width`** (`0–200%`): Upper-voice stereo width (`0%` mono, `100%` natural, `>100%` M/S spread + subtle L/R voice fan between `Oct +1` and `Harm`).
- **`Volume`** (`-24.0 to +12.0 dB`): Master output level (Parameter 0, host-nudge safe).

---

## 7. Tab 3 — SHAPER (Filter, Fuzz, Dynamics & Tracking)

### Row 1 — Filter & Mu-Tron Envelope
- **`Resonance`** (`0–90%`): Cytomic SVF resonance on the combined wet bus (transparent below `16%`, juicy analog squelch at `45–75%`).
- **`Env Filt`** (`-100 to +100%`): Bipolar envelope follower sweeping the wet resonant filter up (`+` Mu-Tron auto-wah / acid funk) or down (`-` reverse ducking filter).
- **`Env Decay`** (`20–600 ms`): Release time of both the envelope filter and the analog divider dynamics envelope.
- **`Tilt EQ`** (`-6.0 to +6.0 dB`): Wet spectral tilt around `650 Hz` (`-` subterranean bass emphasis, `+` sparkling air).

### Row 2 — Fuzz & Dynamics
- **`Fuzz Bias`** (`-100 to +100%`): Asymmetric rectifier/clipper DC bias. Positive values sharpen screaming Octavia upper harmonics; negative values in `Fuzz` mode trigger dying-battery **velcro sputter gating**.
- **`Fuzz Scoop`** (`0–100%`): Classic `720 Hz` mid scoop (up to `-13.5 dB`) active in `Fuzz` mode or when `Drive > 18%`.
- **`Gate`** (`-80 to -20 dB`): Smooth noise gate silencing idle room hiss/hum before sub dividers & pitch shifters.
- **`Sub Mono`** (`Off`/`On`): Collapses the wet sub-octave bus (`Sub -2` + `Sub -1`) to phase-locked club mono.

### Row 3 — Tracking & Split
- **`Range`** (`Full`, `Low<250`, `Low<450`, `Split`): Boss OC-5 style frequency routing:
  - `Full`: Entire input feeds all voices.
  - `Low<250` / `Low<450`: 24 dB/oct LP routes only bass notes to `Sub -2`/`Sub -1` (prevents chords from turning muddy!).
  - `Split`: Subs process `<320 Hz` while `Oct +1`/`Harm` process `>220 Hz` — magic on full drum breaks and chord chops!
- **`Tightness`** (`0–100%`): In `Poly`/`Hybrid`, tightens grain windows (`48 ms` silky pads → `18 ms` tight drums/plucks); in `Analog`/`Synth`, raises the tracker pre-filter (`260 Hz` rock-solid bass → `1050 Hz` agile leads).
- **`Glide`** (`0–250 ms`): Exponential pitch portamento in `Synth` and `Analog` PLL `Harm` voices.
- **`Fine Tune`** (`-50 to +50 ct`): Fine pitch offset on shifted wet voices.

---

## 8. Tab 4 — MOD & FX (Modulation, Shimmer & Freeze)

### Row 1 — Modulation
- **`Mod Mode`** (`Chorus`, `Rotary`, `Vibrato`, `Tremolo`):
  - `Chorus`: Quadrature stereo POG chorus (`9.5 ms` base delay).
  - `Rotary`: Authentic dual-band **Leslie speaker** — horn (`>800 Hz`) spins with Doppler pitch vibrato + stereo AM while drum (`<800 Hz`) spins at `0.72×` speed!
  - `Vibrato`: 100% wet quadrature pitch vibrato.
  - `Tremolo`: Stereo auto-pan amplitude chop (syncable to MPC tempo!).
- **`Mod Rate`** (`0.10–10.00 Hz`): LFO speed when `Mod Sync = Free`.
- **`Mod Depth`** (`0–100%`): Modulation intensity (auto-bypassed at `0%` for zero idle CPU).
- **`Mod Sync`** (`Free`, `1/2`, `1/4`, `1/8`, `1/16`, `1/8T`): Locks `Mod Rate` to your MPC's transport BPM.

### Row 2 — Shimmer & Freeze
- **`Shimmer`** (`0–85%`): Diffused stereo feedback delay with an internal `+1 Oct` upward pitch tap (`160 Hz` loop HPF prevents bass mud; auto-bypassed at `0%`).
- **`Shim Time`** (`20–400 ms`): Stereo shimmer delay time (`R = 1.13× L` for lush cloud width).
- **`Shim Tone`** (`800–14000 Hz`): Damping low-pass filter inside the shimmer feedback loop.
- **`Freeze`** (`Off`/`On`): Smooth 45 ms crossfaded capture into a seamless 95 ms Hann-windowed stereo drone loop. **Your dry input stays live** so you can solo or play chords over a frozen Moonbase Alpha harmonic drone—and still sweep every voice, filter, rotary, and macro live on the frozen audio!

---

## 9. MPC Sample Knob FX Mode

On **MPC Sample** (firmware v1.4.0+), the 6 hardware knobs map directly to the most playable performance parameters (Program 0 `INIT Hybrid Punch` loads cleanly at startup):

| Knob | Normal Layer | **SHIFT** Layer |
|---|---|---|
| **Knob 1** | **`Sub -1`** (`0–100%`) | **`Engine`** (`Analog` / `Poly` / `Fuzz` / `Hybrid` / `Synth`) |
| **Knob 2** | **`Oct +1`** (`0–100%`) | **`Drive`** (`0–100%`) |
| **Knob 3** | **`Mix`** (`0–100%`) | **`Sub -2`** (`0–100%`) |

---

## 10. 50-Preset RMS-Calibrated Factory Bank

Every single factory preset is closed-loop calibrated to **`-14.0 ± 0.05 dBFS`** (`0.10 dB` total spread, max peak `-1.33 dBFS`, `-200.0 dBFS` silence floor) matching `-14 dBFS` dry unity gain.

### `INIT` (#0–4) — Clean Engine Templates
| # | Preset | Engine | Description |
|---:|---|---|---|
| 0 | `INIT Hybrid Punch` | Hybrid | Balanced default: zero-latency analog `-1` + shimmering poly `+1` |
| 1 | `INIT Analog OC-2` | Analog | Classic woody `-1` / subtle `-2` sub divider with clean dry blend |
| 2 | `INIT Poly POG` | Poly | 4-voice polyphonic chord shifter with gentle chorus |
| 3 | `INIT Fuzz Octavia` | Fuzz | Singing full-wave Octavia `+1` + punchy sub grit |
| 4 | `INIT Synth Track` | Synth | Tracked PolyBLEP octa-synth with subtle glide & filter sweep |

### `BASS` (#5–12) — Low-End Monsters
| # | Preset | Engine | Description |
|---:|---|---|---|
| 5 | `BASS OC-2 Woody` | Analog | Pure Boss OC-2 round sub-octave (`Low<250` tracking, zero buzz) |
| 6 | `BASS Seismic -2` | Analog | Massive `-2` + `-1` sub weight for deep trap & dub baselines |
| 7 | `BASS Mu-Tron Funk` | Analog | Squelchy Bootsy Collins resonant `Env Filt` funk sub-octave |
| 8 | `BASS OC-5 Split` | Hybrid | Adds analog sub ONLY under `250 Hz` so chords stay crystal clean |
| 9 | `BASS Deep Impact` | Synth | Classic Akai Deep Impact saw/sub-5th bass synth tracker |
| 10 | `BASS Acid Glide` | Synth | Resonant 303-style pulse/saw acid bass with `68 ms` portamento |
| 11 | `BASS Dub Sub-5th` | Hybrid | Sound-system `-2`/`-1`/`Sub 5th` subterranean bass pillar |
| 12 | `BASS Slap Auto-Wah` | Hybrid | Fast-decay slap funk auto-wah with `+1` snap & `-1` punch |

### `ORGAN` (#13–20) — POG, Rotary & Choirs
| # | Preset | Engine | Description |
|---:|---|---|---|
| 13 | `ORGAN POG Cathedral` | Poly | Full 4-voice POG organ (`-2`, `-1`, `+1`, `+2 Oct`) + light shimmer |
| 14 | `ORGAN Leslie B3` | Poly | Overdriven Hammond B3 drawbars spinning through fast `5.6 Hz` Rotary |
| 15 | `ORGAN 12-String +1` | Poly | Sparkling `Split` upper-octave + stereo unison detune 12-string |
| 16 | `ORGAN Swell Strings` | Poly | `240 ms` bowed POG2 attack swell with `+12th` harmonic shimmer |
| 17 | `ORGAN Gospel 5th` | Hybrid | Warm analog sub foundation + shimmering `+5th` rotary upper choir |
| 18 | `ORGAN Dark Choir` | Poly | Haunting `-4th` + sub-octave vibrato vocal/keys choir |
| 19 | `ORGAN Pipe Drawbars` | Poly | Huge church pipe organ stacking all 4 drawbars (`+12th` top rank) |
| 20 | `ORGAN Slow Rotary` | Poly | Lush `0.85 Hz` chorale Leslie speaker swirl for Rhodes & pads |

### `FUZZ` (#21–28) — Octavia, Super-Fuzz & Doom
| # | Preset | Engine | Description |
|---:|---|---|---|
| 21 | `FUZZ Jimi Octavia` | Fuzz | Screaming positive-bias full-wave `+1` psychedelic lead fuzz |
| 22 | `FUZZ Super Scoop` | Fuzz | Classic Univox Super-Fuzz with heavy `82%` `720 Hz` mid scoop |
| 23 | `FUZZ Blue Box -2` | Fuzz | Iconic MXR Blue Box `-2` CMOS square fuzz with slight sputter |
| 24 | `FUZZ Doom Wall` | Fuzz | Colossal stoner/doom riff wall (`-2`, `-1`, `+1`, `Sub 5th`) |
| 25 | `FUZZ Velcro Spit` | Fuzz | Starved-battery `-72%` bias velcro sputter fuzz gate |
| 26 | `FUZZ Shoegaze +1` | Fuzz | Wide vibrato + shimmer Octavia shoegaze wall of sound |
| 27 | `FUZZ Sabbath Sub` | Fuzz | Heavy `-1` & `-4th` dark fuzz riff power |
| 28 | `FUZZ Reactor Melt` | Fuzz | Maxed-out nuclear Octavia + `+12th` + rotary + envelope meltdown |

### `SYNTH` (#29–35) — Tracked PolyBLEP Octa-Synth
| # | Preset | Engine | Description |
|---:|---|---|---|
| 29 | `SYNTH Acid Saw` | Synth | Resonant sawtooth acid octaver with `35 ms` glide |
| 30 | `SYNTH Legato +5th` | Synth | Singing `85 ms` portamento synth lead stacked with a `+5th` |
| 31 | `SYNTH Moog Sub-Osc` | Synth | Fat triangular/saw sub-oscillator stack underneath `Low<250` |
| 32 | `SYNTH Detune Stack` | Synth | Wide `32 ct` supersaw/pulse 4-voice synth unison stack |
| 33 | `SYNTH Space Lead +2` | Synth | Vibrato + `+2 Oct` + shimmer sci-fi Cosmos 1999 synth lead |
| 34 | `SYNTH Reverse Duck` | Synth | Negative `-72%` `Env Filt` — loud hits duck filter dark, tails bloom |
| 35 | `SYNTH Mono Square` | Synth | Tight punchy mono square-wave octave synth bass |

### `BEAT` (#36–41) — Drums, 808s & Breakbeats
| # | Preset | Engine | Description |
|---:|---|---|---|
| 36 | `BEAT Drum Sub Kick` | Analog | Adds zero-latency `-1`/`-2` weight ONLY to kicks (`Low<250`, `165 Hz` LP) |
| 37 | `BEAT Split Lift` | Hybrid | `Split` mode: tight sub weight on kicks + sparkling `+1`/`+5th` lift on snares/hats |
| 38 | `BEAT Stoner Break` | Fuzz | Parallel `70%` mix crunching breakbeats into a heavy lo-fi fuzz groove |
| 39 | `BEAT 1/8 Trem Oct` | Poly | Tempo-synced `1/8` stereo auto-pan tremolo octave groove |
| 40 | `BEAT 808 Sub Boom` | Hybrid | Subterranean 808 sub reinforcement with reverse ducking sub filter |
| 41 | `BEAT 1/16 Chopper` | Hybrid | Tight `1/16` tempo-synced stereo chopper on `Split` octaves |

### `SHIM` (#42–49) — Ambient Shimmer & Moonbase Pads
| # | Preset | Engine | Description |
|---:|---|---|---|
| 42 | `SHIM Ambient Cloud` | Poly | Ethereal `+1` & `+2 Oct` shimmer cloud with `150 ms` soft swell |
| 43 | `SHIM Bowed Violin` | Poly | Deep `340 ms` violin swell + `4.8 Hz` subtle string vibrato |
| 44 | `SHIM Dark 5th Wash` | Hybrid | Brooding `Sub 5th` + low-damped `3.8 kHz` dark cathedral wash |
| 45 | `SHIM Space Rotary` | Poly | Rotating Leslie shimmer cloud in wide `185%` stereo |
| 46 | `SHIM Moonbase Pad` | Poly | Huge `210 ms` swelled Space: 1999 lunar command ambient pad |
| 47 | `SHIM Eagle Horizon` | Hybrid | Analog sub anchor + glowing `+12th` horizon shimmer bloom |
| 48 | `SHIM Stasis Glass` | Poly | Crystalline `13 kHz` `+2 Oct` glass shimmer ready for **`FREEZE PAD`** |
| 49 | `SHIM Lunar Choir` | Poly | Lush `30 ct` detuned `-4th` + octave choral wash |

---

## 11. Practical MPC Workflows & Signature Recipes

1. **Instant Fat Kick / Drum Loop Weight (Zero Phase Smear):**
   Load `BEAT Drum Sub Kick` (#36) directly on your Drum Program or Drum Submix. `Range = Low<250` ensures hi-hats and snares never false-trigger the sub divider, while `Sub Mono = On` locks the added sub dead-center!
2. **Polyphonic Sample Chop Transformer:**
   Drop Octaver on a soulful Rhodes or guitar sample chop with `ORGAN POG Cathedral` (#13) or `BEAT Split Lift` (#37). Flip to **`MACROS`** and record Q-Link automation on **`PAD SWELL`** and **`OCT +1/HM`** during builds!
3. **Live Stasis Drone + Soloing:**
   Load `SHIM Stasis Glass` (#48), play a sustained chord on your pads or keyboard, then sweep **`FREEZE PAD`** past `+35%` (or flip `Freeze = On`). The chord locks into an infinite lunar pad while your live dry playing still passes right over the top!
4. **Bootsy / Mu-Tron Synth-Bass Out of Any Bass Program:**
   Load `BASS Mu-Tron Funk` (#7) or `BASS Deep Impact` (#9) on an electric bass keygroup/audio track. Sweep **`ENV WAH`** on `MACROS` to ride the resonant filter peak live.

---

## 12. Troubleshooting & CPU Tips

| Issue | Fix |
|---|---|
| **Sub-octave glitches on full chords in `Analog` / `Synth`** | `Analog` & `Synth` are monophonic fundamental trackers. Switch **`Engine`** to **`Poly`** or **`Hybrid`**, OR set **`Range = Low<250`** so subs track only the bass note. |
| **Idle rumble / hum between phrases** | Raise **`Gate`** on `SHAPER` from `-64 dB` toward `-48 dB`. |
| **Drums sound smeared in `Poly` mode** | Raise **`Tightness`** toward `80–95%` (shortens grain window to `18 ms` for crisp transients) or switch to **`Hybrid`** / **`Analog`**. |
| **Plugin doesn't appear on MPC after copy** | Confirm **MPC OS 3.10.1+**, both **Enable Enhancements** and **External Plugin Support** are ON, folder is `<drive>/VST2 Plugins/PhilippeBack - VST - Octaver/`, and restart the MPC. If an SD card is mounted `noexec`, install on internal storage (`az01-internal-sd`). |
| **CPU Optimization** | Octaver averages **~0.35% desktop CPU** (~2–4% of one ARMv7 core). Turning `Mod Depth = 0%`, `Shimmer = 0%`, or unused `Poly` voices to `0%` auto-bypasses those stages completely. |
