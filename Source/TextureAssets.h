#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <cstdint>

namespace ZaagTextures
{
    namespace detail
    {
        inline float hash (int x, int y, int seed)
        {
            std::uint32_t n = (std::uint32_t) x * 0x8da6b343u
                            ^ (std::uint32_t) y * 0xd8163841u
                            ^ (std::uint32_t) seed * 0xcb1ab31fu;
            n ^= n >> 13; n *= 0x85ebca6bu;
            n ^= n >> 16; n *= 0xc2b2ae35u; n ^= n >> 16;
            return (float) (n & 0x00ffffffu) / 16777215.0f;
        }

        inline float smooth (float t) { return t * t * (3.0f - 2.0f * t); }

        inline float noise (float x, float y, int seed)
        {
            const int ix = (int) std::floor (x), iy = (int) std::floor (y);
            const float fx = smooth (x - (float) ix), fy = smooth (y - (float) iy);
            const float a = hash (ix,     iy,     seed);
            const float b = hash (ix + 1, iy,     seed);
            const float c = hash (ix,     iy + 1, seed);
            const float d = hash (ix + 1, iy + 1, seed);
            const float top = a + (b - a) * fx;
            const float bot = c + (d - c) * fx;
            return top + (bot - top) * fy;
        }

        inline float fbm (float x, float y, int seed)
        {
            float sum = 0.0f, amplitude = .5f, normaliser = 0.0f;
            for (int octave = 0; octave < 4; ++octave)
            {
                sum += noise (x, y, seed + octave * 37) * amplitude;
                normaliser += amplitude;
                x *= 2.03f; y *= 2.03f; amplitude *= .5f;
            }
            return sum / normaliser;
        }

        inline juce::uint8 channel (float value)
        {
            return (juce::uint8) juce::jlimit (0.0f, 255.0f, value);
        }
    }

    // Procedural, tileable-looking material maps. Generated once and cached;
    // no per-frame texture synthesis is performed by the editor.
    inline juce::Image makeTexture (int style)
    {
        constexpr int size = 512;
        juce::Image image (juce::Image::RGB, size, size, true);
        const int seed = 0x5a17 + style * 7919;

        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const float fx = (float) x, fy = (float) y;
                float red = 0.0f, green = 0.0f, blue = 0.0f;

                if (style == 0) // aged limestone / cemetery slate
                {
                    const float warpX = (detail::fbm (fx * .012f, fy * .012f, seed) - .5f) * 13.0f;
                    const float warpY = (detail::fbm (fx * .012f + 19.0f, fy * .012f, seed + 5) - .5f) * 13.0f;
                    const float broad = detail::fbm ((fx + warpX) * .014f, (fy + warpY) * .014f, seed + 11);
                    const float strata = detail::noise (fx * .035f + warpY * .12f,
                                                        fy * .018f + warpX * .08f, seed + 23);
                    const float grain = detail::noise (fx * .31f, fy * .31f, seed + 41);
                    const float micro = detail::hash (x, y, seed + 59);
                    float value = 24.0f + broad * 25.0f + strata * 12.0f
                                + (grain - .5f) * 15.0f + (micro - .5f) * 9.0f;

                    // Fine mineral veins with a dark recessed core and a faint lit lip.
                    const float veinField = std::abs (std::sin (fx * .027f + fy * .010f
                        + detail::fbm (fx * .019f, fy * .019f, seed + 71) * 2.8f));
                    if (veinField < .026f) value -= 12.0f;
                    else if (veinField < .044f) value += 3.5f;

                    // Random pitting and weather erosion, clustered rather than uniform noise.
                    const float pit = detail::hash (x / 2, y / 2, seed + 83);
                    const float erosion = detail::noise (fx * .085f, fy * .085f, seed + 97);
                    if (pit > .965f && erosion < .56f) value -= 17.0f;
                    if (pit > .992f) value += 8.0f;

                    const float damp = juce::jlimit (0.0f, 1.0f,
                        (detail::fbm (fx * .009f + 31.0f, fy * .009f, seed + 107) - .59f) * 4.0f);
                    value += damp * 3.0f;
                    red = value * 1.12f + damp * 3.0f;
                    green = value * .99f + damp * 3.8f;
                    blue = value * .78f + damp * 1.8f;
                }
                else if (style == 1) // blackened, brushed iron with rust freckles and worn scratches
                {
                    const float broad = detail::fbm (fx * .009f, fy * .009f, seed + 13);
                    const float brush = detail::noise (fx * .055f, fy * .72f, seed + 29);
                    const float grain = detail::hash (x, y, seed + 43);
                    float value = 17.0f + broad * 13.0f + brush * 10.0f + (grain - .5f) * 8.0f;

                    const float scratchSeed = detail::hash (x / 3, 0, seed + 61);
                    const float scratchLine = detail::noise (fx * .035f, fy * .025f, seed + 67);
                    if (scratchSeed > .965f && scratchLine > .42f) value += 17.0f;
                    if (detail::hash (x / 5, y / 5, seed + 79) > .986f) value -= 10.0f;

                    const float rustMask = juce::jlimit (0.0f, 1.0f,
                        (detail::fbm (fx * .035f, fy * .035f, seed + 89) - .64f) * 5.0f);
                    red = value * 1.32f + rustMask * 27.0f;
                    green = value * 1.05f + rustMask * 12.0f;
                    blue = value * .72f + rustMask * 3.0f;
                }
                else // aged brass: directional brushing, oxidation blooms and tarnished pits
                {
                    const float broad = detail::fbm (fx * .012f, fy * .012f, seed + 131);
                    const float brush = detail::noise (fx * .48f, fy * .035f, seed + 137);
                    const float grain = detail::hash (x, y, seed + 149);
                    const float oxidation = juce::jlimit (0.0f, 1.0f,
                        (detail::fbm (fx * .026f, fy * .026f, seed + 157) - .61f) * 4.2f);
                    float value = 48.0f + broad * 28.0f + brush * 17.0f
                                + (grain - .5f) * 12.0f - oxidation * 13.0f;
                    const float scratch = detail::noise (fx * .18f, fy * .012f, seed + 163);
                    if (scratch > .79f && grain > .58f) value += 12.0f;
                    if (detail::hash (x / 4, y / 4, seed + 173) > .989f) value -= 18.0f;
                    red = value * 1.24f + oxidation * 12.0f;
                    green = value * .91f + oxidation * 13.0f;
                    blue = value * .53f + oxidation * 5.0f;
                }

                image.setPixelAt (x, y, juce::Colour::fromRGB (detail::channel (red),
                                                               detail::channel (green),
                                                               detail::channel (blue)));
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

    inline const juce::Image& bronze()
    {
        static const juce::Image image = makeTexture (2);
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

        // A restrained directional glaze gives the surface a readable bevel:
        // moonlit upper-left planes, soot-dark lower-right recesses.
        juce::ColourGradient relief (juce::Colour (0xffe6d39a).withAlpha (.105f),
                                     bounds.getX(), bounds.getY(),
                                     juce::Colour (0xff020201).withAlpha (.30f),
                                     bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill (relief);
        g.fillRect (bounds);
        g.restoreState();
    }
}
