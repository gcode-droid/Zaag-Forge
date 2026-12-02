#include "PluginProcessor.h"
#include <fstream>
#include <cstdlib>
#include <cmath>

namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
static float softClip (float x) { return std::tanh (x); }

float oscillatorWave (double phase, int shape)
{
    const double p = phase / twoPi;
    switch (shape)
    {
        case 1: return (float) (2.0 * p - 1.0); // saw
        case 2: return p < 0.5 ? 1.0f : -1.0f; // square
        case 3: return (float) (1.0 - 4.0 * std::abs (p - 0.5)); // triangle
        default: return (float) std::sin (phase); // sine
    }
}

void writeProcessorDiagnostic (const char* message)
{
    if (const auto* path = std::getenv ("ZAAG_DIAG_PATH"))
    {
        std::ofstream log (path, std::ios::out | std::ios::app);
        if (log.is_open())
            log << message << std::endl;
    }
}
}

#include "PluginEditor.h"

ZaagForgeAudioProcessor::ZaagForgeAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{}

ZaagForgeAudioProcessor::APVTS::ParameterLayout ZaagForgeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (id, name,
            juce::NormalisableRange<float> (lo, hi, step), def));
    };
    auto addWave = [&p] (const char* id, const char* name)
    {
        juce::StringArray choices { "Sine", "Saw", "Square", "Triangle" };
        p.push_back (std::make_unique<juce::AudioParameterChoice> (id, name, choices, 0));
    };

    add ("pitch", "PITCH", 30.0f, 100.0f, 48.0f, 0.1f);
    add ("drop", "PITCH DROP", 0.0f, 48.0f, 30.0f, 0.1f);
    add ("punch", "PUNCH", 0.0f, 1.0f, 0.72f, 0.001f);
    add ("decay", "DECAY", 0.15f, 2.5f, 0.85f, 0.001f);
    add ("tail", "TAIL", 0.0f, 1.0f, 0.8f, 0.001f);
    add ("grit", "GRIT", 0.0f, 1.0f, 0.68f, 0.001f);
    add ("fold", "FOLD", 0.0f, 1.0f, 0.35f, 0.001f);
    add ("sub", "SUB", 0.0f, 1.0f, 0.55f, 0.001f);
    add ("tone", "TONE", 500.0f, 14000.0f, 8500.0f, 1.0f);
    add ("output", "OUTPUT", -18.0f, 6.0f, -3.0f, 0.01f);

    addWave ("osc1_wave", "OSC 1 WAVE");
    addWave ("osc2_wave", "OSC 2 WAVE");
    add ("osc2_tune", "OSC 2 TUNE", 0.25f, 8.0f, 2.0f, 0.01f);
    add ("osc2_level", "OSC 2 LEVEL", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("fm_amount", "FM AMOUNT", 0.0f, 8.0f, 0.0f, 0.001f);
    return { p.begin(), p.end() };
}

void ZaagForgeAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    age = 99.0;
    phase = osc2Phase = tailPhase = subPhase = lfoPhase = 0.0;
    lastOut = 0.0f;
    visualiserWriteCount.store (0, std::memory_order_relaxed);
    for (auto& sample : visualiserRing)
        sample.store (0.0f, std::memory_order_relaxed);
}

void ZaagForgeAudioProcessor::copyVisualiserData (float* destination, int numSamples) const
{
    if (destination == nullptr || numSamples <= 0)
        return;

    const auto end = visualiserWriteCount.load (std::memory_order_acquire);
    const auto available = (int) juce::jmin<uint64_t> ((uint64_t) numSamples, end);
    const auto first = end - (uint64_t) available;
    const auto padding = numSamples - available;

    for (int i = 0; i < padding; ++i)
        destination[i] = 0.0f;

    for (int i = 0; i < available; ++i)
    {
        const auto index = (first + (uint64_t) i) % (uint64_t) visualiserBufferSize;
        destination[padding + i] = visualiserRing[(size_t) index].load (std::memory_order_relaxed);
    }
}

bool ZaagForgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ZaagForgeAudioProcessor::trigger (int note, float vel)
{
    currentNote = (float) note;
    velocity = juce::jlimit (0.0f, 1.0f, vel);
    age = 0.0;
    phase = osc2Phase = tailPhase = subPhase = lfoPhase = 0.0;
}

float ZaagForgeAudioProcessor::renderSample()
{
    const float pitch = value ("pitch");
    const float drop = value ("drop");
    const float punch = value ("punch");
    const float decay = value ("decay");
    const float tail = value ("tail");
    const float grit = value ("grit");
    const float fold = value ("fold");
    const float sub = value ("sub");
    const float tone = value ("tone");
    const float outDb = value ("output");
    const int osc1Wave = juce::roundToInt (value ("osc1_wave"));
    const int osc2Wave = juce::roundToInt (value ("osc2_wave"));
    const float osc2Tune = value ("osc2_tune");
    const float osc2Level = value ("osc2_level");
    const float fmAmount = value ("fm_amount");

    const double t = age;
    const float env = (float) std::exp (-t * (4.8 / decay));
    const float bodyEnv = (float) std::exp (-t * (10.0 / (0.18 + punch * 0.45)));
    const float pitchEnv = (float) std::exp (-t * (24.0 / (0.035 + punch * 0.055)));
    const double baseHz = pitch * std::pow (2.0, (currentNote - 36.0) / 24.0);
    const double hz = juce::jlimit (24.0, 700.0, baseHz * std::pow (2.0, (drop * pitchEnv) / 12.0));

    // OSC 2 is the FM modulator; its output can also be mixed into the audible signal.
    const double osc2Hz = juce::jlimit (5.0, sr * 0.45, hz * (double) osc2Tune);
    osc2Phase += twoPi * osc2Hz / sr;
    if (osc2Phase >= twoPi) osc2Phase -= twoPi * std::floor (osc2Phase / twoPi);
    const float osc2 = oscillatorWave (osc2Phase, osc2Wave);

    // True frequency modulation: OSC 2 changes OSC 1's instantaneous frequency.
    const double fmHz = juce::jlimit (-sr * 0.45, sr * 0.45,
                                      hz * (1.0 + (double) fmAmount * osc2));
    phase += twoPi * fmHz / sr;
    phase = std::fmod (phase, twoPi);
    if (phase < 0.0) phase += twoPi;

    const float osc1 = oscillatorWave (phase, osc1Wave);
    const float body = (osc1 * (1.0f - osc2Level * 0.5f) + osc2 * osc2Level) * bodyEnv;

    // Inharmonic, phase-modulated saw stack creates the characteristic tearing Zaag tail.
    const double tailHz = juce::jlimit (28.0, 260.0, baseHz * 0.72);
    lfoPhase += twoPi * (3.0 + grit * 17.0) / sr;
    if (lfoPhase >= twoPi) lfoPhase -= twoPi;
    const double pm = std::sin (lfoPhase) * (0.15 + grit * 2.8);
    tailPhase += twoPi * tailHz / sr;
    if (tailPhase >= twoPi) tailPhase -= twoPi * std::floor (tailPhase / twoPi);
    const double modPhase = tailPhase + pm;
    const float saw = (float) (2.0 * (std::fmod (modPhase, twoPi) / twoPi) - 1.0);
    const float squareEdge = (float) std::sin (modPhase + std::sin (lfoPhase * 0.5) * (0.2 + grit));
    float tailWave = (saw * 0.58f + squareEdge * 0.42f) * env * tail;

    const double subHz = juce::jlimit (28.0, 90.0, baseHz * 0.5);
    subPhase += twoPi * subHz / sr;
    if (subPhase >= twoPi) subPhase -= twoPi;
    const float subWave = (float) std::sin (subPhase) * env * sub;

    float x = body * (0.35f + punch * 1.6f) + tailWave + subWave;
    const float drive = 1.0f + grit * 17.0f;
    x = softClip (x * drive);
    const float folded = std::sin (x * (1.0f + fold * 11.0f));
    x = x * (1.0f - fold * 0.62f) + folded * (fold * 0.62f);

    const float a = 1.0f - std::exp ((float) (-twoPi * tone / sr));
    lastOut += a * (x - lastOut);
    const float gain = juce::Decibels::decibelsToGain (outDb);
    age += 1.0 / sr;
    return lastOut * gain * velocity * (float) std::exp (-t * 0.15);
}

void ZaagForgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    juce::MidiBuffer::Iterator iterator (midi);
    juce::MidiMessage message;
    int eventSample = -1;
    bool hasEvent = iterator.getNextEvent (message, eventSample);
    auto visualiserWrite = visualiserWriteCount.load (std::memory_order_relaxed);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        while (hasEvent && eventSample <= i)
        {
            if (message.isNoteOn())
                trigger (message.getNoteNumber(), message.getFloatVelocity());
            hasEvent = iterator.getNextEvent (message, eventSample);
        }
        const float sample = renderSample();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, sample);

        visualiserRing[(size_t) (visualiserWrite % (uint64_t) visualiserBufferSize)]
            .store (sample, std::memory_order_relaxed);
        ++visualiserWrite;
    }
    visualiserWriteCount.store (visualiserWrite, std::memory_order_release);
}

juce::AudioProcessorEditor* ZaagForgeAudioProcessor::createEditor()
{
    writeProcessorDiagnostic ("createEditor: entered");
    auto* editor = new ZaagForgeAudioProcessorEditor (*this);
    writeProcessorDiagnostic ("createEditor: editor constructed");
    return editor;
}

void ZaagForgeAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    const auto state = parameters.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
    else
        dest.reset();
}

void ZaagForgeAudioProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr || !xml->hasTagName (parameters.state.getType()))
        return;

    auto newState = juce::ValueTree::fromXml (*xml);
    if (!newState.isValid() || newState.getType() != parameters.state.getType())
        return;

    parameters.replaceState (newState);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZaagForgeAudioProcessor(); }
