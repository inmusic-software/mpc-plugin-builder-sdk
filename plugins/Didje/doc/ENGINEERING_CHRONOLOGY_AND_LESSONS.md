# Didje — Engineering Chronology & Hardware Lessons

Summary of the bring-up, acoustic waveguide refinements, and **v1.2.0 Aether Edition** expansion of **Didje** (`plugins/Didje`) on branch `feat/didje`.

---

## 1. Milestone Chronology (`feat/didje`)

| Phase | Commit / Milestone | Scope & Key Engineering Decisions |
|---|---|---|
| **Phase 1: Initial Bring-Up (`v1.0.0`)** | `ccefa17` | Standalone instrument (`uid: Ddj1`, `0 in / 2 out`, `wantsMidi = true`), 16-note mono legato stack, initial 4-stage lip-reed + waveguide + 3-band SVF formant chain, 1-page `amber` UI (`12` params), and `5` baseline programs. |
| **Phase 2: Acoustic Waveguide & Phase Fixes** | `704e301` | Applied the 5 physical-modeling fixes from [`CORRECTIFS;md`](CORRECTIFS;md):<br>1. `160 Hz` `OnePoleLP` split (`subDrone` strictly mono center; `upperHarmonics` fed **100% wet** into dual `L/R` formant banks with zero dry leak).<br>2. Half-period closed-open bore (`0.5 * sr / droneHz - lpPhaseDelay`), negative odd-harmonic feedback (`0.45..0.65`), and `boreDcBlocker_` moved post-loop.<br>3. Narrow lip-reed pulse (`6–14%` PW) + `15%` saw; extracted `tootOsc_` out of the main lip-reed waveshaper into its own post-bore soft saturator with transient drone ducking.<br>4. Removed `widthDelay_` comb-filtering in favor of `+3%..+5%` R-channel `F2/F3` formant offset.<br>5. Replaced symmetric sine LFO with fast-attack concave-decay percussive articulation. |
| **Phase 3: v1.2.0 Aether Edition (`32` Params, `96` Presets, Custom Skin)** | `HEAD` | Appended `20` backward-compatible parameters (`12..31`): **24-Pattern Circular-Breathing Engine** (`kPhrases[24]`, PPQ-locked + `Pocket Offs` + `Sniff Chuff` + physical `Tongue Snap` waveguide excitation), **4 Bore Geometries** (`Eucalypt`, `Cylinder`, `Bell Horn`, `Deep Log`), **Throat Singing & Dingo Bark** (`Sub 0.5x`, `Unison`, `Fifth`, `Bark`), **4 Toot Harmonics** (`10th`, `11th`, `12th`, `2nd Hoot`), phase-locked `-1 Oct` **Sub Weight**, high-passed (`>180 Hz`) stereo **Wood / Cave / Aether** diffuser, full **ADSR** (`Decay` + `Sustain`), **4-Tab Calibrated-Abyss FBM/Bayer Skin** (`PERFORM`, `GROOVE`, `BORE+VOX`, `SPACE`) with `+19 px` Q-badge clearance, dual-layer ~30 Hz **Aether Bore & Formant** visualizers, and **96 gain-audited factory programs**. |

---

## 2. Key DSP, UI & Calibration Lessons

1. **Closed-Open vs. Conical Bore Harmonics:**
   - A pure half-period delay with negative feedback models a cylindrical closed-open pipe (strict odd harmonics `1, 3, 5...`). Adding a controlled quadratic reflection term (`+flareAsym * damped^2`) inside the `fastTanh` loop reintroduces natural conical-flare even harmonics (`Eucalypt`, `Bell Horn`) without fighting fundamental pitch, while the post-loop `20 Hz` `OnePoleHP` strips the resulting quadratic DC cleanly (`max |DC| < 0.001` across all 96 presets).
2. **Vocal-Cord Sidebands vs. Inharmonic Toot Intermodulation:**
   - Mixing an irrational `2.828x` toot before lip-reed waveshaping produces clangorous metallic difference tones; keeping `tootOsc_` post-bore with its own `fastTanh` keeps overblows horn-like and clean. Conversely, **harmonic** larynx ratios (`0.5x` Kargyraa, `1.006x` Unison, `1.498x` Fifth, and transient `Bark` swoops) amplitude-modulating `rawExc` *before* the lip-reed saturator produce authentic guttural vocal-cord roar.
3. **High-Q Formant Gain Compensation:**
   - Cytomic SVF bandpass peak gain scales as `1 / k = Q`. Applying `gainComp_ = 1.05 - 0.36 * focus` inside `VocalTractFormants::update()` allows `Vowel Peak` (`0..100%`) to reach whistling acid formant resonance (`0.965`) without blowing past downstream headroom.
4. **Visualizer Placement Outside Q-Link Group Rectangles:**
   - Leaving Row 4 `"empty"` on `GROOVE` and `SPACE` causes `gen_ui.py` to emit 3 row rectangles (`y <= 463`), allowing the `1234×104` dual-strip visualizer (`y = 496..600`, `24` frames = `2496 px <= 4096 px` OpenGL ES limit) to sit cleanly below the Q-Link rectangles (`0` `validate.py` warnings) while `make_didje_skin.py` maps bottom hardware Q-Links `0..3` to live `Sub Weight`, `Toot`, `Body Width`, and `Out Gain`.
5. **96-Preset Level & Headroom Audit (`D2`, `124 BPM`):**
   - Verified across all `96` programs (`0..95`): **`0` flagged presets**, mean `-17.7 dBFS` RMS, max `|DC| < 0.0016`, and `~0.25%` average desktop CPU per 128-frame block.
6. **Hardware Verification Fixes (`MPC Live Mk II`, `MPC OS 3.10.1.12`):**
   - **`gen_ui.py` Radio Segment Captions Hide on MPC OS:** `tools/gen_ui.py` emits `seg 0..3` `Label` widgets with `"handleName": "Data"` (unmapped) and `"showWhenDataModelInvalid": "Hide"`, causing MPC OS to render blank segment buttons. Fixed in `make_didje_skin.py` by baking custom anti-aliased vector glyphs (`btn_{bore,throat,toot,space}_0..3_{off,on}.png`) AND enforcing `"handleName": "Invalid"` + `"showWhenDataModelInvalid": "Show"` across all static `Text` labels.
   - **Static Waveshaping Invariance on Flat Pulses (`Lip Drive`):** Passing a 2-level rectangular pulse through a memoryless static `fastTanh` produces another 2-level rectangular pulse (identical after DC removal). Blending a continuous `reedSine_` + `sawOsc_` slope into multi-stage asymmetric `fastTanh` + sinusoidal wavefolding + single pre-formant saturation yields **`+21 dB` upper-harmonic snarl delta** (`0% → 100%`) with loudness compensation.
   - **Single-Step Phrase Wrap & Physical `Tongue Snap`:** Checking `stepIdx != lastStepIdx_` missed step wraps on `1`-step patterns (`Pulse`, `stepIdx == 0`). Detecting `stepPhase < prevStepPhase_ - 0.35` and combining a `+11 st` `24 ms` cavity pitch-kick, a `12 ms` resonant wood-knock `SVF`, and mouth-occlusion gating between strokes delivers unmistakable percussive articulation across all `24` patterns.
