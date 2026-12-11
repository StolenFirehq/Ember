#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace oddly
{
// Procedural film grain. Generated once per (kind, physical size) into an Image and cached;
// drawing is a single image blit, so there is no per-frame generation cost.
// Message thread only.
class Grain
{
public:
    enum class Kind
    {
        surface, // fine dark/light noise (~5 % alpha) + sparse 1 px ink speckles (~0.15 % of pixels)
        blob     // light #E4DFD5 specks (~9 % alpha) + sparse 1 px light speckles, reads as printed ink
    };

    // Draws the grain covering `area` (in the Graphics' current coordinate space), generated at the
    // context's physical pixel scale so it stays crisp at any editor size.
    static void draw (juce::Graphics&, Kind, juce::Rectangle<float> area, float opacity = 1.0f);

    // Returns the cached image for a physical pixel size (generated on first request).
    static juce::Image get (Kind, int physicalWidth, int physicalHeight, float pixelScale);

private:
    static juce::Image generate (Kind, int w, int h, float pixelScale);
};
} // namespace oddly
