---
marp: true
theme: default
paginate: true
size: 16:9
backgroundColor: "#18191c"
color: "#f0f2f5"
footer: "PhilippeBack — Vocoder v2.0.0 Masterclass for Akai MPC"
style: |
  section {
    font-family: 'Segoe UI', 'Titillium Web', 'Roboto', system-ui, sans-serif;
    background-color: #18191c;
    color: #f0f2f5;
    padding: 46px 56px;
    font-size: 24px;
    line-height: 1.38;
  }
  h1 {
    color: #ffffff;
    font-size: 46px;
    letter-spacing: 0.03em;
    border-bottom: 3px solid #ff1e28;
    padding-bottom: 10px;
    margin-top: 0;
    margin-bottom: 20px;
  }
  h2 {
    color: #ff3b44;
    font-size: 32px;
    letter-spacing: 0.02em;
    margin-top: 0;
    margin-bottom: 16px;
  }
  h3 {
    color: #c8d0dc;
    font-size: 24px;
    margin: 10px 0 6px 0;
  }
  strong {
    color: #ffffff;
  }
  em {
    color: #ff7a82;
    font-style: normal;
  }
  code {
    background: #25272d;
    color: #ff6b72;
    padding: 2px 7px;
    border-radius: 4px;
    font-size: 0.88em;
    border: 1px solid #353842;
  }
  pre {
    background: #111216;
    border: 1px solid #353842;
    border-left: 4px solid #ff1e28;
    border-radius: 6px;
    padding: 16px 20px;
    font-size: 18px;
    line-height: 1.32;
    color: #d8dee8;
  }
  pre code {
    background: transparent;
    border: none;
    color: #d8dee8;
    padding: 0;
  }
  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 19px;
    margin-top: 10px;
    background-color: #1e2026 !important;
    border: 1px solid #353842 !important;
  }
  table thead,
  table tbody {
    background-color: #1e2026 !important;
  }
  table tr {
    background-color: #1e2026 !important;
    border-top: 1px solid #323540 !important;
  }
  table tr:nth-child(2n) {
    background-color: #252830 !important;
  }
  table th {
    background-color: #2c2f38 !important;
    color: #ff4750 !important;
    text-align: left;
    padding: 8px 10px;
    border: 1px solid #3a3e4a !important;
    border-bottom: 2px solid #ff1e28 !important;
  }
  table td {
    background-color: #1e2026 !important;
    padding: 7px 10px;
    border: 1px solid #323540 !important;
    color: #eef1f6 !important;
  }
  table tbody tr:nth-child(even) td {
    background-color: #252830 !important;
  }
  table td strong {
    color: #ffffff !important;
  }
  table td code {
    background: #14151a !important;
    color: #ff6b72 !important;
    border: 1px solid #3a3e4a !important;
  }
  blockquote {
    background: rgba(255, 30, 40, 0.09);
    border-left: 4px solid #ff1e28;
    padding: 12px 18px;
    margin: 14px 0;
    border-radius: 0 6px 6px 0;
    color: #f0f2f5;
    font-size: 21px;
  }
  .cols {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 28px;
    align-items: start;
  }
  .cols-3 {
    display: grid;
    grid-template-columns: 1fr 1fr 1fr;
    gap: 20px;
    align-items: start;
  }
  .card {
    background: #202228;
    border: 1px solid #323640;
    border-top: 3px solid #ff1e28;
    border-radius: 8px;
    padding: 16px 18px;
  }
  .lab {
    background: #1d1a1c;
    border: 1px solid #5c2227;
    border-left: 5px solid #ff1e28;
    border-radius: 8px;
    padding: 14px 18px;
  }
  .tag {
    display: inline-block;
    background: #ff1e28;
    color: #ffffff;
    font-weight: 700;
    font-size: 15px;
    padding: 3px 10px;
    border-radius: 4px;
    letter-spacing: 0.06em;
    margin-bottom: 10px;
  }
  footer {
    color: #7d8490;
    font-size: 14px;
  }
  section::after {
    color: #ff3b44;
    font-weight: 700;
    font-size: 15px;
  }
  section.lead {
    display: flex;
    flex-direction: column;
    justify-content: center;
  }
  section.lead h1 {
    font-size: 56px;
    border-bottom: 4px solid #ff1e28;
    max-width: 72%;
  }
  section.lead p {
    max-width: 66%;
    font-size: 25px;
    color: #c8d0dc;
  }
  section.section-title {
    display: flex;
    flex-direction: column;
    justify-content: center;
  }
  section.section-title h1 {
    font-size: 52px;
    border: none;
    padding: 0;
  }
---

<!-- _class: lead -->
<!-- _paginate: false -->
![bg](../assets/bg_vocoder.png)

<div class="tag">AKAI MPC STANDALONE MASTERCLASS</div>

# VOCODER v2.0.0

**From First Submix to Cylon Legend**  
A Complete Hands-On Course for MPC Standalone & MPC Sample

*PhilippeBack · 16-Band TPT SVF · 47 Parameters · 100 RMS-Matched Presets · 8 Animated Macros*

---

# Course Roadmap

<div class="cols">
<div class="card">

### Part I — Foundations & Routing
1. **How a Channel Vocoder Works** — Filter banks, envelopes, AGC, and why clarity fails or shines
2. **MPC Setup & The 4 Routing Modes** — `L->R`, `R->L`, `Internal`, and `Self` (Hands-On Labs 1–3)
3. **Sculpting Voice & Intelligibility** — Mastering the `VOCODER` tab, live `Freeze`, and plosive/sibilant air
4. **The Internal Synth & Broadband Sub** — Dirty waves (`Sync`, `FM 2-Op`), dark chords, and phase-pure bass

</div>
<div class="card">

### Part II — Mastery & Live Performance
5. **Zero-MIDI Song Mode** — Diatonic Imogen Heap harmonizing & the 4-Chord Progression Stepper (Labs 4–6)
6. **Pro Sound Design & Sci-Fi FX** — VP-330 Ensemble, EMS Matrix, Ring Mod, `Visor Pan`, and Stutter Chopper
7. **Live Performance with 8 Cylon Macros** — Non-destructive sculpting, Q-Link combos & `"VOCB"` state
8. **Signature Recipes, MPC Sample & Troubleshooting** — 5 pro patches, Knob FX cheat sheet & graduation challenge

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_vocoder.png)

<div class="tag">MODULE 1</div>

# How a Channel Vocoder Works
Understanding Modulator, Carrier & the 16-Band TPT SVF Engine

---

# The Mental Model: Mouth vs. Vocal Cords

Every vocoder combines **two audio signals**:

<div class="cols">
<div class="card">

### 1. The Modulator (*Your Mouth*)
- Usually a **vocal**, **spoken phrase**, or **drum loop**.
- You **never hear it directly** (at `Mix = 100%`).
- Instead, the **Analysis Bank** splits it into 16 narrow frequency bands and measures the *loudness envelope* of each band over time.
- It supplies **rhythm, syllables, and vowel shapes**.

</div>
<div class="card">

### 2. The Carrier (*Your Vocal Cords*)
- A **harmonically rich synth**, chord pad, organ, or the built-in **Internal Carrier**.
- The **Synthesis Bank** splits it into 16 matching frequency bands.
- Each carrier band is multiplied by the matching modulator envelope!
- It supplies **pitch, harmony, and raw timbre**.

</div>
</div>

> **Golden Rule of Vocoding:** Your output can only contain frequencies that exist in **BOTH** signals. A sine wave has no upper harmonics, so it cannot articulate words—always feed a **bright, harmonically rich carrier** (or turn up `Car Drive`)!

---

# Inside Vocoder v2.0.0: Why It Sounds Like Hardware

```text
  Modulator ──► 80 Hz HPF ──► Noise Gate ──► Noise-Gated AGC (-9.1 dBFS target)
                    │                                    │
                    ├─► 4th-Order 6.5 kHz Sibilance      ▼
                    └─► 2.4 kHz Plosive Detector   16x 4th-Order TPT SVF Analysis
                                                   (100 Hz .. 7500 Hz, log ratio 1.3335)
                                                         │
                                                   Band-Scaled Envelopes + 45 ms Freeze
                                                         ▼
  Carrier ──► Car Drive ──► 16x Synthesis SVF ──► Band Matrix × Depth × Tilt ──► Stereo/Visor Pan
                                                                                    │
                                                                 + Broadband Sub ◄──┘
                                                                        │
                                  Ring Mod ──► Stutter Chopper ──► VP-330 Ensemble (180 Hz HPF)
```

- **Zero raw vocal bleed** at `Mix = 100%` (sibilance & plosives are synthesized from filtered air noise).
- **Band-scaled release floors** (`28 ms` at 100 Hz → `0.5 ms` at 5 kHz) kill low-end AM ripple buzz while keeping highs razor-dry.
- **CPU budget:** ~5–7% of one ARMv7 core on MPC Live II / One at 128 samples / 44.1 kHz.

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_vocoder.png)

<div class="tag">MODULE 2</div>

# MPC Hardware Setup & The 4 Routing Modes
`L->R` · `R->L` · `Internal` · `Self`

---

# One-Time MPC & MPC Sample Setup

<div class="cols">
<div class="card">

### Standalone MPC (OS 3.10.1+)
1. Open **Preferences → Enhancements (Beta)**.
2. Enable **Enable Enhancements** and **External Plugin Support**.
3. Place `PhilippeBack - VST - Vocoder` inside `/VST2 Plugins/` on your drive.
4. Restart the MPC once to rescan.
5. Insert from **External Plugins → PhilippeBack → Vocoder**.

</div>
<div class="card">

### MPC Sample (Firmware 1.4.0+)
1. Open **MIDI Config → Dev Enhancements (Beta)**.
2. Enable **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
3. Copy `PhilippeBack - VST - Vocoder` into `VST2 Plugins/` via **SD Card Access** mode, eject safely, and exit.
4. Appears at the bottom of **FX Select** (Knob FX) and **Input FX**.

</div>
</div>

---

# Choosing Your Mode (`VOCODER` Tab → `Mode`)

| Mode | Modulator Input | Carrier Source | When to Use It |
|---|---|---|---|
| **`L->R`** | Left channel (`L`) | Right channel (`R`) | Polyphonic **external MPC synth** (Jura, Hype, Fabric, Mini D) routed via a Submix |
| **`R->L`** | Right channel (`R`) | Left channel (`L`) | Same Submix workflow when your tracks are panned the opposite way |
| **`Internal`** | Stereo sum `(L+R)/2` | Built-in **4-Voice Synth** | Fastest **single-track** vocoder—drop directly on a vocal or drum track |
| **`Self`** | Stereo sum `(L+R)/2` | Same `(L+R)/2` (post `Car Drive`) | Instant **single-track** formant shifter, spectral shredder, or Cylon glitch FX on drums/samples |

---

# Hands-On Labs 1–3: Setting Up All 4 Modes

<div class="cols-3">
<div class="lab">

### Lab 1: Submix `L->R`
1. **Track 1 (Vocal):** Pan **`L50`**, set **Output** → **`Submix 1`**. Remove any stereo reverb/delay on Track 1!
2. **Track 2 (Synth):** Load a bright saw pad (e.g. Jura/Hype), pan **`R50`**, set **Output** → **`Submix 1`**.
3. **Submix 1:** Insert **Vocoder**, pick preset **`INIT Submix L->R`** (#0).
4. Play chords on Track 2 while Track 1 sings!

</div>
<div class="lab">

### Lab 2: Single-Track `Internal`
1. Drop **Vocoder** directly on a vocal audio track (Output stays **`Out 1,2`**).
2. Load preset **`CHORD Classic Robot`** (#26) or **`CHORD Lush Min7 Pad`** (#27).
3. Open the **`CARRIER`** tab and dial **`Root`** + **`Chord`** to match your song's key.
4. Instant robot choir—zero Submix routing!

</div>
<div class="lab">

### Lab 3: `Self` Drum Mangler
1. Drop **Vocoder** directly on your **Drum Program** or breakbeat track.
2. Load preset **`DRUM Self Shifter`** (#80) or **`SFX Self Cylon Glitch`** (#88).
3. Sweep **`Formant`** (`-5 st` heavy industrial ↔ `+5 st` crisp tight breaks) and toggle **`Freeze`** on snare hits!

</div>
</div>

> **#1 Submix Mistake to Avoid:** Always change each track's **Output** to `Submix 1`—do **NOT** use a Submix Send while leaving the track Output on `Out 1,2`, or the dry vocal will leak straight to the main speakers!

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_vocoder.png)

<div class="tag">MODULE 3</div>

# Sculpting Voice & Intelligibility
Mastering the `VOCODER` Tab

---

# The `VOCODER` Tab: 3 Q-Link Columns of Core Control

| Col 1 — Output & Route | Col 2 — Filter Bank | Col 3 — Envelope & Air |
|---|---|---|
| **`Makeup`** (`0..+18 dB`) — Band-sum drive into soft clipper | **`Formant`** (`-12..+12 st`) — Shift voice gender/size | **`Attack`** (`0.5..100 ms`) — Transient snap |
| **`Mix`** (`0..100%`) — `100%` = pure vocoder | **`Band W`** (`0.25..2.50x`) — Sharp resonance ↔ warm blend | **`Release`** (`5..1000 ms`) — Vowel sustain tail |
| **`Volume`** (`-inf..+6 dB`) — Final trim | **`Width`** (`0..100%`) — Stereo spread (`<250 Hz` mono) | **`Sibilance`** (`0..100%`) — `s/t/f` + `p/b/k` punch |
| **`Mode`** — `L->R`, `R->L`, `Internal`, `Self` | **`Freeze`** — Smooth 45 ms spectral sustain | **`Sib Mode`** — `Noise` (pure) vs. `Dry HP` (24 dB/oct) |

---

# Mastering Formant, Band Width & Width

<div class="cols">
<div class="card">

### `Formant` (`-12 .. +12 st`)
Shifts the 16 **Synthesis** filter frequencies independently of the carrier's musical pitch!
- **`-7` to `-11 st`:** Giant / monster / deep Cylon voice.
- **`0.0 st`:** Natural human vocal tract.
- **`+2` to `+4 st`:** Crisp modern pop sheen (cuts through mixes!).
- **`+7` to `+10 st`:** Angelic choir or hyper-pitched chipmunk.

</div>
<div class="card">

### `Band W` (`0.25 .. 2.50 x`) & `Width`
- **`Band W` low (`0.30–0.75x`):** Narrow, ringing, hyper-robotic/metallic resonances (Daft Punk / bells).
- **`Band W` neutral (`0.90–1.05x`):** Maximum speech intelligibility.
- **`Band W` wide (`1.20–1.50x`):** Lush, smooth vintage VP-330 string choir.
- **`Width`:** Pans odd/even bands L/R while locking **Bands 0–2 (`< 250 Hz`) dead mono** for rock-solid club mono collapse.

</div>
</div>

---

# Playing `Freeze` Live & Dialing Sibilance + Plosives

<div class="cols">
<div class="card">

### Live Performance **`Freeze`** (45 ms Crossfade)
- Unlike abrupt digital freeze buttons, Vocoder v2.0.0 tracks live envelopes continuously and **crossfades smoothly over 45 ms** into and out of the frozen vowel snapshot.
- **Performance trick:** Tap **`Freeze` ON** right in the middle of a sung `"Aaaah"` or `"Oooo"` vowel, stop singing, and play new chords on your carrier synth—you just turned your voice into a playable formant filter! Tap OFF to resume talking seamlessly.

</div>
<div class="card">

### **`Sibilance`** + Built-In **Plosive Detector**
Vocal consonants carry two different bursts:
1. **Fricatives (`s, sh, t, f, ch`):** Detected via a 4th-order `6.5 kHz` HPF with voiced-vs-unvoiced gating (zero vowel bleed).
2. **Plosives (`p, b, k, d`):** Detected via a `2.4 kHz` fast-vs-slow transient delta that fires a crisp 8 ms bandpass-noise click.
- **Start at `20–30%`** in **`Noise`** mode for zero dry vocal bleed. Switch to **`Dry HP`** only if you want raw high-frequency air on spoken word.

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_carrier.png)

<div class="tag">MODULE 4</div>

# The Internal Synth, Dirty Waves & Broadband Sub
Mastering the `CARRIER` Tab

---

# 6 Carrier Waveforms & 11 Voicings

![bg right:34% opacity:0.55](../assets/bg_carrier.png)

### Waveforms (`Wave` + `Pulse W`)
- **`Saw`** — Classic rich all-harmonics robot.
- **`Pulse`** — Hollow, woody clarinet/electro (`Pulse W` shapes square → thin reed).
- **`Saw+Pls`** — Fat analog dual-oscillator stack.
- **`Super`** — 8 detuned saws for massive stereo pads.
- **`Sync`** *(v2.0!)* — **Hard-Sync master/slave saw**: sweeping **`Pulse W` (`10–90%`)** rips the slave harmonic ratio from `1.7×` to `7.5×` for Daft Punk screaming upper formants!
- **`FM 2-Op`** *(v2.0!)* — **Metallic 2-operator FM**: **`Pulse W`** sweeps FM modulation index (`0.3–6.6`) for razor-sharp Cylon / cyberpunk clang!

### Dark Cylon Chords (`Chord`)
Beyond `Unison`, `Octave`, `5th`, `Minor`, `Major`, `Min7`, `Maj7`, and `Sus4`, v2.0.0 adds:
- **`Min9`** (`0, 3, 7, 14`) — Lush Blade Runner / noir minor 9th.
- **`Dim7`** (`0, 3, 6, 9`) — Sinister sci-fi tension.
- **`Phryg`** (`0, 1, 7`) — Menacing `b2 + 5th` Battlestar Cylon cluster.

---

# Secret Weapon: The Broadband Sub-Oscillator (`Sub`)

<div class="cols">
<div class="card">

### Why Most Vocoders Have Weak Bass
In a traditional vocoder, a `-1 octave` sub-oscillator passes through Band 0's 4th-order filter:
- Steep filter slopes twist low-end phase.
- If the singer's voice sits at 250–400 Hz, Band 0 (`100 Hz`) receives almost no energy—so the sub disappears!

</div>
<div class="card">

### How Vocoder v2.0.0 Fixes It
- **`Sub`** (`-1 oct` square through a warm `240 Hz` 2-pole LPF) **bypasses the 16-band filter bank entirely**!
- It follows the **broadband vocal envelope** (including smooth 45 ms `Freeze`) and injects directly into the stereo sum in pure, phase-coherent mono.
- **Result:** Massive, studio-monitor-tight bass even when singing in a high register!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_carrier.png)

<div class="tag">MODULE 5</div>

# Zero-MIDI Song Mode
Smart Diatonic Harmonizer & 4-Chord Progression Stepper

---

# Breaking the "No MIDI on MPC Effects" Barrier

MPC effect slots cannot receive MIDI notes. Vocoder v2.0.0 gives you **two zero-MIDI ways** to perform complete melodic and harmonic songs on a **single audio track** (`CARRIER` Tab → Col 3):

<div class="cols">
<div class="card">

### 1. Live Diatonic Pitch-Tracking
- **`Pitch Trk`:** `Off`, `Free`, `Chromatic`, `Minor`, `Major`, **`Diat Min`**, **`Diat Maj`**
- **`Glide` (`0..250 ms`):** Smooth portamento from robotic snap (`10 ms`) to silky vocal slide (`60 ms`).
- Tracks your voice's live fundamental (`75–550 Hz`) and drives the internal synth automatically!

</div>
<div class="card">

### 2. 4-Chord Progression Stepper
- **`Prog`:** 9 curated 4-chord progressions relative to **`Root`** (`Cylon Dark`, `Daft Funk`, `Neo Soul`, `Blade Runner`, etc.).
- **`Prog Adv`:** Advance every `2 Beats`, `1 Bar`, `2 Bars`, `4 Bars`, **OR `Phrase`** (each new sung phrase triggers the next chord!).

</div>
</div>

---

# Lab 4: Imogen Heap Diatonic Harmonizing (`Diat Min` / `Diat Maj`)

Why **Diatonic** beats parallel chords: in C Minor, parallel `Minor` chords sound wrong on the III (`Eb`) and VI (`Ab`) degrees. **`Diat Min`** and **`Diat Maj`** automatically adapt every chord quality to the exact scale degree you sing!

| `Chord` Choice | Diatonic Scale Steps | What You Hear When Singing a Scale |
|---|---|---|
| **`Minor`** | `1, 3, 5` (Triad) | Minor: `i, ii°, III, iv, v, VI, VII` · Major: `I, ii, iii, IV, V, vi, vii°` |
| **`Major`** | `1, 5, 10` (Open Spread) | Wide, soaring **Imogen Heap / Hide and Seek** choir spread! |
| **`Min7`** | `1, 3, 5, 7` (7th) | Lush jazz/neo-soul `i7, iiø7, IIImaj7, iv7, v7, VImaj7, VII7` |
| **`Maj7`** | `1, 3, 5, 9` (Add9) | Shimmering modern pop add9 harmony |

<div class="lab">

**Try It Now:** Put Vocoder on a vocal track → load **`HARM Imogen Open Min`** (#38) or **`HARM Major Add9 Choir`** (#39) → set **`Root`** to your song's key → sing a melody! Every single note harmonizes cleanly in-key.

</div>

---

# Labs 5 & 6: Bar-Synced & Phrase-Triggered 4-Chord Songs

| `Prog` | Step 1 | Step 2 | Step 3 | Step 4 | Best Musical Style |
|---|---|---|---|---|---|
| **1. `Cylon Dark`** | `i` | `VI` | `III` | `VII` | Sci-fi / cinematic anthem |
| **2. `Daft Funk`** | `i7` | `iv7` | `VII7` | `IIImaj7` | French-house / funk bounce |
| **3. `Cyber Phryg`** | `i Phryg` | `bII` | `bVII` | `i Phryg` | Dark BSG / industrial bass |
| **4. `Pop Anthem`** | `I` | `V` | `vi` | `IV` | Pop / EDM chorus |
| **5. `Neo Soul`** | `ii7` | `V sus4` | `Imaj7` | `vi7` | Boom-bap / R&B chords |
| **6. `Synthwave`** | `i` | `VII` | `VI` | `V` | 80s retro descent |
| **7. `Imogen Lift`** | `I` | `iii` | `IV` | `V` | Uplifting a cappella choir |
| **8. `Blade Runner`** | `i9` | `VImaj7` | `iv9` | `vii°7` | Vangelis noir soundtrack |
| **9. `Trance Rise`** | `vi` | `IV` | `I` | `V` | Euphoric hands-up chorus |

<div class="cols">
<div class="lab">

**Lab 5 (Bar-Synced):** Load **`SONG Cylon Dark Bar`** (#48), press **PLAY** on your MPC, and sing—the chords change locked to every bar!

</div>
<div class="lab">

**Lab 6 (Phrase-Triggered):** Load **`SONG Blade Run Phrase`** (#55) (`Prog Adv = Phrase`). Sing 4 lines leaving a short breath pause (`≥120 ms`) between lines—it steps chords hands-free even with transport STOPPED!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_fx.png)

<div class="tag">MODULE 6</div>

# Pro Sound Design & Sci-Fi FX
Mastering the `FX & MOD` Tab

---

# The Intelligibility & Tone Quartet

<div class="cols">
<div class="card">

### **`Depth`** (`0 .. 200 %`)
- **`0–99%`:** Blends toward a flat carrier (subtle resonant filter coloration).
- **`100%`:** Classic 1:1 vocoder response.
- **`120–160%`:** **Contrast expansion**—deepens spectral valleys and makes vowel peaks pop with razor pop-mix clarity!

### **`Tilt`** (`-12 .. +12 dB`)
- Single-knob spectral balance pivoted around `~866 Hz`.
- `-3 dB` = warm 70s tape; `+3 dB` = crisp modern vocal presence.

</div>
<div class="card">

### **`Car Drive`** (`0 .. 100 %`)
- Asymmetric harmonic exciter placed **before** the synthesis bank.
- **Must-know trick:** If your external `L->R` Rhodes, bass, or warm pad sounds muffled through the vocoder, turn **`Car Drive`** to `35–60%`—instant rich 1–6 kHz harmonics!

### **`Gate`** (`-72 .. -12 dB`)
- Soft-knee noise gate on the modulator.
- Kills room hiss/mic bleed between vocal lines AND calibrates the silence threshold for **`Phrase`** chord stepping.

</div>
</div>

---

# Classic Hardware & Sci-Fi Weapons (`FX & MOD`)

<div class="cols">
<div class="card">

### Roland VP-330 **`Ensemble`**
- 3-phase (`0° / 120° / 240°`) dual-rate (`0.62 Hz` + `5.75 Hz`) BBD stereo chorus: `Soft`, `Lush`, `Deep` + `Ens Mix`.
- Built-in **`180 Hz` wet-return HPF** keeps your sub-bass tight and mono even at `100%` `Ens Mix`!

### EMS 2000 Band **`Matrix`**
- **`Normal`:** 1:1 natural speech.
- **`Reverse`:** Low vocal formants drive high synth bands (metallic alien inversion).
- **`Odd/Even`:** Swaps adjacent band pairs (glassy robotic texture).
- **`Scramble`:** Cross-register sci-fi permutation.

</div>
<div class="card">

### Cylon **`Ring Mod`** & **`Visor Pan`**
- **`Ring Mod` (`0–100%`) + `Ring Hz` (`20–600 Hz`):** Classic 1978 *Battlestar Galactica* Centurion metallic voice (`85–120 Hz` = growl; `200–300 Hz` = bells).
- **`Visor Pan` (`0–100%`):** Tempo-synced 2-bar left↔right stereo scan across bands `3–15` (bass `<250 Hz` stays mono!).

### Tempo **`LFO`** & **`Chop`** Stutter
- **`LFO Rate` (`1/16`..`2 Bars`):** Modulates `LFO Form` and `LFO Vib` in sync with BPM.
- **`Chop Mix` + `Chop Rate` (`1/4`..`1/32`):** Pre-Ensemble rhythmic stutter gate so VP-330 chorus tails ring across every chop!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.4](../assets/bg_macros.png)

<div class="tag">MODULE 7</div>

# Live Performance with the 8 Cylon Macros
The Philosophy of Play on the `MACROS` Tab

---

# Philosophy of Play: Why These Macros Feel Different

Built on four studio-performance principles so you can mangle audio fearlessly live on stage:

1. **Parameter-Level Projection:** Macros never hide secret DSP offsets—sweeping a macro moves the real parameters on `VOCODER`, `CARRIER`, and `FX & MOD` live!
2. **100% Reversible (`"VOCB"` Baseline):** Sweeping any macro to `100%` and back to `0%` restores your *exact* original preset—even after saving and reloading your MPC project.
3. **Bidirectional Editing:** Raised `CYLON` to `60%` but want a slightly higher `Formant`? Tweak `Formant` on `VOCODER`—the baseline updates algebraically without snapping or fighting!
4. **Commutative Stacking:** Stack 2, 3, or 4 macros simultaneously (`CYLON` + `STUTTER` + `WOBBLE`) with zero drift.

---

# Meet the 8 Animated Cylon Robot Macros

<div style="text-align:center; margin: 4px 0 12px 0;">
<img src="img/macros_preview.png" width="660" style="border-radius:10px; border:1px solid #353842;" />
</div>

| Bank 1 (Top Row · Q-Links 1–4) | Bank 2 (Bottom Row · Q-Links 1–4) |
|---|---|
| **`CYLON`:** Ring Mod + Stereo `Visor Pan` + tight `Band W` + Drive + `-2.5 st` | **`ANGEL`:** `+7.5 st` Formant + `100%` Width + long Release + `Lush` Ensemble |
| **`VP CHORUS`:** `Soft → Lush → Deep` Ensemble + `100%` Width + `+120 ms` Rel | **`WOBBLE`:** Tempo LFO (`1/8 → 1/16`) → Formant (`+6 st`) & Vibrato (`+35 ct`) |
| **`CLARITY`:** `+65%` Depth + `+5 dB` Tilt + fast Attack + Drive + Sibilance | **`ALIEN`:** Matrix (`Odd/Even → Reverse → Scramble`) + narrow Q + Ring Mod |
| **`MONSTER`:** `-9.5 st` Formant + `+60%` Broadband Sub + Drive + dark Tilt | **`STUTTER`:** Tempo Chopper (`1/8 → 1/16 → 1/32`) + snappy Attack/Release |

---

# Live Q-Link Performance Combos

Switch to **`MACROS`** during a live set and turn Q-Links directly—no tab diving needed:

- **The Sci-Fi Breakdown Drop:** Start clean on a vocal chorus → slowly sweep **`CYLON`** (`0 → 80%`) as the stereo visor starts scanning L↔R → slam **`STUTTER`** to `65%` (`1/16` chop) for the last 2 bars before the drop → snap both back to `0%` on beat 1!
- **Verse to Chorus Lift:** Sing the verse dry/tight (`CLARITY = 45%`) → on the chorus, bring **`CLARITY`** down and sweep **`VP CHORUS`** (`70%`) + **`ANGEL`** (`35%`) for an instant widescreen 80s choir bloom.
- **Drum-Bus Transition Riser (`Self` Mode):** Put Vocoder on your drum bus → sweep **`ALIEN`** (`0 → 90%`) + **`WOBBLE`** (`0 → 70%`) over 4 bars for an automated glitch-formant build-up!

---

<!-- _class: section-title -->
![bg opacity:0.35](../assets/bg_fx.png)

<div class="tag">MODULE 8</div>

# Signature Recipes, MPC Sample & Troubleshooting

---

# The 100-Preset RMS-Calibrated Bank (10 Categories)

All **100 factory presets** use clean **3–5 letter uppercase prefixes** and are closed-loop **RMS-calibrated to `-19.5 dBFS`** (99/100 within `±1.0 dB`, peaks safely `< -0.75 dBFS`) so you can browse freely live without volume spikes!

| Prefix | Count | Range | What's Inside |
|---|---:|---|---|
| **`INIT`** | 4 | `#0–3` | Clean starting templates for `L->R`, `R->L`, `Internal`, and `Self` |
| **`VOCAL`** | 12 | `#4–15` | External Submix studio voices: Crisp Pop, VP-330 Warm, Daft Funk, Talkbox, Choir, Parallel Glue |
| **`CYLON`** | 10 | `#16–25` | Centurion metallic voices, `Ring Mod`, `Visor Pan` scanners, Basestar Choir, Raider Drone |
| **`CHORD`** | 12 | `#26–37` | Classic internal robots, VP-330 pads, `Min9`, `Dim7`, `Phryg`, Angel Choir, Whisper Ghost |
| **`HARM`** | 10 | `#38–47` | Zero-MIDI **Diatonic Harmonizers** (`Diat Min`/`Diat Maj`): Imogen Open, Gospel, Add9, Auto-Tune Bot |
| **`SONG`** | 12 | `#48–59` | Zero-MIDI **4-Chord Progression Steppers** (`1 Bar` / `2 Bars` / `2 Beats` & hands-free `Phrase`) |
| **`DIRTY`** | 10 | `#60–69` | Ripping **Hard-Sync (`Sync`)**, metallic **FM 2-Op**, Acid Pulse 18, Industrial Saw, Self Fuzz |
| **`BASS`** | 8 | `#70–77` | Phase-pure **Broadband Sub** monsters, `-7..-11 st` growlers, Reese Vocoder, Self Sub Drop |
| **`DRUM`** | 10 | `#78–87` | Tight drum talkers, `Self` breakbeat shifters, pitched Drum Resonators & Stutter Grooves |
| **`SFX`** | 12 | `#88–99` | `Self` Cylon Glitch, Alien Scramble, Metallic Bell, `1/32` Laser Chop, Dalek Transmit, Haunted Wind |

---

# 5 Signature Recipes to Dial In (or Load!)

| Sound Goal | Start Preset | Key Tweaks |
|---|---|---|
| **1. Daft Punk Funk Talkbox** | `VOCAL Daft Funk` (#6) or `DIRTY Daft Hard-Sync` (#60) | `Wave = Sync`, sweep `Pulse W` (`55–75%`), `Band W = 0.75x`, `Car Drive = 45%`, `Depth = 140%` |
| **2. 1978 BSG Cylon Commander** | `CYLON Commander Int` (#17) | `Chord = Phryg`, `Formant = -3.5 st`, `Ring Mod = 65% @ 95 Hz`, `Visor Pan = 75%` |
| **3. Imogen Heap A Cappella** | `HARM Imogen Open Min` (#38) | `Pitch Trk = Diat Min`, `Root = song key`, `Chord = Major` (open 10th), `Ensemble = Lush (65%)` |
| **4. Blade Runner Noir Chorus** | `SONG Blade Run Phrase` (#55) | `Prog = Blade Runner`, `Prog Adv = Phrase`, `Gate = -48 dB`, `Sub = 45%`, pause briefly between lines |
| **5. Industrial Drum Shredder** | `SFX Self Cylon Glitch` (#88) | Drop directly on Drum Bus (`Mode = Self`), play **`Freeze`** + **`STUTTER`** live on fills |

---

# MPC Sample Knob FX Cheat Sheet

On **MPC Sample** (Firmware 1.4.0+), Vocoder gives you 6 immediate hardware controls—no touchscreen needed:

| Knob | Normal Layer | **SHIFT** Layer |
|---|---|---|
| **Knob 1** | **`Formant`** (`-12 .. +12 st`) | **`Chord`** (`Unison` .. `Phryg`) |
| **Knob 2** | **`Root`** (`C1 .. C6`) | **`Cylon`** (`0 .. 100%` Macro!) |
| **Knob 3** | **`Mix`** (`0 .. 100%`) | **`Mode`** (`L->R`, `R->L`, `Internal`, `Self`) |

> **Instant MPC Sample Jam:** Hold **SHIFT**, turn **Knob 3** to `Internal` (or `Self` for beats!), set **Knob 1** to `Min9` or `Phryg`, and perform live sweeps with **SHIFT + Knob 2 (`Cylon`)** and **Knob 1 (`Formant`)**!

---

# Troubleshooting Checklist

| Symptom | Root Cause & 10-Second Fix |
|---|---|
| **I still hear my raw vocal in `L->R` mode** | Check track **Output** is `Submix 1` (NOT `Out 1,2` + Send), pan **`L50`/`R50`**, remove pre-submix vocal reverb, verify `Mix = 100%` and `Sib Mode = Noise`. |
| **Vocoding sounds dull / words aren't clear** | Your carrier lacks upper harmonics. Raise **`Car Drive`** (`35–60%`), boost **`Depth`** (`130%`) and **`Tilt`** (`+3 dB`), or sweep **`CLARITY`** macro. |
| **Room hiss triggers sound during pauses** | Raise **`Gate`** on `FX & MOD` from `-60 dB` toward `-45 dB` until silence between words is clean. |
| **`Phrase` chord stepper skips or doesn't advance** | Adjust **`Gate`** to sit just above your room floor (`-50` to `-42 dB`) and leave a brief `≥120 ms` breath gap between phrases. |
| **Macro didn't reset after old project load** | Select any factory preset once to initialize a fresh `"VOCB"` baseline (saved automatically from then on). |

---

<!-- _class: lead -->
![bg](../assets/bg_vocoder.png)

<div class="tag">GRADUATION CHALLENGE</div>

# By Your Command.

1. Record an 8-bar vocal hook on **one MPC audio track** using **`HARM Imogen Open Min`** (#38) or **`SONG Blade Run Phrase`** (#55).
2. Drop a second instance in **`Self`** mode on your drum bus (**`DRUM Self Shifter`** #80).
3. Automate **`CYLON`**, **`VP CHORUS`**, and **`STUTTER`** from the **`MACROS`** tab over your chorus transition.

*Full technical specs & 16-band frequency table: `plugins/Vocoder/doc/MANUAL.md`*
