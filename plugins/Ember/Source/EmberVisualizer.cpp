#include "EmberVisualizer.h"

namespace sf = stolenfire;

namespace
{
constexpr float twoPi = juce::MathConstants<float>::twoPi, pi = juce::MathConstants<float>::pi;
constexpr float referenceLevel = 0.125f; // -18 dBFS: the level the ring is "played" at into the shaper
} // namespace

EmberVisualizer::EmberVisualizer (EmberAudioProcessor& p)
    : processor (p),
      heatParam (*p.apvts.getRawParameterValue (ParamIDs::heat)),
      modeParam (*p.apvts.getRawParameterValue (ParamIDs::mode))
{
    setTitle ("Heat shape");
    setDescription ("A circle drawn through the saturator: it squares off with Heat and turns toward a triangle in Blaze");

    // Point 0 at the bottom, going round counter-clockwise (y up).
    for (size_t k = 0; k < numPoints; ++k)
    {
        const auto theta = twoPi * (float) k / (float) numPoints - pi * 0.5f;
        cosT[k] = std::cos (theta);
        sinT[k] = std::sin (theta);
    }
}

void EmberVisualizer::resized()
{
    ShapeVisualizer::resized();
    centre = getLocalBounds().toFloat().getCentre();
    baseRadius = (float) getHeight() * 0.31f;
}

//==============================================================================
void EmberVisualizer::pullSamples()
{
    framePeak = 0;
    for (int n; (n = processor.outputScope.pull (scratch.data(), (int) scratch.size())) > 0;)
        for (int i = 0; i < n; ++i)
        {
            window[(size_t) windowHead] = scratch[(size_t) i];
            windowHead = (windowHead + 1) % windowSize;
            framePeak = juce::jmax (framePeak, std::abs (scratch[(size_t) i]));
        }
}

void EmberVisualizer::advanceFrame()
{
    pullSamples(); // always drain, so the scope never backs up
    const auto targetHeat = juce::jlimit (0.0f, 1.0f, heatParam.load() * 0.01f);
    const auto targetMode = juce::jlimit (0, 2, (int) modeParam.load());

    if (areAnimationsEnabled())
    {
        // One-pole easing (~150 ms to settle at 60 fps): state changes glide, shapes morph.
        heat += (targetHeat - heat) * 0.2f;
        for (size_t m = 0; m < modeWeight.size(); ++m)
            modeWeight[m] += ((int) m == targetMode ? 1.0f - modeWeight[m] : -modeWeight[m]) * 0.2f;
        level = framePeak > level ? level + (framePeak - level) * 0.5f : level * 0.93f;
    }
    else
    {
        heat = targetHeat;
        for (size_t m = 0; m < modeWeight.size(); ++m)
            modeWeight[m] = (int) m == targetMode ? 1.0f : 0.0f;
        level = 0;
        ripple.fill (0.0f);
    }

    computeShape();

    if (areAnimationsEnabled() && ++frame % 6 == 0)
        pushHistory (points);
}

void EmberVisualizer::computeShape()
{
    const auto lvl = juce::jmin (1.0f, level);

    // Each mode's shape has a mean radius of 1; mode changes cross-fade between them.
    const auto amp = referenceLevel * (0.6f + 0.8f * lvl);
    float tri = 0; // how far the result leans toward the triangle
    shape.fill ({});
    for (size_t m = 0; m < modeWeight.size(); ++m)
    {
        const auto w = modeWeight[m];
        if (w < 1.0e-3f)
            continue;

        // A quadrature sine pair (cos, sin) through the real shaper, plotted X/Y: clean = circle,
        // saturated = square. Offsets from Glow's asymmetry are removed, like the DSP's DC blocker does.
        const auto mode = (EmberSaturator::Mode) m;
        const auto norm = 2.0f / (EmberSaturator::transfer (amp, heat, mode) - EmberSaturator::transfer (-amp, heat, mode));
        juce::Point<float> mean;
        float flatness = 0; // mean |shaped cos|: 2/pi for a clean sine, 1 for a square wave
        for (size_t k = 0; k < numPoints; ++k)
        {
            modeShape[k] = { EmberSaturator::transfer (amp * cosT[k], heat, mode) * norm,
                             EmberSaturator::transfer (amp * sinT[k], heat, mode) * norm };
            mean += modeShape[k] / (float) numPoints;
            flatness += std::abs (modeShape[k].x) / (float) numPoints;
        }
        flatness = juce::jlimit (0.0f, 1.0f, (flatness - 2.0f / pi) / (1.0f - 2.0f / pi));

        if (mode == EmberSaturator::Mode::Blaze)
        {
            // Blaze skips the square: the same flatness bends the circle toward an apex-up triangle.
            // Soft triangle = level set of the q-norm of the three edge-normal projections (q = 2 round,
            // q -> inf sharp), cross-faded in from the plain circle.
            static constexpr juce::Point<float> normals[] { { 0.0f, -1.0f }, { 0.866f, 0.5f }, { -0.866f, 0.5f } };
            const auto q = 2.0f + 14.0f * flatness * flatness, a = juce::jmin (1.0f, 1.6f * flatness);
            float meanR = 0;
            for (size_t k = 0; k < numPoints; ++k)
            {
                const juce::Point<float> u (cosT[k], sinT[k]);
                float sum = 0;
                for (auto n : normals)
                    sum += std::pow (juce::jmax (0.0f, u.getDotProduct (n)), q);
                const auto r = std::pow (sum, -1.0f / q);
                modeShape[k] = u * r;
                meanR += r / (float) numPoints;
            }
            for (size_t k = 0; k < numPoints; ++k)
                shape[k] += (juce::Point<float> (cosT[k], sinT[k]) * (1.0f - a) + modeShape[k] * (a / meanR)) * w;
            tri += a * flatness * w;
            continue;
        }

        float meanR = 0;
        for (auto& p : modeShape) { p -= mean; meanR += p.getDistanceFromOrigin() / (float) numPoints; }
        for (size_t k = 0; k < numPoints; ++k)
            shape[k] += modeShape[k] * (w / juce::jmax (meanR, 1.0e-6f));
    }

    // 4. Live ripple from the latest output window, mirrored left/right so the seam is invisible.
    if (areAnimationsEnabled())
    {
        float windowPeak = 1.0e-3f;
        for (auto s : window) windowPeak = juce::jmax (windowPeak, std::abs (s));
        const auto amount = (0.025f + 0.05f * heat + 0.05f * modeWeight[2] * heat) * juce::jmin (1.0f, lvl * 2.0f) / windowPeak;
        for (size_t k = 0; k < numPoints; ++k)
        {
            const auto pos = std::abs (2.0f * (float) k / (float) numPoints - 1.0f); // 0 at bottom, 1 at top
            const auto idx = (windowHead + (int) (pos * (windowSize - 1))) % windowSize;
            ripple[k] += (window[(size_t) idx] * amount - ripple[k]) * 0.35f;
        }
    }

    // The triangle's apex reaches further than its base: drop it a little so it sits optically centred.
    const auto radius = baseRadius * (0.95f + 0.1f * lvl);
    const auto y0 = centre.y + 0.25f * tri * radius;
    for (size_t k = 0; k < numPoints; ++k)
    {
        const auto s = shape[k] * (radius * (1.0f + ripple[k]));
        points[k] = { centre.x + s.x, y0 - s.y };
    }
}

//==============================================================================
void EmberVisualizer::paint (juce::Graphics& g)
{
    g.setColour (sf::colours::line);
    g.drawEllipse (juce::Rectangle<float> (baseRadius * 2.0f, baseRadius * 2.0f).withCentre (centre), sf::thinStroke);

    // Gold when clean, deep orange when hot.
    const auto colour = findColour (sf::accentEndColourId).interpolatedWith (findColour (sf::accentStartColourId), heat);

    static constexpr float trailAlpha[] = { 0.22f, 0.12f, 0.06f };
    for (int age = historyCount(); age >= 1; --age)
        strokeOutline (g, history (age), numPoints, colour.withAlpha (trailAlpha[age - 1]), sf::thinStroke);

    strokeOutline (g, points, numPoints, colour, sf::boldStroke, 0.6f + 0.6f * heat);
}
