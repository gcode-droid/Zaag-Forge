#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ZaagForgeAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor&);
    ~ZaagForgeAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void randomizeParameters();
    void resetParameters();
    void setEasyMode (bool easy);

    ZaagForgeAudioProcessor& processor;
    std::unique_ptr<juce::LookAndFeel> lookAndFeel;
    struct Control
    {
        juce::Slider slider;
        juce::ComboBox choice;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> choiceAttachment;
        bool isChoice = false;
        bool advanced = false;
    };
    std::array<std::unique_ptr<Control>, 15> controls;
    std::array<juce::GroupComponent, 9> modules;
    std::array<juce::Label, 9> moduleNotes;
    juce::Label title, subtitle, footer;
    juce::TextButton easyButton { "EASY MODE" }, proButton { "PRO MODE" };
    juce::TextButton randomButton { "RANDOMIZE" }, resetButton { "RESET ALL" };
    bool easyMode = true;
    int animationFrame = 0;
    float smoothedOutput = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZaagForgeAudioProcessorEditor)
};
