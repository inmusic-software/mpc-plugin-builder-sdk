# Vocoder — User Manual (v2.0.0)

**Manufacturer:** PhilippeBack  
**Format:** VST2 Effect (`PhilippeBack - VST - Vocoder`, UID `Voc1`)  
**Platforms:** Akai MPC Standalone (MPC OS 3.10.1+, 32-bit & 64-bit ARM) & MPC Sample Knob FX (Firmware 1.4.0+)

---

## 1. Overview

**Vocoder v2.0.0** is a Cylon-themed **16-band, 4th-order Cytomic TPT SVF Channel Vocoder** built for Akai MPC standalone hardware. It pairs hardware-grade filter bank clarity (band-scaled low-end envelope floors, broadband phase-pure sub-oscillator, plosive + sibilance transient extraction, and a 180 Hz high-passed VP-330 3-phase BBD stereo ensemble) with zero-MIDI standalone playability:

- **4 Input Modes:** `L->R`, `R->L` (dual-mono submix split), `Internal` (4-voice chord synth), and **`Self`** (instant single-track formant shifter / spectral robotizer on drums, samples, or synths—no Submix required).
- **Smart Diatonic Harmonizer (`Diat Min` / `Diat Maj`):** Sing any melody on a single audio track and have the internal synth harmonize automatically with scale-aware chords (`i, ii°, III, iv, v, VI, VII` or `I, ii, iii, IV, V, vi, vii°`) like an Imogen Heap / TC-Helicon harmonizer—**zero MIDI required**.
- **4-Chord Progression Stepper (`Prog` + `Prog Adv`):** 9 curated 4-chord progressions advancing on the bar (`2 Beats`, `1 Bar`, `2 Bars`, `4 Bars`) or **triggered automatically on every new vocal phrase** (`Phrase` mode).
- **6 Carrier Waveforms & 11 Chords:** Includes ripping **Hard-Sync** (`Sync`), metallic **2-Op FM** (`FM 2-Op`), and dark Cylon voicings (`Min9`, `Dim7`, `Phryg`).
- **8 Animated Cylon Robot Performance Macros (`MACROS` tab):** Non-destructive, bidirectional full-chain sculpting with persistent `"VOCB"` baseline state and tempo-synced stereo **Visor Pan** scanning.

### Signal Flow

```text
Stereo Input (L, R)
  │
  ├─► Mode 0 (L->R):     Modulator = L,            Carrier = R
  ├─► Mode 1 (R->L):     Modulator = R,            Carrier = L
  ├─► Mode 2 (Internal): Modulator = 0.5*(L + R),  Carrier = 4-Voice Synth (Saw/Pls/Super/Sync/FM)
  │                                                + Diatonic Pitch Tracker / 4-Chord Stepper
  └─► Mode 3 (Self):     Modulator = 0.5*(L + R),  Carrier = 0.5*(L + R)
        │                                                │
        ▼                                                ▼
  80 Hz Rumble HPF                               Carrier Exciter (Car Drive)
  Soft Noise Gate (Gate)                                 │
  Noise-Gated AGC (-9.1 dBFS target)                     ▼
        │                                        16-Band 4th-Order SVF Synthesis Bank
        ▼                                        (Formant + Tempo-Synced LFO)
  16-Band 4th-Order SVF Analysis Bank                    │
  Band-Scaled 2-Stage Envelopes                          │
  + Smooth 45 ms Freeze Crossfade                        │
        │                                                │
        ├─► Unvoiced Sibilance (4th-Order 6.5 kHz HPF)   │
        ├─► Plosive Detector (2.4 kHz BP transient)      │
        │                                                │
        └────► Band Matrix + Depth + Tilt ──► Multiply & Odd/Even + Stereo Visor Pan (Bands 0..2 mono)
                                                         │
                                              + Broadband Sub-Osc (outside filter bank, 240 Hz LPF)
                                                         │
                                                         ▼
                                              Makeup + Sibilance/Plosives ──► Pade Soft Clipper
                                                         │
                                                         ▼
                                              Cylon Ring Modulator
                                                         │
                                                         ▼
                                              Tempo-Synced Stutter Chopper
                                                         │
                                                         ▼
                                              VP-330 3-Phase Ensemble (180 Hz wet HPF) ──► Soft Ceiling
                                                         │
                                                         ▼
                                              Dry/Wet Mix ──► Master Volume
```

---

## 2. Installation & Requirements

### Standalone MPC (MPC X, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL)
1. Ensure **MPC OS 3.10.1 or later** (*Preferences → Info*).
2. Enable once: **Preferences → Enhancements (Beta)** → **Enable Enhancements** and **External Plugin Support**.
3. Copy `PhilippeBack - VST - Vocoder` into `VST2 Plugins/` at the root of an internal drive, SD card, or USB drive.
4. Restart the MPC to rescan plugins, then load from **External Plugins → PhilippeBack → Vocoder**.

### MPC Sample (Knob FX)
1. Ensure firmware **v1.4.0 or later**.
2. Open **MIDI Config → Dev Enhancements (Beta)** → enable **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
3. Copy `PhilippeBack - VST - Vocoder` into `VST2 Plugins/` on the microSD card in **SD Card Access** mode, eject safely, and exit SD Card Access mode.
4. Vocoder appears at the bottom of **FX Select** (Knob FX) and **Input FX**.

---

## 3. Quick-Start Workflows

### Workflow A — Polyphonic External Carrier (`L->R` or `R->L` Submix Split)
1. Put your **Vocal / Drums (Modulator)** on Track 1, pan **hard Left (`L50`)**, and route its **Output** to **Submix 1** *(do not use a Send while leaving Output on Out 1,2)*. Keep stereo reverbs/delays off the vocal track before the submix.
2. Put your **Synth / Instrument (Carrier)** on Track 2, pan **hard Right (`R50`)**, and route its **Output** to **Submix 1**.
3. Insert **Vocoder** on **Submix 1** with preset **`INIT Submix L->R`** (#0) (`Mode = L->R`, `Mix = 100%`).
   - *Tip:* For warm/dark external synths or EPs, raise **`Car Drive`** on `FX & MOD` (Col 4) to excite upper harmonics.

### Workflow B — Single-Track Zero-MIDI Singing (`Internal` Mode)
Drop **Vocoder** directly on a single vocal track and choose one of three playstyles:
- **Diatonic Imogen-Heap Harmonizer:** Load **`HARM Imogen Open Min`** (#38) or **`HARM Major Add9 Choir`** (#39) (`Pitch Trk = Diat Min` or `Diat Maj`, `Root` = song key). Every note you sing automatically generates in-key diatonic chords!
- **4-Chord Song Mode (Bar or Phrase):** Load **`SONG Cylon Dark Bar`** (#48) (`Prog Adv = 1 Bar`) or **`SONG Blade Run Phrase`** (#55) (`Prog Adv = Phrase`). In `Phrase` mode, pausing for ≥120 ms between sung lines automatically advances to the next chord—even with transport stopped!
- **Dirty Cyberpunk / Cylon Robot:** Switch `Wave` to **`Sync`** (sweep `Pulse W` for ripping Hard-Sync overtones) or **`FM 2-Op`** (sweep `Pulse W` for metallic FM bite) with `Chord = Phryg`, `Min9`, or `Dim7`.

### Workflow C — Instant Single-Track Spectral FX (`Self` Mode)
Drop **Vocoder** on any drum bus, sample chop, or synth track and set `Mode = Self` (try **`DRUM Self Shifter`** #80 or **`SFX Self Cylon Glitch`** #88). The track modulates itself after `Car Drive`—giving you instant formant shifting, spectral scrambling, smooth live `Freeze` sustains, `Ring Mod`, `Visor Pan`, and rhythmic `Stutter` without setting up a Submix.

---

## 4. Touch-Screen Tabs & Complete Parameter Reference (47 Parameters)

### Tab 1 — `MACROS` (8 Animated Cylon Robot Performance Macros)
Two hardware Q-Link rows of 4 (`Bank 1` = Top Row, `Bank 2` = Bottom Row), each rendered as a bespoke 22-frame animated Cylon robot control:
- **Non-Destructive & Persistent:** Returning any macro to `0%` restores your exact preset (persisted in `"VOCB"` inside MPC projects).
- **Bidirectional:** Editing any detail tab knob while a macro is raised algebraically updates the underlying baseline without fighting.
- **Double-tap** any robot tile to open the full-screen fine knob overlay.

| Bank | Macro | Robot Animation | Projected Targets |
|---|---|---|---|
| **Row 1 · Q1** | **`CYLON`** | Chrome Centurion helmet + sweeping red eye | `Ring Mod` (`+65%`, `85→115 Hz`), **`Visor Pan`** (`→75%` tempo-synced stereo eye scan), `Band W` (`×0.72`), `Car Drive` (`+40%`), `Formant` (`-2.5 st`). |
| **Row 1 · Q2** | **`VP CHORUS`** | 3-phase blooming vocal wave droid | VP-330 `Ensemble` (`Soft → Lush → Deep`), `Ens Mix` (`→80%`), `Width` (`→100%`), `Release` (`+120 ms`). |
| **Row 1 · Q3** | **`CLARITY`** | Optical vocal iris + rising formant bars | `Depth` (`+65%`), `Tilt` (`+5 dB`), `Attack` (`→1.5 ms`), `Car Drive` (`+50%`), `Sibilance` (`+20%`). |
| **Row 1 · Q4** | **`MONSTER`** | Armored mech jaw + furnace mouth | `Formant` (`-9.5 st`), Broadband `Sub` (`+60%`), `Car Drive` (`+45%`), `Tilt` (`-4 dB`). |
| **Row 2 · Q1** | **`ANGEL`** | Silver cyber-seraph unfolding wings & halo | `Formant` (`+7.5 st`), `Width` (`→100%`), `Release` (`+180 ms`), `Tilt` (`+4 dB`), `Ensemble` (`Lush`). |
| **Row 2 · Q2** | **`WOBBLE`** | Tilted chrome gyro rings + crimson LFO wave | `LFO Rate` (`1/8` → `1/16`), `LFO Form` (`+6.0 st`), `LFO Vib` (`+35 ct`), `Band W` (`×0.80`). |
| **Row 2 · Q3** | **`ALIEN`** | 3-eyed dark-chrome xenomorph + orbiting nodes | `Matrix` (`Odd/Even` → `Reverse` → `Scramble`), `Band W` (`×0.45`), `Ring Mod` (`+40%`), `Makeup` (`+3 dB`). |
| **Row 2 · Q4** | **`STUTTER`** | Crimson laser-shutter bars subdividing | `Chop Mix` (`0→100%`), `Chop Rate` (`1/8 → 1/16 → 1/32`), `Attack`/`Release`, `Depth` (`+80%`). |

---

### Tab 2 — `VOCODER` (Core Engine, Envelopes & Routing)

| Col | Control | Range / Options | Description |
|---|---|---|---|
| **1** | `Makeup` | `0.0 .. +18.0 dB` | Band-sum makeup gain before soft clipping (default `+6.0 dB`). |
| **1** | `Mix` | `0 .. 100 %` | Dry / Wet balance (`100%` = pure vocoded output). |
| **1** | `Volume` | `-inf .. +6.0 dB` | Master output level (Parameter 0). |
| **1** | `Mode` | `L->R`, `R->L`, `Internal`, `Self` | Input routing matrix (`Self` feeds track audio to both modulator & carrier). |
| **2** | `Formant` | `-12.0 .. +12.0 st` | Synthesis bank formant shift (`-` = giant, `+` = chipmunk/choir). |
| **2** | `Band W` | `0.25 .. 2.50 x` | Filter bandwidth / Q multiplier (`<1` = sharp/metallic, `>1` = warm analog). |
| **2** | `Width` | `0 .. 100 %` | Odd/even stereo band panning; bands `0..2` (`< 250 Hz`) stay mono. |
| **2** | `Freeze` | `Off` / `On` | Smooth **45 ms crossfaded** spectral envelope freeze (playable live as a rhythmic sustain!). |
| **3** | `Attack` | `0.5 .. 100.0 ms` | Envelope attack time (automatically band-scaled on low bands to prevent AM buzz). |
| **3** | `Release` | `5 .. 1000 ms` | Envelope release tail (band-scaled floor on 100–300 Hz keeps bass tight & punchy). |
| **3** | `Sibilance` | `0 .. 100 %` | Unvoiced sibilant (`s, t, f, ch`) + **plosive (`p, b, k`)** transient clarity. |
| **3** | `Sib Mode` | `Noise`, `Dry HP` | `Noise`: high-passed air noise (zero dry vocal bleed). `Dry HP`: unvoiced-gated 24 dB/oct 6.5 kHz HPF. |

---

### Tab 3 — `CARRIER` (4-Voice Synth, Diatonic Pitch Tracker & 4-Chord Stepper)

| Col | Control | Range / Options | Description |
|---|---|---|---|
| **1** | `Root` | `C1 .. C6` | Carrier root note & scale key tonic for `Pitch Trk` and `Prog`. |
| **1** | `Chord` | `Unison`, `Octave`, `5th`, `Minor`, `Major`, `Min7`, `Maj7`, `Sus4`, `Min9`, `Dim7`, `Phryg` | 2- to 4-voice chord voicing (adapts diatonically when `Pitch Trk` is `Diat Min`/`Diat Maj`). |
| **1** | `Fine` | `-50 .. +50 ct` | Carrier fine tuning. |
| **1** | `Detune` | `0 .. 100 %` | Voice detune spread (also shimmers `FM 2-Op` modulator ratios). |
| **2** | `Wave` | `Saw`, `Pulse`, `Saw+Pls`, `Super`, `Sync`, `FM 2-Op` | PolyBLEP waves + ripping **Hard-Sync** & metallic **2-Op FM**. |
| **2** | `Pulse W` | `10 .. 90 %` | Pulse width (`Pulse`/`Saw+Pls`), slave ratio `1.7x..7.5x` (`Sync`), or FM index `0.3..6.6` (`FM 2-Op`). |
| **2** | `Sub` | `0 .. 100 %` | **Broadband `-1 oct` Sub-Oscillator** (240 Hz LPF, injected *outside* the 16-band filter bank for phase-pure mono low end). |
| **2** | `Noise` | `0 .. 100 %` | Internal white-noise breath carrier mix. |
| **3** | `Pitch Trk` | `Off`, `Free`, `Chromatic`, `Minor`, `Major`, `Diat Min`, `Diat Maj` | Live monophonic vocal pitch tracker (`Diat Min`/`Diat Maj` harmonize scale-aware chords automatically!). |
| **3** | `Glide` | `0 .. 250 ms` | Pitch tracker portamento smoothing. |
| **3** | `Prog` | `Off`, `Cylon Dark`, `Daft Funk`, `Cyber Phryg`, `Pop Anthem`, `Neo Soul`, `Synthwave`, `Imogen Lift`, `Blade Runner`, `Trance Rise` | 4-chord progression stepper (relative to `Root`; see progression table below). |
| **3** | `Prog Adv` | `1 Bar`, `2 Bars`, `4 Bars`, `Phrase`, `2 Beats` | How `Prog` advances (`Phrase` triggers automatically on each new vocal phrase after ≥120 ms silence). |

#### Diatonic Harmonizer Voicing Reference (`Pitch Trk = Diat Min` or `Diat Maj`)
When `Prog = Off` and `Pitch Trk` is set to `Diat Min` or `Diat Maj`, every note you sing is quantized to the `Root` scale and harmonized strictly in-key:

| `Chord` Setting | Scale-Step Voicing | Musical Result |
|---|---|---|
| `Unison` / `Octave` / `5th` | `1`, `1+8`, `1+5` | In-key octave or diatonic 5th |
| `Minor` | `1, 3, 5` (diatonic triad) | Minor: `i, ii°, III, iv, v, VI, VII` · Major: `I, ii, iii, IV, V, vi, vii°` |
| `Major` | `1, 5, 10` (open spread triad) | Wide Imogen Heap / choir spread harmony |
| `Min7` | `1, 3, 5, 7` (diatonic 7th) | `i7, iiø7, IIImaj7, iv7, v7, VImaj7, VII7` |
| `Maj7` | `1, 3, 5, 9` (diatonic add9) | Shimmering add9 vocal pads |
| `Sus4` / `Min9` / `Phryg` | `1-4-5` / `1-3-7-9` / `1-2-5` | Diatonic sus4, lush 9th, or tense 2nd+5th cluster |
| `Dim7` | Fixed `0, 3, 6, 9` st | Chromatic diminished passing tension |

#### 4-Chord Progression Reference (`Prog` 1–9, relative to `Root`)

| # | Name | Step 1 | Step 2 | Step 3 | Step 4 | Vibe |
|---:|---|---|---|---|---|---|
| 1 | `Cylon Dark` | `i` | `VI` | `III` | `VII` | Iconic sci-fi minor anthem |
| 2 | `Daft Funk` | `i7` | `iv7` | `VII7` | `IIImaj7` | French-house / electro bounce |
| 3 | `Cyber Phryg` | `i (Phryg)` | `bII` | `bVII` | `i (Phryg)` | Menacing Battlestar Cylon tension |
| 4 | `Pop Anthem` | `I` | `V` | `vi` | `IV` | Classic major chorus |
| 5 | `Neo Soul` | `ii7` | `V sus4` | `Imaj7` | `vi7` | Warm R&B / boom-bap chords |
| 6 | `Synthwave` | `i` | `VII` | `VI` | `V` | 80s Andalusian descent |
| 7 | `Imogen Lift` | `I` | `iii` | `IV` | `V` | Soaring modern vocal harmony |
| 8 | `Blade Runner` | `i9` | `VImaj7` | `iv9` | `vii°7` | Vangelis noir synth cinematic |
| 9 | `Trance Rise` | `vi` | `IV` | `I` | `V` | Euphoric festival progression |

---

### Tab 4 — `FX & MOD` (Spectral Sculpting, LFO, Ensemble, Ring Mod, Stutter & Visor)

| Col | Control | Range / Options | Description |
|---|---|---|---|
| **1** | `Depth` | `0 .. 200 %` | `<100%` blends toward flat carrier; `>100%` expands formant peaks & deepens valleys. |
| **1** | `Tilt` | `-12.0 .. +12.0 dB` | Log-linear spectral brightness tilt pivoted around ~866 Hz. |
| **1** | `Gate` | `-72 .. -12 dB` | Soft-knee modulator noise gate threshold (also sets `Phrase` silence threshold). |
| **1** | `Matrix` | `Normal`, `Reverse`, `Odd/Even`, `Scramble` | EMS 2000–style 16-band analysis-to-synthesis routing matrix. |
| **2** | `LFO Rate` | `Off`, `1/16`, `1/8`, `1/4`, `1/2`, `1 Bar`, `2 Bars` | Tempo-synced LFO locked to MPC transport BPM. |
| **2** | `LFO Form` | `-12.0 .. +12.0 st` | Tempo-synced LFO depth to synthesis `Formant`. |
| **2** | `Ensemble` | `Off`, `Soft`, `Lush`, `Deep` | Roland VP-330 3-phase BBD stereo chorus with **180 Hz wet-return HPF** (keeps sub-bass tight & mono). |
| **2** | `Ens Mix` | `0 .. 100 %` | Wet/dry blend for VP-330 Ensemble Chorus. |
| **3** | `Ring Mod` | `0 .. 100 %` | Classic 1978 Cylon metallic ring modulator wet mix. |
| **3** | `Ring Hz` | `20 .. 600 Hz` | Ring modulator carrier frequency (`80–130 Hz` = Centurion growl; `180–300 Hz` = metallic bells). |
| **3** | `Chop Mix` | `0 .. 100 %` | Tempo-synced rhythmic stutter/chopper gate depth (pre-Ensemble so chorus tails ring across chops). |
| **3** | `Chop Rate` | `1/4`, `1/8`, `1/16`, `1/8T`, `1/32` | Rhythmic stutter division locked to MPC transport. |
| **4** | `Car Drive` | `0 .. 100 %` | Asymmetric harmonic exciter on carrier (`L->R`, `R->L`, `Internal`, or `Self`) before synthesis bank. |
| **4** | `Visor Pan` | `0 .. 100 %` | Tempo-synced 2-bar Cylon stereo left↔right visor scan on bands `3..15` (bands `0..2` stay mono). |
| **4** | `LFO Vib` | `0 .. 100 ct` | Tempo-synced LFO vibrato depth on internal carrier pitch. |

---

## 5. MPC Sample (Knob FX) Mapping

- **Normal Knobs:** `Formant` (4) | `Root` (12) | `Mix` (2)
- **SHIFT Knobs:** `Chord` (13) | **`Cylon` (34)** | `Mode` (1)

Hold **SHIFT** and sweep **Knob 2 (`Cylon`)** for instant one-knob Centurion metallic ring-mod + stereo visor pan + formant transformation directly on the MPC Sample!

---

## 6. Factory Preset Bank (100 RMS-Calibrated Programs, 10 Categories)

All 100 presets use **3–5 letter uppercase category prefixes** and are closed-loop **RMS-calibrated to `-19.5 dBFS`** (99/100 within `±1.0 dB`, `Volume <= 0.0 dB`, peaks `< -0.75 dBFS`) so switching presets live never causes volume spikes.

| Prefix | # | Presets |
|---|---:|---|
| **`INIT`** | 0–3 | `INIT Submix L->R`, `INIT Submix R->L`, `INIT Internal Saw`, `INIT Self Mode` |
| **`VOCAL`** | 4–15 | `VOCAL Crisp Pop L->R`, `VOCAL VP-330 Warm`, `VOCAL Daft Funk`, `VOCAL Ethereal Choir`, `VOCAL Parallel Glue`, `VOCAL Chipmunk Pop`, `VOCAL Talkbox Bite`, `VOCAL Velvet Lounge`, `VOCAL Radio Host`, `VOCAL Deep Baritone`, `VOCAL Crisp R->L`, `VOCAL VP-330 R->L` |
| **`CYLON`** | 16–25 | `CYLON Centurion L->R`, `CYLON Commander Int`, `CYLON By Your Cmd`, `CYLON Red Visor Scan`, `CYLON Basestar Choir`, `CYLON Raider Drone`, `CYLON Chrome Intercom`, `CYLON Imperious Ldr`, `CYLON Self Armor`, `CYLON Stutter Bot` |
| **`CHORD`** | 26–37 | `CHORD Classic Robot`, `CHORD Lush Min7 Pad`, `CHORD A2 Dark Min7`, `CHORD F2 Warm Maj7`, `CHORD G3 Bright Maj`, `CHORD C4 Angel Choir`, `CHORD C3 Electro Saw`, `CHORD Blade Min9`, `CHORD D3 Sus4 Float`, `CHORD Dim7 Suspense`, `CHORD Phryg Citadel`, `CHORD Whisper Ghost` |
| **`HARM`** | 38–47 | `HARM Imogen Open Min`, `HARM Major Add9 Choir`, `HARM Sing-Along Min`, `HARM Gospel Maj Triad`, `HARM Noir Min7 Trk`, `HARM Lush 9th Voice`, `HARM Auto-Tune Bot`, `HARM Free Glide Lead`, `HARM Power 5th Rock`, `HARM Cluster Tension` |
| **`SONG`** | 48–59 | `SONG Cylon Dark Bar`, `SONG Daft Funk Bar`, `SONG Cyber Phryg Bar`, `SONG Pop Anthem Bar`, `SONG Neo Soul 2-Bar`, `SONG Synthwave Bar`, `SONG Imogen Lift Bar`, `SONG Blade Run Phrase`, `SONG Cylon Phrase`, `SONG Pop Phrase Choir`, `SONG Trance Rise Bar`, `SONG Daft Fast 2-Beat` |
| **`DIRTY`** | 60–69 | `DIRTY Daft Hard-Sync`, `DIRTY Cyberpunk FM`, `DIRTY Sync Screamer`, `DIRTY FM Clang Choir`, `DIRTY Acid Pulse 18`, `DIRTY Industrial Saw`, `DIRTY Sync Wobble`, `DIRTY FM Sub Shred`, `DIRTY Overdrive L->R`, `DIRTY Self Fuzz Box` |
| **`BASS`** | 70–77 | `BASS Monster Sub`, `BASS G2 Sub Growl`, `BASS Cyber Demon`, `BASS Reese Vocoder`, `BASS FM Sub Talk`, `BASS Phryg Sub Drone`, `BASS Tracked Oct Sub`, `BASS Self Sub Drop` |
| **`DRUM`** | 78–87 | `DRUM Tight Talk L->R`, `DRUM Perc Chop L->R`, `DRUM Self Shifter`, `DRUM Self Heavy Pit`, `DRUM Resonator D Min`, `DRUM FM Break Metal`, `DRUM Chord Stepper`, `DRUM Sync Breakbeat`, `DRUM Self Industrial`, `DRUM Stutter Groove` |
| **`SFX`** | 88–99 | `SFX Self Cylon Glitch`, `SFX Alien Scramble`, `SFX Metallic Bell`, `SFX Synced Wobble`, `SFX Glassy L->R`, `SFX Reverse Spectrum`, `SFX Self Formant LFO`, `SFX 1/32 Laser Chop`, `SFX Triplet Stutter`, `SFX Dalek Transmit`, `SFX Haunted Wind`, `SFX Self Scramble` |

---

## 7. Technical Specifications (DSP Architecture)

### 7.1 16-Band Filter Bank Topology
- **Filter Type:** Cascaded 4th-order Cytomic TPT State-Variable Filters (24 dB/oct slopes; Structure-of-Arrays 16-byte aligned, `< 2 KB` L1d working set).
  - Band `0`: 4th-order Linkwitz-Riley Low-Pass (`LP4`, `d = √2`).
  - Bands `1..14`: 4th-order Band-Pass (`BP4`, 0 dB peak normalized `y = d·v1`).
  - Band `15`: 4th-order Linkwitz-Riley High-Pass (`HP4`, `d = √2`).
- **Spacing Law:** Geometric logarithmic spacing across **`100.0 Hz .. 7500.0 Hz`**, ratio $r = (7500 / 100)^{1/15} \approx 1.3335214$ (~`0.415` octaves / `~5.0` semitones per band).
- **Base Bandwidth & Crossovers:** Fractional bandwidth $d_{\text{base}} = \sqrt{r} - 1/\sqrt{r} \approx 0.28878$ ($Q_{\text{base}} \approx 3.463$), yielding `-6.0 dB` adjacent crossovers summed with alternating `(-1)^k` polarity for flat magnitude reconstruction.

| Band | Type | Center Freq (Hz) | Min Attack Floor (ms) | Min Release Floor (ms) | Post-Smooth (ms) | Stereo Anchor |
|---:|---|---:|---:|---:|---:|---|
| 0 | LP4 | `100.0` | `8.0` | `28.0` | `12.0` | Mono (`0%`) |
| 1 | BP4 | `133.4` | `6.0` | `21.0` | `9.0` | Mono (`0%`) |
| 2 | BP4 | `177.8` | `4.5` | `15.7` | `6.7` | Mono (`0%`) |
| 3 | BP4 | `237.1` | `3.4` | `11.8` | `5.1` | Odd/Even + Visor |
| 4 | BP4 | `316.2` | `2.5` | `8.9` | `3.8` | Odd/Even + Visor |
| 5 | BP4 | `421.7` | `1.9` | `6.6` | `2.8` | Odd/Even + Visor |
| 6 | BP4 | `562.3` | `1.4` | `5.0` | `2.1` | Odd/Even + Visor |
| 7 | BP4 | `749.9` | `1.1` | `3.7` | `1.6` | Odd/Even + Visor |
| 8 | BP4 | `1000.0` | `0.8` | `2.8` | `1.5` | Odd/Even + Visor |
| 9 | BP4 | `1333.5` | `0.6` | `2.1` | `1.5` | Odd/Even + Visor |
| 10 | BP4 | `1778.3` | `0.5` | `1.6` | `1.5` | Odd/Even + Visor |
| 11 | BP4 | `2371.4` | `0.5` | `1.2` | `1.5` | Odd/Even + Visor |
| 12 | BP4 | `3162.3` | `0.5` | `0.9` | `1.5` | Odd/Even + Visor |
| 13 | BP4 | `4217.0` | `0.5` | `0.7` | `1.5` | Odd/Even + Visor |
| 14 | BP4 | `5623.4` | `0.5` | `0.5` | `1.5` | Odd/Even + Visor |
| 15 | HP4 | `7500.0` | `0.5` | `0.4` | `1.5` | Odd/Even + Visor |

### 7.2 Modulator Conditioning, AGC & Transient Extraction
- **Rumble HPF:** 1-pole high-pass at `80 Hz`.
- **Noise-Gated Auto-Leveler (AGC):**
  - Target nominal rectified level: **`0.35`** (**`-9.1 dBFS`**).
  - Time constants: `15 ms` attack / `180 ms` release.
  - Gain clamp: `0.5×` (`-6.0 dB`) to `6.0×` (`+15.6 dB`).
  - Silence gate ramp: `0%` AGC boost below `0.003` (**`-50.5 dBFS`**), full AGC above `0.015` (**`-36.5 dBFS`**), ensuring room noise is never boosted during pauses.
- **Formant Pre-Emphasis:** `-3.1 dB` below `150 Hz` (`0.70×`), rising `f^0.45` (`~+2.7 dB/oct`) from `350 Hz` up to `+8.3 dB` (`2.6×`) across the vocal intelligibility formant band.
- **Sibilance & Plosive Detectors (Pre-AGC):**
  - Sibilance: 4th-order `6.5 kHz` HPF + voiced-to-unvoiced ratio gate (`1.5×` bands 1–6 energy) + `0.012` noise floor + `5 ms` gate smoother → `7.2 kHz` high-passed air noise (or gated `24 dB/oct` Dry HP).
  - Plosives: 2nd-order `2.4 kHz` BP (`Q = 1.1`) fast (`1/9 ms`) vs. slow (`14/50 ms`) transient excess (`fast - 1.75·slow - 0.014`) gating matching `2.4 kHz` bandpass noise.
- **Broadband Sub-Oscillator:** `-1 oct` square wave filtered through a 2nd-order `240 Hz` SVF LPF, amplitude-modulated directly by the broadband modulator envelope (with 45 ms `Freeze` crossfade), bypassing the 16-band synthesis bank.
- **VP-330 Ensemble Chorus:** 3-phase (`0°`, `120°`, `240°`) dual-rate (`0.62 Hz` slow + `5.75 Hz` fast) modulated BBD delay (`7.5–12.0 ms` base) with a **`180 Hz` 1-pole HPF** on the wet return.
- **Post-FX Ceiling & Performance:** Transparent linear-below-`0.85` rational soft ceiling after `Ensemble`; `0.60%` desktop CPU (~`5–7%` of one ARMv7 core on MPC Live II / One at 128 frames / 44.1 kHz); zero heap allocations, locks, or per-sample transcendentals in `process()`.
