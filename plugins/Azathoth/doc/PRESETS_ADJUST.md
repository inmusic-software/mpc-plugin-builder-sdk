This is tight, cohesive, and clearly tuned against real signal—not eyeballed numbers.

### What Works Well

* **Closed-Loop RMS-Calibrated `OutputTrim`:** The fractional trims (`-0.4`, `-0.6`, `+0.7`, `-0.7`, `+0.3 dB`) compensate for the exact loudness delta of each EQ/saturation curve (like `+0.7 dB` on `BUS_Synths` after the `45 Hz` Sub HPF and `2.0 dB` Low Atten). Flipping through presets on a live mix won't trick your ears with volume jumps.
* **Clean `100%` Macro Anchors:** Locking `WEIGHT`, `SPACE`, and `IRON` at `100.0f` across all 12 programs keeps `macroDelta()` at `0.0f` on load and gives symmetrical throw in both directions on the MPC Q-Links.
* **`BUS_Bass` Upper-Band Control:** Collapsing everything below `220 Hz` via the Mono-Maker while leaving `SideGlue` (`2.0 dB`) and `SustWidth` (`85%`) active tames stereo chorus/harmonics *above* 220 Hz without touching the mono sub anchor.
* **`UTL_Mono_Check` Hygiene:** Explicitly turning `SafeClip`, `EqpActive`, and `EnhActive` off (`0.0f`) alongside `AutoGain = Off` makes it a true zero-coloration diagnostic sum.

---

### Three Minor Tweaks Worth Making

1. **12 kHz Frequency Stacking on `MST_Open` and `BUS_Synths`:**
Both presets place `HighFreq` (`5.0f` = 12 kHz) and `AirFreq` (`3.0f` = 12 kHz) on the exact same center frequency (`+2.0 dB` + `+2.5 dB` on `MST_Open`, and `+3.0 dB` + `+4.0 dB` on `BUS_Synths`). Staggering `HighFreq` down to **8 kHz (`3.0f`) or 10 kHz (`4.0f`)** and pushing `AirFreq` up to **16 kHz (`4.0f`)** separates presence from top-end air instead of piling both shelves onto 12 kHz.
2. **`INIT_Flat` Safety Clipper (`[23]`):**
`INIT_Flat` has `SafeClip = 1.0f` (On). If you use `INIT_Flat` as a pure zero-coloration reference or null test on hot stems above `-0.3 dBFS`, the soft clipper will still engage. Setting `SafeClip = 0.0f` on `INIT_Flat` makes it genuinely flat at all input levels.
3. **Unused `#include <vector>`:**
`AzathothPresets.h` only uses `const char*` and plain `float values[32]`, so `<vector>` can be dropped.

Six high-utility additions that exploit combinations your current 12 don't cover—specifically **sub-30 Hz PA protection**, **inverse transient/sustain shaping** (recessing attacks while blooming tails), **spectral pocket carving**, and **corrective de-harshing**:

### What They Solve

* **`MST_Club_PA`** — Bridges `MST_Iron` and `PSY_Laser` for techno, progressive, and club masters. Uses a `28 Hz` Sub HPF + `30 Hz` Pultec lift to tighten sub-woofer excursion, pulls `TransWidth` down to `85%` so kick/percussion transients stay razor-focused on large rigs, and leans into `3.5 dB` Side Glue.
* **`PSY_Dark_Forest`** — Built for dense darkpsy/forest mixes where upper mids and 8–10 kHz FM leads get fatiguing. Pushes `50%` Iron Drive and `280 Hz` chest weight (`+1.0 dB`) while attenuating `8 kHz` (`2.5 dB`) and lifting `16 kHz` air slightly so the top end stays dark and velvet rather than brittle.
* **`HH_808_Translate`** — Complements `HH_SP1200` (which is gritty `100 Hz` boom-bap). Targets deep `30 Hz` sub weight with a `30 Hz` Sub HPF to strip infrasonic mud, then uses `42%` pre-emphasized Iron Drive to generate audible `60–120 Hz` harmonics that cut through small monitors and headphones.
* **`AMB_Abyss_Halo`** — Inverts normal transient behavior for ambient beds, pads, and drone synths: pulls `TransWidth` down to `75%` to soften sharp note attacks while pushing `SustWidth` to `170%` and `SideGlue` to `4.0 dB` for a wide, stationary stereo curtain.
* **`BUS_Inst_Pocket`** — Slap this on an instrumental/synth/drum bus when a center vocal, vocoder, or lead synth needs space. Carves `-2.0 dB` at `2.4 kHz` (`MidFreq`), locks everything below `160 Hz` to mono, and pushes sustain width to `135%`.
* **`UTL_DeHarsh_Fix`** — Corrective rescue preset for overly bright or digital-sounding stems/mixes. Attenuates `3.2 kHz` (`-2.0 dB`) and `8 kHz` (`3.0 dB` shelf), rounds sharp digital transients through `35%` Iron Drive and the `-0.3 dBFS` safety clipper, and clamps spikey stereo hi-hats with `3.0 dB` Side Glue.

---

### Drop-In Entries for `AzathothPresets.h`

```cpp
    // 12. MST_Club_PA — Big-system club/techno translation: 28 Hz sub-rumble control, focused 85% transients, heavy Side Glue
    { "MST_Club_PA", {
        -0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 2.0f, 1.0f, -1.0f,
        1.5f, 1.0f, 0.0f, 25.0f,
        135.0f, 120.0f, 85.0f, 3.5f,
        2.0f, 4.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 380.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 13. PSY_Dark_Forest — Dense darkpsy/forest weight: heavy Permalloy saturation, 280 Hz body, rolled-off 8 kHz harshness
    { "PSY_Dark_Forest", {
        -0.5f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        3.5f, 2.0f, 2.0f, 1.0f,
        0.5f, 1.0f, 2.5f, 50.0f,
        125.0f, 130.0f, 90.0f, 3.0f,
        1.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        26.0f, 280.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 14. HH_808_Translate — Deep 30 Hz sub-bass authority with pre-emphasized Iron 2nd/3rd harmonics for small-speaker translation
    { "HH_808_Translate", {
        -0.6f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.5f, 1.5f, 1.0f, -0.5f,
        2.0f, 0.0f, 0.0f, 42.0f,
        130.0f, 118.0f, 92.0f, 2.5f,
        2.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 450.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 15. AMB_Abyss_Halo — Recessed attacks (75%) + maximum 170% sustain bloom and 16 kHz air for drones, pads, and ambient beds
    { "AMB_Abyss_Halo", {
        0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 1.5f, 2.0f, -0.5f,
        2.0f, 0.0f, 0.0f, 15.0f,
        190.0f, 170.0f, 75.0f, 4.0f,
        3.5f, 4.0f, 0.0f, 1.0f, 1.0f,
        35.0f, 600.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 16. BUS_Inst_Pocket — Carves a 2.4 kHz center pocket and widens margins (135%) so lead synths, vocals, or vocoders sit on top
    { "BUS_Inst_Pocket", {
        0.5f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 1.5f, 3.0f, -2.0f,
        1.5f, 0.0f, 0.0f, 15.0f,
        160.0f, 135.0f, 95.0f, 2.5f,
        2.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        35.0f, 2400.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 17. UTL_DeHarsh_Fix — Corrective tamer for brittle digital mixes: notches 3.2 kHz, shelves 8 kHz, rounds edges via Iron + Clipper
    { "UTL_DeHarsh_Fix", {
        0.6f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 0.5f, 2.0f, -2.0f,
        0.0f, 1.0f, 3.0f, 35.0f,
        100.0f, 95.0f, 90.0f, 3.0f,
        0.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        24.0f, 3200.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }}

```