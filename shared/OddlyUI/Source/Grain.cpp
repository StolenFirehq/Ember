#include "Grain.h"
#include "OddlyLookAndFeel.h"

namespace oddly
{
namespace
{
    struct Entry
    {
        Grain::Kind kind;
        int w, h;
        juce::Image image;
    };

    // Small LRU: a resize generates a new image, older sizes fall out.
    struct Cache
    {
        static constexpr size_t maxEntries = 4;
        std::vector<Entry> entries;
    };
}

juce::Image Grain::get (Kind kind, int w, int h, float pixelScale)
{
    static Cache cache;
    JUCE_ASSERT_MESSAGE_THREAD

    for (size_t i = 0; i < cache.entries.size(); ++i)
        if (cache.entries[i].kind == kind && cache.entries[i].w == w && cache.entries[i].h == h)
        {
            if (i != 0)
                std::rotate (cache.entries.begin(), cache.entries.begin() + (long) i, cache.entries.begin() + (long) i + 1);
            return cache.entries.front().image;
        }

    auto img = generate (kind, w, h, pixelScale);
    cache.entries.insert (cache.entries.begin(), { kind, w, h, img });
    if (cache.entries.size() > Cache::maxEntries)
        cache.entries.pop_back();
    return img;
}

void Grain::draw (juce::Graphics& g, Kind kind, juce::Rectangle<float> area, float opacity)
{
    if (area.isEmpty() || opacity <= 0.0f)
        return;

    // Quantise the scale so tiny float jitter does not regenerate.
    const auto scale = juce::jlimit (0.5f, 8.0f, std::round (g.getInternalContext().getPhysicalPixelScaleFactor() * 20.0f) / 20.0f);
    const auto w = juce::jmax (1, (int) std::ceil (area.getWidth() * scale));
    const auto h = juce::jmax (1, (int) std::ceil (area.getHeight() * scale));
    const auto img = get (kind, w, h, scale);

    g.setOpacity (juce::jmin (1.0f, opacity));
    g.drawImageTransformed (img, juce::AffineTransform::scale (1.0f / scale).translated (area.getX(), area.getY()));
    g.setOpacity (1.0f);
}

juce::Image Grain::generate (Kind kind, int w, int h, float pixelScale)
{
    juce::Image img (juce::Image::ARGB, w, h, true);
    juce::Random rng (kind == Kind::surface ? 0x0dd1ee : 0xb10b5);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);

    const auto light = colours::surface;
    const auto ink = colours::ink;

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const auto v = rng.nextFloat();
            juce::Colour c;
            if (kind == Kind::surface)
            {
                // Bipolar fine noise, mean alpha ~5 %.
                const auto s = v * 2.0f - 1.0f;
                c = (s < 0.0f ? ink : juce::Colours::white).withAlpha (std::abs (s) * 0.10f);
            }
            else
            {
                // Light specks, mean alpha ~9 %, skewed so most pixels are near-black.
                c = light.withAlpha (v * v * 0.32f);
            }
            bd.setPixelColour (x, y, c);
        }

    // Sparse speckles (~0.15 % of design pixels), one design px wide.
    const auto speck = juce::jmax (1, juce::roundToInt (pixelScale));
    const auto designPixels = (double) w * h / (double) (pixelScale * pixelScale);
    const auto count = (int) (designPixels * 0.0015);
    const auto speckColour = kind == Kind::surface ? ink : light;
    for (int i = 0; i < count; ++i)
    {
        const auto sx = rng.nextInt (w), sy = rng.nextInt (h);
        const auto a = kind == Kind::surface ? 0.22f + 0.3f * rng.nextFloat() : 0.25f + 0.35f * rng.nextFloat();
        for (int dy = 0; dy < speck && sy + dy < h; ++dy)
            for (int dx = 0; dx < speck && sx + dx < w; ++dx)
                bd.setPixelColour (sx + dx, sy + dy, speckColour.withAlpha (a));
    }

    return img;
}
} // namespace oddly
