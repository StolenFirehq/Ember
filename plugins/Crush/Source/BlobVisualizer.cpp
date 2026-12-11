#include "BlobVisualizer.h"
#include "OddlyLookAndFeel.h"
#include "Grain.h"

// Keep in sync with DESIGN.md (both implementations use the same 19 points; a few values sit
// just outside 0..1 on purpose, fitted to reference.png).
const std::array<juce::Point<float>, BlobVisualizer::numControlPoints> BlobVisualizer::controlPoints {{
    { 0.012f, 0.035f }, { 0.175f, 0.015f }, { 0.295f, 0.224f }, { 0.426f, 0.134f }, { 0.554f, 0.007f },
    { 0.757f, 0.022f }, { 0.919f, 0.138f }, { 1.002f, 0.298f }, { 1.002f, 0.550f }, { 0.914f, 0.626f },
    { 0.701f, 0.655f }, { 0.503f, 0.747f }, { 0.308f, 0.920f }, { 0.189f, 0.882f }, { 0.243f, 0.673f },
    { 0.269f, 0.511f }, { 0.203f, 0.420f }, { -0.008f, 0.464f }, { -0.054f, 0.230f },
}};

namespace
{
    float load (const std::atomic<float>* a, float fallback)
    {
        return a != nullptr ? a->load (std::memory_order_relaxed) : fallback;
    }

    float approach (float current, float target, float dt, float tau)
    {
        return target + (current - target) * std::exp (-dt / tau);
    }
}

BlobVisualizer::BlobVisualizer (Sources s) : src (s)
{
    setTitle ("crush visualizer");
    setDescription ("Ink blob that moves with the output level");
    setInterceptsMouseClicks (false, false);
    setOpaque (false);

    // Room for every outline vertex (+ close) so clear()/lineTo() never reallocates.
    path.preallocateSpace (numOutlinePoints * 3 + 8);

    shownDrive = load (src.drive, 0.35f);
    shownTone = load (src.tone, 0.5f);
    activity = load (src.bypass, 0.0f) > 0.5f ? 0.0f : 1.0f;

    lastTickMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

BlobVisualizer::~BlobVisualizer()
{
    stopTimer();
}

void BlobVisualizer::setAnimationsEnabled (bool on)
{
    animationsOn = on;
    dirty = true;
    repaint();
}

void BlobVisualizer::resized()
{
    const auto region = getLocalBounds().toFloat().reduced (margin);
    centroid = {};
    for (size_t i = 0; i < restPoints.size(); ++i)
    {
        restPoints[i] = { region.getX() + controlPoints[i].x * region.getWidth(),
                          region.getY() + controlPoints[i].y * region.getHeight() };
        centroid += restPoints[i];
    }
    centroid /= (float) numControlPoints;
    dirty = true;
    buildOutline();
}

void BlobVisualizer::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto dt = juce::jlimit (0.0, 0.1, (now - lastTickMs) * 0.001);
    lastTickMs = now;
    advance (dt);
}

void BlobVisualizer::advance (double dtSeconds)
{
    const auto dt = (float) dtSeconds;
    const bool bypassed = load (src.bypass, 0.0f) > 0.5f;
    const bool reacting = animationsOn && ! bypassed;

    // level = smoothed RMS x3, clamped. Bypassed / animations off: ease to rest.
    const auto targetLevel = reacting ? juce::jlimit (0.0f, 1.0f, load (src.level, 0.0f) * 3.0f) : 0.0f;
    const auto targetActivity = reacting ? 1.0f : 0.0f;

    const auto prev = std::array<float, 4> { shownLevel, shownDrive, shownTone, activity };
    shownLevel = approach (shownLevel, targetLevel, dt, 0.08f);
    shownDrive = approach (shownDrive, load (src.drive, 0.35f), dt, 0.08f);
    shownTone = approach (shownTone, load (src.tone, 0.5f), dt, 0.08f);
    activity = approach (activity, targetActivity, dt, 0.25f);
    if (activity < 1.0e-4f) activity = 0.0f;

    if (activity > 0.0f)
        t += dtSeconds;

    const auto changed = activity > 0.0f
                      || std::abs (prev[0] - shownLevel) > 1.0e-5f || std::abs (prev[1] - shownDrive) > 1.0e-5f
                      || std::abs (prev[2] - shownTone) > 1.0e-5f || std::abs (prev[3] - activity) > 1.0e-5f;

    if (changed || dirty)
    {
        buildOutline();
        repaint();
    }
}

void BlobVisualizer::buildOutline()
{
    dirty = false;
    const auto level = shownLevel;
    const auto energy = 0.25f * shownDrive + 0.75f * level;
    const auto tf = (float) t;
    const auto breath = 0.008f * std::sin (juce::MathConstants<float>::twoPi * 0.35f * tf);

    for (int i = 0; i < numControlPoints; ++i)
    {
        const auto fi = (float) i;
        const auto mod = 0.025f * level
                       + energy * 0.045f * std::sin (tf * (0.55f + 0.11f * fi) + 1.7f * fi)
                       + level * 0.03f * std::sin (tf * 2.3f + 2.9f * fi)
                       + breath;
        const auto k = 1.0f + activity * mod;
        animPoints[(size_t) i] = centroid + (restPoints[(size_t) i] - centroid) * k;
    }

    // Closed uniform Catmull-Rom (tension 0.5), subdivided.
    const auto q = shownDrive > 0.5f ? 1.0f + 2.0f * (shownDrive - 0.5f) * 2.0f : 0.0f;
    int n = 0;
    for (int i = 0; i < numControlPoints; ++i)
    {
        const auto& p0 = animPoints[(size_t) ((i + numControlPoints - 1) % numControlPoints)];
        const auto& p1 = animPoints[(size_t) i];
        const auto& p2 = animPoints[(size_t) ((i + 1) % numControlPoints)];
        const auto& p3 = animPoints[(size_t) ((i + 2) % numControlPoints)];

        for (int s = 0; s < subdivisions; ++s)
        {
            const auto u = (float) s / (float) subdivisions;
            const auto u2 = u * u, u3 = u2 * u;
            auto p = ((p1 * 2.0f)
                             + (p2 - p0) * u
                             + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * u2
                             + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * u3) * 0.5f;

            // Crush look: snap to a q px grid when drive > 0.5.
            if (q > 0.0f)
                p = { std::round (p.x / q) * q, std::round (p.y / q) * q };

            outline[(size_t) n++] = p;
        }
    }

    path.clear(); // keeps the preallocated storage
    path.startNewSubPath (outline[0]);
    for (int i = 1; i < numOutlinePoints; ++i)
        path.lineTo (outline[(size_t) i]);
    path.closeSubPath();
}

void BlobVisualizer::paint (juce::Graphics& g)
{
    g.setColour (oddly::colours::ink);
    g.fillPath (path);

    // Printed-ink grain, clipped to the blob by filling the same path with an image brush.
    const auto scale = juce::jlimit (0.5f, 8.0f, std::round (g.getInternalContext().getPhysicalPixelScaleFactor() * 20.0f) / 20.0f);
    const auto area = getLocalBounds().toFloat();
    const auto grain = oddly::Grain::get (oddly::Grain::Kind::blob,
                                          juce::jmax (1, (int) std::ceil (area.getWidth() * scale)),
                                          juce::jmax (1, (int) std::ceil (area.getHeight() * scale)), scale);

    // Tone shifts the speckle contrast slightly: dark = softer.
    juce::FillType fill (grain, juce::AffineTransform::scale (1.0f / scale));
    fill.setOpacity (0.7f + 0.3f * shownTone);
    g.setFillType (fill);
    g.fillPath (path);
}
