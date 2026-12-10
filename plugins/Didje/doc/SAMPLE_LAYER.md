I want to put an audio file, possibly several ones as input for the didje

To feed one or more audio files into Didje on MPC standalone, you have three clean paths depending on whether you want live audio-stream injection or selectable multi-file sample playback inside the plugin.

1. Injecting Live Audio Into Didje.cpp (Single or Bus Stream)
Right now makeInfo() sets i.numInputs = 0; i.numOutputs = 2;. To route audio straight into the DSP:

Enable inputs in makeInfo(): Set i.numInputs = 2; (keep i.wantsMidi = true; so your 24-pattern phrase engine, glide, and MIDI CCs still run).

Guard input pointers in process(): Check const float* inL = (ctx.numInputs > 0 && ctx.inputs[0]) ? ctx.inputs[0] : nullptr; and const float* inR = (ctx.numInputs > 1 && ctx.inputs[1]) ? ctx.inputs[1] : inL;.

Splice audio into the signal chain:

Exciter replacement / blend: Mix 0.5f * (inL[s] + inR[s]) (after a 20 Hz HPF and soft clipper) with or in place of rawExc before boreDelay_ and VocalTractFormants. Feeding rhythmic loops, vocal chants, or percussion into the waveguide + formant bank turns external audio into a resonant didgeridoo/talkbox voice.

Post-bore formant/space processor: Route inL[s] / inR[s] into VocalTractFormants and AetherSpace while letting subMono + tootSat provide low-end weight and overblow harmonics.

Route audio to the plugin on MPC: Send an Audio Track, Drum Pad, or Submix to the track/bus hosting Didje (check your MPC plugin wrapper/host routing for audio-to-instrument or FX-slot availability).

2. Multi-File Audio Bank Inside Didje.cpp (Instant Switching Across Multiple Files)
If you want multiple distinct audio files available at once and switchable on the fly without leaving the Didje screen:

Define a multi-slot sample bank:

C++
struct AudioClip {
    const float* samples = nullptr; // mono or interleaved L/R
    size_t numFrames = 0;
    double sampleRate = 44100.0;
    float rootHz = 110.0f;
};
Load or embed your files:

Offline header/data arrays (bulletproof on MPC standalone): Convert short WAV loops/hits (e.g., breath textures, vocal grunts, percussion, synth drones) to float arrays at compile time so there is zero SD/disk I/O hitching in process().

Sidecar WAV loader (if your mpc_plugin.h / platform allows fopen or dr_wav): Load WAV files from a Didje_Samples/ folder in prepare()—never allocate or do file I/O inside process().

Add a Sample Slot choice parameter (and/or map slots to notes/pads):

Advance a double playPos_ per sample using rate = (clip.sampleRate / sr_) * pitchRatio with linear or cubic interpolation.

Reset or wrap playPos_ on NoteOn (or on stepWrapped when using short rhythmic/breath hits so each phrase step pulls from the active sample).

3. Fast MPC Standalone Workflow for Multiple Audio Files
For long loops or stems: Place each audio file on its own Audio Track or Pad in a Drum Program, route it to a dedicated Submix, and feed that submix into Didje (if audio-in routing is exposed) or resample through Didje onto a new track.

For fast live switching between 8–16 files: Put one file per pad on a Drum Program or index them as slots 0..N-1 inside Didje and jump between files with direct-tap UI buttons—avoiding rotary scrolling just like on your Patterns tab.

Audio routing to instrument wonr work

You are right—Akai MPC standalone does not expose external audio inputs to a Plugin Instrument track (isInstrument = true), even if you set numInputs = 2 in makeInfo(). On MPC OS, only Insert Effects (isInstrument = false) receive incoming audio from a track, pad, or submix.

Because you want to feed one or more audio files into Didje's waveguide, formants, and circular-breathing engine, you have two clean architectural solutions that actually work on MPC standalone:

Option A: Compile a Companion FX Variant (DidjeFX — isInstrument = false)
This lets you route any MPC Audio Track, Drum Program, or Submix straight into Didje's DSP chain while still driving the 24-pattern phrase engine, vowel morphing, and pitch via MIDI.

Duplicate the target in your build script (sharing the exact same DSP headers/code, gated by #ifdef DIDJE_FX or a constexpr bool kIsFx):

Set i.isInstrument = false;, i.numInputs = 2;, i.numOutputs = 2;, i.wantsMidi = true;, and give it a distinct FourCC (MPC_FOURCC('D', 'd', 'j', 'F')) and name ("Didje FX").

Route incoming audio into the bore/formants in process():

Read inL[s] and inR[s] (const float extMono = 0.5f * (inL[s] + inR[s]);), run it through a 20 Hz OnePoleHP, and blend it with exciter via a new Ext Mix parameter (0% = internal lip-reed, 100% = pure external audio into the waveguide + formant bank).

Bypass ampEnv_.isActive() gating when extMix > 0.01f so incoming audio passes continuously without requiring a held MIDI note, while MIDI notes still set the resonant bore pitch (droneHz) and trigger tongue snaps/toots.

Wire it up on the MPC:

Put your audio files on Pads in a Drum Program (or on Audio Tracks) and route them to Submix 1 (or load Didje FX directly as an Insert FX on that Drum Program).

Create a MIDI Track whose MIDI Output points to that Drum Program / Submix insert slot so your Advance 49 keyboard and pads control Didje's pitch, vowel morph, and phrase patterns while the audio files feed the bore.

Verification: Trigger a sample pad while Didje FX is loaded in the track's Insert slot with Ext Mix = 100%; you should hear the sample resonated through Didje's conical bore and vowel formants without holding a MIDI key.

Option B: Built-In Multi-File Sample Player Inside Didje (isInstrument = true)
If you want Didje to stay a self-contained Plugin Instrument that switches across multiple audio files internally:

Load WAV files from disk in prepare() (never in process()):

On MPC standalone (Linux ARM), fopen() works in prepare() against a fixed path such as /media/az01-internal/DidjeSamples/ (or relative to your plugin/user folder).

Parse uncompressed 16/24-bit PCM or 32-bit float WAVs into std::vector<float> buffers inside prepare(), resampling or storing their sampleRate so process() only reads from RAM.

Add a Sample Src selector + Ext Mix knob:

Expose Sample Src (Off, File 1 … File 8) and Ext Mix (0–100%).

In process(), advance a double playPos_ per sample (playPos_ += fileSr / sr_, wrapping at numFrames), interpolate linearly, and inject it into boreDelay_ / VocalTractFormants.

Verification: Load Didje on a Plugin Track, set Sample Src to File 1 and Ext Mix to 100%, and hit an MPC pad; the audio file plays through the didgeridoo bore and responds to Vowel Morph and Phrase Pat.

One sample that can be words spoken etc and sample layer à la OPx4 yes

Adding an OPx4-style Sample Layer directly inside Didje keeps it as a self-contained instrument (isInstrument = true) and lets spoken words, chants, percussion, or textures excite the waveguide bore or blend through the vocal-tract formants.

1. Where the Sample Layer Sits in the Signal Flow (OPx4 Style)
Just like OPx4’s sample oscillator feeding or layering with FM operators, give the sample layer two routing modes (Sample Route):

Exciter / Bore (Exciter): Injects the sample directly into boreDelay_ alongside (or replacing) the lip-reed pulse/saw. Spoken words resonate at the tuned didgeridoo pitch (droneHz) and get shaped by Vowel Morph, Tongue Snap, and the 24-pattern circular-breathing envelope—turning speech into a true talking didgeridoo.

Formant Layer (Layer): Sends the sample post-bore into VocalTractFormants + AetherSpace alongside the sub-drone. Keeps spoken words intelligible while still locking them into the stereo formant space and rhythm gate (puffGain).

2. Zero-Dependency WAV Loader (prepare() Only)
Never touch disk inside process(). Load uncompressed 16/24-bit PCM or 32-bit float WAV files from a fixed directory on your MPC internal drive (e.g., /media/az01-internal/DidjeSamples/) inside prepare(), storing mono-summed float buffers in RAM:

C++
struct SampleSlot {
    std::string name;
    std::vector<float> data;
    double sampleRate = 44100.0;
};

static bool loadWavMono(const std::string& path, SampleSlot& out)
{
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;

    uint8_t hdr[12];
    if (std::fread(hdr, 1, 12, f) != 12 || std::memcmp(hdr, "RIFF", 4) != 0 || std::memcmp(hdr + 8, "WAVE", 4) != 0) {
        std::fclose(f);
        return false;
    }

    uint16_t audioFmt = 0, numCh = 0, bitsPerSample = 0;
    uint32_t sampleRate = 44100;
    std::vector<uint8_t> rawData;

    uint8_t chunkHdr[8];
    while (std::fread(chunkHdr, 1, 8, f) == 8) {
        const uint32_t chunkSize = uint32_t(chunkHdr[4]) | (uint32_t(chunkHdr[5]) << 8)
                                 | (uint32_t(chunkHdr[6]) << 16) | (uint32_t(chunkHdr[7]) << 24);
        if (std::memcmp(chunkHdr, "fmt ", 4) == 0 && chunkSize >= 16) {
            std::vector<uint8_t> fmt(chunkSize);
            if (std::fread(fmt.data(), 1, chunkSize, f) != chunkSize) break;
            audioFmt      = uint16_t(fmt[0]) | (uint16_t(fmt[1]) << 8);
            numCh         = uint16_t(fmt[2]) | (uint16_t(fmt[3]) << 8);
            sampleRate    = uint32_t(fmt[4]) | (uint32_t(fmt[5]) << 8) | (uint32_t(fmt[6]) << 16) | (uint32_t(fmt[7]) << 24);
            bitsPerSample = uint16_t(fmt[14]) | (uint16_t(fmt[15]) << 8);
        } else if (std::memcmp(chunkHdr, "data", 4) == 0) {
            rawData.resize(chunkSize);
            if (std::fread(rawData.data(), 1, chunkSize, f) != chunkSize) rawData.clear();
            break;
        } else {
            std::fseek(f, (long)chunkSize, SEEK_CUR);
        }
        if (chunkSize & 1u) std::fseek(f, 1, SEEK_CUR); // RIFF word alignment
    }
    std::fclose(f);

    if (rawData.empty() || numCh == 0 || (audioFmt != 1 && audioFmt != 3)) return false;

    const size_t bytesPerSample = bitsPerSample / 8;
    const size_t frameBytes = bytesPerSample * numCh;
    const size_t numFrames = rawData.size() / frameBytes;
    out.data.resize(numFrames);
    out.sampleRate = (double)sampleRate;

    const uint8_t* p = rawData.data();
    for (size_t i = 0; i < numFrames; ++i) {
        float sum = 0.0f;
        for (uint16_t c = 0; c < numCh; ++c, p += bytesPerSample) {
            float v = 0.0f;
            if (audioFmt == 1 && bitsPerSample == 16) {
                int16_t s = int16_t(uint16_t(p[0]) | (uint16_t(p[1]) << 8));
                v = (float)s / 32768.0f;
            } else if (audioFmt == 1 && bitsPerSample == 24) {
                int32_t s = (int32_t(p[0]) << 8) | (int32_t(p[1]) << 16) | (int32_t(int8_t(p[2])) << 24);
                v = (float)s / 2147483648.0f;
            } else if (audioFmt == 3 && bitsPerSample == 32) {
                std::memcpy(&v, p, 4);
            }
            sum += v;
        }
        out.data[i] = sum / (float)numCh;
    }
    return !out.data.empty();
}
(In prepare(), scan /media/az01-internal/DidjeSamples/ with opendir/readdir, sort filenames alphabetically, and load up to 16 or 32 slots into sampleBank_.)

3. OPx4-Style Sample Controls to Append After kVizVowel (Indices 32+)
Keep indices 0..31 untouched so all 96 presets remain valid, and add:

Sample Slot (0..16): Off, Slot 1 … Slot 16 (switchable via direct-tap buttons on a Sample sub-page).

Sample Mix (0..100%): Blends between the lip-reed oscillator and the sample layer (100% = pure spoken word / sample driving the engine).

Sample Route (Exciter / Layer):

Exciter: Feeds sampleOut into the bore waveguide (rawExc = (1.0f - smpMix) * rawExc + smpMix * sampleOut * 1.8f;).

Layer: Feeds sampleOut directly into buzzRaw before VocalTractFormants, preserving consonant clarity on spoken words while riding the stereo formant filter and rhythm gate.

Sample Mode (One-Shot / Loop / Step-Trig):

One-Shot: Plays from start on freshAttack and stops at the end of the phrase/word.

Loop: Wraps playPos_ seamlessly for continuous textures or chants.

Step-Trig: Resets playPos_ = 0.0 on stepWrapped whenever stepAcc >= 0.65f—chopping spoken syllables right onto the circular-breathing rhythm grid.

Sample Pitch (Track / Fixed + -24..+24 st tune):

Fixed: Plays spoken words at their natural speed/formant pitch (inc = clip.sampleRate / sr_) while the didgeridoo bore drones underneath.

Track: Tracks keyboard/pad pitch relative to C2 (MIDI 36), turning vocal samples into pitched instruments.

4. Real-Time Playback Snippet (process())
C++
float sampleOut = 0.0f;
if (smpSlot > 0 && smpSlot <= (int)sampleBank_.size() && smpMix > 0.001f) {
    const auto& clip = sampleBank_[(size_t)(smpSlot - 1)];
    const size_t len = clip.data.size();
    if (len > 1 && smpPlaying_) {
        const size_t idx0 = (size_t)smpPlayPos_;
        const size_t idx1 = (idx0 + 1 < len) ? (idx0 + 1) : (smpLoop ? 0 : idx0);
        const float frac = (float)(smpPlayPos_ - (double)idx0);
        sampleOut = clip.data[idx0] + frac * (clip.data[idx1] - clip.data[idx0]);

        const double pitchRatio = smpTrack ? std::pow(2.0, (double)(glideNote + smpTuneSt - 36.0f) / 12.0)
                                           : std::pow(2.0, (double)smpTuneSt / 12.0);
        smpPlayPos_ += (clip.sampleRate / sr_) * pitchRatio;
        if (smpPlayPos_ >= (double)len) {
            if (smpLoop) smpPlayPos_ = std::fmod(smpPlayPos_, (double)len);
            else         smpPlaying_ = false;
        }
    }
}
(Remember to run sampleOut through a 60 Hz OnePoleHP when Sample Route == Layer so low-end rumble in spoken-word recordings never collides with Didje's 160 Hz mono sub-drone.)

Good idea or overdone steak

Good idea — as long as it stays a minimal exciter/layer slot, not a mini-sampler.

The MPC already has one of the best dedicated samplers on the planet sitting right next to Didje. Turning Didje into a sampler with start/end markers, slicing, and multi-velocity zones would be an overdone steak.

Keeping it strictly as an OPx4-style sample exciter (4 controls: Slot, Mix, Route, Mode) is a strong addition because MPC audio routing cannot do what this does:

Bore excitation (Route = Exciter): You cannot inject a spoken phrase, throat chant, or breath recording inside Didje's 1D conical waveguide feedback loop from an external MPC track. Doing it internally turns spoken words into pitched, wood-resonated vocalizations that no external FX chain can replicate.

Rhythmic syllable chopping (Mode = Step-Trig): Locking sample re-triggers directly to Didje's 24 circular-breathing patterns and Tongue Snap envelope lets a spoken phrase articulate as the didgeridoo rhythm rather than sitting loosely on top of it.

Zero CPU/RAM penalty: Reading a pre-loaded float vector with linear interpolation costs practically zero cycles on the MPC's ARM CPU and adds zero clutter when Slot = Off.

Where to draw the line so it stays lean:

Cap it at 16–32 pre-loaded mono WAVs from a single folder (DidjeSamples/).

Skip waveform displays, loop crossfades, ADSR envelopes per sample, and pitch-shifting algorithms—use the MPC's own Pad/Keygroup engine for anything that needs real sample editing.



