# MPC Vocoder Architectures

> Source: https://share.gemini.google/CrXjZvOKk0We

## User

I want to do a vocoder for the MPC.
Obviously wont work as an instrument per se w audio routing. Nor as an effect given platform limitations.
Still want to do something.
I have ideas how but you go first and then we compare notes.

## Gemini

Working within standalone MPC SDK constraints—no audio input on instrument slots, no MIDI or sidechain bus on effect slots—leaves four viable architectures.

### 1. The L/R Dual-Mono Split (FX Slot)

The cleanest way to get a true, polyphonic, MIDI-played vocoder without fighting the host.

- **Routing:** Pan your modulator (voice, drum break, perc loop) hard **Left**. Pan your carrier (any MPC synth, Jura, Hype, sample) hard **Right**. Route both tracks to a single Submix.
- **DSP:** Drop the vocoder plugin on the Submix insert. The plugin reads `L` into the analysis filter bank (envelope followers) and `R` into the synthesis filter bank. Output is summed mono or widened stereo (e.g., panning alternating odd/even bands slightly L/R).
- **Tradeoff:** You lose stereo width on the source signals before vocoding, and setup takes two tracks + a submix. In return, you get zero-compromise polyphonic carrier control.

### 2. Self-Contained FX with Internal Carrier (FX Slot)

Drop it directly on a vocal or drum track. The plugin generates its own rich carrier (saw/pulse/noise + sub) internally. Since you don't have MIDI, you drive pitch one of two ways:

- **Q-Link Pitch/Chord Automation:** Expose `Root Note`, `Chord Type` (unison, 5th, min, maj, 7th, oct), and `Detune` as automatable parameters. You "play" the carrier by recording Q-Link automation lanes in the MPC sequencer.
- **Pitch-Tracked Carrier:** Run a lightweight monophonic pitch detector (autocorrelation or YIN) on the incoming modulator, quantize the detected pitch to a selectable scale/key, and lock the internal carrier oscillator to it. Good for vocals; useless for unpitched drums unless you fall back to a fixed drone.

### 3. The Baked/Sampled Modulator (Instrument Slot)

Flip the problem: put the plugin in an Instrument slot so you get full polyphonic MIDI from the pads and sequencer, and fake the modulator internally.

- **WAV Modulator:** Load a short mono WAV (spoken word, vocal chop, beatbox loop) from the MPC drive into RAM inside the plugin. Trigger it on Note-On or lock its playback to host BPM/PPQ, run it through the analysis bank, and let the incoming MIDI play the internal carrier.
- **Pre-Computed Envelope Tables:** Skip the analysis filter bank entirely to save CPU. Pre-analyze a library of vocal phrases or rhythmic patterns offline into compact envelope-follower curves (e.g., 16 bands at 100 Hz control rate = tiny memory footprint) and scrub/loop those curves in real time against a MIDI-driven carrier.

### 4. Formant / Spectral Freeze Hybrid (FX Slot)

If the goal is vocoder texture rather than intelligible speech:

- Capture a 1-frame spectral snapshot (the 16–24 band envelope amplitudes) from the incoming audio via a `Freeze` toggle, or morph between hardcoded vowel/formant tables (A-E-I-O-U) clocked to host tempo.
- Use that static or LFO-morphed spectral imprint to filter an internal drone or the incoming signal itself.

**My pick for standalone MPC:** **#1 (L/R Split)** with a toggleable **#2 (Internal Carrier)** mode built into the same FX plugin. One DSP filter bank, one binary, covers both quick single-track robot vocals/drums and full polyphonic Submix vocoding.

---

## User

Smart. Vocoder mono + StereoWidth fine

## Gemini

That locks down the cleanest architecture for standalone MPC: zero host-routing hacks beyond a standard Submix, minimal CPU, and full mono compatibility.

Here is the leanest DSP layout for a native C++ implementation on the MPC's ARM CPU:

### 1. Input Matrix (1 Switch)

- **L → R (Default):** Modulator = `L`, Carrier = `R`.
- **R → L:** Swaps inputs inside the plugin so you never have to re-pan tracks if you set the submix backwards.
- **Internal:** Modulator = `(L + R) * 0.5`, Carrier = internal supersaw/pulse + sub oscillator (pitch/chord via Q-Link automation).

### 2. 16-Band Filter Bank (4th-Order Cascaded Bandpass)

- **Topology:** Two cascaded 2nd-order SVF or biquad bandpass filters per band (24 dB/oct slopes for clean band separation).

  - Analysis bank (Modulator): 16 bands × 2 biquads = 32 biquads.
  - Synthesis bank (Carrier): 16 bands × 2 biquads = 32 biquads.
  - 64 scalar floats per sample (or 4-wide NEON) sits well under 3% CPU on standalone MPC hardware.
- **Spacing:** Logarithmic from ~100 Hz to ~7.5 kHz, with Band 1 as a low-pass and Band 16 as a high-pass/shelf.
- **Crossover Phase:** At the crossover between two adjacent 4th-order bandpass filters, the phase difference is 180°. Alternating the output polarity of the synthesis bands (`+1, -1, +1, -1`) makes adjacent crossovers sum constructively instead of notching out.
- **Formant Shift:** Scale the synthesis bank center frequencies (`0.5×` to `2.0×`) independently of the analysis bank. Same filter loop, zero extra CPU.

### 3. Envelope Followers & Intelligibility

- **Per-Band Follower:** Full-wave rectifier (`fabsf`) into a 1-pole asymmetric smoother (`Attack` / `Release`).
- **Freeze Toggle:** Stops updating the 16 envelope states, locking the current vocal/drum spectrum onto the carrier.
- **Sibilance / Unvoiced Bypass:** High-pass the modulator above ~6.5 kHz, extract its envelope, and use it to gate either a tiny burst of internal white noise or a direct dry bleed of the high-passed modulator. Without this, consonants (`s`, `t`, `k`, `ch`) vanish and speech turns to mush.

### 4. Odd/Even Stereo Width

- Pan alternating synthesis bands left and right using precomputed gain pairs controlled by a single `Width` knob (`0.0` = dead mono, `1.0` = hard alternating L/R).
- Keep the bottom 2–3 bands (< ~250 Hz) anchored to center regardless of `Width` so the low end stays tight.
- Because the alternating polarity scheme is preserved, collapsing the output back to mono stays flat with zero comb filtering.

### 5. Output Stage

- Band-sum makeup gain + soft clipper (`tanh` or cubic) to tame resonant peaks when a transient drum hit slams a harmonic-rich carrier.
- Dry/Wet blend (Dry = Modulator or Bypass).

---

## User

What is the math for this vocoder?

## Gemini

### 1. Band Frequencies & Constant-$Q$

For $N = 16$ logarithmically spaced bands between $f_{\min}$ (e.g., $100\text{ Hz}$) and $f_{\max}$ (e.g., $7500\text{ Hz}$), the geometric step ratio $r$ and analysis center frequencies $f_k$ ($k = 0, 1, \dots, N-1$) are:

$$
r = \left(\frac{f_{\max}}{f_{\min}}\right)^{\frac{1}{N-1}}, \qquad f_k = f_{\min} \cdot r^k
$$

To keep adjacent bands crossing at roughly $-3\text{ dB}$, the base $Q$ factor is set by the reciprocal of the fractional bandwidth (scaled by an optional user `Bandwidth` multiplier $\gamma$):

$$
Q = \frac{1}{\gamma \left(\sqrt{r} - \frac{1}{\sqrt{r}}\right)}
$$

For the synthesis bank, apply the `Formant Shift` multiplier $\sigma \in [0.5, 2.0]$ clamped safely below Nyquist:

$$
f_{k,\text{syn}} = \text{clamp}(\sigma \cdot f_k,\; 20,\; 0.45 f_s)
$$

### 2. 4th-Order Bandpass Filter (Cascaded TPT SVF)

Use a Topology-Preserving Transform (Cytomic) State Variable Filter rather than a Direct Form biquad—it stays unconditionally stable when `Formant Shift` is automated rapidly on a Q-Link.

For a single 2nd-order stage at frequency $f_c$, damping $d = 1/Q$, and sample rate $f_s$:

$$
g = \tan\left(\frac{\pi f_c}{f_s}\right), \qquad a_1 = \frac{1}{1 + g(g + d)}, \qquad a_2 = g a_1, \qquad a_3 = g a_2
$$

Per sample $v_0 = x[n]$, using two state variables $s_1, s_2$:

$$
v_3 = v_0 - s_2
$$

$$
v_1 = a_1 s_1 + a_2 v_3
$$

$$
v_2 = s_2 + a_2 s_1 + a_3 v_3
$$

$$
s_1 \leftarrow 2v_1 - s_1, \qquad s_2 \leftarrow 2v_2 - s_2
$$

The normalized outputs ($0\text{ dB}$ peak gain) are:

- **Bandpass** ($1 \le k \le N-2$): $y_{\text{BP}} = d \cdot v_1$
- **Lowpass** ($k = 0$): $y_{\text{LP}} = v_2$
- **Highpass** ($k = N-1$): $y_{\text{HP}} = v_0 - d v_1 - v_2$

Cascade two identical stages in series to form each 4th-order ($24\text{ dB/oct}$) band:

$$
y_k[n] = \text{SVF}_2\big(\text{SVF}_1(x[n])\big)
$$

Run one bank on the modulator ($y_{k,\text{mod}}$) and one on the carrier ($y_{k,\text{car}}$).

### 3. Asymmetric Envelope Follower

For each analysis band $k$, full-wave rectify the output:

$$
m_k[n] = \big\vert{}y_{k,\text{mod}}[n]\big\vert{}
$$

Compute one-pole smoothing coefficients from attack and release times $\tau_a, \tau_r$ (in seconds):

$$
\alpha_a = 1 - e^{-\frac{1}{\tau_a f_s}}, \qquad \alpha_r = 1 - e^{-\frac{1}{\tau_r f_s}}
$$

Update the envelope $e_k[n]$ (skip this update when `Freeze` is active):

$$
e_k[n] = \begin{cases} e_k[n-1] + \alpha_a \big(m_k[n] - e_k[n-1]\big) & \text{if } m_k[n] > e_k[n-1] \\ e_k[n-1] + \alpha_r \big(m_k[n] - e_k[n-1]\big) & \text{otherwise} \end{cases}
$$

### 4. Sibilance / Unvoiced Bypass

High-pass the raw modulator above $f_{\text{sib}} \approx 6500\text{ Hz}$ to get $x_{\text{hp}}[n]$. Either bleed it directly or gate internal white noise $\eta[n] \in [-1, 1]$ with its fast envelope $e_{\text{sib}}[n]$:

$$
u[n] = \beta \cdot e_{\text{sib}}[n] \cdot \eta[n] \qquad \text{or} \qquad u[n] = \beta \cdot x_{\text{hp}}[n]
$$

where $\beta$ is the `Sibilance` amount.

### 5. Synthesis, Polarity Alternation & Stereo Width

Multiply each synthesis band by its analysis envelope and alternate polarity by $(-1)^k$ so adjacent 4th-order crossovers ($180^\circ$ out of phase) sum constructively:

$$
z_k[n] = (-1)^k \cdot e_k[n] \cdot y_{k,\text{car}}[n]
$$

For `Stereo Width` $W \in [0, 1]$, define per-band pan $p_k$ (anchoring the bottom 3 bands to mono):

$$
p_k = \begin{cases} 0 & \text{if } k < 3 \\ (-1)^k W & \text{if } k \ge 3 \end{cases}
$$

Using linear pan gains $g_{k,L} = \frac{1 + p_k}{2}$ and $g_{k,R} = \frac{1 - p_k}{2}$ guarantees $g_{k,L} + g_{k,R} = 1$, keeping the mono collapse ($L + R$) mathematically flat at any width:

$$
y_L[n] = G \left( \sum_{k=0}^{N-1} g_{k,L} z_k[n] + \frac{1}{2} u[n] \right)
$$

$$
y_R[n] = G \left( \sum_{k=0}^{N-1} g_{k,R} z_k[n] + \frac{1}{2} u[n] \right)
$$

where $G$ is the makeup gain (typically $\approx 2.0\text{ to }4.0$ to compensate for rectification loss and band-sum scaling).

### 6. Output Soft Clipper & Mix

To catch transient peaks without calling `std::tanh` per sample, use a Padé rational approximation clamped at $\vert{}x\vert{} = 3$:

$$
\text{sat}(x) = \begin{cases} \text{sgn}(x) & \text{if } \vert{}x\vert{} \ge 3 \\ \dfrac{x(27 + x^2)}{27 + 9x^2} & \text{if } \vert{}x\vert{} < 3 \end{cases}
$$

Final stereo output with `Mix` $m \in [0, 1]$:

$$
y_{\text{out}, L/R}[n] = (1 - m)\, x_{\text{dry}, L/R}[n] + m \cdot \text{sat}\big(y_{L/R}[n]\big)
$$

---

## User

Looks good.

## Gemini

Solid foundation. Ready to translate into C++ whenever you want to build it.

---

## User

Do you know about breaktweaker?

## Gemini

Yes—iZotope’s (now discontinued) drum-sculpting and beat-slicing instrument designed with BT.

Its real claim to fame isn't the standard 6-track drum machine shell, but the **MicroEdit Engine**:

- **Sub-step Slicing:** Takes any single step in the sequencer and subdivides it into anywhere from 2 to thousands of slices—crossing the boundary from rhythmic ratchets/stutters straight into audio-rate granular buzzes and pitched metallic tones.
- **Slope & Tension:** Warps the timing of those micro-slices across the step so they accelerate or decelerate (bouncing-ball / logarithmic curves) instead of staying linearly spaced.
- **Per-Slice Effects:** Applies pitch ramps, reverse, gate/fade, or filter sweeps across the micro-slice burst.
- **Polyrhythmic Sequencer:** 6 independent tracks, each with its own step count and playback speed, making polymeters trivial.
- **3-Layer Generator:** Each track stacks up to 3 layers (samples or wavetable/morphing synth oscillators) routed through per-layer distortion and filtering.

The rest of the plugin was fairly heavy and clunky for its era, which is why most people only ever cared about the MicroEdit engine.
