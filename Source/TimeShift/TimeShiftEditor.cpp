#include "TimeShiftEditor.h"
#include <cmath>

namespace
{
const juce::Colour bg       (0xff0a1012);
const juce::Colour panel    (0xff121d20);
const juce::Colour panel2   (0xff19282b);
const juce::Colour line     (0xff355157);
const juce::Colour cyan     (0xff54d9d2);
const juce::Colour lime     (0xffc7ef69);
const juce::Colour amber    (0xffffb45e);
const juce::Colour text     (0xffdce9e4);
const juce::Colour muted    (0xff829b9b);
}

class TimeShiftAudioProcessorEditor::TimeShiftLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TimeShiftLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, bg);
        setColour (juce::Slider::textBoxOutlineColourId, line);
        setColour (juce::ComboBox::backgroundColourId, panel2);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, cyan);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float proportion, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        const float cx = x + w * 0.5f;
        const float cy = y + h * 0.48f;
        const float radius = juce::jmin (w, h) * 0.34f;
        const float angle = startAngle + proportion * (endAngle - startAngle);

        g.setColour (juce::Colour (0x88000000));
        g.fillEllipse (cx - radius - 2.0f, cy - radius + 3.0f,
                       (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff41575a), cx - radius, cy - radius,
                                                 juce::Colour (0xff10191b), cx + radius, cy + radius, false));
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (line);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);

        const float arcRadius = radius + 5.0f;
        juce::Path arc;
        arc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                           startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff263a3d));
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        juce::Path active;
        active.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                              startAngle, angle, true);
        g.setColour (cyan);
        g.strokePath (active, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));

        g.setColour (juce::Colour (0xff9db2ae));
        g.drawLine (cx, cy, cx + std::cos (angle) * radius * 0.68f,
                    cy + std::sin (angle) * radius * 0.68f, 2.5f);
        g.setColour (lime);
        g.fillEllipse (cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                           float sliderPos, float minPos, float maxPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style == juce::Slider::LinearHorizontal)
        {
            const float cy = y + h * 0.5f;
            const float left = (float) x + 5.0f;
            const float right = (float) (x + w - 5);
            g.setColour (juce::Colour (0xff25383b));
            g.fillRoundedRectangle (left, cy - 4.0f, right - left, 8.0f, 4.0f);
            g.setColour (cyan);
            g.fillRoundedRectangle (left, cy - 2.0f, juce::jmax (0.0f, sliderPos - left), 4.0f, 2.0f);
            g.setColour (lime);
            g.fillRoundedRectangle (sliderPos - 7.0f, cy - 14.0f, 14.0f, 28.0f, 4.0f);
            g.setColour (juce::Colour (0xfff0ffd0));
            g.drawRoundedRectangle (sliderPos - 7.0f, cy - 14.0f, 14.0f, 28.0f, 4.0f, 1.0f);
            return;
        }
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, slider);
    }
};

TimeShiftAudioProcessorEditor::TimeShiftAudioProcessorEditor (TimeShiftAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<TimeShiftLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    title.setText ("TIME//SHIFT", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (31.0f).withName ("Arial").withStyle ("Bold")));
    title.setColour (juce::Label::textColourId, text);
    addAndMakeVisible (title);

    subtitle.setText ("TEMPORAL SYNTHESIS SYSTEM     /     2000 — 2010", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (10.0f).withName ("Arial").withStyle ("Bold")));
    subtitle.setColour (juce::Label::textColourId, muted);
    addAndMakeVisible (subtitle);

    timelineLabel.setText ("TIME ENGINE  /  SELECT AN ERA", juce::dontSendNotification);
    timelineLabel.setFont (juce::Font (juce::FontOptions (11.0f).withName ("Arial").withStyle ("Bold")));
    timelineLabel.setColour (juce::Label::textColourId, cyan);
    addAndMakeVisible (timelineLabel);

    yearReadout.setText ("2010", juce::dontSendNotification);
    yearReadout.setFont (juce::Font (juce::FontOptions (25.0f).withName ("Arial").withStyle ("Bold")));
    yearReadout.setColour (juce::Label::textColourId, lime);
    yearReadout.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (yearReadout);

    yearSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    yearSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    yearSlider.setRange (2000.0, 2010.0, 0.01);
    yearSlider.setValue (2010.0, juce::dontSendNotification);
    addAndMakeVisible (yearSlider);
    yearAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
        (processor.parameters, "year", yearSlider);
    yearSlider.onValueChange = [this]
    {
        yearReadout.setText (juce::String (yearSlider.getValue(), 2), juce::dontSendNotification);
    };

    modeLabel.setText ("TIME MODE", juce::dontSendNotification);
    modeLabel.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial").withStyle ("Bold")));
    modeLabel.setColour (juce::Label::textColourId, muted);
    addAndMakeVisible (modeLabel);
    modeChoice.addItem ("CONTINUOUS", 1);
    modeChoice.addItem ("SNAPSHOT", 2);
    addAndMakeVisible (modeChoice);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        (processor.parameters, "mode", modeChoice);

    shapeLabel.setText ("OSC SHAPE", juce::dontSendNotification);
    shapeLabel.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial").withStyle ("Bold")));
    shapeLabel.setColour (juce::Label::textColourId, muted);
    addAndMakeVisible (shapeLabel);
    shapeChoice.addItem ("SINE", 1);
    shapeChoice.addItem ("SAW", 2);
    shapeChoice.addItem ("SQUARE", 3);
    shapeChoice.addItem ("TRIANGLE", 4);
    addAndMakeVisible (shapeChoice);
    shapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        (processor.parameters, "shape", shapeChoice);

    const std::array<const char*, 9> ids {
        "depth", "unison", "detune", "cutoff", "resonance",
        "drive", "width", "reverb", "output"
    };
    const std::array<const char*, 9> names {
        "ERA DEPTH", "UNISON", "DETUNE", "CUTOFF", "RESONANCE",
        "DRIVE", "STEREO WIDTH", "REVERB", "OUTPUT"
    };

    for (size_t i = 0; i < controls.size(); ++i)
    {
        controls[i] = std::make_unique<RotaryControl>();
        auto& c = *controls[i];
        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setFont (juce::Font (juce::FontOptions (10.0f).withName ("Arial").withStyle ("Bold")));
        c.label.setColour (juce::Label::textColourId, text);
        c.label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (c.label);

        c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
        c.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (c.slider);
        c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (processor.parameters, ids[i], c.slider);
    }

    setSize (1080, 690);
}

TimeShiftAudioProcessorEditor::~TimeShiftAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TimeShiftAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    juce::ColourGradient background (juce::Colour (0xff18272a), 0.0f, 0.0f,
                                     juce::Colour (0xff080d0f), 0.0f, (float) getHeight(), false);
    g.setGradientFill (background);
    g.fillAll();

    g.setColour (line);
    g.drawRoundedRectangle (12.0f, 12.0f, (float) getWidth() - 24.0f,
                            (float) getHeight() - 24.0f, 8.0f, 1.2f);

    // Header and time-engine panel.
    g.setColour (panel);
    g.fillRoundedRectangle (24.0f, 94.0f, 1032.0f, 166.0f, 7.0f);
    g.setColour (line);
    g.drawRoundedRectangle (24.0f, 94.0f, 1032.0f, 166.0f, 7.0f, 1.0f);
    g.setColour (cyan);
    g.fillRect (24.0f, 94.0f, 3.0f, 166.0f);

    const float trackLeft = 64.0f;
    const float trackRight = 1012.0f;
    const float trackY = 218.0f;
    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial")));
    for (int year = 2000; year <= 2010; ++year)
    {
        const float x = trackLeft + (trackRight - trackLeft) * (float) (year - 2000) / 10.0f;
        g.drawLine (x, trackY + 13.0f, x, trackY + 21.0f, 1.0f);
        g.drawFittedText (juce::String (year), (int) x - 22, 238, 44, 13,
                          juce::Justification::centred, 1);
    }

    // Three modular bays.
    const std::array<juce::Rectangle<float>, 3> bays {{
        { 24.0f, 278.0f, 334.0f, 378.0f },
        { 373.0f, 278.0f, 334.0f, 378.0f },
        { 722.0f, 278.0f, 334.0f, 378.0f }
    }};
    const std::array<const char*, 3> headings {
        "OSCILLATOR ENGINE", "FILTER ENGINE", "ERA FX"
    };
    for (size_t i = 0; i < bays.size(); ++i)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (bays[i], 7.0f);
        g.setColour (line);
        g.drawRoundedRectangle (bays[i], 7.0f, 1.0f);
        g.setColour (i == 0 ? cyan : (i == 1 ? lime : amber));
        g.fillRect (bays[i].getX(), bays[i].getY(), bays[i].getWidth(), 3.0f);
        g.setColour (text);
        g.setFont (juce::Font (juce::FontOptions (11.0f).withName ("Arial").withStyle ("Bold")));
        g.drawText (headings[i], bays[i].toNearestInt().withHeight (28).translated (14, 8),
                    juce::Justification::centredLeft);
    }

    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial")));
    g.drawText ("2000  /  EARLY DIGITAL", 48, 116, 190, 15, juce::Justification::centredLeft);
    g.drawText ("2010  /  MODERN WAVE", 830, 116, 190, 15, juce::Justification::centredRight);
    g.setColour (juce::Colour (0x3354d9d2));
    g.drawLine (48.0f, 147.0f, 1028.0f, 147.0f, 1.0f);

    // Small signal trace, deliberately drawn rather than faked as a static screenshot.
    juce::Path wave;
    for (int i = 0; i <= 160; ++i)
    {
        const float x = 48.0f + (float) i * 6.1f;
        const float t = (float) i / 160.0f;
        const float amp = 5.0f + 6.0f * t;
        const float y = 174.0f + std::sin (t * juce::MathConstants<float>::twoPi * 5.0f)
                                  * std::sin (t * juce::MathConstants<float>::pi) * amp;
        if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
    }
    g.setColour (juce::Colour (0xff28585b));
    g.strokePath (wave, juce::PathStrokeType (1.4f));
    g.setColour (cyan);
    g.fillEllipse (1023.0f, 170.0f, 6.0f, 6.0f);

    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (8.5f).withName ("Arial")));
    g.drawText ("TIME//SHIFT  •  TEMPORAL SYNTHESIS  •  FORGE AUDIO",
                28, getHeight() - 24, getWidth() - 56, 12, juce::Justification::centred);
}

void TimeShiftAudioProcessorEditor::resized()
{
    title.setBounds (30, 22, 420, 42);
    subtitle.setBounds (34, 62, 480, 18);
    timelineLabel.setBounds (46, 103, 330, 18);
    yearReadout.setBounds (880, 101, 140, 32);
    yearSlider.setBounds (54, 184, 968, 34);

    modeLabel.setBounds (600, 31, 90, 14);
    modeChoice.setBounds (600, 47, 150, 27);
    shapeLabel.setBounds (780, 31, 90, 14);
    shapeChoice.setBounds (780, 47, 150, 27);

    // Each bay receives three controls; labels remain directly above their knobs.
    const int bayX[3] = { 34, 383, 732 };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int bay = (int) i / 3;
        const int col = (int) i % 3;
        const int x = bayX[bay] + 12 + col * 103;
        controls[i]->label.setBounds (x, 330, 98, 18);
        controls[i]->slider.setBounds (x, 348, 98, 132);
    }
}
