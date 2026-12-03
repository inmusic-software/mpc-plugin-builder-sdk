# Vocoder (PhilippeBack)

Dual-mode **16-band 4th-order Cytomic TPT SVF Channel Vocoder** built for Akai MPC standalone hardware (MPC OS 3.10.1+) and **MPC Sample** Knob FX (Firmware 1.4.0+).

See [`doc/SPEC.md`](doc/SPEC.md) for the full formal DSP, ABI, and verification specification (`SPEC-VOC-001`).

## How to Use

### 1. Polyphonic External Carrier (`L->R` or `R->L` Submix Split)
Because MPC effect slots do not have MIDI or a dedicated sidechain bus, Vocoder uses a clean dual-mono submix split:
1. Pan your **Modulator** track (vocals, drums, percussion) hard **Left**.
2. Pan your **Carrier** track (any MPC synth—Jura, Hype, Fabric, or sample) hard **Right**.
3. Route both tracks to a **Submix** and insert **Vocoder** on that Submix.
4. Set `Mode` to `L->R` (or `R->L` if you panned them the other way).
5. Use `Width` to spread alternating odd/even bands into stereo while keeping the bottom 3 bands (`< 250 Hz`) anchored mono (mathematically flat mono collapse).

### 2. Single-Track Internal Carrier (`Internal` Mode)
Drop **Vocoder** directly on any vocal, drum, or sample track, switch `Mode` to `Internal`, and play/automate `Root`, `Chord`, `Fine`, and `Detune` from Q-Links or sequencer automation lanes.

## Parameters (20 total, 5 Q-Link column groups)

- **Page 1 — `VOCODER`**
  - **Col 1 (Output & Route):** `Makeup` (`0..+18 dB`), `Mix` (`0..100 %`), `Volume` (`-60..+6 dB`), `Mode` (`L->R`, `R->L`, `Internal`)
  - **Col 2 (Filter Bank):** `Formant` (`-12..+12 st`), `Band W` (`0.25..2.50x`), `Width` (`0..100 %`), `Freeze` (`Off`/`On`)
  - **Col 3 (Envelope & Air):** `Attack` (`0.5..100 ms`), `Release` (`5..1000 ms`), `Sibilance` (`0..100 %`), `Sib Mode` (`Noise`, `Dry HP`)
- **Page 2 — `CARRIER`**
  - **Col 1 (Pitch & Chord):** `Root` (`C1..C6`), `Chord` (`Unison`, `Octave`, `5th`, `Minor`, `Major`, `Min7`, `Maj7`, `Sus4`), `Fine` (`-50..+50 ct`), `Detune` (`0..100 %`)
  - **Col 2 (Oscillator Tone):** `Wave` (`Saw`, `Pulse`, `Saw+Pls`, `Super`), `Pulse W` (`10..90 %`), `Sub` (`0..100 %`), `Noise` (`0..100 %`)

## MPC Sample (Knob FX) Mapping

- **Normal Knobs:** `Formant` | `Root` | `Mix`
- **SHIFT Knobs:** `Chord` | `Release` | `Mode`

On MPC Sample, hold **SHIFT** and turn **Knob 3 (`Mode`)** to `Internal` for instant single-track vocoding.

## Known Platform Notes

- **CPU:** 16-band SoA 4th-order TPT SVF bank (`< 2 KB` L1d working set) with 16-sample control-rate sub-blocks. Well under 3–5% of one ARM core on standalone MPC.
- **Same-track multi-instance `.xpl` loading (MPC OS 3.10.1):** Built-in programs are isolated per instance, while loading a `.xpl` file from disk on a track with two Vocoder instances applies to both. Use built-in presets or place the second instance on a separate Submix.
- **Not implemented (by design):** MIDI input (unavailable on MPC effect slots), pitch-tracked carrier, baked WAV modulator.

## Licence

MIT. Built entirely on the MIT-licensed MPC Plugin SDK (`framework/mpc_plugin.h` and `framework/dsp/`).
