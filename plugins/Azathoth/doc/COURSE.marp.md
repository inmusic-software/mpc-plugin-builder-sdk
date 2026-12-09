---
marp: true
theme: default
paginate: true
size: 16:9
backgroundColor: "#101217"
color: "#f4f1ea"
footer: "PhilippeBack — Azathoth v1.0.0 Masterclass · 1-Slot Mastering & Bus Processor for Akai MPC"
style: |
  section {
    font-family: 'Segoe UI', 'Titillium Web', 'Roboto', system-ui, sans-serif;
    background-color: #101217;
    color: #f4f1ea;
    padding: 42px 54px;
    font-size: 22px;
    line-height: 1.38;
  }
  h1 {
    color: #ffffff;
    font-size: 42px;
    letter-spacing: 0.03em;
    border-bottom: 3px solid #ff9a1f;
    padding-bottom: 10px;
    margin-top: 0;
    margin-bottom: 16px;
  }
  h2 {
    color: #28d7f0;
    font-size: 28px;
    letter-spacing: 0.02em;
    margin-top: 0;
    margin-bottom: 14px;
  }
  h3 {
    color: #ff9a1f;
    font-size: 22px;
    margin: 8px 0 6px 0;
  }
  strong {
    color: #ffffff;
  }
  em {
    color: #28d7f0;
    font-style: normal;
  }
  code {
    background: #1a1e28 !important;
    color: #28d7f0 !important;
    padding: 2px 7px;
    border-radius: 4px;
    font-size: 0.87em;
    border: 1px solid #384052 !important;
  }
  pre {
    background: #0b0d12 !important;
    border: 1px solid #353d4e !important;
    border-left: 4px solid #ff9a1f !important;
    border-radius: 6px;
    padding: 14px 18px;
    font-size: 16px;
    line-height: 1.32;
    color: #e8ecf4 !important;
  }
  pre code {
    background: transparent !important;
    border: none !important;
    color: #e8ecf4 !important;
    padding: 0;
  }
  /* Bulletproof Obsidian/Bone dark tables — overrides Marp default GitHub white rows */
  table {
    display: table !important;
    width: 100% !important;
    border-collapse: collapse;
    font-size: 17.5px;
    margin-top: 8px;
    background-color: #171a22 !important;
    border: 1px solid #3a4152 !important;
  }
  table thead,
  table tbody {
    background-color: #171a22 !important;
  }
  table tr {
    background-color: #171a22 !important;
    border-top: 1px solid #2e3442 !important;
  }
  table tr:nth-child(2n) {
    background-color: #1e222d !important;
  }
  table th {
    background-color: #232836 !important;
    color: #ff9a1f !important;
    text-align: left;
    padding: 8px 10px;
    border: 1px solid #3e4658 !important;
    border-bottom: 2px solid #28d7f0 !important;
  }
  table td {
    background-color: #171a22 !important;
    padding: 7px 10px;
    border: 1px solid #2e3442 !important;
    color: #f4f1ea !important;
  }
  table tbody tr:nth-child(even) td {
    background-color: #1e222d !important;
  }
  table td strong {
    color: #ffffff !important;
  }
  table td code {
    background: #10131a !important;
    color: #28d7f0 !important;
    border: 1px solid #3a4254 !important;
  }
  blockquote {
    background: rgba(40, 215, 240, 0.10);
    border-left: 4px solid #28d7f0;
    border-radius: 4px;
    padding: 12px 18px;
    margin: 12px 0;
    color: #eef6fa;
  }
  .warn-box {
    background: rgba(255, 52, 72, 0.13);
    border-left: 4px solid #ff3448;
    border-radius: 4px;
    padding: 12px 18px;
    margin: 12px 0;
    color: #ffecef;
  }
  .cols {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 26px;
    align-items: start;
  }
  .cols-3 {
    display: grid;
    grid-template-columns: 1fr 1fr 1fr;
    gap: 20px;
    align-items: start;
  }
  .card {
    background: #181c25;
    border: 1px solid #3a4152;
    border-top: 3px solid #ff9a1f;
    border-radius: 8px;
    padding: 15px 19px;
  }
  .card-cyan {
    background: #181c25;
    border: 1px solid #3a4152;
    border-top: 3px solid #28d7f0;
    border-radius: 8px;
    padding: 15px 19px;
  }
  .card-green {
    background: #181c25;
    border: 1px solid #3a4152;
    border-top: 3px solid #2ce67a;
    border-radius: 8px;
    padding: 15px 19px;
  }
  .tag {
    display: inline-block;
    align-self: flex-start;
    background: #ff9a1f;
    color: #101217;
    font-weight: 800;
    font-size: 14px;
    letter-spacing: 0.12em;
    padding: 4px 12px;
    border-radius: 4px;
    margin-bottom: 10px;
  }
  .tag-cyan {
    display: inline-block;
    align-self: flex-start;
    background: #28d7f0;
    color: #101217;
    font-weight: 800;
    font-size: 14px;
    letter-spacing: 0.12em;
    padding: 4px 12px;
    border-radius: 4px;
    margin-bottom: 10px;
  }
  .tag-green {
    display: inline-block;
    align-self: flex-start;
    background: #2ce67a;
    color: #101217;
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
    border-bottom: 4px solid #ff9a1f;
    padding-bottom: 14px;
  }
  section.section-title {
    display: flex;
    flex-direction: column;
    justify-content: center;
  }
  section.section-title h1 {
    font-size: 50px;
    border-bottom: none;
  }
  img {
    border-radius: 8px;
    border: 2px solid #3a4152;
  }
  section.compact table {
    font-size: 14.5px;
    margin-top: 4px;
  }
  section.compact table th,
  section.compact table td {
    padding: 4px 8px;
    line-height: 1.24;
  }
  section.compact p {
    margin: 4px 0 8px 0;
    font-size: 18px;
  }
  section.img-slide {
    font-size: 19px;
    line-height: 1.32;
  }
  section.img-slide p {
    margin: 2px 0 8px 0;
  }
  section.img-slide ul {
    margin: 6px 0 0 0;
  }
  section.img-slide li {
    margin-bottom: 4px;
  }
  section.tight {
    font-size: 19.5px;
    line-height: 1.3;
  }
  section.tight .card,
  section.tight .card-cyan {
    padding: 12px 16px;
  }
  section.tight ol,
  section.tight ul {
    margin: 4px 0;
    padding-left: 22px;
  }
  section.tight li {
    margin-bottom: 4px;
  }
  section.tight blockquote {
    padding: 8px 14px;
    margin: 10px 0 0 0;
    font-size: 17.5px;
  }
  footer {
    color: #9ba3b4;
    font-size: 13px;
  }
  section::after {
    color: #28d7f0;
    font-weight: 700;
  }
---

<!-- _class: lead -->
![bg opacity:0.28](../assets/bg_master.jpg)

<div class="tag">STANDALONE MASTERING ACADEMY · v1.0.0</div>

# AZATHOTH MASTERCLASS
## 1-Slot Mastering & Bus Processor for Akai MPC & MPC Sample

**Mastering-Safe Auto-Gain · Pultec EQP-1A / MEQ-5 · Pre-Emphasized Permalloy Iron · Phase-Aligned Elliptical Mono-Maker · Side Glue & Dynamic Air · -0.3 dBFS Safety Clipper**

*By PhilippeBack · UID `AZTH` · 12 RMS-Calibrated Presets · 0-Sample Latency · ~0.5% Desktop CPU*

---

# Course Roadmap — 7 Hands-On Modules

1. **Mission Briefing & Installation** — Solving the 4 standalone MPC mastering bottlenecks in **1 insert slot**
2. **End-to-End Signal Flow & Gain Staging** — Mastering-Safe `-18 dBFS` **Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`)
3. **The Nuclear Core: Pultec EQP-1A / MEQ-5 & Permalloy Iron** — Sub weight without mud + bass-weighted 1st-order **ADAA** harmonics
4. **The Orbiting Halo: Zero-Phase M/S Enhancer** — `0.003°` **Elliptical Mono-Maker**, **Side Glue**, **Dynamic Air**, and **Trans/Sust Width**
5. **The `MASTER` Console & Bidirectional Macros** — Live Q-Link performance (`WEIGHT / SPACE / IRON / MIX`), **3 Voicings**, **3 Live Meters**, and **Audition Matrix**
6. **Strategic Placement & Psychoacoustic Guardrails** — Master Bus vs Drum/Synth/Bass Submixes, `DELTA` checking & ear-fatigue defense
7. **The 12 RMS-Calibrated Presets, MPC Sample Knob FX, Lab Recipes & Troubleshooting**

> **Core Metaphor:** *The immovable nuclear core locked dead-center (`Mono-Maker` + `Pultec Low` + `Permalloy Iron`) with the outer field orbiting wide around it (`Sustain Width` + `Side Glue` + `Dynamic Air`).*

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_master.jpg)

<div class="tag">MODULE 1</div>

# Mission Briefing & Setup

---

# Why Azathoth Exists on Standalone MPC

Standalone Akai MPC tracks and master buses give you only **4 insert slots**. Commercial psychoacoustic & Pultec bundles burn **2 slots**, bloat storage to **43+ MB**, require online DRM activation, and still skip essential mastering safeguards:

| Standalone MPC Bottleneck | How Azathoth Solves It |
|---|---|
| **4-Insert-Slot Tax** | Unites **EQP-1A/MEQ-5 → Permalloy Iron → M/S Enhancer → Safety Clipper** in **1 slot** (with independent `EQP Active` & `Enh Active` bypasses) |
| **Gain-Staging Drift** | Built-in **-18 dBFS RMS Input Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`) puts every preset in its nonlinear sweet spot |
| **Low-End Phase Smear** | **Elliptical Mono-Maker** pairs an LR2 Side HPF with an exact Mid All-Pass (**`0.003°`** error) and true hard bypass at `20 Hz` |
| **Zero-Dependency Sovereignty** | **228 KB arm32 / 273 KB arm64**, `0.49%` desktop CPU (`~1.5–3%` ARMv7), zero latency, zero cloud activation |

---

# Installation & Hardware Requirements

<div class="cols">
<div class="card">

### Standalone Akai MPC
*(MPC X, X SE, Live, Live II, Live III, One, One+, Key 61, Key 37, Force, XL)*
1. Confirm **MPC OS 3.10.1+** (*Preferences → Info*).
2. Enable **Preferences → Enhancements (Beta) → Enable Enhancements** + **External Plugin Support**.
3. Copy `PhilippeBack - VST - Azathoth/` into `<drive>/VST2 Plugins/` (or deploy over network with `tools/mpc_remote.py`).
4. Restart MPC → load **Azathoth** under **External Plugins** on your **Master Bus** or **Submix**.

</div>
<div class="card-cyan">

### Akai MPC Sample (Knob FX)
1. Confirm **Firmware v1.4.0+**.
2. Enable **MIDI Config → Dev Enhancements (Beta)** → **Custom Plug-In Support**.
3. Enter **Project → SD Card Access**, copy `PhilippeBack - VST - Azathoth/` into `<SD>/VST2 Plugins/`, **safely eject**, then exit SD Card Access.
4. Load at bottom of **FX Select** (Knob FX / Input FX) — boots directly into **`MST_Open`** with 6 hardware knobs!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_utility.jpg)

<div class="tag-cyan">MODULE 2</div>

# Signal Flow & Mastering-Safe Auto-Gain

---

# Inside the 9-Stage Signal Chain

```text
Stereo In (L, R) ─┬────────────────────────────► [Dry Tap] ──────────────────────────────────────────┐
                  ▼                                                                                  │
  [1. Mastering-Safe Auto-Gain]  (-18 dBFS RMS, 30 Hz Det HPF, -1 dBFS Peak Guard, -48 dBFS Freeze) │
                  ▼                                                                                  │
  [2. Pultec EQP-1A + MEQ-5 Hybrid EQ]  (Sub HPF -> Low Trick -> Mid Sculpt -> High Boost + Atten)  │
                  ▼                                                        ◄── (EQP Active Bypass)   │
  [3. Pre-Emphasized Permalloy Iron Drive] (105 Hz Pre -> 1st-Order ADAA -> -105 Hz De -> 12Hz DC)   │
                  ▼                                                                                  │
  [4. Zero-Phase M/S Side Space] (Side Glue -> Dynamic Air -> Trans/Sust Width) ◄─ (Enh Active)      │
                  ▼                                                                                  │
  [Optional Match Out (1 / AutoGain)] ──► [5. Phase-Coherent Parallel Dry/Wet Mix] ◄─────────────────┘
                  ▼
  [6. Phase-Aligned Elliptical Mono-Maker] (20 Hz = True Hard Bypass | LR2 Side HPF + Mid 1st APF)
                  ▼
  [7. Output Trim (Param 0)] ─► [8. Safety Clipper (-0.3 dBFS)] ─► [9. Audition Matrix] ─► Out
```

> **Engineering Detail:** `Mono-Maker` runs **after** the parallel Dry/Wet mix (fade-bypassed at `Mix = 0%`). That keeps parallel buses (`BUS_Drums`, `FX_Smash`) **100% phase-coherent** with zero low-end cancellation!

---

# Why Input Auto-Gain Is Essential (And the 80 Hz Trap)

**Iron Drive**, **Side Glue**, and **Dynamic Air** are nonlinear. Hitting Azathoth at `-24 dBFS` vs `-6 dBFS` breaks preset calibration completely.

<div class="cols">
<div class="card-green">

### Mastering-Safe Ballistics
- **Target Reference:** `-18.0 dBFS RMS` (`0 VU`)
- **Slow Macro Tracking:** `300 ms` RMS window + `1.5 s` attack / `2.5 s` release — tracks across bars, **never pumps kicks or transients**!
- **Silence Freeze (`-48 dBFS`):** Intros, breakdowns, and stops never ramp up the noise floor.
- **30 Hz HPF + `-1.0 dBFS` Peak Guard:** Defeats the classic **80 Hz detector trap** where sparse 50 Hz 808/psy breakdowns fool a high-passed detector into slamming the sub into clipping!

</div>
<div class="card">

### The Pro `AUTO → LOCK` Workflow
1. Tap **`AUTO`** (green) and keep **`MATCH OUT`** lit (cyan) on Page 1.
2. Play **2 bars of the loudest drop**.
3. Watch the **7-LED Calibration Bar** settle on green **`0 VU`** (amber left = padding down, cyan right = lifting up, red leftmost = `CLIP!` > `-0.5 dBFS`).
4. Tap **`LOCK`** (solid amber) — your macro dynamics and quiet-breakdown-to-drop impact stay **100% untouched**!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_sculpt.jpg)

<div class="tag">MODULE 3</div>

# The Nuclear Core: Pultec EQP & Permalloy Iron

---

<!-- _class: img-slide -->
# Page 2 (`SCULPT`) — Rows 1 & 2: EQP-1A, MEQ-5 & Iron

![h:385 center](sculpt_preview.png)

- **Row 1 (`EQP LO`):** `Low Boost` (`0..+8 dB`) · `Low Atten` (`0..8 dB`) · `Low Freq` (`20/30/60/100 Hz`) · `Mid Sculpt` (`±6 dB`)
- **Row 2 (`EQP HI`):** `High Boost` (`0..+8 dB`) · `High Q` (`Broad/Med/Tight`) · `High Atten` (`0..8 dB`) · `Iron Drive` (`0–100%`)

---

# The Legendary Pultec Low Trick & MEQ-5 Mid Sculpt

<div class="cols">
<div class="card">

### Simultaneous Boost + Atten (`EQP-1A` Trick)
In analog passive Pultec networks, the boost and attenuation curves sit at **offset corner frequencies**—pushing both does *not* cancel out!
- **Measured on Azathoth** (`Low Boost +4.0`, `Low Atten 3.5 @ 60 Hz`):
  - **`55 Hz` Sub/Kick:** **`+2.53 dB`** tight, authoritative punch
  - **`170 Hz` Low-Mid:** **`-2.58 dB`** surgical mud carve
  - **`1 kHz` Reference:** **`-0.16 dB`** untouched clarity
- **Pure Atten (`Boost 0 / Atten 2..4 @ 100 Hz`):** Smoothly clears muddy synth pads and reverb returns!

</div>
<div class="card-cyan">

### MEQ-5 Proportional-Q Mid & EQP High Band
- **`Mid Sculpt` (`±6 dB`) + `Mid Freq` (`200..4000 Hz`, `UTILITY`):** Broad, musical Q on subtle `±1 dB` master nudges; tightens gracefully on deeper cuts/boosts to tame boxy `320–450 Hz` or forward `2–4 kHz` snares.
- **`High Boost` (`3..16 kHz`) + `High Q`:** Add open silk (`Broad`) or targeted presence (`Tight`).
- **`High Atten` (`0..8 dB`):** Dedicated silky high-shelf roll-off (`8.5–12 kHz` per Voicing) to polish harsh cymbals or emulate vintage SP-1200/tape warmth!

</div>
</div>

---

<!-- _class: tight -->
# Pre-Emphasized Permalloy Iron Drive (Zero-Fizz Warmth)

Ordinary full-band saturators turn hi-hats into digital fizz long before bass thickens. Azathoth combines **Frequency-Dependent Pre/De-Emphasis** with **1st-Order ADAA**:

<div class="cols">
<div class="card">

### How the Permalloy Core Works
1. **`+5.5..+7.5 dB` Pre-Emphasis @ `105 Hz`** pushes sub/kick energy into saturation early.
2. **Asymmetric ADAA Saturator** `u / sqrt(1 + u²)` (`F1(u) = sqrt(1 + u²) - 1`): zero aliasing, single hardware `vsqrt` on ARMv7.
3. **Inverse `-105 Hz` De-Emphasis** pulls the fundamental back down—leaving **generated `120 Hz` (2nd) & `180 Hz` (3rd) harmonics above `105 Hz`** intact!
4. **Linked Push Trim:** Compensates RMS so Iron adds **analog weight, not fake loudness**.

</div>
<div class="card-cyan">

### Measured DFT Harmonic Proof (`60% Iron`)

| Test Frequency | 2nd Harmonic | 3rd Harmonic | Sonic Result |
|---|---:|---:|---|
| **`60 Hz` Sub/Kick** | **`-19.8 dB`** | **`-13.8 dB`** | Rich analog growl that translates on laptops & headphones |
| **`4 kHz` Hi-Hats** | `-23.7 dB` | `-27.1 dB` | **`+13.3 dB` cleaner highs** — silky, zero brittle fizz! |

> **Why no separate Sub-Harmonic Exciter?** Pre-emphasized Iron already synthesizes clean 2nd/3rd bass harmonics without crossover phase shift or mud!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_sculpt.jpg)

<div class="tag-cyan">MODULE 4</div>

# The Orbiting Halo: Zero-Phase M/S Enhancer

---

# Phase-Aligned Elliptical Mono-Maker (`SCULPT` Row 3)

A naive high-pass filter on the Side (`S`) channel rotates `S` phase relative to Mid (`M`), smearing low-mid stereo imaging around the cutoff.

<div class="cols">
<div class="card-cyan">

### Exact Bilinear Phase Lock (`0.003°` Error!)
- **Side (`S`)**: 12 dB/oct Linkwitz-Riley HPF (`Q = 0.5`, zero resonant bump).
- **Mid (`M`)**: Exact phase-matched 1st-order bilinear All-Pass `H(z) = (c - z⁻¹)/(1 - c·z⁻¹)`.
- **Measured M/S Phase Error (`120..1000 Hz`):** **`≤ 0.003°`**!
- **Measured `50 Hz` Side Collapse (`@ 120 Hz`):** **`-16.6 dB`**!

</div>
<div class="card">

### True Hard Bypass at `20 Hz` (`Off`)
- Even an all-pass rotates Mid kick/bass phase slightly (which can nudge crest factor by `+1–2 dB` on ultra-tight psytrance kick/bass pairs).
- Turning **`Mono-Maker`** down to **`Off` (`20 Hz`)** engages a **true hard bypass** of both Side HPF and Mid All-Pass (**`7.4 × 10⁻⁹` residual** — zero phase rotation!).

</div>
</div>

> **Lab 1 (60 Seconds):** Tap **`SIDE`** in the Page 1 Audition Matrix, then sweep **`Mono-Maker`** (`SCULPT` Row 3) from `Off` up to `140 Hz`. Stop the exact moment sub-bass rumble disappears from the Side channel, then tap **`STEREO`**!

---

# Side Glue, Dynamic Air & Transient/Sustain Width

<div class="cols-3">
<div class="card">

### `Side Glue` (`0–6 dB`)
- Soft-knee RMS/peak feed-forward compressor **strictly on Side (`S`)**.
- Program-dependent release (`80 / 280 ms`) + unity **`0.72 dB/dB`** auto-makeup lifts quiet reverb & pad tails forward while taming wild stereo spikes.
- Drives the live **Side Glue GR** meter on Page 1.

</div>
<div class="card-cyan">

### `Dynamic Air` (`0..+6 dB`)
- Selectable `5 / 8 / 10 / 12 / 16 kHz` parallel high-shelf **strictly on Side (`S`)**.
- Fast **`5 kHz` HF de-harshing detector** ducks the boost automatically on loud cymbal/sibilance hits while keeping quiet passages shimmering wide and open!

</div>
<div class="card-green">

### `Trans` vs `Sust Width`
- Dual envelope follower (`2/25 ms` vs `30/200 ms`) with **6–10 ms slew-rate limiter** (zero flutter even at 145 BPM!).
- Pull **`Trans Width`** (`70–95%`) to lock kick/snare snap center while pushing **`Sust Width`** (`115–160%`) to bloom pads & reverbs wide!

</div>
</div>

---

<!-- _class: section-title -->
![bg opacity:0.32](../assets/bg_master.jpg)

<div class="tag">MODULE 5</div>

# The `MASTER` Console, Macros & Live Telemetry

---

<!-- _class: img-slide -->
# Command Center Anatomy (`MASTER` Tab — Page 1)

![h:385 center](master_preview.png)

- **High-Contrast Anti-Smudge Design:** Matte obsidian steel + bone-white labels + thick luminous LED segments built specifically for glossy 7-inch MPC touchscreens under studio lights.
- **Zero Menu Diving:** Every critical mastering switch (`Voicing`, `Audition`, `Auto-Gain`, `Match Out`) is a single-tap backlit hardware button right above the 3 live telemetry meters!

---

# Bidirectional Bank 0 Macros (Live `SCULPT` Projection!)

All 3 performance macros default to **`100%`** (exact center detent = exact preset) and **project live onto `SCULPT` knobs** (persisted in an `"AZTB"` baseline chunk):

| Q-Link | Macro | Turn Left (`100% → 0%`) | Turn Right (`100% → 200%`) | `SCULPT` Knobs Moved Live |
|---|---|---|---|---|
| **Q1** | **`WEIGHT`** | Strips Pultec Low Boost/Atten cleanly to `0 dB` | Pushes deep Pultec low-end punch & tight dip | `Low Boost`, `Low Atten` |
| **Q2** | **`SPACE`** | Collapses stereo field cleanly to **100% true mono** (`-176 dBFS` Side!) | Blooms wide holographic halo (**`+4.5 dB` Side lift**!) | `Sust Width`, `Trans Width`, `Side Glue`, `Dynamic Air` |
| **Q3** | **`IRON`** | Strips Permalloy saturation & Air crystal-clean | Drives warm bass-weighted Permalloy grit + open Air | `Iron Drive`, `Dynamic Air` |
| **Q4** | **`MIX`** | `0%` true dry bypass | `100%` full processed mastering chain (`65–85%` for parallel drum/smash!) | `Mix` *(shared with `SCULPT`)* |

> **Non-Destructive Guarantee:** Sweep `WEIGHT`, `SPACE`, and `IRON` anywhere live — returning to `100%` restores every `SCULPT` knob with **`0.000000` error**, and manual edits on `SCULPT` back-solve cleanly into your baseline!

---

# The 3 Gain-Matched Voicing Circuits & Audition Matrix

<div class="cols">
<div class="card">

### 3 Calibrated Voicings (`0.05 dB` Spread!)
Flip live on Page 1 with zero volume jump:
- **`MASTER` (Cyan):** Ultra-wide Q (`0.72`), `12 kHz` High Atten, subtle Iron bias (`0.10`), smooth `30 ms` Side Glue.
- **`IRON` (Amber):** Tighter console dip (`0.90`), warm `8.5 kHz` High Atten, rich Permalloy 2nd-harmonic bias (`0.30`), `18 ms` Side Glue.
- **`CLUB` (Green):** Laser low-mid carve (`1.05`), punchy `8 ms` Side Glue (`2.6:1`), fast `6 ms` transient slew for club PAs & psytrance!

</div>
<div class="card-cyan">

### 5-Way Audition Matrix (One-Tap Monitoring)
- **`STEREO` (Cyan):** Normal mastering output.
- **`MONO` (Amber):** Instant `L+R` sum — snaps **Phase Correlation** to `+1.0` for mono compatibility checks.
- **`MID` (Amber):** Solos center spine (kick, bass, vocal, snare).
- **`SIDE` (Cyan):** Headphone-friendly mono audition of Side (`L-R`) — surgically dial `Mono-Maker`, `Side Glue`, and `Dynamic Air`.
- **`DELTA` (Crimson):** Outputs `Wet - Dry` — hear *only* the harmonics, EQ, and spatial halo you injected!

</div>
</div>

---

<!-- _class: img-slide -->
# Page 3 (`UTILITY`) — Fine Frequencies, Bypasses & Safety

![h:385 center](utility_preview.png)

- **Row 1 (`TONE`):** `Sub HPF` (`Off..120 Hz` pre-EQP rumble filter) · `Mid Freq` (`200..4000 Hz`) · `High Freq` (`3..16 kHz`) · `Safety Clip` (`-0.3 dBFS` ceiling, linear below `-2.16 dBFS`!)
- **Row 2 (`STAGE`):** Independent clickless **`EQP Active`** (EQP + Iron) and **`Enh Active`** (M/S Enhancer) toggles for surgical A/B checks · `Auto-Gain` · `Match Out`

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_master.jpg)

<div class="tag-green">MODULE 6</div>

# Strategic Placement & Psychoacoustic Guardrails

---

# Where to Place Azathoth in Your MPC Mix

| Placement | Insert Slot | Recommended Presets | Strategic Goal |
|---|---|---|---|
| **1. Master Bus** *(Primary)* | Slot 3 or 4 *(after surgical EQ/comp, before brickwall limiter)* | `MST_Open`, `MST_Iron`, `PSY_Laser`, `PSY_Wide` | Final analog glue, phase-locked club low end, open stereo sheen, `-0.3 dBFS` safety ceiling |
| **2. Drum Bus** | Submix Slot 1–2 | `BUS_Drums`, `HH_SP1200`, `FX_Smash` | Kick punch (`+4.5 / 3.5 @ 60 Hz`), centered snare snap (`Trans 80%`), wide glued cymbal/room tails (`85%` parallel mix) |
| **3. Synth / FX Bus** | Submix Slot 1–2 | `BUS_Synths`, `SYN_Tape_80s`, `PSY_Wide` | Carve low-mid mud (`Low Atten 2.0 @ 100 Hz`, `180 Hz` Mono-Maker) while wrapping wide airy synth halos around the center |
| **4. Bass / 808 Bus** | Track / Submix | `BUS_Bass`, `PSY_Laser` | Lock sub dead-center (`140–220 Hz` Mono-Maker) + Permalloy Iron 2nd/3rd harmonics so 808s cut through phones & club rigs |

---

# Crucial Operational Guardrail: Defeating Ear Adaptation

<div class="warn-box">

**Psychoacoustic Warning:** Our brains adapt within seconds to added brightness, width, and upper harmonics. Without strict level-matched A/B discipline, it is remarkably easy to over-process a master bus!

</div>

### The 3-Step Mastering Sanity Check
1. **Keep `MATCH OUT` Lit (Cyan) & Lock Auto-Gain (`LOCK`)**: Ensures every A/B comparison happens at **exact equal perceived loudness** — never fooled by "+2 dB sounds better."
2. **Bypass Test (`EQP Active` / `Enh Active` or MPC Insert Bypass)**: Toggle Azathoth off after 2 minutes of tweaking. **If the dry mix suddenly sounds tiny, dull, or fatiguing, you pushed `IRON` or `Dynamic Air` too far** — pull both back by 15–20%.
3. **The `DELTA` + `MONO` Check**:
   - Tap **`DELTA`**: Listen for crisp, musical tonal lift — not harsh buzzing or pumping mud.
   - Tap **`MONO`**: Confirm your kick, snare, and lead vocal stay rock-solid and **Phase Correlation** stays comfortably positive (`> +0.3`).

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_master.jpg)

<div class="tag">MODULE 7</div>

# The 12 Calibrated Presets, MPC Sample & Labs

---

<!-- _class: compact -->
# 12 RMS-Calibrated Presets (`0.10 dB` Spread)

All 12 programs are calibrated via `calibrate_presets.py` to **-14.0 dBFS unity (`-14.04..-13.94 dBFS`)**, peaks `< -1.46 dBFS`, and `-200.0 dBFS` silence floors:

| # | Preset | Voicing | Key Signature | Best Role |
|---:|---|---|---|---|
| **0** | **`MST_Open`** *(MPC Sample Default)* | `MASTER` | `+1.5/0.5 @ 60`, `10%` Iron, `80 Hz` Mono, `+2.5 dB` Air | Transparent mastering glass sheen |
| **1** | **`INIT_Flat`** | `MASTER` | All `0 dB`, `Mono-Maker Off`, `Auto-Gain Off` | True null (`-166 dBFS` in `DELTA`) starting template |
| **2** | **`MST_Iron`** | `IRON` | `+2.5/1.5 @ 60`, `35%` Iron, `100 Hz` Mono, `2.5 dB` Glue | Heavy analog console cohesion |
| **3** | **`PSY_Laser`** | `CLUB` | `+4.0/3.5 @ 60`, `-1.5 @ 320`, `140 Hz` Mono, `85/120%` | Rolling 16th psytrance bassline clarity |
| **4** | **`PSY_Wide`** | `CLUB` | `160 Hz` Mono, `145%` Sust, `3.5 dB` Glue, `+3.5 @ 16k` | Massive 3D psychedelic leads, zaps & tails |
| **5** | **`BUS_Drums`** | `IRON` | `+4.5/3.5 @ 60`, `40%` Iron, `80/115%`, **`85%` Mix** | Snappy centered drums + wide room shimmer |
| **6** | **`BUS_Bass`** | `CLUB` | `+3.0/1.5 @ 60`, `45%` Iron, `220 Hz` Mono, `70/85%` | Laser-tight mono bass + 2nd-harmonic growl |
| **7** | **`BUS_Synths`** | `MASTER` | `45 Hz` HPF, `0/2.0 @ 100`, `180 Hz` Mono, `140%` Sust | Carves mud & wraps airy synth halo around mix |
| **8** | **`HH_SP1200`** | `IRON` | `+4.0/2.0 @ 100`, `3.5 dB` Hi Atten, `60%` Iron grit | Dusty boom-bap knock with rolled-off vintage highs |
| **9** | **`SYN_Tape_80s`** | `IRON` | `+3.0/1.5 @ 60`, `45%` Iron, `90 Hz` Mono, `125%` Sust | Warm neon synthwave sheen & glued tails |
| **10** | **`FX_Smash`** | `IRON` | `85%` Iron, `5.0 dB` Glue, `135%` Sust, **`65%` Mix** | Parallel industrial / darkpsy bus destruction |
| **11** | **`UTL_Mono_Check`** | `MASTER` | `Audition = Mono`, EQP & Enh bypassed, Clip Off | Zero-coloration mono & phase verification |

---

# Hands-On Mastering Labs & MPC Sample Knob FX

<div class="cols">
<div class="card">

### 3 Quick Studio Labs on Your MPC
- **Lab A — 2-Minute Master Polish:** Insert Azathoth on Master Slot 4 → load **`MST_Open`** → play drop in `AUTO`, tap **`LOCK`** → tap **`SIDE`**, tune `Mono-Maker` to `90–120 Hz` → tap **`STEREO`** → nudge `WEIGHT` / `SPACE` / `IRON` within `85–125%`.
- **Lab B — Parallel Drum Smash:** Insert on Drum Submix → load **`BUS_Drums`** → watch `SPACE` pull transients tight while cymbals bloom wide, or crank **`IRON`** to `160%` for punchy Permalloy snap!
- **Lab C — Instant Live Breakdown Automation:** Automate **`SPACE`** down to **`20%`** across a 4-bar buildup, then snap **`SPACE`** to **`150%`** on the drop!

</div>
<div class="card-cyan">

### MPC Sample Knob FX Cheat Sheet
*(Firmware v1.4.0+ · Loads `MST_Open` automatically)*

| Knob | Normal Layer | **SHIFT** Layer |
|---|---|---|
| **Knob 1** | **`Weight`** (`WEIGHT` 0–200%) | **`Voicing`** (`MASTER/IRON/CLUB`) |
| **Knob 2** | **`Space`** (`SPACE` 0–200%) | **`MonoHz`** (`Mono-Maker` Off..300) |
| **Knob 3** | **`Iron`** (`IRON` 0–200%) | **`Mix`** (`Dry/Wet` 0–100%) |

> **Remember:** `SPACE` operates on stereo content (`L - R`) — try it on stereo drum loops, pads, or your main mix!

</div>
</div>

---

# Troubleshooting & Quick Diagnostics

| Symptom | Root Cause & Instant Fix |
|---|---|
| **Mix sounds weirdly thin, hollow, or quiet** | Left **`AUDITION MATRIX`** on `SIDE` or `DELTA`. Tap **`STEREO`** in the top-right header of Page 1. |
| **`SPACE` seems subtle on a single track** | Check if the source is strictly mono (`L == R`, so `S = 0`). Test on a stereo loop/bus — `0%` collapses to mono (`-176 dBFS` Side) and `200%` lifts Side `+4.5 dB` while moving `SCULPT` knobs live! |
| **Quiet breakdown rises in volume unexpectedly** | `Auto-Gain` is in `AUTO` with `Match Out = Off`. Keep **`MATCH OUT`** lit (cyan), or play 2 bars of the drop and tap **`LOCK`**. |
| **Tightly phase-aligned psy kick/bass peaks rise slightly** | All-pass phase rotation from `Mono-Maker`. Turn **`Mono-Maker`** all the way down to **`Off` (`20 Hz`)** for true bit-exact hard bypass. |
| **Plugin hidden on MPC after deploy** | Verify **MPC OS 3.10.1+**, enable **Preferences → Enhancements (Beta) → External Plugin Support**, restart MPC. If a removable SD card is mounted `noexec`, install on internal storage (`az01-internal-sd`). |

---

<!-- _class: lead -->
![bg opacity:0.28](../assets/bg_sculpt.jpg)

<div class="tag-cyan">AZATHOTH v1.0.0 · MASTERING READY</div>

# Nuclear Core Locked. Halo Wide Open.

- **1-Slot Consolidation:** Auto-Gain → Pultec EQP/MEQ → Pre-Emphasized ADAA Iron → M/S Enhancer → `-0.3 dBFS` Safety Clipper
- **Measured Precision:** `0.003°` Mono-Maker M/S phase lock · `0.05 dB` Voicing match · `0.10 dB` RMS preset spread · `0.49%` desktop CPU
- **Non-Destructive Bidirectional Macros:** `WEIGHT / SPACE / IRON` project live onto `SCULPT` knobs with `0.000000` round-trip (`"AZTB"`)
- **Zero-Latency & Zero-DRM:** Built natively for standalone Akai MPC (`arm32` + `arm64`) & MPC Sample Knob FX

*Reference: `plugins/Azathoth/doc/MANUAL.md` · `plugins/Azathoth/README.md` · `plugins/Azathoth/bin/calibrate_presets.py`*
