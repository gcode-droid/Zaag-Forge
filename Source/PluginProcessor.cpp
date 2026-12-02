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

    // Pitch is a semitone offset from C2: 0 st = C, +/-1 = adjacent notes.
    add ("pitch", "PITCH", -24.0f, 24.0f, 0.0f, 1.0f);
    add ("drop", "PITCH DROP", 0.0f, 48.0f, 30.0f, 0.1f);
    add ("punch", "PUNCH", 0.0f, 1.0f, 0.72f, 0.001f);
    add ("decay", "DECAY", 0.15f, 2.5f, 0.85f, 0.001f);
    add ("tail", "TAIL", 0.0f, 1.0f, 0.8f, 0.001f);
    add ("grit", "GRIT", 0.0f, 1.0f, 0.68f, 0.001f);
    add ("fold", "FOLD", 0.0f, 1.0f, 0.35f, 0.001f);
    add ("sub", "SUB", 0.0f, 1.0f, 0.55f, 0.001f);
    add ("tone", "TONE", 500.0f, 14000.0f, 8500.0f, 1.0f);
    add ("output", "OUTPUT", -18.0f, 6.0f, -3.0f, 0.01f);

    // Graveyard FX rack: zero is fully bypassed; all controls are continuous.
    add ("reverb", "REVERB", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("delay", "DELAY", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("crush", "CRUSH", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("stutter", "STUTTER", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("lpf", "LPF", 200.0f, 18000.0f, 18000.0f, 1.0f);
    add ("hpf", "HPF", 20.0f, 2000.0f, 20.0f, 1.0f);
    add ("bits", "BITS", 4.0f, 16.0f, 16.0f, 1.0f);

    addWave ("osc1_wave", "OSC 1 WAVE");
    addWave ("osc2_wave", "OSC 2 WAVE");
    add ("osc2_tune", "OSC 2 TUNE", 0.25f, 8.0f, 2.0f, 0.01f);
    add ("osc2_level", "OSC 2 LEVEL", 0.0f, 1.0f, 0.0f, 0.001f);
    add ("fm_amount", "FM AMOUNT", 0.0f, 8.0f, 0.0f, 0.001f);

    // PRO amplitude envelope and assignable modulation LFO.
    add ("env_attack", "ENV ATTACK", 0.001f, 2.0f, 0.001f, 0.001f);
    add ("env_decay", "ENV DECAY", 0.005f, 3.0f, 0.45f, 0.001f);
    add ("env_sustain", "ENV SUSTAIN", 0.0f, 1.0f, 0.28f, 0.001f);
    add ("env_release", "ENV RELEASE", 0.005f, 4.0f, 0.16f, 0.001f);
    add ("lfo_rate", "LFO RATE", 0.05f, 20.0f, 2.0f, 0.01f);
    add ("lfo_depth", "LFO DEPTH", 0.0f, 1.0f, 0.0f, 0.001f);
    addWave ("lfo_wave", "LFO WAVE");
    p.push_back (std::make_unique<juce::AudioParameterBool> ("sat_enable", "MULTIBAND SATURATOR", false));
    const std::array<juce::String, 4> satIds { "sat_low", "sat_lowmid", "sat_highmid", "sat_high" };
    const std::array<juce::String, 4> satNames { "LOW SAT", "LOW-MID SAT", "HIGH-MID SAT", "HIGH SAT" };
    juce::StringArray satTypes { "SOFT CLIP", "HARD CLIP", "TUBE", "TAPE", "FOLD", "DIODE" };
    for (int band = 0; band < 4; ++band)
    {
        add (satIds[(size_t) band].toRawUTF8(), satNames[(size_t) band].toRawUTF8(),
             0.0f, 24.0f, band == 0 ? 5.0f : 3.0f, 0.1f);
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            satIds[(size_t) band] + "_type", satNames[(size_t) band] + " TYPE", satTypes, 0));
    }
    juce::StringArray targets { "OFF", "PITCH", "DRIVE", "FOLD", "TAIL", "SUB", "TONE" };
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("lfo_target", "LFO TARGET", targets, 0));
    return { p.begin(), p.end() };
}

void ZaagForgeAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    age = 99.0;
    phase = osc2Phase = tailPhase = subPhase = lfoPhase = modulationLfoPhase = 0.0;
    ampEnvelope.setSampleRate (sr);
    ampEnvelope.reset();
    lastOut = 0.0f;
    satLowpassState.fill (0.0f);
    const std::array<float, 3> crossoverHz { 120.0f, 650.0f, 3200.0f };
    for (size_t i = 0; i < crossoverHz.size(); ++i)
        satCrossoverCoeff[i] = 1.0f - std::exp ((float) (-twoPi * crossoverHz[i] / sr));
    visualiserWriteCount.store (0, std::memory_order_relaxed);
    for (auto& sample : visualiserRing)
        sample.store (0.0f, std::memory_order_relaxed);

    delayBuffer.assign ((size_t) juce::jmax (1.0, sr * 1.25), 0.0f);
    delayWrite = 0;
    const std::array<double, 4> combTimes { 0.0297, 0.0371, 0.0411, 0.0437 };
    for (size_t i = 0; i < reverbCombBuffers.size(); ++i)
    {
        const auto length = (size_t) juce::jmax (1.0, sr * combTimes[i]);
        reverbCombBuffers[i].assign (length, 0.0f);
        reverbCombPositions[i] = 0;
    }
    stutterLength = (size_t) juce::jmax (64.0, sr * 0.125);
    stutterBuffer.assign (stutterLength, 0.0f);
    stutterWrite = stutterRead = 0;
    crushHeldSample = 0.0f;
    crushCounter = 0;
    hpfInputState = hpfOutputState = 0.0f;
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
    ampEnvelope.noteOn();
}

float ZaagForgeAudioProcessor::renderSample()
{
    float pitch = value ("pitch");
    const float drop = value ("drop");
    const float punch = value ("punch");
    const float decay = value ("decay");
    float tail = value ("tail");
    float grit = value ("grit");
    float fold = value ("fold");
    float sub = value ("sub");
    float tone = value ("tone");

    // One free-running, assignable LFO. Modulation is applied before the voice DSP.
    const float lfoRate = value ("lfo_rate");
    const float lfoDepth = value ("lfo_depth");
    const int lfoWave = juce::roundToInt (value ("lfo_wave"));
    const int lfoTarget = juce::roundToInt (value ("lfo_target"));
    modulationLfoPhase += twoPi * (double) lfoRate / sr;
    if (modulationLfoPhase >= twoPi)
        modulationLfoPhase -= twoPi * std::floor (modulationLfoPhase / twoPi);
    const float lfoValue = oscillatorWave (modulationLfoPhase, lfoWave) * lfoDepth;
    switch (lfoTarget)
    {
        case 1: pitch = juce::jlimit (-24.0f, 24.0f, pitch + lfoValue * 12.0f); break;
        case 2: grit = juce::jlimit (0.0f, 1.0f, grit + lfoValue * 0.5f); break;
        case 3: fold = juce::jlimit (0.0f, 1.0f, fold + lfoValue * 0.5f); break;
        case 4: tail = juce::jlimit (0.0f, 1.0f, tail + lfoValue * 0.5f); break;
        case 5: sub = juce::jlimit (0.0f, 1.0f, sub + lfoValue * 0.5f); break;
        case 6: tone = juce::jlimit (500.0f, 14000.0f, tone * std::pow (2.0f, lfoValue * 2.0f)); break;
        default: break;
    }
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
    // C2 (MIDI 36) is the reference note. Every MIDI key and pitch-fader
    // increment moves by exactly one equal-tempered semitone.
    const double baseHz = 65.40639132514966 * std::pow (2.0, pitch / 12.0);
    const double midiHz = baseHz * std::pow (2.0, (currentNote - 36.0) / 12.0);
    const double hz = juce::jlimit (24.0, 700.0, midiHz * std::pow (2.0, (drop * pitchEnv) / 12.0));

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
    float saturated = lastOut;
    if (value ("sat_enable") >= 0.5f)
    {
        // Three low-pass split points produce four contiguous, recombinable bands.
        const float low = satLowpassState[0] += satCrossoverCoeff[0] * (lastOut - satLowpassState[0]);
        const float lowMid = satLowpassState[1] += satCrossoverCoeff[1] * (lastOut - satLowpassState[1]);
        const float highMid = satLowpassState[2] += satCrossoverCoeff[2] * (lastOut - satLowpassState[2]);
        const std::array<float, 4> bands { low, lowMid - low, highMid - lowMid, lastOut - highMid };
        const std::array<const char*, 4> ids { "sat_low", "sat_lowmid", "sat_highmid", "sat_high" };
        float recombined = 0.0f;
        for (int band = 0; band < 4; ++band)
        {
            const float drive = juce::Decibels::decibelsToGain (value (ids[(size_t) band]));
            const int type = juce::roundToInt (value ((juce::String (ids[(size_t) band]) + "_type").toRawUTF8()));
            const float driven = bands[(size_t) band] * drive;
            float shaped = 0.0f;
            switch (type)
            {
                case 1: // Hard clip
                    shaped = juce::jlimit (-1.0f, 1.0f, driven);
                    break;
                case 2: // Asymmetric tube transfer
                    shaped = std::tanh (driven + 0.22f * driven * driven);
                    break;
                case 3: // Tape-like rounded saturation
                    shaped = (float) (2.0 / juce::MathConstants<double>::pi * std::atan (driven * 1.8f));
                    break;
                case 4: // Foldback distortion
                {
                    float folded = std::fmod (driven + 1.0f, 4.0f);
                    if (folded < 0.0f) folded += 4.0f;
                    shaped = folded < 2.0f ? folded - 1.0f : 3.0f - folded;
                    break;
                }
                case 5: // Diode-like asymmetric transfer
                    shaped = std::tanh (driven) + 0.12f * (1.0f - std::exp (-juce::jmax (0.0f, driven)));
                    break;
                default: // Soft clip
                    shaped = std::tanh (driven);
                    break;
            }
            // Gentle drive compensation keeps the output from simply getting louder.
            const float makeup = 1.0f / std::sqrt (juce::jmax (1.0f, drive));
            recombined += shaped * makeup;
        }
        saturated = recombined;
    }
    // Dedicated high-pass and low-pass stages. Coefficients are smoothed
    // implicitly by the one-pole state, avoiding allocations or locks in audio.
    const float hpCut = juce::jlimit (20.0f, (float) (sr * 0.45), value ("hpf"));
    const float hpA = std::exp ((float) (-twoPi * hpCut / sr));
    hpfOutputState = hpA * (hpfOutputState + saturated - hpfInputState);
    hpfInputState = saturated;
    saturated = hpfOutputState;

    const float lpCut = juce::jlimit (200.0f, (float) (sr * 0.49), value ("lpf"));
    const float lpA = 1.0f - std::exp ((float) (-twoPi * lpCut / sr));
    lastOut += lpA * (saturated - lastOut);
    saturated = lastOut;

    // Bit/sample-rate reduction: the amount moves from clean 16-bit audio
    // toward a deliberately coarse 4-bit, heavily decimated signal.
    const float crush = value ("crush");
    if (crush > 0.0001f)
    {
        const int holdEvery = 1 + juce::roundToInt (crush * 15.0f);
        if (crushCounter <= 0)
        {
            const int bits = juce::jlimit (4, 16, juce::roundToInt (value ("bits")));
            const float levels = (float) ((1 << bits) - 1);
            crushHeldSample = std::round (saturated * levels) / levels;
            crushCounter = holdEvery;
        }
        --crushCounter;
        saturated = saturated * (1.0f - crush) + crushHeldSample * crush;
    }

    // Short, tempo-independent loop repeater. At full depth the most recent
    // 125 ms buffer is recirculated; lower settings blend it with live audio.
    const float stutter = value ("stutter");
    if (!stutterBuffer.empty())
    {
        stutterBuffer[stutterWrite] = saturated;
        stutterWrite = (stutterWrite + 1) % stutterLength;
        if (stutter > 0.0001f)
        {
            stutterRead = (stutterRead + 1) % stutterLength;
            const float looped = stutterBuffer[stutterRead];
            saturated += (looped - saturated) * stutter;
        }
        else
            stutterRead = stutterWrite;
    }

    // Feedback delay with a fixed 375 ms tap. The wet return is bounded to
    // prevent runaway feedback even at maximum control position.
    const float delayMix = value ("delay");
    if (delayMix > 0.0001f && !delayBuffer.empty())
    {
        const size_t delaySamples = juce::jlimit ((size_t) 1, delayBuffer.size()-1,
                                                   (size_t) (sr * 0.375));
        const size_t read = (delayWrite + delayBuffer.size() - delaySamples) % delayBuffer.size();
        const float echo = delayBuffer[read];
        delayBuffer[delayWrite] = saturated + echo * (0.15f + delayMix * 0.62f);
        delayWrite = (delayWrite + 1) % delayBuffer.size();
        saturated += echo * delayMix * 0.48f;
    }
    else if (!delayBuffer.empty())
    {
        delayBuffer[delayWrite] = saturated;
        delayWrite = (delayWrite + 1) % delayBuffer.size();
    }

    // Four parallel feedback combs create a compact room/plate-like reverb.
    const float reverbMix = value ("reverb");
    if (reverbMix > 0.0001f)
    {
        float wet = 0.0f;
        for (size_t i = 0; i < reverbCombBuffers.size(); ++i)
        {
            auto& line = reverbCombBuffers[i];
            if (line.empty()) continue;
            auto& position = reverbCombPositions[i];
            const float delayed = line[position];
            line[position] = saturated * 0.22f + delayed * (0.68f + reverbMix * 0.20f);
            position = (position + 1) % line.size();
            wet += delayed;
        }
        wet *= 0.25f;
        saturated += wet * reverbMix * 0.72f;
    }

    const float gain = juce::Decibels::decibelsToGain (outDb);
    const float envelope = ampEnvelope.getNextSample();
    age += 1.0 / sr;
    return saturated * gain * velocity * envelope * (float) std::exp (-t * 0.15);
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
    juce::ADSR::Parameters envelopeParameters;
    envelopeParameters.attack = value ("env_attack");
    envelopeParameters.decay = value ("env_decay");
    envelopeParameters.sustain = value ("env_sustain");
    envelopeParameters.release = value ("env_release");
    ampEnvelope.setParameters (envelopeParameters);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        while (hasEvent && eventSample <= i)
        {
            if (message.isNoteOn())
                trigger (message.getNoteNumber(), message.getFloatVelocity());
            else if (message.isNoteOff())
                ampEnvelope.noteOff();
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
