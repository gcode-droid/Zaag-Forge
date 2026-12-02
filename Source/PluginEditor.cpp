#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour voidBlack (0xff070704), coal (0xff111109), stone (0xff211e12);
const juce::Colour stoneHi (0xff38301a), yellow (0xffffd21a), yellowHot (0xffffed62);
const juce::Colour yellowDim (0xff8c6c08), parchment (0xffe9d99a), rust (0xff49300b);
const std::array<const char*, 9> moduleNames {
    "KICK GENERATOR", "PITCH ENVELOPE", "DISTORTION", "ZAAG ENGINE",
    "FORMANT", "NOISE GENERATOR", "TRANSIENT DESIGNER", "EQ", "COMPRESSOR"
};
const std::array<const char*, 9> moduleNotes {
    "OSCILLATOR / BODY / DECAY", "PITCH DROP CURVE", "DRIVE / WAVEFOLD",
    "TAIL / FM / MODULATION", "FORMANT STAGE", "SUB / NOISE LAYER",
    "ATTACK / SUSTAIN / PUNCH", "TONE SHAPING", "DYNAMICS"
};

void drawGrave (juce::Graphics& g, float x, float y, float w, float h, float alpha)
{
    juce::Path p;
    p.startNewSubPath (x + w * .5f, y);
    p.lineTo (x + w * .88f, y + h * .16f);
    p.lineTo (x + w * .88f, y + h * .88f);
    p.quadraticTo (x + w * .88f, y + h, x + w * .72f, y + h);
    p.lineTo (x + w * .28f, y + h);
    p.quadraticTo (x + w * .12f, y + h, x + w * .12f, y + h * .88f);
    p.lineTo (x + w * .12f, y + h * .16f);
    p.closeSubPath();
    g.setColour (juce::Colour (0xff050503).withAlpha (alpha));
    g.fillPath (p, juce::AffineTransform::translation (2.0f, 3.0f));
    g.setColour (juce::Colour (0xff332b18).withAlpha (alpha));
    g.fillPath (p);
    g.setColour (yellowDim.withAlpha (alpha * .85f));
    g.strokePath (p, juce::PathStrokeType (1.2f));
    g.setColour (yellow.withAlpha (alpha * .9f));
    g.drawLine (x + w * .5f, y + h * .22f, x + w * .5f, y + h * .65f, 1.6f);
    g.drawLine (x + w * .34f, y + h * .39f, x + w * .66f, y + h * .39f, 1.6f);
}

class GraveyardLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    GraveyardLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, yellowHot);
        setColour (juce::Slider::textBoxBackgroundColourId, voidBlack);
        setColour (juce::Slider::textBoxOutlineColourId, yellowDim);
        setColour (juce::ComboBox::backgroundColourId, voidBlack);
        setColour (juce::ComboBox::textColourId, yellowHot);
        setColour (juce::ComboBox::outlineColourId, yellowDim);
        setColour (juce::ComboBox::arrowColourId, yellow);
        setColour (juce::TextButton::buttonColourId, stone);
        setColour (juce::TextButton::buttonOnColourId, yellow);
        setColour (juce::TextButton::textColourOffId, yellowHot);
        setColour (juce::TextButton::textColourOnId, voidBlack);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float pos, float start, float end, juce::Slider&) override
    {
        const float cx = x + width * .5f, cy = y + height * .47f;
        const float r = juce::jmin (width * .36f, height * .38f);
        const float top = cy - r * .94f;
        juce::Path tomb;
        tomb.startNewSubPath (cx, top);
        tomb.lineTo (cx + r * .72f, top + r * .42f);
        tomb.lineTo (cx + r * .72f, cy + r * .78f);
        tomb.quadraticTo (cx + r * .72f, cy + r, cx + r * .48f, cy + r);
        tomb.lineTo (cx - r * .48f, cy + r);
        tomb.quadraticTo (cx - r * .72f, cy + r, cx - r * .72f, cy + r * .78f);
        tomb.lineTo (cx - r * .72f, top + r * .42f);
        tomb.closeSubPath();

        g.setColour (juce::Colour (0xff020201));
        g.fillPath (tomb, juce::AffineTransform::translation (0.0f, 4.0f));
        juce::ColourGradient body (juce::Colour (0xff5b4b20), cx-r, top,
                                   juce::Colour (0xff0a0a06), cx+r, cy+r, false);
        g.setGradientFill (body); g.fillPath (tomb);
        g.setColour (yellowDim); g.strokePath (tomb, juce::PathStrokeType (2.0f));
        juce::Path inner;
        inner.addRoundedRectangle (cx-r*.49f, cy-r*.04f, r*.98f, r*.83f, 5.0f);
        g.setColour (juce::Colour (0xff15130b)); g.fillPath (inner);
        g.setColour (yellow.withAlpha (.7f));
        g.strokePath (inner, juce::PathStrokeType (1.0f));

        const float angle = start + pos * (end-start);
        g.setColour (yellow.withAlpha (.25f));
        g.drawEllipse (cx-r*.83f, cy-r*.83f, r*1.66f, r*1.66f, 2.0f);
        g.setColour (yellowHot);
        g.drawLine (cx, cy+r*.10f, cx+std::cos(angle)*r*.54f,
                    cy+std::sin(angle)*r*.54f, 3.0f);
        g.setColour (yellow.withAlpha (.9f));
        g.fillEllipse (cx-2.7f, cy-2.7f, 5.4f, 5.4f);
        g.setColour (parchment.withAlpha (.7f));
        g.setFont (juce::Font (juce::FontOptions (8.0f, juce::Font::bold).withName ("Arial")));
        g.drawText ("RIP", (int)(cx-r*.26f), (int)(cy+r*.46f), (int)(r*.52f), 10,
                    juce::Justification::centred);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (voidBlack); g.fillRoundedRectangle (r, 5.0f);
        g.setColour (over || down ? yellowHot : yellowDim);
        g.drawRoundedRectangle (r, 5.0f, 1.5f);
        if (b.getToggleState() || down)
        {
            g.setColour (yellow.withAlpha (.18f)); g.fillRoundedRectangle (r.reduced (2), 4.0f);
        }
    }
};
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<GraveyardLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    title.setText ("ZAAG LOOPA", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (66.0f, juce::Font::bold | juce::Font::italic).withName ("Old English Text MT")));
    title.setColour (juce::Label::textColourId, yellow);
    addAndMakeVisible (title);\n    title.setVisible (false);
    subtitle.setText ("MODULAR ZAAG KICK CONSTRUCTOR  /  SIX FEET UNDER", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold).withName ("Arial")));
    subtitle.setColour (juce::Label::textColourId, parchment);
    addAndMakeVisible (subtitle);\n    subtitle.setVisible (false);
    footer.setText ("ZAAG KICK FACTORY FROM HELL     •     MIDI IN  •  NOTE-TRIGGERED", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold).withName ("Arial")));
    footer.setColour (juce::Label::textColourId, yellowDim);
    addAndMakeVisible (footer);

    const std::array<const char*, 15> ids {
        "pitch", "drop", "punch", "decay", "tail", "grit", "fold", "sub", "tone", "output",
        "osc1_wave", "osc2_wave", "osc2_tune", "osc2_level", "fm_amount"
    };
    const std::array<const char*, 15> names {
        "PITCH", "DROP", "PUNCH", "DECAY", "TAIL", "DRIVE", "FOLD", "SUB",
        "TONE", "MASTER", "OSC 1", "OSC 2", "TUNE", "LEVEL", "FM"
    };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        controls[i] = std::make_unique<Control>();
        auto& c = *controls[i];
        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setJustificationType (juce::Justification::centred);
        c.label.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold).withName ("Arial")));
        c.label.setColour (juce::Label::textColourId, yellowHot);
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
            c.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 17);
            c.slider.setColour (juce::Slider::textBoxTextColourId, yellowHot);
            c.slider.setColour (juce::Slider::textBoxBackgroundColourId, voidBlack);
            c.slider.setColour (juce::Slider::textBoxOutlineColourId, yellowDim);
            addAndMakeVisible (c.slider);
            c.sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                (processor.parameters, ids[i], c.slider);
        }
    }

    for (size_t i = 0; i < modules.size(); ++i)
    {
        modules[i].setVisible (false); // panels are custom-painted to match the reference artwork
        moduleNotes[i].setText (::moduleNotes[i], juce::dontSendNotification);
        moduleNotes[i].setJustificationType (juce::Justification::centred);
        moduleNotes[i].setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold).withName ("Arial")));
        moduleNotes[i].setColour (juce::Label::textColourId, yellowDim);
        addAndMakeVisible (moduleNotes[i]);
    }

    easyButton.onClick = [this] { setEasyMode (true); };
    proButton.onClick = [this] { setEasyMode (false); };
    randomButton.onClick = [this] { randomizeParameters(); };
    resetButton.onClick = [this] { resetParameters(); };
    addAndMakeVisible (easyButton); addAndMakeVisible (proButton);
    addAndMakeVisible (randomButton); addAndMakeVisible (resetButton);
    setSize (1648, 928);
    setResizable (true, true);
    setResizeLimits (1200, 760, 2200, 1400);
    setEasyMode (true);
    startTimerHz (30);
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
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            ranged->setValueNotifyingHost (rng.nextFloat());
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
    const float target = processor.parameters.getRawParameterValue ("output")->load();
    smoothedOutput += (target - smoothedOutput) * .12f;
    repaint();
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float W = (float)getWidth(), H = (float)getHeight();
    g.fillAll (voidBlack);

    // Distressed metal frame, inner bevel and hazard-stripe corner details.
    juce::ColourGradient bg (juce::Colour (0xff292315), 0, 0, voidBlack, W, H, false);
    g.setGradientFill (bg); g.fillRect (getLocalBounds());
    g.setColour (yellowDim); g.drawRect (2, 2, getWidth()-4, getHeight()-4, 2);
    g.setColour (juce::Colour (0xff5b4818)); g.drawRect (7, 7, getWidth()-14, getHeight()-14, 1);
    for (int i=0;i<120;i++)
    {
        const float x = (float)((i*97)%juce::jmax(1,getWidth()));
        const float y = (float)((i*53)%juce::jmax(1,getHeight()));
        g.setColour (parchment.withAlpha ((i%3==0) ? .045f : .018f));
        g.fillRect (x, y, (float)(1+(i%3)), 1.0f);
    }

    // Header: distant moon, cemetery fence and crooked headstones.
    g.setColour (juce::Colour (0xff090a05)); g.fillRect (0, 0, getWidth(), 205);
    g.setColour (juce::Colour (0xff5b4717).withAlpha (.28f));
    g.fillEllipse (W*.62f, -55.0f, 250.0f, 250.0f);
    g.setColour (yellow.withAlpha (.13f)); g.fillEllipse (W*.635f, -40.0f, 220.0f, 220.0f);
    for (int i=0;i<46;i++)
    {
        const float x = 450.0f + i*25.0f;
        const float h = 42.0f + (float)((i*19)%55);
        drawGrave (g, x, 195.0f-h, 21.0f, h, .42f);
        g.setColour (yellowDim.withAlpha (.18f));
        g.drawLine (x-6, 197, x+28, 197, 1);
    }
    // Reaper body and tilted hat. The head has a subtle idle sway and eye-glow pulse.
    const float sway = std::sin (animationFrame*.025f)*5.0f;
    const float pulse = .55f + .45f*std::sin (animationFrame*.09f);
    juce::Path cloak;
    cloak.startNewSubPath (W-315, 205); cloak.lineTo (W-275+sway, 82);
    cloak.quadraticTo (W-225+sway, 28, W-170, 88);
    cloak.lineTo (W-118, 205); cloak.closeSubPath();
    g.setColour (juce::Colour (0xff030302)); g.fillPath (cloak);
    g.setColour (yellowDim.withAlpha (.6f)); g.strokePath (cloak, juce::PathStrokeType (2));
    g.setColour (juce::Colour (0xff050504)); g.fillEllipse (W-278+sway, 22, 126, 105);
    juce::Path hat;
    hat.addTriangle (W-305+sway, 66, W-135+sway, 66, W-218+sway, 4);
    g.setColour (juce::Colour (0xff030302)); g.fillPath (hat);
    g.setColour (yellowDim.withAlpha (.8f)); g.drawLine (W-307+sway, 66, W-133+sway, 66, 3);
    g.setColour (yellow.withAlpha (pulse)); g.fillEllipse (W-237+sway, 81, 12, 4);
    g.fillEllipse (W-202+sway, 81, 12, 4);
    g.setColour (yellow.withAlpha (.35f)); g.drawEllipse (W-241+sway, 75, 20, 15, 2);
    g.drawEllipse (W-206+sway, 75, 20, 15, 2);

    // Header title and grungy lettering.
    g.setColour (yellow); g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("☠  ZAAG LOOPA", 18, 8, 300, 25, juce::Justification::left);
    g.setFont (juce::Font (juce::FontOptions (58.0f, juce::Font::bold | juce::Font::italic).withName ("Old English Text MT")));
    g.drawFittedText ("ZAAG LOOPA", 24, 36, 690, 90, juce::Justification::left, 1);
    g.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("MODULAR ZAAG KICK CONSTRUCTOR", 45, 129, 560, 26, juce::Justification::left);
    g.setColour (yellowDim); g.drawLine (24, 160, W-24, 160, 1.5f);
    g.setColour (yellow); g.setFont (juce::Font (juce::FontOptions (31.0f, juce::Font::bold | juce::Font::italic).withName ("Arial")));
    g.drawFittedText ("6 FEET\nUNDER", (int)W-180, 95, 155, 90, juce::Justification::centred, 2);

    // Top display windows with a scanning glow and live animated trace.
    auto display = [&g] (juce::Rectangle<float> a, bool spectrum, int frame)
    {
        g.setColour (voidBlack); g.fillRoundedRectangle (a, 7);
        g.setColour (yellowDim); g.drawRoundedRectangle (a, 7, 1.4f);
        g.setColour (yellow.withAlpha (.12f));
        for (int i=1;i<10;i++) g.drawVerticalLine ((int)(a.getX()+a.getWidth()*i/10), a.getY(), a.getBottom());
        for (int i=1;i<5;i++) g.drawHorizontalLine ((int)(a.getY()+a.getHeight()*i/5), a.getX(), a.getRight());
        const float scan = a.getX()+std::fmod(frame*1.7f,a.getWidth());
        g.setColour (yellow.withAlpha (.10f)); g.fillRect (scan, a.getY(), 14.0f, a.getHeight());
        g.setColour (yellow);
        if (spectrum)
        {
            constexpr int bars=74;
            for(int i=0;i<bars;i++)
            {
                const float envelope = .12f + .8f*std::exp(-i/20.0f);
                const float mod = .45f+.55f*std::abs(std::sin(i*1.39f+frame*.055f));
                const float v = envelope*mod;
                const float bw = a.getWidth()/bars*.62f;
                g.fillRect(a.getX()+i*a.getWidth()/bars,a.getBottom()-v*a.getHeight()*.78f,bw,v*a.getHeight()*.78f);
            }
        }
        else
        {
            juce::Path wave;
            for(int i=0;i<=420;i++)
            {
                const float t=i/420.0f, x=a.getX()+t*a.getWidth();
                const float attack=std::min(1.0f,t*10.0f);
                const float y=a.getCentreY()-std::sin(t*94.0f+frame*.025f)*std::exp(-t*4.5f)*attack*a.getHeight()*.43f;
                if(i==0) wave.startNewSubPath(x,y); else wave.lineTo(x,y);
            }
            g.strokePath(wave,juce::PathStrokeType(2.2f));
            g.setColour (yellow.withAlpha (.16f)); g.strokePath(wave,juce::PathStrokeType(6.0f));
        }
    };
    display ({18, 214, W*.315f, 158}, false, animationFrame);
    display ({W*.34f, 214, W*.345f, 158}, true, animationFrame);
    g.setColour (yellow); g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("WAVEFORM", 30, 219, 180, 22, juce::Justification::left);
    g.drawText ("SPECTRUM", (int)(W*.35f), 219, 180, 22, juce::Justification::left);

    // Master output monument and animated LED meter.
    const float mx=W-260.0f;
    g.setColour (yellow); g.drawText ("MASTER OUTPUT", (int)mx, 218, 230, 24, juce::Justification::centred);
    drawGrave (g,mx+54,245,120,125,.9f);
    g.setColour (yellow); g.drawEllipse (mx+75,267,78,78,2);
    g.setColour (yellowHot); g.drawLine (mx+114,279,mx+114,319,4);
    g.setColour (parchment); g.setFont (juce::Font (juce::FontOptions (15.0f,juce::Font::bold).withName("Arial")));
    g.drawText (juce::String (smoothedOutput,1)+" dB",(int)mx+65,342,100,20,juce::Justification::centred);
    for(int i=0;i<12;i++)
    {
        const float bh=8.0f, by=250.0f+i*10.0f;
        const bool lit = i < juce::jlimit(1,12,juce::roundToInt((smoothedOutput+24.0f)/2.5f));
        g.setColour (lit ? yellow : yellowDim.withAlpha(.25f));
        g.fillRect (W-55.0f,by,25.0f,bh);
    }
    g.setColour (yellowDim); g.drawRect ((int)W-58,247,31,126,1);

    // Exact reference-inspired module geometry: four upper modules, five lower modules.
    const float upperY=386.0f, upperH=208.0f, lowerY=604.0f, lowerH=196.0f;
    auto panel = [&g] (float x,float y,float w,float h,int idx)
    {
        juce::Rectangle<float> r(x,y,w,h);
        juce::ColourGradient grad(stoneHi,x,y,coal,x+w,y+h,false);
        g.setGradientFill(grad); g.fillRoundedRectangle(r,8);
        g.setColour(yellowDim); g.drawRoundedRectangle(r,8,2);
        g.setColour(yellow.withAlpha(.13f)); g.drawRoundedRectangle(r.reduced(5),6,1);
        // corner rivets, hazard slashes and etched stone grain
        for(int k=0;k<4;k++)
        {
            const float px=x+10+(k%2)*(w-20), py=y+10+(k/2)*(h-20);
            g.setColour(yellowDim); g.fillEllipse(px-2,py-2,4,4);
        }
        g.setColour(yellow.withAlpha(.10f));
        for(int k=0;k<8;k++) g.drawLine(x+10+k*5,y+h-8,x+26+k*5,y+h-24,1);
        g.setColour(yellow);
        g.setFont(juce::Font(juce::FontOptions(16.0f,juce::Font::bold).withName("Arial")));
        g.drawFittedText(moduleNames[(size_t)idx],(int)x+12,(int)y+7,(int)w-24,24,juce::Justification::centred,1);
        g.setColour(yellowDim); g.drawLine(x+16,y+34,x+w-16,y+34,1);
    };
    const float side=14, gap=12;
    const float upperW=(W-side*2-gap*3)/4;
    for(int i=0;i<4;i++) panel(side+i*(upperW+gap),upperY,upperW,upperH,i);
    const float lowerW=(W-side*2-gap*4)/5;
    for(int i=0;i<5;i++) panel(side+i*(lowerW+gap),lowerY,lowerW,lowerH,i+4);

    // Bottom control rail.
    g.setColour (yellowDim); g.drawLine(14,H-108,W-14,H-108,1.4f);
    g.setColour (yellow.withAlpha(.10f)); g.fillRoundedRectangle(14,H-102,W-28,88,7);
    drawGrave(g, W-115,H-98,74,78,.9f);
    g.setColour(yellow); g.setFont(juce::Font(juce::FontOptions(12.0f,juce::Font::bold).withName("Arial")));
    g.drawText("OUTPUT ROUTING  /  STEREO",(int)W-420,(int)H-75,270,25,juce::Justification::centred);
}

void ZaagForgeAudioProcessorEditor::resized()
{
    const float W=(float)getWidth(), H=(float)getHeight();
    title.setBounds(20,28,(int)(W*.44f),70);
    subtitle.setBounds(38,124,(int)(W*.42f),25);
    easyButton.setBounds((int)W-264,18,116,34);
    proButton.setBounds((int)W-140,18,116,34);

    const float side=14, gap=12, upperY=386, upperH=208, lowerY=604, lowerH=196;
    const float upperW=(W-side*2-gap*3)/4;
    const float lowerW=(W-side*2-gap*4)/5;
    const std::array<int,15> moduleFor {0,1,6,0,3,2,2,5,7,8,0,3,3,5,3};
    const std::array<int,15> orderInModule {0,0,1,1,0,0,1,0,0,0,2,2,3,1,4};
    std::array<int,9> count {};
    for(size_t i=0;i<controls.size();++i)
    {
        const int m=moduleFor[i], n=orderInModule[i];
        const bool top=m<4;
        const float x=side+(top?m*(upperW+gap):(m-4)*(lowerW+gap));
        const float y=top?upperY:lowerY, w=top?upperW:lowerW;
        const int cols=top?4:3;
        const float cellW=(w-18.0f)/cols;
        const int col=n%cols;
        const int row=n/cols;
        auto& c=*controls[i];
        const int cx=(int)(x+9+col*cellW), cy=(int)(y+38+row*84);
        c.label.setBounds(cx,cy,(int)cellW,16);
        if(c.isChoice) c.choice.setBounds(cx+2,cy+18,(int)cellW-4,24);
        else c.slider.setBounds(cx+1,cy+15,(int)cellW-2,68);
        ++count[(size_t)m];
    }
    for(size_t i=0;i<moduleNotes.size();++i)
    {
        const bool top=i<4;
        const float x=side+(top?(float)i*(upperW+gap):(float)(i-4)*(lowerW+gap));
        const float y=top?upperY:lowerY, w=top?upperW:lowerW, h=top?upperH:lowerH;
        moduleNotes[i].setBounds((int)x+8,(int)(y+h-22),(int)w-16,14);
        moduleNotes[i].setText(moduleNotes[i].getText(),juce::dontSendNotification);
    }
    randomButton.setBounds(28,(int)H-88,142,48);
    resetButton.setBounds(182,(int)H-88,142,48);
    footer.setBounds(350,(int)H-78,560,25);
}
