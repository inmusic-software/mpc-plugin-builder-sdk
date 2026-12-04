# SOUNDWAVE BASS STYLE

A monophonic analogue-style bass instrument for Akai MPC standalone hardware, by **SOUNDWAVE**.

## Sound

- Saw, square, triangle or sine main oscillator
- Independently mixed sub oscillator
- Resonant LP/BP/HP/notch filter
- Filter envelope amount and key tracking
- Portamento/glide
- Amp envelope, velocity response, accent and punch
- Saturation and master volume

## Presets

Init, Deep Sub, Acid Bass, Club Saw, Rubber Bass, Mono Pluck and Rounded.

## Build

```
python tools/build.py "plugins/SOUNDWAVE BASS STYLE"
python tools/package.py "plugins/SOUNDWAVE BASS STYLE"
```

## Project layout

- `plugin.json` - manifest and permanent VST identity
- `src/SoundwaveBassStyle.cpp` - MIDI, DSP and parameters
- `ui.json` - MPC touch layout
- `build/` - native and ARM deployable output
- `dist/` - packaged zip
