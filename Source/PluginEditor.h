#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ZaagForgeAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor&);
    ~ZaagForgeAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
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
    };
    std::array<std::unique_ptr<Control>, 15> controls;
    juce::Label title, subtitle, footer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZaagForgeAudioProcessorEditor)
};
