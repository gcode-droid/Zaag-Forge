#include "TimeShiftProcessor.h"
#include "TimeShiftEditor.h"
#include <cmath>

namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;

float readParameter (juce::AudioProcessorValueTreeState& state, const char* id)
{
    if (auto* p = state.getRawParameterValue (id))
        return p->load();
    return 0.0f;
}

float oscSample (double phase, int shape)
{
    const double p = phase / twoPi;
    switch (shape)
    {
        case 1: return (float) (2.0 * p - 1.0);
        case 2: return p < 0.5 ? 1.0f : -1.0f;
        case 3: return (float) (1.0 - 4.0 * std::abs (p - 0.5));
        default: return (float) std::sin (phase);
    }
}

class TimeShiftSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class TimeShiftVoice final : public juce::SynthesiserVoice
{
public:
    explicit TimeShiftVoice (juce::AudioProcessorValueTreeState& p) : params (p) {}

    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<TimeShiftSound*> (sound) != nullptr;
    }

    juce::ADSR::Parameters getEnvelopeParameters() const
    {
        juce::ADSR::Parameters env;
        env.attack = readParameter (params, "attack");
        env.decay = readParameter (params, "decay");
        env.sustain = readParameter (params, "sustain");
        env.release = readParameter (params, "release");
        return env;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        noteHz = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        level = velocity;
        for (auto& p : phases)
            p = 0.0;
        filterState = 0.0f;
        adsr.setSampleRate (getSampleRate());
        adsr.setParameters (getEnvelopeParameters());
        adsr.noteOn();
        pan = 0.18f + 0.64f * (float) ((midiNote * 7) % 13) / 12.0f;
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
            adsr.noteOff();
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        // APVTS values are sampled once per block so envelope controls remain live
        // while a note is held, without adding parameter lookups to every sample.
        adsr.setParameters (getEnvelopeParameters());

        const float rawYear = readParameter (params, "year");
        const float depth = readParameter (params, "depth");
        const int mode = juce::roundToInt (readParameter (params, "mode"));
        const float year = mode == 1 ? std::round (rawYear) : rawYear;
        const float era = juce::jlimit (0.0f, 1.0f, (year - 2000.0f) / 10.0f) * depth;

        const int shape = juce::roundToInt (readParameter (params, "shape"));
        const int voices = juce::jlimit (1, 7, juce::roundToInt (readParameter (params, "unison")));
        const float detune = readParameter (params, "detune") * (0.25f + era * 0.95f);
        const float cutoff = readParameter (params, "cutoff");
        const float resonance = readParameter (params, "resonance");
        const float drive = readParameter (params, "drive") * (0.55f + era * 0.9f);
        const float width = readParameter (params, "width") * (0.55f + era * 0.45f);
        const float out = juce::Decibels::decibelsToGain (readParameter (params, "output"));
        const double sr = juce::jmax (1.0, getSampleRate());

        for (int i = 0; i < numSamples; ++i)
        {
            const float env = adsr.getNextSample();
            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }

            const float digitalBlend = juce::jlimit (0.0f, 1.0f, era * 0.88f);
            float sum = 0.0f;
            for (int v = 0; v < voices; ++v)
            {
                const float position = voices == 1 ? 0.0f
                    : (2.0f * (float) v / (float) (voices - 1) - 1.0f);
                const double cents = (double) position * detune;
                const double ratio = std::pow (2.0, cents / 1200.0);
                const double hz = juce::jlimit (8.0, sr * 0.44, noteHz * ratio);
                phases[(size_t) v] += twoPi * hz / sr;
                if (phases[(size_t) v] >= twoPi)
                    phases[(size_t) v] -= twoPi * std::floor (phases[(size_t) v] / twoPi);

                const float base = oscSample (phases[(size_t) v], shape);
                const float saw = oscSample (phases[(size_t) v], 1);
                const float square = oscSample (phases[(size_t) v], 2);
                const float modern = 0.62f * saw + 0.38f * square;
                sum += base * (1.0f - digitalBlend) + modern * digitalBlend;
            }

            float sample = sum / std::sqrt ((float) voices);
            const float cutoffNow = juce::jlimit (80.0f, 19000.0f, cutoff * (0.68f + era * 0.82f));
            const float coefficient = 1.0f - std::exp ((float) (-twoPi * cutoffNow / sr));
            const float resonantInput = sample + (sample - filterState) * resonance * 0.22f;
            filterState += coefficient * (resonantInput - filterState);
            sample = filterState;

            const float saturation = 1.0f + drive * (2.0f + era * 5.0f);
            sample = std::tanh (sample * saturation) / std::tanh (saturation);
            sample *= env * level * out * 0.22f;

            const float panAmount = (pan - 0.5f) * width;
            const float leftGain = std::sqrt (0.5f * (1.0f - panAmount));
            const float rightGain = std::sqrt (0.5f * (1.0f + panAmount));
            const int pos = startSample + i;
            if (output.getNumChannels() > 0)
                output.addSample (0, pos, sample * leftGain);
            if (output.getNumChannels() > 1)
                output.addSample (1, pos, sample * rightGain);
        }
    }

private:
    juce::AudioProcessorValueTreeState& params;
    juce::ADSR adsr;
    std::array<double, 7> phases {};
    double noteHz = 440.0;
    float level = 0.0f;
    float pan = 0.5f;
    float filterState = 0.0f;
};
}

TimeShiftAudioProcessor::TimeShiftAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "TIME_SHIFT_STATE", createParameterLayout())
{
    for (int i = 0; i < 12; ++i)
        synth.addVoice (new TimeShiftVoice (parameters));
    synth.addSound (new TimeShiftSound());
}

TimeShiftAudioProcessor::APVTS::ParameterLayout TimeShiftAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto addFloat = [&p] (const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (id, name,
            juce::NormalisableRange<float> (lo, hi, step), def));
    };

    juce::StringArray shapes { "Sine", "Saw", "Square", "Triangle" };
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("shape", "Oscillator Shape", shapes, 1));
    juce::StringArray modes { "Continuous", "Snapshot" };
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("mode", "Time Mode", modes, 0));
    addFloat ("year", "Year", 2000.0f, 2010.0f, 2010.0f, 0.01f);
    addFloat ("depth", "Era Depth", 0.0f, 1.0f, 0.82f, 0.001f);
    addFloat ("unison", "Unison", 1.0f, 7.0f, 5.0f, 1.0f);
    addFloat ("detune", "Detune", 0.0f, 35.0f, 12.0f, 0.01f);
    addFloat ("cutoff", "Cutoff", 100.0f, 18000.0f, 11000.0f, 1.0f);
    addFloat ("resonance", "Resonance", 0.0f, 0.92f, 0.18f, 0.001f);
    addFloat ("drive", "Drive", 0.0f, 1.0f, 0.22f, 0.001f);
    addFloat ("width", "Stereo Width", 0.0f, 1.0f, 0.72f, 0.001f);
    addFloat ("reverb", "Reverb", 0.0f, 1.0f, 0.16f, 0.001f);
    addFloat ("output", "Output", -24.0f, 6.0f, -6.0f, 0.01f);

    // Amp ADSR, exposed as proper host-automatable parameters.
    addFloat ("attack", "Amp Attack", 0.001f, 10.0f, 0.008f, 0.001f);
    addFloat ("decay", "Amp Decay", 0.001f, 10.0f, 0.22f, 0.001f);
    addFloat ("sustain", "Amp Sustain", 0.0f, 1.0f, 0.82f, 0.001f);
    addFloat ("release", "Amp Release", 0.001f, 15.0f, 0.32f, 0.001f);
    return { p.begin(), p.end() };
}

void TimeShiftAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.38f;
    rp.damping = 0.52f;
    rp.wetLevel = 0.18f;
    rp.dryLevel = 0.82f;
    rp.width = 0.85f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.reset();
}

bool TimeShiftAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void TimeShiftAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    const float mix = readParameter (parameters, "reverb");
    if (buffer.getNumChannels() > 1 && mix > 0.0001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.28f + mix * 0.58f;
        rp.damping = 0.72f - mix * 0.34f;
        rp.wetLevel = mix * 0.42f;
        rp.dryLevel = 1.0f - mix * 0.12f;
        rp.width = readParameter (parameters, "width");
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());
    }
}

juce::AudioProcessorEditor* TimeShiftAudioProcessor::createEditor()
{
    return new TimeShiftAudioProcessorEditor (*this);
}

void TimeShiftAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, dest);
    else
        dest.reset();
}

void TimeShiftAudioProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return;
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return;
    const auto state = juce::ValueTree::fromXml (*xml);
    if (state.isValid() && state.getType() == parameters.state.getType())
        parameters.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TimeShiftAudioProcessor();
}
