# Didje - User Guide

**Aether Edition Physical-Modeling & Circular-Breathing Didgeridoo Synthesizer**  
**Manual Version 1.4** · **PhilippeBack**

---

## Table of Contents

1. [Introduction](#1-introduction)
   - [Key Features](#11-key-features)
   - [System Requirements](#12-system-requirements)
2. [Standalone MPC Setup & Installation](#2-standalone-mpc-setup--installation)
3. [Conventions Used in This Guide](#3-conventions-used-in-this-guide)
4. [User Interface & Hardware Q-Link Navigation](#4-user-interface--hardware-q-link-navigation)
   - [4-Tab Function-Key Architecture (`F1`–`F4`)](#41-4-tab-function-key-architecture-f1f4)
   - [Hardware Q-Link Mapping Matrix](#42-hardware-q-link-mapping-matrix)
   - [Live Aether Bore & Formant Visualizer](#43-live-aether-bore--formant-visualizer)
5. [Module & Parameter Reference](#5-module--parameter-reference)
   - [5.1 Lip-Reed & Throat Exciter](#51-lip-reed--throat-exciter)
   - [5.2 Waveguide Bore, Sub Weight & Overblow Toot](#52-waveguide-bore-sub-weight--overblow-toot)
   - [5.3 Vocal Tract & 24-Pattern Circular-Breathing Engine](#53-vocal-tract--24-pattern-circular-breathing-engine)
   - [5.4 Acoustic Canyon/Aether Space & ADSR Contour](#54-acoustic-canyonaether-space--adsr-contour)
6. [Workflows & "How-To" Guides](#6-workflows--how-to-guides)
7. [Factory Preset Directory (`96` Programs)](#7-factory-preset-directory-96-programs)
8. [Appendix & Troubleshooting](#8-appendix--troubleshooting)
9. [Trademarks and Licenses](#9-trademarks-and-licenses)

---

## 1. Introduction

**Didje** is a physical-modeling, vocal-tract formant-morphing, and circular-breathing didgeridoo synthesizer crafted specifically for Akai MPC standalone hardware. Rather than layering static samples or sweeping a basic auto-wah over a sawtooth wave, **Didje** couples an asymmetric lip-reed + vocal-cord exciter into a half-period closed-open/conical waveguide bore, splits the fundamental sub-bass strictly mono at `160 Hz`, and drives dual stereo `A → E → I → O → U` formant resonators with a 24-pattern tempo-locked circular-breathing phrase engine.

### 1.1 Key Features
- **Coupled Conical/Cylindrical 1D Waveguide Bore:** Four physical tube geometries (**Eucalypt**, **Cylinder**, **Bell Horn**, **Deep Log**) with Dattorro allpass fractional-delay tuning and 1-pole damping phase-delay compensation.
- **24-Pattern Circular-Breathing Phrase Engine:** Sample-accurate PPQ-synced tongue throws, cheek bounces, Euclidean/polyrhythmic cycles (`3:4`, `5:8`, `7:16`), inhale **Sniff Chuff** air bursts, physical **Tongue Snap** waveguide transients, and kick-safe **Pocket Offs** (`–50% to +50%`).
- **Throat Singing & Dingo Bark Modulation:** Vocal-cord oscillator modulating the lip-reed aperture in **Sub 0.5x** (Tuvan Kargyraa), **Unison**, **Fifth** (`1.5x`), or velocity-triggered **Bark** pitch-swoop modes.
- **Tunable Overblow Toot & Mono Sub Weight:** Dedicated post-bore soft-saturated overblow (**10th**, **11th**, **12th**, **2nd Hoot**) with transient drone ducking, paired with a phase-locked `-1 Oct` mono sub-harmonic stage.
- **Phase-Safe Stereo Width & Canyon/Aether Space:** Zero-comb-filtering stereo spread via right-channel `F2/F3` formant offsets (`+3% to +5%`) plus a high-passed (`>180 Hz`) stereo **Wood / Cave / Aether** acoustic diffuser.
- **96 Gain-Calibrated Factory Presets:** Spanning 10 banks (`Core`, `AETH:`, `PSY:`, `TRAD:`, `ROAR:`, `POLY:`, `SUB:`, `PLUK:`, `ATMO:`, `FX:`).

### 1.2 System Requirements
- **Hardware:** Akai MPC X, MPC X SE, MPC Live, MPC Live II, MPC Live III, MPC One, MPC One+, MPC Key 37, MPC Key 61, MPC XL, or Force.
- **Firmware:** **MPC OS 3.10.1 or later**.

> **Important:** External plugin support must be enabled on your MPC under **Preferences > Enhancements (Beta) > Enable Enhancements** and **External Plugin Support**.

---

## 2. Standalone MPC Setup & Installation

1. Connect your MPC storage drive (SD card, USB drive, or internal SATA SSD in Controller/USB Drive mode) to your computer.
2. Create a folder named *`VST2 Plugins`* at the root of that drive if it does not already exist.
3. Copy the entire folder *`PhilippeBack - VST - Didje`* into *`VST2 Plugins`*.
4. Safely eject the drive, return to standalone mode on your MPC, open **Preferences > Enhancements (Beta)**, and verify **Enable Enhancements** and **External Plugin Support** are turned on.
5. Create a **Plugin** track, tap the **Plugin** selector, and choose **Didje** (under **PhilippeBack**).

---

## 3. Conventions Used in This Guide

- **Bold** text indicates hardware buttons/knobs (**Q-Link 13**), touchscreen tabs (**PERFORM**, **GROOVE**), and parameter names (**Vowel Morph**).
- *Italic* text indicates folder paths (*`VST2 Plugins`*) and acoustic concepts.
- Menu paths use angle brackets: **Preferences > Enhancements (Beta)**.

---

## 4. User Interface & Hardware Q-Link Navigation

### 4.1 5-Tab Function-Key Architecture (`F1`–`F5`)

| Key | Tab Label | Role |
|---|---|---|
| **F1** | **PERFORM** | Complete 16-control live performance surface covering vowels, phrase groove, bore, sub, throat, space, and output. |
| **F2** | **GROOVE** | Deep circular-breathing phrasing lab (**Phrase Pat**, **Pocket Offs**, **Tongue Snap**, **Sniff Chuff**, **Wood Drift**) + live **Aether Bore & Formant** display. |
| **F3** | **BORE+VOX** | Tube acoustics (**Bore Model**), throat vocalization (**Throat Tune**, **Throat Growl**), overblow harmonics (**Toot Harm**), and **Pocket Offs** utility. |
| **F4** | **SPACE / SAMPLE** | **SubTab 1 (`SPACE`):** Acoustic space, 4-fader ADSR envelope, glide, and live display. **SubTab 2 (`SAMPLE`):** OPx4-style 16-slot WAV Sample Layer (`OFF` bar + `4 × 4` slot matrix, `EXCITER/LAYER`, `ONE-SHOT/LOOP/STEP-TRIG`, `FIXED/TRACK`, plus **Sample Slot / Sample Mix / Sample Tune / Out Gain** Q-Links). |
| **F5** | **PAT TRAD / CLUB / POLY / VOW** | **48-Pattern Direct Phrase Launcher** (`4` sub-pages cycled with **F5**, `12` instant-touch tiles per bank), **9 Direct-Tap Division Buttons** (`1/2..1/16D`), **Live 16-Step Playhead & Formant Cursor**, and bottom **Vowel Morph / Vowel Peak / Wobble Depth / Tongue Snap** Q-Links. |

### 4.2 Hardware Q-Link Mapping Matrix (`"qlinkGroups": "rows"`)

Each horizontal row of 4 controls maps to one hardware Q-Link bank (or the 4 rows of the 16-knob grid on MPC Live / One / X: Row 1 = **Q-Link 13–16**, Row 2 = **Q-Link 9–12**, Row 3 = **Q-Link 5–8**, Row 4 = **Q-Link 1–4**).

| Row (Q-Links) | **F1: PERFORM** | **F2: GROOVE** | **F3: BORE+VOX** | **F4: SPACE** | **F5: PAT (SubTabs 1–4)** |
|---|---|---|---|---|---|
| **Row 1 (13–16)** | Vowel Morph · Vowel Peak · Breath Growl · Lip Drive | Phrase Pat · Wobble Rate · Wobble Depth · Pocket Offs | Bore Model · Drone Tune · Bore Damp · Sub Weight | Space Type · Space Size · Space Mix · Body Width | *(Pads — Q13–16: Rate, Pat, Breath, Lip)* |
| **Row 2 (9–12)** | Phrase Pat · Wobble Rate · Wobble Depth · Pocket Offs | Tongue Snap · Sniff Chuff · Vowel Morph · Vowel Peak | Lip Drive · Breath Growl · Tongue Snap · Wood Drift | Attack · Decay · Sustain · Release | *(Pads — Q9–12: Sniff, Sub, Toot, Throat)* |
| **Row 3 (5–8)** | Drone Tune · Bore Damp · Sub Weight · Toot / Overb | Wood Drift · Vel Expr · Glide · Breath Growl | Throat Tune · Throat Growl · Vowel Morph · Vowel Peak | Glide · Drone Tune · Vel Expr · Out Gain | *(Pads — Q5–8: Damp, Space, Width, Gain)* |
| **Row 4 (1–4)** | Throat Growl · Space Mix · Body Width · Out Gain | *(Visualizer — Q1–4: Sub, Toot, Width, Gain)* | Toot Harm · Toot / Overb · Pocket Offs · Body Width | *(Visualizer — Q1–4: Sub, Toot, Width, Gain)* | Vowel Morph · Vowel Peak · Wobble Depth · Tongue Snap |

### 4.3 Live Aether Bore & Formant Visualizer
On **GROOVE** (**F2**) and **SPACE** (**F4**), Row 4 displays a dual-layer ~30 Hz real-time acoustic scope:
- **Standing-Wave Bore Filaments (`Viz Breath`):** Displays odd-mode waveguide bore energy blooming from bioluminescent cyan into eucalyptus amber on breath accents.
- **3-Peak Formant Curve & Beacon (`Viz Vowel`):** Tracks the active 3-band vocal resonance across the **A · E · I · O · U** spectral markers as **Phrase Pat**, **Vowel Morph**, **Mod Wheel**, and **Aftertouch** articulate the sound.

---

## 5. Module & Parameter Reference

> **Note:** **Out Gain** (`Parameter 0`) is intentionally placed at index `0` because the MPC host nudges Parameter 0 on load to initialize plugin automation state.

### 5.1 Lip-Reed & Throat Exciter

| Parameter | ID / Index | Range & Default | Description |
|---|---|---|---|
| **Breath Growl** | `breath_growl` (`2`) | `0–100%` (`35%`) | Bandpass-filtered pink breath turbulence and air pressure into the lip-reed shaper. |
| **Lip Drive** | `harm_grit` (`22`) | `0–100%` (`35%`) | Asymmetric lip-reed saturation intensity, from mellow wood purr to raspy buzzsaw. |
| **Tongue Snap** | `tongue_snap` (`15`) | `0–100%` (`30%`) | Sharpens phrase attack contours and injects a physical woody lip-pop impulse into the bore on note onsets and accented steps. |
| **Throat Growl** | `throat_voice` (`19`) | `0–100%` (`0%`) | Vocal-cord modulation sung into the vibrating lips for guttural sideband roar. |
| **Throat Tune** | `throat_mode` (`20`) | `Sub 0.5x`, `Unison`, `Fifth`, `Bark` (`Sub 0.5x`) | Selects octave-down Tuvan Kargyraa (`0.5x`), organic beating `Unison`, harmonic `Fifth` (`1.5x`), or velocity-triggered Dingo `Bark` pitch-drop. |
| **Wood Drift** | `drift_amt` (`26`) | `0–100%` (`35%`) | Scales irrational-ratio (`1 : 1/π`) dual-spline pitch and pulse-width instability (`0%` = digital psy lock; `100%` = organic campfire drift). |

### 5.2 Waveguide Bore, Sub Weight & Overblow Toot

| Parameter | ID / Index | Range & Default | Description |
|---|---|---|---|
| **Bore Model** | `bore_shape` (`16`) | `Eucalypt`, `Cylinder`, `Bell Horn`, `Deep Log` (`Eucalypt`) | Selects conical termite-carved eucalyptus, pure odd-harmonic cylinder, bright flared agave/horn bell, or deep ironbark log resonance. |
| **Drone Tune** | `drone_tune` (`5`) | `–24.0 to +24.0 st` (`0.0 st`) | Coarse semitone transposition of the drone, sub-octave, throat, and overblow ratios. |
| **Bore Damp** | `bore_damp` (`6`) | `0–100%` (`40%`) | Exponential wood high-frequency absorption (`6.5 kHz` bright hardwood down to `550 Hz` dark hollow tube). |
| **Sub Weight** | `sub_weight` (`17`) | `0–100%` (`35%`) | Reinforces the mono `<160 Hz` fundamental and blends a phase-locked `-1 Oct` sub-harmonic without muddying upper formants. |
| **Toot / Overb** | `toot_blend` (`7`) | `0–100%` (`35%`) | Level and velocity transient accent of the blown overtone horn, ducking the fundamental drone naturally on attack. |
| **Toot Harm** | `toot_mode` (`18`) | `10th`, `11th`, `12th`, `2nd Hoot` (`11th`) | Tunes the overblow to flared `10th` (`2.52x`), classic `11th` (`2.828x`), cylindrical `12th` (`3.00x`), or screaming `2nd Hoot` (`4.757x`). |

### 5.3 Vocal Tract & 24-Pattern Circular-Breathing Engine

| Parameter | ID / Index | Range & Default | Description |
|---|---|---|---|
| **Vowel Morph** | `vowel_morph` (`1`) | `0–100%` (`30%`) | Base tongue position across the 100%-wet stereo **A → E → I → O → U** SVF formant banks. |
| **Vowel Peak** | `formant_res` (`21`) | `0–100%` (`45%`) | Resonance/focus (`Q`) of the 3 formant bands, from woody talk (`0%`) to acid formant whistle (`100%`). |
| **Phrase Pat** | `phrase_pat` (`12`) | `48` patterns (`Pulse`) | Selects the multi-step circular-breathing accent, vowel-throw, and inhale-sniff sequence (`0–23` Core + `24–47` Expanded Sub-Banks). |
| **Wobble Rate** | `wobble_rate` (`3`) | `1/2` .. `1/16D` (`1/8`) | Tempo-synced step subdivision locked to MPC song PPQ (with 70 ms Q-Link sweep debounce + 9 direct-tap buttons on **F5** for click-free division jumps). |
| **Wobble Depth** | `wobble_depth` (`4`) | `0–100%` (`45%`) | Depth of rhythmic formant throws, cheek-puff amplitude modulation, and lip pressure pulses. |
| **Pocket Offs** | `phrase_pocket` (`13`) | `–50% to +50%` (`0%`) | Shifts phrase timing behind (`+`) or ahead of (`–`) the beat so bass accents sit cleanly in the pocket around kick transients. |
| **Sniff Chuff** | `sniff_accent` (`14`) | `0–100%` (`25%`) | Injects a crisp `2.35 kHz` nasal inhale air burst and F2/F3 vowel pinch on circular-breathing sniff steps. |

#### Circular-Breathing Phrase Patterns (`0–23`)
| # | Pattern | Steps / Contour | Musical Use |
|---:|---|---|---|
| `0` | **Pulse** | `1` · Percussive | Classic single cheek stroke per **Wobble Rate** |
| `1` | **Aether Digiri** | `8` · Percussive | Signature syncopated *Du-Ka-Ta-Sniff-Ba-Ta* rolling vowel groove |
| `2` | **Wakata Roll** | `4` · Percussive | Traditional *Wa-Ka-Ta-oom* double-tongue bounce |
| `3` | **Inhale Sniff** | `4` · Bounce | Off-beat cheek squeeze + strong circular inhale snatch |
| `4` | **Triplet Whip** | `3` · Percussive | 3-stroke rolling tongue whip |
| `5` | **Psy Gallop** | `4` · Chop | `K-B-B-B` rolling psytrance bassline (step 1 ducks the kick) |
| `6` | **Trip-Hop Sway** | `8` · Bounce | Laid-back Bristol swung breath & smoky vowel glide |
| `7` | **3:4 Polyrhythm** | `12` · Percussive | 3-against-4 cross-accented polymetric cycle |
| `8` | **5:8 Euclidean** | `8` · Percussive | 5-hit tribal Euclidean cross-pulse (`x . x x . x x .`) |
| `9` | **7:16 Shaman** | `16` · Percussive | 7-accent hypnotic odd ritual cycle |
| `10` | **Double Tongue** | `4` · Chop | Rapid *Ta-Ka-Ta-Ka* percussive articulation |
| `11` | **Cheek Bounce** | `4` · Bounce | Elastic dual-peak `U → O → A → I` bounce |
| `12` | **Dingo Call** | `8` · Percussive | Syncopated double-bark phrase |
| `13` | **Kookaburra** | `8` · Chop | Staccato laughing cluster accents |
| `14` | **Sub Throb** | `2` · Tide | Deep slow diaphragm pressure swell |
| `15` | **Acid Squelch** | `8` · Percussive | Resonant 303-style formant spike stabs |
| `16` | **Neuro Chop** | `8` · Chop | Tight gated vocal-tract chops |
| `17` | **Dub Offbeat** | `4` · Bounce | Off-beat skanking cheek & air throw |
| `18` | **Broken Beat** | `16` · Percussive | Syncopated UK broken-beat sub pocket |
| `19` | **Didje Roll 16** | `16` · Percussive | Full-bar evolving circular phrase with turnaround |
| `20` | **Breath Tide** | `4` · Tide | Smooth asymmetric ocean inhale/exhale arc |
| `21` | **Reverse Suck** | `2` · Reverse | Backward suction swell into beat boundary |
| `22` | **Step Arp Vow** | `8` · Chop | Stepped **A-E-I-O-U** harmonic vowel sequencer |
| `23` | **Chaos Drift** | `8` · Bounce | Non-repeating spline-modulated organic phrasing |
| `24` | **Yidaki Dhirrl** | `8` · Percussive | Rapid Arnhem retroflex tongue-tip flutter (`PAT TRAD`) |
| `25` | **Double Sniff** | `8` · Bounce | Paired circular-breathing nasal air snatches (`PAT TRAD`) |
| `26` | **Offbeat Pump** | `4` · Tide | 4x4 kick-ducking house/trance sidechain swell (`PAT CLUB`) |
| `27` | **Rolling 16T** | `6` · Chop | 6-step rolling triplet psytrance gallop (`PAT CLUB`) |
| `28` | **Goa 3-3-2** | `8` · Percussive | Classic `3+3+2` tresillo progressive Goa accent driver (`PAT CLUB`) |
| `29` | **Techno Rumble** | `8` · Tide | Dark warehouse off-kick cavernous sub surge (`PAT CLUB`) |
| `30` | **Hardgroove** | `16` · Percussive | Percussive loop-techno syncopated tongue pocket (`PAT CLUB`) |
| `31` | **303 Accent 16** | `16` · Chop | Acid formant-spike bassline with sharp staccato rests (`PAT CLUB`) |
| `32` | **Trip-16 Fill** | `16` · Chop | 3-beat rolling groove exploding into rapid turnaround whip (`PAT CLUB`) |
| `33` | **5:16 Afro** | `16` · Percussive | 5-hit timeline bell cycle across 16 steps (`PAT POLY`) |
| `34` | **7:8 Balkan** | `7` · Percussive | `2+2+3` Aksak odd-meter ritual dance (`PAT POLY`) |
| `35` | **9:16 Ritual** | `16` · Bounce | 9-hit dense Euclidean shamanic trance pulse (`PAT POLY`) |
| `36` | **DnB 2-Step** | `16` · Percussive | Amen / 2-step drum-and-bass sub & ghost-snap pocket (`PAT POLY`) |
| `37` | **Halftime Stomp** | `8` · Bounce | Heavy halftime chest stomp with beat-3 vocal roar (`PAT POLY`) |
| `38` | **AEIOU Sweep** | `8` · Tide | Smooth triangular `A → E → I → O → U → O → I → E` vocal arc (`PAT VOW`) |
| `39` | **Talking Wah** | `8` · Bounce | Speech-like *Ya-Yo-Yi-Yu* vocal syllable contour (`PAT VOW`) |
| `40` | **Formant Ladder** | `8` · Chop | 8-step ascending harmonic overtone staircase (`PAT VOW`) |
| `41` | **Stutter Gate** | `16` · Chop | 16-step hard rhythmic trance-gate chopper (`PAT VOW`) |
| `42` | **Swell-Drop 8** | `8` · Reverse | 8-step reverse inhale crescendo into beat-8 vowel drop (`PAT VOW`) |
| `43` | **Sniff Stutter** | `8` · Percussive | Hyper-percussive quad inhale-chuff showcase (`PAT VOW`) |
| `44` | **Ping-Pong Vow** | `8` · Bounce | Alternating extreme `A ↔ U` mouth-cavity bounce (`PAT VOW`) |
| `45` | **Sub-to-Scream** | `4` · Percussive | Dark `U` sub-floor snapping open into bright acid scream (`PAT VOW`) |
| `46` | **Throat Mantra** | `12` · Tide | 12-step ceremonial breath & overtone chant (`PAT VOW`) |
| `47` | **Laser Cascade** | `8` · Percussive | 8-step descending tongue-slap ricochet (`PAT VOW`) |

### 5.4 Acoustic Canyon/Aether Space & ADSR Contour

| Parameter | ID / Index | Range & Default | Description |
|---|---|---|---|
| **Space Type** | `space_mode` (`23`) | `Dry`, `Wood`, `Cave`, `Aether` (`Dry`) | Selects true bypass (`Dry`), tight timber room (`Wood`), sandstone canyon (`Cave`), or modulated shimmer hall (`Aether`). |
| **Space Size** | `space_decay` (`25`) | `0–100%` (`45%`) | Adjusts reflection delay span, feedback decay, and high-frequency stone/wood damping. |
| **Space Mix** | `space_mix` (`24`) | `0–100%` (`0%`) | High-passed (`>180 Hz`) stereo space blend — keeps sub-bass 100% tight and mono. |
| **Body Width** | `body_width` (`9`) | `0–100%` (`45%`) | Shifts right-channel `F2/F3` formants `+3% to +5%` (`0%` = pure mono; zero comb filtering on mono sum). |
| **Glide** | `glide` (`8`) | `0–200 ms` (`20 ms`) | Monophonic legato portamento time when overlapping notes. |
| **Vel Expr** | `vel_sens` (`27`) | `0–100%` (`55%`) | Scales pad velocity influence over **Toot**, **Tongue Snap**, **Bark**, and output dynamics. |
| **Attack / Decay / Sustain / Release** | `10, 28, 29, 11` | `2–250 ms` / `20–1500 ms` / `0–100%` / `20–450 ms` | Full amplitude ADSR (`Sustain = 100%` for infinite circular drones; `Sustain = 0–30%` for percussive plucks & wood `808` hits). |
| **Out Gain** | `out_gain` (`0`) | `–24.0 to +6.0 dB` (`–3.0 dB`) | Final output trim feeding the stereo-linked `2 ms` lookahead `–0.5 dBFS` safety limiter. |

### 5.5 OPx4-Style Sample Layer (`F4` SubTab 2 — `SAMPLE`)

Drop up to `16` WAV files (PCM 8/16/24/32-bit or IEEE 32-bit float, mono or stereo, any sample rate) into *`VST2 Plugins/PhilippeBack - VST - Didje/Content/Samples/`* on your MPC drive. Files are sorted alphabetically (`01_`..`16_` prefixes recommended), downmixed to mono, and peak-normalized to `-1.0 dBFS` on load (capped at `15 s @ 48 kHz` per slot and `32 MB` total RAM). Eight curated starter WAVs (`01_Breath_Chant.wav` .. `08_Aether_Choir.wav`) are included out of the box.

| Parameter | ID / Index | Range & Default | Description |
|---|---|---|---|
| **Sample Slot** | `sample_slot` (`33`) | `Off`, `Slot 1` .. `Slot 16` (`Off`) | Selects the active WAV slot from *`Content/Samples/`* (`Off` bypasses the engine with zero CPU overhead). |
| **Sample Mix** | `sample_mix` (`34`) | `0–100%` (`0%`) | Blends the sample into the selected route (`15 ms` smoothed). |
| **Sample Route** | `sample_route` (`35`) | `Exciter`, `Layer` (`Exciter`) | **Exciter** crossfades the sample into the lip-reed before the conical waveguide bore (turning speech/textures into pitched wood resonances); **Layer** injects the sample post-bore via a `60 Hz` high-pass filter into the stereo A–E–I–O–U formants, rhythm gate, and **AetherSpace** while keeping the mono sub clean. |
| **Sample Mode** | `sample_mode` (`36`) | `One-Shot`, `Loop`, `Step-Trig` (`One-Shot`) | **One-Shot** plays once per fresh note-on; **Loop** wraps continuously while a note is held; **Step-Trig** re-triggers from the start on every accented step (`>= 65%`) of the active circular-breathing phrase with a `2.5 ms` anti-click ramp. |
| **Sample Pitch** | `sample_pitch` (`37`) | `Fixed`, `Track` (`Fixed`) | **Fixed** preserves natural speech/formant speed across all notes; **Track** pitches playback chromatically relative to `C2` (MIDI `36`). |
| **Sample Tune** | `sample_tune` (`38`) | `–24.0 to +24.0 st` (`0.0 st`) | Fine/coarse semitone transposition of the sample playback rate. |

---

## 6. MIDI Expression, Controller Setup & Playing Guides

### 6.1 MIDI Input Reference
- **16-Note Mono Legato Stack:** Fresh notes snap immediately to pitch and reset oscillator phases; overlapping notes glide smoothly at **Glide** (`0–200 ms`) with last-note priority on release. Play `C1–G1` on `0 st` presets and `C2–G2` on `–12 st` bass/psy presets.
- **Velocity (`Vel Expr`):** Drives amplitude dynamics, **Toot** overblow transient pop, **Tongue Snap** pitch-thump & wood-knock click, and the Dingo **Bark** swoop.
- **Pad Aftertouch (Both Poly `0xA0` & Channel Pressure `0xD0`):** Works out of the box with MPC standalone's default Poly Aftertouch pads as well as MIDI keyboards. Leaning into a pad physically swells **Lip Drive** (`+45%`), **Vowel Peak** resonance (`+28%`), **Wobble Depth** (`+30%`), **Breath Growl** (`+45%`), **Toot** overblow, a balanced `+22%` vowel lift, and `+2.5 dB` presence.
- **Mod Wheel (`CC 1`):** Opens **Vowel Morph** upward (`+35%`) for one-handed mouth-cavity sweeps.
- **Sustain Footswitch (`CC 64` Drone Latch):** Pressing a footswitch latches the active drone hands-free so you can release the pads/keys to work Q-Links or encoders; playing new notes while latched glides smoothly to the new root, and releasing the pedal triggers a clean ADSR release.
- **8-Encoder USB MIDI Controller (e.g., Akai Advance 49 via MPC MIDI Learn):** Map Knobs `1–8` in standard MIDI mode to **Vowel Morph** (`K1`), **Vowel Peak** (`K2`), **Breath Growl** (`K3`), **Lip Drive** (`K4`), **Wobble Depth** (`K5`), **Toot / Overb** (`K6`), **Throat Growl** (`K7`), and **Space Mix** (`K8`), while using the **F5** touchscreen pads & division buttons for instant pattern/rate jumps.

### 6.2 How Each Preset Family Is Meant to Be Played

| Bank | Play Style & Register | Expression Technique |
|---|---|---|
| **Core (`0–7`)** | General drones & grooves (`C1–G1`) | Hold single low roots; use pad velocity on `Overblow Toot` and press into Aftertouch to snarl. |
| **`AETH:` (`8–19`)** | Tempo-synced circular grooves | Hold 1–4 bar notes so the PPQ-locked phrase drives rhythm; lean into Aftertouch/Mod Wheel on turnarounds. |
| **`PSY:` (`20–31`)** | Kick-locked rolling bass (`C2–G2`, `–12 st`) | Hold 1–2 bar notes (`Psy Gallop` ducks beat 1; `Kick-Pocket` clears kick); overlap legato notes on `Goa 303 Tube`. |
| **`TRAD:` (`32–41`)** | Authentic bushcraft tubes (`C1–G1`) | Dynamic pad velocity pops `Arnhem Yidaki` toots and `Dingo Howl` / `Kookaburra` vocal barks. |
| **`ROAR:` (`42–51`)** | Throat singing & beast bass | Long holds let `0.5x` Kargyraa & `1.5x` Fifth larynx sidebands lock in; hard hits trigger `Dingo Pack` swoops. |
| **`POLY:` (`52–61`)** | Cross-rhythms & Euclidean cycles | Hold continuous 2–4 bar notes (or latch with `CC 64` footswitch) so `3:4`, `5:8`, `7:16`, and 16-step cycles resolve. |
| **`SUB:` (`62–71`)** | Sound-system & DnB bass (`C2–G2`, `–12 st`) | Overlap legato notes on `Reece`, `Neurofunk`, and `Glide Bomb`; finger-drum `Clean 808 Pipe` as one-shots. |
| **`PLUK:` (`72–79`)** | Percussive tongue-slaps & leads | Fast attack (`2–6 ms`), short decay; finger-drum staccato 16th melodies and rhythmic knocks. |
| **`ATMO:` (`80–89`)** | Ritual caves & cinematic pads | Slow attack (`60–210 ms`), long Cave/Aether tails; hold multi-bar roots or latch with `CC 64` sustain. |
| **`FX:` (`90–95`)** | Transitions, risers & creatures | Trigger on 4/8-bar turnarounds; play wide legato interval leaps on `Alien Spaceship` & `Swamp Creature`. |

### 6.3 Pairing `Didje` Into `Mushin` (The Ultimate Psy-Didge Chain)
Insert **Mushin** on the first FX slot of your **Didje** track:
- Set **Didje** `Space Type` to `Dry` or `Wood` (`20%`) so `Didje` delivers raw, punchy mono sub + stereo formants.
- In **Mushin**, engage **M/S** dual filters (keeping Mid sub clean while sweeping Side `ACID` or `VOWL`), add `1/32` **GATE** chops with `+30%` `Gate Offset`, and feed **3:4 X** or **DIFFUSE** delay.

---

## 7. Factory Preset Directory (`96` Programs)

- **`0–7` Core Foundations (`8`):** `Init Eucalyptus`, `Earth Drone`, `Aether Digiridood`, `Hollow Eucalyptus`, `Overblow Toot`, `Psy Acid Didge`, `Campfire Ironbark`, `Pure Sub Cylinder`
- **`8–19` `AETH:` Aether Grooves & Trip-Hop (`12`):** `Forest Bounce`, `Elf Wakata`, `Trip-Hop Mist`, `Sniff & Whip`, `Canopy Dub`, `Pixie Stutter`, `Mossy Sub Roll`, `Cheeky Triplet`, `Bristol Dusk`, `Sunlit Bell`, `Moonlit Tide`, `Digiri Master`
- **`20–31` `PSY:` Psytrance & Forest Drivers (`12`):** `Rolling Gallop`, `Goa 303 Tube`, `Darkpsy Chainsaw`, `Forest Swamp`, `Kick-Pocket Didge`, `Zenonesque Groove`, `Full-On Screamer`, `Triplet Vortex`, `Ozora Sunrise`, `Hi-Tech Chatter`, `Alien Didgeridoo`, `Bush Prog Pluck`
- **`32–41` `TRAD:` Timber & Regional Tubes (`10`):** `Arnhem Yidaki`, `Maguk Mago`, `Termite Bloodwood`, `Desert Mallee`, `Agave Quiote`, `Bamboo PVC`, `Dingo Howl`, `Kookaburra Laugh`, `Kangaroo Hop`, `Dusty Outback`
- **`42–51` `ROAR:` Throat Singing & Beast Bass (`10`):** `Tuva Kargyraa`, `Fifth Chant`, `Dingo Pack`, `Mongolian Cave`, `Bullroarer Spin`, `DidjeZilla`, `Cyber Gargoyle`, `Talking Shaman`, `Brass Horn Snarl`, `Feral Undertone`
- **`52–61` `POLY:` Polyrhythms & Euclidean (`10`):** `3 Against 4`, `5-8 Euclidean`, `7-16 Ritual`, `Dotted Spiral`, `Triplet Gallop`, `UK Broken Didge`, `16-Bar Turnaround`, `Stepped Formants`, `Offbeat Skank`, `Polyrhythm Cave`
- **`62–71` `SUB:` Dub, DnB & Sound-System (`10`):** `Sound System D1`, `Reece Didgeridoo`, `Wobble Dub 1/8T`, `Neurofunk Bore`, `Deep Meditate`, `Half-Time Slap`, `Reverse Vacuum`, `Glide Bomb`, `Tectonic Plate`, `Clean 808 Pipe`
- **`72–79` `PLUK:` Percussive Slaps & Leads (`8`):** `Tongue Slap`, `Toot Trumpet`, `Jaw Harp Bounce`, `Hollow Knock`, `Acid Pluck`, `Screaming Hoot`, `Sniff Perc`, `Rubber Tube`
- **`80–89` `ATMO:` Caves & Aether Pads (`10`):** `Cathedral Trees`, `Red Canyon`, `Bioluminescent`, `Dreamtime Cave`, `Frozen Tundra`, `Astral Choir`, `Subterranean`, `Solar Eclipse`, `Endless Breath`, `Void Horizon`
- **`90–95` `FX:` Creature & Sci-Fi (`6`):** `Alien Spaceship`, `Swamp Creature`, `Didje Talkbox`, `Wind Tunnel`, `Laser Didgeridoo`, `Full Aether Chaos`

---

## 8. Appendix & Troubleshooting

| Symptom | Cause | Solution |
|---|---|---|
| **Didje** does not appear in the MPC plugin list | Enhancements disabled or wrong folder name | Enable **Preferences > Enhancements (Beta) > External Plugin Support** and verify the folder is named exactly *`PhilippeBack - VST - Didje`* inside *`VST2 Plugins`*. |
| Note cuts off quickly instead of droning | Active `PLUK:` or `808` preset has `Sustain = 0%` | Raise **Sustain** on **SPACE** (**F4** Row 2) to `100%` or select a drone/groove preset. |
| Pitch plays an octave lower than middle C | `Drone Tune` is set to `–12.0 st` on `SUB:` / `PSY:` presets | Play pads around `D2–G3` or return **Drone Tune** to `0.0 st`. |

---

## 9. Trademarks and Licenses

**Didje** © 2026 **PhilippeBack**. Released under the MIT License.  
Akai Professional, MPC, Force, and AIR Music Technology are trademarks of inMusic Brands, Inc. VST is a trademark of Steinberg Media Technologies GmbH.
