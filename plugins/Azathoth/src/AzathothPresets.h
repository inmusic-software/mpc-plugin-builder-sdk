// AzathothPresets.h — 12 Curated & Closed-Loop RMS-Calibrated Mastering/Bus Presets
// for PhilippeBack Azathoth v1.0.0
//
// SPDX-License-Identifier: MIT
//
// All presets anchor Bank 0 Macros (WEIGHT, SPACE, IRON) at 100.0% (neutral unity)
// so presets load transparently and respond symmetrically to macro performance turns.
// Parameter order matches ParamIndex (0..31) in Azathoth.cpp.

#ifndef AZATHOTH_PRESETS_H
#define AZATHOTH_PRESETS_H

#include <vector>

namespace azpresets {

struct PresetDef
{
    const char* name;
    float values[32];
};

// Choice index reference:
//   Voicing   : 0=Mastering, 1=Iron, 2=Club/Psy
//   AutoGain  : 0=Off, 1=Auto, 2=Lock
//   Audition  : 0=Stereo, 1=Mono, 2=Mid, 3=Side, 4=Delta
//   LowFreq   : 0=20Hz, 1=30Hz, 2=60Hz, 3=100Hz
//   HighQ     : 0=Broad, 1=Medium, 2=Tight
//   AirFreq   : 0=5k, 1=8k, 2=10k, 3=12k, 4=16k
//   HighFreq  : 0=3k, 1=4k, 2=5k, 3=8k, 4=10k, 5=12k, 6=16k
//
// Column map (indices 0..31):
//  [0] OutputTrim  [1] WEIGHT     [2] SPACE      [3] IRON       [4] Mix
//  [5] Voicing     [6] AutoGain   [7] MatchOut   [8] Audition
//  [9] LowBoost   [10] LowAtten  [11] LowFreq   [12] MidSculpt
// [13] HighBoost  [14] HighQ     [15] HighAtten [16] IronDrive
// [17] MonoMaker  [18] SustWidth [19] TransWid  [20] SideGlue
// [21] DynamicAir [22] AirFreq   [23] SafeClip  [24] EqpActive  [25] EnhActive
// [26] SubHpf     [27] MidFreq   [28] HighFreq
// [29] AGMeter    [30] CorrMeter [31] GlueGR

static constexpr float kAgIdle = 5.0f / 24.0f; // AUTO frozen @ 0 VU

static const PresetDef kFactoryPresets[] = {
    // 0. MST_Open — Program 0 (MPC Sample default!): transparent mastering sheen, gentle tail bloom, zero center smear
    { "MST_Open", {
        -0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        1.5f, 0.5f, 2.0f, 0.0f,
        2.0f, 0.0f, 0.0f, 10.0f,
        80.0f, 115.0f, 100.0f, 1.5f,
        2.5f, 3.0f, 1.0f, 1.0f, 1.0f,
        20.0f, 500.0f, 5.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 1. INIT_Flat — 100% neutral zero-coloration mastering template
    { "INIT_Flat", {
        0.0f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 2.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,
        20.0f, 100.0f, 100.0f, 0.0f,
        0.0f, 3.0f, 1.0f, 1.0f, 1.0f,
        20.0f, 500.0f, 4.0f,
        0.0f, 0.0f, 0.0f
    }},

    // 2. MST_Iron — Heavy analog console cohesion with tight Pultec 60 Hz low-end trick & Permalloy drive
    { "MST_Iron", {
        -0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        2.5f, 1.5f, 2.0f, -0.5f,
        1.5f, 1.0f, 0.5f, 35.0f,
        100.0f, 110.0f, 95.0f, 2.5f,
        1.5f, 2.0f, 1.0f, 1.0f, 1.0f,
        25.0f, 420.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 3. PSY_Laser — Rolling 16th-note psytrance bassline clarity; carves 150-250 Hz mud, 140 Hz Mono-Maker
    { "PSY_Laser", {
        -0.6f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        4.0f, 3.5f, 2.0f, -1.5f,
        1.5f, 1.0f, 0.0f, 20.0f,
        140.0f, 120.0f, 85.0f, 2.5f,
        2.0f, 3.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 320.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 4. PSY_Wide — Massive 3D psychedelic width on leads, FM zaps, and reverb tails
    { "PSY_Wide", {
        -0.1f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 3.0f, 0.5f,
        2.5f, 0.0f, 0.0f, 15.0f,
        160.0f, 145.0f, 105.0f, 3.5f,
        3.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 1200.0f, 5.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 5. BUS_Drums — Snappy centered kick/snare transients (80%) with wide cymbal/room tails (115%), 85% parallel mix
    { "BUS_Drums", {
        -0.3f, 100.0f, 100.0f, 100.0f, 85.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        4.5f, 3.5f, 2.0f, -1.5f,
        2.5f, 1.0f, 0.5f, 40.0f,
        120.0f, 115.0f, 80.0f, 3.5f,
        2.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        26.0f, 380.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 6. BUS_Bass — Collapses bass bus to laser-tight mono (220 Hz) with pre-emphasized Iron 2nd-harmonic growl
    { "BUS_Bass", {
        -0.5f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 1.5f, 2.0f, 1.5f,
        0.0f, 0.0f, 2.0f, 45.0f,
        220.0f, 85.0f, 70.0f, 2.0f,
        0.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 650.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 7. BUS_Synths — Carves space for bass while wrapping airy wide synth halos around the mix
    { "BUS_Synths", {
        0.7f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 2.0f, 3.0f, 0.5f,
        3.0f, 0.0f, 0.0f, 20.0f,
        180.0f, 140.0f, 100.0f, 2.5f,
        4.0f, 3.0f, 0.0f, 1.0f, 1.0f,
        45.0f, 1400.0f, 5.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 8. HH_SP1200 — Heavy Iron Console transformer grit, rolled-off highs, knocking 100 Hz boom-bap thump
    { "HH_SP1200", {
        -0.7f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        4.0f, 2.0f, 3.0f, 1.0f,
        1.0f, 1.0f, 3.5f, 60.0f,
        110.0f, 105.0f, 90.0f, 2.0f,
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        32.0f, 750.0f, 2.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 9. SYN_Tape_80s — Warm neon sheen, thick 60 Hz bottom, smooth top-end compression
    { "SYN_Tape_80s", {
        -0.7f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 1.5f, 2.0f, 0.5f,
        2.5f, 0.0f, 1.5f, 45.0f,
        90.0f, 125.0f, 100.0f, 3.0f,
        1.5f, 2.0f, 1.0f, 1.0f, 1.0f,
        25.0f, 500.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 10. FX_Smash — Parallel Permalloy Iron destruction (85%) & wide industrial/darkpsy stereo bloom (65% mix)
    { "FX_Smash", {
        0.3f, 100.0f, 100.0f, 100.0f, 65.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        5.0f, 3.0f, 2.0f, 1.5f,
        3.0f, 1.0f, 2.0f, 85.0f,
        120.0f, 135.0f, 85.0f, 5.0f,
        2.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 800.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f
    }},

    // 11. UTL_Mono_Check — Instant zero-coloration mono sum for phase and balance verification
    { "UTL_Mono_Check", {
        0.0f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 0.0f, 1.0f, 1.0f,
        0.0f, 0.0f, 2.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,
        20.0f, 100.0f, 100.0f, 0.0f,
        0.0f, 3.0f, 0.0f, 0.0f, 0.0f,
        20.0f, 500.0f, 4.0f,
        0.0f, 1.0f, 0.0f
    }}
};

static constexpr int kNumFactoryPresets = (int)(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));

} // namespace azpresets

#endif // AZATHOTH_PRESETS_H
