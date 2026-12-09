---
marp: true
theme: default
paginate: true
size: 16:9
backgroundColor: "#101217"
color: "#f4f1ea"
footer: "PhilippeBack — Azathoth v1.1.0 Masterclass · 1-Slot Mastering & Bus Processor for Akai MPC"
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

<div class="tag">STANDALONE MASTERING ACADEMY · v1.1.0</div>

# AZATHOTH MASTERCLASS
## 1-Slot Mastering & Bus Processor for Akai MPC & MPC Sample

**Input L/R & Phase · Persistent-LOCK Auto-Gain · Pultec EQP-1A / MEQ-5 + High LPF · Permalloy Iron · Elliptical Mono-Maker · Bus Punch Glue · Safety Clipper + Clip LED**

*By PhilippeBack · UID `AZTH` · 18 RMS-Calibrated Presets · 0-Sample Latency · ~0.6% Desktop CPU*

---

# Course Roadmap — 7 Hands-On Modules

1. **Mission Briefing & Installation** — Solving the 4 standalone MPC mastering bottlenecks in **1 insert slot**
2. **End-to-End Signal Flow & Gain Staging** — Input `L/R Balance` & `Phase Inv` + persistent-`LOCK` `-18 dBFS` **Auto-Gain** (`OFF / AUTO / LOCK` + `MATCH OUT`)
3. **The Nuclear Core: Pultec EQP-1A / MEQ-5, High LPF & Permalloy Iron** — Sub weight without mud, anti-aliasing LPF + bass-weighted 1st-order **ADAA** harmonics
4. **The Orbiting Halo & Bus Punch Glue** — `0.003°` **Elliptical Mono-Maker**, tracked-makeup **Side Glue**, **Dynamic Air**, fast-attack **Trans/Sust Width**, and SSL-style **Punch Glue**
5. **The `MASTER` Console, Bidirectional Macros & Output Clip LED** — Live Q-Link performance (`WEIGHT / SPACE / IRON / MIX`), **3 Voicings**, **4 Live Meters**, and **Audition Matrix**
6. **Strategic Placement & Psychoacoustic Guardrails** — Master Bus vs Drum/Synth/Bass Submixes, `DELTA` checking & ear-fatigue defense
7. **The 18 RMS-Calibrated Presets, MPC Sample Knob FX, Lab Recipes & Troubleshooting**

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
| **4-Insert-Slot Tax** | Unites **Input Trim/Ø → EQP/MEQ + High LPF → Permalloy Iron → M/S Enhancer → Bus Punch Glue → Safety Clipper** in **1 slot** |
| **Gain-Staging Drift** | Built-in **-18 dBFS RMS Auto-Gain** with **persistent `LOCK`** across presets, Stop/Play, and saved MPC projects |
| **Low-End Phase Smear** | **Elliptical Mono-Maker** pairs an LR2 Side HPF with an exact Mid All-Pass (**`0.003°`** error) and true hard bypass at `20 Hz` |
| **Zero-Dependency Sovereignty** | **243 KB arm32 / 286 KB arm64**, `0.62%` desktop CPU (`~2–3.5%` ARMv7), zero latency, zero cloud activation |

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

# Inside the 10-Stage Signal Chain (v1.1.0)

```text
Stereo In ─► [0. L/R Balance (±3 dB) & Phase Inv (Off/L/R/L+R)] ─┬────► [Dry Tap] ─────────────────┐
                  ▼                                                                                │
  [1. Persistent-LOCK Auto-Gain] (-18 dBFS RMS, 30 Hz HPF, -1 dBFS Peak Guard, survives Stop/Play) │
                  ▼                                                                                │
  [2. Pultec EQP/MEQ Hybrid EQ]  (Sub HPF + High LPF 12-22k -> Low Trick -> Mid -> High) ◄─ (EQP)  │
                  ▼                                                                                │
  [3. Pre-Emphasized Permalloy Iron Drive] (105 Hz Pre -> 1st-Order ADAA -> -105 Hz De -> DC Blk)  │
                  ▼                                                                                │
  [4a. Zero-Phase M/S Side Space] (Tracked Side Glue -> Dynamic Air -> Fast Trans/Sust)  ◄─ (Enh)  │
                  ▼                                                                                │
  [4b. Mid/Master Bus Punch Glue] (90 Hz SC HPF -> 15-30 ms Atk -> Dual SSL Auto-Rel -> 1.6-2.2:1) │
                  ▼                                                                                │
  [Optional Match Out (1/AG)] ─► [5. Parallel Mix] ◄───────────────────────────────────────────────┘
                  ▼
  [6. Phase-Aligned Mono-Maker] ─► [7. Output Trim] ─► [8. Safety Clip + Clip LED] ─► [9. Audition]
```

> **Engineering Detail:** `L/R Balance` & `Phase Inv` run **before** the Dry tap (zero parallel phase cancellation), while `Mono-Maker` runs **after** parallel `Mix`!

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

### The Pro `AUTO → LOCK` Workflow (Persistent!)
1. Tap **`AUTO`** (green) and keep **`MATCH OUT`** lit (cyan) on Page 1.
2. Play **2 bars of the loudest drop** until the **7-LED Bar** hits green **`0 VU`**.
3. Tap **`LOCK`** (solid amber) — your calibrated gain is now **pinned across every preset change, MPC Stop/Play, and saved MPC project** (`"AZTB"` chunk)!
4. Browse `MST_Open`, `MST_Iron`, `PSY_Laser`, and `MST_Club_PA` freely — only tapping `AUTO` or `OFF` releases the lock!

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

# Side Glue, Dynamic Air, Fast Trans/Sust & Bus Punch Glue

<div class="cols-3">
<div class="card">

### `Side Glue` & `Dynamic Air`
- **Tracked Side Glue (`0–6 dB`):** Smoothly tracks actual average GR for cohesive tail bloom — **zero pre-boost on stereo snare hits**!
- **Dynamic Air (`5–16 kHz`):** Fast `5 kHz` de-harshing detector ducks loud cymbals while pads shimmer open.

</div>
<div class="card-cyan">

### Fast `Trans` vs `Sust Width`
- **Asymmetric Slew (`1.5 ms` attack / `8–14 ms` release):** Immediately clamps wide snare cracks to `Trans Width` (`70–95%`) with **zero negative-phase overshoot** (`+0.83` measured snare correlation!), then blooms smoothly to `Sust Width`!

</div>
<div class="card-green">

### `Punch Glue` (`0–6 dB`)
- **SSL-Style Mid/Master Bus Glue (`UTILITY` Row 2):** `90 Hz` SC HPF + slow `15–30 ms` attack lets kick/snare snap punch through + **dual-stage Auto-Release** (`1.6–2.2:1`) welds dynamics cleanly before the Safety Clipper!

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
- **4 Live Telemetry Meters (incl. `OUT CLIP` LED):** Auto-Gain 7-LED bar, Phase Correlation, combined `BUS + SIDE` Glue GR, and the **Amber (`0–2 dB`) / Red (`>2 dB`) Output Safety Clipper LED** (280 ms peak hold)!

---

# Bidirectional Bank 0 Macros (Live `SCULPT` Projection!)

All 3 performance macros default to **`100%`** (exact center detent = exact preset) and **project live onto `SCULPT` knobs** (persisted in an `"AZTB"` baseline chunk):

| Q-Link | Macro | Turn Left (`100% → 0%`) | Turn Right (`100% → 200%`) | `SCULPT` Knobs Moved Live |
|---|---|---|---|---|
| **Q1** | **`WEIGHT`** | Strips Pultec Low Boost/Atten cleanly to `0 dB` | Pushes deep Pultec low-end punch & tight dip | `Low Boost`, `Low Atten` |
| **Q2** | **`SPACE`** | Collapses stereo field cleanly to **100% true mono** (`-176 dBFS` Side!) | Blooms wide holographic halo (**`+4.1 dB` Side lift**!) | `Sust Width`, `Trans Width`, `Side Glue`, `Dynamic Air` |
| **Q3** | **`IRON`** | Strips Permalloy saturation & Air crystal-clean | Drives warm bass-weighted Permalloy grit + open Air | `Iron Drive`, `Dynamic Air` |
| **Q4** | **`MIX`** | `0%` true dry bypass | `100%` full processed mastering chain (`65–85%` for parallel drum/smash!) | `Mix` *(shared with `SCULPT`)* |

> **Non-Destructive Guarantee:** Sweep `WEIGHT`, `SPACE`, and `IRON` anywhere live — returning to `100%` restores every `SCULPT` knob with **`0.000000` error**, and manual edits on `SCULPT` back-solve cleanly into your baseline!

---

# The 3 Gain-Matched Voicing Circuits & Audition Matrix

<div class="cols">
<div class="card">

### 3 Calibrated Voicings (`0.03 dB` Spread!)
Flip live on Page 1 with zero volume jump:
- **`MASTER` (Cyan):** Wide Q (`0.72`), `12 kHz` High Atten, subtle Iron (`0.10`), `30 ms` Side/Punch Glue (`1.6:1`).
- **`IRON` (Amber):** Tighter dip (`0.90`), `8.5 kHz` High Atten, rich Permalloy bias (`0.30`), `22 ms` Punch Glue (`2.0:1`).
- **`CLUB` (Green):** Laser low-mid carve (`1.05`), punchy `8 ms` Side Glue & `15 ms` Punch Glue (`2.2:1`) for club PAs & psytrance!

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
# Page 3 (`UTILITY`) — Input, High LPF, Punch Glue & Routing

![h:350 center](utility_preview.png)

- **Row 1 (`INPUT`):** `L/R Balance` (`±3 dB`) · `Phase Inv` (`Off/L/R/L+R`) · `Sub HPF` (`Off..120`) · `High LPF` (`12–22k / Off`)
- **Row 2 (`BUS`):** `Mid Freq` (`200–4k`) · `High Freq` (`3–16k`) · **`Punch Glue`** (`Off..6 dB` SSL bus glue) · `Safety Clip` (`-0.3 dBFS`)
- **Rows 3–4 (`STAGE` / `ROUTE`):** `EQP Active` · `Enh Active` · `Auto-Gain` · `Match Out` · `Voicing` · `Audition` · `Output Trim` · `Mix`

---

<!-- _class: section-title -->
![bg opacity:0.28](../assets/bg_master.jpg)

<div class="tag-green">MODULE 6</div>

# Strategic Placement & Psychoacoustic Guardrails

---

# Where to Place Azathoth in Your MPC Mix

| Placement | Insert Slot | Recommended Presets | Strategic Goal |
|---|---|---|---|
| **1. Master Bus** *(Primary)* | Slot 3 or 4 *(after surgical EQ/comp, before brickwall limiter)* | `MST_Open`, `MST_Iron`, `MST_Club_PA`, `PSY_Laser`, `PSY_Dark_Forest` | Final analog glue, phase-locked club low end, open stereo sheen, `-0.3 dBFS` safety ceiling |
| **2. Drum Bus** | Submix Slot 1–2 | `BUS_Drums`, `HH_SP1200`, `FX_Smash` | Kick punch (`+4.5 / 3.5 @ 60 Hz`), centered snare snap (`Trans 80%`), wide glued cymbal/room tails (`85%` parallel mix) |
| **3. Synth / FX / Pad Bus** | Submix Slot 1–2 | `BUS_Synths`, `BUS_Inst_Pocket`, `AMB_Abyss_Halo`, `SYN_Tape_80s` | Carve low-mid mud or a `-2 dB @ 2.4 kHz` vocal/lead pocket while wrapping wide airy synth halos around the center |
| **4. Bass / 808 / Rescue** | Track / Submix | `BUS_Bass`, `HH_808_Translate`, `UTL_DeHarsh_Fix` | Lock sub dead-center (`130–220 Hz`) + Iron 2nd/3rd harmonics for small speakers, or tame brittle highs at `3.2 / 8 kHz` |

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

# The 18 Calibrated Presets, MPC Sample & Labs

---

<!-- _class: compact -->
# 18 RMS-Calibrated Presets — Part 1: Core & Bus (0–8)

All 18 programs are calibrated via `calibrate_presets.py` to **-14.0 dBFS unity (`0.11 dB` spread, `-14.05..-13.94 dBFS`)**, peaks `< -1.68 dBFS`, `-200 dBFS` silence:

| # | Preset | Voicing | Key Signature | Best Role |
|---:|---|---|---|---|
| **0** | **`MST_Open`** *(MPC Sample Default)* | `MASTER` | `10k` High + `16k` Air, `10%` Iron, `0.8 dB` Punch, `80 Hz` Mono | Transparent mastering glass sheen |
| **1** | **`INIT_Flat`** | `MASTER` | All `0 dB`, `SafeClip / Mono / Punch / LPF Off` | Bit-exact `-200 dBFS` Delta null at all levels |
| **2** | **`MST_Iron`** | `IRON` | `+2.5/1.5 @ 60`, `35%` Iron, `1.8 dB` Punch, `100 Hz` Mono | Heavy analog console cohesion |
| **3** | **`PSY_Laser`** | `CLUB` | `+4.0/3.5 @ 60`, `2.2 dB` Punch, `140 Hz` Mono, `20k` LPF | Rolling 16th psytrance bassline clarity |
| **4** | **`PSY_Wide`** | `CLUB` | `160 Hz` Mono, `145%` Sust, `3.5 dB` Side, `1.0 dB` Punch | Massive 3D psychedelic leads, zaps & tails |
| **5** | **`BUS_Drums`** | `IRON` | `+4.5/3.5 @ 60`, `40%` Iron, **`2.8 dB` Punch**, `85%` Mix | Snappy centered drums + SSL bus glue |
| **6** | **`BUS_Bass`** | `CLUB` | `+3.0/1.5 @ 60`, `45%` Iron, `220 Hz` Mono, `18k` LPF | Laser-tight mono bass + 2nd-harmonic growl |
| **7** | **`BUS_Synths`** | `MASTER` | `45 Hz` HPF, `8k` High + `16k` Air, `180 Hz` Mono, `140%` Sust | Carves mud & wraps airy synth halo |
| **8** | **`HH_SP1200`** | `IRON` | `+4.0/2.0 @ 100`, `60%` Iron, `2.5 dB` Punch, **`15.5k` LPF** | Dusty boom-bap knock, vintage 12-bit highs |

---

<!-- _class: compact -->
# 18 RMS-Calibrated Presets — Part 2: Specialized & Utility (9–17)

Covering **sub-30 Hz PA translation**, **darkpsy velvet**, **808 harmonics**, **inverse ambient bloom**, **vocal/lead pocket carving**, and **de-harshing rescue**:

| # | Preset | Voicing | Key Signature | Best Role |
|---:|---|---|---|---|
| **9** | **`SYN_Tape_80s`** | `IRON` | `+3.0/1.5 @ 60`, `45%` Iron, `1.5 dB` Punch, `18.5k` LPF | Warm neon synthwave sheen & glued tails |
| **10** | **`FX_Smash`** | `IRON` | `85%` Iron, `3.5 dB` Punch, `5.0 dB` Side, `65%` Mix | Parallel industrial / darkpsy destruction |
| **11** | **`UTL_Mono_Check`** | `MASTER` | `Audition = Mono`, EQP/Enh/Punch/Clip Off | Zero-coloration mono & phase verification |
| **12** | **`MST_Club_PA`** | `CLUB` | `28 Hz` HPF + `30 Hz` lift, `85%` Trans, `3.5 dB` Side, `2.2 dB` Punch | Big-system club/techno PA translation |
| **13** | **`PSY_Dark_Forest`** | `IRON` | `50%` Iron, `280 Hz` body, `2.5 dB @ 8k` roll-off, `18k` LPF | Dense darkpsy/forest velvet weight |
| **14** | **`HH_808_Translate`** | `CLUB` | `30 Hz` HPF + `30 Hz` lift, `42%` Iron, `130 Hz` Mono, `2.0 dB` Punch | Deep 808 authority on small monitors |
| **15** | **`AMB_Abyss_Halo`** | `MASTER` | **`75%` recessed attacks** + **`170%` sustain**, `4.0 dB` Side, `Clip Off` | Stationary wide stereo curtain for pads/drones |
| **16** | **`BUS_Inst_Pocket`** | `MASTER` | **`-2.0 dB @ 2.4 kHz` pocket**, `160 Hz` Mono, `135%` Sust | Opens center space for vocals/vocoders/leads |
| **17** | **`UTL_DeHarsh_Fix`** | `IRON` | **`-2 dB @ 3.2k`**, `3 dB @ 8k` shelf, `16.5k` LPF, `35%` Iron | Corrective rescue for brittle digital mixes |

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
| **`SPACE` seems subtle on a single track** | Check if the source is strictly mono (`L == R`, so `S = 0`). Test on a stereo loop/bus — `0%` collapses to mono (`-176 dBFS` Side) and `200%` lifts Side `+4.1 dB` while moving `SCULPT` knobs live! |
| **Quiet breakdown rises in volume unexpectedly** | `Auto-Gain` is in `AUTO` with `Match Out = Off`. Keep **`MATCH OUT`** lit (cyan), or play 2 bars of the drop and tap **`LOCK`**. |
| **Tightly phase-aligned psy kick/bass peaks rise slightly** | All-pass phase rotation from `Mono-Maker`. Turn **`Mono-Maker`** all the way down to **`Off` (`20 Hz`)** for true bit-exact hard bypass. |
| **Plugin hidden on MPC after deploy** | Verify **MPC OS 3.10.1+**, enable **Preferences → Enhancements (Beta) → External Plugin Support**, restart MPC. If a removable SD card is mounted `noexec`, install on internal storage (`az01-internal-sd`). |

---

<!-- _class: lead -->
![bg opacity:0.28](../assets/bg_sculpt.jpg)

<div class="tag-cyan">AZATHOTH v1.1.0 · MASTERING READY</div>

# Nuclear Core Locked. Halo Wide Open.

- **1-Slot Consolidation:** Input L/R & Ø → Persistent-LOCK Auto-Gain → Pultec EQP/MEQ + High LPF → ADAA Iron → M/S Enhancer → Bus Punch Glue → Safety Clipper + Clip LED
- **Measured Precision:** `0.003°` Mono-Maker phase lock · `0.03 dB` Voicing match · `0.11 dB` RMS spread (18 presets) · `+0.83` snare corr · `0.62%` desktop CPU
- **Non-Destructive Bidirectional Macros:** `WEIGHT / SPACE / IRON` project live onto `SCULPT` knobs with `0.000000` round-trip (`"AZTB"`)
- **Zero-Latency & Zero-DRM:** Built natively for standalone Akai MPC (`arm32` + `arm64`) & MPC Sample Knob FX

*Reference: `plugins/Azathoth/doc/MANUAL.md` · `plugins/Azathoth/README.md` · `plugins/Azathoth/bin/calibrate_presets.py`*
