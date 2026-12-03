#include "PluginEditor.h"
#include "TextureAssets.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
const juce::Colour voidBlack (0xff070704), coal (0xff111109), stone (0xff211e12);
const juce::Colour stoneHi (0xff38301a), yellow (0xffffd21a), yellowHot (0xffffed62);
const juce::Colour yellowDim (0xff8c6c08), parchment (0xffe9d99a), rust (0xff49300b);

juce::Typeface::Ptr getZaagDisplayTypeface()
{
    static auto typeface = juce::Typeface::createSystemTypefaceFor
        (BinaryData::PirataOneRegular_ttf, (size_t) BinaryData::PirataOneRegular_ttfSize);
    return typeface;
}
const std::array<const char*, 9> moduleNames {
    "KICK GENERATOR", "PITCH ENVELOPE", "DISTORTION", "ZAAG ENGINE",
    "FORMANT", "NOISE GENERATOR", "TRANSIENT DESIGNER", "EQ", "COMPRESSOR"
};
const std::array<const char*, 9> moduleNotes {
    "OSCILLATOR / BODY / DECAY", "PITCH DROP CURVE", "DRIVE / WAVEFOLD",
    "TAIL / FM / MODULATION", "FORMANT STAGE", "SUB / NOISE LAYER",
    "ATTACK / SUSTAIN / PUNCH", "TONE SHAPING", "DYNAMICS"
};

void drawRivet (juce::Graphics& g, float x, float y, float r)
{
    juce::ColourGradient metal (juce::Colour (0xffd1a94c), x-r, y-r,
                                juce::Colour (0xff30230b), x+r, y+r, true);
    g.setGradientFill (metal);
    g.fillEllipse (x-r, y-r, r*2.0f, r*2.0f);
    g.setColour (juce::Colour (0xff080704).withAlpha (.85f));
    g.drawEllipse (x-r, y-r, r*2.0f, r*2.0f, 1.0f);
    g.setColour (juce::Colour (0xff211806));
    g.drawLine (x-r*.42f, y, x+r*.42f, y, 1.0f);
    g.drawLine (x, y-r*.42f, x, y+r*.42f, 1.0f);
    g.setColour (juce::Colour (0xffffe18a).withAlpha (.48f));
    g.fillEllipse (x-r*.48f, y-r*.52f, r*.48f, r*.34f);
}

void drawSkullEmblem (juce::Graphics& g, float cx, float cy, float s, float alpha = 1.0f)
{
    const auto bone = juce::Colour (0xffc8b77e).withAlpha (alpha);
    const auto shadow = juce::Colour (0xff171309).withAlpha (alpha);
    g.setColour (juce::Colour (0xff020201).withAlpha (alpha));
    g.fillEllipse (cx-s*.48f+2, cy-s*.43f+3, s*.96f, s*.83f);
    juce::ColourGradient ivory (juce::Colour (0xffe6d5a0).withAlpha (alpha),
                                cx-s*.35f, cy-s*.35f,
                                juce::Colour (0xff77643a).withAlpha (alpha),
                                cx+s*.35f, cy+s*.43f, false);
    g.setGradientFill (ivory);
    g.fillEllipse (cx-s*.43f, cy-s*.43f, s*.86f, s*.76f);
    juce::Path jaw;
    jaw.addRoundedRectangle (cx-s*.27f, cy+s*.12f, s*.54f, s*.32f, s*.07f);
    g.setGradientFill (ivory); g.fillPath (jaw);
    g.setColour (shadow);
    g.fillEllipse (cx-s*.30f, cy-s*.06f, s*.22f, s*.22f);
    g.fillEllipse (cx+s*.08f, cy-s*.06f, s*.22f, s*.22f);
    juce::Path nose;
    nose.addTriangle (cx, cy+s*.12f, cx-s*.07f, cy+s*.25f, cx+s*.07f, cy+s*.25f);
    g.fillPath (nose);
    g.setColour (juce::Colour (0xff392b13).withAlpha (alpha));
    g.drawRoundedRectangle (cx-s*.27f, cy+s*.12f, s*.54f, s*.32f, s*.07f, 1.0f);
    for (int i=0; i<5; ++i)
    {
        const float tx = cx-s*.19f+i*s*.095f;
        g.drawLine (tx, cy+s*.20f, tx, cy+s*.39f, .8f);
    }
    g.setColour (bone.withAlpha (.55f));
    g.drawEllipse (cx-s*.43f, cy-s*.43f, s*.86f, s*.76f, 1.0f);
}

void drawCornerFiligree (juce::Graphics& g, float x, float y, float sx, float sy)
{
    juce::Path curl;
    curl.startNewSubPath (x, y+sy*48.0f);
    curl.cubicTo (x+sx*2, y+sy*15, x+sx*15, y+sy*2, x+sx*48, y);
    curl.cubicTo (x+sx*26, y+sy*5, x+sx*18, y+sy*18, x+sx*22, y+sy*25);
    curl.cubicTo (x+sx*28, y+sy*34, x+sx*39, y+sy*26, x+sx*34, y+sy*19);
    g.setColour (juce::Colour (0xff9b7727).withAlpha (.82f));
    g.strokePath (curl, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xffe0bd61).withAlpha (.36f));
    g.drawLine (x+sx*5, y+sy*43, x+sx*43, y+sy*5, 1.0f);
}


void drawSpiderWeb (juce::Graphics& g, float ox, float oy, float radius, float sx, float sy)
{
    const auto thread = juce::Colour (0xffb49a59).withAlpha (.30f);
    const auto highlight = juce::Colour (0xffe5d29a).withAlpha (.13f);
    for (int spoke = 0; spoke < 7; ++spoke)
    {
        const float a = -juce::MathConstants<float>::halfPi
                      + juce::MathConstants<float>::twoPi * spoke / 7.0f;
        const float ex = ox + std::cos (a) * radius * sx;
        const float ey = oy + std::sin (a) * radius * sy;
        g.setColour (thread);
        g.drawLine (ox, oy, ex, ey, .65f);
        g.setColour (highlight);
        g.drawLine (ox+.7f, oy+.7f, ex, ey, .35f);
    }
    for (int ring = 1; ring <= 4; ++ring)
    {
        const float t = ring / 5.0f;
        juce::Path strand;
        for (int spoke = 0; spoke < 7; ++spoke)
        {
            const float a0 = -juce::MathConstants<float>::halfPi
                           + juce::MathConstants<float>::twoPi * spoke / 7.0f;
            const float a1 = -juce::MathConstants<float>::halfPi
                           + juce::MathConstants<float>::twoPi * (spoke+1) / 7.0f;
            const float r0 = radius * t;
            const float r1 = radius * t;
            const float x0 = ox + std::cos (a0) * r0 * sx;
            const float y0 = oy + std::sin (a0) * r0 * sy;
            const float x1 = ox + std::cos (a1) * r1 * sx;
            const float y1 = oy + std::sin (a1) * r1 * sy;
            const float am = (a0+a1)*.5f;
            const float bow = radius * t * .10f;
            const float mx = ox + std::cos (am) * (r0+bow) * sx;
            const float my = oy + std::sin (am) * (r0+bow) * sy;
            strand.startNewSubPath (x0,y0);
            strand.quadraticTo (mx,my,x1,y1);
        }
        g.setColour (thread.withAlpha (.9f-ring*.12f));
        g.strokePath (strand, juce::PathStrokeType (.65f));
    }
    g.setColour (juce::Colour (0xffd2bd83).withAlpha (.25f));
    g.fillEllipse (ox-1.4f, oy-1.4f, 2.8f, 2.8f);
}

void drawStoneCrack (juce::Graphics& g, float x, float y, float scale, bool mirror)
{
    const float dir = mirror ? -1.0f : 1.0f;
    juce::Path crack;
    crack.startNewSubPath (x, y);
    crack.lineTo (x+dir*scale*.18f, y+scale*.19f);
    crack.lineTo (x+dir*scale*.11f, y+scale*.34f);
    crack.lineTo (x+dir*scale*.31f, y+scale*.48f);
    crack.lineTo (x+dir*scale*.27f, y+scale*.68f);
    crack.lineTo (x+dir*scale*.44f, y+scale*.83f);
    g.setColour (juce::Colour (0xff030302).withAlpha (.88f));
    g.strokePath (crack, juce::PathStrokeType (1.8f));
    g.setColour (juce::Colour (0xffb49a59).withAlpha (.30f));
    g.strokePath (crack, juce::PathStrokeType (.55f));
    juce::Path branch;
    branch.startNewSubPath (x+dir*scale*.11f, y+scale*.34f);
    branch.lineTo (x-dir*scale*.04f, y+scale*.43f);
    branch.lineTo (x-dir*scale*.09f, y+scale*.58f);
    g.setColour (juce::Colour (0xff030302).withAlpha (.72f));
    g.strokePath (branch, juce::PathStrokeType (1.0f));
}


void drawGravekeeper (juce::Graphics& g, float cx, float groundY, float s, float nod,
                     float shovelAngle = 0.0f, float bodyLean = 0.0f, float grip = 1.0f)
{
    const auto black = juce::Colour (0xff030403);
    const auto cloth = juce::Colour (0xff11120f);
    const auto clothHi = juce::Colour (0xff292a23);
    const auto edge = juce::Colour (0xff8b6b27);
    const auto steel = juce::Colour (0xff77766b);
    const auto steelHi = juce::Colour (0xffc2bda5);

    // Long-handled cemetery shovel, planted firmly beside the keeper.
    juce::Path shaft;
    shaft.startNewSubPath (cx+s*49, groundY-s*4);
    shaft.lineTo (cx+s*60, groundY-s*158);
    shaft.applyTransform (juce::AffineTransform::rotation (shovelAngle, cx+s*50, groundY-s*100));
    g.setColour (black);
    g.strokePath (shaft, juce::PathStrokeType (s*7.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff493b25));
    g.strokePath (shaft, juce::PathStrokeType (s*4.1f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff9a7840).withAlpha (.7f));
    g.strokePath (shaft, juce::PathStrokeType (s*.8f));

    juce::Path blade;
    blade.startNewSubPath (cx+s*32, groundY-s*18);
    blade.lineTo (cx+s*49, groundY-s*26);
    blade.lineTo (cx+s*66, groundY-s*18);
    blade.lineTo (cx+s*62, groundY+s*1);
    blade.quadraticTo (cx+s*49, groundY+s*9, cx+s*36, groundY+s*1);
    blade.closeSubPath();
    blade.applyTransform (juce::AffineTransform::rotation (shovelAngle, cx+s*50, groundY-s*100));
    juce::ColourGradient iron (steelHi, cx+s*34, groundY-s*20,
                               juce::Colour (0xff282923), cx+s*63, groundY+s*3, false);
    g.setGradientFill (iron); g.fillPath (blade);
    g.setColour (black); g.strokePath (blade, juce::PathStrokeType (s*2.0f));
    g.setColour (steelHi.withAlpha (.65f));
    g.drawLine (cx+s*39, groundY-s*17, cx+s*59, groundY-s*17, s*.9f);
    g.setColour (juce::Colour (0xff4c4a40));
    g.drawLine (cx+s*43, groundY-s*12, cx+s*57, groundY-s*12, s*.7f);

    // The keeper throws his weight into the strike; the shovel remains hinged
    // at the gripping hand while the torso and arms lunge forward.
    juce::Graphics::ScopedSaveState bodyState (g);
    g.addTransform (juce::AffineTransform::rotation (bodyLean, cx, groundY-s*64.0f));

    // Heavy boots and a broad, weather-beaten coat.
    juce::Path boots;
    boots.addRoundedRectangle (cx-s*43, groundY-s*23, s*34, s*22, s*5);
    boots.addRoundedRectangle (cx+s*10, groundY-s*23, s*35, s*22, s*5);
    g.setColour (black); g.fillPath (boots);
    g.setColour (clothHi.withAlpha (.65f));
    g.drawLine (cx-s*38, groundY-s*7, cx-s*12, groundY-s*7, s*1.5f);
    g.drawLine (cx+s*15, groundY-s*7, cx+s*42, groundY-s*7, s*1.5f);

    juce::Path coat;
    coat.startNewSubPath (cx-s*27, groundY-s*111);
    coat.quadraticTo (cx-s*57, groundY-s*96, cx-s*66, groundY-s*54);
    coat.lineTo (cx-s*76, groundY-s*3);
    coat.quadraticTo (cx-s*39, groundY+s*2, cx, groundY-s*4);
    coat.quadraticTo (cx+s*40, groundY+s*2, cx+s*76, groundY-s*3);
    coat.lineTo (cx+s*66, groundY-s*54);
    coat.quadraticTo (cx+s*57, groundY-s*96, cx+s*26, groundY-s*111);
    coat.closeSubPath();
    juce::ColourGradient coatShade (clothHi, cx-s*43, groundY-s*112,
                                    black, cx+s*47, groundY-s*10, false);
    g.setGradientFill (coatShade); g.fillPath (coat);
    g.setColour (juce::Colour (0xff49483d).withAlpha (.62f));
    g.strokePath (coat, juce::PathStrokeType (s*1.3f));
    g.setColour (juce::Colour (0xff77705a).withAlpha (.23f));
    g.drawLine (cx-s*25, groundY-s*91, cx-s*35, groundY-s*15, s*1.2f);
    g.drawLine (cx+s*24, groundY-s*88, cx+s*38, groundY-s*14, s*1.0f);
    g.setColour (black);
    g.drawLine (cx, groundY-s*104, cx-s*3, groundY-s*9, s*3.0f);

    // The keeper deliberately reaches for the shaft, closes his fist, then
    // locks both wrist and fingers before the overhead strike.
    const float handX = juce::jmap (juce::jlimit (0.0f, 1.0f, grip), cx+s*72.0f, cx+s*47.0f);
    const float handY = juce::jmap (juce::jlimit (0.0f, 1.0f, grip), groundY-s*82.0f, groundY-s*95.0f);
    juce::Path cuff;
    cuff.addRoundedRectangle (handX-s*11.0f, handY-s*6.0f, s*22.0f, s*18.0f, s*4.0f);
    g.setColour (juce::Colour (0xff070806)); g.fillPath (cuff);
    g.setColour (clothHi.withAlpha (.62f));
    g.strokePath (cuff, juce::PathStrokeType (s*.8f));
    juce::Path glove;
    glove.addRoundedRectangle (handX-s*8.5f, handY-s*5.0f, s*17.0f, s*15.0f, s*4.0f);
    g.setColour (juce::Colour (0xff090a08)); g.fillPath (glove);
    g.setColour (juce::Colour (0xff38382f).withAlpha (.8f));
    for (int finger=0; finger<4; ++finger)
    {
        const float spread = (1.0f-grip) * (finger-1.5f) * s*2.1f;
        const float fx = handX-s*5.2f+finger*s*3.45f+spread;
        juce::Path knuckle;
        knuckle.startNewSubPath (fx, handY-s*2.5f);
        knuckle.quadraticTo (fx+s*.3f, handY+s*(1.0f+grip*1.6f),
                             fx+s*.5f, handY+s*4.0f);
        g.strokePath (knuckle, juce::PathStrokeType (s*1.7f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (juce::Colour (0xffa58b56).withAlpha (.24f*grip));
    g.drawLine (handX-s*5.0f, handY-s*3.0f, handX+s*5.0f, handY-s*3.0f, s*.7f);

    // Head assembly pivots at the collar, giving the nod a real hinge point.
    const float pivotY = groundY-s*116;
    const auto headTransform = juce::AffineTransform::rotation (nod, cx, pivotY);

    // Neck and hood rise from the coat; the face remains completely anonymous.
    juce::Path hood;
    hood.addEllipse (cx-s*31, groundY-s*157, s*62, s*70);
    hood.applyTransform (headTransform);
    juce::ColourGradient hoodShade (juce::Colour (0xff292a24), cx-s*25, groundY-s*157,
                                    black, cx+s*28, groundY-s*91, false);
    g.setGradientFill (hoodShade); g.fillPath (hood);
    g.setColour (juce::Colour (0xff555247).withAlpha (.45f));
    g.strokePath (hood, juce::PathStrokeType (s*1.1f));

    juce::Path head;
    head.addRoundedRectangle (cx-s*23, groundY-s*164, s*46, s*58, s*13);
    head.applyTransform (headTransform);
    juce::ColourGradient mask (juce::Colour (0xff24251f), cx-s*19, groundY-s*164,
                               juce::Colour (0xff050605), cx+s*21, groundY-s*108, false);
    g.setGradientFill (mask); g.fillPath (head);
    g.setColour (juce::Colour (0xff55554a).withAlpha (.55f));
    g.strokePath (head, juce::PathStrokeType (s*1.0f));

    // Matte balaclava folds and stitched lower seam, not cartoon eyes.
    juce::Path maskFold;
    maskFold.startNewSubPath (cx-s*18, groundY-s*133);
    maskFold.quadraticTo (cx, groundY-s*126, cx+s*18, groundY-s*133);
    maskFold.startNewSubPath (cx-s*14, groundY-s*119);
    maskFold.quadraticTo (cx, groundY-s*115, cx+s*14, groundY-s*119);
    maskFold.applyTransform (headTransform);
    g.setColour (juce::Colour (0xff77766a).withAlpha (.34f));
    g.strokePath (maskFold, juce::PathStrokeType (s*.8f));

    // Two almost-black eye cuts sit deep under the brim. A tiny dirty-amber
    // glint catches only when the head turns; no oversized cartoon pupils.
    juce::Path eyeCuts;
    eyeCuts.startNewSubPath (cx-s*17, groundY-s*143);
    eyeCuts.lineTo (cx-s*6, groundY-s*141);
    eyeCuts.startNewSubPath (cx+s*6, groundY-s*141);
    eyeCuts.lineTo (cx+s*17, groundY-s*143);
    eyeCuts.applyTransform (headTransform);
    g.setColour (juce::Colour (0xff010201).withAlpha (.98f));
    g.strokePath (eyeCuts, juce::PathStrokeType (s*3.2f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    juce::Path eyeGlint;
    eyeGlint.startNewSubPath (cx-s*12, groundY-s*143);
    eyeGlint.lineTo (cx-s*8, groundY-s*142.5f);
    eyeGlint.startNewSubPath (cx+s*8, groundY-s*142.5f);
    eyeGlint.lineTo (cx+s*12, groundY-s*143);
    eyeGlint.applyTransform (headTransform);
    g.setColour (juce::Colour (0xffc18a36).withAlpha (.20f + .08f*std::sin (nod*12.0f)));
    g.strokePath (eyeGlint, juce::PathStrokeType (s*.75f));

    // Wide, soft-brimmed black bucket hat: the defining silhouette.
    juce::Path hat;
    hat.startNewSubPath (cx-s*62, groundY-s*151);
    hat.quadraticTo (cx-s*52, groundY-s*159, cx-s*39, groundY-s*160);
    hat.lineTo (cx-s*34, groundY-s*183);
    hat.quadraticTo (cx-s*30, groundY-s*193, cx-s*15, groundY-s*195);
    hat.lineTo (cx+s*15, groundY-s*195);
    hat.quadraticTo (cx+s*31, groundY-s*192, cx+s*34, groundY-s*182);
    hat.lineTo (cx+s*39, groundY-s*160);
    hat.quadraticTo (cx+s*53, groundY-s*159, cx+s*62, groundY-s*151);
    hat.quadraticTo (cx+s*48, groundY-s*144, cx+s*24, groundY-s*147);
    hat.quadraticTo (cx, groundY-s*151, cx-s*24, groundY-s*147);
    hat.quadraticTo (cx-s*48, groundY-s*144, cx-s*62, groundY-s*151);
    hat.closeSubPath();
    hat.applyTransform (headTransform);
    juce::ColourGradient hatShade (juce::Colour (0xff25261f), cx-s*30, groundY-s*183,
                                   black, cx+s*34, groundY-s*146, false);
    g.setGradientFill (hatShade); g.fillPath (hat);
    g.setColour (juce::Colour (0xff5b5848).withAlpha (.55f));
    g.strokePath (hat, juce::PathStrokeType (s*1.0f));

    juce::Path hatBand;
    hatBand.startNewSubPath (cx-s*36, groundY-s*164);
    hatBand.quadraticTo (cx, groundY-s*168, cx+s*36, groundY-s*164);
    hatBand.applyTransform (headTransform);
    g.setColour (edge.withAlpha (.62f));
    g.strokePath (hatBand, juce::PathStrokeType (s*1.3f));

    // Small worn seams and rivet-like eyelet on the hat; no glowing pupils.
    for (int i=0; i<5; ++i)
    {
        const float px = cx-s*25+i*s*12.5f;
        juce::Path stitch;
        stitch.startNewSubPath (px, groundY-s*184);
        stitch.lineTo (px+s*3, groundY-s*182);
        stitch.applyTransform (headTransform);
        g.setColour (juce::Colour (0xff777263).withAlpha (.35f));
        g.strokePath (stitch, juce::PathStrokeType (s*.65f));
    }
    juce::Path eyelet;
    eyelet.addEllipse (cx+s*26, groundY-s*178, s*3.2f, s*3.2f);
    eyelet.applyTransform (headTransform);
    g.setColour (edge.withAlpha (.72f)); g.fillPath (eyelet);

    // Layered workwear: raised collar, lapels, seams and worn fabric folds.
    juce::Path collar;
    collar.startNewSubPath (cx-s*27, groundY-s*112);
    collar.lineTo (cx-s*18, groundY-s*130);
    collar.lineTo (cx-s*5, groundY-s*113);
    collar.lineTo (cx+s*8, groundY-s*132);
    collar.lineTo (cx+s*27, groundY-s*111);
    collar.lineTo (cx+s*12, groundY-s*98);
    collar.lineTo (cx-s*11, groundY-s*98);
    collar.closeSubPath();
    g.setColour (juce::Colour (0xff202119));
    g.fillPath (collar);
    g.setColour (juce::Colour (0xff6b6652).withAlpha (.38f));
    g.strokePath (collar, juce::PathStrokeType (s*1.0f));

    juce::Path leftLapel, rightLapel;
    leftLapel.startNewSubPath (cx-s*25, groundY-s*108);
    leftLapel.lineTo (cx-s*7, groundY-s*91);
    leftLapel.lineTo (cx-s*15, groundY-s*70);
    leftLapel.lineTo (cx-s*34, groundY-s*96);
    leftLapel.closeSubPath();
    rightLapel.startNewSubPath (cx+s*25, groundY-s*108);
    rightLapel.lineTo (cx+s*7, groundY-s*91);
    rightLapel.lineTo (cx+s*16, groundY-s*69);
    rightLapel.lineTo (cx+s*34, groundY-s*96);
    rightLapel.closeSubPath();
    g.setColour (juce::Colour (0xff1d1e18)); g.fillPath (leftLapel); g.fillPath (rightLapel);
    g.setColour (juce::Colour (0xff77705a).withAlpha (.42f));
    g.strokePath (leftLapel, juce::PathStrokeType (s*.8f));
    g.strokePath (rightLapel, juce::PathStrokeType (s*.8f));

    // Deep folds catch a little moonlight; the opposite edges disappear into shadow.
    juce::Path fabricFolds;
    fabricFolds.startNewSubPath (cx-s*43, groundY-s*83);
    fabricFolds.quadraticTo (cx-s*29, groundY-s*66, cx-s*38, groundY-s*31);
    fabricFolds.startNewSubPath (cx-s*17, groundY-s*87);
    fabricFolds.quadraticTo (cx-s*8, groundY-s*57, cx-s*19, groundY-s*12);
    fabricFolds.startNewSubPath (cx+s*13, groundY-s*86);
    fabricFolds.quadraticTo (cx+s*6, groundY-s*55, cx+s*19, groundY-s*13);
    fabricFolds.startNewSubPath (cx+s*43, groundY-s*78);
    fabricFolds.quadraticTo (cx+s*30, groundY-s*55, cx+s*42, groundY-s*29);
    g.setColour (juce::Colour (0xff777263).withAlpha (.28f));
    g.strokePath (fabricFolds, juce::PathStrokeType (s*1.15f));
    g.setColour (juce::Colour (0xff020302).withAlpha (.65f));
    g.drawLine (cx-s*29, groundY-s*57, cx-s*23, groundY-s*21, s*2.0f);
    g.drawLine (cx+s*29, groundY-s*61, cx+s*34, groundY-s*25, s*1.8f);

    // A battered utility strap and small brass fastening across the chest.
    juce::Path strap;
    strap.startNewSubPath (cx-s*27, groundY-s*101);
    strap.lineTo (cx+s*24, groundY-s*54);
    g.setColour (black); g.strokePath (strap, juce::PathStrokeType (s*7.0f));
    g.setColour (juce::Colour (0xff51452b)); g.strokePath (strap, juce::PathStrokeType (s*3.1f));
    g.setColour (edge.withAlpha (.7f));
    g.drawLine (cx-s*18, groundY-s*96, cx+s*19, groundY-s*62, s*.7f);
    juce::Rectangle<float> buckle (cx+s*4, groundY-s*77, s*9, s*8);
    g.setColour (juce::Colour (0xff080806)); g.fillRoundedRectangle (buckle, s*1.2f);
    g.setColour (juce::Colour (0xffa78337)); g.drawRoundedRectangle (buckle, s*1.2f, s*.9f);

    // Coat buttons and repaired seams, deliberately irregular and understated.
    for (int i=0; i<4; ++i)
    {
        const float by = groundY-s*(82.0f-i*17.0f);
        g.setColour (juce::Colour (0xff050605));
        g.fillEllipse (cx+s*2.0f, by, s*4.0f, s*4.0f);
        g.setColour (edge.withAlpha (.68f));
        g.drawEllipse (cx+s*2.0f, by, s*4.0f, s*4.0f, s*.65f);
    }
    juce::Path repair;
    repair.startNewSubPath (cx-s*46, groundY-s*43);
    repair.lineTo (cx-s*35, groundY-s*38);
    repair.lineTo (cx-s*39, groundY-s*27);
    repair.lineTo (cx-s*49, groundY-s*31);
    repair.closeSubPath();
    g.setColour (juce::Colour (0xff29291f)); g.fillPath (repair);
    g.setColour (juce::Colour (0xff8a8065).withAlpha (.5f));
    g.strokePath (repair, juce::PathStrokeType (s*.8f));
    for (int i=0; i<3; ++i)
    {
        const float sx = cx-s*(47.0f-i*3.0f);
        g.drawLine (sx, groundY-s*38, sx+s*5, groundY-s*31, s*.55f);
    }

    // Separate sleeves and articulated glove fingers give the silhouette more depth.
    juce::Path leftSleeve;
    leftSleeve.startNewSubPath (cx-s*27, groundY-s*107);
    leftSleeve.quadraticTo (cx-s*48, groundY-s*104, cx-s*51, groundY-s*80);
    leftSleeve.lineTo (cx-s*43, groundY-s*65);
    leftSleeve.lineTo (cx-s*32, groundY-s*72);
    leftSleeve.lineTo (cx-s*35, groundY-s*91);
    leftSleeve.closeSubPath();
    juce::ColourGradient sleeveShade (juce::Colour (0xff292a23), cx-s*49, groundY-s*100,
                                      black, cx-s*30, groundY-s*70, false);
    g.setGradientFill (sleeveShade); g.fillPath (leftSleeve);
    g.setColour (juce::Colour (0xff5c5a4e).withAlpha (.48f));
    g.strokePath (leftSleeve, juce::PathStrokeType (s*.9f));
    juce::Path leftGlove;
    leftGlove.addRoundedRectangle (cx-s*44, groundY-s*73, s*14, s*18, s*4);
    g.setColour (juce::Colour (0xff080907)); g.fillPath (leftGlove);
    for (int i=0; i<3; ++i)
        g.setColour (juce::Colour (0xff686456).withAlpha (.42f)),
        g.drawLine (cx-s*(41.0f-i*3.0f), groundY-s*68, cx-s*(40.0f-i*3.0f), groundY-s*59, s*.7f);

    for (int i=0; i<3; ++i)
    {
        const float fx = cx+s*(43.0f+i*2.1f);
        g.setColour (juce::Colour (0xff777263).withAlpha (.42f));
        g.drawLine (fx, groundY-s*96, fx+s*1.0f, groundY-s*89, s*.7f);
    }

    // Trouser legs emerge beneath the coat, with worn knee creases and boot laces.
    juce::Path trousers;
    trousers.addRoundedRectangle (cx-s*31, groundY-s*28, s*22, s*20, s*4);
    trousers.addRoundedRectangle (cx+s*8, groundY-s*28, s*22, s*20, s*4);
    g.setColour (juce::Colour (0xff090a08)); g.fillPath (trousers);
    g.setColour (juce::Colour (0xff57564b).withAlpha (.38f));
    g.drawLine (cx-s*27, groundY-s*24, cx-s*20, groundY-s*12, s*.8f);
    g.drawLine (cx+s*13, groundY-s*24, cx+s*19, groundY-s*12, s*.8f);
    for (int i=0; i<3; ++i)
    {
        const float lx = cx-s*35+i*s*7;
        g.setColour (juce::Colour (0xff9a8960).withAlpha (.55f));
        g.drawLine (lx, groundY-s*17, lx+s*5, groundY-s*14, s*.65f);
    }
    g.setColour (juce::Colour (0xff6e6857).withAlpha (.48f));
    g.drawLine (cx+s*17, groundY-s*9, cx+s*37, groundY-s*9, s*.75f);

    // Weathered shovel grip, metal socket and fine scratches in the blade.
    g.setColour (juce::Colour (0xff080806));
    g.drawLine (cx+s*72, groundY-s*151, cx+s*82, groundY-s*157, s*8.0f);
    g.setColour (juce::Colour (0xff927443).withAlpha (.8f));
    g.drawLine (cx+s*74, groundY-s*151, cx+s*81, groundY-s*155, s*1.1f);
    g.setColour (juce::Colour (0xffb8ad8d).withAlpha (.45f));
    g.drawLine (cx+s*86, groundY-s*151, cx+s*101, groundY-s*133, s*.6f);
    g.setColour (juce::Colour (0xff171812).withAlpha (.7f));
    g.drawLine (cx+s*91, groundY-s*148, cx+s*99, groundY-s*137, s*.65f);
    for (int i=0; i<4; ++i)
    {
        const float sy = groundY-s*(137.0f+i*4.0f);
        g.setColour (juce::Colour (0xffd1c6a4).withAlpha (.35f-i*.06f));
        g.drawLine (cx+s*(84.0f+i), sy, cx+s*(89.0f+i), sy+s*1.6f, s*.55f);
    }

    // A little weathering on the hat brim and fabric: scuffs, not bright decoration.
    g.setColour (juce::Colour (0xff8c8062).withAlpha (.32f));
    g.drawLine (cx-s*38, groundY-s*154, cx-s*23, groundY-s*151, s*.65f);
    g.drawLine (cx+s*19, groundY-s*151, cx+s*39, groundY-s*154, s*.65f);

    // Signature GRAVEDGR-style streetwear: oversized black shell, balaclava,
    // broad boonie hat, layered silver chains and heavy military details.
    // The hat brim gets a second underside contour and stitched circumference.
    juce::Path brimUnder;
    brimUnder.startNewSubPath (cx-s*59, groundY-s*150);
    brimUnder.quadraticTo (cx-s*29, groundY-s*143, cx, groundY-s*147);
    brimUnder.quadraticTo (cx+s*31, groundY-s*143, cx+s*59, groundY-s*150);
    brimUnder.applyTransform (headTransform);
    g.setColour (juce::Colour (0xff010202).withAlpha (.92f));
    g.strokePath (brimUnder, juce::PathStrokeType (s*2.4f));
    g.setColour (juce::Colour (0xff777467).withAlpha (.42f));
    g.strokePath (brimUnder, juce::PathStrokeType (s*.7f));
    for (int side=-1; side<=1; side+=2)
    {
        for (int i=0; i<4; ++i)
        {
            const float px = cx + side*s*(43.0f+i*4.0f);
            const float py = groundY-s*(155.0f+(i%2)*1.5f);
            juce::Path eyeletDot;
            eyeletDot.addEllipse (px, py, s*1.8f, s*1.8f);
            eyeletDot.applyTransform (headTransform);
            g.setColour (juce::Colour (0xff777467).withAlpha (.48f));
            g.fillPath (eyeletDot);
        }
    }
    // Mask: a continuous, featureless black face covering with a shaped nose bridge.
    juce::Path maskContour;
    maskContour.startNewSubPath (cx-s*18, groundY-s*151);
    maskContour.quadraticTo (cx-s*22, groundY-s*136, cx-s*17, groundY-s*122);
    maskContour.quadraticTo (cx, groundY-s*110, cx+s*17, groundY-s*122);
    maskContour.quadraticTo (cx+s*22, groundY-s*136, cx+s*18, groundY-s*151);
    maskContour.applyTransform (headTransform);
    g.setColour (juce::Colour (0xff020303).withAlpha (.94f));
    g.fillPath (maskContour);
    g.setColour (juce::Colour (0xff77766c).withAlpha (.28f));
    g.strokePath (maskContour, juce::PathStrokeType (s*.75f));
    // Fine vertical and diagonal fabric tension folds, kept subtle and non-cartoonish.
    juce::Path maskSeams;
    maskSeams.startNewSubPath (cx, groundY-s*145);
    maskSeams.quadraticTo (cx-s*3, groundY-s*132, cx-s*1, groundY-s*119);
    maskSeams.startNewSubPath (cx-s*13, groundY-s*139);
    maskSeams.quadraticTo (cx-s*8, groundY-s*133, cx-s*8, groundY-s*126);
    maskSeams.startNewSubPath (cx+s*13, groundY-s*139);
    maskSeams.quadraticTo (cx+s*8, groundY-s*133, cx+s*8, groundY-s*126);
    maskSeams.applyTransform (headTransform);
    g.setColour (juce::Colour (0xff6d6c62).withAlpha (.25f));
    g.strokePath (maskSeams, juce::PathStrokeType (s*.65f));

    // Heavy silver chains over the chest: two distinct arcs and a small pendant.
    juce::Path chain;
    chain.startNewSubPath (cx-s*23, groundY-s*105);
    chain.cubicTo (cx-s*19, groundY-s*81, cx-s*8, groundY-s*75, cx, groundY-s*79);
    chain.cubicTo (cx+s*9, groundY-s*75, cx+s*19, groundY-s*83, cx+s*24, groundY-s*105);
    g.setColour (juce::Colour (0xff050606));
    g.strokePath (chain, juce::PathStrokeType (s*2.7f));
    g.setColour (juce::Colour (0xffa9aaa1).withAlpha (.88f));
    g.strokePath (chain, juce::PathStrokeType (s*1.15f));
    juce::Path chain2;
    chain2.startNewSubPath (cx-s*19, groundY-s*101);
    chain2.cubicTo (cx-s*15, groundY-s*87, cx-s*6, groundY-s*84, cx, groundY-s*87);
    chain2.cubicTo (cx+s*8, groundY-s*84, cx+s*16, groundY-s*89, cx+s*20, groundY-s*101);
    g.setColour (juce::Colour (0xff080909));
    g.strokePath (chain2, juce::PathStrokeType (s*2.0f));
    g.setColour (juce::Colour (0xffd0d0c5).withAlpha (.8f));
    g.strokePath (chain2, juce::PathStrokeType (s*.7f));
    juce::Path pendant;
    pendant.startNewSubPath (cx, groundY-s*79);
    pendant.lineTo (cx-s*4, groundY-s*70);
    pendant.lineTo (cx, groundY-s*64);
    pendant.lineTo (cx+s*4, groundY-s*70);
    pendant.closeSubPath();
    g.setColour (juce::Colour (0xff090a09));
    g.fillPath (pendant, juce::AffineTransform::translation (1,1));
    juce::ColourGradient silver (juce::Colour (0xffe0dfd5), cx-s*3, groundY-s*78,
                                 juce::Colour (0xff565951), cx+s*3, groundY-s*65, false);
    g.setGradientFill (silver);
    g.fillPath (pendant);
    g.setColour (juce::Colour (0xffd5d2c4).withAlpha (.7f));
    g.strokePath (pendant, juce::PathStrokeType (s*.65f));

    // Dropped shoulders and broad sleeve panels make the body read as an oversized
    // black streetwear jacket rather than a narrow cartoon coat.
    juce::Path rightSleeve;
    rightSleeve.startNewSubPath (cx+s*25, groundY-s*107);
    rightSleeve.quadraticTo (cx+s*53, groundY-s*108, cx+s*58, groundY-s*83);
    rightSleeve.lineTo (cx+s*53, groundY-s*64);
    rightSleeve.lineTo (cx+s*40, groundY-s*67);
    rightSleeve.lineTo (cx+s*39, groundY-s*91);
    rightSleeve.closeSubPath();
    juce::ColourGradient rightShade (juce::Colour (0xff252720), cx+s*55, groundY-s*100,
                                     black, cx+s*39, groundY-s*65, false);
    g.setGradientFill (rightShade);
    g.fillPath (rightSleeve);
    g.setColour (juce::Colour (0xff5e5b50).withAlpha (.42f));
    g.strokePath (rightSleeve, juce::PathStrokeType (s*.9f));
    // Hem seam and fabric creases on the oversized outer layer.
    g.setColour (juce::Colour (0xff858071).withAlpha (.26f));
    g.drawLine (cx-s*57, groundY-s*13, cx-s*22, groundY-s*10, s*.7f);
    g.drawLine (cx+s*20, groundY-s*10, cx+s*58, groundY-s*13, s*.7f);
    g.setColour (juce::Colour (0xff020303).withAlpha (.7f));
    g.drawLine (cx-s*53, groundY-s*42, cx-s*47, groundY-s*18, s*2.0f);
    g.drawLine (cx+s*51, groundY-s*44, cx+s*46, groundY-s*18, s*2.0f);

    // Fingerless work gloves and a thick cuff at the shovel hand.
    g.setColour (juce::Colour (0xff080908));
    g.fillRoundedRectangle (cx+s*38, groundY-s*108, s*19, s*7, s*2);
    g.setColour (juce::Colour (0xff777568).withAlpha (.42f));
    g.drawLine (cx+s*40, groundY-s*106, cx+s*54, groundY-s*106, s*.65f);

    // Ragged coat hem and a faint ground shadow anchor the figure in the scene.
    g.setColour (juce::Colour (0xff020302).withAlpha (.75f));
    g.fillEllipse (cx-s*72, groundY-s*5, s*155, s*10);
}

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
    ZaagTextures::drawInPath (g, p, ZaagTextures::stone(), { x, y, w, h }, .82f);
    g.setColour (yellowDim.withAlpha (alpha * .85f));
    g.strokePath (p, juce::PathStrokeType (1.2f));
    g.setColour (yellow.withAlpha (alpha * .9f));
    g.drawLine (x + w * .5f, y + h * .22f, x + w * .5f, y + h * .65f, 1.6f);
    g.drawLine (x + w * .34f, y + h * .39f, x + w * .66f, y + h * .39f, 1.6f);
}


void drawTombstoneCrest (juce::Graphics& g, const juce::String& id,
                         float cx, float cy, float s)
{
    const auto bone = juce::Colour (0xffd8c58a).withAlpha (.82f);
    const auto shade = juce::Colour (0xff090805).withAlpha (.92f);
    const auto brass = juce::Colour (0xffc39a43).withAlpha (.86f);
    if (id == "punch" || id == "grit")
    {
        drawSkullEmblem (g, cx, cy, s * 1.08f, .88f);
        if (id == "grit")
        {
            g.setColour (brass);
            g.drawLine (cx-s*.64f, cy+s*.52f, cx+s*.64f, cy-s*.52f, 1.4f);
            g.drawLine (cx-s*.64f, cy-s*.52f, cx+s*.64f, cy+s*.52f, 1.4f);
        }
    }
    else if (id == "drop")
    {
        g.setColour (brass);
        g.fillEllipse (cx-s*.34f, cy-s*.43f, s*.68f, s*.68f);
        g.setColour (shade);
        g.fillEllipse (cx-s*.12f, cy-s*.53f, s*.62f, s*.62f);
        g.setColour (bone);
        g.drawEllipse (cx-s*.34f, cy-s*.43f, s*.68f, s*.68f, 1.0f);
        g.fillEllipse (cx+s*.30f, cy+s*.34f, s*.09f, s*.09f);
    }
    else if (id == "decay")
    {
        juce::Path hourglass;
        hourglass.startNewSubPath (cx-s*.35f, cy-s*.42f);
        hourglass.lineTo (cx+s*.35f, cy-s*.42f);
        hourglass.lineTo (cx+s*.08f, cy);
        hourglass.lineTo (cx+s*.35f, cy+s*.42f);
        hourglass.lineTo (cx-s*.35f, cy+s*.42f);
        hourglass.lineTo (cx-s*.08f, cy);
        hourglass.closeSubPath();
        g.setColour (shade); g.strokePath (hourglass, juce::PathStrokeType (2.8f));
        g.setColour (brass); g.strokePath (hourglass, juce::PathStrokeType (1.25f));
        g.setColour (bone);
        g.drawLine (cx-s*.22f, cy-s*.29f, cx+s*.22f, cy-s*.29f, 1.0f);
        g.drawLine (cx-s*.22f, cy+s*.29f, cx+s*.22f, cy+s*.29f, 1.0f);
        g.fillEllipse (cx-s*.045f, cy-s*.045f, s*.09f, s*.09f);
    }
    else if (id == "fold")
    {
        juce::Path bolt;
        bolt.startNewSubPath (cx+s*.10f, cy-s*.48f);
        bolt.lineTo (cx-s*.28f, cy+s*.02f);
        bolt.lineTo (cx-s*.015f, cy+s*.02f);
        bolt.lineTo (cx-s*.12f, cy+s*.48f);
        bolt.lineTo (cx+s*.30f, cy-s*.08f);
        bolt.lineTo (cx+s*.045f, cy-s*.08f);
        bolt.closeSubPath();
        g.setColour (shade); g.strokePath (bolt, juce::PathStrokeType (3.0f));
        g.setColour (brass); g.fillPath (bolt);
        g.setColour (bone); g.strokePath (bolt, juce::PathStrokeType (.8f));
    }
    else if (id == "sub")
    {
        for (int ring=0; ring<3; ++ring)
        {
            const float rr = s * (.22f + ring*.17f);
            g.setColour (shade); g.drawEllipse (cx-rr, cy-rr, rr*2, rr*2, 3.0f);
            g.setColour (brass.withAlpha (.78f-ring*.16f));
            g.drawEllipse (cx-rr, cy-rr, rr*2, rr*2, 1.15f);
        }
        g.setColour (bone); g.fillEllipse (cx-s*.055f, cy-s*.055f, s*.11f, s*.11f);
    }
    else if (id == "tone")
    {
        juce::Path fleur;
        fleur.startNewSubPath (cx, cy+s*.43f);
        fleur.cubicTo (cx-s*.10f, cy+s*.12f, cx-s*.42f, cy-s*.02f, cx-s*.25f, cy-s*.34f);
        fleur.cubicTo (cx-s*.12f, cy-s*.50f, cx-s*.035f, cy-s*.19f, cx, cy-s*.12f);
        fleur.cubicTo (cx+s*.035f, cy-s*.19f, cx+s*.12f, cy-s*.50f, cx+s*.25f, cy-s*.34f);
        fleur.cubicTo (cx+s*.42f, cy-s*.02f, cx+s*.10f, cy+s*.12f, cx, cy+s*.43f);
        fleur.closeSubPath();
        g.setColour (shade); g.strokePath (fleur, juce::PathStrokeType (3.0f));
        g.setColour (brass); g.fillPath (fleur);
        g.setColour (bone); g.strokePath (fleur, juce::PathStrokeType (.9f));
    }
    else if (id == "output")
    {
        juce::Path crown;
        crown.startNewSubPath (cx-s*.42f, cy+s*.26f);
        crown.lineTo (cx-s*.32f, cy-s*.26f);
        crown.lineTo (cx-s*.08f, cy-s*.035f);
        crown.lineTo (cx, cy-s*.43f);
        crown.lineTo (cx+s*.10f, cy-s*.035f);
        crown.lineTo (cx+s*.34f, cy-s*.26f);
        crown.lineTo (cx+s*.42f, cy+s*.26f);
        crown.closeSubPath();
        g.setColour (shade); g.strokePath (crown, juce::PathStrokeType (3.0f));
        g.setColour (brass); g.fillPath (crown);
        g.setColour (bone); g.strokePath (crown, juce::PathStrokeType (1.0f));
        g.drawLine (cx-s*.32f, cy+s*.37f, cx+s*.32f, cy+s*.37f, 1.5f);
    }
    else
    {
        juce::Path cross;
        cross.addRoundedRectangle (cx-s*.07f, cy-s*.43f, s*.14f, s*.86f, s*.035f);
        cross.addRoundedRectangle (cx-s*.34f, cy-s*.15f, s*.68f, s*.14f, s*.035f);
        g.setColour (shade); g.strokePath (cross, juce::PathStrokeType (3.0f));
        g.setColour (brass); g.fillPath (cross);
        g.setColour (bone); g.strokePath (cross, juce::PathStrokeType (.8f));
    }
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
                           float pos, float start, float end, juce::Slider& slider) override
    {
        if (slider.getName() == "pitch")
            return;

        const bool hot = slider.isMouseOverOrDragging();
        const double clock = juce::Time::getMillisecondCounterHiRes() * .001;
        const float pulse = .5f + .5f * std::sin ((float) clock * 2.7f + (float) slider.getName().length());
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

        // Machined mounting socket beneath each tombstone control: a dark
        // steel flange, worn brass retaining ring, index notches and real bolts.
        const float socketW = r * 1.92f, socketH = r * 1.78f;
        const juce::Rectangle<float> socket (cx-socketW*.5f, cy-socketH*.5f,
                                              socketW, socketH);
        g.setColour (juce::Colour (0xff010201).withAlpha (.98f));
        g.fillEllipse (socket.expanded (2.5f).translated (1.0f, 3.0f));
        juce::ColourGradient flange (juce::Colour (0xff766039), socket.getX(), socket.getY(),
                                     juce::Colour (0xff090a07), socket.getRight(), socket.getBottom(), false);
        g.setGradientFill (flange);
        g.fillEllipse (socket);
        g.setColour (juce::Colour (0xffc19a4a).withAlpha (.58f));
        g.drawEllipse (socket.reduced (1.0f), 1.15f);
        g.setColour (juce::Colour (0xff020302).withAlpha (.95f));
        g.drawEllipse (socket.reduced (3.0f), 1.4f);
        g.setColour (juce::Colour (0xffffe2a0).withAlpha (.24f));
        juce::Path socketHighlight;
        socketHighlight.addCentredArc (cx, cy, socket.getWidth()*.5f-2.0f,
                                       socket.getHeight()*.5f-2.0f, 0.0f,
                                       juce::MathConstants<float>::pi*1.12f,
                                       juce::MathConstants<float>::pi*1.88f, true);
        g.strokePath (socketHighlight, juce::PathStrokeType (1.0f));
        // Engraved index marks are fixed to the socket, not the moving value.
        for (int tick=0; tick<24; ++tick)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) tick / 24.0f;
            const float rx = socket.getWidth()*.5f, ry = socket.getHeight()*.5f;
            const float inner = tick % 3 == 0 ? .83f : .90f;
            const float x1 = cx + std::cos (a)*rx*inner;
            const float y1 = cy + std::sin (a)*ry*inner;
            const float x2 = cx + std::cos (a)*rx*.96f;
            const float y2 = cy + std::sin (a)*ry*.96f;
            g.setColour (tick % 3 == 0 ? juce::Colour (0xffffd77b).withAlpha (.72f)
                                       : juce::Colour (0xff080805).withAlpha (.85f));
            g.drawLine (x1, y1, x2, y2, tick % 3 == 0 ? 1.0f : .65f);
        }
        drawRivet (g, cx-socketW*.34f, cy, r*.075f);
        drawRivet (g, cx+socketW*.34f, cy, r*.075f);

        // A low, breathing ember remains under every stone; touch wakes the rune.
        g.setColour (yellow.withAlpha (hot ? .075f + pulse*.075f : .018f + pulse*.018f));
        g.fillEllipse (cx-r*1.18f, cy-r*1.18f, r*2.36f, r*2.36f);
        if (hot)
        {
            g.setColour (yellowHot.withAlpha (.12f + pulse*.12f));
            g.drawEllipse (cx-r*1.10f, cy-r*1.10f, r*2.20f, r*2.20f, 2.0f);
        }

        // Deep cast shadow and a visible stone side-wall: the control is a
        // physical slab seated above the console, not a flat icon.
        g.setColour (juce::Colour (0xff020201));
        g.fillPath (tomb, juce::AffineTransform::translation (2.0f, 6.0f));
        juce::ColourGradient sideFace (juce::Colour (0xff51452b), cx-r, top+r*.18f,
                                       juce::Colour (0xff050604), cx+r, cy+r+5.0f, false);
        g.setGradientFill (sideFace);
        g.fillPath (tomb, juce::AffineTransform::translation (1.6f, 3.8f));
        g.setColour (juce::Colour (0xff010201).withAlpha (.9f));
        g.strokePath (tomb, juce::PathStrokeType (2.4f),
                      juce::AffineTransform::translation (1.6f, 3.8f));

        juce::ColourGradient body (juce::Colour (0xff8a7548), cx-r, top,
                                   juce::Colour (0xff080805), cx+r, cy+r, false);
        g.setGradientFill (body); g.fillPath (tomb);
        ZaagTextures::drawInPath (g, tomb, ZaagTextures::stone(), { cx-r, top, r*2.0f, r*2.0f }, .98f);

        // A split bevel catches the upper-left light and falls into soot on the
        // lower-right edge, giving the carved slab a real machined perimeter.
        juce::Path upperBevel;
        upperBevel.startNewSubPath (cx, top+r*.10f);
        upperBevel.lineTo (cx-r*.68f, top+r*.42f);
        upperBevel.lineTo (cx-r*.68f, cy+r*.68f);
        g.setColour (juce::Colour (0xffffe8a0).withAlpha (.24f));
        g.strokePath (upperBevel, juce::PathStrokeType (1.35f));
        juce::Path lowerBevel;
        lowerBevel.startNewSubPath (cx+r*.68f, top+r*.42f);
        lowerBevel.lineTo (cx+r*.68f, cy+r*.72f);
        lowerBevel.lineTo (cx+r*.43f, cy+r*.91f);
        lowerBevel.lineTo (cx-r*.43f, cy+r*.91f);
        g.setColour (juce::Colour (0xff010201).withAlpha (.9f));
        g.strokePath (lowerBevel, juce::PathStrokeType (2.0f));

        juce::Path bevel;
        bevel.startNewSubPath (cx, top+r*.10f);
        bevel.lineTo (cx+r*.61f, top+r*.47f);
        bevel.lineTo (cx+r*.61f, cy+r*.70f);
        bevel.quadraticTo (cx+r*.61f, cy+r*.82f, cx+r*.43f, cy+r*.82f);
        bevel.lineTo (cx-r*.43f, cy+r*.82f);
        bevel.quadraticTo (cx-r*.61f, cy+r*.82f, cx-r*.61f, cy+r*.70f);
        bevel.lineTo (cx-r*.61f, top+r*.47f);
        bevel.closeSubPath();
        g.setColour (juce::Colour (0xffa58a4b).withAlpha (.24f));
        g.strokePath (bevel, juce::PathStrokeType (1.0f));
        g.setColour (juce::Colour (0xff050503).withAlpha (.72f));
        g.strokePath (tomb, juce::PathStrokeType (3.0f));
        g.setColour (yellowDim.withAlpha (.88f));
        g.strokePath (tomb, juce::PathStrokeType (1.2f));
        // A second fine highlight along the upper bevel adds a machined edge.
        juce::Path topGlint;
        topGlint.startNewSubPath (cx, top+r*.10f);
        topGlint.lineTo (cx+r*.59f, top+r*.47f);
        g.setColour (juce::Colour (0xffffe8a0).withAlpha (hot ? .72f : .34f));
        g.strokePath (topGlint, juce::PathStrokeType (1.15f));

        // Each control receives its own engraved cemetery insignia.
        drawTombstoneCrest (g, slider.getName(), cx, top+r*.42f, r*.39f);

        // Chipped corners, mineral streaks and tiny brass fasteners.
        for (int i=0; i<7; ++i)
        {
            const float sx = (i % 2 == 0 ? -1.0f : 1.0f);
            const float yy = top + r*(.49f + .055f*i);
            const float xx = cx + sx*r*(.58f - .018f*i);
            g.setColour (juce::Colour (0xff080704).withAlpha (.62f));
            g.drawLine (xx, yy, xx-sx*r*.045f, yy+r*.035f, .8f);
        }
        drawRivet (g, cx-r*.53f, top+r*.49f, r*.043f);
        drawRivet (g, cx+r*.53f, top+r*.49f, r*.043f);
        drawRivet (g, cx-r*.53f, cy+r*.70f, r*.055f);
        drawRivet (g, cx+r*.53f, cy+r*.70f, r*.055f);

        juce::Path inner;
        inner.addRoundedRectangle (cx-r*.49f, cy-r*.04f, r*.98f, r*.83f, 5.0f);
        juce::ColourGradient inset (juce::Colour (0xff292313), cx-r*.4f, cy-r*.02f,
                                    juce::Colour (0xff080805), cx+r*.4f, cy+r*.78f, false);
        g.setGradientFill (inset); g.fillPath (inner);
        g.setColour (juce::Colour (0xffb08a37).withAlpha (.72f));
        g.strokePath (inner, juce::PathStrokeType (1.0f));
        g.setColour (juce::Colour (0xffffe7a0).withAlpha (.12f));
        g.drawLine (cx-r*.42f, cy+r*.03f, cx+r*.42f, cy+r*.03f, .8f);

        const float angle = start + pos * (end-start);
        // Recessed brass dial track with engraved tick marks.
        g.setColour (juce::Colour (0xff030302).withAlpha (.9f));
        g.drawEllipse (cx-r*.83f, cy-r*.83f, r*1.66f, r*1.66f, 4.0f);
        g.setColour (yellow.withAlpha (.30f));
        g.drawEllipse (cx-r*.83f, cy-r*.83f, r*1.66f, r*1.66f, 1.0f);
        for (int tick=0; tick<=10; ++tick)
        {
            const float a = start + (end-start) * tick / 10.0f;
            const float innerR = r*.72f, outerR = r*.80f;
            g.setColour (tick/10.0f <= pos ? yellowHot.withAlpha (.85f)
                                            : yellowDim.withAlpha (.58f));
            g.drawLine (cx+std::cos(a)*innerR, cy+std::sin(a)*innerR,
                        cx+std::cos(a)*outerR, cy+std::sin(a)*outerR,
                        tick==0 || tick==10 ? 1.8f : 1.0f);
        }
        // A single restrained value arc; no secondary sweep while dragging.
        juce::Path valueArc;
        valueArc.addCentredArc (cx, cy, r*1.045f, r*1.045f, 0.0f,
                                start, start + (end-start)*pos, true);
        g.setColour (yellow.withAlpha (.18f + pulse*.10f));
        g.strokePath (valueArc, juce::PathStrokeType (hot ? 3.0f : 1.7f));

        // The pointer is a raised, tapered brass inlay, not a floating line.
        juce::Path pointer;
        const juce::Point<float> tip (cx+std::cos(angle)*r*.57f, cy+std::sin(angle)*r*.57f);
        const juce::Point<float> base (cx+std::cos(angle)*r*.12f, cy+std::sin(angle)*r*.12f);
        const juce::Point<float> normal (-std::sin(angle)*r*.035f, std::cos(angle)*r*.035f);
        pointer.startNewSubPath (base+normal);
        pointer.lineTo (tip);
        pointer.lineTo (base-normal);
        pointer.closeSubPath();
        g.setColour (juce::Colour (0xff050402).withAlpha (.9f));
        g.fillPath (pointer, juce::AffineTransform::translation (1.0f, 1.5f));
        juce::ColourGradient pointerMetal (juce::Colour (0xfffff0a0), base.x, base.y,
                                           juce::Colour (0xff9b6b13), tip.x, tip.y, false);
        g.setGradientFill (pointerMetal); g.fillPath (pointer);
        g.setColour (juce::Colour (0xffffe28a));
        g.fillEllipse (cx-3.2f, cy-3.2f, 6.4f, 6.4f);
        g.setColour (juce::Colour (0xff3b290b));
        g.drawEllipse (cx-3.2f, cy-3.2f, 6.4f, 6.4f, 1.0f);
        g.setColour (juce::Colour (0xff050402).withAlpha (.85f));
        g.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (11.0f));
        g.drawText ("RIP", (int)(cx-r*.26f)+.6f, (int)(cy+r*.46f)+.8f, (int)(r*.52f), 10,
                    juce::Justification::centred);
        g.setColour (parchment.withAlpha (.82f));
        g.drawText ("RIP", (int)(cx-r*.26f), (int)(cy+r*.46f), (int)(r*.52f), 10,
                    juce::Justification::centred);
    }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        const auto bounds = label.getLocalBounds();
        const auto text = label.getText();
        const auto justification = label.getJustificationType();
        g.setFont (label.getFont());
        g.setColour (juce::Colour (0xff020201).withAlpha (label.isEnabled() ? .95f : .45f));
        g.drawFittedText (text, bounds.translated (1, 2), justification, 1);
        g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : .45f));
        g.drawFittedText (text, bounds, justification, 1);
        if (bounds.getHeight() >= 17)
        {
            const float cy = bounds.getBottom() - 2.0f;
            const float half = juce::jmin (bounds.getWidth() * .23f, 34.0f);
            g.setColour (juce::Colour (0xff9a7429).withAlpha (.58f));
            g.drawLine (bounds.getCentreX() - half, cy, bounds.getCentreX() - 5.0f, cy, .7f);
            g.drawLine (bounds.getCentreX() + 5.0f, cy, bounds.getCentreX() + half, cy, .7f);
            juce::Path diamond;
            diamond.addTriangle (bounds.getCentreX(), cy-2.0f, bounds.getCentreX()+2.0f, cy,
                                 bounds.getCentreX(), cy+2.0f);
            diamond.addTriangle (bounds.getCentreX(), cy-2.0f, bounds.getCentreX()-2.0f, cy,
                                 bounds.getCentreX(), cy+2.0f);
            g.fillPath (diamond);
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float, juce::Slider::SliderStyle style,
                           juce::Slider& slider) override
    {
        if (slider.getName() != "pitch" || style != juce::Slider::LinearVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height,
                                                     sliderPos, 0.0f, 0.0f, style, slider);
            return;
        }

        const float cx = x + width * .5f;
        // Use the same exact endpoints for the scale and the thumb. JUCE's
        // default linear-slider thumb inset otherwise leaves a visible gap at
        // the lower end of this custom tombstone rail.
        const float top = y + 13.0f, bottom = y + height - 13.0f;
        const float markerPos = juce::jmap ((float) slider.getValue(),
                                            (float) slider.getMinimum(),
                                            (float) slider.getMaximum(), bottom, top);
        const float trackW = juce::jmin (14.0f, width * .20f);
        const bool hot = slider.isMouseOverOrDragging();

        juce::Rectangle<float> track (cx-trackW*.5f, top, trackW, bottom-top);
        g.setColour (juce::Colour (0xff020201).withAlpha (.95f));
        g.fillRoundedRectangle (track.expanded (3.0f), 6.0f);
        juce::ColourGradient stoneTrack (juce::Colour (0xff6b5931), cx-trackW*.5f, top,
                                         juce::Colour (0xff090906), cx+trackW*.5f, bottom, false);
        g.setGradientFill (stoneTrack);
        g.fillRoundedRectangle (track, 4.0f);
        g.setColour (yellowDim.withAlpha (.9f));
        g.drawRoundedRectangle (track, 4.0f, 1.0f);
        // Pitch rail is held by a pair of recessed clamp brackets.
        for (float yy : { top+4.0f, bottom-4.0f })
        {
            juce::Rectangle<float> clamp (cx-trackW*.5f-5.0f, yy-3.0f, trackW+10.0f, 6.0f);
            juce::ColourGradient clampMetal (juce::Colour (0xff92743b), clamp.getX(), clamp.getY(),
                                              juce::Colour (0xff17150d), clamp.getRight(), clamp.getBottom(), false);
            g.setGradientFill (clampMetal);
            g.fillRoundedRectangle (clamp, 1.8f);
            g.setColour (juce::Colour (0xffd5b66b).withAlpha (.58f));
            g.drawRoundedRectangle (clamp, 1.8f, .8f);
            drawRivet (g, clamp.getX()+2.2f, clamp.getCentreY(), 1.35f);
            drawRivet (g, clamp.getRight()-2.2f, clamp.getCentreY(), 1.35f);
        }

        // Twenty-four semitone divisions with a brighter C / zero reference.
        for (int st=-24; st<=24; ++st)
        {
            const float yy = juce::jmap ((float) st, -24.0f, 24.0f, bottom, top);
            const float len = st == 0 ? width*.31f : (st % 12 == 0 ? width*.23f : (st % 2 == 0 ? width*.16f : width*.10f));
            g.setColour (st == 0 ? yellowHot : (st % 12 == 0 ? parchment.withAlpha (.8f) : yellowDim.withAlpha (.55f)));
            g.drawLine (cx-len, yy, cx+len, yy, st == 0 ? 2.0f : .8f);
        }

        // The moving brass tombstone marker snaps exactly to each semitone.
        juce::Path thumb;
        const float th = 11.0f, tw = juce::jmin (width*.62f, 42.0f);
        thumb.startNewSubPath (cx, markerPos-th);
        thumb.lineTo (cx+tw*.5f, markerPos-th*.48f);
        thumb.lineTo (cx+tw*.5f, markerPos+th*.48f);
        thumb.lineTo (cx, markerPos+th);
        thumb.lineTo (cx-tw*.5f, markerPos+th*.48f);
        thumb.lineTo (cx-tw*.5f, markerPos-th*.48f);
        thumb.closeSubPath();
        if (hot)
        {
            g.setColour (yellow.withAlpha (.16f));
            g.fillEllipse (cx-tw*.85f, markerPos-th*1.45f, tw*1.7f, th*2.9f);
        }
        g.setColour (juce::Colour (0xff020201));
        g.fillPath (thumb, juce::AffineTransform::translation (1.5f, 2.5f));
        juce::ColourGradient brass (juce::Colour (0xffffefad), cx-tw*.5f, markerPos-th,
                                    juce::Colour (0xff77500d), cx+tw*.5f, markerPos+th, false);
        g.setGradientFill (brass);
        g.fillPath (thumb);
        g.setColour (juce::Colour (0xffffe9a0).withAlpha (.9f));
        g.strokePath (thumb, juce::PathStrokeType (1.0f));
        g.setColour (juce::Colour (0xff3b290b));
        g.drawLine (cx-tw*.24f, markerPos, cx+tw*.24f, markerPos, 1.2f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const auto face = r.reduced (1.0f);
        // Button caps are cast-metal switch plates with a recessed centre.
        g.setColour (juce::Colour (0xff010201).withAlpha (.96f));
        g.fillRoundedRectangle (r.translated (1.5f, 2.8f), 5.0f);
        juce::ColourGradient housing (juce::Colour (0xff5a4a2d), r.getX(), r.getY(),
                                      juce::Colour (0xff080906), r.getRight(), r.getBottom(), false);
        g.setGradientFill (housing);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (juce::Colour (0xffb18a3d).withAlpha (.48f));
        g.drawRoundedRectangle (r.reduced (.5f), 4.5f, 1.0f);
        juce::ColourGradient inset (juce::Colour (0xff090a07), face.getX(), face.getY(),
                                    juce::Colour (0xff242013), face.getRight(), face.getBottom(), false);
        g.setGradientFill (inset);
        g.fillRoundedRectangle (face.reduced (2.0f), 3.5f);
        g.setColour (juce::Colour (0xff020302).withAlpha (.95f));
        g.drawRoundedRectangle (face.reduced (2.0f), 3.5f, 1.2f);
        g.setColour (juce::Colour (0xffffe4a0).withAlpha (over || down ? .46f : .18f));
        g.drawLine (face.getX()+6.0f, face.getY()+2.0f,
                    face.getRight()-6.0f, face.getY()+2.0f, .8f);
        g.setColour (juce::Colour (0xff000000).withAlpha (.78f));
        g.drawLine (face.getX()+6.0f, face.getBottom()-2.0f,
                    face.getRight()-6.0f, face.getBottom()-2.0f, 1.0f);
        if (b.getToggleState() || down)
        {
            g.setColour (yellow.withAlpha (.20f));
            g.fillRoundedRectangle (face.reduced (3.0f).translated (0.0f, down ? 1.0f : 0.0f), 3.0f);
            g.setColour (yellowHot.withAlpha (.34f));
            g.drawRoundedRectangle (face.reduced (3.0f), 3.0f, .8f);
        }
        // Tiny corner screw heads reinforce the industrial switch cassette.
        const float screw = juce::jlimit (1.25f, 2.0f, r.getHeight()*.085f);
        drawRivet (g, r.getX()+5.0f, r.getCentreY(), screw);
        drawRivet (g, r.getRight()-5.0f, r.getCentreY(), screw);
    }
};
}

ZaagForgeAudioProcessorEditor::ZaagForgeAudioProcessorEditor (ZaagForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // The processor owns this one-shot flag, not the editor. Hosts may destroy
    // and recreate editors when hiding/showing a plug-in window.
    startupComplete = !processor.claimStartupAnimation();
    startupFrame = startupComplete ? 180 : 0;

    lookAndFeel = std::make_unique<GraveyardLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

   #if defined(ZAAG_HAS_VISUAL_ASSETS)
    backgroundImage = juce::ImageCache::getFromMemory (BinaryData::background_png, (size_t) BinaryData::background_pngSize);
    logoImage = juce::ImageCache::getFromMemory (BinaryData::logo_png, (size_t) BinaryData::logo_pngSize);
    gravediggerImage = juce::ImageCache::getFromMemory (BinaryData::gravedigger_png, (size_t) BinaryData::gravedigger_pngSize);
    chainTrimImage = juce::ImageCache::getFromMemory (BinaryData::chain_trim_png, (size_t) BinaryData::chain_trim_pngSize);
    skullImage = juce::ImageCache::getFromMemory (BinaryData::skull_large_png, (size_t) BinaryData::skull_large_pngSize);
    angelLeftImage = juce::ImageCache::getFromMemory (BinaryData::angel_left_png, (size_t) BinaryData::angel_left_pngSize);
    angelRightImage = juce::ImageCache::getFromMemory (BinaryData::angel_right_png, (size_t) BinaryData::angel_right_pngSize);
   #endif

    title.setText ("ZAAG LOOPA", juce::dontSendNotification);
    title.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (72.0f));
    title.setColour (juce::Label::textColourId, yellow);
    addAndMakeVisible (title);
    title.setVisible (false);
    subtitle.setText ("MODULAR ZAAG KICK CONSTRUCTOR  /  SIX FEET UNDER", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold).withName ("Arial")));
    subtitle.setColour (juce::Label::textColourId, parchment);
    addAndMakeVisible (subtitle);
    subtitle.setVisible (false);
    footer.setText ("ZAAG KICK FACTORY FROM HELL     •     MIDI IN  •  NOTE-TRIGGERED", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold).withName ("Arial")));
    footer.setColour (juce::Label::textColourId, yellowDim);
    addAndMakeVisible (footer);

    const std::array<const char*, 30> ids {
        "pitch", "drop", "punch", "decay", "tail", "grit", "fold", "sub", "tone", "output",
        "osc1_wave", "osc2_wave", "osc2_tune", "osc2_level", "fm_amount",
        "env_attack", "env_decay", "env_sustain", "env_release",
        "lfo_rate", "lfo_depth", "lfo_wave", "lfo_target",
        "reverb", "delay", "crush", "bits", "stutter", "lpf", "hpf"
    };
    const std::array<const char*, 30> names {
        "PITCH", "DROP", "PUNCH", "DECAY", "TAIL", "DRIVE", "FOLD", "SUB",
        "TONE", "MASTER", "OSC 1", "OSC 2", "TUNE", "LEVEL", "FM",
        "A", "D", "S", "R", "LFO RATE", "LFO DEPTH", "LFO WAVE", "LFO TARGET",
        "REVERB", "DELAY", "CRUSH", "BITS", "STUTTER", "LPF", "HPF"
    };
    for (size_t i = 0; i < controls.size(); ++i)
    {
        controls[i] = std::make_unique<Control>();
        auto& c = *controls[i];
        c.label.setText (names[i], juce::dontSendNotification);
        c.label.setJustificationType (juce::Justification::centred);
        c.label.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (15.0f));
        c.label.setColour (juce::Label::textColourId, parchment);
        addAndMakeVisible (c.label);
        c.isChoice = (i == 10 || i == 11 || i == 21 || i == 22);
        c.advanced = (i != 5 && i != 8 && i < 23);
        if (c.isChoice)
        {
            if (i == 22)
            {
                c.choice.addItem ("OFF", 1); c.choice.addItem ("PITCH", 2);
                c.choice.addItem ("DRIVE", 3); c.choice.addItem ("FOLD", 4);
                c.choice.addItem ("TAIL", 5); c.choice.addItem ("SUB", 6);
                c.choice.addItem ("TONE", 7);
            }
            else
            {
                c.choice.addItem ("SINE", 1); c.choice.addItem ("SAW", 2);
                c.choice.addItem ("SQUARE", 3); c.choice.addItem ("TRIANGLE", 4);
            }
            addAndMakeVisible (c.choice);
            c.choiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
                (processor.parameters, ids[i], c.choice);
        }
        else
        {
            c.slider.setName (ids[i]);
            if (i == 0)
            {
                c.slider.setSliderStyle (juce::Slider::LinearVertical);
                c.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                c.slider.setNumDecimalPlacesToDisplay (2);
                c.slider.textFromValueFunction = [] (double value)
                {
                    static const char* notes[] = { "C", "C#", "D", "D#", "E", "F",
                                                   "F#", "G", "G#", "A", "A#", "B" };
                    const int st = juce::roundToInt (value);
                    const int note = ((st % 12) + 12) % 12;
                    const int octave = 2 + (int) std::floor (st / 12.0);
                    const juce::String sign = st > 0 ? "+" : "";
                    return juce::String (notes[note]) + juce::String (octave)
                         + "  (" + sign + juce::String ((double) st, 2) + " st)";
                };
                c.slider.valueFromTextFunction = [] (const juce::String& text)
                {
                    return text.getDoubleValue();
                };
            }
            else
            {
                c.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                c.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            }
            c.slider.setPopupDisplayEnabled (true, true, this);
            c.slider.setColour (juce::Slider::textBoxTextColourId, yellowHot);
            c.slider.setColour (juce::Slider::textBoxBackgroundColourId, voidBlack);
            c.slider.setColour (juce::Slider::textBoxOutlineColourId, yellowDim);
            addAndMakeVisible (c.slider);
            c.sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                (processor.parameters, ids[i], c.slider);
        }
    }

    // Four-band saturation workbench. These controls were previously laid out
    // in resized(), but never added to the component tree or attached to APVTS.
    multibandToggle.setClickingTogglesState (true);
    multibandToggle.setTooltip ("Enable or bypass the four-band saturator");
    multibandToggle.setColour (juce::ToggleButton::textColourId, yellowHot);
    multibandToggle.setColour (juce::ToggleButton::tickColourId, yellow);
    multibandToggle.setColour (juce::ToggleButton::tickDisabledColourId, yellowDim);
    addAndMakeVisible (multibandToggle);
    satEnableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
        (processor.parameters, "sat_enable", multibandToggle);

    const std::array<const char*, 4> satIds { "sat_low", "sat_lowmid", "sat_highmid", "sat_high" };
    const std::array<const char*, 4> satNames { "LOW", "LOW-MID", "HIGH-MID", "HIGH" };
    const juce::StringArray satTypes { "SOFT CLIP", "HARD CLIP", "TUBE", "TAPE", "FOLD", "DIODE" };
    for (int band = 0; band < 4; ++band)
    {
        auto& label = satBandLabels[(size_t) band];
        label.setText (satNames[(size_t) band], juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (12.0f));
        label.setColour (juce::Label::textColourId, parchment);
        addAndMakeVisible (label);

        auto& drive = satDriveSliders[(size_t) band];
        drive.setSliderStyle (juce::Slider::LinearHorizontal);
        drive.setTextBoxStyle (juce::Slider::TextBoxRight, false, 42, 16);
        drive.setNumDecimalPlacesToDisplay (1);
        drive.setColour (juce::Slider::trackColourId, yellowDim);
        drive.setColour (juce::Slider::thumbColourId, yellowHot);
        drive.setColour (juce::Slider::backgroundColourId, voidBlack);
        drive.setColour (juce::Slider::textBoxTextColourId, yellowHot);
        drive.setColour (juce::Slider::textBoxBackgroundColourId, voidBlack);
        drive.setColour (juce::Slider::textBoxOutlineColourId, yellowDim);
        drive.setTooltip (juce::String (satNames[(size_t) band]) + " band drive (dB)");
        addAndMakeVisible (drive);
        satDriveAttachments[(size_t) band] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                (processor.parameters, satIds[(size_t) band], drive);

        auto& type = satTypeBoxes[(size_t) band];
        for (int item = 0; item < satTypes.size(); ++item)
            type.addItem (satTypes[item], item + 1);
        type.setTooltip (juce::String (satNames[(size_t) band]) + " saturation algorithm");
        addAndMakeVisible (type);
        satTypeAttachments[(size_t) band] =
            std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
                (processor.parameters, juce::String (satIds[(size_t) band]) + "_type", type);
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

    // The title is custom-painted; a mouse hit-test opens its About plaque.
    aboutCloseButton.onClick = [this] { aboutOpen = false; setEasyMode (easyMode); repaint(); };
    addAndMakeVisible (aboutCloseButton);
    setSize (1280, 800);
    setResizable (true, true);
    setResizeLimits (1120, 700, 1920, 1200);
    setEasyMode (true);
    startTimerHz (30);
}

ZaagForgeAudioProcessorEditor::~ZaagForgeAudioProcessorEditor()
{
    // Tear down every message-thread activity and APVTS listener while the
    // processor is still alive. Some hosts destroy a plug-in immediately after
    // removing its rack slot; leaving attachments/popup components to unwind
    // during the base Component destructor can stall that unload path.
    stopTimer();

    easyButton.onClick = nullptr;
    proButton.onClick = nullptr;
    randomButton.onClick = nullptr;
    resetButton.onClick = nullptr;
    aboutCloseButton.onClick = nullptr;

    satEnableAttachment.reset();
    for (int band = 0; band < 4; ++band)
    {
        satDriveAttachments[(size_t) band].reset();
        satTypeAttachments[(size_t) band].reset();
    }

    for (auto& control : controls)
    {
        if (control == nullptr)
            continue;
        control->slider.setPopupDisplayEnabled (false, false, nullptr);
        control->sliderAttachment.reset();
        control->choiceAttachment.reset();
    }

    transitionItems.clear();
    incomingTransitionItems.clear();
    setLookAndFeel (nullptr);
}

void ZaagForgeAudioProcessorEditor::setEasyMode (bool easy)
{
    const bool changingMode = startupComplete && !aboutOpen && easy != easyMode;

    // Capture complete workbench tiles, not just JUCE child controls. The
    // snapshot includes the custom-painted tombstones, glass bezels, waveform,
    // spectrum, labels and any controls layered over those surfaces.
    auto captureWorkbench = [this] (std::vector<TransitionItem>& destination, bool mode)
    {
        destination.clear();
        const auto full = createComponentSnapshot (getLocalBounds(), true, 1.0f);
        if (full.isNull())
            return;

        const float W = (float) getWidth(), H = (float) getHeight();
        auto addTile = [&] (juce::Rectangle<float> area)
        {
            auto bounds = area.getSmallestIntegerContainer().getIntersection (getLocalBounds());
            if (bounds.isEmpty())
                return;
            auto tile = full.getClippedImage (bounds);
            if (!tile.isNull())
                destination.push_back ({ std::move (tile), bounds });
        };

        const float margin = W*.035f;
        const float easyGap = W*.018f;
        const float easyTopCell = (W-2.0f*margin-3.0f*easyGap)/4.0f;
        const float easyBottomCell = (W-2.0f*margin-4.0f*easyGap)/5.0f;
        const float topY = H*.190f, bottomY = H*.575f;

        for (int i=0; i<9; ++i)
        {
            const bool topRow = i < 4;
            const int col = topRow ? i : i-4;
            const float cardW = topRow ? easyTopCell : easyBottomCell;
            const float x = margin + col*(cardW+easyGap);
            const float y = mode ? (topRow ? H*.185f : H*.475f) : (topRow ? topY : bottomY);
            const float cardH = mode ? (topRow ? H*.215f : H*.235f) : (topRow ? H*.145f : H*.215f);
            addTile ({ x-5.0f, y-5.0f, cardW+10.0f, cardH+28.0f });
        }

        const float displayY = mode ? H*.745f : H*.385f;
        const float displayH = mode ? H*.135f : H*.155f;
        const float leftX = mode ? W*.105f : W*.045f;
        const float leftW = mode ? W*.79f : W*.405f;
        addTile ({ leftX-23.0f, displayY-25.0f, leftW+46.0f, displayH+34.0f });
        if (!mode)
            addTile ({ W*.475f-7.0f, displayY-25.0f, W*.405f+14.0f, displayH+34.0f });
    };

    if (changingMode)
        captureWorkbench (transitionItems, easyMode);

    easyMode = easy;
    const bool showUi = startupComplete;
    const bool showControls = showUi && !aboutOpen;
    easyButton.setToggleState (easy, juce::dontSendNotification);
    proButton.setToggleState (!easy, juce::dontSendNotification);
    easyButton.setVisible (showControls);
    proButton.setVisible (showControls);
    randomButton.setVisible (showControls);
    resetButton.setVisible (showControls);
    aboutCloseButton.setVisible (showUi && aboutOpen);
    footer.setVisible (showControls);
    for (auto& c : controls)
    {
        const bool visible = showControls && (!easy || !c->advanced);
        c->label.setVisible (visible);
        c->slider.setVisible (visible && !c->isChoice);
        c->choice.setVisible (visible && c->isChoice);
    }
    const bool satVisible = showControls && !easy
        && processor.parameters.getRawParameterValue ("sat_enable")->load() >= 0.5f;
    multibandToggle.setVisible (showControls && !easy);
    for (int band = 0; band < 4; ++band)
    {
        satBandLabels[(size_t) band].setVisible (satVisible);
        satDriveSliders[(size_t) band].setVisible (satVisible);
        satTypeBoxes[(size_t) band].setVisible (satVisible);
    }

    // Lay out the destination page at its real coordinates, then snapshot it.
    // Only after capture do we offset live controls beyond the incoming edge.
    transitionActive = false;
    resized();
    if (changingMode)
    {
        captureWorkbench (incomingTransitionItems, easyMode);
        transitionProgress = 0.0f;
        transitionOffset = easy ? -(float) getWidth() : (float) getWidth();
        transitionActive = !transitionItems.empty() || !incomingTransitionItems.empty();
        applyTransitionOffset();
    }
    repaint();
}

void ZaagForgeAudioProcessorEditor::applyTransitionOffset()
{
    if (!transitionActive) return;
    const float remaining = 1.0f - transitionProgress;
    const int dx = (int) std::round (transitionOffset * remaining);
    auto shift = [dx] (juce::Component& component)
    {
        component.setTopLeftPosition (component.getX() + dx, component.getY());
    };
    for (auto& control : controls)
    {
        shift (control->slider);
        shift (control->choice);
        shift (control->label);
    }
    for (int band = 0; band < 4; ++band)
    {
        shift (satBandLabels[(size_t) band]);
        shift (satDriveSliders[(size_t) band]);
        shift (satTypeBoxes[(size_t) band]);
    }
    shift (multibandToggle);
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
    if (!startupComplete)
    {
        ++startupFrame;
        if (startupFrame >= 180)
        {
            startupComplete = true;
            setEasyMode (easyMode);
        }
        repaint();
        return;
    }
    ++animationFrame;
    if (transitionActive)
    {
        transitionProgress = juce::jmin (1.0f, transitionProgress + 1.0f / 18.0f);
        if (transitionProgress >= 1.0f)
        {
            transitionActive = false;
            transitionItems.clear();
            transitionOffset = 0.0f;
        }
        resized();
        repaint();
    }
    const float target = processor.parameters.getRawParameterValue ("output")->load();
    smoothedOutput += (target - smoothedOutput) * .12f;

    // Read the actual post-DSP mono signal without locking the audio thread.
    processor.copyVisualiserData (waveformData.data(), visualiserSize);
    float peak = 0.0f;
    fftData.fill (0.0f);
    for (int i = 0; i < visualiserSize; ++i)
    {
        peak = juce::jmax (peak, std::abs (waveformData[(size_t) i]));
        fftData[(size_t) i] = waveformData[(size_t) i];
    }
    visualiserPeak += (peak - visualiserPeak) * (peak > visualiserPeak ? .65f : .14f);

    visualiserWindow.multiplyWithWindowingTable (fftData.data(), visualiserSize);
    visualiserFFT.performFrequencyOnlyForwardTransform (fftData.data());

    // Log-spaced peak buckets make the spectrum readable across the kick's range.
    for (int bar = 0; bar < (int) spectrumData.size(); ++bar)
    {
        const int low = 1 + (int) std::pow (511.0, (double) bar / spectrumData.size());
        const int high = juce::jmax (low + 1,
            1 + (int) std::pow (511.0, (double) (bar + 1) / spectrumData.size()));
        float magnitude = 0.0f;
        for (int bin = low; bin < juce::jmin (high, 512); ++bin)
            magnitude = juce::jmax (magnitude, fftData[(size_t) bin]);
        spectrumData[(size_t) bar] = juce::jlimit (0.0f, 1.0f, std::sqrt (magnitude / 220.0f));
    }

    // Smooth per-band spectrum energy for the animated multiband display.
    const double visualiserRate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 44100.0;
    const std::array<float, 5> bandEdgesHz { 20.0f, 120.0f, 650.0f, 3200.0f,
                                             (float) juce::jmin (20000.0, visualiserRate * 0.49) };
    auto hzToBucket = [visualiserRate] (float hz)
    {
        const double bin = juce::jmax (1.0, (double) hz * 1024.0 / visualiserRate);
        return juce::jlimit (0, 64, (int) std::round (64.0 * std::log (bin) / std::log (511.0)));
    };
    for (int band = 0; band < 4; ++band)
    {
        const int first = hzToBucket (bandEdgesHz[(size_t) band]);
        const int last = juce::jmax (first + 1, hzToBucket (bandEdgesHz[(size_t) band + 1]));
        float level = 0.0f;
        for (int bin = first; bin < juce::jmin (last, 64); ++bin)
            level = juce::jmax (level, spectrumData[(size_t) bin]);
        auto& smoothed = satBandLevels[(size_t) band];
        smoothed += (level - smoothed) * (level > smoothed ? 0.34f : 0.12f);
    }
    const bool showSatControls = !aboutOpen && !easyMode && processor.parameters.getRawParameterValue ("sat_enable")->load() >= 0.5f;
    for (int band = 0; band < 4; ++band)
    {
        satBandLabels[(size_t) band].setVisible (showSatControls);
        satDriveSliders[(size_t) band].setVisible (showSatControls);
        satTypeBoxes[(size_t) band].setVisible (showSatControls);
    }
    repaint();
}

void ZaagForgeAudioProcessorEditor::mouseUp (const juce::MouseEvent& event)
{
    if (startupComplete && juce::Rectangle<int> (24, 20, (int)(getWidth()*.46f), 82).contains (event.getPosition()))
    {
        aboutOpen = !aboutOpen;
        setEasyMode (easyMode);
        repaint();
    }
}

void ZaagForgeAudioProcessorEditor::paintStartup (juce::Graphics& g, float W, float H)
{
    g.fillAll (voidBlack);
    juce::ColourGradient backdrop (juce::Colour (0xff282315), 0, 0,
                                   juce::Colour (0xff030403), W, H, false);
    g.setGradientFill (backdrop);
    g.fillRect (0.0f, 0.0f, W, H);
    g.setOpacity (.42f);
    g.drawImage (ZaagTextures::iron(), juce::Rectangle<float> (0, 0, W, H));
    g.setOpacity (1.0f);
    juce::ColourGradient moonGlow (juce::Colour (0xffd3a846).withAlpha (.23f), W*.5f, H*.20f,
                                   juce::Colour (0xff090a06).withAlpha (0.0f), W*.5f+260.0f, H*.58f, true);
    g.setGradientFill (moonGlow);
    g.fillEllipse (W*.5f-290.0f, H*.04f, 580.0f, 580.0f);

    // A handful of substantial, weather-eaten memorials form an irregular
    // cemetery silhouette; broad stone masses replace the repetitive spikes.
    const std::array<float, 6> graveX { W*.075f, W*.205f, W*.355f, W*.535f, W*.815f, W*.925f };
    const std::array<float, 6> graveW { 34.0f, 27.0f, 42.0f, 31.0f, 39.0f, 29.0f };
    const std::array<float, 6> graveH { H*.085f, H*.061f, H*.104f, H*.072f, H*.096f, H*.067f };
    for (int i=0; i<6; ++i)
        drawGrave (g, graveX[(size_t)i], H*.755f-graveH[(size_t)i],
                   graveW[(size_t)i], graveH[(size_t)i], .72f);
    const float vaultX = W*.69f, vaultY = H*.755f;
    juce::Path vault;
    vault.startNewSubPath (vaultX-76.0f,vaultY);
    vault.lineTo (vaultX-70.0f,vaultY-68.0f);
    vault.quadraticTo (vaultX,vaultY-105.0f,vaultX+70.0f,vaultY-68.0f);
    vault.lineTo (vaultX+76.0f,vaultY);
    vault.closeSubPath();
    g.setColour (juce::Colour (0xff030403).withAlpha (.88f)); g.fillPath (vault);
    g.setColour (yellowDim.withAlpha (.28f)); g.strokePath (vault,juce::PathStrokeType (2.0f));
    juce::Path vaultDoor;
    vaultDoor.addEllipse (vaultX-25.0f,vaultY-62.0f,50.0f,67.0f);
    g.setColour (juce::Colour (0xff010201)); g.fillPath (vaultDoor);
    g.setColour (juce::Colour (0xff8a7444).withAlpha (.24f));
    g.drawEllipse (vaultX-25.0f,vaultY-62.0f,50.0f,67.0f,1.4f);
    g.drawLine (vaultX,vaultY-98.0f,vaultX,vaultY-116.0f,3.0f);
    g.drawLine (vaultX-8.0f,vaultY-109.0f,vaultX+8.0f,vaultY-109.0f,3.0f);
    for (int i=0; i<8; ++i)
    {
        const float x = std::fmod ((float)(i*251) + startupFrame*(.7f+i*.08f), W);
        g.setColour (juce::Colour (0xffc8b17b).withAlpha (.035f));
        g.fillEllipse (x, H*.68f+(i%3)*17.0f, W*.16f, 17.0f);
    }

    g.setColour (yellow.withAlpha (.13f));
    g.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (100.0f));
    g.drawFittedText ("ZAAG LOOPA", 0, (int)(H*.075f), (int)W, 118,
                      juce::Justification::centred, 1);
    g.setColour (yellowHot);
    g.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (94.0f));
    g.drawFittedText ("ZAAG LOOPA", 0, (int)(H*.065f), (int)W, 118,
                      juce::Justification::centred, 1);
    g.setColour (parchment.withAlpha (.78f));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("SIX FEET UNDER  //  MODULAR ZAAG KICK CONSTRUCTOR", 0,
                (int)(H*.19f), (int)W, 22, juce::Justification::centred);

    const float progress = juce::jlimit (0.0f, 1.0f, startupFrame / 96.0f);
    const float reach = juce::jlimit (0.0f, 1.0f, (startupFrame-96.0f) / 8.0f);
    const float closeFist = juce::jlimit (0.0f, 1.0f, (startupFrame-104.0f) / 5.0f);
    const float grip = reach * closeFist;
    const float windUp = juce::jlimit (0.0f, 1.0f, (startupFrame-112.0f) / 12.0f);
    const float slam = juce::jlimit (0.0f, 1.0f, (startupFrame-124.0f) / 5.0f);
    const float settle = juce::jlimit (0.0f, 1.0f, (startupFrame-140.0f) / 22.0f);
    const float slamEase = slam*slam*(3.0f-2.0f*slam);
    const float shovelAngle = startupFrame < 112 ? 1.35f
        : (startupFrame < 124 ? juce::jmap (windUp, 1.35f, 1.48f)
        : (startupFrame < 129 ? juce::jmap (slamEase, 1.48f, .02f)
        : (startupFrame < 140 ? .02f : juce::jmap (settle, .02f, 0.0f))));
    const float impactPulse = startupFrame >= 128 && startupFrame <= 141
        ? 1.0f-juce::jlimit (0.0f, 1.0f, (startupFrame-128.0f)/13.0f) : 0.0f;
    const float bodyLean = .17f * impactPulse - (startupFrame >= 128 && startupFrame < 133 ? .045f : 0.0f);
    const float headSnap = startupFrame >= 128 && startupFrame <= 141
        ? .22f * (1.0f-juce::jlimit (0.0f, 1.0f, (startupFrame-128.0f)/13.0f)) : 0.0f;
    drawGravekeeper (g, W*.5f-35.0f, H*.755f, 1.45f, headSnap, shovelAngle, bodyLean, grip);

    // Hard impact: the ground flash and debris begin exactly as the blade lands.
    if (startupFrame >= 128 && startupFrame <= 162)
    {
        const float age = (startupFrame-128.0f) / 34.0f;
        const float impact = 1.0f-age;
        const float cx = W*.5f + 1.45f*50.0f;
        const float cy = H*.755f - 1.45f*2.0f;
        g.setColour (yellowHot.withAlpha (.24f*impact));
        g.fillEllipse (cx-78.0f, cy-7.0f, 156.0f, 14.0f);
        juce::Path splitSoil;
        splitSoil.startNewSubPath (cx-5.0f, cy-2.0f);
        splitSoil.lineTo (cx-19.0f, cy+7.0f); splitSoil.lineTo (cx-36.0f, cy+10.0f);
        splitSoil.startNewSubPath (cx+2.0f, cy-1.0f);
        splitSoil.lineTo (cx+16.0f, cy+8.0f); splitSoil.lineTo (cx+39.0f, cy+11.0f);
        g.setColour (juce::Colour (0xff050402).withAlpha (.95f*impact));
        g.strokePath (splitSoil, juce::PathStrokeType (2.2f));
        for (int i=0; i<26; ++i)
        {
            const float side = (i%2==0 ? -1.0f : 1.0f);
            const float travel = 10.0f + age*(38.0f+(i%6)*8.0f);
            const float rise = (float)((i*17)%19) - 9.0f;
            const float px = cx + side*travel + (float)((i*13)%11-5);
            const float py = cy - std::abs (rise)*(.8f+age*1.5f) + age*age*24.0f;
            const float radius = (1.2f+(i%4)*.8f)*(1.0f-age*.55f);
            g.setColour ((i%3==0 ? yellowHot : juce::Colour (0xff8d6428)).withAlpha (.78f*impact));
            g.fillEllipse (px-radius, py-radius, radius*2.0f, radius*2.0f);
        }
        for (int i=0; i<7; ++i)
        {
            const float spread = age*(22.0f+i*8.0f);
            g.setColour (parchment.withAlpha (.30f*impact));
            g.drawLine (cx+(i-3)*4.0f, cy-2.0f, cx+(i-3)*4.0f+(i-3)*spread*.35f,
                        cy-7.0f-spread*.55f, 1.0f+(i%3)*.45f);
        }
    }

    const float barW = W*.54f, barH = 18.0f, barX = (W-barW)*.5f, barY = H*.865f;
    g.setColour (juce::Colour (0xff020201)); g.fillRoundedRectangle (barX-5.0f, barY-5.0f, barW+10.0f, barH+10.0f, 5.0f);
    g.setColour (yellowDim.withAlpha (.8f)); g.drawRoundedRectangle (barX-5.0f, barY-5.0f, barW+10.0f, barH+10.0f, 5.0f, 1.4f);
    g.setColour (juce::Colour (0xff17150d)); g.fillRoundedRectangle (barX, barY, barW, barH, 3.0f);
    juce::ColourGradient fill (yellowHot, barX, barY, juce::Colour (0xff9a5e0b), barX+barW, barY+barH, false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (barX+2.0f, barY+2.0f, (barW-4.0f)*progress, barH-4.0f, 2.0f);
    g.setColour (parchment);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold).withName ("Arial")));
    const int percent = (int) std::round (progress*100.0f);
    const juce::String status = startupFrame < 96 ? "RAISING THE DEAD..."
        : (startupFrame < 109 ? "THE KEEPER GRIPS THE SHAFT..."
        : (startupFrame < 124 ? "THE KEEPER TAKES AIM..."
        : (startupFrame < 129 ? "BACK TO THE EARTH!"
        : (startupFrame < 162 ? "THE GRAVE IS SEALED" : "READY"))));
    g.drawText (status + "   " + juce::String (percent) + "%", 0,
                (int)barY+28, (int)W, 22, juce::Justification::centred);
    g.setColour (yellowDim.withAlpha (.65f));
    g.setFont (juce::Font (juce::FontOptions (9.0f).withName ("Arial")));
    g.drawText ("LOOPA AUDIO  •  V2.0.0", 0, (int)H-28, (int)W, 14, juce::Justification::centred);
}

void ZaagForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float W = (float) getWidth(), H = (float) getHeight();
    if (!startupComplete)
    {
        paintStartup (g, W, H);
        return;
    }
    g.fillAll (voidBlack);
    // The cemetery scene is the fixed chassis. Only workbench controls
    // are animated; the backdrop, gravekeeper and outer frame never translate.

    // Layered, distressed cemetery-metal backdrop.
    juce::ColourGradient bg (juce::Colour (0xff282315), 0, 0,
                             juce::Colour (0xff050604), W, H, false);
    g.setGradientFill (bg);
    g.fillRect (getLocalBounds());
    g.setOpacity (.48f);
    g.drawImage (ZaagTextures::iron(), juce::Rectangle<float> (0.0f, 0.0f, W, H));
    g.setOpacity (1.0f);

    // Heavy edge falloff and dirty, uneven light: the console should feel like
    // an object photographed in a damp underground room, not a flat UI panel.
    juce::ColourGradient vignette (juce::Colour (0xff000000).withAlpha (.02f), W*.5f, H*.42f,
                                   juce::Colour (0xff000000).withAlpha (.76f), 0.0f, H*.5f, true);
    g.setGradientFill (vignette);
    g.fillRect (getLocalBounds());

    // Long abrasion marks and oily stains break up the procedural iron grain.
    for (int i=0; i<96; ++i)
    {
        const float x = (float)((i*313+71) % juce::jmax (1,getWidth()));
        const float y = (float)((i*197+43) % juce::jmax (1,getHeight()));
        const float len = 5.0f + (float)((i*29)%38);
        const float alpha = .035f + (float)(i%5)*.012f;
        g.setColour ((i%3==0 ? parchment : juce::Colour (0xff020201)).withAlpha (alpha));
        g.drawLine (x,y,x+len,y+(float)((i%7)-3)*.24f,(i%4==0 ? 1.15f : .55f));
    }
    for (int i=0; i<28; ++i)
    {
        const float x = (float)((i*421+93) % juce::jmax (1,getWidth()));
        const float y = (float)((i*263+37) % juce::jmax (1,getHeight()));
        g.setColour (juce::Colour (0xff5b3210).withAlpha (.10f));
        g.fillEllipse (x,y,8.0f+(i%5)*3.0f,3.0f+(i%3)*2.0f);
        g.setColour (juce::Colour (0xffc18a36).withAlpha (.08f));
        g.drawLine (x-2,y+1,x+7,y-1,.65f);
    }

    // Stone and oxidised-metal grain: deterministic scratches, pits and dust.
    for (int i = 0; i < 1150; ++i)
    {
        const int xx = (i * 7919 + (i % 17) * 43) % juce::jmax (1, getWidth());
        const int yy = (i * 3571 + (i % 29) * 19) % juce::jmax (1, getHeight());
        const float a = (i % 7 == 0) ? 0.095f : 0.025f;
        g.setColour ((i % 5 == 0 ? parchment : yellowDim).withAlpha (a));
        g.fillRect ((float) xx, (float) yy, (float) (1 + i % 3), 1.0f);
    }

    // Heavy outer frame and inset bevel.
    g.setColour (juce::Colour (0xff80601b)); g.drawRect (2, 2, getWidth()-4, getHeight()-4, 3);
    g.setColour (juce::Colour (0xff2d2616)); g.drawRect (8, 8, getWidth()-16, getHeight()-16, 5);
    g.setColour (yellowDim.withAlpha (.75f)); g.drawRect (13, 13, getWidth()-26, getHeight()-26, 1);

    // Cast-brass corner hardware and engraved gothic filigree.
    drawCornerFiligree (g, 18.0f, 18.0f, 1.0f, 1.0f);
    drawCornerFiligree (g, W-18.0f, 18.0f, -1.0f, 1.0f);
    drawCornerFiligree (g, 18.0f, H-18.0f, 1.0f, -1.0f);
    drawCornerFiligree (g, W-18.0f, H-18.0f, -1.0f, -1.0f);
    drawRivet (g, 25.0f, 25.0f, 5.0f); drawRivet (g, W-25.0f, 25.0f, 5.0f);
    drawRivet (g, 25.0f, H-25.0f, 5.0f); drawRivet (g, W-25.0f, H-25.0f, 5.0f);

    // Fine, aged cobwebs caught in the unused corners of the console frame.
    drawSpiderWeb (g, 20.0f, 151.0f, 76.0f, 1.0f, 1.0f);
    drawSpiderWeb (g, W-20.0f, 151.0f, 76.0f, -1.0f, 1.0f);
    drawSpiderWeb (g, 20.0f, H-22.0f, 58.0f, 1.0f, -1.0f);
    drawSpiderWeb (g, W-20.0f, H-22.0f, 58.0f, -1.0f, -1.0f);

    // Oxidation blooms around the exposed brass frame, deterministic per repaint.
    for (int i=0; i<34; ++i)
    {
        const float px = 34.0f + (float)((i*197) % juce::jmax (1, getWidth()-68));
        const float py = (i%2==0 ? 15.0f : H-16.0f) + (float)((i*13)%5-2);
        g.setColour (juce::Colour (0xff704019).withAlpha (.18f));
        g.fillEllipse (px,py,2.0f+(i%4),1.0f+(i%3));
        g.setColour (juce::Colour (0xffc18a36).withAlpha (.10f));
        g.drawLine (px-2.0f,py+1.0f,px+3.0f,py-1.0f,.55f);
    }

    // Cemetery panorama behind the upper controls.
    const float headerBottom = H * .205f;
    g.setColour (juce::Colour (0xff080a07)); g.fillRect (juce::Rectangle<float> (14.0f, 14.0f, W-28.0f, headerBottom));
    juce::ColourGradient moon (juce::Colour (0xffb18a32).withAlpha (.26f), W*.72f, 12,
                               juce::Colour (0xff17170e).withAlpha (0.0f), W*.72f+190, 190, true);
    g.setGradientFill (moon); g.fillEllipse (W*.64f, -48, 270, 270);
    g.setColour (juce::Colour (0xffd4b65a).withAlpha (.14f)); g.fillEllipse (W*.675f, -22, 205, 205);

    // A monumental cemetery entrance gives the header a readable silhouette:
    // two squat masonry piers, a broken pointed arch and a heavy sealed gate.
    const float gateX = W*.405f, gateBase = headerBottom-4.0f;
    juce::Path gateArch;
    gateArch.startNewSubPath (gateX-116.0f,gateBase);
    gateArch.lineTo (gateX-116.0f,gateBase-43.0f);
    gateArch.quadraticTo (gateX-107.0f,gateBase-70.0f,gateX-72.0f,gateBase-78.0f);
    gateArch.lineTo (gateX-18.0f,gateBase-113.0f);
    gateArch.lineTo (gateX+8.0f,gateBase-96.0f);
    gateArch.lineTo (gateX+62.0f,gateBase-80.0f);
    gateArch.quadraticTo (gateX+111.0f,gateBase-65.0f,gateX+116.0f,gateBase-39.0f);
    gateArch.lineTo (gateX+116.0f,gateBase);
    gateArch.closeSubPath();
    g.setColour (juce::Colour (0xff020302).withAlpha (.96f)); g.fillPath (gateArch);
    g.setColour (juce::Colour (0xff8a7444).withAlpha (.24f));
    g.strokePath (gateArch,juce::PathStrokeType (2.0f));
    juce::Path gateOpening;
    gateOpening.startNewSubPath (gateX-76.0f,gateBase);
    gateOpening.lineTo (gateX-76.0f,gateBase-36.0f);
    gateOpening.quadraticTo (gateX-70.0f,gateBase-65.0f,gateX,gateBase-82.0f);
    gateOpening.quadraticTo (gateX+70.0f,gateBase-65.0f,gateX+76.0f,gateBase-36.0f);
    gateOpening.lineTo (gateX+76.0f,gateBase);
    gateOpening.closeSubPath();
    g.setColour (juce::Colour (0xff010201)); g.fillPath (gateOpening);
    g.setColour (juce::Colour (0xff9a814c).withAlpha (.18f));
    g.strokePath (gateOpening,juce::PathStrokeType (1.2f));
    // Only a few crossbars catch the light; no repeated vertical pickets.
    for (int bar=0; bar<3; ++bar)
    {
        const float by = gateBase-18.0f-bar*17.0f;
        g.setColour (juce::Colour (0xff8d7442).withAlpha (.13f));
        g.drawLine (gateX-61.0f,by,gateX+61.0f,by,1.0f);
    }
    for (int side=-1; side<=1; side+=2)
    {
        const float px=gateX+side*111.0f;
        g.setColour (juce::Colour (0xff050604));
        g.fillRoundedRectangle (px-13.0f,gateBase-54.0f,26.0f,54.0f,2.0f);
        g.setColour (yellowDim.withAlpha (.26f));
        g.drawRoundedRectangle (px-13.0f,gateBase-54.0f,26.0f,54.0f,2.0f,1.1f);
        drawRivet (g,px,gateBase-46.0f,2.6f);
    }
    // Broad family tombs balance the arch; their silhouettes read as stone masses.
    for (int side=0; side<2; ++side)
    {
        const float tx = side==0 ? W*.145f : W*.825f;
        const float tw = side==0 ? 49.0f : 43.0f;
        const float th = side==0 ? 53.0f : 46.0f;
        drawGrave (g,tx,gateBase-th,tw,th,.84f);
        g.setColour (juce::Colour (0xff090a07).withAlpha (.88f));
        g.fillRoundedRectangle (tx-7.0f,gateBase+1.0f,tw+14.0f,5.0f,1.5f);
        g.setColour (yellowDim.withAlpha (.18f));
        g.drawLine (tx-5.0f,gateBase+1.0f,tx+tw+5.0f,gateBase+1.0f,1.0f);
    }
    // One broken cross is punctuation, not a repeated picket row.
    g.setColour (juce::Colour (0xff050604).withAlpha (.86f));
    g.fillRect (W*.925f-2.0f,gateBase-61.0f,4.0f,43.0f);
    g.fillRect (W*.925f-11.0f,gateBase-48.0f,22.0f,4.0f);
    g.setColour (juce::Colour (0xff080805)); g.fillRect (juce::Rectangle<float> (14.0f, headerBottom-7.0f, W-28.0f, 12.0f));

    // A deeper cemetery mural continues behind the controls: distant stonework,
    // crooked iron fencing, low fog and moonlit cloud bands at several depths.
    const float muralTop = headerBottom + 3.0f;
    const float muralBottom = H * .835f;
    juce::ColourGradient cemeteryHaze (juce::Colour (0xff8c7136).withAlpha (.105f),
                                       W*.73f, muralTop+20.0f,
                                       juce::Colour (0xff030403).withAlpha (.02f),
                                       W*.34f, muralBottom, false);
    g.setGradientFill (cemeteryHaze);
    g.fillRect (juce::Rectangle<float> (14.0f,muralTop,W-28.0f,muralBottom-muralTop));

    // Cinematic moon: layered atmospheric bloom, a cold stone disc and crater relief.
    const float skyDrift = std::sin (animationFrame * .012f) * 5.0f;
    const float moonX = W * .785f + skyDrift;
    const float moonY = muralTop + 61.0f;
    const float moonR = juce::jmin (76.0f, H * .112f);
    const float moonPulse = .92f + .08f * std::sin (animationFrame * .027f);
    juce::ColourGradient moonBloom (juce::Colour (0xffe8d29a).withAlpha (.20f * moonPulse),
                                    moonX, moonY,
                                    juce::Colour (0xffb38a42).withAlpha (0.0f),
                                    moonX + moonR * 2.8f, moonY + moonR * 2.5f, true);
    g.setGradientFill (moonBloom);
    g.fillEllipse (moonX-moonR*2.8f, moonY-moonR*2.8f, moonR*5.6f, moonR*5.6f);
    juce::ColourGradient moonFace (juce::Colour (0xffe7dfc1), moonX-moonR*.45f, moonY-moonR*.55f,
                                   juce::Colour (0xff766b4e), moonX+moonR*.72f, moonY+moonR*.78f, true);
    g.setGradientFill (moonFace);
    g.fillEllipse (moonX-moonR, moonY-moonR, moonR*2.0f, moonR*2.0f);
    g.setColour (juce::Colour (0xfff1e5c3).withAlpha (.22f));
    g.drawEllipse (moonX-moonR, moonY-moonR, moonR*2.0f, moonR*2.0f, 1.4f);
    for (int crater=0; crater<13; ++crater)
    {
        const float a = crater * 2.39996f;
        const float rr = moonR * (.12f + (float)((crater*17)%61) / 100.0f);
        const float cr = moonR * (.035f + (float)(crater%4) * .012f);
        const float cx = moonX + std::cos (a) * rr;
        const float cy = moonY + std::sin (a) * rr;
        g.setColour (juce::Colour (0xff625b48).withAlpha (.10f + (crater%3)*.025f));
        g.fillEllipse (cx-cr,cy-cr*.72f,cr*2.0f,cr*1.44f);
        g.setColour (juce::Colour (0xfffff0cc).withAlpha (.12f));
        juce::Path craterRim;
        craterRim.addArc (cx-cr,cy-cr*.72f,cr*2.0f,cr*1.44f,.15f,2.45f,true);
        g.strokePath (craterRim,juce::PathStrokeType (.7f));
    }

    // Broad, broken cloud shelves drift across the moon; soft underlayers create depth.
    for (int layer=0; layer<6; ++layer)
    {
        const float drift = std::sin (animationFrame*.009f + layer*.8f) * (8.0f+layer*2.0f);
        const float cy = muralTop + 24.0f + layer*27.0f;
        juce::Path cloud;
        cloud.startNewSubPath (W*.19f+drift,cy+9.0f);
        cloud.cubicTo (W*.31f+drift,cy-18.0f,W*.38f+drift,cy+19.0f,W*.49f+drift,cy-2.0f);
        cloud.cubicTo (W*.59f+drift,cy-26.0f,W*.69f+drift,cy+13.0f,W*.82f+drift,cy-7.0f);
        cloud.cubicTo (W*.89f+drift,cy-17.0f,W*.94f+drift,cy+4.0f,W*.99f,cy-5.0f);
        g.setColour (juce::Colour (0xff080b0a).withAlpha (.20f+layer*.012f));
        g.strokePath (cloud,juce::PathStrokeType (13.0f+layer*2.0f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffd6c59d).withAlpha (.035f+layer*.004f));
        g.strokePath (cloud,juce::PathStrokeType (1.2f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // A narrow shaft of moonlight cuts through the cloud gaps into the graveyard.
    juce::Path moonRay;
    moonRay.startNewSubPath (moonX-moonR*.28f,moonY+moonR*.72f);
    moonRay.lineTo (moonX-moonR*.95f,muralBottom);
    moonRay.lineTo (moonX+moonR*1.75f,muralBottom);
    moonRay.lineTo (moonX+moonR*.35f,moonY+moonR*.66f);
    moonRay.closeSubPath();
    g.setColour (juce::Colour (0xffd8c18a).withAlpha (.018f));
    g.fillPath (moonRay);

    // A small murder of bats crosses the moon at different depths. Their
    // wing beats are angular and irregular, keeping the silhouettes unsettling.
    for (int bat = 0; bat < 4; ++bat)
    {
        const float travel = std::fmod ((float)(bat*227) + animationFrame*(.72f + bat*.11f), W+90.0f);
        const float bx = travel - 45.0f;
        const float by = muralTop + 31.0f + (float)((bat*29)%58)
                       + std::sin (animationFrame*.035f + bat*1.7f)*5.0f;
        const float flap = std::sin (animationFrame*.22f + bat*2.1f) * 4.0f;
        juce::Path silhouette;
        silhouette.startNewSubPath (bx-12.0f, by-flap);
        silhouette.lineTo (bx-5.0f, by-2.0f);
        silhouette.lineTo (bx, by+2.0f);
        silhouette.lineTo (bx+5.0f, by-2.0f);
        silhouette.lineTo (bx+12.0f, by-flap);
        silhouette.lineTo (bx+7.0f, by+5.0f);
        silhouette.lineTo (bx+2.0f, by+3.0f);
        silhouette.lineTo (bx, by+7.0f);
        silhouette.lineTo (bx-2.0f, by+3.0f);
        silhouette.lineTo (bx-7.0f, by+5.0f);
        silhouette.closeSubPath();
        g.setColour (juce::Colour (0xff010201).withAlpha (.82f));
        g.fillPath (silhouette);
    }

    // Twisted leafless branches frame the panorama without competing with controls.
    for (int side=0; side<2; ++side)
    {
        const float tx = side==0 ? W*.035f : W*.965f;
        const float rootY = muralBottom + 8.0f;
        const float dir = side==0 ? 1.0f : -1.0f;
        juce::Path trunk;
        trunk.startNewSubPath (tx,rootY);
        trunk.cubicTo (tx+dir*18.0f,rootY-83.0f,tx-dir*9.0f,rootY-154.0f,tx+dir*22.0f,rootY-225.0f);
        trunk.cubicTo (tx+dir*28.0f,rootY-270.0f,tx+dir*11.0f,rootY-298.0f,tx+dir*38.0f,rootY-329.0f);
        g.setColour (juce::Colour (0xff010302).withAlpha (.92f));
        g.strokePath (trunk,juce::PathStrokeType (9.0f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff6e5a35).withAlpha (.17f));
        g.strokePath (trunk,juce::PathStrokeType (1.0f));
        for (int branch=0; branch<5; ++branch)
        {
            const float by = rootY-70.0f-branch*43.0f;
            juce::Path twig;
            twig.startNewSubPath (tx+dir*(8.0f+branch*2.0f),by);
            twig.cubicTo (tx+dir*38.0f,by-13.0f,tx+dir*(45.0f+branch*3.0f),by-38.0f,
                          tx+dir*(70.0f+branch*4.0f),by-51.0f);
            twig.lineTo (tx+dir*(83.0f+branch*3.0f),by-72.0f);
            g.setColour (juce::Colour (0xff010302).withAlpha (.88f));
            g.strokePath (twig,juce::PathStrokeType (3.2f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        }
    }

    // A ruined Gothic mausoleum anchors the cemetery instead of a row of
    // tree-like spikes. Its broken pediment, blind arch and cracked masonry
    // sit deep in the fog so the control surface remains the visual priority.
    const float cryptX = W*.405f, cryptBase = muralTop+207.0f;
    juce::Path cryptBody;
    cryptBody.startNewSubPath (cryptX-105.0f,cryptBase);
    cryptBody.lineTo (cryptX-98.0f,cryptBase-104.0f);
    cryptBody.lineTo (cryptX-73.0f,cryptBase-104.0f);
    cryptBody.lineTo (cryptX-73.0f,cryptBase-118.0f);
    cryptBody.lineTo (cryptX-48.0f,cryptBase-112.0f);
    cryptBody.lineTo (cryptX-17.0f,cryptBase-131.0f);
    cryptBody.lineTo (cryptX+8.0f,cryptBase-119.0f);
    cryptBody.lineTo (cryptX+31.0f,cryptBase-128.0f);
    cryptBody.lineTo (cryptX+63.0f,cryptBase-108.0f);
    cryptBody.lineTo (cryptX+92.0f,cryptBase-108.0f);
    cryptBody.lineTo (cryptX+105.0f,cryptBase);
    cryptBody.closeSubPath();
    g.setColour (juce::Colour (0xff030403).withAlpha (.88f)); g.fillPath (cryptBody);
    g.setColour (juce::Colour (0xff8c784d).withAlpha (.17f));
    g.strokePath (cryptBody,juce::PathStrokeType (1.3f));
    juce::Path cryptArch;
    cryptArch.startNewSubPath (cryptX-39.0f,cryptBase);
    cryptArch.lineTo (cryptX-39.0f,cryptBase-66.0f);
    cryptArch.cubicTo (cryptX-39.0f,cryptBase-101.0f,cryptX+39.0f,cryptBase-101.0f,cryptX+39.0f,cryptBase-66.0f);
    cryptArch.lineTo (cryptX+39.0f,cryptBase);
    cryptArch.closeSubPath();
    g.setColour (juce::Colour (0xff010201)); g.fillPath (cryptArch);
    g.setColour (juce::Colour (0xff947b4a).withAlpha (.22f));
    g.strokePath (cryptArch,juce::PathStrokeType (2.0f));
    for (int col=-1; col<=1; col+=2)
    {
        const float px=cryptX+col*62.0f;
        g.setColour (juce::Colour (0xff171810).withAlpha (.95f));
        g.fillRoundedRectangle (px-7.0f,cryptBase-92.0f,14.0f,92.0f,2.0f);
        g.setColour (juce::Colour (0xff9b8554).withAlpha (.18f));
        g.drawLine (px-5.0f,cryptBase-88.0f,px-5.0f,cryptBase-5.0f,1.0f);
        g.drawLine (px-11.0f,cryptBase-91.0f,px+11.0f,cryptBase-91.0f,2.0f);
    }
    drawStoneCrack (g,cryptX-72.0f,cryptBase-104.0f,68.0f,true);
    drawStoneCrack (g,cryptX+76.0f,cryptBase-93.0f,58.0f,false);
    // Small broken crosses and leaning slabs silhouette the nearer graves.
    for (int i=0;i<7;++i)
    {
        const float x=W*.10f+(float)i*W*.125f;
        const float y=muralTop+183.0f+(float)((i*17)%18);
        const float lean=(i%2==0 ? -.12f : .10f);
        juce::Path cross;
        cross.startNewSubPath (x-4.0f,y);
        cross.lineTo (x+4.0f,y);
        cross.lineTo (x+4.0f,y-23.0f);
        cross.lineTo (x+13.0f,y-23.0f);
        cross.lineTo (x+13.0f,y-30.0f);
        cross.lineTo (x+4.0f,y-30.0f);
        cross.lineTo (x+4.0f,y-42.0f);
        cross.lineTo (x-4.0f,y-42.0f);
        cross.lineTo (x-4.0f,y-30.0f);
        cross.lineTo (x-13.0f,y-30.0f);
        cross.lineTo (x-13.0f,y-23.0f);
        cross.lineTo (x-4.0f,y-23.0f);
        cross.closeSubPath();
        cross.applyTransform (juce::AffineTransform::rotation (lean,x,y));
        g.setColour (juce::Colour (0xff020302).withAlpha (.74f)); g.fillPath (cross);
        g.setColour (yellowDim.withAlpha (.16f)); g.strokePath (cross,juce::PathStrokeType (.8f));
    }

    // A broken cemetery wall and distant ironwork create a second, darker horizon.
    const float wallY = muralTop + 176.0f;
    juce::Path wall;
    wall.startNewSubPath (W*.02f, wallY+17.0f);
    wall.lineTo (W*.13f, wallY+11.0f);
    wall.lineTo (W*.18f, wallY+15.0f);
    wall.lineTo (W*.31f, wallY+7.0f);
    wall.lineTo (W*.40f, wallY+16.0f);
    wall.lineTo (W*.56f, wallY+9.0f);
    wall.lineTo (W*.69f, wallY+14.0f);
    wall.lineTo (W*.83f, wallY+5.0f);
    wall.lineTo (W*.98f, wallY+13.0f);
    wall.lineTo (W*.98f, wallY+34.0f);
    wall.lineTo (W*.02f, wallY+34.0f);
    wall.closeSubPath();
    g.setColour (juce::Colour (0xff030403).withAlpha (.82f));
    g.fillPath (wall);
    g.setColour (juce::Colour (0xff897348).withAlpha (.14f));
    g.strokePath (wall, juce::PathStrokeType (1.0f));
    for (int i=0; i<31; ++i)
    {
        const float x = W*.025f + i*(W*.95f/30.0f);
        const float y = wallY + 18.0f + (float)((i*17)%13);
        g.setColour (juce::Colour (0xffb49a65).withAlpha (.10f));
        g.drawLine (x,y,x+3.0f+(i%4)*2.0f,y-1.0f+(i%3),.65f);
    }

    // Broken cloud wisps catch the cold moonlight; each layer fades into soot.
    for (int layer=0; layer<5; ++layer)
    {
        juce::Path cloud;
        const float cy = muralTop + 28.0f + layer*31.0f;
        cloud.startNewSubPath (W*.22f,cy);
        cloud.cubicTo (W*.34f,cy-17.0f-layer*2.0f,W*.40f,cy+13.0f,W*.53f,cy-3.0f);
        cloud.cubicTo (W*.66f,cy-22.0f,W*.75f,cy+10.0f,W*.91f,cy-8.0f);
        g.setColour (juce::Colour (0xff9b8654).withAlpha (.025f+layer*.006f));
        g.strokePath (cloud,juce::PathStrokeType (8.0f+layer*2.0f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffd6c18a).withAlpha (.025f));
        g.strokePath (cloud,juce::PathStrokeType (1.0f));
    }

    // The middle distance is composed as clustered memorials, not a picket fence:
    // broad headstones, one fallen sarcophagus and irregular layers of old stone.
    const std::array<float, 5> memorialX { W*.075f, W*.235f, W*.575f, W*.765f, W*.925f };
    const std::array<float, 5> memorialY { muralTop+111.0f, muralTop+91.0f, muralTop+119.0f,
                                           muralTop+96.0f, muralTop+108.0f };
    const std::array<float, 5> memorialW { 38.0f, 31.0f, 43.0f, 35.0f, 40.0f };
    const std::array<float, 5> memorialH { 63.0f, 49.0f, 71.0f, 55.0f, 66.0f };
    for (int i=0; i<5; ++i)
        drawGrave (g,memorialX[(size_t)i],memorialY[(size_t)i],
                   memorialW[(size_t)i],memorialH[(size_t)i],.42f+(i%2)*.08f);

    // A low, cracked sarcophagus lies half-sunk into the earth at the left edge.
    juce::Path sarcophagus;
    sarcophagus.startNewSubPath (W*.035f,muralBottom-23.0f);
    sarcophagus.lineTo (W*.052f,muralBottom-40.0f);
    sarcophagus.lineTo (W*.118f,muralBottom-40.0f);
    sarcophagus.lineTo (W*.136f,muralBottom-23.0f);
    sarcophagus.closeSubPath();
    g.setColour (juce::Colour (0xff050604).withAlpha (.88f)); g.fillPath (sarcophagus);
    g.setColour (yellowDim.withAlpha (.20f)); g.strokePath (sarcophagus,juce::PathStrokeType (1.0f));
    drawStoneCrack (g,W*.082f,muralBottom-39.0f,19.0f,false);

    // Foreground memorials are wider and lower, partly obscured by drifting earth fog.
    for (int i=0; i<4; ++i)
    {
        const float x=W*(.16f+i*.225f);
        const float w=34.0f+(i%2)*8.0f;
        const float h=48.0f+(i%3)*9.0f;
        drawGrave (g,x,muralBottom-12.0f-h,w,h,.58f);
    }
    // A pair of toppled grave slabs breaks the horizon line without forming spikes.
    for (int i=0;i<2;++i)
    {
        const float x=W*(.48f+i*.29f);
        juce::Path fallen;
        fallen.startNewSubPath (x,muralBottom-13.0f);
        fallen.lineTo (x+42.0f,muralBottom-18.0f);
        fallen.lineTo (x+38.0f,muralBottom-27.0f);
        fallen.lineTo (x-4.0f,muralBottom-22.0f);
        fallen.closeSubPath();
        g.setColour (juce::Colour (0xff050604).withAlpha (.88f)); g.fillPath (fallen);
        g.setColour (yellowDim.withAlpha (.20f)); g.strokePath (fallen,juce::PathStrokeType (.9f));
    }

    // Low, broken fog banks are layered at different depths; the thin highlight
    // rims make the mist read as damp air instead of flat translucent ovals.
    for (int i=0; i<11; ++i)
    {
        const float baseX = (float)((i*239+37)%juce::jmax (1,getWidth()));
        const float x = std::fmod (baseX + animationFrame*(.16f+(i%3)*.055f) + getWidth(), (float)getWidth());
        const float y = muralBottom - 51.0f + (float)((i*17)%31);
        const float w = W*(.13f+(float)(i%4)*.035f);
        juce::ColourGradient mist (juce::Colour (0xffb5a078).withAlpha (.065f),
                                   x,y,juce::Colour (0xff11120d).withAlpha (0.0f),
                                   x+w,y+7.0f,false);
        g.setGradientFill (mist);
        g.fillEllipse (x-w*.35f,y-11.0f,w,27.0f);
        g.setColour (juce::Colour (0xffd4c49a).withAlpha (.045f));
        g.drawLine (x-w*.16f,y-2.0f,x+w*.54f,y-4.0f,.8f);
    }

    // Ground fog rolls across the lower edge in overlapping, translucent layers.
    for (int i=0; i<7; ++i)
    {
        const float baseX = (float)((i*239+37)%juce::jmax (1,getWidth()));
        const float x = std::fmod (baseX + animationFrame*(.28f+(i%2)*.09f) + getWidth(), (float)getWidth());
        const float y = muralBottom - 35.0f + (float)((i*17)%19);
        juce::ColourGradient mist (juce::Colour (0xffa18b5b).withAlpha (.075f),
                                   x,y,juce::Colour (0xff11120d).withAlpha (0.0f),
                                   x+W*.22f,y+8.0f,false);
        g.setGradientFill (mist);
        g.fillEllipse (x-W*.08f,y-10.0f,W*.28f,24.0f);
    }

    // Thin ground-hugging fog ribbons roll in opposing directions beneath the
    // control stones, adding depth without washing out the labels or meters.
    for (int wisp = 0; wisp < 4; ++wisp)
    {
        const float direction = (wisp % 2 == 0) ? 1.0f : -1.0f;
        const float travel = std::fmod (animationFrame*(.21f+wisp*.035f) * direction
                                      + W*.31f + wisp*W*.23f + W*2.0f, W*1.45f);
        const float y = muralBottom - 23.0f - wisp*8.0f;
        juce::Path wispPath;
        wispPath.startNewSubPath (travel-W*.12f, y);
        wispPath.cubicTo (travel-W*.02f, y-9.0f, travel+W*.04f, y+6.0f,
                          travel+W*.17f, y-3.0f);
        wispPath.cubicTo (travel+W*.24f, y-9.0f, travel+W*.31f, y+3.0f,
                          travel+W*.42f, y-2.0f);
        g.setColour (juce::Colour (0xffc4b38b).withAlpha (.022f + wisp*.004f));
        g.strokePath (wispPath, juce::PathStrokeType (5.0f+wisp*1.5f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
    }

    // Slow, sparse airborne ash catches the moonlight and adds a sense of scale.
    for (int mote=0; mote<38; ++mote)
    {
        const float baseX = (float)((mote*193+47)%juce::jmax (1,getWidth()));
        const float driftX = std::fmod (baseX + animationFrame*(.12f+(mote%4)*.035f) + getWidth(),
                                       (float)getWidth());
        const float driftY = muralTop + 18.0f + (float)((mote*71)%juce::jmax (1,(int)(muralBottom-muralTop-25.0f)));
        const float flicker = .35f + .65f * std::sin (animationFrame*.045f+mote*1.7f) * std::sin (animationFrame*.045f+mote*1.7f);
        const float radius = .7f + (mote%3)*.35f;
        g.setColour (juce::Colour (0xffd9c28b).withAlpha (.10f*flicker));
        g.fillEllipse (driftX,driftY,radius,radius);
    }

    // Animated GRAVEDGR-inspired cemetery keeper: shovel, bucket hat and balaclava.
    // Slow, deliberate keeper nod: a weighted downstroke, a short recovery,
    // and a restrained counter-motion. The head pauses near neutral between nods.
    const float keeperPhase = animationFrame * .075f;
    const float nod = std::sin (keeperPhase) * .105f
                    + std::sin (keeperPhase * 2.0f) * .022f;
    const float floatBob = std::sin (animationFrame * .038f) * .65f
                         + std::sin (keeperPhase) * .28f;
    const float shoulderShift = std::sin (keeperPhase * .73f) * .014f;
    const float shovelTension = std::sin (keeperPhase * 1.31f) * .018f;
    drawGravekeeper (g, W-267.0f, headerBottom+floatBob, 1.0f, nod,
                     shovelTension, shoulderShift);

    // Header typography and top-right mode/action buttons.
    g.setColour (yellow);
    g.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (74.0f));
    g.drawFittedText ("ZAAG LOOPA", 28, 22, (int)(W*.46f), 83, juce::Justification::left, 1);
    g.setColour (parchment);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("MODULAR ZAAG KICK CONSTRUCTOR  /  SIX FEET UNDER", 42, 108, 620, 22, juce::Justification::left);
    g.setColour (yellowDim); g.drawLine (28, 139, W-28, 139, 1.5f);

    // Small bone-and-brass crest between the wordmark and the cemetery keeper.
    drawSkullEmblem (g, W*.555f, 82.0f, 48.0f, .88f);
    g.setColour (yellowDim.withAlpha (.6f));
    g.drawLine (W*.555f-34.0f, 117.0f, W*.555f-15.0f, 117.0f, 1.0f);
    g.drawLine (W*.555f+15.0f, 117.0f, W*.555f+34.0f, 117.0f, 1.0f);

    // Two central oscilloscope windows, recessed into the metal console.
    const float displayY = easyMode ? H*.745f : H*.385f;
    const float displayH = easyMode ? H*.135f : H*.155f;
    const float leftX = easyMode ? W*.105f : W*.045f;
    const float leftW = easyMode ? W*.79f : W*.405f;
    const float rightX = W*.475f, rightW = W*.405f;
    const bool satActive = processor.parameters.getRawParameterValue ("sat_enable")->load() >= 0.5f;
    auto drawDisplay = [&g, this, satActive] (juce::Rectangle<float> r, bool spectrum)
    {
        // Heavy cast-metal housing: deep shadow, oxidised steel body and stepped brass lips.
        const auto housing = r.expanded (9.0f);
        g.setColour (juce::Colour (0xff010201).withAlpha (.96f));
        g.fillRoundedRectangle (housing.translated (3.0f, 6.0f), 9.0f);
        juce::ColourGradient ironBody (juce::Colour (0xff5b5035), housing.getX(), housing.getY(),
                                       juce::Colour (0xff080a08), housing.getRight(), housing.getBottom(), false);
        g.setGradientFill (ironBody);
        g.fillRoundedRectangle (housing, 8.0f);

        // A separate aged-brass skin sits inside the forged cassette rim.
        // The procedural map is cached by TextureAssets and clipped to the
        // housing, so it adds material detail without touching the live glass.
        juce::Path brassClip;
        brassClip.addRoundedRectangle (housing.reduced (1.5f), 7.0f);
        g.saveState();
        g.reduceClipRegion (brassClip);
        g.setOpacity (.34f);
        g.drawImage (ZaagTextures::bronze(), housing);
        g.setOpacity (1.0f);
        juce::ColourGradient brassPatina (juce::Colour (0xffffe2a0).withAlpha (.18f),
                                           housing.getX(), housing.getY(),
                                           juce::Colour (0xff100b04).withAlpha (.38f),
                                           housing.getRight(), housing.getBottom(), false);
        g.setGradientFill (brassPatina);
        g.fillRoundedRectangle (housing, 8.0f);
        g.restoreState();

        g.setColour (juce::Colour (0xffb18a3d).withAlpha (.52f));
        g.drawRoundedRectangle (housing.reduced (1.0f), 7.0f, 1.4f);
        g.setColour (juce::Colour (0xff080906));
        g.drawRoundedRectangle (housing.reduced (3.5f), 6.0f, 2.2f);
        g.setColour (juce::Colour (0xffc7a45a).withAlpha (.34f));
        g.drawRoundedRectangle (housing.reduced (5.0f), 5.0f, .8f);

        // Recessed cavity and black gasket separate the glass from the metal.
        g.setColour (juce::Colour (0xff020302));
        g.fillRoundedRectangle (r.expanded (2.0f), 5.0f);
        g.setColour (juce::Colour (0xffb28a3c).withAlpha (.34f));
        g.drawRoundedRectangle (r.expanded (1.0f), 5.0f, 1.0f);
        juce::ColourGradient glass (juce::Colour (0xff101711), r.getX(), r.getY(),
                                    juce::Colour (0xff010403), r.getRight(), r.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (r, 4.0f);
        juce::Path glassClip;
        glassClip.addRoundedRectangle (r, 4.0f);
        g.saveState();
        g.reduceClipRegion (glassClip);
        g.setColour (yellowDim.withAlpha (.5f)); g.drawRoundedRectangle (r, 5, 1.2f);
        g.setColour (juce::Colour (0xffffd45a).withAlpha (.18f));
        g.drawRoundedRectangle (r.reduced (2.0f), 4, .65f);
        g.setColour (yellow.withAlpha (.12f));
        for (int i=1; i<12; ++i) g.drawVerticalLine ((int)(r.getX()+r.getWidth()*i/12), r.getY(), r.getBottom());
        for (int i=1; i<6; ++i) g.drawHorizontalLine ((int)(r.getY()+r.getHeight()*i/6), r.getX(), r.getRight());

        // The oscilloscope glass has a faint smoked-metal contamination layer:
        // grain and corrosion sit beneath the live signal, never over it.
        g.setOpacity (.16f);
        g.drawImage (ZaagTextures::iron(), r);
        g.setOpacity (1.0f);
        juce::ColourGradient glassFalloff (juce::Colour (0xff000000).withAlpha (.02f),
                                            r.getCentreX(), r.getY(),
                                            juce::Colour (0xff000000).withAlpha (.34f),
                                            r.getCentreX(), r.getBottom(), false);
        g.setGradientFill (glassFalloff);
        g.fillRoundedRectangle (r, 4.0f);

        if (spectrum)
        {
            const float labelH = satActive ? 15.0f : 3.0f;
            const float controlsH = satActive ? 41.0f : 0.0f;
            const float plotTop = r.getY() + labelH;
            const float plotBottom = r.getBottom() - controlsH - 3.0f;
            const float plotH = juce::jmax (8.0f, plotBottom - plotTop);
            const float barWidth = r.getWidth() / (float) spectrumData.size();

            if (satActive)
            {
                const double rate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 44100.0;
                const std::array<float, 5> edges { 20.0f, 120.0f, 650.0f, 3200.0f,
                                                   (float) juce::jmin (20000.0, rate * 0.49) };
                const std::array<juce::Colour, 4> bandColours {
                    juce::Colour (0xffffb52e), juce::Colour (0xffffd24a),
                    juce::Colour (0xffe7a52b), juce::Colour (0xffffe477) };
                auto hzToX = [&] (float hz)
                {
                    const double bin = juce::jmax (1.0, (double) hz * 1024.0 / rate);
                    const float fraction = juce::jlimit (0.0f, 1.0f,
                        (float) (std::log (bin) / std::log (511.0)));
                    return r.getX() + fraction * r.getWidth();
                };
                const std::array<const char*, 4> names { "LOW", "LOW-MID", "HIGH-MID", "HIGH" };
                for (int band = 0; band < 4; ++band)
                {
                    const float x0 = band == 0 ? r.getX() : hzToX (edges[(size_t) band]);
                    const float x1 = band == 3 ? r.getRight() : hzToX (edges[(size_t) band + 1]);
                    const float width = juce::jmax (1.0f, x1 - x0);
                    const auto colour = bandColours[(size_t) band];
                    g.setColour (colour.withAlpha (.10f));
                    g.fillRect (x0, plotTop, width, plotH);
                    g.setColour (colour.withAlpha (.08f));
                    g.fillRect (x0, plotBottom - 5.0f, width, 5.0f);
                    const float activity = satBandLevels[(size_t) band];
                    const float activityW = width * activity;
                    g.setColour (colour.withAlpha (.22f));
                    g.fillRect (x0, plotBottom - 5.0f, activityW, 5.0f);
                    g.setColour (colour.withAlpha (.95f));
                    g.fillRect (x0, plotBottom - 2.0f, activityW, 2.0f);
                    g.setColour (colour.withAlpha (.85f));
                    g.setFont (juce::Font (juce::FontOptions (8.0f, juce::Font::bold).withName ("Arial")));
                    if (band > 0)
                    {
                        const float cx = x0;
                        g.setColour (juce::Colour (0xffffe9a0).withAlpha (.8f));
                        g.drawLine (cx, plotTop, cx, plotBottom, 1.1f);
                        juce::Path marker;
                        marker.addTriangle (cx, plotTop - 1.0f, cx - 3.0f, plotTop + 4.0f,
                                            cx + 3.0f, plotTop + 4.0f);
                        g.fillPath (marker);
                    }
                }
            }

            // Fluid spectrum: a luminous filled contour, soft halo and slowly falling peak caps.
            const float baseline = plotBottom - 6.0f;
            juce::Path contour, filled;
            std::array<juce::Point<float>, 64> points {};
            for (int i = 0; i < (int) spectrumData.size(); ++i)
            {
                const float level = std::pow (juce::jlimit (0.0f, 1.0f, spectrumData[(size_t) i]), .82f);
                const float x = r.getX() + (i + .5f) * barWidth;
                const float y = baseline - level * plotH * .84f;
                points[(size_t) i] = { x, y };
                if (i == 0) contour.startNewSubPath (x, y);
                else contour.lineTo (x, y);
                auto& held = spectrumPeakHold[(size_t) i];
                held = juce::jmax (level, held - .0065f);
            }

            filled.startNewSubPath (points[0].x, baseline);
            filled.lineTo (points[0].x, points[0].y);
            for (int i = 1; i < (int) points.size(); ++i)
            {
                const auto mid = (points[(size_t) i-1] + points[(size_t) i]) * .5f;
                filled.quadraticTo (points[(size_t) i-1].x, points[(size_t) i-1].y, mid.x, mid.y);
            }
            filled.lineTo (points.back().x, points.back().y);
            filled.lineTo (points.back().x, baseline);
            filled.closeSubPath();

            juce::ColourGradient spectrumFill (juce::Colour (0xffffd34a).withAlpha (.36f),
                                                r.getX(), plotTop,
                                                juce::Colour (0xffb56b12).withAlpha (.015f),
                                                r.getX(), baseline, false);
            g.setGradientFill (spectrumFill);
            g.fillPath (filled);
            g.setColour (juce::Colour (0xffffcf3f).withAlpha (.18f));
            g.strokePath (contour, juce::PathStrokeType (10.0f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colour (0xffffe477).withAlpha (.96f));
            g.strokePath (contour, juce::PathStrokeType (2.1f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Peak-hold sparks make transients readable between FFT refreshes.
            for (int i = 0; i < (int) points.size(); i += 2)
            {
                const float capY = baseline - spectrumPeakHold[(size_t) i] * plotH * .84f;
                const float capX = points[(size_t) i].x;
                g.setColour (yellowHot.withAlpha (.68f));
                g.fillRoundedRectangle (capX - 1.0f, capY - 1.0f, 2.0f, 3.0f, 1.0f);
            }

            // A narrow moving sweep line and its fading tail add motion without obscuring the trace.
            const float sweepX = r.getX() + std::fmod (animationFrame * 2.35f,
                                                        juce::jmax (1.0f, r.getWidth()));
            juce::ColourGradient sweep (juce::Colour (0xffffe9a0).withAlpha (.0f),
                                        sweepX - 28.0f, plotTop,
                                        juce::Colour (0xffffe9a0).withAlpha (.22f),
                                        sweepX, plotTop, false);
            g.setGradientFill (sweep);
            g.fillRect (sweepX - 28.0f, plotTop, 28.0f, plotH);
            g.setColour (yellowHot.withAlpha (.38f));
            g.drawVerticalLine ((int) sweepX, plotTop, baseline);

            // Frequency ticks are etched into the lower glass edge.
            const std::array<const char*, 5> freqLabels { "20", "120", "650", "3.2K", "20K" };
            const std::array<float, 5> freqHz { 20.0f, 120.0f, 650.0f, 3200.0f, 20000.0f };
            g.setFont (juce::Font (juce::FontOptions (7.0f).withName ("Arial")));
            for (int tick = 0; tick < 5; ++tick)
            {
                const float tx = tick == 0 ? r.getX() : (tick == 4 ? r.getRight() :
                    r.getX() + r.getWidth() * (float) std::log (freqHz[(size_t) tick] / 20.0f)
                    / (float) std::log (20000.0f / 20.0f));
                g.setColour (parchment.withAlpha (.52f));
                g.drawVerticalLine ((int) tx, baseline + 1.0f, r.getBottom() - 2.0f);
                g.drawText (freqLabels[(size_t) tick], (int) tx - 14, (int) baseline + 1,
                            28, 9, juce::Justification::centred);
            }
        }
        else if (visualiserPeak > .0005f)
        {
            juce::Path wave;
            for (int i=0; i<visualiserSize; ++i)
            {
                const float x = r.getX() + (float) i / (visualiserSize-1) * r.getWidth();
                const float y = r.getCentreY() - waveformData[(size_t) i] * r.getHeight() * .43f;
                if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
            }
            g.setColour (yellow.withAlpha (.20f)); g.strokePath (wave, juce::PathStrokeType (7));
            g.setColour (yellowHot); g.strokePath (wave, juce::PathStrokeType (1.8f));
        }
        else
        {
            g.setColour (yellowDim.withAlpha (.45f));
            g.drawHorizontalLine ((int) r.getCentreY(), r.getX()+4, r.getRight()-4);
        }

        // Restrained glass reflections and grime; the live trace remains readable.
        juce::ColourGradient reflection (juce::Colour (0xfffff0c4).withAlpha (.095f),
                                         r.getX(), r.getY(),
                                         juce::Colour (0xfffff0c4).withAlpha (0.0f),
                                         r.getX()+r.getWidth()*.48f, r.getY()+r.getHeight()*.62f, false);
        g.setGradientFill (reflection);
        juce::Path sheen;
        sheen.startNewSubPath (r.getX()+r.getWidth()*.04f, r.getY());
        sheen.lineTo (r.getX()+r.getWidth()*.24f, r.getY());
        sheen.lineTo (r.getX()+r.getWidth()*.58f, r.getBottom());
        sheen.lineTo (r.getX()+r.getWidth()*.43f, r.getBottom());
        sheen.closeSubPath();
        g.fillPath (sheen);
        g.setColour (juce::Colour (0xffd5bd80).withAlpha (.10f));
        g.drawLine (r.getX()+8.0f, r.getY()+2.0f, r.getRight()-10.0f, r.getY()+2.0f, .65f);
        g.restoreState();

        // Four countersunk fasteners lock the display cassette into the console.
        const float bolt = juce::jlimit (2.2f, 3.2f, r.getHeight()*.075f);
        drawRivet (g, housing.getX()+5.0f, housing.getY()+5.0f, bolt);
        drawRivet (g, housing.getRight()-5.0f, housing.getY()+5.0f, bolt);
        drawRivet (g, housing.getX()+5.0f, housing.getBottom()-5.0f, bolt);
        drawRivet (g, housing.getRight()-5.0f, housing.getBottom()-5.0f, bolt);
    };
    if (!transitionActive)
    {
        drawDisplay ({leftX, displayY, leftW, displayH}, false);
        if (!easyMode)
            drawDisplay ({rightX, displayY, rightW, displayH}, true);
        g.setColour (yellow); g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold).withName ("Arial")));
        g.drawText ("KICK WAVEFORM", (int)leftX+5, (int)displayY-19, 180, 17, juce::Justification::left);
        if (!easyMode)
            g.drawText ("FREQUENCY SPECTRUM", (int)rightX+5, (int)displayY-19, 220, 17, juce::Justification::left);
    
        // Side-mounted vertical LED meters belong to the expanded PRO workbench.
        if (!easyMode) for (int side=0; side<2; ++side)
        {
            const float x = side==0 ? 20.0f : W-34.0f;
            g.setColour (juce::Colour (0xff020302)); g.fillRoundedRectangle (x, displayY-3, 13, displayH+7, 3);
            for (int i=0; i<22; ++i)
            {
                const float threshold = (float) (i + 1) / 22.0f;
                const bool on = visualiserPeak > threshold * .95f;
                g.setColour (on ? yellow.withAlpha (.92f) : yellowDim.withAlpha (.22f));
                g.fillRect (juce::Rectangle<float> (x+3.0f, displayY+displayH-5.0f-i*(displayH-8.0f)/22.0f, 7.0f, 3.0f));
            }
        }
    
    }

    // PRO gets its extra divider and lower workbench floor; EASY stays minimal.
    if (!easyMode)
    {
        g.setColour (yellowDim.withAlpha (.5f)); g.drawLine (W*.04f, H*.645f, W*.96f, H*.645f, 1);
        g.setColour (juce::Colour (0xff090905)); g.fillRect (juce::Rectangle<float> (14.0f, H*.655f, W-28.0f, H*.325f));
        g.setColour (yellowDim.withAlpha (.65f)); g.drawRect (juce::Rectangle<float> (14.0f, H*.655f, W-28.0f, H*.325f), 1.0f);
    }

    // Control captions are rendered by their JUCE Label components only.
    // Drawing a second copy here caused the lower-row lettering to collide.
    const float margin = W*.035f, gap = W*.012f;
    const float topY = H*.190f, bottomY = H*.575f;
    const float easyGap = W*.018f;
    const float easyTopCell = (W-2.0f*margin-3.0f*easyGap)/4.0f;
    const float easyBottomCell = (W-2.0f*margin-4.0f*easyGap)/5.0f;
    if (!transitionActive)
    {
        for (int i=0; i<9; ++i)
        {
            const bool topRow = i < 4;
            const int col = topRow ? i : i-4;
            const float rowCell = topRow ? easyTopCell : easyBottomCell;
            const float x = margin + col*(rowCell+easyGap);
            const float y = easyMode ? (topRow ? H*.185f : H*.475f) : (topRow ? topY : bottomY);
            const float cardW = easyMode ? rowCell : rowCell;
            const float h = easyMode ? (topRow ? H*.215f : H*.235f) : (topRow ? H*.145f : H*.215f);
            // Deep shadow and weathered stone slab silhouette behind the JUCE slider.
            juce::Path slab;
            slab.startNewSubPath (x+cardW*.5f, y);
            slab.lineTo (x+cardW*.91f, y+h*.15f);
            slab.lineTo (x+cardW*.89f, y+h*.88f);
            slab.quadraticTo (x+cardW*.88f, y+h, x+cardW*.72f, y+h);
            slab.lineTo (x+cardW*.28f, y+h);
            slab.quadraticTo (x+cardW*.12f, y+h, x+cardW*.11f, y+h*.88f);
            slab.lineTo (x+cardW*.09f, y+h*.15f);
            slab.closeSubPath();
            g.setColour (juce::Colour (0xff010201)); g.fillPath (slab, juce::AffineTransform::translation (2,5));
            juce::ColourGradient rock (juce::Colour (0xff55482c), x, y,
                                       juce::Colour (0xff100f0a), x+cardW, y+h, false);
            g.setGradientFill (rock); g.fillPath (slab);
            ZaagTextures::drawInPath (g, slab, ZaagTextures::stone(), { x, y, cardW, h }, .92f);

            // The stone is seated in a forged iron cradle, not painted onto the panel.
            g.setColour (juce::Colour (0xff020302).withAlpha (.96f));
            g.strokePath (slab, juce::PathStrokeType (8.0f));
            g.setColour (juce::Colour (0xff8c7139).withAlpha (.58f));
            g.strokePath (slab, juce::PathStrokeType (3.0f));
            g.setColour (juce::Colour (0xffd4b66b).withAlpha (.28f));
            g.strokePath (slab, juce::PathStrokeType (1.0f));
            juce::Path inset = slab;
            inset.applyTransform (juce::AffineTransform::scale (.965f, .955f,
                x+cardW*.5f, y+h*.5f));
            g.setColour (juce::Colour (0xff050604).withAlpha (.52f));
            g.strokePath (inset, juce::PathStrokeType (1.2f));
            g.setColour (juce::Colour (0xff8a7134).withAlpha (.7f));
            g.strokePath (slab, juce::PathStrokeType (1.0f));

            // Forged retaining pins and tiny worn edge catches.
            const float pin = juce::jlimit (2.0f, 3.2f, h*.035f);
            drawRivet (g, x+cardW*.145f, y+h*.20f, pin);
            drawRivet (g, x+cardW*.855f, y+h*.20f, pin);
            drawRivet (g, x+cardW*.145f, y+h*.82f, pin);
            drawRivet (g, x+cardW*.855f, y+h*.82f, pin);
            g.setColour (parchment.withAlpha (.12f));
            for (int k=0; k<19; ++k)
            {
                const float gx=x+cardW*(.18f+((k*17)%61)/100.0f);
                const float gy=y+h*(.18f+((k*23)%65)/100.0f);
                g.drawLine (gx,gy,gx+3+(k%5),gy+1+(k%4),.7f);
            }
            g.setColour (yellowDim.withAlpha (.8f));
            g.drawLine (x+cardW*.5f,y+h*.09f,x+cardW*.5f,y+h*.28f,1.4f);
            g.drawLine (x+cardW*.39f,y+h*.16f,x+cardW*.61f,y+h*.16f,1.4f);
            // Hairline fractures emerge from the weathered outer shoulders.
            if (i==0 || i==3 || i==5 || i==8)
            {
                drawStoneCrack (g, x+cardW*.17f, y+h*.30f, h*.36f, i==3 || i==8);
                drawStoneCrack (g, x+cardW*.83f, y+h*.52f, h*.24f, i==0 || i==5);
            }
        }
    
    }

    // Footer ornament and animated output readout.
    g.setColour (yellowDim); g.drawLine (28, H-23, W-28, H-23, 1);
    g.setColour (parchment); g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold).withName ("Arial")));
    g.drawText ("ZAAG LOOPA  //  SIX FEET UNDER  //  MIDI TRIGGERED",
                28, (int)H-20, (int)W-56, 13, juce::Justification::centred);

    if (aboutOpen)
    {
        g.setColour (juce::Colours::black.withAlpha (.78f));
        g.fillRect (getLocalBounds());
        const juce::Rectangle<float> panel (W*.31f, H*.25f, W*.38f, H*.49f);
        g.setColour (juce::Colour (0xff050503)); g.fillRoundedRectangle (panel.translated (4.0f, 6.0f), 9.0f);
        juce::ColourGradient plaque (juce::Colour (0xff39301a), panel.getX(), panel.getY(),
                                     juce::Colour (0xff0a0a07), panel.getRight(), panel.getBottom(), false);
        g.setGradientFill (plaque); g.fillRoundedRectangle (panel, 9.0f);
        g.setColour (yellowDim); g.drawRoundedRectangle (panel, 9.0f, 2.0f);
        g.setColour (yellow.withAlpha (.55f)); g.drawRoundedRectangle (panel.reduced (7.0f), 6.0f, 1.0f);
        drawSkullEmblem (g, W*.5f, panel.getY()+72.0f, 42.0f, .9f);
        g.setColour (yellowHot); g.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (43.0f));
        g.drawText ("ZAAG LOOPA", (int)panel.getX()+12, (int)panel.getY()+112,
                    (int)panel.getWidth()-24, 54, juce::Justification::centred);
        g.setColour (parchment); g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold).withName ("Arial")));
        g.drawText ("MODULAR ZAAG KICK CONSTRUCTOR", (int)panel.getX()+12, (int)panel.getY()+171,
                    (int)panel.getWidth()-24, 20, juce::Justification::centred);
        g.setColour (yellowDim); g.drawLine (panel.getX()+34.0f, panel.getY()+207.0f,
                                             panel.getRight()-34.0f, panel.getY()+207.0f, 1.0f);
        g.setColour (parchment.withAlpha (.92f)); g.setFont (juce::Font (juce::FontOptions (11.0f).withName ("Arial")));
        const juce::String credits = "DESIGN & DEVELOPMENT\nLOOPA AUDIO\n\nAUDIO ENGINE / GUI\nZAAG LOOPA TEAM\n\nTYPEFACE\nPIRATA ONE  •  SIL OPEN FONT LICENSE\n\nBUILT FOR THE UNDERGROUND";
        g.drawFittedText (credits, panel.reduced (25.0f).withTrimmedTop (218.0f).withTrimmedBottom (52.0f).toNearestInt(),
                          juce::Justification::centred, 10, 1.12f);
    }
   #if defined(ZAAG_HAS_VISUAL_ASSETS)
    // Artwork overlays are painted beneath JUCE child controls, so all existing
    // sliders, buttons and parameter attachments remain fully interactive.
    g.saveState();
    g.setOpacity (0.34f);
    if (backgroundImage.isValid())
        g.drawImage (backgroundImage, juce::Rectangle<float> (14.0f, 14.0f, W-28.0f, H-28.0f));
    g.setOpacity (1.0f);
    // Keep decorative artwork compact and tucked into the frame so it
    // supports the console instead of competing with the controls.
    if (logoImage.isValid())
        g.drawImageWithin (logoImage, (int)(W*.025f), (int)(H*.025f),
                           (int)(W*.155f), (int)(H*.135f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    if (gravediggerImage.isValid())
        g.drawImageWithin (gravediggerImage, (int)(W*.805f), (int)(H*.105f),
                           (int)(W*.145f), (int)(H*.235f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    g.setOpacity (0.58f);
    if (chainTrimImage.isValid())
        g.drawImageWithin (chainTrimImage, (int)(W*.825f), (int)(H*.025f),
                           (int)(W*.135f), (int)(H*.065f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    if (skullImage.isValid())
        g.drawImageWithin (skullImage, (int)(W*.012f), (int)(H*.555f),
                           (int)(W*.045f), (int)(H*.105f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    if (angelLeftImage.isValid())
        g.drawImageWithin (angelLeftImage, (int)(W*.012f), (int)(H*.735f),
                           (int)(W*.065f), (int)(H*.175f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    if (angelRightImage.isValid())
        g.drawImageWithin (angelRightImage, (int)(W*.923f), (int)(H*.735f),
                           (int)(W*.065f), (int)(H*.175f),
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    g.restoreState();
   #endif

}

void ZaagForgeAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    if (!transitionActive)
        return;

    const float eased = transitionProgress * transitionProgress
                      * (3.0f - 2.0f * transitionProgress);
    const float remaining = 1.0f - eased;

    // Old complete modules travel out; destination modules travel in from the
    // opposite edge. Their custom-painted stone and display graphics are part
    // of the same tile as their JUCE controls.
    g.setOpacity (remaining);
    const float outgoingX = -transitionOffset * eased;
    for (const auto& item : transitionItems)
        g.drawImageAt (item.image,
                       item.bounds.getX() + (int) std::round (outgoingX),
                       item.bounds.getY());

    g.setOpacity (eased);
    const float incomingX = transitionOffset * remaining;
    for (const auto& item : incomingTransitionItems)
        g.drawImageAt (item.image,
                       item.bounds.getX() + (int) std::round (incomingX),
                       item.bounds.getY());
    g.setOpacity (1.0f);
}

void ZaagForgeAudioProcessorEditor::resized()
{
    const float W=(float)getWidth(), H=(float)getHeight();
    const float margin=W*.035f;
    const float easyGap=W*.018f;
    const float easyTopCell=(W-2.0f*margin-3.0f*easyGap)/4.0f;
    const float easyBottomCell=(W-2.0f*margin-4.0f*easyGap)/5.0f;
    const float topY=H*.190f, bottomY=H*.575f;
    const std::array<int,9> primary { 5,8,23,24,25,26,27,28,29 };

    // The nine hero controls sit directly on the nine tombstone faceplates.
    for (int slot=0; slot<9; ++slot)
    {
        auto& c=*controls[(size_t)primary[(size_t)slot]];
        const bool topRow = slot < 4;
        const int col = topRow ? slot : slot-4;
        const float cardW = topRow ? easyTopCell : easyBottomCell;
        const float x = margin + col*(cardW+easyGap);
        const float y = easyMode ? (topRow ? H*.185f : H*.475f) : (topRow ? topY : bottomY);
        const float h = easyMode ? (topRow ? H*.215f : H*.235f) : (topRow ? H*.145f : H*.215f);
        const int knobW=(int)(cardW*.82f);
        // Reserve a clean caption lane below the rotary value readout.
        const int knobH=(int)(h*.66f);
        const int cx=(int)(x+(cardW-knobW)*.5f);
        const int cy=(int)(y+h*.035f);
        if (primary[(size_t)slot] == 0)
        {
            const int pitchW = (int)(cardW*.48f);
            const int pitchY = (int)(y+h*.02f);
            const int pitchH = (int)(h*.80f);
            c.slider.setBounds ((int)(x+(cardW-pitchW)*.5f), pitchY, pitchW, pitchH);
            c.choice.setBounds ((int)(x+(cardW-pitchW)*.5f), pitchY, pitchW, pitchH);
        }
        else
        {
            c.slider.setBounds(cx,cy,knobW,knobH);
            c.choice.setBounds(cx,cy,knobW,knobH);
        }
        c.label.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (15.0f));
        c.label.setBounds((int)x,(int)(y+h-21),(int)cardW,19);
    }

    // PRO workbench: existing oscillator/FM controls plus one ADSR and one assignable LFO.
    const std::array<int,21> advanced { 0,1,2,3,4,6,7,9,10,11,12,13,14,15,16,17,18,19,20,21,22 };
    const float stripH=H*.115f;
    const float aw=(W-70.0f)/11.0f;
    for (int i=0;i<(int)advanced.size();++i)
    {
        auto& c=*controls[(size_t)advanced[(size_t)i]];
        const int row = i < 11 ? 0 : 1;
        const int col = row == 0 ? i : i-11;
        const float rowWidth = row == 0 ? 11.0f : 10.0f;
        const float cellW = (W-70.0f)/rowWidth;
        const int x=(int)(35+col*cellW);
        const int y=(int)(H*(row == 0 ? .665f : .815f));
        c.label.setFont (juce::Font (getZaagDisplayTypeface()).withHeight (11.0f));
        c.label.setBounds(x,y,(int)cellW-3,14);
        if(c.isChoice) c.choice.setBounds(x+1,y+15,(int)cellW-4,(int)stripH-15);
        else c.slider.setBounds(x+1,y+15,(int)cellW-4,(int)stripH-15);
    }

    easyButton.setBounds((int)W-330,22,72,30);
    proButton.setBounds((int)W-250,22,72,30);
    randomButton.setBounds((int)W-170,22,78,30);
    resetButton.setBounds((int)W-84,22,62,30);
    const float displayY = easyMode ? H*.745f : H*.385f;
    const float rightX = W*.475f, rightW = W*.405f;
    const float displayH = easyMode ? H*.135f : H*.155f;
    multibandToggle.setBounds ((int)(rightX+rightW-92.0f), (int)(displayY-23.0f), 90, 20);
    const double rate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 44100.0;
    const std::array<float, 5> edges { 20.0f, 120.0f, 650.0f, 3200.0f,
                                       (float) juce::jmin (20000.0, rate * 0.49) };
    auto hzToX = [&] (float hz)
    {
        const double bin = juce::jmax (1.0, (double) hz * 1024.0 / rate);
        const float fraction = juce::jlimit (0.0f, 1.0f,
            (float) (std::log (bin) / std::log (511.0)));
        return rightX + fraction * rightW;
    };
    const bool satActiveNow = !aboutOpen && !easyMode && processor.parameters.getRawParameterValue ("sat_enable")->load() >= 0.5f;
    for (int band = 0; band < 4; ++band)
    {
        const float x0 = band == 0 ? rightX : hzToX (edges[(size_t) band]);
        const float x1 = band == 3 ? rightX + rightW : hzToX (edges[(size_t) band + 1]);
        const int bx = (int) x0, bw = juce::jmax (42, (int) (x1 - x0));
        satBandLabels[(size_t) band].setBounds (bx+2, (int) displayY+1, bw-4, 12);
        satDriveSliders[(size_t) band].setBounds (bx+3, (int)(displayY+displayH-40.0f), bw-6, 18);
        satTypeBoxes[(size_t) band].setBounds (bx+5, (int)(displayY+displayH-21.0f), bw-10, 19);
        satBandLabels[(size_t) band].setVisible (satActiveNow);
        satDriveSliders[(size_t) band].setVisible (satActiveNow);
        satTypeBoxes[(size_t) band].setVisible (satActiveNow);
    }
    title.setBounds(24,20,(int)(W*.46f),82);
    aboutCloseButton.setBounds ((int)(W*.31f+W*.38f-94.0f), (int)(H*.25f+H*.49f-43.0f), 76, 25);
    aboutCloseButton.setVisible (startupComplete && aboutOpen);
    subtitle.setBounds(40,106,(int)(W*.48f),24);
    footer.setBounds(28,(int)H-20,(int)W-56,13);

    // Hide legacy module containers; the reference has one continuous console.
    for (auto& module : modules) module.setVisible(false);
    for (auto& note : moduleNotes) note.setVisible(false);
    multibandToggle.setVisible (startupComplete && !aboutOpen && !easyMode);
    easyButton.setVisible (startupComplete && !aboutOpen);
    proButton.setVisible (startupComplete && !aboutOpen);
    randomButton.setVisible (startupComplete && !aboutOpen);
    resetButton.setVisible (startupComplete && !aboutOpen);
    applyTransitionOffset();
}

