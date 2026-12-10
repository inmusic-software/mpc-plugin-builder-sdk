A few real DSP and code issues remain:

1. Allpass Zipper Artifacts During Tongue-Slap Pitch Sweeps
In process(), when slapPitchEnv_ > 0.015f, ctrlMask drops to 3 (updating every 4 samples) while pitchSnapSt = slapPitchEnv_ * 11.0f sweeps up to +11 semitones over 24 ms.

Problem: boreDelay_.readAllpass(boreHalfPeriodSamples_) uses a 1st-order allpass interpolator. Stepping its fractional delay time every 4 samples across an 11-semitone sweep inside a feedback loop can cause allpass state transients (subtle clicks/chirps) on high-Tongue Snap presets (PLUK: Tongue Slap, FX: Laser Didgeridoo).

Fix: Either update boreHalfPeriodSamples_ per-sample while slapPitchEnv_ > 0.015f, or use linear interpolation (readLinear) when slapPitchEnv_ is active and crossfade/settle back to readAllpass once the 24 ms transient decays.

2. subOsc_ Is Not Phase-Locked to subSplit
The header comment describes -1 Oct Sub Weight as phase-locked, but subOsc_ is a free-running WavetableSine only reset on freshAttack.

Problem: boreDucked passes through boreDelay_ (half-period inverted), boreDcBlocker_, and subLp_, introducing frequency-dependent phase shift. On legato glides, pitch bend, or Wood Drift, subOsc_ will drift relative to subSplit, causing slow low-end level beating when subWeight > 0.25.

Fix: If true phase-lock is wanted, derive the sub-octave from a zero-crossing flip-flop / sub-harmonic divider on subSplit (low-passed at ~120 Hz), or accept it as an independent sub-oscillator and high-pass subSplit slightly higher (or duck subSplit as subWeight rises) so they don't fight in the same octave.

3. SafetyLimiter Release vs. Lookahead Alignment
In SafetyLimiter::processFrame():

env_ tracks the current (un-delayed) input peak with an 80 ms release, and smoothedGR_ slews toward targetGR at 0.25f per sample (~0.54 ms to settle), while dL/dR are delayed by 2 ms.

Problem: Because smoothedGR_ attacks in ~0.54 ms against a 2 ms lookahead, gain reduction clamps down ~1.5 ms before a sharp transient arrives, which can audibly pre-duck percussive PLUK: attacks.

Fix: Match the smoothedGR_ attack coefficient to the 2 ms lookahead window (e.g., atkCoef = 1.0f - std::exp(-1.0f / (sr * 0.0007f)) or a sliding max-peak window over the lookahead buffer) so gain reduction reaches full depth right as the peak exits the delay line.

4. Minor Code Cleanups
Redundant branch in handleMidi():

C++
} else if (ev.isAftertouch()) {
    controllers_.handle(ev);
} else {
    controllers_.handle(ev);
}
Both branches are identical; collapse into a single else.

Dead method: VocalTractFormants::setDrive() is defined but never called (replaced by the pre-formant fastTanh stage).

Per-sample division in postComp: 1.0f / ((1.0f + 1.05f * edgeBlend * edgeBlend) * (0.88f + 0.36f * lipDrive01)) runs every sample. On MPC's ARM Cortex-A CPU it is cheap enough for a mono synth, though hoisting it into the 16-sample control block (or smoothing lipDrive01 at control rate when not automating) saves cycles if you stack multiple instances.