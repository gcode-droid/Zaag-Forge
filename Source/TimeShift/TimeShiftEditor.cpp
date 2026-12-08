#include "TimeShiftEditor.h"
#include <BinaryData.h>
#include <cmath>

namespace
{
const juce::Colour bg       (0xff0a1012);
const juce::Colour panel    (0xff121d20);
const juce::Colour line     (0xff526366);
const juce::Colour cyan     (0xff56d6d0);
const juce::Colour lime     (0xffb7f34a);
const juce::Colour amber    (0xffffb45e);
const juce::Colour text     (0xffdde7e4);
const juce::Colour muted    (0xff829496);

std::unique_ptr<juce::Drawable> loadSvg (const char* name)
{
    int dataSize = 0;
    if (const char* data = BinaryData::getNamedResource (name, dataSize))
    {
        auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (data, dataSize));
        if (xml != nullptr)
            return juce::Drawable::createFromSVG (*xml);
    }
    return {};
}

void drawAsset (juce::Graphics& g, const juce::Drawable* drawable,
                juce::Rectangle<float> bounds, bool stretch = false)
{
    if (drawable == nullptr)
        return;
    const auto placement = stretch ? juce::RectanglePlacement::stretchToFit
                                   : juce::RectanglePlacement::centred;
    drawable->drawWithin (g, bounds, placement, 1.0f);
}

void styleLabel (juce::Label& label, const juce::String& value, float size,
                 juce::Colour colour, juce::Justification justification = juce::Justification::centred)
{
    label.setText (value, juce::dontSendNotification);
    label.setFont (juce::Font (juce::FontOptions (size, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, colour);
    label.setJustificationType (justification);
}
}

class TimeShiftAudioProcessorEditor::TimeShiftLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TimeShiftLookAndFeel()
        : knob48 (loadSvg ("knob_48_svg")),
          knob64 (loadSvg ("knob_64_svg")),
          knob88 (loadSvg ("knob_88_svg")),
          faderCap (loadSvg ("fader_cap_svg"))
    {
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff101719));
        setColour (juce::Slider::textBoxOutlineColourId, line);
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff192528));
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, cyan);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float proportion, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        const float cx = x + w * 0.5f;
        const float cy = y + h * 0.43f;
        const float diameter = juce::jmin (w * 0.82f, h * 0.72f);
        const float radius = diameter * 0.5f;
        const float angle = startAngle + proportion * (endAngle - startAngle);
        const auto* asset = diameter >= 78.0f ? knob88.get() : (diameter >= 58.0f ? knob64.get() : knob48.get());

        g.setColour (juce::Colour (0x99000000));
        g.fillEllipse (cx - radius - 2.0f, cy - radius + 3.0f, diameter + 4.0f, diameter + 4.0f);
        if (asset != nullptr)
        {
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (angle, cx, cy));
            asset->drawWithin (g, { cx - radius, cy - radius, diameter, diameter },
                               juce::RectanglePlacement::stretchToFit, 1.0f);
            g.restoreState();
        }
        else
        {
            g.setColour (juce::Colour (0xff344346));
            g.fillEllipse (cx - radius, cy - radius, diameter, diameter);
            g.setColour (lime);
            g.drawLine (cx, cy, cx + std::sin (angle) * radius * 0.7f,
                        cy - std::cos (angle) * radius * 0.7f, 3.0f);
        }
        juce::Path arc;
        arc.addCentredArc (cx, cy, radius + 4.0f, radius + 4.0f, 0.0f,
                           startAngle, angle, true);
        g.setColour (cyan);
        g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                           float sliderPos, float minPos, float maxPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style == juce::Slider::LinearHorizontal)
        {
            const float cy = y + h * 0.5f;
            g.setColour (juce::Colour (0xff080e0f));
            g.fillRoundedRectangle ((float) x + 5.0f, cy - 4.0f, (float) w - 10.0f, 8.0f, 4.0f);
            g.setColour (cyan.withAlpha (0.72f));
            g.fillRoundedRectangle ((float) x + 5.0f, cy - 2.0f,
                                    juce::jmax (0.0f, sliderPos - ((float) x + 5.0f)), 4.0f, 2.0f);
            if (faderCap != nullptr)
                faderCap->drawWithin (g, { sliderPos - 28.0f, cy - 12.0f, 56.0f, 24.0f },
                                      juce::RectanglePlacement::stretchToFit, 1.0f);
            else
            {
                g.setColour (lime);
                g.fillRoundedRectangle (sliderPos - 8.0f, cy - 13.0f, 16.0f, 26.0f, 4.0f);
            }
            return;
        }
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, slider);
    }

private:
    std::unique_ptr<juce::Drawable> knob48, knob64, knob88, faderCap;
};

TimeShiftAudioProcessorEditor::TimeShiftAudioProcessorEditor (TimeShiftAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<TimeShiftLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    styleLabel (subtitle, "TEMPORAL SYNTHESIS SYSTEM  /  2000 — 2010", 10.0f, muted,
                juce::Justification::centredLeft);
    addAndMakeVisible (subtitle);

    styleLabel (timelineLabel, "TIME ENGINE  /  SELECT AN ERA", 11.0f, cyan,
                juce::Justification::centredLeft);
    addAndMakeVisible (timelineLabel);

    styleLabel (yearReadout, "2010.00", 24.0f, lime, juce::Justification::centredRight);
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

    styleLabel (modeLabel, "TIME MODE", 9.0f, muted);
    addAndMakeVisible (modeLabel);
    modeChoice.addItem ("CONTINUOUS", 1);
    modeChoice.addItem ("SNAPSHOT", 2);
    addAndMakeVisible (modeChoice);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        (processor.parameters, "mode", modeChoice);

    styleLabel (shapeLabel, "OSC SHAPE", 9.0f, muted);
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
        styleLabel (c.label, names[i], 9.0f, text);
        addAndMakeVisible (c.label);
        c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 17);
        c.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (c.slider);
        c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (processor.parameters, ids[i], c.slider);
    }

    const std::array<const char*, 4> envIds { "attack", "decay", "sustain", "release" };
    const std::array<const char*, 4> envNames { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
    for (size_t i = 0; i < envelopeControls.size(); ++i)
    {
        envelopeControls[i] = std::make_unique<RotaryControl>();
        auto& c = *envelopeControls[i];
        styleLabel (c.label, envNames[i], 9.0f, text);
        addAndMakeVisible (c.label);
        c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 17);
        c.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (c.slider);
        c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (processor.parameters, envIds[i], c.slider);
    }

    styleLabel (envelopeTitle, "AMP ENVELOPE  /  ADSR", 11.0f, lime,
                juce::Justification::centredLeft);
    addAndMakeVisible (envelopeTitle);
    setSize (1180, 860);
}

TimeShiftAudioProcessorEditor::~TimeShiftAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TimeShiftAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    drawAsset (g, loadSvg ("background_tile_svg").get(), getLocalBounds().toFloat(), true);

    // Re-load static vector assets for painting from the embedded BinaryData resource.
    auto wordmark = loadSvg ("wordmark_svg");
    auto panelShell = loadSvg ("panel_shell_svg");
    auto timeline = loadSvg ("timeline_2000_2010_svg");
    auto sectionHeader = loadSvg ("section_header_svg");
    auto waveform = loadSvg ("waveform_display_svg");

    drawAsset (g, wordmark.get(), { 26.0f, 15.0f, 430.0f, 94.0f }, true);

    g.setColour (line);
    g.drawRoundedRectangle (760.0f, 25.0f, 390.0f, 94.0f, 8.0f, 1.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (764.0f, 29.0f, 382.0f, 86.0f, 6.0f);
    drawAsset (g, waveform.get(), { 778.0f, 35.0f, 180.0f, 72.0f }, true);
    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("ERA CHARACTER", 970, 48, 155, 16, juce::Justification::centredLeft);
    g.setColour (cyan);
    g.drawText ("ANALOG  →  DIGITAL", 970, 69, 155, 18, juce::Justification::centredLeft);

    g.setColour (panel);
    g.fillRoundedRectangle (22.0f, 132.0f, 1136.0f, 158.0f, 8.0f);
    g.setColour (line);
    g.drawRoundedRectangle (22.0f, 132.0f, 1136.0f, 158.0f, 8.0f, 1.0f);
    g.setColour (lime);
    g.fillRect (22.0f, 132.0f, 3.0f, 158.0f);
    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("2000  /  EARLY DIGITAL", 48, 170, 190, 15, juce::Justification::centredLeft);
    g.drawText ("2010  /  MODERN WAVE", 930, 170, 190, 15, juce::Justification::centredRight);
    drawAsset (g, timeline.get(), { 48.0f, 195.0f, 1084.0f, 82.0f }, true);

    const std::array<juce::Rectangle<float>, 3> bays {{
        { 22.0f, 306.0f, 366.0f, 270.0f },
        { 407.0f, 306.0f, 366.0f, 270.0f },
        { 792.0f, 306.0f, 366.0f, 270.0f }
    }};
    const std::array<const char*, 3> headings {
        "OSCILLATOR ENGINE", "FILTER ENGINE", "ERA FX"
    };
    for (size_t i = 0; i < bays.size(); ++i)
    {
        drawAsset (g, panelShell.get(), bays[i], true);
        if (i == 0)
            drawAsset (g, sectionHeader.get(), { bays[i].getX() + 16.0f, bays[i].getY() + 12.0f,
                                                bays[i].getWidth() - 32.0f, 42.0f }, true);
        else
        {
            g.setColour (lime.withAlpha (0.85f));
            g.fillRect (bays[i].getX() + 16.0f, bays[i].getY() + 16.0f, bays[i].getWidth() - 32.0f, 2.0f);
            g.setColour (text);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            g.drawText (headings[i], bays[i].toNearestInt().withTrimmedTop (18).withHeight (30),
                        juce::Justification::centredLeft);
        }
    }

    // ADSR has its own full-width bay; the controls and their values stay inside it.
    g.setColour (panel);
    g.fillRoundedRectangle (22.0f, 594.0f, 1136.0f, 220.0f, 8.0f);
    g.setColour (line);
    g.drawRoundedRectangle (22.0f, 594.0f, 1136.0f, 220.0f, 8.0f, 1.0f);
    g.setColour (lime);
    g.fillRect (22.0f, 594.0f, 3.0f, 220.0f);
    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    g.drawText ("AMPLITUDE SHAPING  /  NOTE ON → NOTE OFF", 48, 626, 330, 15,
                juce::Justification::centredLeft);

    // Live envelope preview: curve is derived from the four exposed ADSR parameters.
    const float a = (float) processor.parameters.getRawParameterValue ("attack")->load();
    const float d = (float) processor.parameters.getRawParameterValue ("decay")->load();
    const float s = (float) processor.parameters.getRawParameterValue ("sustain")->load();
    const float r = (float) processor.parameters.getRawParameterValue ("release")->load();
    const juce::Rectangle<float> graph (48.0f, 650.0f, 470.0f, 128.0f);
    g.setColour (juce::Colour (0xff080e0f));
    g.fillRoundedRectangle (graph, 5.0f);
    g.setColour (line.withAlpha (0.7f));
    g.drawRoundedRectangle (graph, 5.0f, 1.0f);
    g.setColour (muted.withAlpha (0.35f));
    g.drawLine (graph.getX() + 8.0f, graph.getBottom() - 14.0f,
                graph.getRight() - 8.0f, graph.getBottom() - 14.0f, 1.0f);
    const float x0 = graph.getX() + 12.0f, y0 = graph.getBottom() - 14.0f;
    const float usableW = graph.getWidth() - 24.0f, usableH = graph.getHeight() - 28.0f;
    const float attackX = x0 + usableW * 0.22f * juce::jlimit (0.0f, 1.0f, a / 2.0f);
    const float decayX = attackX + usableW * 0.25f * juce::jlimit (0.0f, 1.0f, d / 2.0f);
    const float releaseX = graph.getRight() - 14.0f;
    juce::Path env;
    env.startNewSubPath (x0, y0);
    env.lineTo (attackX, graph.getY() + 14.0f);
    env.lineTo (decayX, y0 - usableH * s);
    env.lineTo (releaseX - usableW * 0.18f, y0 - usableH * s);
    env.lineTo (releaseX, y0);
    g.setColour (cyan);
    g.strokePath (env, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour (lime);
    for (auto point : { juce::Point<float> (attackX, graph.getY() + 14.0f),
                        juce::Point<float> (decayX, y0 - usableH * s),
                        juce::Point<float> (releaseX, y0) })
        g.fillEllipse (point.x - 3.0f, point.y - 3.0f, 6.0f, 6.0f);

    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (8.5f)));
    g.drawText ("TIME//SHIFT  •  FORGE AUDIO  •  VST3", 24, 834, 1132, 14,
                juce::Justification::centred);
}

void TimeShiftAudioProcessorEditor::resized()
{
    subtitle.setBounds (34, 102, 470, 16);
    modeLabel.setBounds (970, 36, 150, 14);
    modeChoice.setBounds (970, 52, 164, 25);
    shapeLabel.setBounds (970, 80, 150, 14);
    shapeChoice.setBounds (970, 94, 164, 25);

    timelineLabel.setBounds (46, 143, 360, 18);
    yearReadout.setBounds (980, 139, 150, 32);
    yearSlider.setBounds (62, 215, 1056, 42);

    const int bayX[3] = { 34, 419, 804 };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int bay = (int) i / 3;
        const int col = (int) i % 3;
        const int x = bayX[bay] + 8 + col * 112;
        controls[i]->label.setBounds (x, 366, 106, 18);
        controls[i]->slider.setBounds (x, 382, 106, 166);
    }

    envelopeTitle.setBounds (48, 606, 360, 18);
    const int envStartX = 570;
    for (size_t i = 0; i < envelopeControls.size(); ++i)
    {
        const int x = envStartX + (int) i * 142;
        envelopeControls[i]->label.setBounds (x, 634, 128, 18);
        envelopeControls[i]->slider.setBounds (x, 650, 128, 150);
    }
}
