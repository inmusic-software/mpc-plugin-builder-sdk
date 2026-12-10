---
marp: true
theme: default
paginate: true
size: 16:9
backgroundColor: "#141518"
color: "#f5ecd8"
footer: "PhilippeBack — Octaver v1.1.0 Masterclass · Moonbase Alpha Edition for Akai MPC"
style: |
  section {
    font-family: 'Segoe UI', 'Titillium Web', 'Roboto', system-ui, sans-serif;
    background-color: #141518;
    color: #f5ecd8;
    padding: 44px 54px;
    font-size: 23px;
    line-height: 1.38;
  }
  h1 {
    color: #fff8eb;
    font-size: 44px;
    letter-spacing: 0.03em;
    border-bottom: 3px solid #ff6a1a;
    padding-bottom: 10px;
    margin-top: 0;
    margin-bottom: 18px;
  }
  h2 {
    color: #f5c52b;
    font-size: 30px;
    letter-spacing: 0.02em;
    margin-top: 0;
    margin-bottom: 14px;
  }
  h3 {
    color: #ff8b3d;
    font-size: 23px;
    margin: 10px 0 6px 0;
  }
  strong {
    color: #ffffff;
  }
  em {
    color: #f5c52b;
    font-style: normal;
  }
  code {
    background: #202228;
    color: #ff8b3d;
    padding: 2px 7px;
    border-radius: 4px;
    font-size: 0.88em;
    border: 1px solid #3a3d46;
  }
  pre {
    background: #0f1014;
    border: 1px solid #383b44;
    border-left: 4px solid #ff6a1a;
    border-radius: 6px;
    padding: 15px 18px;
    font-size: 17px;
    line-height: 1.32;
    color: #ebe0c8;
  }
  pre code {
    background: transparent;
    border: none;
    color: #ebe0c8;
    padding: 0;
  }
  /* Bulletproof Space: 1999 dark tables — overrides Marp default theme white rows */
  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 18px;
    margin-top: 10px;
    background-color: #1a1c21 !important;
    border: 1px solid #3a3d46 !important;
  }
  table thead,
  table tbody {
    background-color: #1a1c21 !important;
  }
  table tr {
    background-color: #1a1c21 !important;
    border-top: 1px solid #32353f !important;
  }
  table tr:nth-child(2n) {
    background-color: #21242b !important;
  }
  table th {
    background-color: #262932 !important;
    color: #f5c52b !important;
    text-align: left;
    padding: 8px 10px;
    border: 1px solid #3d414d !important;
    border-bottom: 2px solid #ff6a1a !important;
  }
  table td {
    background-color: #1a1c21 !important;
    padding: 7px 10px;
    border: 1px solid #32353f !important;
    color: #f5ecd8 !important;
  }
  table tbody tr:nth-child(even) td {
    background-color: #21242b !important;
  }
  table td strong {
    color: #ffffff !important;
  }
  table td code {
    background: #121318 !important;
    color: #ff8b3d !important;
    border: 1px solid #3d414d !important;
  }
  blockquote {
    background: rgba(255, 106, 26, 0.11);
    border-left: 4px solid #ff6a1a;
    border-radius: 4px;
    padding: 12px 18px;
    margin: 14px 0;
    color: #fff4df;
  }
  .cols {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 28px;
    align-items: start;
  }
  .cols-wide {
    display: grid;
    grid-template-columns: 1.25fr 0.75fr;
    gap: 28px;
    align-items: center;
  }
  .card {
    background: #1c1e24;
    border: 1px solid #3a3d46;
    border-top: 3px solid #ff6a1a;
    border-radius: 8px;
    padding: 16px 20px;
  }
  .card-yel {
    background: #1c1e24;
    border: 1px solid #3a3d46;
    border-top: 3px solid #f5c52b;
    border-radius: 8px;
    padding: 16px 20px;
  }
  .tag {
    display: inline-block;
    background: #ff6a1a;
    color: #141518;
    font-weight: 800;
    font-size: 14px;
    letter-spacing: 0.12em;
    padding: 4px 12px;
    border-radius: 4px;
    margin-bottom: 10px;
  }
  .tag-yel {
    display: inline-block;
    background: #f5c52b;
    color: #141518;
    font-weight: 800;
    font-size: 14px;
    letter-spacing: 0.12em;
    padding: 4px 12px;
    border-radius: 4px;
    margin-bottom: 10px;
  }
  section.lead {
    display: flex;
    flex-direction: column;
    justify-content: center;
    text-align: left;
  }
  section.lead h1 {
    font-size: 58px;
    border-bottom: 4px solid #ff6a1a;
    padding-bottom: 14px;
  }
  section.section-title {
    display: flex;
    flex-direction: column;
    justify-content: center;
  }
  section.section-title h1 {
    font-size: 52px;
    border-bottom: none;
  }
  footer {
    color: #a89f8d;
    font-size: 13px;
  }
  section::after {
    color: #f5c52b;
    font-weight: 700;
  }
---

<!-- _class: lead -->
![bg opacity:0.30](../assets/bg_macros.jpg)

<div class="tag">MOONBASE ALPHA TRAINING ACADEMY · v1.1.0</div>

# OCTAVER MASTERCLASS
## 5-Engine Multi-Mode Octaver for Akai MPC & MPC Sample

**Zero-Latency Analog Dividers · Polyphonic SOLA Shifter · Octavia/Blue Box Fuzz · PolyBLEP Synth · 8 Animated Cosmos 1999 Macros**

*By PhilippeBack · 50 RMS-Calibrated Presets · 44 Parameters*

---

# Course Roadmap — 7 Hands-On Modules

1. **Mission Briefing & Installation** — MPC OS 3.10.1+, MPC Sample Knob FX, and why **5 engines** beat single-mode shifters
2. **Signal Flow & The 5 Core Engines** — Mastering `Analog`, `Poly`, `Fuzz`, `Hybrid`, and `Synth`
3. **Voices, Intervals & Boss OC-5 `Range` Split** — Stacking `-2`, `-1`, `+1`, `Harm` without low-end mud
4. **Command Center Macros** — Live Q-Link performance with the **8 animated Space: 1999 gauges**
5. **Sculpting & Attitude** — Mu-Tron `Env Filt`, Octavia `Fuzz Bias`/`Scoop`, `Sub Mono`, and POG2 `Swell`
6. **Motion, Space & Stasis** — Dual-band Leslie `Rotary`, tempo-synced `Tremolo`, `Shimmer`, and live `Freeze` soloing
7. **The 50-Preset RMS-Calibrated Bank, Signature Recipes & Troubleshooting**

> **Goal:** By the end of this course you can turn *any* MPC bass, sample chop, drum loop, Rhodes, or vocal into thunderous analog sub-bass, cathedral POG organs, screaming Octavia fuzz, or frozen lunar ambient pads—all at **unity loudness**.

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_octaver.jpg)

<div class="tag">MODULE 1</div>

# Mission Briefing & Setup

---

# Why a 5-Engine Multi-Mode Octaver?

Most hardware pedals and plugins do **one** job—and break on everything else:

| Classic Hardware | What It Nails | Where It Breaks |
|---|---|---|
| **Boss OC-2 / Mu-Tron** | Zero-latency chest-rattling sub punch | Glitches on chords & full loops |
| **EHX POG2 / Boss OC-5** | Clean polyphonic chords & organ pads | Slight grain latency; lacks raw analog square sub |
| **Tycobrahe Octavia / Blue Box** | Molten psychedelic fuzz harmonics | Can't do clean studio bass or shimmering choirs |
| **Akai Deep Impact / SYB-3** | Acid synth bass & portamento leads | Monophonic synth only |

> **Octaver v1.1.0** puts **ALL FIVE** inside one ultra-light (`0.35%` desktop CPU) MPC insert plugin—**gain-matched** so flipping `Engine` live never jumps in level!

---

# Installation & First Launch Checklist

<div class="cols">
<div class="card">

### Standalone Akai MPC
1. Verify **MPC OS 3.10.1+** (*Preferences → Info*).
2. Enable **Preferences → Enhancements (Beta) → Enable Enhancements** + **External Plugin Support**.
3. Copy `PhilippeBack - VST - Octaver/` into `<drive>/VST2 Plugins/`.
4. Restart MPC → load **Octaver** from **External Plugins** on any track, drum program, pad, or submix.

</div>
<div class="card-yel">

### MPC Sample (Knob FX)
1. Verify **Firmware v1.4.0+**.
2. Enable **MIDI Config → Dev Enhancements (Beta)** → **Custom Plug-In Support**.
3. Enter **Project → SD Card Access**, copy folder to `<SD>/VST2 Plugins/`, safely eject, exit mode.
4. Load at bottom of **FX Select** (Knob FX / Input FX) — 6 hardware knobs ready!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_octaver.jpg)

<div class="tag">MODULE 2</div>

# Architecture & The 5 Core Engines

---

# Inside the Signal Path

```text
Stereo In ─► 10Hz DC ─► Gate / Dynamics / Swell ──► [Dry Level] ──────────────────────────┐
                │                                                                         │
                └─► [95ms Seamless Freeze Loop]                                           │
                          └─► [Range Router: Full / Low<250 / Low<450 / Split]            │
                                    ├──► Sub In ──┐                                       │
                                    └──► Hi In ───┼─► 5 ENGINES (Analog/Poly/Fuzz/        │
                                                  │              Hybrid/Synth)            │
                                                  ├──► Sub Bus (Sub Tone LP + Sub Mono)   │
                                                  └──► Hi Bus  (Hi Tone LP + M/S Width)   │
                                                                 │                        │
                 Wet Bus ─► Swell ─► Drive/Scoop ─► Cytomic SVF + Env Filt ─► Tilt EQ     │
                         ─► 4-Mode Mod (Chorus/Rotary/Vib/Trem) ─► Octave Shimmer ────────┼─► Mix
                                                                                          ▼
                                                                            Volume ─► SoftCeil ─► Out
```

> **Design Secret:** Your **Dry** signal bypasses the Freeze loop—so when you lock a frozen chord pad with **`FREEZE PAD`** / **`Freeze`**, you can still play live right over top of it!

---

# Comparing the 5 Engines (`OCTAVER` Tab → `Engine`)

| Engine | Core Technology | Latency | Best Sources |
|---|---|---:|---|
| **`Analog`** | 4th-order fundamental LP + `/2` & `/4` flip-flops + full-wave Ringer `+1` + PLL `Harm` | **0 ms** | Bass, 808s, kicks, mono leads, funk lines |
| **`Poly`** | 4-voice **SOLA-lite** zero-crossing aligned **Hermite** stereo pitch shifter | ~18–48 ms | Full chords, Rhodes, vocals, pianos, loops |
| **`Fuzz`** | **Octavia** full-wave diode `+1` + **Blue Box** CMOS `-1`/`-2` + Super-Fuzz `Harm` | **0 ms** *(subs/+1)* | Guitars, stoner bass, breakbeats, doom riffs |
| **`Hybrid`** *(Default)* | **Analog** zero-latency `-2`/`-1` subs + **Poly** shimmering `+1`/`Harm` | **0 ms** *(lows)* | **Everything!** Beats, chords, bass, samples |
| **`Synth`** | 3-point median tracker → 4 stereo-detuned **PolyBLEP** morphing oscillators | **0 ms** | Acid bass, tracked synth leads, vocal-to-synth |

---

# Deep Dive: `Analog` vs `Poly` vs `Hybrid`

<div class="cols">
<div class="card">

### `Analog` & `Sub Shape`
- True dual flip-flop dividers track the isolated fundamental with **zero delay smear**.
- **`Sub Shape`** morphs the OC-2 waveshaping filter smoothly:
  - **`0–20%`**: Round, woody **Boss OC-2** sine-like punch
  - **`40–65%`**: Warm analog triangle growl
  - **`85–100%`**: Fat **MXR Blue Box** retro square buzz
- **`Oct +1`** uses classic full-wave **Mu-Tron Ringer** frequency doubling!

</div>
<div class="card-yel">

### `Poly` & `Hybrid` SOLA-Lite
- Naive delay pitch shifters sound metallic/hollow on chords because crossfading grains cancel out of phase.
- **Octaver** runs a sparse cross-correlation **phase-alignment search** at every grain wrap + 4-point **Hermite** interpolation!
- **`Detune = 0`**: Locked L/R splice phase for rock-solid stereo center.
- **`Detune > 0`**: Dual-ratio stereo spread for massive **POG2** organ choirs!

</div>
</div>

---

# Deep Dive: `Fuzz` & `Synth` Beast Modes

<div class="cols">
<div class="card">

### `Fuzz` — Octavia · Super-Fuzz · Blue Box
- **`Oct +1`**: Pre-focused `120 Hz–3 kHz` → biased full-wave diode rectifier → asymmetric Germanium/Silicon saturation.
- **`Sub -1` / `Sub -2`**: Hard-clipped CMOS flip-flop square fuzz!
- **`Fuzz Bias`**:
  - **`+10 to +70%`**: Singing Jimi Hendrix upper-octave edge
  - **`-25 to -85%`**: Dying-battery **velcro sputter gate**!
- **`Fuzz Scoop`**: Classic `720 Hz` mid scoop up to `-13.5 dB`.

</div>
<div class="card-yel">

### `Synth` — Deep Impact / Acid Octa-Synth
- 3-point median period tracker rejects harmonic misfires and feeds 4 bandlimited **PolyBLEP** voices (`-2`, `-1`, `+1`, `Harm`).
- **`Sub Shape`** morphs smoothly:
  `Sine (0%) → Triangle (33%) → Saw (66%) → 35% Pulse (100%)`!
- Dial **`Glide`** (`20–90 ms`) + **`Env Filt`** (`+65%`) + **`Resonance`** (`55%`) to turn any bass or vocal hum into a screaming acid synth!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_octaver.jpg)

<div class="tag">MODULE 3</div>

# Voices, Intervals & Boss OC-5 Range Split

---

# The 4 Voice Drawbars (`OCTAVER` Tab, Row 1)

Row 1 puts your **4 drawbar faders** directly on Q-Link Bank 1 (top row):

| Drawbar | Pitch | Musical Role |
|---|---|---|
| **`Sub -2`** | `-24 st` (¼×) | Seismic club foundation, Blue Box sub-bass, pipe organ 32' foot |
| **`Sub -1`** | `-12 st` (½×) | Core bass thickness, OC-2 punch, kick weight, Rhodes warmth |
| **`Oct +1`** | `+12 st` (2×) | 12-string sparkle, Hammond upper rank, Jimi Octavia scream |
| **`Harm`** | Selectable (`Harm Int`) | Power-chord 5ths, cathedral `+2 Oct` air, gothic `-4th` choirs |

### The 6 `Harm Int` Choices (Double-Tap for Menu!)
- **`+5th` (`+7 st`)** — Instant power chords & gospel organs
- **`+2 Oct` (`+24 st`)** — Sparkling cathedral air & ambient shimmer
- **`+12th` (`+19 st`)** — Organ 2⅔' Nazard harmonic rank
- **`-4th` (`-5 st`)** — Dark inverted choir & heavy Sabbath riffs
- **`Sub 5th` (`-19 st`)** — Deep dub & doom-metal sub-harmonic pillar
- **`Detune` (`0 st`)** — Stereo unison chorus doubler (12-string magic!)

---

# Secret Weapon: Boss OC-5 Style `Range` Split (`SHAPER` Tab)

Why do ordinary octavers turn full chords and drum breaks into mud? Because dropping high notes `-1`/`-2` octaves collides with the bass!

| `Range` Mode | What Feeds `Sub -2` & `Sub -1` | What Feeds `Oct +1` & `Harm` | Best Use Case |
|---|---|---|---|
| **`Full`** | Full-range input | Full-range input | Mono bass, leads, huge organ stacks |
| **`Low<250`** | **24 dB/oct LP @ `250 Hz`** | Full-range input | **Chords & Kicks** — only lowest bass notes get sub-octave! |
| **`Low<450`** | **24 dB/oct LP @ `450 Hz`** | Full-range input | Guitar power chords & warm Rhodes left hand |
| **`Split`** | **24 dB/oct LP @ `320 Hz`** | **24 dB/oct HP @ `220 Hz`** | **Full Drum Loops & Sample Chops** — subs hit kicks only, `+1`/`+5th` lift snares/melodies cleanly! |

> **Lab 1 (2 Minutes):** Put Octaver on a full boom-bap drum loop. Load **`BEAT Split Lift`** (`#37`), then toggle `Range` between `Full` and `Split` — hear how `Split` instantly cleans the low-mid mud!

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_macros.jpg)

<div class="tag">MODULE 4</div>

# Moonbase Alpha Command Center: The 8 Animated Macros

---

# Live Performance on Page 1 (`MACROS`)

![w:960 center](./macros_preview.png)

- **Instant Identity:** Top-left **`OCTAVER` (`-2 · -1 · 0 · +1 · +5`)** octave scale + top-right **5 backlit direct-tap `ENGINE SELECT` buttons** (`ANA` · `POL` · `FUZ` · `HYBRID` · `SYNTH`) right beside the Eagle Transporter!
- **Bipolar (`-100%` to `+100%`) & 100% Non-Destructive:** Every preset starts at `0%` (exact frame 11 / 12 o'clock). Sweep wild live, return to `0%` → **`0.000000` error** back to baseline (persisted in `"OCTB"`).

---

# Mastering All 8 Space: 1999 Macros

| Q-Link | Macro | Right (`0 → +100%`) | Left (`0 → -100%`) |
|---|---|---|---|
| **Row 1 · 1** | **`SUB -1/-2`** | Boosts `-1`/`-2`, deepens `Sub Tone`, darkens tilt (auto `-0.8 dB` trim) | Strips subs, opens `Sub Tone`, brightens tilt |
| **Row 1 · 2** | **`OCT +1/HM`** | Blooms `+1`/`Harm`, opens `Hi Tone`, adds `Shimmer` & `Width` | Darkens & pulls back upper voices & shimmer |
| **Row 1 · 3** | **`FUZZ CORE`** | Slams `Drive`, `Sub Shape`, `Fuzz Bias` & `Scoop` (auto `-2.4 dB` trim!) | Cleans & purifies tone |
| **Row 1 · 4** | **`ENV WAH`** | Positive Mu-Tron funk auto-wah (`Env Filt +75%`, `Reso +48%`) | Dark reverse ducking filter (`Env Filt -75%`) |
| **Row 2 · 1** | **`PAD SWELL`** | Bowed `340 ms` pad swell, ducks `Dry`, blooms `Shimmer` & `Detune` | Snappy dry percussive punch (`Tightness +35%`) |
| **Row 2 · 2** | **`ROTARY`** | Accelerates Leslie/Mod swirl (`Depth +78%`, `Rate +4.2 Hz`, wide) | Locks modulation dead-steady |
| **Row 2 · 3** | **`SPACE WID`** | Widescreen panorama (`Width +85%`, `Detune +30 ct`, `Shimmer +52%`) | Tight punchy club mono |
| **Row 2 · 4** | **`FREEZE PAD`** | **Latches `Freeze` above `+35%`** + blooms shimmer & swell! | Releases freeze, clamps `Gate`, tightens response |

> **Pro Tip:** Record Q-Link automation on **`MACROS`** during a 4-bar transition—one twist of **`PAD SWELL`** + **`FREEZE PAD`** turns a dry sample chop into a soaring lunar breakdown!

---

<!-- _class: section-title -->
![bg opacity:0.30](../assets/bg_shaper.jpg)

<div class="tag">MODULE 5</div>

# Tone Sculpting, Mu-Tron Filter & Dynamics

---

# Sculpting Clean Subs vs. Sparkling Highs

<div class="cols">
<div class="card">

### Dual-Bus Tone Stack (`OCTAVER` Tab)
- **`Sub Tone` (`80–2500 Hz`):** Shapes *only* `Sub -2` + `Sub -1`. Roll down to `160–280 Hz` for pure 808/OC-2 foundation; open to `600+ Hz` for growling synth bass!
- **`Hi Tone` (`800–16000 Hz`):** Shapes *only* `Oct +1` + `Harm`. Keep at `5–7 kHz` for warm vintage B3 organ; open to `10–14 kHz` for crystalline 12-string shimmer!
- **`Sub Mono` (`SHAPER` Tab):** Keep **`On`** for bass & drums so your sub-octaves hit dead-center on club systems!

</div>
<div class="card-yel">

### Mu-Tron Auto-Wah (`SHAPER` Tab)
- **`Resonance` (`0–90%`)** + **`Env Filt` (`-100..+100%`)** + **`Env Decay` (`20–600 ms`)**!
- **Positive `+Env Filt` (`+55 to +85%`):** Classic Bootsy Collins / Mu-Tron III funk squelch—hard plucks snap bright, decays close warm!
- **Negative `-Env Filt` (`-35 to -75%`):** Reverse ducking—loud hits push the filter dark and fat while tails open up into airy shimmer!
- **`Tilt EQ` (`-6..+6 dB`):** One-knob wet balance around `650 Hz`.

</div>
</div>

---

# POG2 Attack `Swell` & `Tightness`

<div class="cols">
<div class="card">

### `Swell` (`0–500 ms`)
- Detects fresh note/chord onsets and smoothly fades the wet octave voices up over `Swell` ms.
- **`0 ms`**: Instant attack (bass, drums, staccato riffs).
- **`120–240 ms`**: Lush string-pad swells (`ORGAN Swell Strings` `#16`).
- **`300–450 ms`**: Slow bowed cello/violin (`SHIM Bowed Violin` `#43`) — pull `Dry` down to `10–20%`!

</div>
<div class="card-yel">

### `Tightness` (`0–100%`) & `Gate`
- In **`Poly`/`Hybrid`**:
  - **`15–35%`**: Longer `45 ms` grain windows → silky, artifact-free pads & choirs.
  - **`70–95%`**: Crisp `18–24 ms` grain windows → punchy drums, plucks & guitar riffs!
- In **`Analog`/`Synth`**: Raises tracker pre-filter (`260 Hz` rock-solid bass → `1050 Hz` agile leads).
- **`Gate` (`-80..-20 dB`):** Set just above room hiss (`-56 dB`) to kill idle sub rumble.

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_modfx.jpg)

<div class="tag">MODULE 6</div>

# Motion, Shimmer & Lunar Stasis Freeze

---

# 4-Mode Modulation (`MOD & FX` Tab, Row 1)

Auto-bypassed at `Mod Depth = 0%` (zero wasted CPU!). Syncs to MPC BPM via **`Mod Sync`** (`Free`, `1/2`, `1/4`, `1/8`, `1/16`, `1/8T`):

| `Mod Mode` | How It Works | Sweet-Spot Settings |
|---|---|---|
| **`Chorus`** | Quadrature stereo POG chorus (`9.5 ms` modulated delay) | `Rate 0.6–1.1 Hz`, `Depth 25–45%` — instant lush organ width |
| **`Rotary`** | **Authentic dual-band Leslie speaker!** Horn (`>800 Hz`) Doppler vibrato + stereo AM; drum (`<800 Hz`) spins at `0.72×` | **Chorale:** `0.85 Hz / 60%` · **Tremolo B3:** `5.6 Hz / 78%` (`ORGAN Leslie B3` `#14`) |
| **`Vibrato`** | 100% wet stereo pitch modulation | `Rate 4.5–5.5 Hz`, `Depth 18–28%` — realistic violin/synth vibrato |
| **`Tremolo`** | Stereo auto-pan amplitude chop | `Mod Sync = 1/8` or `1/16`, `Depth 85–95%` (`BEAT 1/16 Chopper` `#41`) |

---

# Octave `Shimmer` Cloud & Live `Freeze` Soloing

<div class="cols">
<div class="card">

### Diffused Octave-Up `Shimmer`
- Stereo ping-pong feedback cloud (`R = 1.13× L`) with an internal **`+1 Oct`** pitch tap inside the feedback loop!
- Built-in `160 Hz` feedback HPF keeps sub-bass out of the wash, while **`Shim Tone`** (`800–14000 Hz`) tames bright trails into warm tape clouds.
- Safe soft-clipped feedback cap (`≤ 0.78`) — lush infinite bloom without runaway howling!

</div>
<div class="card-yel">

### Live `Freeze` / `FREEZE PAD` Performance
1. Load **`SHIM Stasis Glass`** (`#48`) or **`ORGAN POG Cathedral`** (`#13`).
2. Play a rich chord on your MPC pads or keyboard.
3. Flip **`Freeze = On`** (or sweep **`FREEZE PAD`** past **`+35%`**!).
4. A seamless **95 ms Hann loop** locks the chord forever with a smooth 45 ms crossfade.
5. **Keep playing live** over the frozen drone—AND sweep `Sub -1`, `Oct +1`, `ENV WAH`, or `ROTARY` to morph the frozen pad in real time!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.30](../assets/bg_macros.jpg)

<div class="tag">MODULE 7</div>

# The 50-Preset RMS Pocket, Recipes & MPC Sample

---

# 50 Categorized Presets — Zero Volume Heart Attacks!

Every preset uses a clean **4–5 letter uppercase category prefix** and is closed-loop **RMS-calibrated to `-14.0 dBFS`** (**50/50 within `±0.05 dB`**, total spread **`0.10 dB`**, peaks safely `< -1.33 dBFS`, silence `-200 dBFS`) matching `-14 dBFS` dry unity!

| Prefix | Count | Range | Highlights Inside |
|---|---:|---|---|
| **`INIT`** | 5 | `#0–4` | Clean starting points for `Hybrid`, `Analog`, `Poly`, `Fuzz`, and `Synth` |
| **`BASS`** | 8 | `#5–12` | `OC-2 Woody`, `Seismic -2`, `Mu-Tron Funk`, `OC-5 Split`, `Deep Impact`, `Acid Glide`, `Dub Sub-5th`, `Slap Auto-Wah` |
| **`ORGAN`** | 8 | `#13–20` | `POG Cathedral`, `Leslie B3`, `12-String +1`, `Swell Strings`, `Gospel 5th`, `Dark Choir`, `Pipe Drawbars`, `Slow Rotary` |
| **`FUZZ`** | 8 | `#21–28` | `Jimi Octavia`, `Super Scoop`, `Blue Box -2`, `Doom Wall`, `Velcro Spit`, `Shoegaze +1`, `Sabbath Sub`, `Reactor Melt` |
| **`SYNTH`** | 7 | `#29–35` | `Acid Saw`, `Legato +5th`, `Moog Sub-Osc`, `Detune Stack`, `Space Lead +2`, `Reverse Duck`, `Mono Square` |
| **`BEAT`** | 6 | `#36–41` | `Drum Sub Kick`, `Split Lift`, `Stoner Break`, `1/8 Trem Oct`, `808 Sub Boom`, `1/16 Chopper` |
| **`SHIM`** | 8 | `#42–49` | `Ambient Cloud`, `Bowed Violin`, `Dark 5th Wash`, `Space Rotary`, `Moonbase Pad`, `Eagle Horizon`, `Stasis Glass`, `Lunar Choir` |

---

# 5 Signature MPC Recipes to Try Right Now

| Sound Goal | Start Preset | Live Q-Link / Tweak Move |
|---|---|---|
| **1. Club-Ready Kick Sub Weight** | `BEAT Drum Sub Kick` (`#36`) | Drop on Drum Bus (`Range = Low<250`, `Sub Mono = On`). Ride **`SUB -1/-2`** for drops! |
| **2. Soulful Sample Chop Organ** | `ORGAN Leslie B3` (`#14`) | Drop on Rhodes/guitar chop. Sweep **`ROTARY`** between chorale & fast Leslie! |
| **3. Bootsy Funk Synth-Bass** | `BASS Mu-Tron Funk` (`#7`) | Play staccato bass; automate **`ENV WAH`** on `MACROS` for live filter squelch! |
| **4. Stoner / Hendrix Fuzz Riff** | `FUZZ Jimi Octavia` (`#21`) | Play above the 12th fret (or high lead octave); twist **`FUZZ CORE`** & **`Fuzz Bias`** (`-70%` for velcro)! |
| **5. Infinite Moonbase Drone** | `SHIM Moonbase Pad` (`#46`) | Hit a minor-9th chord, sweep **`FREEZE PAD`** to `+75%`, solo live over the frozen pad! |

---

# MPC Sample Knob FX Cheat Sheet

On **MPC Sample** (Firmware v1.4.0+), 6 instant hardware controls give you the full multi-mode beast—no touchscreen needed:

| Hardware Knob | Normal Layer | **SHIFT** Layer |
|---|---|---|
| **Knob 1** | **`Sub -1`** (`0–100%`) | **`Engine`** (`Analog` / `Poly` / `Fuzz` / `Hybrid` / `Synth`) |
| **Knob 2** | **`Oct +1`** (`0–100%`) | **`Drive`** (`0–100%`) |
| **Knob 3** | **`Mix`** (`0–100%`) | **`Sub -2`** (`0–100%`) |

> **Instant MPC Sample Jam:** Hold **SHIFT** and sweep **Knob 1 (`Engine`)** across all 5 engines while your loop plays—all 5 engines are gain-matched, then crank **SHIFT + Knob 2 (`Drive`)** and **Knob 1 (`Sub -1`)** on the drop!

---

# Troubleshooting & Quick Fixes

| Symptom | Root Cause & 10-Second Fix |
|---|---|
| **Sub jumps or warbles on chords** | You're in `Analog` or `Synth` (monophonic trackers). Switch `Engine` to **`Poly`** or **`Hybrid`**, or set **`Range = Low<250`**. |
| **Drums sound slightly soft in `Poly`** | Raise **`Tightness`** to `80–95%` (`18 ms` grain), or switch to **`Hybrid`** (zero-latency analog subs!). |
| **Low-mid mud on full sample loops** | Set **`Range = Split`** on `SHAPER` + verify **`Sub Mono = On`**. |
| **Noise floor hum triggers sub rumble** | Raise **`Gate`** on `SHAPER` toward `-50 dB`. |
| **Plugin hidden on MPC after copy** | Check **MPC OS 3.10.1+**, enable **Enhancements (Beta) → External Plugin Support**, restart MPC. If an SD card is mounted `noexec`, install on internal drive (`az01-internal-sd`). |

---

<!-- _class: lead -->
![bg opacity:0.32](../assets/bg_modfx.jpg)

<div class="tag-yel">MOONBASE ALPHA · MISSION COMPLETE</div>

# Ready for Lunar Orbit

- **5 Gain-Matched Engines** (`Analog` · `Poly` · `Fuzz` · `Hybrid` · `Synth`)
- **8 Non-Destructive Animated Macros** (`0.000000` return error)
- **50 RMS-Calibrated Presets** (`-14.0 dBFS`, `0.10 dB` total spread)
- **Standalone MPC + MPC Sample Knob FX Ready** (`0.35%` avg desktop CPU)

*Reference: `plugins/Octaver/doc/MANUAL.md` · `plugins/Octaver/README.md`*
