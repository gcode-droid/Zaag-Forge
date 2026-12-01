#include "PluginEditor.h"
#include <fstream>
#include <cstdlib>

namespace
{
void writeEditorDiagnostic (const juce::String& message)
{
    if (const auto* temp = std::getenv ("TEMP"))
    {
        std::ofstream log (juce::String (temp).toStdString() + "\\zaag_forge_editor_diag.txt",
                           std::ios::out | std::ios::app);
        if (log.is_open())
            log << message.toStdString() << std::endl;
    }
}
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    writeEditorDiagnostic ("Editor constructor: entered");
    setSize (720, 430);
    writeEditorDiagnostic ("Editor constructor: setSize complete");

    title.setText ("ZAAG FORGE", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (31.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xffff4b32));
    addAndMakeVisible (title);
    writeEditorDiagnostic ("Editor constructor: title complete");

    subtitle.setText ("RAWSTYLE KICK SYNTH  /  V1.0", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    subtitle.setColour (juce::Label::textColourId, juce::Colour (0xffa5a5ad));
    addAndMakeVisible (subtitle);
    writeEditorDiagnostic ("Editor constructor: subtitle complete");

    footer.setText ("MIDI IN  •  NOTE-TRIGGERED  •  BUILT TO HIT", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    footer.setColour (juce::Label::textColourId, juce::Colour (0xff777780));
    addAndMakeVisible (footer);
    writeEditorDiagnostic ("Editor constructor: footer complete");

    const std::array<const char*, 10> ids { "pitch", "drop", "punch", "decay", "tail", "grit", "fold", "sub", "tone", "output" };
    const std::array<const char*, 10> names { "PITCH", "PITCH DROP", "PUNCH", "DECAY", "TAIL", "GRIT", "FOLD", "SUB", "TONE", "OUTPUT" };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        writeEditorDiagnostic ("Control " + juce::String ((int) i) + ": begin");
        controls[i] = std::make_unique<Control>();
        auto& c = *controls[i];
        c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 20);
        c.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff4b32));
        c.slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff34343d));
        c.slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffb19f));
        c.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffeeeeef));
        c.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff202027));
        c.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff34343d));
        addAndMakeVisible (c.slider);
        writeEditorDiagnostic ("Control " + juce::String ((int) i) + ": slider complete");

        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setJustificationType (juce::Justification::centred);
        c.label.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        c.label.setColour (juce::Label::textColourId, juce::Colour (0xffc9c9cf));
        addAndMakeVisible (c.label);
        writeEditorDiagnostic ("Control " + juce::String ((int) i) + ": label complete");

        c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, ids[i], c.slider);
        writeEditorDiagnostic ("Control " + juce::String ((int) i) + ": attachment complete");
    }
    writeEditorDiagnostic ("Editor constructor: finished");
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    writeEditorDiagnostic ("Editor paint: entered");
    g.fillAll (juce::Colour (0xff111116));
    g.setColour (juce::Colour (0xff1c1c24));
    g.fillRoundedRectangle (16.0f, 16.0f, 688.0f, 398.0f, 12.0f);
    g.setColour (juce::Colour (0xffff4b32));
    g.fillRoundedRectangle (16.0f, 16.0f, 5.0f, 398.0f, 2.0f);
    g.setColour (juce::Colour (0xff34343d));
    g.drawLine (34.0f, 86.0f, 686.0f, 86.0f, 1.0f);
    g.drawLine (34.0f, 370.0f, 686.0f, 370.0f, 1.0f);
    g.setColour (juce::Colour (0x22ff4b32));
    g.fillEllipse (620.0f, 30.0f, 42.0f, 42.0f);
    g.setColour (juce::Colour (0xffff4b32));
    g.drawEllipse (620.0f, 30.0f, 42.0f, 42.0f, 1.5f);
    g.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold)));
    g.drawFittedText ("ZF", 620, 39, 42, 22, juce::Justification::centred, 1);
    writeEditorDiagnostic ("Editor paint: finished");
}

void ZaagForgeAudioProcessorEditor::resized()
{
    writeEditorDiagnostic ("Editor resized: entered");
    title.setBounds (36, 28, 360, 38);
    subtitle.setBounds (38, 63, 320, 17);
    footer.setBounds (36, 378, 640, 18);
    const int left = 34, top = 104, cellW = 130, cellH = 125, gap = 0;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int row = (int) i / 5;
        const int col = (int) i % 5;
        const int x = left + col * (cellW + gap);
        const int y = top + row * 132;
        controls[i]->label.setBounds (x, y, cellW, 18);
        controls[i]->slider.setBounds (x + 10, y + 18, cellW - 20, 106);
    }
    writeEditorDiagnostic ("Editor resized: finished");
}
