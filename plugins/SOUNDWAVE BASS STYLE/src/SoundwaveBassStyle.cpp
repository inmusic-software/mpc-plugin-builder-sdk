// SOUNDWAVE BASS STYLE - monophonic analogue-style bass instrument
// Signal flow: Main oscillator + sub -> low-pass/band/high-pass filter -> envelope -> drive -> master.
// No allocations or I/O occur in process().

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/oscillator.h"
#include "dsp/svf.h"
#include "dsp/adsr.h"

using namespace mpc::dsp;

class SoundwaveBassStyle : public mpc::Plugin
{
public:
    enum Params
    {
        kMainWave, kSubLevel, kSubOctave, kPulseWidth, kDetune, kGlide, kAccent,
        kCutoff, kResonance, kFilterMode, kEnvAmount, kDrive, kKeyTrack,
        kFiltAttack, kFiltDecay,
        kAttack, kDecay, kSustain, kRelease, kVelocity, kPunch, kVolume,
        kNumParams
    };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "SOUNDWAVE BASS STYLE";
        i.vendor = "SOUNDWAVE";
        i.uniqueId = MPC_FOURCC('S', 'w', 'B', 's');
        i.version = 1000;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 0;
        return i;
    }

    SoundwaveBassStyle() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        addParam(choiceParam("mainwave", "Main Wave", {"Sine", "Triangle", "Saw", "Square"}, 2));
        addParam(floatParam("sublevel", "Sub Level", 0.0f, 100.0f, 35.0f, "%", 0));
        addParam(choiceParam("suboct", "Sub Octave", {"-2", "-1"}, 1));
        addParam(floatParam("pulse", "Pulse Width", 5.0f, 95.0f, 50.0f, "%", 0));
        addParam(floatParam("detune", "Detune", -50.0f, 50.0f, 0.0f, "ct", 0));
        addParam(floatParam("glide", "Glide", 0.0f, 1000.0f, 35.0f, "ms", 0, 0.5f));
        addParam(floatParam("accent", "Accent", 0.0f, 100.0f, 35.0f, "%", 0));

        addParam(logParam("cutoff", "Cutoff", 20.0f, 18000.0f, 900.0f, "Hz", 0));
        addParam(floatParam("resonance", "Resonance", 0.0f, 100.0f, 25.0f, "%", 0));
        addParam(choiceParam("fmode", "Filter Mode", {"LP", "BP", "HP", "Notch"}, 0));
        addParam(floatParam("envamt", "Env Amount", -100.0f, 100.0f, 65.0f, "%", 0));
        addParam(floatParam("drive", "Drive", 0.0f, 100.0f, 25.0f, "%", 0));
        addParam(floatParam("keytrack", "Key Track", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(logParam("fatk", "Filt Attack", 1.0f, 5000.0f, 5.0f, "ms", 0));
        addParam(logParam("fdec", "Filt Decay", 1.0f, 5000.0f, 260.0f, "ms", 0));

        addParam(logParam("atk", "Amp Attack", 1.0f, 5000.0f, 3.0f, "ms", 0));
        addParam(logParam("dec", "Amp Decay", 1.0f, 5000.0f, 180.0f, "ms", 0));
        addParam(floatParam("sus", "Amp Sustain", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(logParam("rel", "Amp Release", 1.0f, 5000.0f, 180.0f, "ms", 0));
        addParam(floatParam("velocity", "Velocity", 0.0f, 100.0f, 75.0f, "%", 0));
        addParam(floatParam("punch", "Punch", 0.0f, 100.0f, 20.0f, "%", 0));
        addParam(floatParam("vol", "Volume", -40.0f, 6.0f, -8.0f, "dB", 1));

        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> overrides)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& o : overrides) v[(size_t)o.first] = o.second;
            addProgram(name, std::move(v));
        };
        program("Init", {});
        program("Deep Sub", {{kMainWave, 2}, {kSubLevel, 55}, {kCutoff, 520}, {kEnvAmount, 48}, {kDec, 260}, {kSustain, 82}, {kDrive, 30}});
        program("Acid Bass", {{kMainWave, 3}, {kPulseWidth, 28}, {kCutoff, 700}, {kResonance, 72}, {kEnvAmount, 82}, {kFiltDecay, 240}, {kAccent, 70}});
        program("Club Saw", {{kMainWave, 2}, {kSubLevel, 45}, {kDetune, 7}, {kCutoff, 1100}, {kEnvAmount, 55}, {kDrive, 42}, {kPunch, 35}});
        program("Rubber Bass", {{kMainWave, 3}, {kSubLevel, 25}, {kCutoff, 420}, {kResonance, 58}, {kEnvAmount, 90}, {kGlide, 90}, {kDrive, 22}});
        program("Mono Pluck", {{kMainWave, 2}, {kSubLevel, 20}, {kCutoff, 900}, {kEnvAmount, 95}, {kFiltDecay, 120}, {kDec, 180}, {kSustain, 15}, {kRelease, 80}});
        program("Rounded", {{kMainWave, 1}, {kSubLevel, 40}, {kCutoff, 1350}, {kResonance, 18}, {kEnvAmount, 35}, {kSustain, 90}});
    }

    void prepare(double sampleRate, int) override
    {
        sampleRate_ = (float)sampleRate;
        main_.setSampleRate(sampleRate);
        sub_.setSampleRate(sampleRate);
        filter_.setSampleRate(sampleRate);
        ampEnv_.setSampleRate(sampleRate);
        filtEnv_.setSampleRate(sampleRate);
        volume_.setTime(10.0f, sampleRate);
        volume_.snap(dbToGain(get(kVolume)));
        reset();
    }

    void reset() override
    {
        ampEnv_.reset(); filtEnv_.reset(); filter_.reset();
        active_ = false; note_ = -1; currentNote_ = 60.0f;
        main_.resetPhase(); sub_.resetPhase();
        volume_.snap(dbToGain(get(kVolume)));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        updateSettings(ctx);
        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& ev = ctx.midi[e];
            if (ev.sampleOffset > pos)
            {
                render(ctx, pos, ev.sampleOffset);
                pos = ev.sampleOffset;
            }
            handleMidi(ev);
        }
        render(ctx, pos, ctx.numFrames);

        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        for (int i = 0; i < ctx.numFrames; ++i)
        {
            float g = volume_.process();
            outL[i] *= g;
            if (outR) outR[i] = outL[i];
        }
    }

private:
    struct Settings
    {
        int wave, subOct, mode;
        float subLevel, pulse, detune, cutoff, reso, envAmt, drive, keyTrack;
    } s_;

    void updateSettings(mpc::ProcessContext& ctx)
    {
        s_.wave = getInt(kMainWave);
        s_.subOct = getInt(kSubOctave);
        s_.subLevel = get(kSubLevel) * 0.01f;
        s_.pulse = get(kPulseWidth) * 0.01f;
        s_.detune = get(kDetune);
        s_.cutoff = get(kCutoff);
        s_.reso = get(kResonance) * 0.01f;
        s_.mode = getInt(kFilterMode);
        s_.envAmt = get(kEnvAmount) * 0.01f;
        s_.drive = get(kDrive) * 0.01f;
        s_.keyTrack = get(kKeyTrack) * 0.01f;

        main_.setWave(s_.wave);
        sub_.setWave(Wave::Sine);
        main_.setPulseWidth(s_.pulse);
        sub_.setPulseWidth(0.5f);
        ampEnv_.set(get(kAttack), get(kDecay), get(kSustain) * 0.01f, get(kRelease));
        filtEnv_.set(get(kFiltAttack), get(kFiltDecay), 0.10f, get(kRelease));
        filter_.setDrive(1.0f + s_.drive * 9.0f);
        glideMs_ = get(kGlide);
        glide_.setTime(glideMs_, ctx.sampleRate);
        volume_.setTarget(dbToGain(get(kVolume)));
    }

    void handleMidi(const mpc::MidiEvent& ev)
    {
        if (ev.isNoteOn())
        {
            float note = (float)ev.note();
            if (!active_ || glideMs_ <= 0.0f) glide_.snap(note);
            else glide_.setTarget(note);
            note_ = ev.note();
            active_ = true;
            velocity_ = lerp(1.0f, ev.velocity() / 127.0f, get(kVelocity) * 0.01f);
            accent_ = get(kAccent) * 0.01f;
            ampEnv_.noteOn(); filtEnv_.noteOn();
        }
        else if (ev.isNoteOff())
        {
            if (ev.note() == note_)
            {
                ampEnv_.noteOff(); filtEnv_.noteOff();
            }
        }
        else if (ev.isAllNotesOff() || (ev.isController() && ev.controller() == 120))
        {
            ampEnv_.noteOff(); filtEnv_.noteOff();
        }
    }

    void render(mpc::ProcessContext& ctx, int from, int to)
    {
        float* out = ctx.outputs[0];
        for (int i = from; i < to; ++i)
        {
            float aenv = ampEnv_.process();
            float fenv = filtEnv_.process();
            active_ = ampEnv_.isActive();

            currentNote_ = glide_.process();
            float hz = mpc::dsp::midiNoteToHz((int)std::round(currentNote_));
            float fine = centsToRatio(s_.detune);
            main_.setFrequency(hz * fine);
            sub_.setFrequency(hz * semitonesToRatio(-12.0f * (s_.subOct == 0 ? 2.0f : 1.0f)));

            float octaveEnv = s_.envAmt * fenv * 8.0f
                            + s_.keyTrack * (currentNote_ - 60.0f) / 12.0f;
            float cutoff = s_.cutoff * std::pow(2.0f, clamp(octaveEnv, -10.0f, 10.0f));
            filter_.set(cutoff, s_.reso);

            float main = main_.process();
            float sub = sub_.process();
            float mix = main + sub * s_.subLevel;

            float accentGain = 1.0f + accent_ * fenv;
            float punch = 1.0f + get(kPunch) * 0.01f * aenv;
            float filtered = filter_.process(mix, s_.mode);
            filtered = std::tanh(filtered * (1.0f + s_.drive * 4.0f) * punch);
            out[i] += filtered * aenv * velocity_ * accentGain * 0.55f;

            if (ampEnv_.stage() == ADSR::Idle) active_ = false;
        }
    }

    static float dbToGain(float dB) { return std::pow(10.0f, dB / 20.0f); }

    PolyBlepOsc main_, sub_;
    SVF filter_;
    ADSR ampEnv_, filtEnv_;
    Smoother glide_, volume_;
    float sampleRate_ = 44100.0f;
    float glideMs_ = 35.0f;
    float currentNote_ = 60.0f;
    float velocity_ = 1.0f;
    float accent_ = 0.35f;
    int note_ = -1;
    bool active_ = false;
};

MPC_PLUGIN_ENTRY(SoundwaveBassStyle)
