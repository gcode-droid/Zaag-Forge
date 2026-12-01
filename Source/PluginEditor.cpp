#include "PluginEditor.h"
#include <fstream>
#include <cstdlib>

namespace
{
void writeEditorDiagnostic (const juce::String& message)
{
    if (const auto* path = std::getenv ("ZAAG_DIAG_PATH"))
    {
        std::ofstream log (path, std::ios::out | std::ios::app);
        if (log.is_open())
            log << message.toStdString() << std::endl;
    }
}
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    writeEditorDiagnostic ("Editor constructor: entered");
    title.setText ("ZAAG FORGE", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (31.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xffff4b32));
    addAndMakeVisible (title);

    subtitle.setText ("DUAL OSCILLATOR  /  FM SYNTH", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    subtitle.setColour (juce::Label::textColourId, juce::Colour (0xffa5a5ad));
    addAndMakeVisible (subtitle);

    footer.setText ("MIDI IN  •  NOTE-TRIGGERED  •  BUILT TO HIT", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    footer.setColour (juce::Label::textColourId, juce::Colour (0xff777780));
    addAndMakeVisible (footer);

    const std::array<const char*, 15> ids {
        "pitch", "drop", "punch", "decay", "tail",
        "grit", "fold", "sub", "tone", "output",
        "osc1_wave", "osc2_wave", "osc2_tune", "osc2_level", "fm_amount"
    };
    const std::array<const char*, 15> names {
        "PITCH", "PITCH DROP", "PUNCH", "DECAY", "TAIL",
        "GRIT", "FOLD", "SUB", "TONE", "OUTPUT",
        "OSC 1 WAVE", "OSC 2 WAVE", "OSC 2 TUNE", "OSC 2 LEVEL", "FM AMOUNT"
    };

    for (size_t i = 0; i < controls.size(); ++i)
    {
        controls[i] = std::make_unique<Control>();
        auto& c = *controls[i];
        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setJustificationType (juce::Justification::centred);
        c.label.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        c.label.setColour (juce::Label::textColourId, juce::Colour (0xffc9c9cf));
        addAndMakeVisible (c.label);

        c.isChoice = (i == 10 || i == 11);
        if (c.isChoice)
        {
            c.choice.addItem ("SINE", 1);
            c.choice.addItem ("SAW", 2);
            c.choice.addItem ("SQUARE", 3);
            c.choice.addItem ("TRIANGLE", 4);
            c.choice.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff202027));
            c.choice.setColour (juce::ComboBox::textColourId, juce::Colour (0xffeeeeef));
            c.choice.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff34343d));
            addAndMakeVisible (c.choice);
            c.choiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.parameters, ids[i], c.choice);
        }
        else
        {
            c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 20);
            c.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff4b32));
            c.slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff34343d));
            c.slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffb19f));
            c.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffeeeeef));
            c.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff202027));
            c.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff34343d));
            addAndMakeVisible (c.slider);
            c.sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, ids[i], c.slider);
        }
    }

    setSize (900, 590);
    writeEditorDiagnostic ("Editor constructor: finished");
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111116));
    g.setColour (juce::Colour (0xff1c1c24));
    g.fillRoundedRectangle (16.0f, 16.0f, 868.0f, 558.0f, 12.0f);
    g.setColour (juce::Colour (0xffff4b32));
    g.fillRoundedRectangle (16.0f, 16.0f, 5.0f, 558.0f, 2.0f);
    g.setColour (juce::Colour (0xff34343d));
    g.drawLine (34.0f, 86.0f, 866.0f, 86.0f, 1.0f);
    g.drawLine (34.0f, 535.0f, 866.0f, 535.0f, 1.0f);
    g.setColour (juce::Colour (0x22ff4b32));
    g.fillEllipse (800.0f, 30.0f, 42.0f, 42.0f);
    g.setColour (juce::Colour (0xffff4b32));
    g.drawEllipse (800.0f, 30.0f, 42.0f, 42.0f, 1.5f);
    g.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold)));
    g.drawFittedText ("ZF", 800, 39, 42, 22, juce::Justification::centred, 1);
}

void ZaagForgeAudioProcessorEditor::resized()
{
    title.setBounds (36, 28, 420, 38);
    subtitle.setBounds (38, 63, 360, 17);
    footer.setBounds (36, 544, 640, 18);

    const int left = 32, top = 100, cellW = 166, rowStep = 143;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int row = (int) i / 5;
        const int col = (int) i % 5;
        const int x = left + col * cellW;
        const int y = top + row * rowStep;
        auto& c = *controls[i];
        c.label.setBounds (x, y, cellW, 18);
        if (c.isChoice)
            c.choice.setBounds (x + 18, y + 38, cellW - 36, 30);
        else
            c.slider.setBounds (x + 10, y + 18, cellW - 20, 112);
    }
}
