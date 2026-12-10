Aftertouch not having much effect vs original version, which isnunfortunate for pad play

In v1.2, controllers_.aftertouch() is only wired to two places, and both are effectively muted by the new signal flow:

It pushes morphPos into the darkest vowels (O/U) or the 1.0 clamp.
In the control block, baseVowel + phraseThrow + slapWhip already sits around 0.5–0.9 on active phrases. Adding + 0.40f * controllers_.aftertouch() either pins morphPos at 1.0 or drags it past I (0.50, F2 = 2290 Hz) into O/U (0.75–1.0, F2 = 840–870 Hz), which makes the sound darker instead of opening it up when you press harder.

It barely moves driveGain and misses focus completely.
breathAmt only gets + 0.35f * at, which adds at most 0.35 * 0.60 = +0.21 to driveGain (buried under 2.65 * lipDrive01). Meanwhile focus uses baseBreath instead of breathAmt, so pad pressure does not sharpen formant Q at all.

Zero routing to physical pressure targets.
On a real didgeridoo, blowing harder pushes lip saturation, formant resonance, cheek-wobble intensity, and overblow toot. None of those read aftertouch().

Drop-in DSP Fix for Pad Expressiveness
Cache const float at = controllers_.aftertouch(); at the top of the sample loop, then route it to the four parameters you actually feel under an MPC pad:

C++
const float at = controllers_.aftertouch();
const float effWobbleDepth = mpc::clamp(wobbleDepth01 + 0.30f * at, 0.0f, 1.0f);
const float effLipDrive    = mpc::clamp(lipDrive01 + 0.45f * at, 0.0f, 1.0f);
Formant Focus & Vowel (inside the (s & ctrlMask) == 0 block):
Keep the vowel shift smaller so it doesn't collapse into U, and let aftertouch drive resonance (focus) hard:

C++
const float exprBoost = 0.35f * controllers_.modWheel() + 0.22f * at;
const float phraseThrow = effWobbleDepth * (0.68f * wobbleEnv * (0.35f + 0.65f * stepVow) + 0.18f * bodyEnv_);
// ...
const float focus = mpc::clamp(0.15f + 0.78f * vowelPeak01 + 0.12f * baseBreath + 0.28f * at, 0.0f, 1.0f);
Lip Drive & Breath (Stage 1):
Use effLipDrive instead of lipDrive01 for softBlend, edgeBlend, driveGain, tanhCore, buzzRaw, preFormDrive, and postComp, and bump breath rasp slightly:

C++
const float breathAmt = mpc::clamp(baseBreath + 0.45f * at, 0.0f, 1.0f);
Overblow Toot Swell (Stage 3):
Let leaning into the pad swell the overblow harmonic even on sustained notes (scaling with baseToot so dry sub presets don't suddenly scream unless you want them to):

C++
const float tootAt = at * (0.25f + 0.75f * baseToot) * 0.65f;
const float tootAmt = mpc::clamp(baseToot * 0.45f + tootTransient_ * velScale * (0.25f + 0.85f * baseToot) + tootAt, 0.0f, 1.0f);
Presence Swell (Stage 4):
A subtle gain lift (+2.5 dB max) makes pad pressure feel immediately physical:

C++
const float gainScale = 0.86f * amp * ampVel * (1.0f + 0.33f * at) * outGain;
One MPC-Specific Sanity Check
In handleMidi(), Didje.cpp forwards events to controllers_.handle(ev). Verify in dsp/midi_cc.h that MidiControllers::handle() accepts Polyphonic Aftertouch (0xA0) (filtered to currentNote_) in addition to Channel Pressure (0xD0). MPC pads default to Poly Aftertouch in several modes; if MidiControllers only parses 0xD0, pad pressure will read 0.0f unless channel pressure is forced in MPC's pad/MIDI settings.

I guess you can find about that easy

MPC standalone pads natively output Polyphonic Aftertouch (0xA0) unless switched to Mono/Channel Pressure (0xD0) in the MPC hardware/MIDI preferences.   
Gear4music

Because Didje is a mono instrument, you can cover both sides immediately:

In Didje.cpp (handleMidi)
Check dsp/midi_cc.h for what ev.isAftertouch() and MidiControllers::handle() actually match:

If MidiControllers::handle() only parses status 0xD0 (Channel Pressure), add a branch for 0xA0 (Polyphonic Key Pressure) filtered to currentNote_:

C++
const uint8_t status = ev.status & 0xF0;
if (status == 0xA0 && ev.data1 == currentNote_) {
    polyAftertouchSmoother_.setTarget(ev.data2 / 127.0f);
}
Then combine both in the sample loop:

C++
const float at = std::max(controllers_.aftertouch(), polyAftertouchSmoother_.process());
Also reset polyAftertouchSmoother_.setTarget(0.0f) on NoteOff when heldCount_ == 0 so a released pad never leaves pressure latched.

On the MPC (quick hardware check)

Open Menu > Preferences > Hardware (or MIDI / Sync depending on the OS 3.x build) and check whether Pad Aftertouch is set to Poly or Mono (Channel Pressure). Switching it to Mono temporarily is a 5-second test: if Didje suddenly responds strongly to pad pressure in Mono mode, MidiControllers is only listening to 0xD0 and needs the 0xA0 branch above.

The patterns tab is super cool but switching between divisions with a rotary forces one to go through interim divisions which is sonically so so.

also the pocket control seems not very useful (prove me wrong) and vowel formant would be helpful instead. You tell me,

I would kove more sub pages with more patterns.

1. Fixing Division Switching Without Interim Glitches
Sweeping kWobbleRate with a rotary hits every intermediate division (1/8D, 1/8T, etc.) on the way from 1/8 to 1/16. Because process() immediately recalculates phraseCursor_ from ctx.transport.ppqPos / stepBeats, each intermediate tick snaps the phase and fires stepWrapped, triggering slapPitchEnv_ and slapClickEnv_ like a machine gun.

Two fixes work together:

UI (Direct-Tap Buttons): Replace the rotary on the Patterns tab with a direct-tap button row/grid (1/2, 1/4, 1/8, 1/16, 1/32, plus Dotted / Triplet toggles or dedicated buttons). One tap jumps straight from 1/8 to 1/16 with zero interim values.

DSP (Q-Link Latch + Debounce): For physical Q-Link turns, don't apply wobbleIdx immediately. Hold a pendingWobbleIdx_ and only latch it into activeWobbleIdx_ once the value has been stable for ~70 ms (or on the next quarter-note boundary). Suppress slapPitchEnv_ / slapClickEnv_ on the single sample where activeWobbleIdx_ changes.

2. Pocket Offs vs. Vowel Morph on the Patterns Tab
The defense of Pocket Offs:
It does have two real uses in Didje:

Kick-pocket clearance without sidechaining: Setting Pocket Offs to +25%..+36% on Pulse or Psy Gallop slides the cheek stroke behind a 4-on-the-floor kick transient.

Groove feel: Setting +12%..+15% on Trip-Hop Sway or Broken Beat lays the entire phrase behind the snare.

Why you are right to evict it from the Patterns tab:
Pocket Offs is a set-and-forget mix utility, not a live performance control. Once you dial +25% to clear a kick, you don't touch it again. Vowel Morph (and Vowel Peak) is the primary live instrument control on a didgeridoo—forcing a page switch just to move the mouth cavity while jamming on patterns breaks playability.

Clean swap: Put Vowel Morph (and optionally Vowel Peak) on the Patterns tab, and demote Pocket Offs to the Bore/Utility page (keeping its parameter index 13 unchanged so all 96 presets stay intact).

3. Expanding to Pattern Sub-Pages
Keep indices 0..23 in kPhrases[] frozen so existing presets never shift, append new patterns starting at index 24, and present them as direct-tap button grids across 4 sub-pages (12 patterns per page = 48 total, zero rotary scrolling):

Sub-Page	Focus	Existing Patterns	High-Value Additions
Page 1: Trad	Circular breathing, tongue rolls, animal calls	Pulse, Aether Digiri, Wakata Roll, Inhale Sniff, Triplet Whip, Double Tongue, Cheek Bounce, Dingo Call, Kookaburra, Didje Roll 16, Breath Tide	Yidaki Dhirrl (rapid tongue-tip flutter), Double-Sniff Bar
Page 2: Club / Psy	Kick-aligned psytrance, techno, acid	Psy Gallop, Acid Squelch, Neuro Chop, Sub Throb, Reverse Suck	Offbeat Pump (4x4), Rolling 16T, Goa 3-3-2, Techno Rumble 8, Hardgroove Sync, 303 Accent 16, Triplet-to-16 Fill
Page 3: Poly / Dub	Euclidean, odd meters, broken beat	3:4 Polyrhythm, 5:8 Euclidean, 7:16 Shaman, Trip-Hop Sway, Dub Offbeat, Broken Beat, Chaos Drift	5:16 Afro-Tribal, 7:8 Balkan, 9:16 Ritual, DnB 2-Step, Halftime Stomp
Page 4: Vowel / FX	Melodic formant sequences & rhythmic gates	Step Arp Vow	A-E-I-O-U Sweep, Talking Wah, Formant Ladder, Stutter Gate 16, Swell-Drop 8, Sniff Stutter, Liquid Ping-Pong, Sub-to-Scream
Using direct-tap pads per sub-page also makes Phrase Pat playable live as a pattern-chaining performance surface, especially paired with Vowel Morph and Direct-Tap Divisions on the same screen.

Ahah yes good, debounce smart.

great pages. Will have to teSt live.

Two things to watch during the live test:

Debounce window: 65–80 ms feels instant on a direct tap while cleanly skipping intermediate divisions on a fast Q-Link turn. If you still hear a faint click on the switch, zero out stepWrapped on the exact sample activeWobbleIdx_ updates.

Pad pressure: Test both Poly (0xA0) and Mono (0xD0) aftertouch once the new routing is in—if effLipDrive + focus + tootAt feel too hot under heavy pad hits, dial tootAt back first before touching focus.

How is each family of Didje main preaets meant to be playd?

Is it possible to have some animation on the patterns screen?

How Each Didje Preset Family Is Meant to Be Played
Most presets in Didje are tuned to sit around C1–G1 (32–50 Hz). Any bank with Drone Tune = -12 st is meant to be played an octave higher (C2–G2) so the fundamental lands cleanly in the sub pocket.

Family	Typical Play Style	Key Expression & Technique
Core (0–7)	General-purpose drones & grooves	Hold single low notes (C1–G1). Use pad velocity on Overblow Toot to pop the harmonic transient; ride Vowel Morph live.
AETH: (8–19)	Tempo-synced circular-breathing grooves	Hold 1–4 bar sustained notes and let the PPQ-locked phrase engine drive the rhythm. Lean into Aftertouch / Mod Wheel to open the mouth cavity on turnarounds.
PSY: (20–31)	Kick-locked rolling basslines	Play in C2–G2 (most are tuned -12 st). Hold 1–2 bar notes so Psy Gallop ducks beat 1 and Kick-Pocket Didge sits behind the kick. Use overlapping legato notes on Goa 303 Tube for acid glides, and short 16th stabs on Bush Prog Pluck.
TRAD: (32–41)	Organic acoustic didge playing	Hold the root drone and play dynamically with pad velocity to trigger tootTransient_ (Arnhem Yidaki) or vocal barks (Dingo Howl, Kookaburra Laugh).
ROAR: (42–51)	Throat-singing & beast bass	Long sustained holds let the sub-octave (Kargyraa) and fifth (Fifth Chant) vocal-cord sidebands lock in. Hit pads hard on Dingo Pack to trigger the bark pitch swoop.
POLY: (52–61)	Cross-rhythmic & Euclidean cycles	Hold a single continuous note for 2 to 4 full bars so 3:4, 5:8, 7:16, and 16-step turnarounds actually resolve against a 4/4 beat. Retriggering every bar resets the cycle before it pays off.
SUB: (62–71)	Sound-system bass & DnB weight	Play in C2–G2 (-12 st). Overlap legato notes on Reece Didgeridoo, Neurofunk Bore, and Glide Bomb (55–185 ms glide) for pitch slides. Play Clean 808 Pipe and Half-Time Slap as rhythmic one-shots.
PLUK: (72–79)	Percussive tongue-slaps & melodic leads	Short sustain (0–26%) and fast attack (2–6 ms). Finger-drum these like a percussion track or sequence them as staccato 16th-note melodies rather than held drones.
ATMO: (80–89)	Ritual pads & cinematic drones	Slow attack (60–210 ms), long release (340–450 ms), heavy Cave/Aether space. Hold multi-bar root notes or slow fifth/octave pedal changes and let the tail bloom between phrases.
FX: (90–95)	Transitions, risers & ear-candy	Trigger on bar 4/8 fills. Play wide legato interval jumps on Alien Spaceship and Swamp Creature (115–140 ms glide), or sharp stabs on Laser Didgeridoo.
Animating the Patterns Screen
Yes—Didje.cpp already has the 30 Hz throttled telemetry pipeline (kVizBreath and kVizVowel) wired to notifyHostParameterChanged(), so adding live animation to the Patterns screen is lightweight and safe for the MPC CPU.

Two clean ways to drive it:

Live 16-Step Playhead (kVizStep)

Append one non-automatable read-only parameter at index 32 (after kVizVowel, so preset indices 0..31 stay untouched): viz_step ranging 0.0..16.0 (0 = idle, 1..16 = active step stepIdx + 1).

In process(), only fire notifyHostParameterChanged(kVizStep) when activeStep != lastSentStepViz_. At 140 BPM on 16th notes, that is ~9 updates/sec—far lighter than a continuous 30 Hz meter.

On the Patterns screen, draw a compact 16-bar strip showing phrase.accent[i] heights (with sniffMask steps tinted differently) and highlight the bar matching viz_step as it marches across the cycle.

Reuse kVizBreath & kVizVowel Directly on the Patterns Tab

Even without a new parameter, bind a slim A–E–I–O–U vowel cursor to kVizVowel and a pulsing intensity bar (or active-pattern button glow) to kVizBreath so you can see the cheek-wobble contour and formant throw reacting to pad pressure in real time.

Keep the UI drawing to simple filled rectangles/highlights rather than heavy redraws so touch response on the MPC stays instant.

Now on midi input, how is it meant to be used

Didje is a 16-note mono legato instrument (wantsMidi = true). Every MIDI message maps directly to a physical playing technique:

Notes (Pitch & Legato Stack):

Fresh Note (no keys/pads held): Snaps immediately to pitch (ignoring Glide), resets all oscillator phases and DC blockers for a clean transient, and fires the full ADSR attack.

Overlapping Note (Legato): Glides smoothly to the new pitch at the Glide time (0–200 ms) without resetting oscillator phases or breaking the drone. Releasing the newer note glides back to the previously held note (last-note priority, up to 16 deep).

Playable Range: The waveguide bore clamps between 24 Hz and 580 Hz. Play C1–G1 on standard presets (Drone Tune = 0 st) and C2–G2 on -12 st bass/psy presets.

Velocity (scaled by Vel Expr):

Harder hits drive four things simultaneously: amplitude (up to 48% dynamic range), Overblow Toot transient burst, Tongue Snap pitch-thump and hardwood palate click (scaled by Tongue Snap), and the Dingo Bark pitch swoop when Throat Tune is set to Bark.

Soft hits keep the drone warm and grounded without popping the overblow harmonic.

Pitch Bend:

Fixed at ±2 semitones (pitchBend / 8192 * 2.0), applied continuously to the bore delay, lip oscillators, sub, throat, and toot.

Mod Wheel (CC1):

Sweeps Vowel Morph upward by up to +35%, letting you ride the mouth cavity live on a keyboard (e.g., MPK Mini Plus) without touching Q-Links.

Aftertouch:

Routed through controllers_.aftertouch() to push Vowel Morph and Breath Growl (plus Lip Drive, Vowel Peak, and Toot once you apply the pad-pressure patch).

Requires Channel Pressure (0xD0) unless 0xA0 (Poly Aftertouch) is added in handleMidi().

Transport & Pattern Sync:

MPC Playing: The 24-pattern circular-breathing engine locks to ctx.transport.ppqPos, so you can trigger notes anywhere in the bar and stay locked to the grid.

MPC Stopped: Every fresh note-on resets phraseCursor_ to step 0 (minus Pocket Offs), so the phrase starts cleanly on your pad hit for live jamming.

Pedals doing anything?

No—neither a Sustain pedal (CC64) nor an Expression pedal (CC11) does anything right now.

handleMidi() forwards all CCs into controllers_.handle(ev), but Didje.cpp only ever reads controllers_.modWheel() (CC1) and controllers_.aftertouch(). isNoteOff() immediately fires ampEnv_.noteOff() without checking sustain.

If you want to wire them up, both are high-value for live MPC sets:

Sustain Pedal (CC64) → Drone Hold: Track bool sustainDown_ on CC64 (>= 64). In isNoteOff(), only call ampEnv_.noteOff() if heldCount_ == 0 && !sustainDown_. When CC64 drops below 64 and heldCount_ == 0, call ampEnv_.noteOff(). This lets you latch a drone hands-free while you tweak Q-Links or play another track.

Expression Pedal (CC11) → Foot Wah / Breath Swell: Route CC11 either to Vowel Morph (classic didge mouth-cavity wah) or to breath intensity (effLipDrive + gainScale), leaving both hands free on the MPC.

I only have a foot pedal but my akai advanced 49 has 8 infinite knobs

That setup (Akai Advance 49 with a footswitch pedal + 8 endless rotary encoders connected via USB MIDI to the MPC) maps cleanly onto Didje.

1. Footswitch Pedal (Sustain Jack on the Advance 49)
Hardware reality: The Advance 49 has a single 1/4" Sustain jack (binary switch, CC64), not a continuous TRS expression input.

Best mapping: Wire CC64 in Didje.cpp as a Drone Latch / Sustain Hold:

Press the pedal while holding a note → release your hands → the drone stays locked on while you work the 8 knobs or MPC pads.

Press a new note while holding the pedal → legato pitch glide to the new root.

Release the pedal → clean ADSR release.

Polarity check: If the drone stays stuck on when your foot is off the pedal, power-cycle the Advance 49 with the pedal unplugged (or flip the polarity switch on the pedal) so it initializes normally-open.

2. The 8 Infinite Knobs → MPC MIDI Learn (No Plugin Code Needed)
Because the Advance 49's 8 endless encoders send standard MIDI CCs (in MIDI Mode / Standalone Preset on the keyboard, outside VIP), you can map them straight to Didje's exposed parameters on the MPC without touching Didje.cpp:

On the Advance 49, select a standard MIDI Preset (not VIP mode) and verify the 8 knobs send relative or absolute CCs (standard absolute CCs CC16–CC23 or CC20–CC27 work best with MPC MIDI Learn).

On the MPC, open Menu > MIDI Learn (or open Q-Link Edit / Track MIDI Learn on your Didje track), enable Learn, turn each of the 8 Advance knobs, and bind them to Didje's 8 core performance parameters:

Knob	Didje Parameter	Why It Belongs Under Your Fingers
K1	Vowel Morph (Param 1)	Primary mouth-cavity sweep (A–E–I–O–U)
K2	Vowel Peak (Param 21)	Formant resonance (Q)—turns warm wood into acid talkbox
K3	Breath Growl (Param 2)	Air rasp and vocal-tract breath intensity
K4	Lip Drive (Param 22)	Morphs soft flute-wood sine into wavefolded brassy snarl
K5	Wobble Depth (Param 4)	Scales the circular-breathing cheek articulation from flat drone to full bounce
K6	Toot / Overb (Param 7)	Blends in the 10th/11th/12th overblow harmonic
K7	Throat Growl (Param 19)	Adds Kargyraa sub-octave / fifth / bark vocal-cord sidebands
K8	Space Mix (Param 24)	Sends the upper formants into Wood / Cave / Aether space
(Note: Keep Wobble Rate and Phrase Pat on the MPC touchscreen buttons rather than the endless knobs so you get instant division jumps without stepping through intermediate divisions.)

3. Minimal Didje.cpp Addition for CC64 Drone Latch
If you want the Advance 49's foot pedal to latch drones right away, add bool sustainDown_ = false; to Didje (reset to false in reset()), and update handleMidi():

C++
} else if (ev.isNoteOff()) {
    removeHeld(ev.note());
    if (heldCount_ > 0) {
        currentNote_ = heldNotes_[heldCount_ - 1];
        noteSmoother_.setTarget((float)currentNote_);
    } else if (!sustainDown_) {
        ampEnv_.noteOff();
    }
} else if (ev.isAllNotesOff()) {
    heldCount_ = 0;
    sustainDown_ = false;
    ampEnv_.noteOff();
} else if (ev.isPitchBend()) {
    pitchBendSt_ = ((float)ev.pitchBend() / 8192.0f) * 2.0f;
} else {
    if ((ev.status & 0xF0) == 0xB0 && ev.data1 == 64) {
        const bool wasDown = sustainDown_;
        sustainDown_ = (ev.data2 >= 64);
        if (wasDown && !sustainDown_ && heldCount_ == 0) {
            ampEnv_.noteOff();
        }
    }
    controllers_.handle(ev);
}