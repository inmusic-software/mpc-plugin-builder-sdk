# Didje v1.3.0 — Wrap-up

Final state of **Didje** (`uid Ddj1`, 33 params `0..32`, 96 programs) after hardware testing on an **Akai MPC Live Mk 2** (MPC OS 3.10.1.12, 32-bit). Commit `e008e89` on `feat/didje`. Final build installed on Drive `32` and the MPC app restarted.

Verification: `tools/build.py` 0 errors / 0 warnings (native, arm32, arm64); `host_sim` 19 passed, 0 warnings, 0 failures, about 0.30 % CPU.

## What shipped in v1.3.0

| Area | Result |
|---|---|
| Patterns | 48 patterns (`0..23` frozen, `24..47` appended) on 4 `F5` sub-pages: `PAT TRAD`, `PAT CLUB`, `PAT POLY`, `PAT VOW`, 12 pads each. |
| Rate divisions | 9 direct-tap keycaps, `128 x 68 px`, full width, ordered slow to fast: `1/2, 1/4D, 1/4, 1/8D, 1/8, 1/16D, 1/8T, 1/16, 1/16T`. |
| `1/16D` | **Replaced `1/32`** at choice index 8 (`0.375` beats). Safe because the plugin is unreleased. "PSY: Hi-Tech Chatter" moved from `1/32` to `1/16T`. |
| Debounce | `Wobble Rate` debounce lowered from 70 ms to 45 ms: instant on touch, still filters fast Q-Link sweeps. |
| Playhead | `Viz Step` is step-locked: `1 + (stepIdx * 16) / patLen`. A 4-step pattern holds on LEDs `1 / 5 / 9 / 13`. |
| Pad aftertouch | Reworked (see below). |
| Other | CC64 drone latch, `0xA0` poly pressure, and `Viz Step` telemetry (`Param 32`, non-automatable). |

## Hardware findings (the useful lessons)

1. **A `Label` on top of a `Button` swallows the touch.** The rate buttons felt fine once their labels were baked into the PNGs, while pattern pads (title and badge `Label`s over the top half) felt bad. Fix: all text on touch targets is now rendered into the images with SDF glyphs in `gen_didje_art.cpp`. This covers the rate keycaps, the 48 pattern pads and the 16 four-way switch segments (`btn_*`). Only non-touch captions stay as `Label`s.
2. **Button height matters.** The rate row was `40 px` (about 4.7 mm). It is now `68 px`, and the pattern pads are `82 px`.
3. **The "1/8 looks like 1/8D" report was a display artifact.** `Wobble Rate` and the `buttonId` mapping were correct. The playhead stretched 4 steps over 16 LEDs, so each LED lasted 62.5 ms at `1/8` and lagged the ~30 Hz UI. Snapping to real steps fixed it.
4. **MPC pad curves do not affect aftertouch.** They scale velocity only. A resting finger already sends `0xA0` about 35..65, and the old linear map with no deadzone drove six stages at once, so the instrument "screamed". Fix:
   - 32 % deadzone and a cubic taper;
   - 80 ms hold-off after note-on, and 55 ms slew;
   - smaller depths: Lip Drive `+14 %` (headroom-scaled), formant Q `+6 %`, vowel `+10 %`, breath `+20 %`, output `+12 %`, Toot only when a Toot blend is set, throat growl `+12 %`.

   Measured full-pressure (`127`) high-frequency lift: `+4.7 dB` (Earth Drone), `+2.9 dB` (Psy Acid), against about `+12.7 dB` before. Pressure at or below 60 adds about 0 dB.

## Files touched

- `src/Didje.cpp`: aftertouch conditioning, debounce, step-locked `lastDisplayStep16`, `1/16D` timing.
- `bin/gen_didje_art.cpp`: SDF text engine, baked pad, rate and switch art, backdrop tray geometry.
- `bin/make_didje_skin.py`: layout (pads `y 30..288`, rate row `y 311..379`, playhead `y 407..471`, all above the Q-Link rectangle at `y 487`), slow-to-fast button order, removal of overlay labels.
- `README.md`, `doc/Didje - User Guide.md`, `doc/ENGINEERING_CHRONOLOGY_AND_LESSONS.md`: updated.

## Known limits and follow-ups

- Parameter list changed (`1/32` removed) and the debounce and aftertouch behaviour changed, so any saved test projects may differ.
- Patterns with 12 steps land on LEDs `1, 5, 9, 13`, which is not a perfect 1:1 mapping.
- Aftertouch constants are tuned by ear on one MPC. If it still feels early or late, adjust the `0.32` deadzone and the cubic exponent in `process()`.
- Remember to turn Developer Mode off again on any network you do not control.
