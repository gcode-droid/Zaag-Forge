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
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void randomizeParameters();
    void resetParameters();
    void setEasyMode (bool easy);
    void applyTransitionOffset();
    void paintStartup (juce::Graphics&, float width, float height);
    void mouseUp (const juce::MouseEvent&) override;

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
    std::array<std::unique_ptr<Control>, 30> controls;
    std::array<juce::GroupComponent, 9> modules;
    std::array<juce::Label, 9> moduleNotes;
    juce::Label title, subtitle, footer;
    juce::TextButton easyButton { "EASY" }, proButton { "PRO" };
    juce::TextButton aboutCloseButton { "CLOSE" };
    juce::TextButton randomButton { "RANDOM" }, resetButton { "RESET" };
    juce::ToggleButton multibandToggle { "MB SAT" };
    std::array<juce::Label, 4> satBandLabels;
    std::array<juce::Slider, 4> satDriveSliders;
    std::array<float, 4> satBandLevels {};
    std::array<juce::ComboBox, 4> satTypeBoxes;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> satDriveAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>, 4> satTypeAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> satEnableAttachment;
    bool easyMode = true;
    bool startupComplete = false;
    bool aboutOpen = false;
    struct TransitionItem
    {
        juce::Image image;
        juce::Rectangle<int> bounds;
    };
    std::vector<TransitionItem> transitionItems;
    std::vector<TransitionItem> incomingTransitionItems;
    float transitionProgress = 1.0f;
    float transitionOffset = 0.0f;
    bool transitionActive = false;
    int startupFrame = 0;
    int animationFrame = 0;
    float smoothedOutput = 0.0f;

    // Embedded artwork loaded from the optional ZAAG LOOPA PNG asset pack.
    juce::Image backgroundImage, logoImage, gravediggerImage, chainTrimImage;
    juce::Image skullImage, angelLeftImage, angelRightImage;

    static constexpr int visualiserSize = 1024;
    std::array<float, visualiserSize> waveformData {};
    std::array<float, visualiserSize * 2> fftData {};
    std::array<float, 64> spectrumData {};
    std::array<float, 64> spectrumPeakHold {};
    juce::dsp::FFT visualiserFFT { 10 };
    juce::dsp::WindowingFunction<float> visualiserWindow
        { visualiserSize, juce::dsp::WindowingFunction<float>::hann, false };
    float visualiserPeak = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZaagForgeAudioProcessorEditor)
};
