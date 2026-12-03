# Didje v1.4.0 — OPx4-Style Sample Layer Specification

> **Status:** Proposed Engineering Specification (distilled & systemized from [SAMPLE_LAYER.md](SAMPLE_LAYER.md))  
> **Target Plugin:** `Didje` (`uid: Ddj1`, `isInstrument: true`, baseline `v1.3.0` -> target `v1.4.0`)  
> **Target Runtime:** Akai MPC Standalone (MPC OS >= 3.10.1, ARM32/ARM64 Linux) & Desktop Host Simulator (`host_sim`)  
> **Source Baseline:** `plugins/Didje/src/Didje.cpp` (33 params `0..32`, 48 patterns, 96 factory programs)

---

## 1. Executive Summary & Architectural Decision Record (ADR)

### 1.1 Objective
Add a lean, zero-overhead **OPx4-style Sample Layer** inside `Didje` so spoken words, chants, breath textures, and percussive transients can either:
1. **Excite the 1D conical waveguide bore (`Exciter` route)** — turning speech or external textures into pitched, wood-resonated vocalizations shaped by Vowel Morph, Tongue Snap, and the 48-pattern circular-breathing engine.
2. **Layer post-bore into the stereo formant bus (`Layer` route)** — preserving consonant intelligibility while locking spoken audio into Didje's stereo A–E–I–O–U formants, rhythmic mouth-occlusion gate (`puffGain`), and `AetherSpace`.

### 1.2 Architectural Decision Record

| Option | Verdict | Technical Rationale |
|---|---|---|
| **1. Live Audio-In on Instrument (`numInputs = 2, isInstrument = true`)** | **Rejected** | Akai MPC standalone host does **not** expose external audio routing to Plugin Instrument tracks (`isInstrument = true`). Only Insert Effects receive track/pad/submix audio. |
| **2. Companion FX Plugin (`Didje FX`, `uid: DdjF`, `isInstrument = false`)** | **Deferred (Out of Scope)** | Viable as a separate future target (shared DSP headers, `Ext Mix`, MIDI-to-Insert routing), but requires multi-track MPC routing setup and cannot ship inside the single `Didje` instrument slot. |
| **3. Internal OPx4-Style Sample Layer (`isInstrument = true`)** | **Selected** | Self-contained inside `Didje`. Enables internal waveguide feedback excitation and sample-accurate `Step-Trig` syllable chopping locked to the 48 circular-breathing patterns — capabilities impossible via external MPC track routing. |

### 1.3 Scope Boundaries (Anti-Bloat Contract)
`Didje` sits beside the MPC's native Sampler/Keygroup engine. To prevent feature creep and preserve ARM CPU/RAM budgets, the Sample Layer **MUST NOT** include:
- Waveform displays, start/end trim markers, or loop crossfade editors
- Multi-velocity zones, key-mapping splits, or slicing
- Per-sample ADSR envelopes or time-stretching / pitch-shifting engines

---

## 2. System Invariants & Hard Constraints

| Domain | Invariant | Verification Method |
|---|---|---|
| **Realtime Safety** | Zero heap allocation, zero file I/O, zero locks/mutexes, and zero logging inside `process()`. All WAV decoding happens strictly in `prepare()` (guarded against redundant reloads). | Static code audit + `host_sim` RT checks |
| **Control-Rate Discipline** | No per-sample transcendental calls (`std::pow`, `std::fmod`) in the inner sample loop. `smpRateInc_` is computed inside the existing 4/16-sample `ctrlRemaining <= 0` block; loop wrap uses subtraction/branching. | Static audit + `host_sim` CPU benchmark |
| **Identity Freeze** | Parameter indices `0..32` (`kOutGain` .. `kVizStep`), parameter IDs, `uid = Ddj1`, and all 96 v1.3.0 factory programs remain **100% immutable**. New parameters are strictly appended starting at index `33`. | Preset round-trip + diff check on `params.json` |
| **SDK Resource Path Compliance** | Never hard-code platform-specific absolute paths (e.g., `/media/az01-internal/...`). Load samples from `mpc::contentFolder() + "/Samples"` (`framework/mpc_resources.h`), which resolves identically on MPC internal/SD/SSD/USB drives and desktop `host_sim`. | Cross-platform test (Windows `host_sim` + MPC ARM) |
| **CPU Budget** | `0.00 %` overhead when `Sample Slot == Off` or `Sample Mix <= 0.001f` (early branch bypass). `< +0.05 %` CPU delta when active (total plugin budget `< 0.40 %` in `host_sim`). | `host_sim test` CPU telemetry |
| **Memory Budget** | Hard cap of `kMaxSampleSlots = 16` mono float buffers; per-slot cap of `720,000` frames (`15 s @ 48 kHz` ≈ `2.88 MB`), global ceiling of `32 MB` total RAM across all loaded slots. | Loader unit / stress test |
| **Graceful Degradation** | Missing `Content/Samples/` folder, unreadable WAV, or `Sample Slot > loadedCount` MUST silently output `0.0f` and leave the core physical-modeling synth unaffected. | Empty-folder `host_sim` run |

---

## 3. Data Model & Asset Loading Pipeline

### 3.1 Storage Layout
```text
<Manufacturer> - VST - Didje/
├── plugin.json
├── version.xml
├── VST/
│   ├── didje-arm32.so
│   └── didje-arm64.so
├── Plugin Skins/
└── Content/
    └── Samples/                 <-- User-editable & factory WAV bank (max 16 files)
        ├── 01_Breath_Chant.wav
        ├── 02_Spoken_Aether.wav
        └── ...
```
- `tools/build.py` automatically copies `plugins/Didje/Content/` to `<Output>/Content/` and next to the native test binary for `host_sim`.
- Users can drop or replace WAV files directly in `VST2 Plugins/PhilippeBack - VST - Didje/Content/Samples/` on their MPC drive without recompiling.

### 3.2 In-Memory Structures
```cpp
struct SampleSlot {
    std::string name;         // Filename stem (for diagnostics/logging)
    std::vector<float> data;  // Mono-summed, peak-normalized [-1..1]
    double sampleRate = 44100.0;
    bool valid = false;
};
```
- Bank member on `Didje`: `std::vector<SampleSlot> sampleBank_;` (sized up to `kMaxSampleSlots = 16`) and `bool samplesLoaded_ = false;`.

### 3.3 Deterministic Loader (`loadSampleBank()`)
Called once from `prepare()` when `!samplesLoaded_` (using SDK headers `framework/mpc_resources.h` and `framework/dsp/wav.h`):
1. **Directory Enumeration**:
   - Resolve `const std::string dir = mpc::contentFolder() + "/Samples";`.
   - Enumerate files using POSIX `opendir`/`readdir` (`#if !defined(_WIN32)`) and Win32 `FindFirstFileA` (`#if defined(_WIN32)`).
   - Filter case-insensitively for `.wav` extension; ignore hidden files (`.*`).
   - Sort filenames lexicographically (`std::sort`) so numeric prefixes (`01_`, `02_`, ...) guarantee stable slot assignment across restarts and projects.
2. **Decoding via `dsp::loadWav()`**:
   - Supports PCM 8/16/24/32-bit, IEEE Float 32-bit, and `WAVE_FORMAT_EXTENSIBLE` (handled natively by `framework/dsp/wav.h`).
   - Reject files with `numFrames() < 2` or `sampleRate <= 0`.
3. **Mono Downmix & Bounds Enforcement**:
   - Clamp `frames = std::min(w.numFrames(), kMaxFramesPerSlot)` (`720,000` frames).
   - Enforce cumulative `totalFrames + frames <= kMaxTotalFrames` (`8,388,608` floats ≈ `32 MB`).
   - Sum all channels to mono: `mono[i] = (1.0f / numCh) * sum_c(w.channels[c][i])`.
4. **Peak Normalization**:
   - Scan `maxAbs = max(|mono[i]|)`. If `maxAbs > 1.0e-4f`, scale by `0.89125f / maxAbs` (`-1.0 dBFS` target) so quiet spoken-word recordings and hot synth loops sit predictably at `Sample Mix = 50%`.
5. **Completion**:
   - Set `samplesLoaded_ = true;` even if 0 files were found (prevents repeated disk scans on host sample-rate re-prepares).

---

## 4. Parameter Schema (Indices 33..38)

All existing indices `0..32` are frozen. Append the following 6 parameters immediately after `kVizStep` (`32`):

| Index | Enum | ID | Display Name | Type | Range / Choices | Default | Unit | Auto | Smoother |
|---:|---|---|---|---|---|---|---|---|---|
| **33** | `kSampleSlot` | `sample_slot` | `Sample Slot` | Choice (17) | `Off`, `Slot 1` .. `Slot 16` | `0` (`Off`) | — | Yes | None (discrete) |
| **34** | `kSampleMix` | `sample_mix` | `Sample Mix` | Float | `0.0 .. 100.0` | `0.0` | `%` | Yes | `15 ms` (`sampleMixSmoother_`) |
| **35** | `kSampleRoute` | `sample_route` | `Sample Route` | Choice (2) | `Exciter`, `Layer` | `0` (`Exciter`) | — | Yes | None (discrete) |
| **36** | `kSampleMode` | `sample_mode` | `Sample Mode` | Choice (3) | `One-Shot`, `Loop`, `Step-Trig` | `0` (`One-Shot`) | — | Yes | None (discrete) |
| **37** | `kSamplePitch` | `sample_pitch` | `Sample Pitch` | Choice (2) | `Fixed`, `Track` | `0` (`Fixed`) | — | Yes | None (discrete) |
| **38** | `kSampleTune` | `sample_tune` | `Sample Tune` | Float | `-24.0 .. +24.0` | `0.0` | `st` | Yes | Control-rate |

### 4.1 Lean vs. Full Parameter Subset Note
- The **Core 4** (`33..36`: Slot, Mix, Route, Mode) form the primary OPx4 performance row.
- `37..38` (`Sample Pitch`, `Sample Tune`) allow spoken words to stay at natural formant speed (`Fixed`, `0 st`) while enabling tonal chants/drones to track keyboard/pad pitch (`Track`, C2 = MIDI 36 reference).
- **Mandatory Code Fix in `Didje.cpp`**: Update the program-change host notification loop (currently `for (int i = 0; i < kVizBreath; ++i)` at `Didje.cpp:1252`) to iterate `for (int i = 0; i < kNumParams; ++i)` so automatable parameters at indices `>= 33` propagate to the MPC UI on preset changes while non-automatable telemetry (`30..32`) remains skipped via `param(i).automatable`.

---

## 5. Signal Flow & DSP Specification

### 5.1 Signal Flow Architecture
```mermaid
flowchart LR
    MIDI["MIDI Note / Phrase Clock"] --> Playback["Sample Playback Engine\n(One-Shot | Loop | Step-Trig)\nLinear Interp + 2.5 ms De-Click"]
    Bank["RAM SampleBank\n(0..15 Mono Float)"] --> Playback

    Playback -->|"Route = Exciter"| MixExc["Exciter Blend\n(1-m)*rawExc + m*1.8*sampleOut"]
    Lip["Lip-Reed + Throat Osc\n+ Breath / Sniff Noise"] --> MixExc
    MixExc --> Shaper["Lip Waveshaper + DC Block"]
    Shaper --> Bore["1D Conical Waveguide Bore"]
    Bore --> Split["160 Hz Sub / Upper Split"]

    Split --> Sub["Mono SubDrone + PLL -1 Oct"]
    Split --> MixLay["Formant Bus Blend\nbuzzRaw + m*sampleHp"]
    Playback -->|"Route = Layer"| HP60["60 Hz OnePoleHP\n(Sub Protection)"] --> MixLay

    MixLay --> Form["Pre-Drive -> Stereo A-E-I-O-U SVF Formants"]
    Sub --> Puff["puffGain (Rhythm Gate) + Toot + Snap"]
    Form --> Puff
    Puff --> Out["ADSR -> AetherSpace -> Out Gain -> Limiter"]
```

### 5.2 Playback Engine State Machine

#### State Members
```cpp
double smpPlayPos_ = 0.0;
double smpRateInc_ = 1.0;   // Updated at control rate (ctrlRemaining <= 0)
bool   smpPlaying_ = false;
int    lastSmpSlot_ = 0;
float  smpFadeEnv_ = 1.0f;  // 0 -> 1 anti-click ramp on trigger
float  smpFadeInc_ = 0.01f; // 1 / (0.0025 * sr_), set in prepare()
OnePoleHP sampleHp_;        // 60 Hz HPF for Layer route, set in prepare()
```

#### Trigger Rules
| Event | `One-Shot (0)` | `Loop (1)` | `Step-Trig (2)` |
|---|---|---|---|
| **`freshAttack`** (`heldCount_ == 0 && !ampEnv_.isActive()` in `handleMidi`) | `smpPlayPos_ = 0.0; smpPlaying_ = true; smpFadeEnv_ = 0.0f;` | `smpPlayPos_ = 0.0; smpPlaying_ = true; smpFadeEnv_ = 0.0f;` | `smpPlayPos_ = 0.0; smpPlaying_ = true; smpFadeEnv_ = 0.0f;` |
| **`stepWrapped && effWobbleDepth > 0.04f && stepAcc >= 0.65f`** (same accent gate as `slapPitchEnv_`) | No action | No action | `smpPlayPos_ = 0.0; smpPlaying_ = true; smpFadeEnv_ = 0.0f;` |
| **Live `Sample Slot` change** (`smpSlot != lastSmpSlot_`) | Clamp/reset `smpPlayPos_ = 0.0; smpFadeEnv_ = 0.0f; smpPlaying_ = ampEnv_.isActive();` | Same | Same |
| **End of Buffer (`smpPlayPos_ >= (double)len`)** | `smpPlaying_ = false;` | `while (smpPlayPos_ >= (double)len) smpPlayPos_ -= (double)len;` | `smpPlaying_ = false;` (waits for next accented step) |
| **`!ampEnv_.isActive()` or `reset()`** | `smpPlaying_ = false; smpPlayPos_ = 0.0;` | `smpPlaying_ = false; smpPlayPos_ = 0.0;` | `smpPlaying_ = false; smpPlayPos_ = 0.0;` |

#### Control-Rate Pitch Increment (Inside `if (ctrlRemaining <= 0)`)
```cpp
if (smpSlot > 0 && smpSlot <= (int)sampleBank_.size()) {
    const auto& clip = sampleBank_[(size_t)(smpSlot - 1)];
    const double semi = smpTrack ? (double)(glideNote + smpTuneSt - 36.0f) : (double)smpTuneSt;
    const double pitchRatio = std::pow(2.0, semi / 12.0);
    smpRateInc_ = mpc::clamp((clip.sampleRate / sr_) * pitchRatio, 0.0625, 16.0);
}
```
- Clamping `smpRateInc_` to `[0.0625, 16.0]` (±4 octaves) prevents runaway loop wraps or stalled pointers under extreme pitch-bend/tune combinations.

#### Per-Sample Read & Anti-Click Ramp (Inside `process()` sample loop)
```cpp
float sampleOut = 0.0f;
const float smpMix = sampleMixSmoother_.process();
if (smpSlot > 0 && smpSlot <= (int)sampleBank_.size() && smpMix > 0.001f && smpPlaying_) {
    const auto& clip = sampleBank_[(size_t)(smpSlot - 1)];
    const size_t len = clip.data.size();
    if (len > 1) {
        const size_t idx0 = (size_t)smpPlayPos_;
        if (idx0 < len) {
            const size_t idx1 = (idx0 + 1 < len) ? (idx0 + 1) : ((smpMode == 1) ? 0 : idx0);
            const float frac = (float)(smpPlayPos_ - (double)idx0);
            sampleOut = (clip.data[idx0] + frac * (clip.data[idx1] - clip.data[idx0])) * smpFadeEnv_;
            if (smpFadeEnv_ < 1.0f) smpFadeEnv_ = std::min(1.0f, smpFadeEnv_ + smpFadeInc_);
        }
        smpPlayPos_ += smpRateInc_;
        if (smpPlayPos_ >= (double)len) {
            if (smpMode == 1) {
                while (smpPlayPos_ >= (double)len) smpPlayPos_ -= (double)len;
            } else {
                smpPlaying_ = false;
            }
        }
    }
}
```

### 5.3 Injection Equations

1. **Route 0 — `Exciter` (Stage 1, before Lip Waveshaper & `boreDelay_`)**:
   ```cpp
   if (smpRoute == 0 && smpMix > 0.001f) {
       // Soft-clip sample drive before waveshaper to preserve waveguide stability
       const float excSample = fastTanh(sampleOut * 1.8f);
       rawExc = (1.0f - smpMix) * rawExc + smpMix * excSample;
   }
   ```
   - At `Sample Mix = 100%`, the lip-reed oscillator is fully replaced by the spoken/textured sample, which excites the tuned conical bore (`boreDelay_`) and vowel formants.
   - Throat modulation, breath noise, sniff chuff, and `excDcBlocker_` continue operating naturally downstream.

2. **Route 1 — `Layer` (Stage 3, post-bore before `VocalTractFormants`)**:
   ```cpp
   const float sampleLayerSig = (smpRoute == 1 && smpMix > 0.001f)
       ? (sampleHp_.process(sampleOut) * smpMix * 1.25f)
       : 0.0f;
   const float buzzRaw = (boreDucked - subSplit) * (0.76f + 0.55f * effLipDrive)
                       + (0.32f * edgeBlend) * exciter
                       + sampleLayerSig;
   ```
   - `sampleHp_` (`60 Hz` `OnePoleHP`) strips plosive/mic sub-rumble so `subMono` (`160 Hz` LP + PLL sub-octave) stays clean and phase-coherent.
   - The sample rides the stereo `formantsL_`/`formantsR_`, `puffGain` rhythm gate, `ADSR`, `AetherSpace`, and `-0.5 dBFS` safety limiter.

---

## 6. Touch UI & Q-Link Specification

Designed to strictly obey `AGENTS.md` and the v1.3.0 MPC Live Mk 2 hardware findings (`WRAPUP_v1.3.0.md`):
- **No `Label` over `Button`**: All touch target text is baked into PNGs by `bin/gen_didje_art.cpp` using the SDF glyph engine.
- **Minimum Touch Height**: `>= 68 px` for all interactive tiles/buttons.
- **Q-Link Alignment**: `qlinkGroups: "rows"`, strictly blocks of 4 controls, zero generic `slider` widgets.

### 6.1 Proposed Page Layout (`SAMPLE` Tab / Sub-Page)
Add a `SAMPLE` tab (or `F4` sub-page alongside `SPACE`, keeping total F-keys clean) matching the `PAT TRAD` architecture:
- **Top Zone (`y = 30 .. 380 px`)**:
  - **4×4 Direct-Tap Sample Slot Matrix (`16` tiles, `OFF` toggle or `01..16` tiles + `OFF` keycap)** — instant one-tap switching with zero rotary scrolling.
  - **Direct-Tap Mode & Route Strip** (`y = 311 .. 379 px`, height `68 px`):
    - `EXCITER` / `LAYER` (2-way switch, baked PNGs)
    - `ONE-SHOT` / `LOOP` / `STEP-TRIG` (3-way switch, baked PNGs)
    - `FIXED` / `TRACK` (2-way switch, baked PNGs)
- **Bottom Q-Link Row (`y >= 487 px`, 4 hardware encoders)**:
  1. `Sample Slot` (`knob`, `overlay: "menu"`)
  2. `Sample Mix` (`fader`)
  3. `Sample Route` (`switch`) — or `Sample Tune` (`knob`, `polarity: "bipolar"`) when Route/Mode are tapped above
  4. `Sample Mode` (`switch`) — or `Out Gain` (`fader`)

*(Exact Q-Link assignment on the bottom 4-knob row should expose the 4 most performance-critical parameters: `Sample Mix`, `Sample Tune`, `Vowel Morph`, `Wobble Depth` while tapping Slot/Route/Mode/Pitch on the touch matrix, OR `Sample Slot`, `Sample Mix`, `Sample Route`, `Sample Mode` for full encoder-only accessibility.)*

---

## 7. Verification & Acceptance Criteria

### 7.1 Build & Simulator Gate
1. `python tools/build.py plugins/Didje` -> **0 errors, 0 warnings** (native + `arm32` + `arm64`, zero "generic slider" warnings).
2. `.sdk-tools/host_sim plugins/Didje/build/native/didje.<dll|so|dylib> test --wav plugins/Didje/build/test.wav` -> **0 FAIL, 0 WARN**, CPU `< 0.40 %`.

### 7.2 Functional Test Matrix

| ID | Test Case | Setup | Expected Pass Criterion |
|---|---|---|---|
| **T1** | **v1.3.0 Regression / Null Safety** | Load all 96 factory programs with `Sample Slot = Off` | Identical audio envelope/spectrum to v1.3.0; `smpPlaying_` never activates; zero CPU delta. |
| **T2** | **Missing / Empty `Content/Samples/`** | Remove `Content/Samples/`, run `host_sim`, sweep `Sample Slot` `0..16`, `Sample Mix = 100%` | Zero crash, zero NaN/Inf, core synth plays cleanly. |
| **T3** | **WAV Format Matrix** | Place 16-bit mono 44.1 kHz, 24-bit stereo 48 kHz, and 32-bit float WAVs in `Content/Samples/` | All 3 decode cleanly, downmix to mono, normalize to `-1 dBFS`, and play at correct pitch regardless of host SR (`44.1` vs `48 kHz`). |
| **T4** | **`Exciter` Route Resonance** | Spoken-word WAV, `Route = Exciter`, `Mix = 100%`, `Mode = Loop`, trigger C2 | Output exhibits strong fundamental at C2 (`65.4 Hz`) + conical harmonics modulated by speech envelope and `Vowel Morph`. |
| **T5** | **`Layer` Route Intelligibility & Sub Isolation** | Spoken-word WAV with 40 Hz mic rumble, `Route = Layer`, `Mix = 60%` | Consonants remain intelligible through stereo formants; `< 60 Hz` sample rumble attenuated by `sampleHp_`; mono sub-drone unaffected. |
| **T6** | **`Step-Trig` Chop & Anti-Click** | Spoken phrase WAV, `Mode = Step-Trig`, `Phrase Pat = Wakata Roll`, `Wobble Depth = 80%` | Sample re-triggers tightly on accented steps (`stepAcc >= 0.65f`) with zero hard discontinuities (2.5 ms fade-in active). |
| **T7** | **Pitch `Fixed` vs `Track`** | Play C2 -> C3 in `Fixed`, then `Track` | `Fixed`: identical playback speed; `Track`: 2× playback speed (+12 st). |
| **T8** | **RAM Cap Guard** | Place > 32 MB of WAVs in `Content/Samples/` | Loader stops cleanly at `kMaxTotalFrames` cap without crashing or OOMing on ARM32. |

### 7.3 MPC Hardware Deployment Checklist
- Copy `<Manufacturer> - VST - Didje/` (including `Content/Samples/*.wav`) to `<Drive>/VST2 Plugins/`.
- Verify MPC OS `>= 3.10.1` and **Preferences -> Enhancements (Beta) -> Enable Enhancements & External Plugin Support**.
- Test on hardware: touch responsiveness on `SAMPLE` slot tiles, zero Q-Link label overlap, and clean preset recall.

---

## 8. Implementation File Map

| File | Required Changes |
|---|---|
| `plugins/Didje/src/Didje.cpp` | Include `"dsp/wav.h"`, add `SampleSlot` & `loadSampleBank()`, append params `33..38`, update `kNumParams`, fix host-notify loop (`0..kNumParams`), add `sampleHp_` & playback state machine in `prepare()`/`reset()`/`handleMidi()`/`process()`. |
| `plugins/Didje/plugin.json` | Bump `"version": "1.4.0"`, update description. |
| `plugins/Didje/Content/Samples/` | Add 4–8 curated, royalty-free/synthesized starter mono WAVs (e.g., breath chants, vocal textures, spoken syllables) so out-of-the-box slots work immediately. |
| `plugins/Didje/ui.json` | Add `SAMPLE` page with UI-kit widgets (`knob`, `fader`, `switch`, `qlinkGroups: "rows"`). |
| `plugins/Didje/bin/gen_didje_art.cpp` | Render baked-text PNGs for `SAMPLE` backdrop, 16 slot tiles, and Route/Mode/Pitch switches. |
| `plugins/Didje/bin/make_didje_skin.py` | Wire `SAMPLE` page, direct-tap slot matrix, and `Q-Links.json` mapping. |
| `plugins/Didje/README.md` & `doc/Didje - User Guide.md` | Document `Content/Samples/` workflow, supported WAV formats, and the 6 new parameters. |
