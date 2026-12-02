#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace ZaagTextures
{
    inline juce::Image makeTexture (int style)
    {
        constexpr int size = 256;
        juce::Image image (juce::Image::RGB, size, size, true);
        juce::Random rng (0x5a17 + style * 7919);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const float n = rng.nextFloat();
                const float broad = std::sin (x * .071f + std::sin (y * .037f) * 4.0f)
                                  * std::cos (y * .053f + x * .013f);
                const float fine = (n - .5f) * (style == 0 ? 34.0f : 23.0f);
                float v = (style == 0 ? 42.0f : 25.0f) + broad * (style == 0 ? 15.0f : 9.0f) + fine;
                if (style == 0)
                {
                    const float crackA = std::abs (std::sin (x * .039f + y * .017f + std::sin (y*.09f)));
                    const float crackB = std::abs (std::sin (x * .013f - y * .061f + std::cos (x*.05f)));
                    if (crackA < .035f || crackB < .022f) v *= .38f;
                    const float moss = std::max (0.0f, std::sin (x*.021f + y*.031f)) * 5.0f;
                    image.setPixelAt (x, y, juce::Colour::fromRGB ((juce::uint8) juce::jlimit (0.0f, 255.0f, v + moss),
                                                                   (juce::uint8) juce::jlimit (0.0f, 255.0f, v * .91f + moss),
                                                                   (juce::uint8) juce::jlimit (0.0f, 255.0f, v * .70f)));
                }
                else
                {
                    const bool scratch = (std::fmod (x * .73f + y * .19f, 47.0f) < 1.1f);
                    if (scratch) v += 24.0f;
                    image.setPixelAt (x, y, juce::Colour::fromRGB ((juce::uint8) juce::jlimit (0.0f, 255.0f, v * 1.15f),
                                                                   (juce::uint8) juce::jlimit (0.0f, 255.0f, v * .91f),
                                                                   (juce::uint8) juce::jlimit (0.0f, 255.0f, v * .53f)));
                }
            }
        return image;
    }

    inline const juce::Image& stone()
    {
        static const juce::Image image = makeTexture (0);
        return image;
    }

    inline const juce::Image& iron()
    {
        static const juce::Image image = makeTexture (1);
        return image;
    }

    inline void drawInPath (juce::Graphics& g, const juce::Path& path,
                            const juce::Image& image, juce::Rectangle<float> bounds,
                            float opacity = .72f)
    {
        g.saveState();
        g.reduceClipRegion (path);
        g.setOpacity (opacity);
        g.drawImage (image, bounds);
        g.restoreState();
    }
}
