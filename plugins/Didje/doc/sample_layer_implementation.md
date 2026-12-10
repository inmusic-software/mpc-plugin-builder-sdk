# Didje v1.4.0 — OPx4-Style Sample Layer Implementation Record

> **Status:** Implemented & Verified (`v1.4.0`, `uid: Ddj1`, `39` parameters `0..38`, `96` factory programs)  
> **Specification:** [sample_layer_spec.md](sample_layer_spec.md)  
> **Hardware Contract Reference:** [WRAPUP_v1.3.0.md](WRAPUP_v1.3.0.md) & `plugins/Mushin/doc/ENGINEERING_CHRONOLOGY_AND_LESSONS.md`  
> **Targets Verified:** Native Windows (`didje.dll`), 32-bit ARM Linux (`didje-arm32.so`, max GLIBC `2.27`), 64-bit ARM Linux (`didje-arm64.so`, max GLIBC `2.29`)

---

## 1. Implementation Summary

The **OPx4-Style Sample Layer** adds a lean, zero-overhead 16-slot mono WAV playback engine inside `Didje` (`isInstrument = true`) without expanding the plugin into a general-purpose sampler. Audio clips dropped into `Content/Samples/` can either:

1. **Excite the 1D conical waveguide bore (`Route = Exciter`)** — crossfading into the lip-reed exciter prior to the asymmetric lip waveshaper and bore feedback loop so spoken words, chants, or percussive transients resonate at the played pitch through the eucalyptus/cylinder/horn/log bore.
2. **Layer post-bore into the stereo formant bus (`Route = Layer`)** — high-passed at `60 Hz` (`sampleHp_`) to protect the mono sub-drone and PLL `-1 Oct` stage, then routed through the stereo `A → E → I → O → U` SVF formants, rhythmic mouth-occlusion gate (`puffGain`), ADSR, `AetherSpace`, and `-0.5 dBFS` lookahead safety limiter.

When `Sample Slot == Off` (`0`) or `Sample Mix <= 0.001f`, the engine takes an early-exit bypass with zero DSP overhead.

---

## 2. Modified & Added Files

| File | Role & Changes |
|---|---|
| `plugins/Didje/src/Didje.cpp` | Included `"dsp/wav.h"` and POSIX `<dirent.h>` (Win32 uses `<windows.h>` from `mpc_resources.h`). Added `SampleSlot`, `loadSampleBank()`, parameters `33..38`, `version = 1400`, `sampleHp_` (`60 Hz`), `sampleMixSmoother_` (`15 ms`), `2.5 ms` anti-click ramp, playback state machine (`One-Shot`/`Loop`/`Step-Trig`), `Exciter`/`Layer` injection, and updated the program-change host notification loop from `0..kVizBreath` to `0..kNumParams`. |
| `plugins/Didje/plugin.json` | Bumped `"version"` from `"1.3.0"` to `"1.4.0"` and updated `"description"`. |
| `plugins/Didje/bin/gen_starter_samples.py` | Pure Python stdlib procedural synthesizer generating 8 royalty-free (MIT) 16-bit 44.1 kHz mono starter WAVs into `Content/Samples/`. |
| `plugins/Didje/Content/Samples/01..08_*.wav` | 8 curated starter WAVs copied automatically by `tools/build.py` into `<Output>/Content/Samples/`. |
| `plugins/Didje/ui.json` | Added `SAMPLE` page (`bg_sample.png`, `"qlinkGroups": "rows"`, bottom-row `Sample Slot`, `Sample Mix`, `Sample Tune`, `Out Gain`). |
| `plugins/Didje/bin/gen_didje_art.cpp` | Added `BgLayout::SampleGridTop3` (`bg_sample.rgba`), `renderSampleOffButton()` (`114 × 314`), `renderSampleSlotTile()` (`266 × 74` × 16), and `renderSampleOptionButton()` (`EXCITER`/`LAYER`, `ONE-SHOT`/`LOOP`/`STEP-TRIG`, `FIXED`/`TRACK`, `h = 72 px`) using 100% baked SDF typography. |
| `plugins/Didje/bin/make_didje_skin.py` | Converted all new RGBA art to PNGs, assigned `SAMPLE` to `F4` SubTab 2 (`fnKeyIndex = 3, fnKeySubIndex = 1`), wired the 17 slot buttons + 7 route/mode/pitch buttons, and updated `Q-Links.json` (`Tab 4, SubTab 2` for `SAMPLE`; `Tab 5, SubTab 1..4` shifted to page indices `5..8`). |
| `plugins/Didje/README.md` & `doc/Didje - User Guide.md` | Documented v1.4.0 architecture, `Content/Samples/` workflow, supported WAV formats, `F4` `SAMPLE` tab, and parameters `33..38`. |

---

## 3. Data Model & Deterministic WAV Loader

### 3.1 Bounds & Memory Invariants
- `kMaxSampleSlots = 16`
- `kMaxFramesPerSlot = 720,000` (`15 s @ 48 kHz` ≈ `2.88 MB` mono float)
- `kMaxTotalFrames = 8,388,608` (`32 MB` total RAM ceiling across all loaded slots)

### 3.2 `loadSampleBank()` Lifecycle
Called once inside `prepare()` when `!samplesLoaded_` (non-RT; sets `samplesLoaded_ = true` unconditionally so missing folders do not trigger repeated disk scans):
1. Resolves `const std::string dir = mpc::contentFolder() + "/Samples";` (no hard-coded platform paths; works on MPC internal/SD/SSD/USB drives and desktop `host_sim` / `MPC_PLUGIN_FOLDER`).
2. Enumerates files via `FindFirstFileA`/`FindNextFileA` on Windows and `opendir`/`readdir` on Linux/macOS; ignores hidden files (`.*`) and filters case-insensitively for `.wav`.
3. Sorts filenames lexicographically (`std::sort`) so `01_`..`16_` prefixes guarantee stable slot mapping across restarts and projects.
4. Decodes each file via `::dsp::loadWav()` (`framework/dsp/wav.h`), supporting PCM 8/16/24/32-bit, IEEE 32-bit float, and `WAVE_FORMAT_EXTENSIBLE` at any channel count and sample rate.
5. Rejects files with `numFrames() < 2`, `sampleRate <= 0.0`, or `numChannels() < 1`; enforces per-slot and cumulative RAM caps.
6. Downmixes multi-channel files to mono and peak-normalizes to `-1.0 dBFS` (`0.89125f / maxAbs` when `maxAbs > 1e-4f`).

---

## 4. Parameter Schema (`33..38`)

Indices `0..32` (`kOutGain` .. `kVizStep`) and all 96 v1.3.0 factory presets remain untouched.

| Index | Enum | ID | Display Name | Type / Range | Default | Smoothing |
|---:|---|---|---|---|---|---|
| `33` | `kSampleSlot` | `sample_slot` | `Sample Slot` | Choice (`Off`, `Slot 1`..`Slot 16`) | `0` (`Off`) | Discrete |
| `34` | `kSampleMix` | `sample_mix` | `Sample Mix` | Float (`0.0..100.0 %`) | `0.0 %` | `15 ms` (`sampleMixSmoother_`) |
| `35` | `kSampleRoute` | `sample_route` | `Sample Route` | Choice (`Exciter`, `Layer`) | `0` (`Exciter`) | Discrete |
| `36` | `kSampleMode` | `sample_mode` | `Sample Mode` | Choice (`One-Shot`, `Loop`, `Step-Trig`) | `0` (`One-Shot`) | Discrete |
| `37` | `kSamplePitch` | `sample_pitch` | `Sample Pitch` | Choice (`Fixed`, `Track`) | `0` (`Fixed`) | Discrete |
| `38` | `kSampleTune` | `sample_tune` | `Sample Tune` | Float (`-24.0..+24.0 st`) | `0.0 st` | Control-rate |

**Program-Change Notification Fix:** Updated the preset-sync loop at the end of `process()` from `for (int i = 0; i < kVizBreath; ++i)` to `for (int i = 0; i < kNumParams; ++i)` (still guarded by `param(i).automatable` and `blocksSinceReset_ > 4`), ensuring parameters `33..38` synchronize back to the MPC UI when switching factory presets while telemetry parameters `30..32` remain excluded.

---

## 5. DSP & Playback State Machine

### 5.1 Trigger & Lifecycle Rules
- **Fresh Note-On (`freshAttack` in `handleMidi`):** Resets `smpPlayPos_ = 0.0`, `smpFadeEnv_ = 0.0f`, and sets `smpPlaying_ = (slotIdx > 0 && slotIdx <= (int)sampleBank_.size())`.
- **Accented Phrase Step (`Step-Trig`, `smpMode == 2`):** On `stepWrapped && effWobbleDepth > 0.04f && stepAcc >= 0.65f` (locked to the same accent gate as `slapPitchEnv_`), resets `smpPlayPos_ = 0.0`, `smpFadeEnv_ = 0.0f`, and sets `smpPlaying_ = true`.
- **Live Slot Switch (`smpSlot != lastSmpSlot_`):** Resets `smpPlayPos_ = 0.0`, `smpFadeEnv_ = 0.0f`, sets `smpPlaying_` if the amp envelope is active and the slot is populated, and triggers `forceCtrlUpdate_ = true`.
- **Inactive Voice (`!ampEnv_.isActive()`) / `reset()`:** Clears `smpPlaying_ = false` and `smpPlayPos_ = 0.0`.

### 5.2 Control-Rate Pitch & Per-Sample Read
- Inside the existing `if (ctrlRemaining <= 0)` block (every 4 or 16 samples — zero `std::pow` per sample):
  ```cpp
  const double semi = smpTrack ? (double)(glideNote + smpTuneSt - 36.0f) : (double)smpTuneSt;
  const double pitchRatio = std::pow(2.0, semi / 12.0);
  smpRateInc_ = mpc::clamp((clip.sampleRate / sr_) * pitchRatio, 0.0625, 16.0);
  ```
- Per-sample linear interpolation with `2.5 ms` anti-click fade-in (`smpFadeInc_ = 1.0f / (0.0025 * sr_)`), wrapping via subtraction in `Loop` mode (`smpMode == 1`) and stopping cleanly at buffer end in `One-Shot`/`Step-Trig`.

### 5.3 Signal Injection Points
- **`Exciter` (`smpRoute == 0`):** Soft-clipped (`fastTanh(sampleOut * 1.8f)`) and crossfaded into `rawExc` before throat modulation, breath/sniff noise, lip waveshaper, and `boreDelay_`.
- **`Layer` (`smpRoute == 1`):** High-passed at `60 Hz` (`sampleHp_.process(sampleOut) * smpMix * 1.25f`) and summed into `buzzRaw` right before the pre-formant saturator and dual stereo `VocalTractFormants`.

---

## 6. Curated Starter WAV Bank (`Content/Samples/`)

Generated by `plugins/Didje/bin/gen_starter_samples.py` (original procedural synthesis, MIT licensed):

| Slot | Filename | Duration | Character & Suggested Route |
|---:|---|---:|---|
| `01` | `01_Breath_Chant.wav` | `2.00 s` | Warm `Aaa-Ooo` vocal formant breath chant (`Exciter` or `Layer`, `Loop`) |
| `02` | `02_Tribal_Syllables.wav` | `1.50 s` | Percussive `Wa-Ka-Ta-Hoo` vocal syllables (`Layer` or `Exciter`, `Step-Trig`) |
| `03` | `03_Throat_Overtone.wav` | `2.00 s` | Harmonic-rich Tuvan overtone shimmer pitched at `C2` (`Track` mode ready) |
| `04` | `04_Wind_Whisper.wav` | `1.80 s` | Filtered airy breath & sibilant consonant texture (`Layer` breath air) |
| `05` | `05_Wood_Claves.wav` | `0.60 s` | Crisp eucalyptus hardwood knock transients (`Exciter`, `One-Shot`/`Step-Trig`) |
| `06` | `06_Shaman_Pulse.wav` | `1.60 s` | Formant-swept ceremonial vocal pulse (`Exciter`/`Layer`, `Loop`) |
| `07` | `07_Sub_Growl_Tex.wav` | `1.50 s` | Gritty vocal-fry & lip-reed rasp pitched at `C2` (`Exciter`, `Track`) |
| `08` | `08_Aether_Choir.wav` | `2.40 s` | Shimmering `C2/G2/C3/E3` vocal pad texture (`Layer` into `AetherSpace`) |

Slots `09`–`16` are open for user drop-in WAVs (`09_*.wav` .. `16_*.wav`) without recompiling.

---

## 7. Touch UI, Q-Link Mapping & Hardware Contract Compliance

- **Tab Placement:** `SAMPLE` is mounted on **`F4` SubTab 2** (`fnKeyIndex = 3, fnKeySubIndex = 1`, `Tab: 4, SubTab: 2`) alongside `SPACE` (`F4` SubTab 1), preserving the hardware-tested 5-key `F1`–`F5` strip.
- **Touch Geometry (above the `y = 487` Q-Link rectangle):**
  - Left vertical **`OFF` / `BYPASS`** bar: `x = 29, y = 30, w = 114, h = 314` (`buttonId = 0`, `numButtonsInGroup = 17`).
  - **`4 × 4` Direct-Tap Slot Matrix (`SLOT 01..16`)**: `266 × 74 px` tiles (`x = 155 + col * 276`, `y = 30 + row * 80`).
  - **Direct-Tap Route / Mode / Pitch Strip (`y = 382..454, h = 72 px >= 68 px`)**:
    - `EXCITER` / `LAYER` (`178 × 72`, `Parameter 35`)
    - `ONE-SHOT` / `LOOP` / `STEP-TRIG` (`148 × 72`, `Parameter 36`)
    - `FIXED` / `TRACK` (`174 × 72`, `Parameter 37`)
- **Bottom Q-Link Row (`Q-Link 1..4`):** `Sample Slot` (`knob`, `overlay: "menu"`), `Sample Mix` (`fader`), `Sample Tune` (`knob`, `polarity: "bipolar"`), `Out Gain` (`fader`).
- **Upper Q-Link Banks (`Q-Link 5..16`):** `Sample Route`, `Sample Mode`, `Sample Pitch`, `Vowel Morph` | `Vowel Peak`, `Wobble Depth`, `Tongue Snap`, `Space Mix` | `Phrase Pat`, `Wobble Rate`, `Lip Drive`, `Sub Weight`.
- **MPC Hardware Safeguards Verified:**
  - Duplicate `"version"` keys preserved via `gen_ui.Obj` + `gen_ui.dump_json`.
  - Zero `Label` widgets over any `Button` (100% SDF-baked PNGs).
  - All static `Text` labels use `"handleName": "Invalid"` and `"showWhenDataModelInvalid": "Show"`.
  - `TUI.json` `stringReplacements` generated for `Parameter 33` (`Off`, `Slot 1`..`Slot 16`).
  - Per-instance sample bank state (zero shared mutable statics).

---

## 8. Verification Results

### 8.1 Build & Validator (`python tools/build.py plugins/Didje`)
- `native` (`didje.dll`): **OK** (`590 KB`)
- `arm32` (`didje-arm32.so`): **OK** (`303 KB`, max GLIBC `2.27`, exports `VSTPluginMain`)
- `arm64` (`didje-arm64.so`): **OK** (`339 KB`, max GLIBC `2.29`, exports `VSTPluginMain`)
- `Content/Samples/`: **8 files copied** into `build/PhilippeBack - VST - Didje/Content/Samples/`
- Validator: **0 errors, 0 warnings** (`all parameter handles are within 0..38`, all PNG assets present, Q-Link rectangles validated).

### 8.2 Host Simulator (`host_sim`)
- Command: `.sdk-tools/host_sim.exe plugins/Didje/build/native/didje.dll test --notes 36 --playing --wav plugins/Didje/build/test.wav`
- Result: **PASS (19 passed, 0 warnings, 0 failures)**
- State chunk: `765` bytes, byte-identical round-trip across all `39` parameters (`0..38`)
- CPU: `0.32–0.35 %` average desktop CPU per 128-frame block (within `< 0.40 %` spec budget)

### 8.3 Functional Test Matrix (`test_sample_layer.cpp`)
- `LOAD`: Opened `didje.dll` with starter `Content/Samples/` — **PASS**
- `T1`: `Sample Slot = Off` v1.3.0 baseline regression — **PASS**
- `T2`: Missing/empty `Content/Samples/` via `MPC_PLUGIN_FOLDER`, sweep `Slot 0..16` @ `Mix 100%` — **PASS** (zero crash, zero NaN/Inf)
- `T3 + T5`: 16-bit mono 44.1 kHz, 24-bit stereo 48 kHz, and 32-bit float mono 40 Hz WAVs at 48 kHz host SR — **PASS**
- `T4`: `Exciter` route (`Slot 1`, `Mix 100%`, `Loop`, C2) — **PASS**
- `T6`: `Step-Trig` (`Slot 2`, `Wakata Roll`, `Wobble Depth 80%`) with 2.5 ms anti-click ramp — **PASS**
- `T7`: `Fixed` vs `Track` pitch modes on C2 / C3 — **PASS**
