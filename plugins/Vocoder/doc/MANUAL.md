# Vocoder — User Manual (v1.2.0)

**Manufacturer:** PhilippeBack  
**Format:** VST2 Effect (`PhilippeBack - VST - Vocoder`, UID `Voc1`)  
**Platforms:** Akai MPC Standalone (MPC OS 3.10.1+, 32-bit & 64-bit ARM) & MPC Sample Knob FX (Firmware 1.4.0+)

---

## 1. Overview

**Vocoder** is a Cylon-themed **16-band, 4th-order Cytomic TPT SVF Channel Vocoder** designed specifically for Akai MPC standalone hardware. It combines classic analog vocoder clarity with an internal 4-voice chord synthesizer, live monophonic vocal pitch tracking (no MIDI required), a Roland VP-330–inspired 3-phase BBD stereo ensemble chorus, a 1978 Cylon metallic ring modulator, an EMS-style band routing matrix, a tempo-synced rhythmic stutter chopper, and **8 animated Cylon robot Performance Macros**.

### Signal Flow

```text
Stereo Input (L, R)
  │
  ├─► Mode 0 (L->R):     Modulator = L,            Carrier = R
  ├─► Mode 1 (R->L):     Modulator = R,            Carrier = L
  └─► Mode 2 (Internal): Modulator = 0.5*(L + R),  Carrier = 4-Voice Chord Synth (+ Pitch Track)
        │                                                │
        ▼                                                ▼
  80 Hz Rumble HPF                               Carrier Exciter (Car Drive)
  Soft Noise Gate (Gate)                                 │
  Noise-Gated Auto-Leveler (AGC)                         ▼
        │                                        16-Band 4th-Order SVF Synthesis Bank
        ▼                                        (Formant + Tempo-Synced LFO)
  16-Band 4th-Order SVF Analysis Bank                    │
  2-Stage Envelopes (Attack / Release / Freeze)          │
        │                                                │
        ├─► Unvoiced Sibilance (4th-Order 6.5 kHz HPF)   │
        │                                                │
        └────────► Band Matrix + Depth + Tilt ──► Multiply & Odd/Even Stereo Pan
                                                         │
                                                         ▼
                                                 Makeup + Sibilance ──► Pade Soft Clipper
                                                         │
                                                         ▼
                                                 Cylon Ring Modulator
                                                         │
                                                         ▼
                                                 Tempo-Synced Stutter Chopper
                                                         │
                                                         ▼
                                                 VP-330 3-Phase BBD Ensemble Chorus
                                                         │
                                                         ▼
                                                 Dry/Wet Mix ──► Master Volume
```

---

## 2. Installation & Requirements

### Standalone MPC (MPC X, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL)
1. Ensure your MPC runs **MPC OS 3.10.1 or later** (*Preferences → Info*).
2. Enable third-party plugins once: **Preferences → Enhancements (Beta)** → turn on **Enable Enhancements** and **External Plugin Support**.
3. Copy the folder `PhilippeBack - VST - Vocoder` into a folder named exactly `VST2 Plugins` at the root of an internal drive, SD card, or USB drive.
4. Restart the MPC so it rescans plugins.
5. Open any Track or Submix insert slot → **External Plugins → PhilippeBack → Vocoder**.

### MPC Sample (Knob FX)
1. Ensure firmware **v1.4.0 or later**.
2. Open **MIDI Config → Dev Enhancements (Beta)** and enable **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
3. Enter **SD Card Access** mode, copy `PhilippeBack - VST - Vocoder` into `VST2 Plugins/` on the microSD card, eject safely, and exit SD Card Access mode.
4. Vocoder appears at the bottom of the **FX Select** (Knob FX) and **Input FX** lists.

---

## 3. Quick-Start Workflows

### Workflow A — Polyphonic External Carrier (`L->R` or `R->L` Submix Split)
Because MPC effect slots do not receive MIDI or a dedicated sidechain bus, Vocoder uses a dual-mono stereo submix split so you can vocode with **any** MPC plugin synth (Jura, Hype, Fabric, Mini D, Keygroup, or sample):

1. Put your **Vocal / Drums (Modulator)** on Track 1, pan it **hard Left (`L50`)**, and set its **Output** to **Submix 1** *(do NOT use a Send while leaving Output on Out 1,2, or you will hear the dry vocal)*.
2. Remove stereo reverbs/delays on the vocal track itself (anything bleeding into the Right channel will vocode with itself).
3. Put your **Synth / Instrument (Carrier)** on Track 2, pan it **hard Right (`R50`)**, and set its **Output** to **Submix 1**.
4. Insert **Vocoder** on **Submix 1** and select preset **`Init Submix L->R`** (Mode = `L->R`, Mix = `100%`).
5. Play chords on Track 2 while singing or playing vocals on Track 1.
   - *Tip:* Bright, harmonically rich carriers (sawtooth leads, strings, organs, brass) articulate words most clearly. For dark pads or electric pianos, turn up **`Car Drive`** on the `CARRIER` tab!

### Workflow B — Single-Track Internal Carrier (`Internal` Mode)
Drop **Vocoder** directly on any vocal, drum, or sample track:
1. Select **`Classic Robot (Int)`** or switch `Mode` to **`Internal`**.
2. Set **`Root`** and **`Chord`** on the `CARRIER` tab (or automate them in your sequence).
3. **Want to sing melodies without MIDI?** Set **`Pitch Trk`** on the `CARRIER` tab to `Minor`, `Major`, `Chromatic`, or `Free` (try preset **`Int: Sing-Along Min`** or **`Int: Auto-Tune Bot`**). Vocoder tracks your voice's pitch in real time and drives the internal synth & chord harmonizer automatically!

---

## 4. Touch-Screen Tabs & Parameter Reference (44 Parameters)

### Tab 1 — `MACROS` (8 Animated Cylon Performance Macros)
The lead **`MACROS`** tab gives you instant full-chain sculpting across **2 hardware Q-Link banks of 4** (`Bank 1` = Top Row, `Bank 2` = Bottom Row), each represented by a bespoke 22-frame animated Cylon robot control:

- **Non-Destructive & Reversible:** Sweeping any macro to `100%` and back to `0%` restores your exact original preset (backed by a persistent `"VOCB"` baseline state saved inside your MPC project).
- **Live & Bidirectional:** Moving a macro updates the real parameters on the detail tabs live. Tweaking a detail knob while a macro is raised updates the underlying baseline cleanly without snapping or fighting.
- **Double-tap** any robot tile to open the full-screen fine-editing knob overlay.

| Bank | Macro | Robot Animation | What It Sculpts |
|---|---|---|---|
| **Row 1 · Q1** | **`CYLON`** | Chrome Centurion helmet with sweeping red visor eye | Engages metallic `Ring Mod` (`0→65%`, `85→115 Hz`), tightens `Band W`, adds `Car Drive` (`+40%`), drops `Formant` (`-2.5 st`). |
| **Row 1 · Q2** | **`VP CHORUS`** | 3-phase blooming vocal wave droid | Engages Roland VP-330 `Ensemble` (`Soft → Lush → Deep`), raises `Ens Mix` (`→80%`), widens `Width` (`→100%`), softens `Release` (`+120 ms`). |
| **Row 1 · Q3** | **`CLARITY`** | Optical vocal iris opening over formant bars | Boosts `Depth` (`+65%`), brightens `Tilt` (`+5 dB`), tightens `Attack` (`→1.5 ms`), adds `Car Drive` (`+50%`) and `Sibilance` (`+20%`). |
| **Row 1 · Q4** | **`MONSTER`** | Heavy mech jaw opening with furnace mouth | Drops `Formant` (`-9.5 st`), boosts `-1 oct Sub` (`+60%`), pushes `Car Drive` (`+45%`), darkens `Tilt` (`-4 dB`). |
| **Row 2 · Q1** | **`ANGEL`** | Cyber-seraph unfolding mechanical wings & halo | Lifts `Formant` (`+7.5 st`), widens `Width` (`→100%`), lengthens `Release` (`+180 ms`), brightens `Tilt` (`+4 dB`), engages `Ensemble`. |
| **Row 2 · Q2** | **`WOBBLE`** | Tilted chrome gyro rings + crimson LFO wave | Enables tempo-synced `LFO Rate` (`1/8` → `1/16`), sweeps `LFO Form` (`+6.0 st`) & `LFO Vib` (`+35 ct`), narrows `Band W`. |
| **Row 2 · Q3** | **`ALIEN`** | 3-eyed dark-chrome xenomorph + scrambling nodes | Steps `Matrix` (`Odd/Even` → `Reverse` → `Scramble`), narrows `Band W` (`×0.45`), adds `Ring Mod` (`+40%`) & `Makeup` (`+3 dB`). |
| **Row 2 · Q4** | **`STUTTER`** | Crimson laser-shutter bars subdividing faster | Sweeps tempo-synced `Chop Mix` (`0→100%`), steps `Chop Rate` (`1/8 → 1/16 → 1/32`), tightens `Attack`/`Release`, boosts `Depth`. |

---

### Tab 2 — `VOCODER` (Core Filter Bank, Envelopes & Routing)

| Column | Control | Range / Options | Description |
|---|---|---|---|
| **Col 1** | `Makeup` | `0.0 .. +18.0 dB` | Band-sum makeup gain before soft clipping (default `+6.0 dB`). |
| **Col 1** | `Mix` | `0 .. 100 %` | Dry modulator / Wet vocoded balance (`100%` = pure vocoder, zero dry vocal). |
| **Col 1** | `Volume` | `-inf .. +6.0 dB` | Master output level (Parameter 0). |
| **Col 1** | `Mode` | `L->R`, `R->L`, `Internal` | Input routing matrix. |
| **Col 2** | `Formant` | `-12.0 .. +12.0 st` | Shifts synthesis-bank frequencies (`-` = giant/baritone, `+` = chipmunk/choir). |
| **Col 2** | `Band W` | `0.25 .. 2.50 x` | Filter Q / bandwidth multiplier (lower = sharper metallic resonance; higher = smooth analog blend). |
| **Col 2** | `Width` | `0 .. 100 %` | Odd/even stereo band panning; bottom 3 bands (`< 250 Hz`) stay mono for flat mono collapse. |
| **Col 2** | `Freeze` | `Off` / `On` | Latches all 16 vocal formant envelopes indefinitely—turn any vowel into a frozen synth filter! |
| **Col 3** | `Attack` | `0.5 .. 100.0 ms` | Envelope follower attack time (fast for drums/pop, slow for lush pads). |
| **Col 3** | `Release` | `5 .. 1000 ms` | Envelope follower release tail. |
| **Col 3** | `Sibilance` | `0 .. 100 %` | Unvoiced consonant clarity (`s`, `t`, `f`, `ch`) injected independently of `Makeup`. |
| **Col 3** | `Sib Mode` | `Noise`, `Dry HP` | `Noise`: high-passed air noise gated by unvoiced detector (zero raw vocal bleed). `Dry HP`: unvoiced-gated 24 dB/oct 6.5 kHz high-pass consonant air. |

---

### Tab 3 — `CARRIER` (Internal 4-Voice Synth, Pitch Tracking & Exciter)

| Column | Control | Range / Options | Description |
|---|---|---|---|
| **Col 1** | `Root` | `C1 .. C6` | Internal carrier root note (also sets the key center when `Pitch Trk` is `Minor` or `Major`). |
| **Col 1** | `Chord` | `Unison`, `Octave`, `5th`, `Minor`, `Major`, `Min7`, `Maj7`, `Sus4` | Internal 2- to 4-voice chord voicing. |
| **Col 1** | `Fine` | `-50 .. +50 ct` | Fine tuning offset for the internal carrier. |
| **Col 1** | `Detune` | `0 .. 100 %` | Stereo/voice detune spread across chord voices. |
| **Col 2** | `Wave` | `Saw`, `Pulse`, `Saw+Pls`, `Super` | PolyBLEP anti-aliased oscillator waveform (`Super` = dual detuned saws per voice). |
| **Col 2** | `Pulse W` | `10 .. 90 %` | Pulse width for `Pulse` and `Saw+Pls` waves. |
| **Col 2** | `Sub` | `0 .. 100 %` | `-1 octave` square sub-oscillator level. |
| **Col 2** | `Noise` | `0 .. 100 %` | Internal white-noise breath/whisper carrier mix. |
| **Col 3** | `Pitch Trk` | `Off`, `Free`, `Chromatic`, `Minor`, `Major` | Live monophonic vocal pitch tracker for `Internal` mode (quantizes to `Root` scale when set to `Minor`/`Major`). |
| **Col 3** | `Glide` | `0 .. 250 ms` | Portamento smoothing time for `Pitch Trk`. |
| **Col 3** | `Car Drive` | `0 .. 100 %` | Asymmetric harmonic exciter applied to the carrier (external or internal) before the synthesis bank. |
| **Col 3** | `LFO Vib` | `0 .. 100 ct` | Tempo-synced LFO vibrato depth on the internal carrier pitch. |

---

### Tab 4 — `FX & MOD` (Sculpting, Matrix, LFO, Ensemble, Ring Mod & Stutter)

| Column | Control | Range / Options | Description |
|---|---|---|---|
| **Col 1** | `Depth` | `0 .. 200 %` | `<100%` blends toward flat carrier; `>100%` expands formant peaks & deepens valleys for hyper-clear articulation. |
| **Col 1** | `Tilt` | `-12.0 .. +12.0 dB` | Spectral brightness tilt across the 16 bands (negative = warm/vintage, positive = crisp/bright). |
| **Col 1** | `Gate` | `-72 .. -12 dB` | Soft-knee modulator noise gate threshold to silence room hiss between phrases. |
| **Col 1** | `Matrix` | `Normal`, `Reverse`, `Odd/Even`, `Scramble` | EMS 2000–style analysis-to-synthesis band routing matrix. |
| **Col 2** | `LFO Rate` | `Off`, `1/16`, `1/8`, `1/4`, `1/2`, `1 Bar`, `2 Bars` | Tempo-synced LFO rate locked to MPC transport BPM. |
| **Col 2** | `LFO Form` | `-12.0 .. +12.0 st` | Tempo-synced LFO modulation depth to synthesis `Formant`. |
| **Col 2** | `Ensemble` | `Off`, `Soft`, `Lush`, `Deep` | Roland VP-330 3-phase dual-rate BBD stereo ensemble chorus. |
| **Col 2** | `Ens Mix` | `0 .. 100 %` | Wet/dry blend for the VP-330 Ensemble Chorus. |
| **Col 3** | `Ring Mod` | `0 .. 100 %` | Classic 1978 Cylon metallic ring modulator wet mix. |
| **Col 3** | `Ring Hz` | `20 .. 600 Hz` | Cylon ring modulator carrier frequency (`80–130 Hz` = classic Centurion growl; `180–300 Hz` = glassy metallic bells). |
| **Col 3** | `Chop Mix` | `0 .. 100 %` | Tempo-synced rhythmic stutter/chopper gate depth (placed before Ensemble so chorus tails smear across chops). |
| **Col 3** | `Chop Rate` | `1/4`, `1/8`, `1/16`, `1/8T`, `1/32` | Rhythmic stutter chopper division locked to MPC transport. |

---

## 5. MPC Sample (Knob FX) Mapping

On **MPC Sample**, Vocoder runs as a 6-knob Knob FX effect:
- **Normal Knobs:** `Formant` | `Root` | `Mix`
- **SHIFT Knobs:** `Chord` | `Release` | `Mode`

Hold **SHIFT** and turn **Knob 3 (`Mode`)** to `Internal` for instant single-track vocoding on any sample or live input.

---

## 6. Factory Preset Bank (32 Programs)

| # | Preset | Mode | Character / Use Case |
|---:|---|---|---|
| 0 | `Init Submix L->R` | `L->R` | Clean, balanced submix starting point |
| 1 | `Classic Robot (Int)` | `Internal` | Tight C3 sawtooth robot |
| 2 | `Lush Minor Pad` | `Internal` | Wide C3 Min7 super-saw + VP-330 Ensemble |
| 3 | `Tight Drum Talk` | `L->R` | Snappy `1 ms / 25 ms` percussive vocal/drum gating |
| 4 | `Monster Bass` | `Internal` | Deep `-7 st` formant C2 octave growl |
| 5 | `Chipmunk Choir` | `L->R` | Bright `+8 st` wide harmonic choir |
| 6 | `Whisper Ghost` | `Internal` | Breathy high-noise whisper pad + Ensemble |
| 7 | `Submix Reverse R->L` | `R->L` | Clean starting point when carrier is Left & vocal is Right |
| 8 | `L->R Crisp Pop Vocal` | `L->R` | High-clarity pop vocoder (`Depth 135%`, `+3.5 dB Tilt`) |
| 9 | `L->R VP-330 Warm` | `L->R` | Vintage analog warmth + Lush 3-phase Ensemble |
| 10 | `L->R Daft Funk` | `L->R` | Punchy French-house talkbox bite (`Car Drive 55%`) |
| 11 | `L->R Cylon Centurion` | `L->R` | Classic metallic Cylon voice (`Ring Mod 55% @ 105 Hz`) |
| 12 | `L->R Ethereal Choir` | `L->R` | Slow `320 ms` tail + Deep Ensemble + `100%` width |
| 13 | `L->R Glassy Metallic` | `L->R` | Narrow resonant `0.35x` bands + `Odd/Even` matrix + Ring Mod |
| 14 | `L->R Percussive Chop` | `L->R` | Ultra-fast `0.5 ms / 15 ms` transient carving |
| 15 | `L->R Parallel Glue` | `L->R` | `55%` wet sheen layered subtly over a dry lead vocal |
| 16 | `Int: C3 Electro Saw` | `Internal` | Classic tight Kraftwerk/electro mono saw |
| 17 | `Int: A2 Dark Min7` | `Internal` | Moody A minor 7th super-saw + Ensemble |
| 18 | `Int: F2 Warm Maj7` | `Internal` | Dreamy neo-soul F major 7th pad + Ensemble |
| 19 | `Int: Sing-Along Min` | `Internal` | Live vocal **Pitch Tracking** quantized to C Minor chords |
| 20 | `Int: Auto-Tune Bot` | `Internal` | Fast `15 ms` chromatic pitch-tracked robot lead |
| 21 | `Int: G3 Bright Major` | `Internal` | Uplifting G3 major choir + Lush Ensemble |
| 22 | `Int: Synced Wobble` | `Internal` | `1/8`-note tempo-synced formant & vibrato wobble |
| 23 | `Int: G2 Sub Growl` | `Internal` | Heavy `-5 st` formant sub-octave bass robot |
| 24 | `Int: C4 Angel Voices` | `Internal` | High crystalline `+4.5 st` choir + Deep Ensemble |
| 25 | `Int: Cylon Commander` | `Internal` | Deep `-3.5 st` internal Cylon robot (`Ring Mod 65% @ 95 Hz`) |
| 26 | `Int: Alien Scramble` | `Internal` | `Scramble` band matrix + `1/4` LFO + Ring Mod |
| 27 | `Int: Drum Resonator` | `Internal` | Turns drum loops into pitched D2 minor synth chords |
| 28 | `Int: Metallic Bell` | `Internal` | Ultra-narrow `0.30x` `Reverse` matrix + `240 Hz` Ring Mod |
| 29 | `Int: Lo-Fi Radio Bot` | `Internal` | Narrow-band intercom robot with `Dry HP` consonant crunch |
| 30 | `R->L Crisp Pop Vocal` | `R->L` | Reverse-panned crisp pop vocal |
| 31 | `R->L VP-330 Choir` | `R->L` | Reverse-panned lush VP-330 choir |

---

## 7. Troubleshooting & Performance Tips

- **I still hear the dry vocal in `L->R` mode:**
  1. Verify both tracks' **Outputs** are set to `Submix 1` (not `Out 1,2` with a Send).
  2. Verify the vocal track is panned **`L50`**, the instrument **`R50`**, and there is no stereo reverb/chorus on the vocal track before the submix.
  3. Confirm `Mix` is `100%` and `Sib Mode` is `Noise`.
- **My external synth sounds dull or quiet through the vocoder:**
  - Turn up **`Car Drive`** (`30–60%`) on the `CARRIER` tab to generate rich upper harmonics, or raise **`Depth`** (`120–150%`) and **`Tilt`** (`+2 to +4 dB`) on `FX & MOD`.
- **Room noise triggers the vocoder between phrases:**
  - Raise **`Gate`** on `FX & MOD` from `-60 dB` toward `-45 dB` until pauses stay completely silent.
- **CPU usage:**
  - ~0.5% on desktop / ~4–6% of one ARMv7 core on MPC Live II / One at 128 samples / 44.1 kHz, with zero allocations or locks on the audio thread.
