#pragma once
#include <JuceHeader.h>

class ZaagForgeAudioProcessor final : public juce::AudioProcessor
{
public:
    ZaagForgeAudioProcessor();
    ~ZaagForgeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ZAAG LOOPA"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    static APVTS::ParameterLayout createParameterLayout();

    // Lock-free audio snapshot for the editor's oscilloscope and FFT display.
    void copyVisualiserData (float* destination, int numSamples) const;

    // One editor per processor instance may claim the intro. Closing/reopening
    // the GUI does not replay it; removing and re-adding the plug-in creates a new instance.
    bool claimStartupAnimation() noexcept
    {
        return !startupAnimationClaimed.exchange (true, std::memory_order_acq_rel);
    }

private:
    double sr = 44100.0;
    double age = 99.0;
    double phase = 0.0, osc2Phase = 0.0, tailPhase = 0.0, subPhase = 0.0, lfoPhase = 0.0;
    float velocity = 1.0f;
    float currentNote = 36.0f;
    juce::ADSR ampEnvelope;
    double modulationLfoPhase = 0.0;
    float lastOut = 0.0f;
    juce::Random random;
    static constexpr int visualiserBufferSize = 2048;
    std::array<std::atomic<float>, visualiserBufferSize> visualiserRing {};
    std::atomic<uint64_t> visualiserWriteCount { 0 };
    std::array<float, 3> satLowpassState {};
    std::array<float, 3> satCrossoverCoeff {};
    std::vector<float> delayBuffer;
    size_t delayWrite = 0;
    std::array<std::vector<float>, 4> reverbCombBuffers;
    std::array<size_t, 4> reverbCombPositions {};
    std::vector<float> stutterBuffer;
    size_t stutterWrite = 0;
    size_t stutterRead = 0;
    size_t stutterLength = 0;
    float crushHeldSample = 0.0f;
    int crushCounter = 0;
    float hpfInputState = 0.0f, hpfOutputState = 0.0f;
    std::atomic<bool> startupAnimationClaimed { false };

    float value (const char* id) const { return parameters.getRawParameterValue (id)->load(); }
    float renderSample();
    void trigger (int note, float vel);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZaagForgeAudioProcessor)
};
