# VUMeter (Klanghelm-Class Standalone Metering Engine) — Formal System Specification

- **Document Status:** Canonical Architecture & Engineering Specification (`v1.0.0`)
- **Target Platform:** Akai MPC Standalone Hardware (32-bit ARMv7 `MPC Live / Live II / One / One+ / X / Key 61 / Key 37 / Force`, 64-bit ARMv8 `MPC Live III / XL`, and `MPC Sample` Knob FX)
- **Target Firmware:** MPC OS `>= 3.10.1` (External Plugin Support); MPC Sample Firmware `>= 1.4.0` (Custom Plug-In Support)
- **Plugin Kind:** Audio Effect (`isInstrument = false`, `numInputs = 2`, `numOutputs = 2`, `wantsMidi = false`, `sendsMidi = false`, `latencySamples = 0`, `tailSamples = 1`)
- **Primary Sources:**
  - [vumeter_research.md](file:///C:/Dev/github/inmusic-software/mpc-plugin-builder-sdk-vumeter/plugins/Vumeter/doc/vumeter_research.md)
  - [ENGINEERING_CHRONOLOGY_AND_LESSONS.md](file:///C:/Dev/github/inmusic-software/mpc-plugin-builder-sdk/plugins/Mushin/doc/ENGINEERING_CHRONOLOGY_AND_LESSONS.md)
  - [framework/mpc_plugin.h](file:///C:/Dev/github/inmusic-software/mpc-plugin-builder-sdk-vumeter/framework/mpc_plugin.h)
  - [docs/ui-reference.md](file:///C:/Dev/github/inmusic-software/mpc-plugin-builder-sdk-vumeter/docs/ui-reference.md)
  - [docs/knob-fx.md](file:///C:/Dev/github/inmusic-software/mpc-plugin-builder-sdk-vumeter/docs/knob-fx.md)

---

## 0. Architectural Reconciliation Matrix (Research vs. Hardware Reality)

Before defining subsystems, every assumption in `vumeter_research.md` is audited against the actual MPC Plugin SDK (`mpc_plugin.h` + `TUI.json`) and 32-bit ARMv7 hardware findings (`MPC Live Mk II`, `MPC OS 3.10.1.12`):

| Research Proposal (`vumeter_research.md`) | Hardware / SDK Reality | Disposition |
|---|---|---|
| Pure C++ / no JUCE dependency | Mandatory (`framework/mpc_plugin.h`, MIT, zero external deps). | **ADOPTED** |
| C++ draw callback blitting bitmaps directly + dirty-rect software blitter + `static` C++ bitmap cache | MPC VST2 plugins have **no native UI draw callback**. All rendering is declarative via `Plugin Skins/TUI.json` (`Image` with `imageType: "FilmStrip"`), driven by VST parameters updated via `notifyHostParameterChanged()`. Texture caching and dirty-rect compositing are owned by MPC OS's GPU compositor. | **OVERRIDDEN** (Declarative `TUI.json` `FilmStrip` telemetry architecture) |
| 128-frame vertical needle strip (`320 × 200 × 128 = 25,600 px` tall) | 32-bit MPC OpenGL ES enforces a hard max texture height of **`<= 4096 px`**. Any taller strip fails to load or renders black. | **OVERRIDDEN** (`<= 4096 px` vertical strips: `32` frames × `128 px` = `4096 px` or `36` frames × `112 px` = `4032 px`, scaled cleanly over a full-res static faceplate) |
| 2-strip needle + shadow separation over static faceplate | Supported natively in `TUI.json` by stacking a full-res static faceplate `Image` (`Regular`) beneath a transparent `FilmStrip` needle+shadow layer (or 2 stacked `FilmStrip` layers bound to the same parameter handle). | **ADOPTED & ADAPTED** (Static crisp faceplate + single combined transparent needle+shadow `FilmStrip` per meter to halve texture memory and GPU overdraw; faceplate themes swapped via `IndexedEnabling`) |
| Block-rate / decimated VU ballistics (~0.02% audio CPU, stackable 10+ instances) | Confirmed optimal for ARMv7 `1.6 GHz`; block/16-sample sub-block updates eliminate per-sample transcendentals. | **ADOPTED** |
| Lock-free `std::atomic<float>` telemetry pushed to UI | Telemetry is exposed as read-only VST parameters pushed via `set()` + `notifyHostParameterChanged()` from `process()`, strictly gated by `blocksSinceReset_ > 4`, throttled to `~30 Hz`, with deadband `>= 0.006f` to prevent `audioMasterAutomate` queue saturation across 10+ instances. | **ADOPTED WITH HARD GATES** |
| 4 Q-Link knobs (`Trim`, `Ref`, `Channel Mode`, `Monitor Filter`) | Expanded into coherent 4-control Q-Link groups on `TUI.json` + mandatory 3+3 `knobs`/`shiftKnobs` mapping in `plugin.json` for MPC Sample Knob FX. | **ADOPTED & EXTENDED** |

---

## 1. System Identity, Contracts & Permanent Invariants

### 1.1 Plugin Metadata (Immutable Post-Release)

| Field | Value / Rule |
|---|---|
| `name` | `"VUMeter"` (placeholder until user confirms final product name) |
| `manufacturer` / `vendor` | `<Manufacturer>` (must be explicitly supplied by user before scaffolding) |
| `shortName` | `"VU Meter"` (`<= 12` chars, for MPC Sample Knob FX) |
| `uid` / `MPC_FOURCC` | Assigned deterministically at scaffold (`plugin.json` `uid` MUST match `MPC_FOURCC(...)` in C++) |
| `version` | `1000` (`1.0.0.0`) |
| `kind` | `"effect"` (`isInstrument = false`) |
| `numInputs` / `numOutputs` | `2` / `2` (in-place safe stereo) |
| `latencySamples` | `0` |
| `tailSamples` | `1` (no tail) |

### 1.2 Hard Real-Time & Host Invariants

1. **Zero Audio-Thread Allocation / I/O / Locks:** `process()` performs zero heap allocations, zero mutexes, zero filesystem access, zero logging.
2. **Variable Block Size Safety:** `numFrames` varies dynamically (`32` to `512`+ samples; host `maxBlockSize` is an upper bound, not a guarantee). All block-rate coefficients recompute from `dt = numFrames / sampleRate` or fixed `16`-sample sub-blocks.
3. **In-Place Buffer Safety:** `ctx.inputs[c]` and `ctx.outputs[c]` frequently alias. Read `inL = ctx.inputs[0][i]`, `inR = ctx.inputs[1][i]` before writing `ctx.outputs[0][i]`, `ctx.outputs[1][i]`.
4. **Denormal & NaN Immunity:** `ScopedDenormalsOff` is active in `mpc_plugin.h`; all biquad/ballistic states clamp finite inputs and guard denominators with $\epsilon = 10^{-12}$.
5. **Parameter 0 Nudge Safety:** Host nudges Parameter `0` on every load. Parameter `0` MUST be harmless (`Output Trim`, default `0.0 dB`, smoothed, zero side effects).
6. **Chunk Round-Trip Purity (`blocksSinceReset_ > 4`):** No telemetry parameter (`kMeterVuL` .. `kMeterClipR`) may call `set()` or `notifyHostParameterChanged()` until `blocksSinceReset_ > 4`. On `reset()`, all meter accumulators reset to `0.0` (or `0.5` for bipolar correlation) and `blocksSinceReset_ = 0`.
7. **Parameter Index Permanence:** Indices `0..25` are permanently frozen once released. Any future parameters MUST append at index `>= 26`.

---

## 2. Signal Flow & Mathematical DSP Specification

### 2.1 End-to-End Signal Graph

```
Stereo Input (inL, inR)
   │
   ├──► [1. Input Trim Gain (smoothed, -24..+24 dB)]
   │        └─ Fast-path: bypassed when |trimDb| < 0.001 dB and not ramping
   │
   ├──► [2. Phase Invert / Polarity (Optional L/R flip? No—keep lean) & Channel Matrix Tap]
   │        ├─ Audio Pass-Through Path:
   │        │     ├─ Monitor Mode == Normal (Off): passes trimmed stereo (L, R) unmodified (bit-exact if Trim == 0 dB & Monitor == Off)
   │        │     └─ Monitor Mode != Off: applies Monitoring Listen Filter / M-S / Mono Audition to audio output
   │        │
   │        └─ Analysis Tap Path (feeds meters according to Channel Mode):
   │              ├─ 0: STEREO   -> chA = L,            chB = R
   │              ├─ 1: M/S      -> chA = 0.5*(L + R),  chB = 0.5*(L - R)
   │              ├─ 2: SUM (L+R)-> chA = 0.5*(L + R),  chB = 0.5*(L + R)
   │              └─ 3: DIFF(L-R)-> chA = 0.5*(L - R),  chB = 0.5*(L - R)
   │
   ├──► [3. Analysis / Monitor Filter (2nd-order SVF / Biquad, optional)]
   │        ├─ 0: OFF  (bypassed — zero FLOPs)
   │        ├─ 1: SUB  (LPF @ 120 Hz, Q = 0.7071 — kick/bass sub check)
   │        ├─ 2: MID  (BPF 300 Hz .. 3000 Hz, cascaded HPF 300 Hz + LPF 3 kHz)
   │        └─ 3: AIR  (HPF @ 3000 Hz, Q = 0.7071 — sibilance/hi-hat check)
   │        (Filter Scope switch: Meter-Only vs. Audition+Meter)
   │
   ├──► [4. Parallel Metering Detectors (Block / Sub-block Rate)]
   │        ├─ A. IEC 60268-17 Analog VU Ballistics (chA, chB)
   │        ├─ B. PPM / Peak Envelope + Peak-Hold + Clip Latch (chA, chB)
   │        ├─ C. Crest Factor / Dynamic Density (PPM_dB - VU_dB)
   │        └─ D. Phase Correlation Integrator (always computed on L, R pre-matrix)
   │
   └──► [5. Telemetry Dispatcher (Gated: blocksSinceReset_ > 4, Throttled: ~30 Hz, Deadbanded)]
            └─ Writes normalized [0..1] telemetry params -> notifyHostParameterChanged()
```

### 2.2 Calibration & Reference Level Mathematics

- **Input Trim:**
  $$g_{\text{trim}} = 10^{\text{trim\_dB} / 20}, \quad \text{trim\_dB} \in [-24.0, +24.0]$$
  Smoothed via 1-pole coefficient $\alpha_{\text{smooth}} = 1 - e^{-1 / (0.015 \cdot f_s)}$ (~15 ms zipper-free ramp).
- **VU Reference Calibration (`Ref Level`):**
  Let $R_{\text{dBFS}} \in [-24.0, -6.0]$ (default `-18.0 dBFS`, standard EBU/Klanghelm studio calibration).
  For a full-scale sine wave of RMS amplitude $A_{\text{rms}}$, a sine at $R_{\text{dBFS}}$ has:
  - Peak amplitude $A_{\text{peak}} = 10^{R_{\text{dBFS}}/20}$
  - RMS amplitude $A_{\text{rms}} = A_{\text{peak}} / \sqrt{2}$
  - Mean full-wave rectified amplitude $A_{\text{rect}} = \frac{2}{\pi} A_{\text{peak}} = \frac{2\sqrt{2}}{\pi} A_{\text{rms}} \approx 0.900316 \cdot A_{\text{rms}}$
  - Therefore, to make a continuous sine wave at $R_{\text{dBFS}}$ (RMS = $R_{\text{dBFS}}$, i.e., peak = $R_{\text{dBFS}} + 3.0103\text{ dB}$, or AES17 RMS convention where `0 dBFS` sine has RMS = `0 dBFS` — we MUST choose one convention explicitly!):
    - **Canonical Convention (DAW / Klanghelm VUMT Standard):** A `1 kHz` sine wave with **peak amplitude** $10^{R_{\text{dBFS}}/20}$ (which reads `R_dBFS` on a peak meter and `R_dBFS - 3.01 dB` on uncompensated RMS, OR **AES17 RMS = `R_dBFS`** where a `0 dBFS` full-scale sine reads `0 dBFS` RMS).
    - **Formal Choice (AES17 / Klanghelm VUMT Default):** A `1 kHz` sine wave with peak amplitude $A_{\text{peak}} = 10^{R_{\text{dBFS}}/20}$ has mean rectified value $\frac{2}{\pi} A_{\text{peak}}$. Scaling the rectified detector by:
      $$G_{\text{cal}} = \frac{\pi}{2} \cdot 10^{-R_{\text{dBFS}} / 20}$$
      guarantees that a `1 kHz` sine wave with peak `-18.0 dBFS` yields rectified steady-state output `= 1.0000` (`= 0.00 VU`)!
    - *(Verify in test suite: `1 kHz` sine at peak `10^(-18/20) = 0.125893` -> steady-state VU reads `0.00 VU ± 0.05 dB`.)*

### 2.3 IEC 60268-17 Analog VU Ballistics (2nd-Order Under-Damped Mechanical Model)

IEC 60268-17 specifies:
- Rise time from rest to `99%` of steady-state (`-0.087 dB`): $T_r = 300\text{ ms} \pm 10\%$
- Overshoot: $1.0\% \le M_p \le 1.5\%$ (`+0.09 dB` to `+0.13 dB`)
- Fall time: symmetric (`300 ms`)

Continuous-time 2nd-order prototype:
$$H(s) = \frac{\omega_n^2}{s^2 + 2 \zeta \omega_n s + \omega_n^2}$$

Solving for overshoot $M_p = e^{-\pi \zeta / \sqrt{1 - \zeta^2}} = 0.0125$ (`1.25%` midpoint):
- $\zeta = \frac{-\ln(0.0125)}{\sqrt{\pi^2 + (\ln 0.0125)^2}} \approx \mathbf{0.8125}$
- Time to `99%` on step response for $\zeta = 0.8125$ occurs at $\omega_n t_{99} \approx 4.28$, giving:
  $$\omega_n = \frac{4.28}{0.300\text{ s}} \approx \mathbf{14.27\text{ rad/s}}$$
  *(Adjustable via `Ballistics` mode: `VU (300ms)` $\omega_n = 14.27, \zeta = 0.8125$; `VU Fast (150ms)` $\omega_n = 28.54, \zeta = 0.8125$; `PPM DIN` asymmetric 1-pole; `PPM BBC` asymmetric 1-pole.)*

**Block-Rate Discretization (Low-CPU Decimated Engine):**
1. Per block of $N$ frames (`dt = N / sampleRate`), compute mean full-wave rectified level:
   $$r_A = \frac{G_{\text{cal}}}{N} \sum_{i=0}^{N-1} |x_A[i]|, \quad r_B = \frac{G_{\text{cal}}}{N} \sum_{i=0}^{N-1} |x_B[i]|$$
2. Advance the 2nd-order state-space ODE using **semi-implicit (symplectic) Euler** (unconditionally stable for $\omega_n \Delta t \ll 1$, since at $N = 512, f_s = 44100$, $\omega_n \Delta t = 14.27 \times 0.0116 = 0.165 \ll 2$):
   $$\text{For sub-step } \Delta t \le 4\text{ ms (split block if } N/f_s > 0.004\text{ s):}$$
   $$v \leftarrow v + \Delta t \cdot \left(\omega_n^2 (r - y) - 2 \zeta \omega_n v\right)$$
   $$y \leftarrow \max(0.0,\; y + \Delta t \cdot v)$$
3. **Cost:** 1 multiply-add per sample for rectification + 6 FLOPs per block for the ODE = **< 0.01% CPU** on ARMv7.

### 2.4 Non-Linear Analog VU Scale Taper (`dB -> [0, 1]` Frame Index)

Real Sifam/Modutec/Klanghelm VU scales are **linear in voltage (percentage deflection)** rather than linear in dB, which naturally expands `-3 dB` to `+3 dB` across the upper ~30% of the arc:

| VU Reading | Linear Ratio $y = 10^{\text{VU}/20}$ | Arc Position $u \in [0, 1]$ |
|---|---|---|
| $-\infty$ / $\le -20\text{ VU}$ | $\le 0.100$ | `0.000` (left stop, `-45°`) |
| `-10 VU` | `0.316` | `0.164` |
| `-7 VU` | `0.447` | `0.264` |
| `-5 VU` | `0.562` | `0.352` |
| `-3 VU` | `0.708` | `0.463` |
| `0 VU` | `1.000` | `0.686` (`+16.7°`, start of red zone) |
| `+1 VU` | `1.122` | `0.779` |
| `+2 VU` | `1.259` | `0.883` |
| `+3 VU` | `1.4125` | `1.000` (right stop, `+45°`) |

Exact mapping formula (no `log10` needed on the audio thread!):
$$u_{\text{VU}} = \text{clamp}\left(\frac{y - 0.1000}{1.4125 - 0.1000},\; 0.0,\; 1.0\right)$$
Notice the huge bonus: because an analog VU scale IS linear in voltage from `-20 VU` (`0.100`) to `+3 VU` (`1.4125`), **we compute needle position directly from linear state $y$ with zero `log10()` calls**!

### 2.5 PPM / Peak / Clip / Crest Factor Detectors

- **Block Peak Scan:**
  $$p_A = \max_{0 \le i < N} |x_A[i]|, \quad p_B = \max_{0 \le i < N} |x_B[i]|$$
- **PPM Envelope (Block-Rate Asymmetric 1-Pole):**
  - **DIN 45406:** $\tau_{\text{atk}} = 5\text{ ms}$, $\tau_{\text{rel}} = 1500\text{ ms}$
  - **BBC (IEC Type IIa):** $\tau_{\text{atk}} = 10\text{ ms}$, $\tau_{\text{rel}} = 2800\text{ ms}$
  - **Digital Peak:** $\tau_{\text{atk}} = 0\text{ ms}$ (instant), $\tau_{\text{rel}} = 600\text{ ms}$
  $$e_{\text{ppm}} \leftarrow \begin{cases} p + e^{-\Delta t / \tau_{\text{atk}}}(e_{\text{ppm}} - p) & p > e_{\text{ppm}} \\ p + e^{-\Delta t / \tau_{\text{rel}}}(e_{\text{ppm}} - p) & p \le e_{\text{ppm}} \end{cases}$$
- **Clip / Peak LED Latch (`Peak LED`):**
  - Triggers when $p_{\text{dBFS}} \ge \text{PeakThresh}$ (default `-0.5 dBFS`, configurable `-6.0..0.0 dBFS`).
  - Holds lit for `1.5 s` (or until `Peak Reset` toggle is pulsed).
- **Crest Factor (Dynamic Density):**
  - Computed at telemetry update rate (`~30 Hz`, outside the inner audio loop) so `log10f` runs only 30 times/sec:
    $$\text{Crest}_{\text{dB}} = 20 \log_{10}(\max(e_{\text{ppm}}, 10^{-6})) - \left(20 \log_{10}(\max(y_{\text{vu}}, 10^{-6})) + R_{\text{dBFS}}\right)$$
  - Normalized to `[0, 1]` over `[0 dB, 24 dB]`: $u_{\text{crest}} = \text{clamp}(\text{Crest}_{\text{dB}} / 24.0,\; 0.0,\; 1.0)$.

### 2.6 Phase Correlation Integrator

Always computed on stereo `(L, R)` pre-matrix, decimated by `4x` (every 4th sample) for minimal CPU:
- Block sums: $S_{LR} = \sum L \cdot R$, $S_{LL} = \sum L^2$, $S_{RR} = \sum R^2$
- Leaky 1-pole integration ($\tau_{\text{corr}} = 250\text{ ms}$):
  $$I_{LR} \leftarrow I_{LR} + \alpha_c (S_{LR}/N_4 - I_{LR}), \quad I_{LL} \leftarrow I_{LL} + \alpha_c (S_{LL}/N_4 - I_{LL}), \quad I_{RR} \leftarrow I_{RR} + \alpha_c (S_{RR}/N_4 - I_{RR})$$
- At `~30 Hz` telemetry tick:
  - If $I_{LL} + I_{RR} < 10^{-9}$ (silence): $\rho \leftarrow 0.0$ (center).
  - Else: $\rho = \text{clamp}\left(\frac{I_{LR}}{\sqrt{I_{LL} \cdot I_{RR}} + 10^{-12}},\; -1.0,\; +1.0\right)$.
  - Normalized parameter value: $u_{\text{corr}} = 0.5 \cdot (\rho + 1.0) \in [0, 1]$ (`0.0 = -1`, `0.5 = 0`, `1.0 = +1`).

### 2.7 Monitor / Analysis Filters (Zero-Overhead Bypass)

- Standard 2nd-order Butterworth SVF/biquads (`Q = 0.70710678`), coefficients computed only in `prepare()` or `parameterChanged()` (zero per-sample trig).
- **Zero-FLOP Bypass:** When `Filter Mode == 0 (Off)` AND `Channel Mode == 0 (Stereo)` AND `|Trim| < 0.001 dB` AND `Monitor Audition == Off`, audio pass-through performs **zero modifications** to `ctx.outputs` (when in-place) or a single `memcpy` (when out-of-place).

---

## 3. Canonical Parameter Table (`enum Params`)

> **IMMUTABILITY RULE:** Indices `0..21` are permanent. Append new parameters at `>= 22`.

### 3.1 Interactive User Parameters (Indices `0..11`) — Saved in Presets

| Idx | `id` | UI `name` | Kind | Range / Choices | Default | Unit | Preset? | Notes |
|---:|---|---|---|---|---|---:|:---:|---|
| 0 | `trim` | `Trim` | Float | `-24.0 .. +24.0` | `0.0` | `dB` | Yes | **Param 0** (host-nudge safe). Smoothed input/output gain trim. |
| 1 | `ref_level` | `Ref Level` | Int | `-24 .. -6` | `-18` | `dBFS` | Yes | `0 VU` calibration reference (`-18` studio, `-14` modern, `-12` loud). |
| 2 | `meter_mode` | `Meter Mode` | Choice | `VU`, `VU Fast`, `PPM DIN`, `PPM BBC`, `Peak` | `0` (`VU`) | — | Yes | Selects ballistic engine for needles. |
| 3 | `chan_mode` | `Chan Mode` | Choice | `Stereo`, `M/S`, `Sum`, `Diff` | `0` (`Stereo`) | — | Yes | Matrix feeding dual meters. |
| 4 | `mon_filter` | `Filter` | Choice | `Off`, `Sub <120`, `Mid`, `Air >3k` | `0` (`Off`) | — | Yes | Band-limiting analysis/audition filter. |
| 5 | `mon_audition` | `Audition` | Bool | `Off`, `On` | `0` (`Off`) | — | Yes | When `On`, routes active `Chan Mode` + `Filter` to audio output for listening check. |
| 6 | `peak_thresh` | `Peak LED` | Float | `-6.0 .. 0.0` | `-0.5` | `dBFS` | Yes | Threshold that triggers Peak/Clip LEDs. |
| 7 | `peak_hold` | `Peak Hold` | Choice | `Off`, `1.5s`, `3.0s`, `Inf` | `1` (`1.5s`) | — | Yes | Peak LED hold duration. |
| 8 | `peak_reset` | `Clip Rst` | Bool | `Off`, `Reset` | `0` | — | No | Momentary/toggle reset for latched Peak/Clip LEDs. |
| 9 | `mono_check` | `Mono` | Bool | `Off`, `On` | `0` (`Off`) | — | Yes | Quick mono sum audition (`0.5*(L+R)` to both outputs). |
| 10 | `dim_20` | `Dim -20` | Bool | `Off`, `On` | `0` (`Off`) | — | Yes | Monitor dim (`-20 dB` output pad, does not affect meter reading). |
| 11 | `corr_enable` | `Corr Mtr` | Bool | `Off`, `On` | `1` (`On`) | — | Yes | Enables/disables phase correlation detector (saves CPU when Off). |

### 3.2 Read-Only Telemetry Parameters (Indices `12..19`) — Excluded from Presets

> **GATING RULE:** `automatable = false` (or `true` if MPC skin binding requires it—verify against Mushin's telemetry params; Mushin keeps `automatable = true` and excludes from `addProgram` + gates with `blocksSinceReset_ > 4`). Never written during `reset()` or blocks `0..4`. Throttled at `~30 Hz` (`samplesPerTick = sampleRate / 30.0`) with deadband `0.006f` (except clip LEDs which notify immediately on `0->1` edge).

| Idx | `id` | UI `name` | Kind | Range | Default | Bound `TUI.json` Widget |
|---:|---|---|---|---|---|---|
| 12 | `vu_l` | `Meter L` | Float | `0.0 .. 1.0` | `0.0` | Left Needle `FilmStrip` (`32` frames) |
| 13 | `vu_r` | `Meter R` | Float | `0.0 .. 1.0` | `0.0` | Right Needle `FilmStrip` (`32` frames) |
| 14 | `peak_l` | `Peak L` | Bool | `0 .. 1` | `0` | Left Clip/Peak LED `FilmStrip` (`2` frames) |
| 15 | `peak_r` | `Peak R` | Bool | `0 .. 1` | `0` | Right Clip/Peak LED `FilmStrip` (`2` frames) |
| 16 | `corr_val` | `Corr` | Float | `0.0 .. 1.0` | `0.5` | Phase Correlation Bar `FilmStrip` (`25` frames, center=`12`) |
| 17 | `crest_val` | `Crest` | Float | `0.0 .. 1.0` | `0.0` | Dynamic Density / Crest Bar `FilmStrip` (`25` frames) |
| 18 | `vu_l_db` | `Read L` | Float | `-20.0 .. +3.0` | `-20.0` | Numeric readout label (optional, formatted `dB`) |
| 19 | `vu_r_db` | `Read R` | Float | `-20.0 .. +3.0` | `-20.0` | Numeric readout label (optional, formatted `dB`) |

### 3.3 UI-Only Preference Parameter (Index `20`) — Excluded from Presets

| Idx | `id` | UI `name` | Kind | Choices | Default | Notes |
|---:|---|---|---|---|---|---|
| 20 | `ui_theme` | `Theme` | Choice | `Cream`, `Dark`, `Amber`, `Neon` | `0` (`Cream`) | Drives `IndexedEnabling` faceplate switcher. Saved in project chunk, **excluded** from `addProgram()` and program-change notifications (Mushin Lesson #6). |

---

## 4. MPC Sample Knob FX Mapping (`plugin.json`)

Every effect MUST ship a 3 + 3 Knob FX mapping (`docs/knob-fx.md`). On MPC Sample there is no touchscreen skin, so these 6 knobs provide complete gain-staging & audition utility:

```json
{
  "shortName": "VU Meter",
  "knobs": [
    { "parameter": 0, "label": "Trim" },
    { "parameter": 4, "label": "Filter" },
    { "parameter": 9, "label": "Mono" }
  ],
  "shiftKnobs": [
    { "parameter": 1, "label": "Ref dB" },
    { "parameter": 5, "label": "Audition" },
    { "parameter": 10, "label": "Dim -20" }
  ]
}
```

---

## 5. Declarative UI & FilmStrip Architecture (`TUI.json` / `Q-Links.json`)

### 5.1 Screen Geometry & Tab Architecture (`1280 × 628`)

Single-page primary workflow (**Tab 1: `METER`**) so the user never leaves the needles while mixing, plus an optional **Tab 2: `CAL & MON`** (or compact 1-tab layout with all 8 primary controls below the dual meters):

- **Recommended Layout: 1 Primary Tab (`METER`)** with 2 clean Q-Link Banks (8 controls total in Row 0 & Row 1 below the dual analog meters, or 2 columns of 4 on the left/right):
  - **Top Zone (`y = 0..370`, full width `0..1280`):**
    - Left VU Meter housing (`x = 40, y = 24, w = 576, h = 288`):
      - Layer 0: Static high-res faceplate (`576 × 288`, switched across 4 themes via `IndexedEnabling` on `Param 20`).
      - Layer 1: Left Needle+Shadow `FilmStrip` (`Param 12`, `acceptsHWFocus: "No"`).
      - Layer 2: Left Peak LED `FilmStrip` (`Param 14`, `2` frames, `acceptsHWFocus: "No"`).
    - Right VU Meter housing (`x = 664, y = 24, w = 576, h = 288`):
      - Layer 0: Static high-res faceplate (`576 × 288`, `IndexedEnabling` on `Param 20`).
      - Layer 1: Right Needle+Shadow `FilmStrip` (`Param 13`, `acceptsHWFocus: "No"`).
      - Layer 2: Right Peak LED `FilmStrip` (`Param 15`, `2` frames, `acceptsHWFocus: "No"`).
    - **Telemetry Strip (`y = 322..366`):**
      - Left half (`x = 40, w = 576, h = 36`): Phase Correlation Bar `FilmStrip` (`Param 16`, `25` frames, `-1 .. 0 .. +1`, `acceptsHWFocus: "No"`).
      - Right half (`x = 664, w = 576, h = 36`): Crest / Dynamic Density Bar `FilmStrip` (`Param 17`, `25` frames, `0 .. 24 dB`, `acceptsHWFocus: "No"`).
  - **Bottom Control Deck (`y = 384..616`, 2 Rows × 4 Columns = 8 Q-Link Slots, Row-Major Q-Link Groups):**
    - **Q-Link Group 1 (Row 0 — Calibration & Mode):**
      1. `Trim` (`Param 0`) — Bipolar knob
      2. `Ref Level` (`Param 1`) — Stepped knob (`-24..-6 dBFS`)
      3. `Meter Mode` (`Param 2`) — Choice knob (`overlay: "menu"` + `stringReplacements`)
      4. `Chan Mode` (`Param 3`) — Choice knob (`overlay: "menu"` + `stringReplacements`)
    - **Q-Link Group 2 (Row 1 — Monitoring & Theme):**
      5. `Filter` (`Param 4`) — Choice knob (`overlay: "menu"` + `stringReplacements`)
      6. `Audition` (`Param 5`) — Illuminated toggle switch
      7. `Mono` (`Param 9`) — Illuminated toggle switch
      8. `Theme` (`Param 20`) — Choice knob (`Cream / Dark / Amber / Neon`, `overlay: "menu"` + `stringReplacements`)
  - **Tab 2 (`SETUP`):** Secondary calibration controls (`Peak LED` threshold `Param 6`, `Peak Hold` `Param 7`, `Clip Rst` `Param 8`, `Dim -20` `Param 10`, `Corr Mtr` `Param 11`) arranged in a clean 4-control Q-Link block + numeric `Read L` / `Read R` labels.

### 5.2 Strict Texture & FilmStrip Budget (`<= 4096 px` OpenGL ES Cap)

Every single PNG asset obeys `height <= 4096 px` (Mushin Lesson #3):

| Asset File | Type | Frame Size (`W × H`) | Frames | Total PNG (`W × H`) | Uncompressed RGBA RAM |
|---|---|---|---:|---|---:|
| `faceplate_cream.png` | `Regular` | `576 × 288` | 1 | `576 × 288` | `0.66 MB` |
| `faceplate_dark.png` | `Regular` | `576 × 288` | 1 | `576 × 288` | `0.66 MB` |
| `faceplate_amber.png` | `Regular` | `576 × 288` | 1 | `576 × 288` | `0.66 MB` |
| `faceplate_neon.png` | `Regular` | `576 × 288` | 1 | `576 × 288` | `0.66 MB` |
| `needle_strip.png` | `FilmStrip` | `384 × 128` | `32` | `384 × 4096` | `6.29 MB` |
| `peak_led.png` | `FilmStrip` | `32 × 32` | `2` | `32 × 64` | `0.01 MB` |
| `corr_bar.png` | `FilmStrip` | `576 × 36` | `25` | `576 × 900` | `2.07 MB` |
| `crest_bar.png` | `FilmStrip` | `576 × 36` | `25` | `576 × 900` | `2.07 MB` |
| **Total Skin Assets** | | | | **All `<= 4096 px`** | **`~13.1 MB`** |

- **Angular Resolution:** `32` frames over `90°` (`-45°` to `+45°`) = `2.90°` per frame, scaled `1.5×` cleanly by the GPU over the razor-sharp `1:1` static faceplate.
- **Deterministic Asset Pipeline:** A self-contained Python script (`tools/gen_vumeter_assets.py` using Pillow) generates all faceplates (exact arc ticks at `-20, -10, -7, -5, -3, -2, -1, 0, +1, +2, +3`, red overload arc `0..+3`, subtle glass vignette, brushed bezel), the 32-frame anti-aliased tapered needle + Gaussian drop shadow (`+4px X, +5px Y`), peak LEDs, and 25-frame correlation/crest bars.

### 5.3 Mandatory `TUI.json` Hygiene Rules (Mushin Lessons)

1. Generate and serialize `TUI.json` exclusively via `tools/gen_ui.py` (`gen_ui.Obj` + `gen_ui.dump_json`) to preserve duplicate `"version"` keys in overlays.
2. Any recursive JSON walker MUST test `isinstance(o, gen_ui.Obj)` **before** `isinstance(o, list)`.
3. Every static `Text` label MUST set `"handleName": "Invalid"` and `"showWhenDataModelInvalid": "Show"`.
4. Every meter `Image` (`Regular` or `FilmStrip`) MUST set `"acceptsHWFocus": "No"` and sit **before/behind** interactive controls in `componentsData`.
5. Every `choiceParam` (`Param 2, 3, 4, 7, 20`) MUST have matching `"Parameter N"` entries in `stringReplacements`.

---

## 6. Performance & Multi-Instance Stacking Budget (12+ Instances)

Target hardware: **Akai MPC Live Mk II** (`32-bit ARMv7`, `1.6 GHz`, `2 GB RAM`, `MPC OS 3.10.1.12`).

| Resource | Per-Instance Budget | 12 Stacked Instances | Engineering Mechanism |
|---|---:|---:|---|
| **Audio CPU (Idle / Bypass)** | `< 0.01%` | `< 0.12%` | Fast-path pass-through when `Trim == 0 dB`, `Filter == Off`, `Audition == Off`, `Mono == Off`, `Dim == Off`. |
| **Audio CPU (Active Metering)** | `< 0.03%` | `< 0.36%` | Block-rate VU ODE (6 FLOPs/block), `4x` decimated correlation, zero `log10`/`pow`/`exp` in inner sample loop. |
| **`audioMasterAutomate` Rate** | `<= 6` params × `30 Hz` (only when delta `>= 0.006f`) | `0` msgs/sec on silent tracks; bounded on active tracks | `~30 Hz` sample-counter throttle + `0.006f` deadband + `blocksSinceReset_ > 4` gate. |
| **Texture RAM** | Shared by MPC OS skin cache per plugin UID | `~13.1 MB` total | All strips `<= 4096 px`; single shared `needle_strip.png` reused for L & R across all 4 themes. |

---

## 7. Factory Presets Matrix (7 Built-In Programs)

`addProgram()` writes ONLY indices `0..11` (stopping before telemetry `12..19` and `ui_theme` `20`):

| # | Program Name | Trim | Ref | Meter Mode | Chan Mode | Filter | Audition | Peak LED | Hold | Mono | Dim | Corr |
|---:|---|---:|---:|---|---|---|---|---:|---:|---|---|---|
| 0 | `Init (-18 VU)` | `0.0` | `-18` | `VU` | `Stereo` | `Off` | `Off` | `-0.5` | `1.5s` | `Off` | `Off` | `On` |
| 1 | `Modern (-14 VU)` | `0.0` | `-14` | `VU` | `Stereo` | `Off` | `Off` | `-0.3` | `1.5s` | `Off` | `Off` | `On` |
| 2 | `Master (-12 VU)` | `0.0` | `-12` | `VU` | `Stereo` | `Off` | `Off` | `-0.1` | `3.0s` | `Off` | `Off` | `On` |
| 3 | `Drum Bus (DIN)` | `0.0` | `-18` | `PPM DIN` | `Stereo` | `Off` | `Off` | `-0.5` | `1.5s` | `Off` | `Off` | `On` |
| 4 | `Mid / Side Width` | `0.0` | `-18` | `VU` | `M/S` | `Off` | `Off` | `-0.5` | `1.5s` | `Off` | `Off` | `On` |
| 5 | `Sub Check (<120)` | `0.0` | `-18` | `VU` | `Stereo` | `Sub <120` | `On` | `-0.5` | `1.5s` | `Off` | `Off` | `On` |
| 6 | `Mono Compat` | `0.0` | `-18` | `VU` | `Sum` | `Off` | `Off` | `-0.5` | `1.5s` | `On` | `Off` | `On` |

---

## 8. Verification & Acceptance Criteria Matrix

A build is **NOT** complete until every gate passes:

| Gate | Tool / Test | Pass Criterion |
|---|---|---|
| **G1. Build & Cross-Compile** | `python tools/build.py plugins/Vumeter` | Native + `arm32` + `arm64` build with `0` errors and `0` generic-slider warnings. |
| **G2. Package Validation** | `tools/validate.py` | `plugin.json` `uid` == `MPC_FOURCC`, names match folder, Knob FX 3+3 mapping resolves cleanly, all PNG heights `<= 4096 px`. |
| **G3. Host Simulator** | `.sdk-tools/host_sim.exe ... test --wav ...` | `0` FAILs; Check 3 (`effGetChunk` → `effSetChunk` round-trip) passes cleanly (verifies `blocksSinceReset_ > 4` telemetry gate). |
| **G4. Calibration Accuracy** | Synthetic `1 kHz` sine at `-18.0 dBFS` peak | Steady-state `vu_l`/`vu_r` == `0.686 ± 0.005` (`0.00 VU ± 0.05 dB`). |
| **G5. IEC 60268-17 Ballistics** | Step-on `1 kHz` `-18 dBFS` sine | Reaches `99%` of `0 VU` in `300 ms ± 30 ms`; peak overshoot `1.0%–1.5%`. |
| **G6. Phase Correlation** | `L == R` -> `corr_val == 1.0`; `L == -R` -> `corr_val == 0.0`; silence -> `0.5` | Exact bounds within `±0.01`. |
| **G7. Pass-Through Purity** | `Init` preset, `Trim = 0 dB`, `Audition = Off`, `Mono = Off`, `Dim = Off` | Output samples bit-identical to input samples (`max |out - in| == 0.0f`). |
| **G8. Hardware Smoke Test** | MPC Live II (`MPC OS 3.10.1+`) | Dual needles animate smoothly at ~30 Hz, 4 themes swap via `Theme` knob without altering preset params, 12 stacked instances show flat CPU meter, zero black/missing strips. |
