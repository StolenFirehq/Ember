#include "PluginEditor.h"
#include "Grain.h"
#include "RendererFix.h"

namespace oc = oddly::colours;
namespace of = oddly::fonts;

namespace
{
// ---- Layout (design px, DESIGN.md "Layout") -----------------------------------------------------
constexpr float headerCentreY = 34.0f;
constexpr float wordmarkX = 28.0f;
constexpr float iconsRight = 532.0f, iconBox = oddly::HeaderIconButton::boxSize, iconGap = 22.0f;
constexpr int iconHit = 24; // hit area around each 16 px icon box

constexpr juce::Point<float> driveCentre { 104.0f, 152.0f }, toneCentre { 104.0f, 294.0f };
constexpr float driveDiameter = 108.0f, toneDiameter = 50.0f;
constexpr float driveLabelTop = 218.0f, toneLabelTop = 330.0f;

const juce::Rectangle<float> blobRegion { 184.0f, 68.0f, 470.0f - 184.0f, 356.0f - 68.0f };

constexpr float faderX = 508.0f, faderTop = 104.0f, faderBottom = 306.0f, mixLabelTop = 322.0f;

constexpr float footerHairlineY = 372.0f, footerCentreY = 396.0f;
constexpr float statusDotX = 32.0f, statusDotD = 6.0f, versionX = 46.0f;

constexpr float labelPx = 15.0f, readoutPx = 11.0f, readoutGap = 20.0f;
constexpr double readoutHoldMs = 600.0;

juce::Font wordmarkFont (float px) { return of::bold (px).withExtraKerningFactor (-0.02f); }

juce::Rectangle<int> knobBounds (juce::Point<float> c, float d)
{
    const auto s = d + 2.0f * oddly::OddlyLookAndFeel::knobShadowMargin;
    return juce::Rectangle<float> (s, s).withCentre (c).getSmallestIntegerContainer();
}

float approach (float current, float target, float dt, float tau)
{
    return target + (current - target) * std::exp (-dt / tau);
}

juce::String percent (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; }
} // namespace

//==============================================================================
CrushSlider::CrushSlider (Kind k, const juce::String& title)
    : juce::Slider (k == Kind::knob ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearVertical,
                    juce::Slider::NoTextBox),
      kind (k)
{
    setTitle (title);
    setName (title);
    setVelocityBasedMode (false);
    setMouseDragSensitivity ((int) pixelsForFullRange);
    setSliderSnapsToMousePosition (false); // fader track clicks are handled in mouseDown
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setScrollWheelEnabled (true);
    setPopupDisplayEnabled (false, false, nullptr);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

float CrushSlider::faderThumbY()
{
    const auto track = oddly::OddlyLookAndFeel::faderTrack (getLocalBounds().toFloat());
    const auto prop = (float) valueToProportionOfLength (getValue());
    return track.getEndY() - prop * (track.getEndY() - track.getStartY());
}

bool CrushSlider::isOnThumb (juce::Point<float> p)
{
    const auto r = oddly::OddlyLookAndFeel::faderThumbDiameter * 0.5f + 2.0f;
    return std::abs (p.y - faderThumbY()) <= r;
}

bool CrushSlider::hitTest (int x, int y)
{
    if (kind == Kind::fader)
        return true;

    const auto b = getLocalBounds().toFloat();
    const auto r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - oddly::OddlyLookAndFeel::knobShadowMargin + 3.0f;
    return b.getCentre().getDistanceFrom ({ (float) x, (float) y }) <= r;
}

void CrushSlider::mouseDown (const juce::MouseEvent& e)
{
    juce::Slider::mouseDown (e); // starts the host gesture, handles the alt-click reset
    dragging = isEnabled() && ! e.mods.isPopupMenu();
    lastPos = e.position;
    dragProportion = valueToProportionOfLength (getValue());

    if (dragging && kind == Kind::fader && ! isOnThumb (e.position))
    {
        // Click on the track: jump there, then drag relatively from the new spot.
        const auto track = oddly::OddlyLookAndFeel::faderTrack (getLocalBounds().toFloat());
        dragProportion = juce::jlimit (0.0, 1.0, (double) ((track.getEndY() - e.position.y) / (track.getEndY() - track.getStartY())));
        setValue (proportionOfLengthToValue (dragProportion), juce::sendNotificationSync);
    }
    repaint();
}

void CrushSlider::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging)
        return;

    double delta = 0.0, pixels = pixelsForFullRange;
    if (kind == Kind::knob)
    {
        delta = (e.position.x - lastPos.x) + (lastPos.y - e.position.y);
    }
    else
    {
        // Fader: one track length = full range, so the thumb follows the pointer.
        delta = lastPos.y - e.position.y;
        pixels = oddly::OddlyLookAndFeel::faderTrack (getLocalBounds().toFloat()).getLength();
    }
    lastPos = e.position;

    if (e.mods.isShiftDown())
        delta *= fineFactor;

    dragProportion = juce::jlimit (0.0, 1.0, dragProportion + delta / pixels);
    setValue (proportionOfLengthToValue (dragProportion), juce::sendNotificationSync);
}

void CrushSlider::mouseUp (const juce::MouseEvent& e)
{
    dragging = false;
    juce::Slider::mouseUp (e);
    repaint();
}

void CrushSlider::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (! isEnabled() || ! isScrollWheelEnabled())
        return;

    auto d = std::abs (wheel.deltaY) >= std::abs (wheel.deltaX) ? wheel.deltaY : -wheel.deltaX;
    if (wheel.isReversed)
        d = -d;
    if (std::abs (d) < 1.0e-9f)
        return;

    const auto step = 0.01 * (e.mods.isShiftDown() ? fineFactor : 1.0);
    const ScopedDragNotification gesture (*this);
    const auto prop = juce::jlimit (0.0, 1.0, valueToProportionOfLength (getValue()) + (d > 0.0f ? step : -step));
    setValue (proportionOfLengthToValue (prop), juce::sendNotificationSync);
}

//==============================================================================
CrushAudioProcessorEditor::CrushAudioProcessorEditor (CrushAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      driveAttachment (p.apvts, ParamIDs::drive, drive),
      toneAttachment  (p.apvts, ParamIDs::tone,  tone),
      mixAttachment   (p.apvts, ParamIDs::mix,   mix),
      visualizer (BlobVisualizer::Sources { &p.outputLevel,
                                            p.apvts.getRawParameterValue (ParamIDs::drive),
                                            p.apvts.getRawParameterValue (ParamIDs::tone),
                                            p.apvts.getRawParameterValue (ParamIDs::bypass) }),
      bypassAttachment (p.apvts, ParamIDs::bypass, powerButton),
      readouts {{ { &drive, driveCentre.x, driveLabelTop },
                  { &tone,  toneCentre.x,  toneLabelTop },
                  { &mix,   faderX,        mixLabelTop } }}
{
    // Fonts resolve through the *default* LookAndFeel, so make ours the default while an editor
    // is open: default-font text (tooltips, menus, dialogs) then uses the embedded DM Sans.
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get());
    setLookAndFeel (&lnf.get());
    setTitle ("oddly crush");
    setDescription ("lo-fi drive and bitcrusher");

    for (auto [slider, id] : { std::pair { &drive, ParamIDs::drive }, { &tone, ParamIDs::tone }, { &mix, ParamIDs::mix } })
    {
        auto* param = p.apvts.getParameter (id);
        slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        slider->setTooltip (slider->getTitle() + "  (double-click resets, shift = fine)");
    }
    drive.setHelpText ("input gain into a soft clipper; above 50% it also crushes bits and sample rate");
    tone.setHelpText ("dark to bright tilt, centre is flat");
    mix.setHelpText ("dry / wet");

    powerButton.setClickingTogglesState (true);
    powerButton.setTooltip ("bypass");
    powerButton.setDescription ("bypass the effect");
    menuButton.onClick = [this] { showMenu(); };
    windowButton.onClick = [this] { toggleWindowSize(); };
    windowButton.setDescription ("toggle 1x / 1.5x size");

    addAndMakeVisible (content);
    content.setTitle ("crush faceplate");
    content.addAndMakeVisible (foreground);
    foreground.setTitle ("controls");
    for (juce::Component* c : { (juce::Component*) &visualizer, (juce::Component*) &drive, (juce::Component*) &tone,
                                (juce::Component*) &mix, (juce::Component*) &menuButton, (juce::Component*) &windowButton })
        foreground.addAndMakeVisible (c);
    content.addAndMakeVisible (powerButton); // never dimmed

    // Animations on/off persists with the plugin state as a non-parameter property.
    visualizer.setAnimationsEnabled (proc.apvts.state.getProperty ("animations", true));

    content.setSize (designWidth, designHeight);
    layout();

    lastBypassed = ! (p.apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f);
    updateBypassDim();

    setResizable (true, true);
    setResizeLimits (designWidth * 3 / 4, designHeight * 3 / 4, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth, designHeight);

    startTimerHz (60);
}

CrushAudioProcessorEditor::~CrushAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);

    if (lnf.getReferenceCount() == 1 && &juce::LookAndFeel::getDefaultLookAndFeel() == &lnf.get())
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

void CrushAudioProcessorEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / designWidth));
}

void CrushAudioProcessorEditor::parentHierarchyChanged()
{
    // Wine (FL Studio in Bottles): Direct2D paints nothing and crashes, use the software renderer.
    oddly::useSafeRenderer (*this);
}

void CrushAudioProcessorEditor::layout()
{
    foreground.setBounds (0, 0, designWidth, designHeight);

    drive.setBounds (knobBounds (driveCentre, driveDiameter));
    tone.setBounds (knobBounds (toneCentre, toneDiameter));

    const auto m = oddly::OddlyLookAndFeel::faderEndMargin;
    mix.setBounds (juce::Rectangle<float> (faderX - 16.0f, faderTop - m, 32.0f, faderBottom - faderTop + 2.0f * m).getSmallestIntegerContainer());

    visualizer.setBounds (blobRegion.expanded (BlobVisualizer::margin).getSmallestIntegerContainer());

    // Icons right-to-left: window, menu, power. 16 px boxes, 22 px between boxes.
    auto iconCentre = [] (int indexFromRight)
    {
        return juce::Point<float> (iconsRight - iconBox * 0.5f - (float) indexFromRight * (iconBox + iconGap), headerCentreY);
    };
    auto hit = [] (juce::Point<float> c) { return juce::Rectangle<float> ((float) iconHit, (float) iconHit).withCentre (c).getSmallestIntegerContainer(); };
    windowButton.setBounds (hit (iconCentre (0)));
    menuButton.setBounds (hit (iconCentre (1)));
    powerButton.setBounds (hit (iconCentre (2)));
}

juce::Rectangle<int> CrushAudioProcessorEditor::Readout::area() const
{
    return juce::Rectangle<float> (64.0f, 18.0f).withCentre ({ xCentre, labelTop + readoutGap + 9.0f }).getSmallestIntegerContainer();
}

void CrushAudioProcessorEditor::updateBypassDim()
{
    const bool bypassed = proc.apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f;
    if (bypassed == lastBypassed)
        return;

    lastBypassed = bypassed;
    foreground.setAlpha (bypassed ? 0.45f : 1.0f);
    powerButton.setDescription (bypassed ? "bypassed: click to enable" : "active: click to bypass");
    powerButton.repaint();
}

void CrushAudioProcessorEditor::timerCallback()
{
    constexpr float dt = 1.0f / 60.0f;
    const auto now = juce::Time::getMillisecondCounterHiRes();
    animTime += dt;

    updateBypassDim();
    oddly::pumpRepaints (*this);

    for (auto& r : readouts)
    {
        const bool active = r.slider->isEnabled() && (r.slider->isMouseOverOrDragging() || r.slider->isMouseButtonDown());
        if (active)
            r.lastActiveMs = now;

        const auto target = (active || now - r.lastActiveMs < readoutHoldMs) ? 1.0f : 0.0f;
        const auto next = approach (r.alpha, target, dt, target > r.alpha ? 0.06f : 0.12f);
        const auto settled = std::abs (next - target) < 0.004f ? target : next;
        if (std::abs (settled - r.alpha) > 0.0f || r.alpha > 0.0f)
            foreground.repaint (r.area());
        r.alpha = settled;
    }

    // Status dot: solid when idle, follows the signal (0.6 .. 1) when there is some.
    const auto level = juce::jlimit (0.0f, 1.0f, proc.outputLevel.load (std::memory_order_relaxed) * 3.0f);
    const auto presence = juce::jlimit (0.0f, 1.0f, level / 0.05f);
    const auto pulse = 0.6f + 0.4f * level * (0.75f + 0.25f * std::sin ((float) animTime * juce::MathConstants<float>::twoPi * 1.2f));
    const auto dotTarget = lastBypassed ? 1.0f : juce::jmap (presence, 1.0f, pulse);
    const auto dot = approach (statusDotAlpha, dotTarget, dt, 0.08f);
    if (std::abs (dot - statusDotAlpha) > 0.002f)
    {
        statusDotAlpha = dot;
        foreground.repaint (juce::Rectangle<float> (statusDotD + 4.0f, statusDotD + 4.0f)
                                .withCentre ({ statusDotX, footerCentreY }).getSmallestIntegerContainer());
    }
}

//==============================================================================
void CrushAudioProcessorEditor::Content::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // The host window is the faceplate; corners outside the radius are dark.
    g.fillAll (oc::outside);

    juce::Path face;
    face.addRoundedRectangle (b, 16.0f);
    g.setGradientFill (juce::ColourGradient (oc::surfaceTop, 0.0f, 0.0f, oc::surfaceBottom, 0.0f, b.getHeight(), false));
    g.fillPath (face);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (face);
        oddly::Grain::draw (g, oddly::Grain::Kind::surface, b);

        // Inner top highlight (1 px, white 55 %).
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillRect (juce::Rectangle<float> (12.0f, 1.0f, b.getWidth() - 24.0f, 1.0f));
    }

    g.setColour (oc::frameBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 15.5f, 1.0f);
}

void CrushAudioProcessorEditor::paintForeground (juce::Graphics& g)
{
    // ---- Header: "oddly — crush", baseline-aligned ----
    {
        const auto wm = wordmarkFont (24.0f);
        g.setColour (oc::ink);
        const auto w = of::drawCentredLeft (g, wm, "oddly", wordmarkX, headerCentreY);
        const auto baseline = headerCentreY + (wm.getAscent() - wm.getDescent()) * 0.5f;
        g.setFont (of::medium (18.0f));
        g.drawSingleLineText (juce::String::fromUTF8 ("\xe2\x80\x94 crush"),
                              juce::roundToInt (wordmarkX + w + 10.0f), juce::roundToInt (baseline));
    }

    // ---- Labels + fading value readouts ----
    g.setColour (oc::ink);
    of::drawTopCentred (g, of::medium (labelPx), "drive", driveCentre.x, driveLabelTop);
    of::drawTopCentred (g, of::medium (labelPx), "tone", toneCentre.x, toneLabelTop);
    of::drawTopCentred (g, of::medium (labelPx), "mix", faderX, mixLabelTop);

    for (const auto& r : readouts)
        if (r.alpha > 0.0f)
        {
            g.setColour (oc::inkSoft.withAlpha (r.alpha));
            of::drawTopCentred (g, of::mono (readoutPx), percent (r.slider->valueToProportionOfLength (r.slider->getValue())),
                                r.xCentre, r.labelTop + readoutGap);
        }

    // ---- Footer ----
    g.setColour (oc::hairline);
    g.fillRect (juce::Rectangle<float> (0.0f, footerHairlineY, (float) designWidth, 1.0f));

    g.setColour (oc::ink.withAlpha (statusDotAlpha));
    g.fillEllipse (juce::Rectangle<float> (statusDotD, statusDotD).withCentre ({ statusDotX, footerCentreY }));

    g.setColour (oc::inkSoft);
    of::drawCentredLeft (g, of::mono (11.0f), juce::String ("crush v") + CrushAudioProcessor::versionString, versionX, footerCentreY);

    const auto fm = wordmarkFont (20.0f);
    g.setColour (oc::ink);
    of::drawCentredLeft (g, fm, "oddly", iconsRight - of::width (fm, "oddly"), footerCentreY);
}

//==============================================================================
void CrushAudioProcessorEditor::showMenu()
{
    enum { resetId = 1, animationsId, aboutId };

    juce::PopupMenu menu;
    menu.setLookAndFeel (&lnf.get());
    menu.addItem (resetId, "reset all");
    menu.addItem (animationsId, "animations", true, visualizer.areAnimationsEnabled());
    menu.addSeparator();
    menu.addItem (aboutId, "about crush");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuButton),
        [safe = juce::Component::SafePointer<CrushAudioProcessorEditor> (this)] (int result)
        {
            if (safe == nullptr)
                return;

            switch (result)
            {
                case resetId: safe->resetAll(); break;
                case animationsId:
                {
                    const auto on = ! safe->visualizer.areAnimationsEnabled();
                    safe->visualizer.setAnimationsEnabled (on);
                    safe->proc.apvts.state.setProperty ("animations", on, nullptr);
                    break;
                }
                case aboutId:
                    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                                      .withIconType (juce::MessageBoxIconType::NoIcon)
                                                      .withTitle ("crush")
                                                      .withMessage (juce::String ("crush v") + CrushAudioProcessor::versionString
                                                                    + "\nlo-fi drive / bitcrusher by oddly")
                                                      .withButton ("ok")
                                                      .withAssociatedComponent (safe.getComponent()),
                                                  nullptr);
                    break;
                default: break;
            }
        });
}

void CrushAudioProcessorEditor::resetAll()
{
    for (auto* param : proc.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
}

void CrushAudioProcessorEditor::toggleWindowSize()
{
    if ((float) getWidth() >= designWidth * 1.25f)
        setSize (designWidth, designHeight);
    else
        setSize (designWidth * 3 / 2, designHeight * 3 / 2);
}
