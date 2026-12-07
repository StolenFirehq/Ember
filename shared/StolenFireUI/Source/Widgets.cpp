#include "Widgets.h"

namespace stolenfire
{
//==============================================================================
Mark Mark::logo()
{
    Mark m;
    m.outline.addQuadrilateral (2.0f, 21.0f, 22.0f, 21.0f, 15.07f, 9.0f, 8.93f, 9.0f);
    m.fragment.addTriangle (13.5f, 2.18f, 10.43f, 7.5f, 16.57f, 7.5f);
    m.gradientFrom = { 10.43f, 7.5f };
    m.gradientTo   = { 16.57f, 2.18f };
    return m;
}

Mark Mark::emberGlyph()
{
    Mark m;
    m.outline.addEllipse (3.0f, 3.0f, 18.0f, 18.0f);
    m.fragment.addTriangle (13.0f, 7.46f, 9.93f, 12.77f, 16.07f, 12.77f);
    m.gradientFrom = { 9.93f, 12.77f };
    m.gradientTo   = { 16.07f, 7.46f };
    return m;
}

void Mark::draw (juce::Graphics& g, const juce::Component& c, juce::Rectangle<float> box) const
{
    const auto s = box.getWidth() / 24.0f;
    const auto t = juce::AffineTransform::scale (s).translated (box.getPosition());
    g.setColour (colours::text);
    g.strokePath (outline, juce::PathStrokeType (1.75f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
    g.setGradientFill (accentGradient (c, gradientFrom.transformedBy (t), gradientTo.transformedBy (t)));
    g.fillPath (fragment, t);
}

//==============================================================================
float Fade::get (float target, bool& moving)
{
    constexpr double durationMs = 150.0;
    const auto now = juce::Time::getMillisecondCounterHiRes();
    auto eased = [&] { const auto p = (float) juce::jlimit (0.0, 1.0, (now - start) / durationMs);
                       return from + (to - from) * (1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p)); };
    if (first)
    {
        from = to = target;
        first = false;
    }
    else if (! juce::exactlyEqual (target, to))
    {
        from = eased();
        to = target;
        start = now;
    }
    moving = now - start < durationMs;
    return eased();
}

float AnimatedButton::on()
{
    bool moving = false;
    const auto v = fade.get (getToggleState() ? 1.0f : 0.0f, moving);
    if (moving && ! isTimerRunning())
        startTimerHz (60);
    return v;
}

void AnimatedButton::timerCallback()
{
    bool moving = false;
    fade.get (getToggleState() ? 1.0f : 0.0f, moving);
    if (! moving)
        stopTimer();
    repaint();
}

//==============================================================================
ShapeButton::ShapeButton (const juce::String& name, Shape s) : AnimatedButton (name), shape (s)
{
    setTitle (name);
}

void ShapeButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto a = on();
    const auto icon = getLocalBounds().toFloat().removeFromTop (32.0f).withSizeKeepingCentre (24.0f, 24.0f);

    juce::Path p;
    switch (shape)
    {
        case Shape::circle:        p.addEllipse (icon.reduced (1.0f)); break;
        case Shape::roundedSquare: p.addRoundedRectangle (icon.reduced (2.0f), 4.0f); break;
        case Shape::triangle:      p.addTriangle (icon.getCentreX(), icon.getY() + 1.0f, icon.getRight(), icon.getBottom() - 2.0f,
                                                  icon.getX(), icon.getBottom() - 2.0f); break;
    }

    if (a < 1.0f)
    {
        g.setColour ((over ? colours::text : colours::textDim).withMultipliedAlpha (1.0f - a));
        g.strokePath (p, juce::PathStrokeType (thinStroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (a > 0.0f)
    {
        g.setGradientFill (accentGradient (*this, icon.getBottomLeft(), icon.getTopRight()));
        g.setOpacity (a);
        g.fillPath (p);
    }

    g.setColour (over ? colours::text : colours::textDim.interpolatedWith (colours::text, a));
    g.setFont (fonts::caption());
    g.drawText (getName().toUpperCase(), getLocalBounds().removeFromBottom (16), juce::Justification::centred, false);
}

//==============================================================================
Pill::Pill (const juce::String& name, bool outline) : AnimatedButton (name), outlineWhenOff (outline)
{
    setTitle (name);
}

void Pill::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto a = on();
    const auto r = getLocalBounds().toFloat().reduced (0.75f);
    const auto radius = r.getHeight() * 0.5f;

    if (outlineWhenOff && a < 1.0f)
    {
        g.setColour ((over ? colours::line.brighter (0.5f) : colours::line).withMultipliedAlpha (1.0f - a));
        g.drawRoundedRectangle (r, radius, thinStroke);
    }
    if (a > 0.0f)
    {
        g.setColour (colours::line.withMultipliedAlpha (a));
        g.fillRoundedRectangle (r, radius);
    }

    g.setColour (over ? colours::text : colours::textDim.interpolatedWith (colours::text, a));
    g.setFont (fonts::caption());
    g.drawText (getName(), getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
ChoiceGroup::ChoiceGroup (juce::RangedAudioParameter& param, const juce::String& title, const Factory& make)
    : attachment (param, [this] (float v)
                  {
                      const auto i = (size_t) juce::roundToInt (v);
                      if (i < buttons.size())
                          buttons[i]->setToggleState (true, juce::dontSendNotification);
                  })
{
    setTitle (title);
    setFocusContainerType (FocusContainerType::focusContainer);

    const auto items = param.getAllValueStrings();
    for (int i = 0; i < items.size(); ++i)
    {
        auto& b = *buttons.emplace_back (make (i, items[i]));
        b.setTitle (title + ": " + items[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1);
        b.onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void ChoiceGroup::resized()
{
    const auto w = (float) getWidth() / (float) juce::jmax<size_t> (1, buttons.size());
    for (size_t i = 0; i < buttons.size(); ++i)
        buttons[i]->setBounds (juce::roundToInt (w * (float) i), 0, juce::roundToInt (w), getHeight());
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::String& n,
            std::function<juce::String (double)> formatValue, bool large)
    : name (n), attachment (apvts, paramID, slider)
{
    auto* param = apvts.getParameter (paramID);
    slider.getProperties().set ("large", large);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.textFromValueFunction = std::move (formatValue);
    slider.setRepaintsOnMouseActivity (true);
    slider.setTitle (n);
    addAndMakeVisible (slider);
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (colours::textDim);
    g.setFont (fonts::caption());
    g.drawText (name.toUpperCase(), getLocalBounds().removeFromBottom (16), juce::Justification::centred, false);
}

void Knob::resized()
{
    const auto d = slider.getProperties()["large"] ? 96 : 48;
    slider.setBounds (getLocalBounds().removeFromTop (d).withSizeKeepingCentre (d, d));
}

//==============================================================================
PresetBrowser::Arrow::Arrow (bool l) : juce::Button (l ? "Previous preset" : "Next preset"), left (l)
{
    setTitle (getName());
}

void PresetBrowser::Arrow::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const auto d = left ? 2.0f : -2.0f;
    juce::Path p;
    p.startNewSubPath (c.x + d, c.y - 4.0f);
    p.lineTo (c.x - d, c.y);
    p.lineTo (c.x + d, c.y + 4.0f);
    g.setColour (over ? colours::text : colours::textDim);
    g.strokePath (p, juce::PathStrokeType (thinStroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void PresetBrowser::Name::paintButton (juce::Graphics& g, bool over, bool)
{
    g.setColour (over ? colours::text : colours::text.withAlpha (0.88f));
    g.setFont (fonts::label (14.0f));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, true);
}

PresetBrowser::PresetBrowser (juce::AudioProcessor& p) : processor (p)
{
    setTitle ("Preset browser");
    name.setTitle ("Preset");
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (+1); };
    name.onClick = [this] { showMenu(); };
    for (auto* c : { (juce::Component*) &prev, (juce::Component*) &name, (juce::Component*) &next })
        addAndMakeVisible (c);

    refresh();
    startTimerHz (5);
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds();
    prev.setBounds (r.removeFromLeft (r.getHeight()));
    next.setBounds (r.removeFromRight (r.getHeight()));
    name.setBounds (r);
}

void PresetBrowser::step (int delta)
{
    const auto n = processor.getNumPrograms();
    if (n > 0)
    {
        processor.setCurrentProgram ((processor.getCurrentProgram() + delta + n) % n);
        refresh();
    }
}

void PresetBrowser::showMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        menu.addItem (i + 1, processor.getProgramName (i), true, i == processor.getCurrentProgram());

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name).withMinimumWidth (name.getWidth()),
                        [safe = juce::Component::SafePointer (this)] (int result)
                        {
                            if (safe != nullptr && result > 0)
                            {
                                safe->processor.setCurrentProgram (result - 1);
                                safe->refresh();
                            }
                        });
}

void PresetBrowser::timerCallback()
{
    if (processor.getCurrentProgram() != shownProgram)
        refresh();
}

void PresetBrowser::refresh()
{
    shownProgram = processor.getCurrentProgram();
    name.setButtonText (processor.getProgramName (shownProgram));
    name.repaint();
}

//==============================================================================
LineMeter::LineMeter (const juce::String& title)
{
    setTitle (title);
}

void LineMeter::push (float linearPeak)
{
    const auto norm = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (linearPeak, -60.0f) + 60.0f) / 60.0f);
    const auto newLevel = juce::jmax (norm, level - 0.02f);
    auto newPeak = peak;
    if (norm >= peak)        { newPeak = norm; holdFrames = 45; }
    else if (holdFrames > 0) { --holdFrames; }
    else                     { newPeak = juce::jmax (newLevel, peak - 0.01f); }

    if (std::abs (newLevel - level) > 1.0e-4f || ! juce::exactlyEqual (newPeak, peak))
    {
        level = newLevel;
        peak = newPeak;
        repaint();
    }
}

void LineMeter::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
    const auto x = 1.0f + boldStroke * 0.5f;
    const auto yAt = [&r] (float v) { return r.getBottom() - v * r.getHeight(); };

    g.setColour (colours::line);
    g.drawLine (x, r.getY(), x, r.getBottom(), boldStroke);
    if (level > 0.0f)
    {
        g.setColour (colours::textDim);
        g.drawLine (x, yAt (level), x, r.getBottom(), boldStroke);
    }
    if (peak > 0.0f)
    {
        juce::Path tri;
        const auto y = yAt (peak);
        tri.addTriangle (x + 3.0f, y, x + 8.0f, y - 3.0f, x + 8.0f, y + 3.0f);
        g.setColour (colours::text);
        g.fillPath (tri);
    }
}

//==============================================================================
ShapeVisualizer::Toggle::Toggle() : juce::Button ("Animations")
{
    setTitle ("Animations");
    setTooltip ("Animations on/off");
    setClickingTogglesState (true);
    setToggleState (true, juce::dontSendNotification);
}

void ShapeVisualizer::Toggle::paintButton (juce::Graphics& g, bool over, bool)
{
    // A small ring; a dot inside while animations run.
    const auto c = getLocalBounds().toFloat().getCentre();
    g.setColour (over ? colours::text : colours::textDim);
    g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (c), thinStroke);
    if (getToggleState())
        g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (c));
}

ShapeVisualizer::ShapeVisualizer()
{
    path.preallocateSpace (maxPoints * 3 + 8);
    stroked.preallocateSpace (maxPoints * 24);
    toggle.onClick = [this]
    {
        setAnimationsEnabled (toggle.getToggleState());
        if (onAnimationsToggled)
            onAnimationsToggled (areAnimationsEnabled());
    };
    addAndMakeVisible (toggle);
    startTimerHz (60);
}

void ShapeVisualizer::setAnimationsEnabled (bool on)
{
    toggle.setToggleState (on, juce::dontSendNotification);
    numHistory = 0;
    startTimerHz (on ? 60 : 10);
}

void ShapeVisualizer::resized()
{
    toggle.setBounds (getLocalBounds().removeFromBottom (16).removeFromRight (16));
}

void ShapeVisualizer::pushHistory (const Outline& outline)
{
    head = (head + 1) % historyLength;
    ring[(size_t) head] = outline;
    numHistory = juce::jmin (numHistory + 1, historyLength);
}

const ShapeVisualizer::Outline& ShapeVisualizer::history (int age) const
{
    return ring[(size_t) ((head - age + 1 + historyLength) % historyLength)];
}

void ShapeVisualizer::strokeOutline (juce::Graphics& g, const Outline& pts, int n, juce::Colour c, float width, float glow)
{
    path.clear();
    path.startNewSubPath (pts[0]);
    for (int i = 1; i < n; ++i)
        path.lineTo (pts[(size_t) i]);
    path.closeSubPath();

    auto stroke = [&] (float w, float alpha)
    {
        juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (stroked, path);
        g.setColour (c.withMultipliedAlpha (alpha));
        g.fillPath (stroked);
    };

    if (glow > 0.0f)
    {
        stroke (width * 6.0f, 0.05f * glow);
        stroke (width * 3.0f, 0.12f * glow);
    }
    stroke (width, 1.0f);
}
} // namespace stolenfire
