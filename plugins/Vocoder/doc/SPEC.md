# Technical Specification: MPC Dual-Mode 16-Band Channel Vocoder

| Field | Value |
|---|---|
| **Document ID** | `SPEC-VOC-001` |
| **Revision** | `1.1.0` (Baseline Architecture + Hardware-Verified MPC OS Invariants) |
| **Plugin Name** | `Vocoder` (TBD final commercial name; must match `plugin.json`, `PluginInfo::name`, and bundle folder) |
| **Manufacturer** | `PhilippeBack` |
| **Plugin Kind** | `effect` (VST2 Stereo-In / Stereo-Out Insert Effect) |
| **Permanent FourCC (`uid`)** | `Voc1` (`MPC_FOURCC('V','o','c','1')`) — **IMMUTABLE AFTER RELEASE** |
| **Target Platforms** | Standalone Akai MPC (ARM32 `armhf` & ARM64 `aarch64`, MPC OS ≥ 3.10.1), MPC Sample Knob FX (ARM64, Firmware ≥ 1.4.0), Native Host Simulator (x86_64/arm64) |
| **Source Basis** | [`Vocoder_research.md`](Vocoder_research.md), [`ENGINEERING_CHRONOLOGY_AND_LESSONS.md`](../../../mpc-plugin-builder-sdk/plugins/Mushin/doc/ENGINEERING_CHRONOLOGY_AND_LESSONS.md) |

---

## 0. System Axioms & Hard Platform Constraints

Every architectural decision in this specification is derived deductively from the immutable constraints of the Akai MPC VST2 host environment:

| Axiom ID | Constraint | Architectural Consequence |
|---|---|---|
| `AX-01` | **No audio input on Instrument slots.** | A true live-audio vocoder MUST be compiled as `kind: "effect"` (`numInputs = 2`, `numOutputs = 2`). |
| `AX-02` | **No MIDI input and no sidechain bus on Effect slots.** | External polyphonic carrier control MUST use a dual-mono stereo split (`L`/`R`) on an MPC Submix insert. Standalone single-track operation MUST use an internal Q-Link-automatable carrier synthesizer. |
| `AX-03` | **Deterministic real-time audio thread.** | `process()` MUST perform zero heap allocations, zero mutex/lock acquisitions, zero syscalls/I/O, zero logging, and zero per-sample transcendental calls (`sin`, `cos`, `tan`, `exp`, `pow`, `tanh`). |
| `AX-04` | **Variable host block size.** | `prepare(sampleRate, maxBlockSize)` provides an upper bound only. `process()` MUST handle arbitrary frame counts $M \in [1, \text{maxBlockSize}]$ (typically $32 \le M \le 512$) without assuming power-of-two or constant block lengths. |
| `AX-05` | **Parameter 0 host-nudge invariant.** | The MPC host nudges parameter index `0` on every load. Index `0` MUST be a harmless master output volume (`output_vol`) with zero DSP state resets or mode side effects. |
| `AX-06` | **Permanent identity & parameter ABI.** | `uid`, parameter `id` strings, 0-based parameter indices, and MPC Sample Knob FX index bindings are permanent once shipped. Future revisions may only append parameters at the end. |
| `AX-07` | **ARM CPU & denormal envelope.** | Target CPU load $< 4\%$ of a single ARM core at $f_s = 44.1/48\text{ kHz}$ in `L->R`/`R->L` mode and $< 6\%$ in `Internal` mode. Hardware FTZ/DAZ (`mpc::ScopedDenormalsOff`) is active around every `process()` call; explicit state clamping and epsilon guards are still mandated. |
| `AX-08` | **MPC Sample 6-knob surface.** | On MPC Sample, `Plugin Skins/` is ignored; the entire UI is 3 normal + 3 SHIFT knobs mapped by 0-based parameter index in `plugin.json`, and Program 0 is loaded at init. |
| `AX-09` | **32-bit OpenGL ES texture height ceiling (`<= 4096 px`).** | Verified on MPC Live Mk II (`MPC OS 3.10.1.12`, ARMv7): every vertical `FilmStrip` PNG (knobs, meters, visualizers) MUST have `height <= 4096 px` or it fails to render on hardware. |
| `AX-10` | **MPC `TUI.json` duplicate-key & widget-binding parser quirks.** | Standard `json.load()`/`json.dump()` destroys duplicate `"version"` keys and causes black tabs on hardware. All `TUI.json` generation/mutation MUST use `tools/gen_ui.py` (`gen_ui.Obj` + `gen_ui.dump_json`), testing `isinstance(o, gen_ui.Obj)` *before* `isinstance(o, list)`. |

---

## 1. System Topology & Signal Flow

### 1.1 High-Level Dataflow Diagram

```mermaid
flowchart LR
    subgraph Host["MPC Host Stereo Bus (L, R)"]
        IN_L["Input L"]
        IN_R["Input R"]
    end

    subgraph Matrix["SYS-01: Input Routing Matrix"]
        SEL["Mode Switch<br/>(L->R | R->L | Internal)"]
        CAR_INT["SYS-06: Internal Carrier<br/>(Osc Bank + Sub + Noise)"]
    end

    subgraph Analysis["SYS-02: Analysis Filter Bank"]
        AFB["16x 4th-Order TPT SVF<br/>Band 0: LP4<br/>Bands 1..14: BP4<br/>Band 15: HP4"]
        ENV["SYS-03: 16x Asymmetric<br/>Envelope Followers + Freeze"]
    end

    subgraph Sib["SYS-04: Sibilance Path"]
        SIB_HP["HPF (6.5 kHz)"]
        SIB_GATE["Env-Gated Noise<br/>or Direct Dry Bleed"]
    end

    subgraph Synthesis["SYS-05: Synthesis & Spatial Matrix"]
        SFB["16x 4th-Order TPT SVF<br/>Formant-Shifted f_k,syn"]
        MOD["Band Multiply +<br/>(-1)^k Polarity Alternation"]
        PAN["Odd/Even Linear Pan<br/>(Bands 0..2 Mono Anchored)"]
    end

    subgraph OutStage["SYS-07: Output Stage"]
        SUM["Makeup Gain G +<br/>Sibilance Inject"]
        SAT["Pade Soft Clipper sat(x)"]
        MIX["Dry/Wet Mix +<br/>Master Vol (Param 0)"]
    end

    IN_L --> SEL
    IN_R --> SEL
    CAR_INT --> SEL

    SEL -->|"x_mod[n]"| AFB
    SEL -->|"x_mod[n]"| SIB_HP
    SEL -->|"x_car[n]"| SFB
    SEL -->|"x_dry_L/R[n]"| MIX

    AFB --> ENV
    ENV -->|"e_k[n]"| MOD
    SFB -->|"y_k,car[n]"| MOD
    MOD -->|"z_k[n]"| PAN

    SIB_HP --> SIB_GATE
    SIB_GATE -->|"u[n]"| SUM

    PAN -->|"L, R"| SUM
    SUM --> SAT
    SAT --> MIX
    MIX --> OUT["Output L, R"]
```

### 1.2 Operating Modes (`SYS-01`: Input Routing Matrix)

Let $x_L[n], x_R[n]$ be the stereo input samples at frame $n$, and $c_{\text{int}}[n]$ be the monophonic output of the internal carrier synthesizer (`SYS-06`).

| Mode Index | Enum ID | Modulator $x_{\text{mod}}[n]$ | Carrier $x_{\text{car}}[n]$ | Dry Reference $(x_{\text{dry},L}[n], x_{\text{dry},R}[n])$ | Internal Carrier Execution |
|---|---|---|---|---|---|
| `0` | `L->R` | $x_L[n]$ | $x_R[n]$ | $(x_L[n],\; x_L[n])$ | **Bypassed** (0 CPU) |
| `1` | `R->L` | $x_R[n]$ | $x_L[n]$ | $(x_R[n],\; x_R[n])$ | **Bypassed** (0 CPU) |
| `2` | `Internal` | $\frac{1}{2}(x_L[n] + x_R[n])$ | $c_{\text{int}}[n]$ | $(x_L[n],\; x_R[n])$ | **Active** |

**Design Rationale (`INV-01`):** In `L->R` and `R->L` modes, the dry signal is taken from the **modulator** centered to both channels, never the raw hard-panned stereo pair (which would bleed raw panned carrier into the dry/wet blend). In `Internal` mode, the dry signal preserves the original stereo input.

---

## 2. Formal Mathematical & DSP Specification

### 2.1 Filter Bank Geometry (`DSP-01`)

- **Band Count:** $N = 16$ (fixed compile-time constant `kNumBands = 16`; divisible by 4 for 4-wide ARM NEON `float32x4_t` vectorization).
- **Frequency Span:** $f_{\min} = 100.0\text{ Hz}$, $f_{\max} = 7500.0\text{ Hz}$.
- **Geometric Step Ratio:**
  $$r = \left(\frac{f_{\max}}{f_{\min}}\right)^{\frac{1}{N-1}} = 75^{\frac{1}{15}} \approx 1.333521432163324$$
- **Analysis Band Center/Corner Frequencies ($k \in \{0, 1, \dots, 15\}$):**
  $$f_k = f_{\min} \cdot r^k$$

| Band $k$ | Filter Type | Analysis $f_k$ (Hz) | Polarity $(-1)^k$ | Pan Assignment $p_k$ |
|---:|---|---:|---:|---|
| `0` | 4th-Order Lowpass (`LP4`) | `100.00` | `+1` | `0` (Mono Anchor) |
| `1` | 4th-Order Bandpass (`BP4`) | `133.35` | `-1` | `0` (Mono Anchor) |
| `2` | 4th-Order Bandpass (`BP4`) | `177.83` | `+1` | `0` (Mono Anchor) |
| `3` | 4th-Order Bandpass (`BP4`) | `237.14` | `-1` | $-W$ (Left) |
| `4` | 4th-Order Bandpass (`BP4`) | `316.23` | `+1` | $+W$ (Right) |
| `5` | 4th-Order Bandpass (`BP4`) | `421.70` | `-1` | $-W$ (Left) |
| `6` | 4th-Order Bandpass (`BP4`) | `562.34` | `+1` | $+W$ (Right) |
| `7` | 4th-Order Bandpass (`BP4`) | `749.89` | `-1` | $-W$ (Left) |
| `8` | 4th-Order Bandpass (`BP4`) | `1000.00` | `+1` | $+W$ (Right) |
| `9` | 4th-Order Bandpass (`BP4`) | `1333.52` | `-1` | $-W$ (Left) |
| `10` | 4th-Order Bandpass (`BP4`) | `1778.28` | `+1` | $+W$ (Right) |
| `11` | 4th-Order Bandpass (`BP4`) | `2371.37` | `-1` | $-W$ (Left) |
| `12` | 4th-Order Bandpass (`BP4`) | `3162.28` | `+1` | $+W$ (Right) |
| `13` | 4th-Order Bandpass (`BP4`) | `4216.97` | `-1` | $-W$ (Left) |
| `14` | 4th-Order Bandpass (`BP4`) | `5623.41` | `+1` | $+W$ (Right) |
| `15` | 4th-Order Highpass (`HP4`) | `7500.00` | `-1` | $-W$ (Left) |

- **Constant-$Q$ & Bandwidth Scaling ($\gamma \in [0.25, 2.50]$):**
  $$Q_{\text{base}} = \frac{1}{\sqrt{r} - \frac{1}{\sqrt{r}}} \approx 3.46281, \qquad Q = \frac{Q_{\text{base}}}{\gamma}, \qquad d_{\text{BP}} = \frac{1}{Q} = \gamma \left(\sqrt{r} - \frac{1}{\sqrt{r}}\right)$$
  For end-bands $k = 0$ (`LP4`) and $k = 15$ (`HP4`), use Butterworth 2nd-order damping $d_{\text{end}} = \sqrt{2} \approx 1.41421356$ (producing Linkwitz-Riley 4th-order `LR4` when cascaded, guaranteeing $-6\text{ dB}$ at corner frequency without resonant end-band peaking regardless of $\gamma$).
  *Invariant `INV-02`:* $d_{\text{BP}}$ MUST be clamped to $[0.05, 4.0]$ so $Q \in [0.25, 20.0]$ and filter resonance never approaches self-oscillation or instability.

- **Synthesis Bank Formant Shift ($\sigma = 2^{\Delta_{\text{st}}/12} \in [0.5, 2.0]$):**
  $$f_{k,\text{syn}} = \text{clamp}\big(\sigma \cdot f_k,\; 20.0,\; 0.45 f_s\big)$$
  - Analysis bank frequencies $f_k$ are invariant to $\sigma$ (recomputed only on `prepare()` or `Bandwidth` change).
  - Synthesis bank frequencies $f_{k,\text{syn}}$ are recomputed at control rate (once per sub-block of $\le 16$ samples) whenever smoothed $\sigma$ or $\gamma$ changes by $> 10^{-5}$.

---

### 2.2 Cascaded 4th-Order Cytomic TPT SVF (`DSP-02`)

**Implementation Note:** Do **NOT** use `framework/dsp/svf.h` directly because (a) its `bp` output is unnormalized ($v_1$ rather than $d \cdot v_1$), (b) its resonance parameter maps nonlinearly to $k = 2 - 1.98r$, and (c) an AoS class inhibits 4-wide SIMD across bands. Implement a dedicated **Structure-of-Arrays (SoA)** 16-band TPT SVF bank aligned to 16 bytes (`alignas(16)`).

For stage $j \in \{1, 2\}$ of band $k \in \{0, \dots, 15\}$ with frequency $f_c$ and damping $d$:

**Coefficient Update (Control Rate — never per sample):**
$$g = \tan\!\left(\frac{\pi f_c}{f_s}\right), \qquad a_1 = \frac{1}{1 + g(g + d)}, \qquad a_2 = g a_1, \qquad a_3 = g a_2$$

**Per-Sample Kernel ($v_0 = x[n]$):**
$$v_3 = v_0 - s_2$$
$$v_1 = a_1 s_1 + a_2 v_3$$
$$v_2 = s_2 + a_2 s_1 + a_3 v_3$$
$$s_1 \leftarrow 2 v_1 - s_1, \qquad s_2 \leftarrow 2 v_2 - s_2$$

**Normalized Stage Output ($0\text{ dB}$ passband/peak gain):**
$$y_{\text{stage}} = \begin{cases} v_2 & k = 0 \text{ (LP)} \\ d \cdot v_1 & 1 \le k \le 14 \text{ (BP)} \\ v_0 - d \cdot v_1 - v_2 & k = 15 \text{ (HP)} \end{cases}$$

**4th-Order Cascade:**
$$y_k[n] = \text{SVF}_{k,2}\!\left(\text{SVF}_{k,1}\big(x[n]\big)\right)$$

Executed identically on:
- Analysis Bank: $x_{\text{mod}}[n] \rightarrow y_{k,\text{mod}}[n]$ (32 SVF stages)
- Synthesis Bank: $x_{\text{car}}[n] \rightarrow y_{k,\text{car}}[n]$ (32 SVF stages)

*Invariant `INV-03` (Numerical Safety):* Because `tan()` is evaluated on $f_c \le 0.45 f_s$, $\pi f_c / f_s \le 0.45\pi < \pi/2$, so $g \in (0, 6.3138]$ is strictly finite and positive, and $1 + g(g + d) > 1.0$, guaranteeing zero division-by-zero and unconditional passive stability under arbitrary Q-Link formant modulation.

---

### 2.3 Asymmetric Envelope Follower & Spectral Freeze (`DSP-03`)

For each analysis band $k \in \{0, \dots, 15\}$:

1. **Full-Wave Rectification:**
   $$m_k[n] = \big|y_{k,\text{mod}}[n]\big|$$
2. **Smoothing Coefficients (Control Rate):**
   Given attack time $\tau_a \in [0.0005, 0.100]\text{ s}$ and release time $\tau_r \in [0.005, 1.000]\text{ s}$:
   $$\alpha_a = 1 - \exp\!\left(-\frac{1}{\tau_a f_s}\right), \qquad \alpha_r = 1 - \exp\!\left(-\frac{1}{\tau_r f_s}\right)$$
3. **Asymmetric One-Pole Update:**
   - If `Freeze == Off`:
     $$e_k[n] = e_k[n-1] + \big(\text{select}(m_k[n] > e_k[n-1],\; \alpha_a,\; \alpha_r)\big) \cdot \big(m_k[n] - e_k[n-1]\big)$$
   - If `Freeze == On`:
     $$e_k[n] = e_k[n-1]$$
   - **Denormal & Floor Guard:** If $e_k[n] < 10^{-12}$, set $e_k[n] = 0.0$.
   - **Freeze State Persistence Note:** `e_k` is ephemeral runtime state (zeroed on `reset()`), NOT serialized in presets, unless explicitly captured in a future revision. When `Freeze` toggles `On -> Off`, the asymmetric follower naturally glides from the frozen value back to live input with zero click.

---

### 2.4 Sibilance / Unvoiced Consonant Bypass (`DSP-04`)

Consonants (`/s/`, `/t/`, `/k/`, `/f/`, `/ch/`) contain high-frequency aperiodic energy that pitch-based carriers cannot articulate.

1. **Sibilance Extraction Filter:** 2nd-order TPT SVF Highpass at $f_{\text{sib}} = 6500.0\text{ Hz}$, $d = \sqrt{2}$, driven by $x_{\text{mod}}[n]$ to produce $x_{\text{hp}}[n]$.
2. **Fast Sibilance Envelope:** Fixed asymmetric follower on $|x_{\text{hp}}[n]|$ with $\tau_{a,\text{sib}} = 1.0\text{ ms}$, $\tau_{r,\text{sib}} = 20.0\text{ ms}$ yielding $e_{\text{sib}}[n]$ (respects `Freeze`: freezes alongside main bands when `Freeze == On` in `Noise` mode; muted when `Freeze == On` in `Dry HP` mode to avoid dead-air hiss).
3. **Sibilance Signal $u[n]$** with parameter gain $\beta \in [0.0, 1.0]$:
   - `Sib Mode == Noise (0)`:
     $$u[n] = \beta \cdot e_{\text{sib}}[n] \cdot \eta[n] \cdot 2.0$$
     where $\eta[n] \in [-1, 1]$ is a fast deterministic xorshift32 PRNG white noise source (`framework/dsp/noise.h`), high-passed or raw.
   - `Sib Mode == Dry HP (1)`:
     $$u[n] = \beta \cdot x_{\text{hp}}[n]$$

---

### 2.5 Synthesis Matrix, Polarity Alternation & Stereo Width (`DSP-05`)

1. **Modulated Synthesis Band with Crossover Polarity Correction:**
   Adjacent 4th-order bandpass filters exhibit a $180^\circ$ relative phase shift at their crossover frequency. Alternating polarity by $(-1)^k$ ensures constructive summation:
   $$z_k[n] = (-1)^k \cdot e_k[n] \cdot y_{k,\text{car}}[n]$$
2. **Odd/Even Stereo Pan Law ($W \in [0, 1]$):**
   $$p_k = \begin{cases} 0 & \text{if } k < 3 \quad (\text{bands } 100\text{–}178\text{ Hz anchored mono}) \\ (-1)^k W & \text{if } k \ge 3 \end{cases}$$
   $$g_{k,L} = \frac{1 + p_k}{2}, \qquad g_{k,R} = \frac{1 - p_k}{2}$$
   **Mono-Collapse Invariant (`INV-04`):**
   $$\forall k \in \{0,\dots,15\},\;\forall W \in [0,1]: \quad g_{k,L} + g_{k,R} = \frac{1 + p_k}{2} + \frac{1 - p_k}{2} = 1$$
   Therefore, $y_L[n] + y_R[n] = G \left(\sum_{k=0}^{15} z_k[n] + u[n]\right)$ is **identically independent of $W$** — zero comb filtering and zero level shift under mono collapse.
3. **Channel Summation:**
   $$y_L[n] = G \left( \sum_{k=0}^{15} g_{k,L}\, z_k[n] + \frac{1}{2} u[n] \right), \qquad y_R[n] = G \left( \sum_{k=0}^{15} g_{k,R}\, z_k[n] + \frac{1}{2} u[n] \right)$$
   where $G = 10^{\text{makeup\_dB}/20} \in [1.0, 8.0]$ (default $G \approx 3.0 \equiv +9.54\text{ dB}$ to compensate for full-wave rectification factor $2/\pi \approx 0.637$ and band-partitioning loss).

---

### 2.6 Internal Carrier Synthesizer (`SYS-06`, Active Only When `Mode == Internal`)

To deliver rich, harmonic-dense excitation for vocoding without MIDI input, the internal carrier provides a 4-voice chord engine driven entirely by automatable parameters:

1. **Chord Interval Table (Semitone Offsets $\Delta_v$ relative to `Root Note`):**

| Index | Label | Active Voices $V$ | Semitone Offsets $\{\Delta_v\}$ |
|---:|---|---:|---|
| `0` | `Unison` | 2 | `{0, 0}` (detuned pair) |
| `1` | `Octave` | 2 | `{0, +12}` |
| `2` | `5th` | 2 | `{0, +7}` |
| `3` | `Minor` | 3 | `{0, +3, +7}` |
| `4` | `Major` | 3 | `{0, +4, +7}` |
| `5` | `Min7` | 4 | `{0, +3, +7, +10}` |
| `6` | `Maj7` | 4 | `{0, +4, +7, +11}` |
| `7` | `Sus4` | 3 | `{0, +5, +7}` |

2. **Per-Voice Frequency & Detune:**
   - Base MIDI note: $M = \text{carrier\_note} + \text{carrier\_fine}/100.0$
   - Symmetric detune spread across active voices $v \in \{0,\dots,V-1\}$:
     $$\delta_v = \text{detune\_amount} \cdot 0.35\text{ st} \cdot \left(\frac{2v}{V-1} - 1\right) \quad (V > 1)$$
   - Voice frequency: $f_v = 440.0 \cdot 2^{(M + \Delta_v + \delta_v - 69.0)/12.0}$ (computed at control rate only when pitch/chord/detune changes; phase increment $\Delta\phi_v = f_v / f_s$).
3. **Band-Limited Oscillators (PolyBLEP, `framework/dsp/oscillator.h`):**
   - `Saw (0)`: PolyBLEP sawtooth per chord voice.
   - `Pulse (1)`: PolyBLEP variable-width pulse (`carrier_pw` $\in [0.10, 0.90]$).
   - `Saw+Pls (2)`: 50/50 sum of Saw + Pulse per chord voice.
   - `Super (3)`: Dual detuned PolyBLEP saws per chord voice (up to 8 oscillators total; still $< 1.5\%$ CPU).
4. **Sub Oscillator & Noise Injection:**
   - Sub: Single PolyBLEP square/saw one octave below root ($f_{\text{sub}} = \frac{1}{2} f_{\text{root}}$), scaled by `carrier_sub` $\in [0, 1]$.
   - Noise: White noise $\eta_{\text{car}}[n] \in [-1, 1]$ scaled by `carrier_noise` $\in [0, 1]$ (essential for whispered/breathy robot vocoder textures).
5. **Normalization:**
   $$c_{\text{int}}[n] = \frac{1}{\sqrt{V}} \sum_{v=0}^{V-1} \text{osc}_v[n] + 0.5\, g_{\text{sub}}\, \text{sub}[n] + 0.4\, g_{\text{noise}}\, \eta_{\text{car}}[n]$$
   Clamped/soft-bounded so $c_{\text{int}}[n]$ stays nominally around $\pm 1.0\text{ FS}$.

---

### 2.7 Output Soft Clipper, Mix & Master Volume (`DSP-06`)

1. **Branchless Padé Rational Soft Clipper (Zero `std::tanh` calls):**
   $$\text{sat}(x) = \begin{cases} \text{sgn}(x) & |x| \ge 3.0 \\ \dfrac{x (27.0 + x^2)}{27.0 + 9.0 x^2} & |x| < 3.0 \end{cases}$$
   *Properties:* $C^1$-continuous at $x = \pm 3$ ($\text{sat}(\pm 3) = \pm 1$, $\text{sat}'(\pm 3) = 0$), $\text{sat}'(0) = 1$ (unity small-signal gain), error $< 0.004$ vs $\tanh(x)$ over $[-2, 2]$.
2. **Dry/Wet Blend ($m \in [0, 1]$) & Master Gain ($g_{\text{out}} = 10^{\text{vol\_dB}/20}$, muted when $\text{vol\_dB} \le -59.9\text{ dB}$):**
   $$y_{\text{out},L}[n] = g_{\text{out}} \Big((1 - m)\, x_{\text{dry},L}[n] + m \cdot \text{sat}\big(y_L[n]\big)\Big)$$
   $$y_{\text{out},R}[n] = g_{\text{out}} \Big((1 - m)\, x_{\text{dry},R}[n] + m \cdot \text{sat}\big(y_R[n]\big)\Big)$$

---

## 3. Permanent Parameter Specification (ABI Contract)

All 20 parameters are permanently indexed `0..19` and arranged in **5 contiguous Q-Link groups of 4**.
All continuous parameters affecting audio gain, filter frequency, or pan MUST be smoothed with a 1-pole `mpc::dsp::Smoother` ($\tau_{\text{smooth}} = 10\text{ ms}$) to eliminate zipper noise during Q-Link turns and sequencer automation.

| Idx | Permanent `id` | Label | Type | Range / Choices | Curve | Default | Unit / Format | Smoothing | Invalidates |
|---:|---|---|---|---|---|---|---|---|---|
| `0` | `output_vol` | `Volume` | Float | `-60.0 .. +6.0` | Linear dB | `0.0` | `0.0 dB` (`-inf` at min) | 10 ms | $g_{\text{out}}$ |
| `1` | `input_mode` | `Mode` | Choice | `L->R`, `R->L`, `Internal` | Discrete | `0` (`L->R`) | Choice text | 5 ms crossfade | Routing Matrix, `SYS-06` |
| `2` | `mix` | `Mix` | Float | `0.0 .. 100.0` | Linear | `100.0` | `100 %` | 10 ms | $m$ |
| `3` | `makeup_gain` | `Makeup` | Float | `0.0 .. 18.0` | Linear dB | `9.5` | `+9.5 dB` | 10 ms | $G$ |
| `4` | `formant` | `Formant` | Float | `-12.0 .. +12.0` | Linear st | `0.0` | `0.0 st` | 15 ms | $f_{k,\text{syn}}$, Syn SVF |
| `5` | `bandwidth` | `Band W` | Float | `0.25 .. 2.50` | Log | `1.00` | `1.00x` | 15 ms | $d_{\text{BP}}$, Ana+Syn SVF |
| `6` | `width` | `Width` | Float | `0.0 .. 100.0` | Linear | `50.0` | `50 %` | 10 ms | $g_{k,L}, g_{k,R}$ |
| `7` | `freeze` | `Freeze` | Bool | `Off`, `On` | Discrete | `Off` | `Off`/`On` | None | Env update gate |
| `8` | `attack` | `Attack` | Float | `0.5 .. 100.0` | Log | `5.0` | `5.0 ms` | Block | $\alpha_a$ |
| `9` | `release` | `Release` | Float | `5.0 .. 1000.0` | Log | `60.0` | `60 ms` | Block | $\alpha_r$ |
| `10` | `sibilance` | `Sibilance` | Float | `0.0 .. 100.0` | Linear | `35.0` | `35 %` | 10 ms | $\beta$ |
| `11` | `sib_mode` | `Sib Mode` | Choice | `Noise`, `Dry HP` | Discrete | `1` (`Dry HP`) | Choice text | None | Sibilance path |
| `12` | `carrier_note` | `Root` | Int | `24 .. 84` | Linear | `48` | `C3` (MIDI note name) | 5 ms | $f_v, f_{\text{sub}}$ |
| `13` | `carrier_chord` | `Chord` | Choice | `Unison`, `Octave`, `5th`, `Minor`, `Major`, `Min7`, `Maj7`, `Sus4` | Discrete | `3` (`Minor`) | Choice text | 5 ms | $V, \{\Delta_v\}, f_v$ |
| `14` | `carrier_fine` | `Fine` | Float | `-50.0 .. +50.0` | Linear | `0.0` | `0 ct` | 5 ms | $f_v, f_{\text{sub}}$ |
| `15` | `carrier_detune` | `Detune` | Float | `0.0 .. 100.0` | Linear | `25.0` | `25 %` | 10 ms | $\delta_v, f_v$ |
| `16` | `carrier_wave` | `Wave` | Choice | `Saw`, `Pulse`, `Saw+Pls`, `Super` | Discrete | `0` (`Saw`) | Choice text | None | Osc kernel |
| `17` | `carrier_pw` | `Pulse W` | Float | `10.0 .. 90.0` | Linear | `50.0` | `50 %` | 10 ms | Pulse duty cycle |
| `18` | `carrier_sub` | `Sub` | Float | `0.0 .. 100.0` | Linear | `30.0` | `30 %` | 10 ms | $g_{\text{sub}}$ |
| `19` | `carrier_noise` | `Noise` | Float | `0.0 .. 100.0` | Linear | `5.0` | `5 %` | 10 ms | $g_{\text{noise}}$ |

---

## 4. User Interface & Hardware Mapping Specification

### 4.1 MPC Touchscreen UI (`ui.json` / `TUI.json`, Q-Link Column-Grouped)

- **Layout Policy:** `"qlinkGroups": "columns"` across all pages. Every column contains **exactly 4 controls** matching a coherent functional block. **Zero** generic `slider` widgets permitted; use UI kit `knob`, `fader`, and `switch` film-strips exclusively (`overlay: "menu"` for choice lists with $> 3$ items).
- **Hardware Skinning Invariants (from MPC Live Mk II `OS 3.10.1.12` verification):**
  - `UI-01` **Duplicate-Key Preservation:** Any post-processing of `TUI.json` MUST use `gen_ui.Obj` and `gen_ui.dump_json` (never stdlib `json.load`/`json.dump`); recursive walkers MUST check `isinstance(o, gen_ui.Obj)` before `isinstance(o, list)`.
  - `UI-02` **FilmStrip Ceiling:** All vertical PNG strips MUST satisfy `height <= 4096 px` (e.g., 22-frame `180×3960`, 20-frame `192×3840`, or 17-frame `880×1462`).
  - `UI-03` **Static Text Labels:** Every non-bound `"type": "Text"` `Label` widget MUST set `"handleName": "Invalid"` and `"showWhenDataModelInvalid": "Show"`, otherwise MPC OS hides it.
  - `UI-04` **Non-Interactive Overlays Behind Controls:** Any read-only meter/visualizer strip MUST be declared **before** interactive `Button`/`Knob` entries in the draw order and set `"acceptsHWFocus": "No"` so it cannot intercept touch taps.
  - `UI-05` **Choice List Lockstep (`stringReplacements`):** Every `choiceParam` (`Mode`, `Sib Mode`, `Chord`, `Wave`) MUST keep its C++ choice list and its `"Parameter N"` `stringReplacements` array in `TUI.json` strictly synchronized for `knobUniMenu` and menu overlays.
  - `UI-06` **Telemetry & UI-Only Parameter Boundary (Future Extensibility):** Any future read-only telemetry parameters (e.g., Modulator/Carrier input meters, 16-band centroid/activity visualizer) or UI-only preferences (e.g., `viz_theme`) MUST be **appended** after index `19`, excluded from `addPreset()` and program-change host notifications (`idx < kFirstNonPresetParam`), gated behind `blocksSinceReset_ > 4` (to keep `host_sim` Check 3 `effGetChunk`/`effSetChunk` round-trip clean), and throttled to `~30 Hz` (`sr / 30.0`) with a `0.005f–0.008f` deadband so `audioMasterAutomate` is never flooded.

#### Page 1: `Vocoder` (3 Columns × 4 Rows = 12 Controls)

| Row | Col 1: `Output & Route` | Col 2: `Filter Bank` | Col 3: `Envelope & Air` |
|---:|---|---|---|
| 1 | `Mode` (`switch`/menu, idx 1) | `Formant` (`knob`, idx 4) | `Attack` (`knob`, idx 8) |
| 2 | `Makeup` (`knob`, idx 3) | `Band W` (`knob`, idx 5) | `Release` (`knob`, idx 9) |
| 3 | `Mix` (`knob`, idx 2) | `Width` (`knob`, idx 6) | `Sibilance` (`knob`, idx 10) |
| 4 | `Volume` (`fader`, idx 0) | `Freeze` (`switch`, idx 7) | `Sib Mode` (`switch`, idx 11) |

#### Page 2: `Carrier` (2 Columns × 4 Rows = 8 Controls)

| Row | Col 1: `Pitch & Chord` | Col 2: `Oscillator Tone` |
|---:|---|---|
| 1 | `Root` (`knob`, idx 12) | `Wave` (`knob` + menu, idx 16) |
| 2 | `Chord` (`knob` + menu, idx 13) | `Pulse W` (`knob`, idx 17) |
| 3 | `Fine` (`knob`, idx 14) | `Sub` (`knob`, idx 18) |
| 4 | `Detune` (`knob`, idx 15) | `Noise` (`knob`, idx 19) |

### 4.2 MPC Sample Knob FX Mapping (`plugin.json`)

```json
{
  "shortName": "Vocoder",
  "knobs": [
    { "parameter": 4,  "label": "Formant" },
    { "parameter": 12, "label": "Root" },
    { "parameter": 2,  "label": "Mix" }
  ],
  "shiftKnobs": [
    { "parameter": 13, "label": "Chord" },
    { "parameter": 9,  "label": "Release" },
    { "parameter": 1,  "label": "Mode" }
  ]
}
```

- **MPC Sample Usability Proof (`INV-05`):** On MPC Sample, there is no submix routing, so `Internal` mode is the primary use case. Placing `Mode` (`idx 1`) on `Shift Knob 3` allows the user to switch immediately to `Internal` (or `L->R` if feeding a pre-panned stereo sample). `Formant`, `Root`, `Mix`, `Chord`, and `Release` give complete playable harmonic and timbral control on 6 physical knobs. All labels are $\le 7$ characters to fit the 320 px screen cleanly.

---

## 5. Factory Presets Specification (8 Programs)

Program 0 is selected automatically by the host on load (critical for both standalone MPC and MPC Sample).

| Prog | Name | Mode | Formant | Band W | Width | Attack | Release | Sib / Mode | Root / Chord | Wave / Sub / Noise | Mix |
|---:|---|---|---:|---:|---:|---:|---:|---|---|---|---:|
| `0` | `Init Submix L->R` | `L->R` | `0.0 st` | `1.00x` | `50%` | `5 ms` | `60 ms` | `35% / Dry HP` | `C3 / Minor` | `Saw / 30% / 5%` | `100%` |
| `1` | `Classic Robot (Int)` | `Internal` | `0.0 st` | `1.00x` | `40%` | `3 ms` | `45 ms` | `45% / Noise` | `C3 / Unison` | `Saw / 40% / 10%` | `100%` |
| `2` | `Lush Minor Pad (Int)` | `Internal` | `+2.0 st` | `1.15x` | `85%` | `15 ms` | `180 ms` | `25% / Dry HP` | `C3 / Min7` | `Super / 25% / 5%` | `100%` |
| `3` | `Tight Drum Talk` | `L->R` | `0.0 st` | `0.85x` | `60%` | `1 ms` | `25 ms` | `50% / Dry HP` | `C2 / 5th` | `Pulse / 50% / 0%` | `100%` |
| `4` | `Monster Bass` | `Internal` | `-7.0 st` | `1.00x` | `25%` | `4 ms` | `70 ms` | `20% / Noise` | `C2 / Octave` | `Saw+Pls / 70% / 0%` | `100%` |
| `5` | `Chipmunk Choir` | `L->R` | `+8.0 st` | `0.90x` | `90%` | `8 ms` | `90 ms` | `40% / Dry HP` | `C4 / Major` | `Super / 10% / 5%` | `100%` |
| `6` | `Whisper Ghost` | `Internal` | `+3.0 st` | `1.30x` | `100%` | `12 ms` | `250 ms` | `65% / Noise` | `C3 / Sus4` | `Pulse / 0% / 85%` | `90%` |
| `7` | `Submix Reverse R->L` | `R->L` | `0.0 st` | `1.00x` | `50%` | `5 ms` | `60 ms` | `35% / Dry HP` | `C3 / Minor` | `Saw / 30% / 5%` | `100%` |

---

## 6. Memory Layout, Concurrency & Performance Budget

### 6.1 SoA Memory Layout (`MEM-01`)

All DSP state resides inside the plugin instance struct (zero dynamic allocation after construction):

```cpp
struct alignas(16) SVFBank16 {
    float a1[16], a2[16], a3[16], d[16];     // 256 bytes (4 cache lines)
    float s1_a[16], s2_a[16];                // Stage 1 states: 128 bytes
    float s1_b[16], s2_b[16];                // Stage 2 states: 128 bytes
}; // Total per bank: 512 bytes

struct alignas(16) VocoderState {
    SVFBank16 analysis;                      // 512 bytes
    SVFBank16 synthesis;                     // 512 bytes
    float env[16];                           // 64 bytes
    float panL[16], panR[16];                // 128 bytes
    // + sibilance SVF (32 B) + internal carrier (8 PolyBLEP oscs + sub + PRNG ~256 B)
    // + parameter smoothers (~256 B)
}; // Total hot working set: < 2.0 KB (fits entirely in L1d cache)
```

### 6.2 Control-Rate Decimation (`PERF-01`)

- To keep `tan()`, `exp()`, and `pow()` out of the audio sample loop while keeping Q-Link sweeps zipper-free (matching Mushin's proven 32-bit 1.6 GHz ARMv7 budget), subdivide every `process(nFrames)` call into fixed sub-blocks of at most `kCtrlBlock = 16` frames ($\approx 0.36\text{ ms}$ at $44.1\text{ kHz}$).
- Update SVF coefficients (`g, a1, a2, a3, d`), envelope coefficients (`alpha_a, alpha_r`), pan gains (`panL, panR`), and internal carrier phase increments **once per 16-sample sub-block** only if their corresponding smoothed parameter moved by $> 10^{-5}$.
- Per-sample arithmetic cost (16 bands × 2 banks × 2 cascaded stages = 64 SVF stages):
  - ~9 FLOPs per SVF stage × 64 = **576 FLOPs/sample**
  - Envelope + Multiply + Pan + Sum + Clipper = **~160 FLOPs/sample**
  - Total: **~736 FLOPs/sample** $\approx 32.5\text{ MFLOP/s}$ at $44.1\text{ kHz}$ (scalar) or **~8.1M 4-wide NEON vector ops/s** — well under $3\%$ of one Cortex-A17/A53/A72 core, leaving comfortable multi-instance headroom.

### 6.3 Thread Safety, Telemetry Gating & Lifecycle (`THR-01`)

- Parameter reads use `std::atomic<float>` via `mpc::Plugin::paramValue()` at 16-sample sub-block boundaries.
- `prepare(sampleRate, maxBlockSize)`: clamps `sampleRate` to $[8000, 192000]$, precomputes constant analysis frequencies $f_k$, forces full coefficient dirty-flag refresh, calls `reset()`.
- `reset()`: zeroes all SVF states (`s1_a, s2_a, s1_b, s2_b`), all 16 envelope states (`env`), sibilance filter/envelope state, internal oscillator phases (seeded deterministically), resets `blocksSinceReset_ = 0`, and snaps smoothers to current target values. MUST NOT call `notifyHostParameterChanged()` inside `reset()`.
- Telemetry gate: if read-only meter/visualizer parameters are added, increment `blocksSinceReset_` each `process()` call and suppress host notifications until `blocksSinceReset_ > 4`, then throttle to `~30 Hz` with `0.005f–0.008f` deadband.
- Mode switch (`L->R` $\leftrightarrow$ `R->L` $\leftrightarrow$ `Internal`): executes a 5 ms linear output crossfade or ramps gain to prevent switching clicks.
- **Known MPC OS Multi-Instance `.xpl` Quirk (`MPC OS 3.10.1.12`):** Built-in programs (`effSetProgram`) are strictly isolated per plugin instance even on the same track, whereas loading a `.xpl` file from disk applies to all same-`uid` instances on that track. Document this in `README.md` with the workaround (use built-in presets on same-track chains, or place a second instance on a separate Submix/Audio Track when loading `.xpl` files).

---

## 7. Verification & Acceptance Test Matrix

No build is considered complete until every gate below passes with zero `FAIL`s:

| Test ID | Verification Method | Pass Criterion |
|---|---|---|
| `TST-01` | **SDK Build & Validation** (`tools/build.py plugins/Vocoder`) | Clean compile for native, `arm32`, and `arm64`. `validate.py` reports 0 errors and 0 generic-slider warnings; prints all 6 resolved MPC Sample Knob FX mappings. |
| `TST-02` | **Host Simulator Suite** (`host_sim ... test --wav ...`) | 0 `FAIL` across load sequence, Parameter-0 nudge, variable block sizes (32–512), state save/restore round-trip, parameter sweep stability, and CPU benchmark. |
| `TST-03` | **Mono-Collapse Flatness (`INV-04`)** | Render stereo vocoded signal at $W = 0.0$, $W = 0.5$, $W = 1.0$. Compute $M_W[n] = y_L[n] + y_R[n]$. Assert $\max_n |M_{1.0}[n] - M_{0.0}[n]| < 10^{-5}$. |
| `TST-04` | **Crossover Polarity Flatness** | Feed broadband pink noise to Carrier and constant DC/steady-state envelopes $e_k = 1$. Verify alternating $(-1)^k$ polarity produces $< \pm 3\text{ dB}$ ripple across $100\text{–}7500\text{ Hz}$ (vs deep notches without alternation). |
| `TST-05` | **Rapid Formant Automation Stability** | Sweep `Formant` from `-12 st` to `+12 st` every 32 samples while driving full-scale impulses. Assert zero `NaN`, zero `Inf`, and peak output strictly bounded by `output_vol`. |
| `TST-06` | **Freeze State Integrity** | Feed vocal/drum burst, engage `Freeze = On`, silence modulator input. Assert envelopes remain constant ($\Delta e_k = 0$) and carrier continues outputting frozen spectrum indefinitely without drift or denormal slowdown. |
| `TST-07` | **Silence & Denormal Floor** | Feed 10 seconds of `0.0f` after full-scale impulse. Assert output decays cleanly to exact `0.0f` with no CPU spike. |
| `TST-08` | **Channel Routing Isolation** | In `L->R`, feed silence to `L` and full-scale saw to `R` (with `Mix = 100%`): assert output is silence. Swap to `R->L`: assert output is still silence (carrier silent). Feed signal to both: assert vocoded output. |
| `TST-09` | **Full-Bank Preset Gain-Staging Audit** | Render every factory preset (`0..7`) against a `-18.0 dBFS` reference modulator/carrier signal. Verify consistent browsing RMS (~`-20 dBFS` target band, no sudden loudness jumps) and **0 peak clippers (`> -1.0 dBFS`)**. |
| `TST-10` | **Chunk & Telemetry Round-Trip Integrity** | Verify `host_sim` Check 3 (`effGetChunk` → `effSetChunk` bit-exact/tolerance parameter match) passes with `blocksSinceReset_ > 4` telemetry gating, and confirm `TUI.json` passes `gen_ui` validation with all PNG strips `height <= 4096 px`. |

---

## 8. Explicit Non-Goals & Scope Boundaries

To prevent scope creep and preserve CPU/ABI discipline, the following items from [`Vocoder_research.md`](Vocoder_research.md) are **explicitly out of scope** for `SPEC-VOC-001`:

1. **Baked WAV / Pre-Computed Envelope Table Instrument (`Architecture #3`):** Requires an `instrument` plugin slot; incompatible with live audio input (`AX-01`). Belongs in a separate sibling instrument plugin if ever built.
2. **Pitch-Tracked Modulator (Autocorrelation / YIN):** Adds latency, octave-tracking jitter on non-vocal sources, and extra CPU. Deferred to a potential v2.0 appended mode if demanded.
3. **BreakTweaker MicroEdit Engine:** Noted in Turn 5 of `Vocoder_research.md` as a separate beat-slicing/granular drum-instrument concept; completely unrelated to the Vocoder FX plugin.
4. **MIDI Input or Sidechain Bus:** Impossible on standalone MPC effect slots (`AX-02`).
