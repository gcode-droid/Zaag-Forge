#pragma once
#include <JuceHeader.h>
#include "TimeShiftProcessor.h"

class TimeShiftAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit TimeShiftAudioProcessorEditor (TimeShiftAudioProcessor&);
    ~TimeShiftAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class TimeShiftLookAndFeel;
    class EnvelopeDisplay;

    struct RotaryControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    TimeShiftAudioProcessor& processor;
    std::unique_ptr<TimeShiftLookAndFeel> lookAndFeel;
    std::unique_ptr<EnvelopeDisplay> envelopeDisplay;
    std::array<std::unique_ptr<RotaryControl>, 9> controls;
    std::array<std::unique_ptr<RotaryControl>, 4> envelopeControls;

    juce::Label title, subtitle, timelineLabel, yearReadout, modeLabel, shapeLabel, envelopeTitle;
    juce::Slider yearSlider;
    juce::ComboBox modeChoice, shapeChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> yearAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> shapeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimeShiftAudioProcessorEditor)
};
