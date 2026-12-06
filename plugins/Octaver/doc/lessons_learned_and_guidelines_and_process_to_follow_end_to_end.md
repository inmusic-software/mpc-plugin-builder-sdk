# MPC Plugin Engineering Playbook: Lessons Learned, Guidelines & End-to-End Process

**Distilled from building `Vocoder v2.0.0` (Cosmos/Cylon) & `Octaver v1.1.0` (Cosmos 1999 / Moonbase Alpha) on the Akai MPC Plugin SDK**

Use this playbook from **Day 0 to Release** on every future standalone Akai MPC / MPC Sample plugin so every build ships with studio-grade DSP, zero-jump RMS-calibrated presets, touch-safe custom skins, readable Marp training decks, and clean hardware deployment.

---

## Table of Contents

1. [End-to-End 10-Phase Workflow](#1-end-to-end-10-phase-workflow)
2. [Permanent Identity & ABI Guidelines](#2-permanent-identity--abi-guidelines)
3. [DSP Engineering & ARMv7 Realtime Lessons](#3-dsp-engineering--armv7-realtime-lessons)
4. [Non-Destructive Bidirectional Macro Architecture](#4-non-destructive-bidirectional-macro-architecture)
5. [Closed-Loop RMS Preset Calibration Process](#5-closed-loop-rms-preset-calibration-process)
6. [UI, Custom Skin & Intent-to-Look Alignment](#6-ui-custom-skin--intent-to-look-alignment)
7. [Build, Validation & `host_sim` Gate](#7-build-validation--host_sim-gate)
8. [Documentation & Bulletproof Marp Course Styling](#8-documentation--bulletproof-marp-course-styling)
9. [Windows / PowerShell / Worktree Gotchas](#9-windows--powershell--worktree-gotchas)
10. [MPC Hardware Deployment & Release Checklist](#10-mpc-hardware-deployment--release-checklist)

---

## 1. End-to-End 10-Phase Workflow

Follow these phases strictly in order—never skip verification gates:

```text
Phase 0: Git Branch & SDK Fixes    ──► Branch from main, carry over framework/tools fixes, update .gitignore
Phase 1: Scope & Permanent ABI     ──► Confirm Vendor + Name, design params + Knob FX, scaffold via new_plugin.py
Phase 2: DSP Implementation        ──► Build realtime-safe DSP (split into *Dsp.h when >800 lines)
Phase 3: Macros + Extra State      ──► Append bipolar non-destructive macros + 4-byte magic baseline chunk
Phase 4: Categorized Presets + RMS ──► Write prefixed presets + ctypes calibrator targeting unity RMS pocket
Phase 5: Theme, Art & Custom Skin  ──► Generate/composite 1280x628 BGs, odd-frame strips, skin JSON, inspect preview
Phase 6: Build & Automated QA      ──► Build native/arm32/arm64 (0 warnings), pass host_sim (32/128/512) + DFT checks
Phase 7: Intent-to-Look Critique   ──► Audit Page 1 cold: clear identity, live mode cue, readable hybrid labels
Phase 8: Docs & Marp Course        ──► Write README.md, doc/MANUAL.md, doc/COURSE.marp.md (dark table CSS!)
Phase 9: Controlled MPC Deploy     ──► Ask user first -> mpc_remote.py add/update -> ask -> restart --yes
Phase 10: Package & Git Release    ──► tools/package.py -> commit clean source -> push to origin (never upstream)
```

---

## 2. Permanent Identity & ABI Guidelines

Once a user saves an MPC project using your plugin, these items are **permanent**:

1. **Vendor & Plugin Name:** Confirm manufacturer name (never invent a placeholder) and short plugin name **before** scaffolding. `plugin.json` `name`/`manufacturer`, `PluginInfo::name`/`vendor`, and the output folder `"<Manufacturer> - VST - <Name>"` must match verbatim—MPC matches skins by these strings.
2. **Unique ID (`uid`):** `plugin.json` `"uid"` and `MPC_FOURCC(...)` in C++ must stay identical forever.
3. **Parameter Order & IDs:** Never reorder parameters or rename `"id"` strings. Always **append** new parameters (e.g., macros or v2 features) at the end of `ParamIndex`.
4. **Parameter 0 Rule:** The MPC host nudges Parameter `0` (`0 → 1 → 0`) on every load. Always make Parameter `0` harmless master **`Volume`** with **zero side effects** in `parameterChanged()` (no `applyMacros()`, no `requestDisplayUpdate()`, no filter resets).
5. **Unique Display Names (Case-Insensitive Discipline):** Never give two parameters names that differ only in capitalization (e.g., `"Freeze"` on Param 35 and `"FREEZE"` on Param 43)—it creates confusion in automation lanes and `ui.json` lookups. Use distinct names like `"Freeze"` vs `"FREEZE PAD"`.
6. **MPC Sample Knob FX (Effects Only):** Every effect **must** ship `shortName` (`≤ 12 chars`), `knobs` (3 entries), and `shiftKnobs` (3 entries) in `plugin.json` pointing to 0-based `ParamIndex` integers with `≤ 8 char` labels. Choose Program 0's defaults carefully—on MPC Sample, unmapped parameters stay fixed at Program 0's values.
7. **SDK Fixes to Carry Over on Clean Branches:** Until merged into upstream `main`, carry over:
   - `framework/mpc_plugin.h`: `isBulkLoading()` flag around `internalLoadState()` / `setProgram()` + `if (prepared_) requestDisplayUpdate();` in `setProgram()` so selecting a preset refreshes touchscreen widgets live.
   - `tools/gen_ui.py`: `remap=[("Data", ctl.param.handle)]` on segment `Label`s if radio segments are ever used.

---

## 3. DSP Engineering & ARMv7 Realtime Lessons

The MPC Live / Live II / One runs a 32-bit **ARMv7 Cortex-A17** that is ~10–40× slower than a desktop CPU.

### Non-Negotiable Realtime Rules
- **Zero allocation, locks, logging, or file I/O in `process()`.** Pre-allocate every delay line, ring buffer, and LUT in `prepare(sampleRate, maxBlockSize)`.
- **Variable block sizes:** Treat `maxBlockSize` as a ceiling; MPC sends 32–512 frames. Always test `host_sim --block 32` and `--block 512`.
- **Zero per-sample transcendental calls in inner loops:**
  - Precompute Hann windows in a `512`-entry LUT (`HannLut`) instead of calling `std::sin()` per sample.
  - Use `mpc::dsp::fastTanh`, `fastSin01`, and rational `softCeil`.
  - Update modulated SVF filter coefficients every **8 samples** (`if ((tick++ & 7) == 0)`), not every sample.
- **Auto-bypass idle sections:** Skip polyphonic voices, modulation delays, and shimmer clouds whenever their depth/level is `≤ 0.001f`. Result: `Octaver` runs at **`0.35%` desktop CPU** (~2–4% of one ARMv7 core).

### Hard-Won Audio Quality Lessons
1. **Gain-Match All Engines at the DSP Level:** Before preset calibration, measure every engine (`Analog`, `Poly`, `Fuzz`, `Hybrid`, `Synth`) on the same test tone. In `Octaver`, raw CMOS `Fuzz` originally ran `+8 dB` hotter than `Poly`—scaling the fuzz stages internally brought all 5 engines within `~1.5 dB` so flipping `Engine` live (or via SHIFT Knob 1 on MPC Sample) never blasts the listener.
2. **Verify Pitch & Harmonics Mathematically (DFT Check):** Always build a quick DFT verification in Python (`ctypes` loading `build/native/<slug>.dll`) to check target bins (e.g., `55 / 110 / 220 / 330 / 440 Hz` for an octaver). This immediately caught our wide-band Ringer/Octavia `+1 Oct` pre-filter attenuating `220 Hz` fundamentals by 12 dB—fixing the pre-filter (`120 Hz–3 kHz`) boosted `+1 Oct` by `+17 dB` cleanly!
3. **Smooth Grain Pitch Shifters Without Heavy FFTs:** Naive 2-tap delay pitch shifters produce hollow comb artifacts on chords. Adding **4-point Hermite interpolation** + a tiny **SOLA-lite sparse cross-correlation splice search** (6-point template over `±3 ms` step 4, executed *only* at grain wrap = ~25 times/sec = `<0.02%` CPU) + **locked stereo phase when `Detune == 0`** delivers smooth, POG-grade polyphonic shifting at negligible ARMv7 CPU!
4. **Full-Wave Rectifier Knee Sizing:** Using `sqrt(x² + knee) - sqrt(knee)` softens rectification harshness, but if `knee` is too large (`0.0025`), quiet signals get squared and disappear. Use `knee = 1e-5` to `1e-4`.
5. **Prevent Unintended Darkening on Resonant Envelope Filters:** When `Env Filt == 0%` and `Resonance` is raised, anchor the SVF base cutoff near `Hi Tone` (not a fixed low frequency) so raising resonance doesn't unexpectedly muffle bright fuzz or upper octaves.
6. **Transparent Post-FX Soft Ceiling (`softCeil`):** Stacking 4 voices + Drive + Resonance + Shimmer (or Cylon macros) can exceed `0 dBFS`. A transparent ceiling (linear below `0.85`, rational knee `0.85 + 0.14*over/(over+0.14)` asymptotically approaching `±0.99`) prevents digital clipping without squashing normal dynamics.
7. **Silence & Noise Gate Hygiene:** Feed gates and unvoiced detectors cleanly with smoothed envelopes (`2 ms` attack / `45 ms` release). Every preset must output **`-200.0 dBFS`** on silent input (zero idle oscillator bleed, zero divider chatter, zero DC offset).
8. **Freeze Looper Architecture:** Place the seamless Hann-crossfaded Freeze loop on the **wet input feed** (after Dry tap, before engines/filters/FX). That lets you freeze a chord with 45 ms smooth crossfade, **keep soloing dry over top**, AND continue morphing the frozen audio with voices, filters, rotary, and macros!
9. **State Resets on Mode/Choice Changes:** Whenever switching modes, verify any cached mode trackers (like `lastCarWave_`, `lastUseDiatonic_`, `phraseWasClosed_`) are explicitly invalidated or initialized safely so no stale DSP state carries over.

---

## 4. Non-Destructive Bidirectional Macro Architecture

Bipolar macros (`-100% .. +100%`, default `0%`) let performers push any factory preset harder (`+`) **or** strip/tame it (`-`) without destroying the patch:

1. **Baseline Storage:** Keep `float baseParams_[kNumBaseParams]` initialized in constructor after `addParam()`.
2. **Bulk-Load Guard (`isBulkLoading()`):**
   - During `setProgram()` and `internalLoadState()`, `isBulkLoading()` is `true`. Inside `parameterChanged(idx, val)`, record `baseParams_[idx] = val` and return immediately (do not cascade `applyMacros()`).
3. **Manual Edit Back-Solving:**
   - When the user manually edits a base parameter `idx` (`!isBulkLoading() && !applyingMacros_`), compute `baseParams_[idx] = clampParam(idx, plainValue - macroDelta(idx))`.
   - Returning macros to `0%` preserves the user's manual edit with **`0.000000` error**!
4. **Macro Cascade (`applyMacros()`):**
   - Set `applyingMacros_ = true`, recompute every macro-targeted parameter from `clampParam(t, baseParams_[t] + macroDelta(t))`, call `set(t, val)`, clear `applyingMacros_ = false`, then `if (prepared_) requestDisplayUpdate();`.
   - Include subtle **automatic `Volume` gain compensation** on high-energy macros (`FUZZ CORE` `-2.4 dB`, `SUB -1/-2` `-0.8 dB`) so cranking macros live stays balanced.
5. **Project Persistence (`saveExtraState` / `loadExtraState`):**
   - Serialize a 4-byte magic (`"OCTB"` / `"VOCB"`), `uint32_t count`, and `baseParams_[0..count-1]` as IEEE-754 floats.
   - Because `internalLoadState()` loads parameters first (`bulkLoading_ = true`) and calls `loadExtraState()` afterward, `host_sim` Check 3 (`effGetChunk → randomise → effSetChunk → effGetChunk`) passes **byte-identically**!
6. **Automated Round-Trip Test:** Always assert in Python that sweeping all 8 macros `0% → +100% → -100% → 0%` restores all base parameters with `max_err < 1e-4` (target: `0.000000`).

---

## 5. Closed-Loop RMS Preset Calibration Process

Nothing ruins a standalone plugin faster than scrolling presets and getting blasted by a `+10 dB` volume jump.

### Naming & Organization Rules
- Group presets using **3–5 letter uppercase category prefixes** (e.g., `INIT`, `BASS`, `ORGAN`, `FUZZ`, `SYNTH`, `BEAT`, `SHIM`, or `VOCAL`, `CYLON`, `CHORD`, `HARM`, `SONG`, `DIRTY`, `DRUM`, `SFX`).
- Keep names `≤ 22` characters so MPC's preset browser never truncates them awkwardly.
- Always anchor all performance macros to `0.0f` in every factory preset.
- Keep `INIT` templates at indices `0..N` (Program 0 must be a clean, versatile default—it is also what MPC Sample loads!).

### Closed-Loop Calibration Script (`plugins/<Name>/bin/calibrate_presets.py`)
1. Load `build/native/<slug>.dll` directly via Python `ctypes` (`VSTPluginMain`).
2. Generate a **standardized `-14.0 dBFS` musical test signal** covering the plugin's real use cases (e.g., rich bass note + polyphonic chord strum + mid lead riff for Octaver; vocal formant modulator + saw chord carrier routed per mode for Vocoder).
3. For every preset:
   - Reset plugin state (`effSetProgram` + `effMainsChanged(0/1)`), process test audio, skip initial `150 ms` warmup, measure stereo **RMS**, **Peak**, **NaN/Inf**, and **Silence floor** (`-200 dBFS` target).
4. Compute exact `Volume` trim at **`0.1 dB` resolution** targeting **`-14.0 dBFS` unity** (matching dry input so Bypass ON/OFF causes zero level shift!).
   - Cap Program 0 `Volume ≤ 0.0 dB` (keeps `host_sim`'s hot test signal comfortably below `0 dBFS` with zero clipping warnings).
   - Enforce peak safety (`peak ≤ -0.9 dBFS`).
   - If a very sparse/swelled preset falls short even near the `Volume` cap, raise its internal mix/voice balance slightly (or `Makeup` pre-saturation) instead of exceeding safe peak limits.
5. Patch `src/<Name>Presets.h`, rebuild all targets, and re-run verification:
   - **Benchmark:** `Octaver v1.1.0` achieved **50/50 presets within `±0.05 dB`** (`-14.05` to `-13.95 dBFS`, **`0.10 dB` total spread**, max peak `-1.33 dBFS`, `0` NaNs).

---

## 6. UI, Custom Skin & Intent-to-Look Alignment

### Intent-to-Look Alignment Checklist (Lessons from `LOOK_ADJUST.md`)
Before finalizing a custom skin, inspect `macros_preview.png` **cold** (pretend you've never seen the plugin) and verify:
1. **Immediate Identity on Page 1:** Does Page 1 instantly communicate *what* the plugin does, not just its sci-fi/art theme?
   - Bake concise audio identity markings right into the themed console header (e.g., `OCTAVER · 5-ENGINE MULTI-MODE` + `-2 · -1 · 0 · +1 · +5` pitch scale pills).
   - Surface the defining mode parameter (e.g., **`ACTIVE ENGINE`**) live on Page 1 as a tappable status readout so you never have to switch tabs just to see or change the active engine!
2. **Instant-Clarity Hybrid Macro Names:** Theme-only names (`EAGLE SHIM`, `REACTOR`, `CENTRIFUGE`, `STASIS`) add mental translation lag during live sets. Use **hybrid names** (`SUB -1/-2`, `OCT +1/HM`, `FUZZ CORE`, `ENV WAH`, `PAD SWELL`, `ROTARY`, `SPACE WID`, `FREEZE PAD`) paired with rich thematic animated icons—zero mental friction, 100% personality!
3. **Bridge Polish & Grit:** Pair clean themed consoles with subtle tonal grit cues where appropriate (e.g., 1974 orange/black/yellow hazard stripes on `FUZZ CORE`) while keeping Edit tabs (Tabs 2–4) 100% literal, dark, high-contrast, and distraction-free.

### Technical Skin & Touchscreen Rules
- **Zero generic sliders:** Every control uses a kit widget (`knob`, `fader`, `switch`) or bespoke animated filmstrip. Treat any `gen_ui.py` generic-slider warning as a bug.
- **Touch-safe choice controls:** Use **`knob` with `"overlay": "menu"`** for choice parameters (`Engine`, `Harm Int`, `Range`, `Mod Mode`, `Mod Sync`). Narrow 4-way `radio4` segments (~60px wide) clip labels and sibling `Label` overlays can intercept finger taps on MPC Live II. Use `switch` (`toggle`) for `bool` parameters only.
- **Single Q-Link Orientation:** Pick `"rows"` or `"columns"` per plugin (never mix). Group every 4 controls into one logical unit so the MPC Q-Link focus rectangle frames each set evenly (`validate.py` flags gaps differing by `>12 px`).
- **Odd Frame Counts for Bipolar Filmstrips:** Render **23 frames** (`0..22`) instead of 22 so frame **`11`** is the exact mathematical `0%` center detent!
- **Circular CRT Icon Clipping:** When rendering procedural `.NET System.Drawing` gauge icons, always call `$g.SetClip($innerEllipsePath)` before drawing icon art and `$g.Restore($state)` afterward so horizons/glows never bleed past the circular bezel rim.
- **Direct-Tap Header Mode Switches (`Button` Radio Groups with Baked PNG Text!):**
  - **Hardware Gotcha:** Never put `Mouse Down -> Show Overlay` on a `Label`-only non-focusable (`acceptsHWFocus: "No"`) custom component — MPC firmware ignores touch actions on non-focusable label-only containers and `MenuOverlay` dismisses on focus loss (attach `Show Overlay` only to `Double Click` / `Enter Pressed` on standard focusable controls).
  - **Proven Single-Tap Pattern:** For instant single-tap mode switching (like `ANA` / `POL` / `FUZ` / `HYBRID` / `SYNTH` in the top-right header bay), place **native `Button` radio widgets** (`numButtonsInGroup: N`, `buttonId: 0..N-1`, `gestureBehaviour: "Instant"`, `acceptsHWFocus: "Yes"`, `remap: Data -> Parameter N`) strictly outside `qlinkBoundsData`, and **bake the text labels directly into the `onImage`/`offImage` PNGs** (zero sibling `Label` overlays!). Always verify `Parameter N` is in `replacementStrings`.
- **Visual Inspection Gate (ALL Tabs!):** Always generate a composite `1280×628` `doc/macros_preview.png` **and** draw slot + Q-Link rectangle overlays across **every** decorative-bezel console tab (`OCTAVER`, `SHAPER`, `MOD & FX`)! Default `gen_ui` slots (`x=23..1261`, Q-Link `13..1271`) overlap 35–46px decorative side bezels — measure the dark interior pixels and inset `SLOT_X`/`SLOT_W`/`QLINK_PAD` (e.g., `SLOT_W=274`, `SLOT_X=[62,356,650,944]`, Q-Link `x=54..1226`) so every button, knob, fader, and focus box clears every side rail cleanly.
- **Custom Skin Rebuild Order:** Because `plugins/<Name>/skins/` bypasses `gen_ui.py` during `tools/build.py`, whenever `ui.json` or parameter names/indices change, run:
  1. `python tools/build.py plugins/<Name> --target native` (refreshes `build/params.json`)
  2. `python plugins/<Name>/bin/make_*_skin.py` (rebuilds `skins/TUI.json` + `skins/Q-Links.json` + assets)
  3. `python tools/build.py plugins/<Name>` (compiles all 3 targets + validates everything)

---

## 7. Build, Validation & `host_sim` Gate

Never declare a plugin done (or deploy to hardware) until ALL FOUR gates pass with **0 errors and 0 warnings**:

1. **Full 3-Target Build & Validator:**
   ```powershell
   python tools/build.py plugins/<Name>
   ```
   Confirm:
   - `native` (`.dll`/`.so`/`.dylib`), `arm32` (`-arm32.so`), `arm64` (`-arm64.so`) all compile cleanly.
   - `max GLIBC requirement ≤ 2.27`, exports `VSTPluginMain`.
   - `uid`, `name`, `manufacturer`, `kind`, `numInputs`, `numOutputs` match binary.
   - All 6 MPC Sample Knob FX lines print the exact intended parameter indices, short labels, and initial values.
   - `TUI.json`: `Q-Link group rectangles enclose their controls evenly`, all handles in `0..(N-1)`, every referenced image present, tab count matches `Q-Links.json`.
2. **Host Simulator (`128`, `32`, `512` blocks):**
   ```powershell
   .sdk-tools\host_sim.exe plugins\<Name>\build\native\<slug>.dll test --seconds 3 --wav plugins\<Name>\build\test.wav
   .sdk-tools\host_sim.exe plugins\<Name>\build\native\<slug>.dll test --block 32 --seconds 2
   .sdk-tools\host_sim.exe plugins\<Name>\build\native\<slug>.dll test --block 512 --seconds 2
   ```
   Confirm: **0 failures, 0 warnings**, byte-identical chunk round-trip, silence `-200.0 dBFS`, no NaN/Inf/denormals/clipping, average desktop CPU `< 1–2%`.
3. **DSP & Preset Calibration Harness:**
   ```powershell
   python plugins/<Name>/bin/calibrate_presets.py
   ```
   Confirm: DFT pitch/tone verification passes across all engines, `Freeze` sustains cleanly, macro round-trip error `== 0.000000`, and **all presets sit within `±0.5 dB` of target RMS** with safe peak headroom.

---

## 8. Documentation & Bulletproof Marp Course Styling

Every finished plugin should ship three cohesive docs:
1. **`README.md`**: Concise overview, engine/page tables, MPC Sample Knob FX table, install requirements (MPC OS 3.10.1+ & MPC Sample v1.4.0+), links to `doc/MANUAL.md` and `doc/COURSE.marp.md`, honest limitations/CPU notes, and license/credits.
2. **`doc/MANUAL.md`**: Complete reference with ASCII signal flow, every engine, macro, parameter, full preset directory, practical MPC workflows, and troubleshooting table.
3. **`doc/COURSE.marp.md`**: Visual multi-module Marp slide deck (`16:9`, themed in the plugin's exact color palette, embedding real `macros_preview.png` & background artwork).

### Critical Marp CSS Lesson (Prevent Unreadable White Tables!)
Marp's `theme: default` applies GitHub Markdown light-mode table CSS (`table tr { background-color: #fff; }` / `tr:nth-child(2n) { background-color: #f6f8fa; }`), which turns dark-themed slides with light text into **unreadable white-on-white tables**!

**Always include these `!important` overrides in every dark Marp course:**

```css
table {
  width: 100%;
  border-collapse: collapse;
  font-size: 18px;
  background-color: #1a1c21 !important;
  border: 1px solid #3a3d46 !important;
}
table thead, table tbody { background-color: #1a1c21 !important; }
table tr { background-color: #1a1c21 !important; border-top: 1px solid #32353f !important; }
table tr:nth-child(2n) { background-color: #21242b !important; }
table th {
  background-color: #262932 !important;
  color: #f5c52b !important;
  border: 1px solid #3d414d !important;
  border-bottom: 2px solid #ff6a1a !important;
}
table td {
  background-color: #1a1c21 !important;
  border: 1px solid #32353f !important;
  color: #f5ecd8 !important;
}
table tbody tr:nth-child(even) td { background-color: #21242b !important; }
table td strong { color: #ffffff !important; }
table td code {
  background: #121318 !important;
  color: #ff8b3d !important;
  border: 1px solid #3d414d !important;
}
```

### Doc Sync Hygiene
- Whenever macro or preset names change, grep (`Select-String`) across `README.md`, `doc/MANUAL.md`, and `doc/COURSE.marp.md` to confirm **zero stale names** remain.
- Keep source `.marp.md` tracked in git; only commit large exported `.pdf` files if the user explicitly asks.

---

## 9. Windows / PowerShell / Worktree Gotchas

Concrete pitfalls encountered on Windows 10/11 + PowerShell 5.1 + Git Worktrees:

| Pitfall | Cause | Permanent Fix |
|---|---|---|
| **PowerShell variable collision (`$CX` vs `$cx`)** | PowerShell variables are **case-insensitive** — local `$cx` silently overwrites global `$CX`! | Use distinct names (`$HALF` vs `$cx`). |
| **PowerShell `[int]($idx / 4)` wrong row** | .NET `[int]` uses banker's rounding (`2/4 = 0`, `3/4 = 1`, `6/4 = 2`!). | Always use `[int][Math]::Floor($idx / 4)`. |
| **`Graphics.FillPie` type conversion error** | `.NET` `FillPie` accepts `Rectangle` or 4 `float`s, **not** `RectangleF`. | Call `$g.FillPie($brush, [float]$x, [float]$y, [float]$w, [float]$h, [float]$start, [float]$sweep)`. |
| **Inline `(if (...) { ... })` inside `New-Object` / method args** | PowerShell 5.1 parses `if` inside method parens as a cmdlet name. | Assign `$val = if (...) { ... } else { ... }` on the line before calling the method. |
| **Backticks inside double-quoted `Select-String` patterns** | `` ` `` is PowerShell's escape character inside `"..."`. | Always use single quotes `'...'` around regex patterns. |
| **Sandbox blocks Windows Store `python.exe` / worktree `git` / SSH** | Windows Store AppExecutionAlias & external `.git` worktree pointer sit outside workspace sandbox. | Run pure PowerShell `.NET` image scripts sandboxed; run `python`, `host_sim.exe`, worktree `git`, and `mpc_remote.py` with `BypassSandbox: true`. |
| **Keep plugin scripts self-contained** | Never reuse scripts directly from another plugin's folder. | Keep bespoke scripts (`prep_*_backgrounds.ps1`, `gen_*_strips.ps1`, `make_*_skin.py`, `calibrate_presets.py`) inside `plugins/<Name>/bin/`. |

---

## 10. MPC Hardware Deployment & Release Checklist

### User-Controlled Remote Deployment (`tools/mpc_remote.py`)
- **Strict Permission Rule:** Never run `add`, `update`, `import`, `remove`, or `restart` without explicit user permission for **that specific build and MPC** in the current conversation.
- **Always pass non-interactive flags:** `--drive <N> --no-color` (and `--yes` on `restart` only after user agrees, reminding them unsaved project data is lost).
- **Check dynamic DHCP IPs & drives:** MPC IP addresses can change across reboots (`192.168.87.32` → `192.168.87.24`). Run `list` or `info` if an IP changes.
- **Watch for `noexec` on removable SD cards:** Some boots mount removable FAT/exFAT drives `noexec`, which can prevent the MPC from loading `.so` binaries from that card. If a plugin installs cleanly but doesn't appear after restart, install to internal storage (`az01-internal-sd`) instead.
- **No system hacks:** Only use `tools/mpc_remote.py` (official Developer Mode) or manual copy into `<drive>/VST2 Plugins/`. Remind users to keep **MPC OS 3.10.1+** and **Preferences → Enhancements (Beta) → Enable Enhancements + External Plugin Support** enabled (and on **MPC Sample**: firmware **v1.4.0+**, **MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support**, installed via SD Card Access mode with safe eject).

### Packaging & Git Release
1. Bump semantic `"version"` in `plugin.json` and `info.version` in C++ before releasing.
2. Run `python tools/package.py plugins/<Name>` → generates `plugins/<Name>/dist/<slug>-<version>-mpc.zip` (complete plugin folder + `INSTALL.txt` + `README.md`).
3. Verify `git status -uall --short` contains **zero** `build/` or `dist/` artifacts.
4. Commit clean source + docs + assets + `skins/` and push to `origin` (`git push -u origin feat/<name>`) — **never** push to `upstream` unless explicitly requested.
