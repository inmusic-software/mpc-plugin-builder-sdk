// AzathothPresets.h — 18 Curated & Closed-Loop RMS-Calibrated Mastering/Bus Presets
// for PhilippeBack Azathoth v1.1.0
//
// SPDX-License-Identifier: MIT
//
// All presets anchor Bank 0 Macros (WEIGHT, SPACE, IRON) at 100.0% (neutral unity)
// so presets load transparently and respond symmetrically to macro performance turns.
// Parameter order matches ParamIndex (0..36) in Azathoth.cpp.

#ifndef AZATHOTH_PRESETS_H
#define AZATHOTH_PRESETS_H

namespace azpresets {

struct PresetDef
{
    const char* name;
    float values[37];
};

// Choice index reference:
//   Voicing   : 0=Mastering, 1=Iron, 2=Club/Psy
//   AutoGain  : 0=Off, 1=Auto, 2=Lock
//   Audition  : 0=Stereo, 1=Mono, 2=Mid, 3=Side, 4=Delta
//   LowFreq   : 0=20Hz, 1=30Hz, 2=60Hz, 3=100Hz
//   HighQ     : 0=Broad, 1=Medium, 2=Tight
//   AirFreq   : 0=5k, 1=8k, 2=10k, 3=12k, 4=16k
//   HighFreq  : 0=3k, 1=4k, 2=5k, 3=8k, 4=10k, 5=12k, 6=16k
//   PhaseInv  : 0=Off, 1=Inv L, 2=Inv R, 3=Inv L+R
//
// Column map (indices 0..36):
//  [0] OutputTrim  [1] WEIGHT     [2] SPACE      [3] IRON       [4] Mix
//  [5] Voicing     [6] AutoGain   [7] MatchOut   [8] Audition
//  [9] LowBoost   [10] LowAtten  [11] LowFreq   [12] MidSculpt
// [13] HighBoost  [14] HighQ     [15] HighAtten [16] IronDrive
// [17] MonoMaker  [18] SustWidth [19] TransWid  [20] SideGlue
// [21] DynamicAir [22] AirFreq   [23] SafeClip  [24] EqpActive  [25] EnhActive
// [26] SubHpf     [27] MidFreq   [28] HighFreq
// [29] AGMeter    [30] CorrMeter [31] GlueGR
// [32] PunchGlue  [33] HighLpf   [34] Balance   [35] PhaseInv   [36] ClipMeter

static constexpr float kAgIdle = 5.0f / 24.0f; // AUTO frozen @ 0 VU

static const PresetDef kFactoryPresets[] = {
    // 0. MST_Open — Program 0 (MPC Sample default!): transparent mastering sheen (10 kHz High + 16 kHz Air), gentle bus & tail bloom
    { "MST_Open", {
        -0.3f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        1.5f, 0.5f, 2.0f, 0.0f,
        2.0f, 0.0f, 0.0f, 10.0f,
        80.0f, 115.0f, 100.0f, 1.5f,
        2.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        20.0f, 500.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        0.8f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 1. INIT_Flat — 100% neutral zero-coloration mastering template (SafeClip Off -> true Delta null at all input levels)
    { "INIT_Flat", {
        0.0f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 2.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,
        20.0f, 100.0f, 100.0f, 0.0f,
        0.0f, 3.0f, 0.0f, 1.0f, 1.0f,
        20.0f, 500.0f, 4.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 2. MST_Iron — Heavy analog console cohesion with tight Pultec 60 Hz low-end trick, Permalloy drive & VCA Punch Glue
    { "MST_Iron", {
        -0.1f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        2.5f, 1.5f, 2.0f, -0.5f,
        1.5f, 1.0f, 0.5f, 35.0f,
        100.0f, 110.0f, 95.0f, 2.5f,
        1.5f, 2.0f, 1.0f, 1.0f, 1.0f,
        25.0f, 420.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        1.8f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 3. PSY_Laser — Rolling 16th-note psytrance bassline clarity; carves 150-250 Hz mud, 140 Hz Mono-Maker, tight Punch Glue
    { "PSY_Laser", {
        -0.2f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        4.0f, 3.5f, 2.0f, -1.5f,
        1.5f, 1.0f, 0.0f, 20.0f,
        140.0f, 120.0f, 85.0f, 2.5f,
        2.0f, 3.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 320.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        2.2f, 20000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 4. PSY_Wide — Massive 3D psychedelic width on leads, FM zaps, and reverb tails
    { "PSY_Wide", {
        0.0f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 3.0f, 0.5f,
        2.5f, 0.0f, 0.0f, 15.0f,
        160.0f, 145.0f, 105.0f, 3.5f,
        3.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 1200.0f, 5.0f,
        kAgIdle, 0.0f, 0.0f,
        1.0f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 5. BUS_Drums — Snappy centered kick/snare transients (80%), SSL-style Punch Glue (2.8 dB), 85% parallel mix
    { "BUS_Drums", {
        0.1f, 100.0f, 100.0f, 100.0f, 85.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        4.5f, 3.5f, 2.0f, -1.5f,
        2.5f, 1.0f, 0.5f, 40.0f,
        120.0f, 115.0f, 80.0f, 3.5f,
        2.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        26.0f, 380.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        2.8f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 6. BUS_Bass — Collapses bass bus to laser-tight mono (220 Hz) with pre-emphasized Iron 2nd-harmonic growl & Punch Glue
    { "BUS_Bass", {
        -0.3f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 1.5f, 2.0f, 1.5f,
        0.0f, 0.0f, 2.0f, 45.0f,
        220.0f, 85.0f, 70.0f, 2.0f,
        0.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 650.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        2.0f, 18000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 7. BUS_Synths — Carves space for bass while wrapping airy wide synth halos (8 kHz High + 16 kHz Air) around the mix
    { "BUS_Synths", {
        1.0f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 2.0f, 3.0f, 0.5f,
        3.0f, 0.0f, 0.0f, 20.0f,
        180.0f, 140.0f, 100.0f, 2.5f,
        4.0f, 4.0f, 0.0f, 1.0f, 1.0f,
        45.0f, 1400.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        1.0f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 8. HH_SP1200 — Heavy Iron Console grit, 15.5 kHz anti-aliasing LPF, 2.5 dB bus punch, knocking 100 Hz boom-bap thump
    { "HH_SP1200", {
        -0.3f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        4.0f, 2.0f, 3.0f, 1.0f,
        1.0f, 1.0f, 3.5f, 60.0f,
        110.0f, 105.0f, 90.0f, 2.0f,
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        32.0f, 750.0f, 2.0f,
        kAgIdle, 0.0f, 0.0f,
        2.5f, 15500.0f, 0.0f, 0.0f, 0.0f
    }},

    // 9. SYN_Tape_80s — Warm neon sheen, thick 60 Hz bottom, 18.5 kHz tape rolloff & smooth bus cohesion
    { "SYN_Tape_80s", {
        -0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 1.5f, 2.0f, 0.5f,
        2.5f, 0.0f, 1.5f, 45.0f,
        90.0f, 125.0f, 100.0f, 3.0f,
        1.5f, 2.0f, 1.0f, 1.0f, 1.0f,
        25.0f, 500.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        1.5f, 18500.0f, 0.0f, 0.0f, 0.0f
    }},

    // 10. FX_Smash — Parallel Permalloy Iron destruction (85%), heavy 3.5 dB Punch Glue & wide bloom (65% mix)
    { "FX_Smash", {
        0.6f, 100.0f, 100.0f, 100.0f, 65.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        5.0f, 3.0f, 2.0f, 1.5f,
        3.0f, 1.0f, 2.0f, 85.0f,
        120.0f, 135.0f, 85.0f, 5.0f,
        2.0f, 2.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 800.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        3.5f, 19000.0f, 0.0f, 0.0f, 0.0f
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
        0.0f, 1.0f, 0.0f,
        0.0f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 12. MST_Club_PA — Big-system club/techno translation: 28 Hz sub-rumble control, 30 Hz Pultec lift, 85% focused transients, 3.5 dB Side Glue + 2.2 dB Punch Glue
    { "MST_Club_PA", {
        0.9f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.0f, 2.0f, 1.0f, -1.0f,
        1.5f, 1.0f, 0.0f, 25.0f,
        135.0f, 120.0f, 85.0f, 3.5f,
        2.0f, 4.0f, 1.0f, 1.0f, 1.0f,
        28.0f, 380.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        2.2f, 19500.0f, 0.0f, 0.0f, 0.0f
    }},

    // 13. PSY_Dark_Forest — Dense darkpsy/forest weight: heavy 50% Permalloy saturation, 280 Hz body, rolled-off 8 kHz harshness & 18 kHz LPF
    { "PSY_Dark_Forest", {
        -0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        3.5f, 2.0f, 2.0f, 1.0f,
        0.5f, 1.0f, 2.5f, 50.0f,
        125.0f, 130.0f, 90.0f, 3.0f,
        1.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        26.0f, 280.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        2.0f, 18000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 14. HH_808_Translate — Deep 30 Hz sub-bass authority with pre-emphasized 42% Iron 2nd/3rd harmonics for small-speaker translation
    { "HH_808_Translate", {
        0.4f, 100.0f, 100.0f, 100.0f, 100.0f,
        2.0f, 1.0f, 1.0f, 0.0f,
        3.5f, 1.5f, 1.0f, -0.5f,
        2.0f, 0.0f, 0.0f, 42.0f,
        130.0f, 118.0f, 92.0f, 2.5f,
        2.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        30.0f, 450.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        2.0f, 20000.0f, 0.0f, 0.0f, 0.0f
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
        kAgIdle, 0.0f, 0.0f,
        0.0f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 16. BUS_Inst_Pocket — Carves a 2.4 kHz center pocket and widens margins (135%) so lead synths, vocals, or vocoders sit on top
    { "BUS_Inst_Pocket", {
        1.1f, 100.0f, 100.0f, 100.0f, 100.0f,
        0.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 1.5f, 3.0f, -2.0f,
        1.5f, 0.0f, 0.0f, 15.0f,
        160.0f, 135.0f, 95.0f, 2.5f,
        2.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        35.0f, 2400.0f, 4.0f,
        kAgIdle, 0.0f, 0.0f,
        1.2f, 22000.0f, 0.0f, 0.0f, 0.0f
    }},

    // 17. UTL_DeHarsh_Fix — Corrective tamer for brittle digital mixes: notches 3.2 kHz, shelves 8 kHz, 16.5 kHz LPF, rounds edges via Iron + Clipper
    { "UTL_DeHarsh_Fix", {
        0.2f, 100.0f, 100.0f, 100.0f, 100.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 0.5f, 2.0f, -2.0f,
        0.0f, 1.0f, 3.0f, 35.0f,
        100.0f, 95.0f, 90.0f, 3.0f,
        0.5f, 4.0f, 1.0f, 1.0f, 1.0f,
        24.0f, 3200.0f, 3.0f,
        kAgIdle, 0.0f, 0.0f,
        1.0f, 16500.0f, 0.0f, 0.0f, 0.0f
    }}
};

static constexpr int kNumFactoryPresets = (int)(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));

} // namespace azpresets

#endif // AZATHOTH_PRESETS_H
