#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour ink       (0xff080a05);
const juce::Colour panel     (0xff14180b);
const juce::Colour panelHi   (0xff202711);
const juce::Colour acid      (0xffd5ff00);
const juce::Colour acidDim   (0xff789900);
const juce::Colour paper     (0xffe7f5bd);
const std::array<const char*, 9> moduleNames {
    "KICK GENERATOR", "PITCH ENVELOPE", "DISTORTION",
    "ZAAG ENGINE", "FORMANT", "NOISE GENERATOR",
    "TRANSIENT DESIGNER", "EQ", "COMPRESSOR"
};
const std::array<const char*, 9> moduleNotes {
    "Oscillator pitch, body and decay",
    "Pitch-drop envelope control",
    "Drive and wavefold distortion",
    "Tail level and FM modulation",
    "Formant stage — DSP to be added",
    "Sub oscillator; noise stage planned",
    "Punch shaping from kick envelope",
    "Tone low-pass filter",
    "Master gain; compressor planned"
};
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
        setColour (juce::TextButton::buttonColourId, panelHi);
        setColour (juce::TextButton::buttonOnColourId, acidDim);
        setColour (juce::TextButton::textColourOffId, acid);
        setColour (juce::TextButton::textColourOnId, ink);
        setColour (juce::GroupComponent::outlineColourId, acidDim);
        setColour (juce::GroupComponent::textColourId, acid);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider&) override
    {
        const float cx = x + width * 0.5f, cy = y + height * 0.49f;
        const float r = juce::jmin (width * 0.34f, height * 0.39f);
        const float top = cy - r * 0.92f;
        juce::Path stone;
        stone.startNewSubPath (cx, top);
        stone.lineTo (cx + r * 0.70f, top + r * 0.42f);
        stone.lineTo (cx + r * 0.70f, cy + r * 0.72f);
        stone.quadraticTo (cx + r * 0.70f, cy + r * 0.91f, cx + r * 0.49f, cy + r * 0.91f);
        stone.lineTo (cx - r * 0.49f, cy + r * 0.91f);
        stone.quadraticTo (cx - r * 0.70f, cy + r * 0.91f, cx - r * 0.70f, cy + r * 0.72f);
        stone.lineTo (cx - r * 0.70f, top + r * 0.42f);
        stone.closeSubPath();
        g.setColour (juce::Colour (0xff030402));
        g.fillPath (stone, juce::AffineTransform::translation (0.0f, 3.0f));
        g.setColour (acid);
        g.fillPath (stone);
        g.setColour (juce::Colour (0xff18200a));
        juce::Path inset;
        inset.addRoundedRectangle (cx - r * 0.43f, cy - r * 0.05f, r * 0.86f, r * 0.76f, 3.0f);
        g.fillPath (inset);
        g.setColour (acidDim);
        g.strokePath (stone, juce::PathStrokeType (1.6f));
        const float angle = juce::MathConstants<float>::pi * (1.18f + sliderPos * 1.64f);
        g.setColour (acid);
        g.drawLine (cx, cy + r * 0.15f, cx + std::cos (angle) * r * 0.52f,
                    cy + std::sin (angle) * r * 0.52f, 3.0f);
        g.setColour (paper.withAlpha (0.45f));
        g.setFont (juce::Font (juce::FontOptions (8.0f, juce::Font::bold).withName ("Arial")));
        g.drawFittedText ("RIP", (int) (cx-r*.25f), (int) (cy+r*.40f), (int)(r*.5f), 12,
                          juce::Justification::centred, 1);
    }
};
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<GraveyardLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    title.setText ("ZAAG LOOPA", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (42.0f,
                                                   juce::Font::bold | juce::Font::italic).withName ("Old English Text MT")));
    title.setColour (juce::Label::textColourId, acid);
    addAndMakeVisible (title);
    subtitle.setText ("MODULAR ZAAG KICK CONSTRUCTOR  /  SIX FEET UNDER", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold).withName ("Arial")));
    subtitle.setColour (juce::Label::textColourId, paper);
    addAndMakeVisible (subtitle);
    footer.setText ("MIDI IN  •  NOTE-TRIGGERED  •  BUILT TO HIT FROM BEYOND", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold).withName ("Arial")));
    footer.setColour (juce::Label::textColourId, acidDim);
    addAndMakeVisible (footer);

    const std::array<const char*, 15> ids {
        "pitch", "drop", "punch", "decay", "tail", "grit", "fold", "sub", "tone", "output",
        "osc1_wave", "osc2_wave", "osc2_tune", "osc2_level", "fm_amount"
    };
    const std::array<const char*, 15> names {
        "PITCH", "PITCH DROP", "PUNCH", "DECAY", "TAIL", "DRIVE", "FOLD", "SUB",
        "TONE", "MASTER", "OSC 1 WAVE", "OSC 2 WAVE", "OSC 2 TUNE", "OSC 2 LEVEL", "FM AMOUNT"
    };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        controls[i] = std::make_unique<Control>();
        auto& c = *controls[i];
        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setJustificationType (juce::Justification::centred);
        c.label.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold).withName ("Arial")));
        c.label.setColour (juce::Label::textColourId, paper);
        addAndMakeVisible (c.label);
        c.isChoice = (i == 10 || i == 11);
        c.advanced = (i >= 10);
        if (c.isChoice)
        {
            c.choice.addItem ("SINE", 1); c.choice.addItem ("SAW", 2);
            c.choice.addItem ("SQUARE", 3); c.choice.addItem ("TRIANGLE", 4);
            addAndMakeVisible (c.choice);
            c.choiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
                (processor.parameters, ids[i], c.choice);
        }
        else
        {
            c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
            addAndMakeVisible (c.slider);
            c.sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                (processor.parameters, ids[i], c.slider);
        }
    }

    for (size_t i = 0; i < modules.size(); ++i)
    {
        modules[i].setText (moduleNames[i]);
        addAndMakeVisible (modules[i]);
        moduleNotes[i].setText (::moduleNotes[i], juce::dontSendNotification);
        moduleNotes[i].setJustificationType (juce::Justification::centred);
        moduleNotes[i].setFont (juce::Font (juce::FontOptions (10.0f).withName ("Arial")));
        moduleNotes[i].setColour (juce::Label::textColourId, acidDim);
        addAndMakeVisible (moduleNotes[i]);
    }
    easyButton.setClickingTogglesState (false);
    proButton.setClickingTogglesState (false);
    easyButton.onClick = [this] { setEasyMode (true); };
    proButton.onClick = [this] { setEasyMode (false); };
    randomButton.onClick = [this] { randomizeParameters(); };
    resetButton.onClick = [this] { resetParameters(); };
    addAndMakeVisible (easyButton); addAndMakeVisible (proButton);
    addAndMakeVisible (randomButton); addAndMakeVisible (resetButton);
    setSize (1260, 900);
    setEasyMode (true);
    startTimerHz (24);
}

ZaagForgeAudioProcessorEditor::~ZaagForgeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ZaagForgeAudioProcessorEditor::setEasyMode (bool easy)
{
    easyMode = easy;
    easyButton.setToggleState (easy, juce::dontSendNotification);
    proButton.setToggleState (!easy, juce::dontSendNotification);
    for (auto& c : controls)
    {
        const bool visible = !easy || !c->advanced;
        c->label.setVisible (visible);
        c->slider.setVisible (visible && !c->isChoice);
        c->choice.setVisible (visible && c->isChoice);
    }
    resized();
}

void ZaagForgeAudioProcessorEditor::randomizeParameters()
{
    juce::Random rng;
    for (auto* parameter : processor.parameters.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
        {
            const float value = rng.nextFloat();
            ranged->setValueNotifyingHost (value);
        }
    }
}

void ZaagForgeAudioProcessorEditor::resetParameters()
{
    for (auto* parameter : processor.parameters.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
}

void ZaagForgeAudioProcessorEditor::timerCallback()
{
    ++animationFrame;
    repaint();
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ink);
    g.setColour (panel);
    g.fillRoundedRectangle (12.0f, 12.0f, (float) getWidth()-24.0f, (float) getHeight()-24.0f, 8.0f);
    g.setColour (acid);
    g.drawRoundedRectangle (12.0f, 12.0f, (float) getWidth()-24.0f, (float) getHeight()-24.0f, 8.0f, 2.0f);
    g.setColour (acidDim);
    g.drawLine (28.0f, 126.0f, (float)getWidth()-28.0f, 126.0f, 1.2f);

    // Cemetery skyline and a stylised reaper silhouette; the head gently rocks while the UI is active.
    for (int i=0; i<25; ++i)
    {
        const float x = 500.0f + (float)i * 30.0f;
        const float y = 24.0f + (float)((i%4)*7);
        g.setColour (juce::Colour (0xff1c260b));
        g.fillRoundedRectangle (x, y+35.0f, 18.0f, 55.0f, 7.0f);
        g.fillEllipse (x+1.0f, y+26.0f, 16.0f, 18.0f);
    }
    const float sway = std::sin ((float)animationFrame * 0.045f) * 5.0f;
    g.setColour (juce::Colour (0xff050603));
    g.fillEllipse (getWidth()-250.0f+sway, 22.0f, 145.0f, 92.0f);
    juce::Path hat;
    hat.addTriangle (getWidth()-285.0f+sway, 55.0f, getWidth()-178.0f+sway, 55.0f,
                     getWidth()-230.0f+sway, 3.0f);
    g.fillPath (hat);
    g.setColour (acidDim);
    g.drawEllipse (getWidth()-250.0f+sway, 22.0f, 145.0f, 92.0f, 1.5f);

    // Live-looking waveform and spectrum panels, animated as a visual guide.
    auto drawDisplay = [&g] (juce::Rectangle<float> area, bool spectrum, int frame)
    {
        g.setColour (ink); g.fillRoundedRectangle (area, 5.0f);
        g.setColour (acidDim); g.drawRoundedRectangle (area, 5.0f, 1.0f);
        g.setColour (acid.withAlpha (0.18f));
        for (int i=1;i<8;++i) g.drawVerticalLine ((int)(area.getX()+area.getWidth()*i/8), area.getY(), area.getBottom());
        for (int i=1;i<4;++i) g.drawHorizontalLine ((int)(area.getY()+area.getHeight()*i/4), area.getX(), area.getRight());
        g.setColour (acid);
        if (spectrum)
        {
            const int bars=48;
            for(int i=0;i<bars;++i)
            {
                const float v=(0.12f+0.78f*std::exp(-i/13.0f))*(0.55f+0.45f*std::abs(std::sin(i*1.71f+frame*0.035f)));
                const float bw=area.getWidth()/bars*0.62f;
                g.fillRect(area.getX()+i*area.getWidth()/bars, area.getBottom()-v*area.getHeight()*0.78f,bw,v*area.getHeight()*0.78f);
            }
        }
        else
        {
            juce::Path wave;
            for(int i=0;i<=240;++i)
            {
                const float x=area.getX()+area.getWidth()*i/240.0f;
                const float t=i/240.0f;
                const float y=area.getCentreY()-std::sin(t*54.0f+frame*0.06f)*std::exp(-t*4.0f)*area.getHeight()*0.38f;
                if(i==0) wave.startNewSubPath(x,y); else wave.lineTo(x,y);
            }
            g.strokePath(wave,juce::PathStrokeType(2.0f));
        }
    };
    drawDisplay ({28.0f, 140.0f, 470.0f, 104.0f}, false, animationFrame);
    drawDisplay ({510.0f, 140.0f, 470.0f, 104.0f}, true, animationFrame);
    g.setColour (acid); g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("WAVEFORM", 38, 143, 120, 18, juce::Justification::left);
    g.drawText ("SPECTRUM", 520, 143, 120, 18, juce::Justification::left);
    g.drawText ("MASTER OUTPUT", getWidth()-250, 143, 220, 20, juce::Justification::centred);
    g.setColour (acidDim);
    g.drawRoundedRectangle ((float)getWidth()-250.0f, 165.0f, 220.0f, 76.0f, 5.0f, 1.0f);
    g.setColour (acid);
    g.setFont (juce::Font (juce::FontOptions (23.0f, juce::Font::bold).withName ("Arial")));
    g.drawFittedText (juce::String (processor.parameters.getRawParameterValue ("output")->load(), 1) + " dB", (int)getWidth()-240, 178, 200, 40, juce::Justification::centred, 1);
    g.setColour (acidDim);
    g.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial")));
    g.drawText ("OUTPUT LEVEL / dB", getWidth()-240, 216, 200, 16, juce::Justification::centred);
}

void ZaagForgeAudioProcessorEditor::resized()
{
    title.setBounds (30, 20, 480, 58);
    subtitle.setBounds (34, 80, 600, 22);
    easyButton.setBounds (getWidth()-260, 32, 105, 30);
    proButton.setBounds (getWidth()-148, 32, 105, 30);
    const int margin=28, gap=12, top=258;
    const int panelW=(getWidth()-margin*2-gap*2)/3;
    const int panelH=174;
    for(size_t i=0;i<modules.size();++i)
    {
        const int row=(int)i/3, col=(int)i%3;
        const int x=margin+col*(panelW+gap), y=top+row*(panelH+gap);
        modules[i].setBounds(x,y,panelW,panelH);
        moduleNotes[i].setBounds(x+12,y+panelH-27,panelW-24,18);
    }
    // Group the existing live DSP controls into the appropriate construction stages.
    const std::array<int,15> moduleFor {0,1,6,0,3,2,2,5,7,8,0,3,3,5,3};
    std::array<int,9> counts {};
    for(size_t i=0;i<controls.size();++i)
    {
        const int m=moduleFor[i], row=m/3, col=m%3;
        const int x=margin+col*(panelW+gap), y=top+row*(panelH+gap);
        const int local=counts[m]++;
        auto& c=*controls[i];
        const int cols=3, cellW=(panelW-24)/cols;
        const int cx=x+12+(local%cols)*cellW;
        const int cy=y+27+(local/cols)*76;
        c.label.setBounds(cx,cy,cellW,16);
        if(c.isChoice) c.choice.setBounds(cx+3,cy+18,cellW-6,25);
        else c.slider.setBounds(cx+2,cy+12,cellW-4,62);
    }
    randomButton.setBounds(28,getHeight()-62,145,34);
    resetButton.setBounds(184,getHeight()-62,145,34);
    footer.setBounds(350,getHeight()-58,650,22);
}
