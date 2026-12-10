# Mushin — Macros Fundamentals & Architecture

This document explains the design, mathematics, bidirectional state model, persistence format, and host/UI synchronization behind **Mushin's 8 Performance Macros** (`EXHAUSTION` through `SMASH`).

All implementation references point to [`src/Mushin.cpp`](../src/Mushin.cpp), [`ui.json`](../ui.json), and [`framework/mpc_plugin.h`](../../../framework/mpc_plugin.h).

---

## 1. Design Philosophy

On standalone Akai MPC hardware, performers need immediate, full-chain sound mangling without tab-diving across `SATURATION`, `FILTER`, `LFO`, `LFO MTX`, `GATE`, `PUMP`, and `DLY+LIM`. Mushin solves this with a dedicated **`MAIN`** lead tab hosting **8 performance macros** arranged as **2 hardware Q-Link banks of 4**.

Four architectural principles govern how these macros work:

1. **Parameter-Level Projection (Not Hidden DSP Offsets):**
   `process()` never reads `kMacroExhaustion..kMacroSmash` directly. Instead, moving any macro recomputes the affected target parameters in `applyMacros()`, writes them through `setTargetParam()`, and notifies the host (`audioMasterAutomate`). Every detail tab therefore reflects macro movement live, and the DSP engine stays completely decoupled from macro logic.
2. **Non-Destructive & Reversible (`baseValues_[]`):**
   Mushin maintains a shadow array `baseValues_[kNumParams]` holding the un-modulated ("dry patch") value of every parameter. Sweeping a macro to `100%` and returning it to `0%` restores the exact original preset—including bypass switches, routing modes, delay sync, and trance gate patterns.
3. **Bidirectional Editing:**
   If a performer turns up a macro and then tweaks a detail control (e.g., `A Cutoff` or `Drive`), `updateBaseFromTarget()` algebraically inverts the macro formula so `baseValues_[]` updates cleanly instead of fighting or snapping back on the next macro move.
4. **Full-Bank Recomputation (Zero Drift):**
   Whenever any macro moves, `applyMacros()` recomputes *all* macro-controlled targets from `baseValues_[]` in a single deterministic pass. Because targets are never mutated via incremental deltas, stacking multiple macros (such as `CHOKE` + `KINETIC MOD` + `RESONATOR` on the dual filters) is order-independent and drift-free.

---

## 2. Parameter Layout & Hardware Mapping

The 8 macros were appended at parameter indices **`77..84`** in `enum Params` to preserve parameter-index permanence for saved MPC projects and skin bindings:

| Index | Enum | Param ID | UI Label | Range | Q-Link Bank (`MAIN`) |
|---:|---|---|---|---|---|
| 77 | `kMacroExhaustion` | `macro_exhaustion` | `EXHAUSTION` | `0.00..1.00` | Bank 1, Q1 (Row 1 Col 1) |
| 78 | `kMacroChoke` | `macro_choke` | `CHOKE` | `0.00..1.00` | Bank 1, Q2 (Row 1 Col 2) |
| 79 | `kMacroDecay` | `macro_decay` | `INFO DECAY` | `0.00..1.00` | Bank 1, Q3 (Row 1 Col 3) |
| 80 | `kMacroCorrupt` | `macro_corrupt` | `CORRUPT MIX` | `0.00..1.00` | Bank 1, Q4 (Row 1 Col 4) |
| 81 | `kMacroKinetic` | `macro_kinetic` | `KINETIC MOD` | `0.00..1.00` | Bank 2, Q1 (Row 3 Col 1) |
| 82 | `kMacroResonator` | `macro_resonator` | `RESONATOR` | `0.00..1.00` | Bank 2, Q2 (Row 3 Col 2) |
| 83 | `kMacroGate` | `macro_gate` | `GATE CARVE` | `0.00..1.00` | Bank 2, Q3 (Row 3 Col 3) |
| 84 | `kMacroSmash` | `macro_smash` | `SMASH` | `0.00..1.00` | Bank 2, Q4 (Row 3 Col 4) |

In [`ui.json`](../ui.json), `MAIN` places Bank 1 on Row 1 and Bank 2 on Row 3 with empty spacer rows between them for visual breathing room around the `180×180` 22-frame cyber-mecha orb-knobs (`180×3960` filmstrips, staying under the MPC's `4096 px` OpenGL ES texture height limit). [`bin/make_skin.py`](../bin/make_skin.py) compacts `Q-Links.json` so the two empty rows do not produce dead Q-Link banks on hardware.

---

## 3. Control Flow & Re-Entrancy Protection

Every parameter write—whether from the host, Q-Link hardware, touch UI, chunk load, preset switch, or macro projection—flows through `Mushin::parameterChanged(int index, float plainValue)`.

```mermaid
flowchart TD
    A["parameterChanged(index, plainValue)"] --> B{"isBulkLoading()?"}
    B -- Yes --> C["baseValues_[index] = plainValue<br/>(preset / chunk load)"]
    B -- No --> D{"updatingFromMacro_?"}
    D -- Yes --> E["Return immediately<br/>(prevent recursion)"]
    D -- No --> F{"Which parameter?"}
    F -- "kMacroExhaustion..kMacroSmash" --> G["baseValues_[index] = plainValue<br/>call applyMacros()"]
    F -- "kTgFloor" --> H["Sync baseValues_[kTgDepth]<br/>& setTargetParam(kTgDepth)"]
    F -- "kTgPattern" --> I["Store baseValues_[kTgPattern]<br/>populate kTgStep0..15 & baseValues_"]
    F -- "Any other parameter" --> J["updateBaseFromTarget(index, plainValue)"]
    J --> K{"Special follow-up?"}
    K -- "index == kTgDepth" --> L["Sync kTgFloor = 1 - depth * 0.01"]
    K -- "index == kRouting && mChoke > 0.02" --> M["Re-run applyMacros()<br/>(re-evaluate chokeBand)"]
    K -- Otherwise --> N["Done"]
```

### Key Safeguards

- **Re-entrancy Guard (`updatingFromMacro_`):**
  `setTargetParam(idx, val)` calls `set(idx, clamped)`, which in `mpc::Plugin` calls `setNormalised()` and immediately invokes `parameterChanged()` synchronously. Wrapping `applyMacros()` (and linked-parameter syncs) in `updatingFromMacro_ = true ... false` guarantees that macro-driven target updates never re-enter `updateBaseFromTarget()` or recurse back into `applyMacros()`.
- **Deadband Suppression (`1e-5f`):**
  `setTargetParam()` skips both `set()` and `notifyHostParameterChanged()` whenever `|clamped - get(idx)| <= 1e-5f`. Moving `EXHAUSTION` therefore only emits `audioMasterAutomate` events for the 4 parameters it actually changes, keeping the MPC's host automation queue quiet.

---

## 4. Forward Projection: Exact Macro Formulas (`applyMacros()`)

Let $b[\text{param}]$ denote `baseValues_[param]`, and let each macro value $m \in [0, 1]$ be read via `get(kMacro...)`.

### Bank 1 — Core Destruction & Choke

#### 1. `EXHAUSTION` (`mExh`, Param 77)
Drives the S-Curve waveshaper into heavy saturation and hard-clipping exhaustion while pulling back output gain to preserve insert headroom.

| Target Parameter | Formula | Clamp / Range | Notes |
|---|---|---|---|
| `kScvActive` | $(b[\text{kScvActive}] \ge 0.5) \lor (m_{\text{Exh}} > 0.02)$ | `{0, 1}` | Auto-enables S-Curve above `2%` |
| `kDrive` | $b[\text{kDrive}] + 12.0 \cdot m_{\text{Exh}}$ | `[1.0, 20.0] x` | Linear drive boost (`+12x` full sweep) |
| `kExhaustion` | $(b[\text{kExhaustion}] \ge 0.5) \lor (m_{\text{Exh}} > 0.65)$ | `{0, 1}` | Engages odd-order hard-clip mode above `65%` |
| `kGain` | $\max(0.0,\; b[\text{kGain}] \cdot (1.0 - 0.35 \cdot m_{\text{Exh}}))$ | `[0.0, 2.0] x` | Up to `-35%` level compensation |

---

#### 2. `CHOKE` (`mChoke`, Param 78)
Sweeps the dual filter section inward and boosts resonance for instant acid/industrial tension. Shares Filter A/B targets with `KINETIC MOD` and `RESONATOR`.

First, Mushin inspects the base filter topology to decide whether **inward bandpass choking** (`chokeBand`) applies:

$$\text{isParallelOrStereo} = (\text{round}(b[\text{kRouting}]) \ge 1)$$

$$\text{chokeBand} = \neg\text{isParallelOrStereo} \;\land\; (m_{\text{Choke}} > 0.02) \;\land\; (\text{round}(b[\text{kFBMode}]) = 0) \;\land\; (b[\text{kFBCutoff}] > 15000\text{ Hz})$$

- **When `chokeBand` is true** (Serial routing, Filter B is wide-open LP): Filter B automatically flips to **HP** (`kFBMode = 1`) and sweeps **upward** from `20 Hz` to `640 Hz` (`+5` octaves), while Filter A sweeps **downward** by `-7` octaves—pinching the spectrum from both ends into a resonant band.
- **When `chokeBand` is false** (Parallel, Stereo, M/S, or Filter B already shaped): Filter B keeps its base mode and sweeps **downward** (`-7` octaves in Parallel/Stereo/M/S so both channels track identically, or `-4` octaves in Serial).

| Target Parameter | Formula | Clamp / Range |
|---|---|---|
| `kFACutoff` | $b[\text{kFACutoff}] \cdot 2^{-7.0 \cdot m_{\text{Choke}} - 3.5 \cdot m_{\text{Kinetic}}}$ | `[20, 20000] Hz` |
| `kFAReso` | $b[\text{kFAReso}] + 0.50 \cdot m_{\text{Choke}} + 0.35 \cdot m_{\text{Kinetic}}$ | `[0.0, 0.98]` |
| `kFBCutoff` (`chokeBand`) | $20.0 \cdot 2^{5.0 \cdot m_{\text{Choke}}}$ | `[20, 20000] Hz` |
| `kFBCutoff` (otherwise) | $b[\text{kFBCutoff}] \cdot 2^{-k \cdot m_{\text{Choke}} - 2.5 \cdot m_{\text{Kinetic}}}$, $k = 7$ (Parallel/Stereo/M/S) or $4$ (Serial) | `[20, 20000] Hz` |
| `kFBReso` | $b[\text{kFBReso}] + 0.50 \cdot m_{\text{Choke}} + 0.35 \cdot m_{\text{Kinetic}}$ | `[0.0, 0.98]` |
| `kFBMode` | `1` (`HP`) if `chokeBand`, else $b[\text{kFBMode}]$ | `{0..3}` |

> **Routing reactivity:** Changing `kRouting` while `mChoke > 0.02` explicitly re-invokes `applyMacros()` in `parameterChanged()` so Filter B transitions immediately between `chokeBand` HP mode and parallel LP tracking.

---

#### 3. `INFO DECAY` (`mDecay`, Param 79)
Applies simultaneous bit-depth reduction and sample-rate decimation for lo-fi digital crunch.

| Target Parameter | Formula | Clamp / Range | Notes |
|---|---|---|---|
| `kQeActive` | $(b[\text{kQeActive}] \ge 0.5) \lor (m_{\text{Decay}} > 0.02)$ | `{0, 1}` | Auto-enables Info Decay above `2%` |
| `kQeDepth` | $\min(b[\text{kQeDepth}],\; 16.0 - 14.0 \cdot m_{\text{Decay}})$ if $m_{\text{Decay}} > 0.02$, else $b[\text{kQeDepth}]$ | `[2.0, 16.0] bit` | Sweeps down to `2.0`-bit without making an already crushed preset cleaner |
| `kQeMix` | $\max(b[\text{kQeMix}],\; m_{\text{Decay}})$ | `[0.0, 1.0]` | Floor-raises wet mix |
| `kQeDownsample` | $\max(\text{round}(b[\text{kQeDownsample}]),\; 1 + \lfloor 11.0 \cdot m_{\text{Decay}} \rfloor)$ | `[1, 32] x` | Steps integer decimation up to `12x` |

---

#### 4. `CORRUPT MIX` (`mCorrupt`, Param 80)
Pushes the global dry/wet balance to `100%` wet while injecting the internal Noise Oscillator into the filter stage—ideal for risers and transitions.

| Target Parameter | Formula | Clamp / Range | Notes |
|---|---|---|---|
| `kMix` | $b[\text{kMix}] + (1.0 - b[\text{kMix}]) \cdot m_{\text{Corrupt}}$ | `[0.0, 1.0]` | Linear interpolation from base mix to `1.0` |
| `kNoiseActive` | $(b[\text{kNoiseActive}] \ge 0.5) \lor (m_{\text{Corrupt}} > 0.05)$ | `{0, 1}` | Engages Noise Oscillator above `5%` |
| `kNoiseRoute` | `1` (`PRE-F`) if $(m_{\text{Corrupt}} > 0.05) \land \neg\text{baseNoiseOn}$, else $b[\text{kNoiseRoute}]$ | `{0..2}` | Routes injected noise pre-filter without hijacking an already-configured noise route |
| `kNoiseLevel` | $b[\text{kNoiseLevel}] + 24.0 \cdot m_{\text{Corrupt}}$ | `[-60.0, 0.0] dB` | Boosts noise level up to `+24 dB` |

---

### Bank 2 — Motion, Space & Rhythm

#### 5. `KINETIC MOD` (`mKinetic`, Param 81)
Accelerates both LFOs, opens 4 LFO-to-Filter modulation matrix routes, and pulls both filter cutoffs inward with added resonance so the wobble is immediately audible even on wide-open `20 kHz` presets.

| Target Parameter | Formula | Clamp / Range |
|---|---|---|
| `kLfo1Freq` | $b[\text{kLfo1Freq}] + 6.0 \cdot m_{\text{Kinetic}}$ | `[0.1, 20.0] Hz` |
| `kLfo2Freq` | $b[\text{kLfo2Freq}] + 8.5 \cdot m_{\text{Kinetic}}$ | `[0.1, 20.0] Hz` |
| `kModL1T1` (LFO1 → A Cut) | $b[\text{kModL1T1}] + 0.70 \cdot m_{\text{Kinetic}}$ | `[-1.0, 1.0]` |
| `kModL1T2` (LFO1 → A Res) | $b[\text{kModL1T2}] + 0.25 \cdot m_{\text{Kinetic}}$ | `[-1.0, 1.0]` |
| `kModL2T4` (LFO2 → B Cut) | $b[\text{kModL2T4}] + 0.70 \cdot m_{\text{Kinetic}}$ | `[-1.0, 1.0]` |
| `kModL2T5` (LFO2 → B Res) | $b[\text{kModL2T5}] + 0.35 \cdot m_{\text{Kinetic}}$ | `[-1.0, 1.0]` |
| `kFACutoff`, `kFBCutoff`, `kFAReso`, `kFBReso` | Shared with `CHOKE` (`-3.5` / `-2.5` oct cutoff pull, `+0.35` reso) | See `CHOKE` table |

---

#### 6. `RESONATOR` (`mReso`, Param 82)
Turns percussive hits into pitched metallic comb drones by adding filter grit and forcing the Stereo Delay into a short, unsynced, high-feedback comb window (`32 ms → 12 ms`).

Let $\text{resoMacroOn} = (m_{\text{Reso}} > 0.05)$.

| Target Parameter | Formula | Clamp / Range | Notes |
|---|---|---|---|
| `kFAGrit` | $b[\text{kFAGrit}] + 0.5 \cdot m_{\text{Reso}}$ | `[0.0, 1.0]` | Filter A nonlinear grit |
| `kFBGrit` | $b[\text{kFBGrit}] + 0.5 \cdot m_{\text{Reso}}$ | `[0.0, 1.0]` | Filter B nonlinear grit |
| `kDelayActive` | $(b[\text{kDelayActive}] \ge 0.5) \lor \text{resoMacroOn}$ | `{0, 1}` | Enables Delay above `5%` |
| `kDelaySync` | `0` (Off) if `resoMacroOn`, else $b[\text{kDelaySync}]$ | `{0, 1}` | Explicitly overrides tempo sync even on delay presets so comb pitch always works |
| `kDelayTime` | $32.0 - 20.0 \cdot m_{\text{Reso}}$ if `resoMacroOn`, else $b[\text{kDelayTime}]$ | `[1.0, 2000.0] ms` | Sweeps `31 ms → 12 ms` (`~32 Hz → 83 Hz` comb fundamental) |
| `kDelayFeedback` | $\max(b[\text{kDelayFeedback}],\; 0.88 \cdot m_{\text{Reso}})$ | `[0.0, 0.95]` | Approaches self-oscillation at full sweep |
| `kDelayMix` | $\max(b[\text{kDelayMix}],\; 0.45 \cdot m_{\text{Reso}})$ | `[0.0, 1.0]` | Blends metallic comb up to `45%` wet |

> **Hardware lesson (`ec952d6`):** Earlier revisions gated `kDelayTime` with `!baseDelayOn`, which caused `RESONATOR` to turn into runaway long-delay feedback on presets that already used tempo-synced Delay. Unconditionally forcing `kDelaySync = 0` and `32 → 12 ms` while `mReso > 0.05` (and restoring `baseValues_[]` at `0`) ensures consistent comb behavior across all 168 factory presets.

---

#### 7. `GATE CARVE` (`mGate`, Param 83)
Morphs the tempo-synced Trance Gate from subtle pulsing into razor-sharp rhythmic chops.

Let $\text{baseTgOn} = (b[\text{kTgActive}] \ge 0.5)$, $\text{gateMacroOn} = (m_{\text{Gate}} > 0.05)$, and $\text{forceFourOnFloor} = \text{gateMacroOn} \land \neg\text{baseTgOn}$.

- **If the preset did not have Trance Gate enabled (`!baseTgOn`):** `GATE CARVE` activates it, selects Pattern `4` (`05 4-On-Floor`, `kGateMasks[4]`), updates all 16 `kTgStep0..15` step toggles so the `GATE` tab reflects the active mask, and drives the envelope directly from the macro curves.
- **If the preset already had Trance Gate enabled (`baseTgOn`):** `GATE CARVE` preserves the preset's pattern and custom steps, and uses `min`/`max` envelopes to tighten `Start`/`Hold`/`End` and deepen `Depth`/`Mix` relative to the preset's baseline.

| Target Parameter | Formula (when `gateMacroOn`) | Value at $m_{\text{Gate}} = 0.5$ | Value at $m_{\text{Gate}} = 1.0$ |
|---|---|---|---|
| `kTgActive` | `1` | `1` | `1` |
| `kTgPattern` | `4` if `forceFourOnFloor`, else $b[\text{kTgPattern}]$ | `05 4-On-Floor` (or base) | `05 4-On-Floor` (or base) |
| `kTgStep0..15` | `kGateMasks[4]` bits if `forceFourOnFloor`, else $b[\text{kTgStep0..15}]$ | 4-on-floor steps (or base) | 4-on-floor steps (or base) |
| `kTgStart` | $12.2 - 7.2 \cdot m_{\text{Gate}}$ (capped by $\min(b, \cdot)$ if `baseTgOn`) | `8.6 ms` | `5.0 ms` |
| `kTgHold` | $68.0 - 40.0 \cdot m_{\text{Gate}}$ (capped by $\min(b, \cdot)$ if `baseTgOn`) | `48%` | `28%` |
| `kTgEnd` | $52.0 - 36.0 \cdot m_{\text{Gate}}$ (capped by $\min(b, \cdot)$ if `baseTgOn`) | `34 ms` | `16 ms` |
| `kTgDepth` | $76.0 + 24.0 \cdot m_{\text{Gate}}$ (floored by $\max(b, \cdot)$ if `baseTgOn`) | `88%` | `100%` |
| `kTgFloor` | $\text{clamp}(1.0 - \text{get}(kTgDepth) \cdot 0.01,\; 0, 1)$ | `0.12` | `0.00` |
| `kTgMix` | $0.64 + 0.36 \cdot m_{\text{Gate}}$ (floored by $\max(b, \cdot)$ if `baseTgOn`) | `0.82` | `1.00` |

---

#### 8. `SMASH` (`mSmash`, Param 84)
Engages the final Limiter and pushes it into aggressive **LMC** (Listen Mic Compressor) drum-bus squash.

| Target Parameter | Formula | Clamp / Range | Notes |
|---|---|---|---|
| `kLimActive` | $(b[\text{kLimActive}] \ge 0.5) \lor (m_{\text{Smash}} > 0.02)$ | `{0, 1}` | Enables Limiter above `2%` |
| `kLimMode` | `1` (`LMC`) if $m_{\text{Smash}} > 0.30$, else $b[\text{kLimMode}]$ | `{0, 1}` | Clean limiting `0..30%`, LMC squash `>30%` |
| `kLimDrive` | $b[\text{kLimDrive}] + 18.0 \cdot m_{\text{Smash}}$ | `[0.0, 24.0] dB` | Up to `+18 dB` drive into the ceiling |
| `kLimMix` | $\max(b[\text{kLimMix}],\; m_{\text{Smash}})$ | `[0.0, 1.0]` | Floor-raises limiter wet mix |

---

## 5. Multi-Macro Stacking Matrix

Six filter parameters are shared across multiple macros. Because `applyMacros()` evaluates all active macro contributions simultaneously against `baseValues_[]`, stacking them is commutative:

| Shared Target | `CHOKE` | `KINETIC MOD` | `RESONATOR` | Combined Behavior |
|---|---|---|---|---|
| `kFACutoff` | `-7.0` oct | `-3.5` oct | — | Multiplicative in frequency (`2^(-(7*mC + 3.5*mK))`) |
| `kFBCutoff` | `+5.0` oct (`chokeBand`) or `-4/-7` oct | `-2.5` oct (when not `chokeBand`) | — | `chokeBand` takes priority for Filter B HP sweep |
| `kFAReso` | `+0.50` | `+0.35` | — | Additive, clamped at `0.98` (safe below instability) |
| `kFBReso` | `+0.50` | `+0.35` | — | Additive, clamped at `0.98` |
| `kFAGrit` | — | — | `+0.50` | Independent of `CHOKE`/`KINETIC MOD` |
| `kFBGrit` | — | — | `+0.50` | Independent of `CHOKE`/`KINETIC MOD` |

---

## 6. Bidirectional Editing: Inverse Mapping (`updateBaseFromTarget()`)

When a user edits a detail parameter $v$ on any sub-tab while one or more macros are non-zero, Mushin updates `baseValues_[idx]` so the macro stays anchored to the user's new intent.

Targets fall into **three categories**:

### 6.1 Algebraically Invertible Targets (16 Parameters)
These targets have exact closed-form inverses in `updateBaseFromTarget()`:

- **Additive offsets** (`kDrive`, `kFAReso`, `kFBReso`, `kFAGrit`, `kFBGrit`, `kLfo1Freq`, `kLfo2Freq`, `kModL1T1`, `kModL1T2`, `kModL2T4`, `kModL2T5`, `kNoiseLevel`, `kLimDrive`):
  $$b[\text{idx}] = \text{clamp}(v - \Delta_{\text{macros}},\; \text{min},\; \text{max})$$
- **Exponential frequency scalers** (`kFACutoff`, non-`chokeBand` `kFBCutoff`):
  $$b[\text{kFACutoff}] = \text{clamp}\!\left(v \cdot 2^{+7.0 \cdot m_{\text{Choke}} + 3.5 \cdot m_{\text{Kinetic}}},\; 20,\; 20000\right)$$
- **Multiplicative gain scaler** (`kGain`):
  $$s = 1.0 - 0.35 \cdot m_{\text{Exh}}, \qquad b[\text{kGain}] = (s > 0.01) \;?\; \text{clamp}(v / s,\; 0,\; 2) : v$$
- **Linear interpolation** (`kMix`):
  $$d = 1.0 - m_{\text{Corrupt}}, \qquad b[\text{kMix}] = (d > 0.01) \;?\; \text{clamp}\!\left(\frac{v - m_{\text{Corrupt}}}{d},\; 0,\; 1\right) : v$$

### 6.2 Conditional / Mode-Dependent Targets
- **`kFBCutoff` during `chokeBand`:** Because `chokeBand` replaces Filter B's cutoff with an absolute `20 * 2^(5 * mChoke)` sweep independent of `baseValues_[kFBCutoff]`, there is no meaningful inverse; `updateBaseFromTarget()` stores `val` directly.
- **`kRouting` while `mChoke > 0.02`:** Stores the new routing into `baseValues_[kRouting]` and immediately calls `applyMacros()` so `chokeBand` engages or disengages live.

### 6.3 Non-Invertible / Floor-Ceiling / Latched Targets (`default:`)
Parameters driven by `min`/`max` envelopes (`kQeDepth`, `kQeMix`, `kQeDownsample`, `kDelayFeedback`, `kDelayMix`, `kTgStart`, `kTgHold`, `kTgEnd`, `kTgDepth`, `kTgMix`, `kLimMix`), absolute overrides (`kDelayTime`), or boolean/mode latches (`kScvActive`, `kExhaustion`, `kQeActive`, `kNoiseActive`, `kNoiseRoute`, `kDelayActive`, `kDelaySync`, `kTgActive`, `kLimActive`, `kLimMode`) fall through to:

```cpp
default:
    baseValues_[idx] = val;
    break;
```

This ensures any manual override on a detail page is respected immediately without fighting the user, and becomes the new baseline once macros return to `0`.

> **Saturation caveat:** If a macro has already pushed an invertible parameter against its hard rail (e.g., `kDrive` clamped at `20.0x`), nudging that parameter slightly off the rail computes a lower `baseValues_` value; returning the macro to `0` will then land at that newly inferred baseline rather than the pre-edit preset value.

---

## 7. Persistence (`"MSHB"`), Bulk Loading & Preset Sync

### 7.1 Why Extra State (`"MSHB"`) Is Required
The SDK's standard chunk format (`"MPCP"` v2 in `framework/mpc_plugin.h`) saves the current plain and normalized value of every parameter. If a user saves an MPC project with `CHOKE = 0.75`, `"MPCP"` stores the *choked* `kFACutoff` (e.g. `520 Hz`), not the original `20000 Hz` baseline. Without saving `baseValues_[]`, reloading the project and turning `CHOKE` back to `0.0` would leave Filter A stuck at `520 Hz`!

Mushin solves this via `saveExtraState()` and `loadExtraState()`, appending a binary **`"MSHB"`** block after the `"MPCP"` payload:

| Offset | Size | Type | Field |
|---:|---:|---|---|
| `0` | `4` | ASCII | Magic `"MSHB"` (`0x4D 0x53 0x48 0x42`) |
| `4` | `4` | `uint32` LE | Version (`1`) |
| `8` | `4 × kNumParams` | `float32` LE[] | Raw IEEE-754 `baseValues_[0 .. kNumParams-1]` |

### 7.2 Bulk Loading (`isBulkLoading()`)
Both `internalLoadState()` (project/chunk reload) and `setProgram()` (factory preset switch) bracket their parameter restoration loop with `bulkLoading_ = true ... false`:

1. During the loop, `parameterChanged()` sees `isBulkLoading() == true` and writes each restored plain value straight into `baseValues_[index]`, bypassing `applyMacros()` and `updateBaseFromTarget()`.
2. On a **factory preset switch** (`setProgram()`), all macros in factory presets start at `0.0`, so `baseValues_[]` matches the preset cleanly.
3. On a **chunk reload** (`internalLoadState()`), `loadExtraState()` runs *after* the parameter loop and overwrites `baseValues_[]` with the true saved pre-macro baseline from `"MSHB"`.

### 7.3 Preset-Change UI Reflection
In `process()` (after `blocksSinceReset_ > 4` so `host_sim` Check 3 chunk round-trip stays clean), Mushin checks `if (currentProgram() != lastProgram_)`. When a new factory preset is loaded:
- Updates `lastProgram_`,
- Calls `requestDisplayUpdate()` (`audioMasterUpdateDisplay`), and
- Calls `notifyHostParameterChanged(i)` for every automatable parameter `0 .. kVizTheme - 1` (stopping before `kVizTheme` so preset browsing never overwrites the user's `SCOPE` visual theme).

This guarantees all 8 `MAIN` macro orbs and every detail tab control snap immediately to the loaded program on MPC hardware.

---

## 8. Rules for Extending or Modifying Macros

When adding a macro target or adjusting a macro curve in `Mushin.cpp`, preserve these invariants:

1. **Keep `process()` macro-agnostic:** Never read `kMacro*` inside `process()`. All macro behavior must flow through `applyMacros()` into real parameters so detail tabs and automation stay in sync.
2. **Pair forward and inverse formulas:** Any invertible curve added to `applyMacros()` must have its matching inverse in `updateBaseFromTarget()`, with zero-division guards (`> 0.01f`) for multiplicative/lerp terms.
3. **Handle active-preset conflicts explicitly:** Test every macro against both `Init` (all modules off) and presets where the target module is *already active* (as learned with `RESONATOR` + `kDelaySync` and `GATE CARVE` + `kTgStep0..15`).
4. **Never renumber `kMacroExhaustion..kMacroSmash` (`77..84`):** Appending new parameters at the end of `enum Params` automatically grows `kNumParams` and `"MSHB"` size; if `kNumParams` changes and backward compatibility with older `"MSHB"` chunks is needed, bump the `"MSHB"` version or accept shorter payloads gracefully.
5. **Verify with `host_sim`:** Always run `.sdk-tools/host_sim plugins/Mushin/build/native/mushin.dll test` after macro changes to confirm chunk round-trip integrity (`Check 3`) and parameter sweep stability.
