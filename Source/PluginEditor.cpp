#include "PluginEditor.h"
#include <fstream>
#include <cstdlib>

namespace
{
const juce::Colour ink       (0xff080a05);
const juce::Colour panel     (0xff14180b);
const juce::Colour panelHi   (0xff202711);
const juce::Colour acid      (0xffc8ff00);
const juce::Colour acidDim   (0xff789900);
const juce::Colour paper     (0xffe7f5bd);

void writeEditorDiagnostic (const juce::String& message)
{
    if (const auto* path = std::getenv ("ZAAG_DIAG_PATH"))
    {
        std::ofstream log (path, std::ios::out | std::ios::app);
        if (log.is_open())
            log << message.toStdString() << std::endl;
    }
}

class GraveyardLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    GraveyardLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, paper);
        setColour (juce::Slider::textBoxBackgroundColourId, ink);
        setColour (juce::Slider::textBoxOutlineColourId, acidDim);
        setColour (juce::ComboBox::backgroundColourId, ink);
        setColour (juce::ComboBox::textColourId, acid);
        setColour (juce::ComboBox::outlineColourId, acidDim);
        setColour (juce::ComboBox::arrowColourId, acid);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider&) override
    {
        const float cx = x + width * 0.5f;
        const float cy = y + height * 0.49f;
        const float r = juce::jmin (width * 0.34f, height * 0.39f);
        const float top = cy - r * 0.92f;

        // A pointed, old-fashioned gravestone silhouette.
        juce::Path stone;
        stone.startNewSubPath (cx, top);
        stone.lineTo (cx + r * 0.70f, top + r * 0.42f);
        stone.lineTo (cx + r * 0.70f, cy + r * 0.72f);
        stone.quadraticTo (cx + r * 0.70f, cy + r * 0.91f, cx + r * 0.49f, cy + r * 0.91f);
        stone.lineTo (cx - r * 0.49f, cy + r * 0.91f);
        stone.quadraticTo (cx - r * 0.70f, cy + r * 0.91f, cx - r * 0.70f, cy + r * 0.72f);
        stone.lineTo (cx - r * 0.70f, top + r * 0.42f);
        stone.closeSubPath();

        g.setColour (juce::Colour (0xff050703));
        g.fillPath (stone, juce::AffineTransform::translation (0.0f, 3.0f));
        g.setColour (acid);
        g.strokePath (stone, juce::PathStrokeType (2.0f));

        juce::Path inset;
        inset.startNewSubPath (cx, top + r * 0.22f);
        inset.lineTo (cx + r * 0.48f, top + r * 0.52f);
        inset.lineTo (cx + r * 0.48f, cy + r * 0.66f);
        inset.lineTo (cx - r * 0.48f, cy + r * 0.66f);
        inset.lineTo (cx - r * 0.48f, top + r * 0.52f);
        inset.closeSubPath();
        g.setColour (panelHi);
        g.fillPath (inset);
        g.setColour (acidDim);
        g.strokePath (inset, juce::PathStrokeType (1.0f));

        // Engraved radial scale and a bright pointer.
        const float start = juce::MathConstants<float>::pi * 1.18f;
        const float end = juce::MathConstants<float>::pi * 2.82f;
        const float angle = start + sliderPos * (end - start);
        const float markerR = r * 0.56f;
        g.setColour (acidDim);
        for (int i = 0; i <= 10; ++i)
        {
            const float a = start + (end - start) * (float) i / 10.0f;
            const float inner = r * 0.78f;
            const float outer = r * 0.88f;
            g.drawLine (cx + std::cos (a) * inner, cy + std::sin (a) * inner,
                        cx + std::cos (a) * outer, cy + std::sin (a) * outer, 1.2f);
        }
        g.setColour (acid);
        g.drawLine (cx, cy + r * 0.18f,
                    cx + std::cos (angle - juce::MathConstants<float>::halfPi) * markerR,
                    cy + std::sin (angle - juce::MathConstants<float>::halfPi) * markerR, 3.0f);
        g.fillEllipse (cx - 3.0f, cy + r * 0.12f, 6.0f, 6.0f);

        g.setColour (juce::Colour (0x667b9900));
        g.drawFittedText ("RIP", (int) (cx - r * 0.34f), (int) (cy + r * 0.38f),
                          (int) (r * 0.68f), 13, juce::Justification::centred, 1);
    }
};
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    writeEditorDiagnostic ("Editor constructor: entered");
    lookAndFeel = std::make_unique<GraveyardLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    title.setText ("ZAAG FORGE", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions ("Old English Text MT", 34.0f,
                                                   juce::Font::bold | juce::Font::italic)));
    title.setColour (juce::Label::textColourId, acid);
    addAndMakeVisible (title);

    subtitle.setText ("DUAL OSCILLATOR  /  FM SYNTH  /  SIX FEET UNDER", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions ("Arial", 10.5f, juce::Font::bold)));
    subtitle.setColour (juce::Label::textColourId, paper);
    addAndMakeVisible (subtitle);

    footer.setText ("MIDI IN  •  NOTE-TRIGGERED  •  BUILT TO HIT FROM BEYOND", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions ("Arial", 9.5f, juce::Font::bold)));
    footer.setColour (juce::Label::textColourId, acidDim);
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
        c.label.setFont (juce::Font (juce::FontOptions ("Arial", 10.0f, juce::Font::bold)));
        c.label.setColour (juce::Label::textColourId, paper);
        addAndMakeVisible (c.label);

        c.isChoice = (i == 10 || i == 11);
        if (c.isChoice)
        {
            c.choice.addItem ("SINE", 1);
            c.choice.addItem ("SAW", 2);
            c.choice.addItem ("SQUARE", 3);
            c.choice.addItem ("TRIANGLE", 4);
            addAndMakeVisible (c.choice);
            c.choiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.parameters, ids[i], c.choice);
        }
        else
        {
            c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
            addAndMakeVisible (c.slider);
            c.sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, ids[i], c.slider);
        }
    }

    setSize (900, 590);
    writeEditorDiagnostic ("Editor constructor: finished");
}

ZaagForgeAudioProcessorEditor::~ZaagForgeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ink);

    // Distressed yellow-black cemetery poster treatment.
    g.setColour (panel);
    g.fillRoundedRectangle (16.0f, 16.0f, 868.0f, 558.0f, 5.0f);
    g.setColour (acid);
    g.drawRect (16.0f, 16.0f, 868.0f, 558.0f, 2.0f);
    g.drawRect (23.0f, 23.0f, 854.0f, 544.0f, 1.0f);

    g.setColour (acid);
    g.drawLine (34.0f, 91.0f, 866.0f, 91.0f, 1.5f);
    g.drawLine (34.0f, 535.0f, 866.0f, 535.0f, 1.0f);

    // Small cemetery skyline silhouettes in the header and footer.
    for (int i = 0; i < 8; ++i)
    {
        const float bx = 620.0f + (float) i * 30.0f;
        const float by = 42.0f + (float) ((i % 3) * 5);
        juce::Path grave;
        grave.startNewSubPath (bx, by + 15.0f);
        grave.lineTo (bx + 9.0f, by + 6.0f);
        grave.lineTo (bx + 18.0f, by + 15.0f);
        grave.lineTo (bx + 18.0f, by + 34.0f);
        grave.lineTo (bx, by + 34.0f);
        grave.closeSubPath();
        g.setColour (i % 2 == 0 ? juce::Colour (0xff27320d) : juce::Colour (0xff1d260a));
        g.fillPath (grave);
        g.setColour (acidDim);
        g.strokePath (grave, juce::PathStrokeType (0.8f));
    }

    g.setColour (acid);
    g.setFont (juce::Font (juce::FontOptions ("Arial", 17.0f, juce::Font::bold)));
    g.drawFittedText ("IV", 820, 45, 38, 30, juce::Justification::centred, 1);
}

void ZaagForgeAudioProcessorEditor::resized()
{
    title.setBounds (36, 25, 480, 43);
    subtitle.setBounds (39, 66, 500, 17);
    footer.setBounds (36, 544, 700, 18);

    const int left = 32, top = 99, cellW = 166, rowStep = 143;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int row = (int) i / 5;
        const int col = (int) i % 5;
        const int x = left + col * cellW;
        const int y = top + row * rowStep;
        auto& c = *controls[i];
        c.label.setBounds (x, y, cellW, 18);
        if (c.isChoice)
            c.choice.setBounds (x + 18, y + 43, cellW - 36, 29);
        else
            c.slider.setBounds (x + 10, y + 17, cellW - 20, 116);
    }
}
