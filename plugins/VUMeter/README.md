# VUMeter

**Manufacturer:** PhilippeBack  
**Kind:** Stereo Audio Effect (`VST2` for Akai MPC standalone + MPC Sample Knob FX)  
**License:** MIT (pure dependency-free C++17 against `framework/mpc_plugin.h`)

A Klanghelm VUMT-inspired, low-CPU analog VU / PPM / Phase Correlation / Dynamic Crest Factor meter and monitor utility engineered for Akai MPC standalone hardware. Designed to stack 10+ instances across tracks, submixes, and the master bus with virtually zero audio CPU overhead.

## What Works

- **IEC 60268-17 Analog VU Ballistics:** 2nd-order damped mechanical needle model (`300 ms` rise/fall, `~1.25%` overshoot) plus `VU Fast` (`150 ms`), `PPM DIN` (`5 ms / 1.5 s`), `PPM BBC` (`10 ms / 2.8 s`), and `Digital Peak` (`0 ms / 600 ms`).
- **Voltage-Linear Sifam/Modutec Scale:** Calibrated so a `1 kHz` sine wave at peak `= Ref Level` (`-18 dBFS` default, configurable `-24` to `-6 dBFS`) reads `0.00 VU`.
- **Dual Meters & Channel Matrix:** `Stereo`, `M/S` (Mid/Side), `Sum (L+R)`, and `Diff (L-R)`.
- **Monitor & Audition Utility:** Band-limiting filter (`Off`, `Sub <120 Hz`, `Mid 300 Hz–3 kHz`, `Air >3 kHz`), `Audition` toggle, `Mono` check, and `Dim -20 dB` output pad (does not alter metering).
- **Phase Correlation & Dynamic Crest Bars:** Live `-1 .. +1` stereo phase correlation meter (`4x` decimated) and `0 .. 24 dB` crest factor (`PPM - VU`) density bar.
- **4 Live Faceplate Themes:** `Cream`, `Dark`, `Amber`, and `Neon` — switched live without changing preset parameters, with all custom `FilmStrip` assets strictly `<= 4096 px` tall for 32-bit MPC OpenGL ES compatibility.
- **Zero-FLOP Pass-Through:** Bit-exact audio pass-through when `Trim == 0.0 dB`, `Audition == Off`, `Mono == Off`, and `Dim -20 == Off`.
- **7 Factory Presets:** `Init (-18 VU)`, `Modern (-14 VU)`, `Master (-12 VU)`, `Drum Bus (DIN)`, `Mid / Side Width`, `Sub Check (<120)`, and `Mono Compat`.

## Parameters

| # | Name | Range / Choices | Default | Purpose |
|---:|---|---|---|---|
| 0 | `Trim` | `-24.0 .. +24.0 dB` | `0.0 dB` | Smoothed input/output gain trim (host-nudge safe) |
| 1 | `Ref Level` | `-24 .. -6 dBFS` | `-18 dBFS` | `0 VU` reference calibration |
| 2 | `Meter Mode` | `VU`, `VU Fast`, `PPM DIN`, `PPM BBC`, `Peak` | `VU` | Needle ballistic engine |
| 3 | `Chan Mode` | `Stereo`, `M/S`, `Sum`, `Diff` | `Stereo` | Channel matrix feeding dual meters |
| 4 | `Filter` | `Off`, `Sub <120`, `Mid`, `Air >3k` | `Off` | Band-limiting analysis / monitor filter |
| 5 | `Audition` | `Off`, `On` | `Off` | Route channel matrix + filter to audio output |
| 6 | `Peak LED` | `-6.0 .. 0.0 dBFS` | `-0.5 dBFS` | Peak/Clip LED trigger threshold |
| 7 | `Peak Hold` | `Off`, `1.5s`, `3.0s`, `Inf` | `1.5s` | Peak LED latch duration |
| 8 | `Clip Rst` | `Off`, `Reset` | `Off` | Clear latched Peak/Clip LEDs |
| 9 | `Mono` | `Off`, `On` | `Off` | Sum output to mono for compatibility check |
| 10 | `Dim -20` | `Off`, `On` | `Off` | `-20 dB` monitor output dim |
| 11 | `Corr Mtr` | `Off`, `On` | `On` | Enable/disable phase correlation detector |
| 12–19 | Telemetry | Read-only | — | `Meter L/R`, `Peak L/R`, `Corr`, `Crest`, `Read L/R` (~30 Hz gated) |
| 20 | `Theme` | `Cream`, `Dark`, `Amber`, `Neon` | `Cream` | Faceplate theme switcher (excluded from factory presets) |

## MPC Sample Knob FX Mapping

- **Normal Knobs:** `Trim` (`0`), `Filter` (`4`), `Mono` (`9`)
- **SHIFT + Knobs:** `Ref dB` (`1`), `Audition` (`5`), `Dim -20` (`10`)

## CPU & Hardware Notes

- Block-rate ballistic ODE + `4x` decimated correlation + zero inner-loop transcendentals keep audio CPU near `< 0.03%` per instance, allowing 10+ simultaneous instances on 32-bit ARMv7 MPC hardware.
- True-peak (`4x` oversampled inter-sample peak) detection is intentionally omitted to preserve zero-latency, ultra-low-CPU stacking.
- Regenerating skins/PNGs: `python plugins/VUMeter/tools/gen_vumeter_skin.py`.
