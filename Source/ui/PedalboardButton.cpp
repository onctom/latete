#include "PedalboardButton.h"
#include "Theme.h"

#include <cmath>

namespace latete::ui
{
namespace
{
void drawPedalIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    const auto pedal = area.withSizeKeepingCentre (15.0f, 21.0f);

    juce::Path body;
    body.addRoundedRectangle (pedal, 3.0f);
    g.setColour (colour);
    g.strokePath (body, juce::PathStrokeType (1.5f));

    // Two small knobs, a status dot and a footswitch.
    g.fillEllipse (pedal.getX() + 3.2f, pedal.getY() + 4.0f, 3.4f, 3.4f);
    g.fillEllipse (pedal.getRight() - 6.6f, pedal.getY() + 4.0f, 3.4f, 3.4f);
    g.fillEllipse (pedal.getCentreX() - 1.2f, pedal.getY() + 10.0f, 2.4f, 2.4f);
    g.fillEllipse (pedal.getCentreX() - 2.1f, pedal.getBottom() - 7.4f, 4.2f, 4.2f);
}
} // namespace

//==============================================================================
PedalboardButton::PedalboardButton()
    : juce::Button ("Pedalboard")
{
    setTooltip ("Show or hide the pre-amp pedalboard");
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PedalboardButton::setOpen (bool shouldBeOpen)
{
    if (open == shouldBeOpen)
        return;

    open = shouldBeOpen;
    repaint();
}

void PedalboardButton::paintButton (juce::Graphics& g,
                                    bool shouldDrawButtonAsHighlighted,
                                    bool shouldDrawButtonAsDown)
{
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    const auto radius = bounds.getHeight() * 0.5f - 3.0f;
    juce::Path body;
    body.addRoundedRectangle (bounds, radius);

    const auto hot = shouldDrawButtonAsHighlighted && isEnabled();
    const auto pressed = shouldDrawButtonAsDown && isEnabled();

    // Soft seated shadow on the studio floor.
    {
        juce::Path shadow = body;
        shadow.applyTransform (juce::AffineTransform::translation (0.0f, 2.5f));
        juce::DropShadow (juce::Colours::black.withAlpha (0.72f), 10, { 0, 4 })
            .drawForPath (g, shadow);
    }

    // Dark glass body.
    {
        auto fill = bounds.translated (0.0f, pressed ? 1.0f : 0.0f);
        juce::ColourGradient glass (juce::Colour (hot ? 0xff35383c : 0xff282b2e),
                                    fill.getX(), fill.getY(),
                                    juce::Colour (hot ? 0xff181a1c : 0xff101214),
                                    fill.getX(), fill.getBottom(), false);
        glass.addColour (0.45f, juce::Colour (hot ? 0xff23262a : 0xff1a1d20));
        g.setGradientFill (glass);
        g.fillPath (body);

        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (body);
        juce::ColourGradient sheen (juce::Colour (hot ? 0x30ffffff : 0x20ffffff),
                                    fill.getX(), fill.getY(),
                                    juce::Colour (0x00ffffff),
                                    fill.getX(), fill.getY() + fill.getHeight() * 0.62f, false);
        g.setGradientFill (sheen);
        g.fillRect (fill.reduced (1.0f, 0.0f));
    }

    const auto edge = open ? colour::accentAmber.withAlpha (hot ? 0.92f : 0.62f)
                           : juce::Colour (0xff7b7e80).withAlpha (hot ? 0.70f : 0.42f);
    g.setColour (edge);
    g.strokePath (body, juce::PathStrokeType (hot ? 1.65f : 1.25f));

    const auto content = bounds.reduced (18.0f, 0.0f);

    // Icon disc.
    const auto discSize = juce::jmin (40.0f, content.getHeight() - 18.0f);
    const auto disc = juce::Rectangle<float> (discSize, discSize)
                          .withCentre ({ content.getX() + discSize * 0.5f, bounds.getCentreY() });
    {
        juce::ColourGradient discFill (juce::Colour (hot ? 0xff3c3f43 : 0xff303337),
                                       disc.getX(), disc.getY(),
                                       juce::Colour (0xff17191b),
                                       disc.getRight(), disc.getBottom(), false);
        g.setGradientFill (discFill);
        g.fillEllipse (disc);
        g.setColour (juce::Colour (0x66ffffff));
        g.drawEllipse (disc.reduced (0.5f), 1.0f);

        drawPedalIcon (g, disc, open ? colour::accentAmber : juce::Colour (0xffd8d5cc));
    }

    // Text column.
    const auto textLeft = disc.getRight() + 13.0f;
    const auto textRight = content.getRight() - 8.0f;
    const auto textWidth = juce::jmax (10.0f, textRight - textLeft);

    const auto titleArea = juce::Rectangle<float> (textLeft, bounds.getY() + 8.5f,
                                                   textWidth, 16.0f);
    g.setColour (open ? colour::accentAmber.withAlpha (0.95f)
                      : juce::Colour (0xffb9b6ad));
    g.setFont (labelFont (12.0f, true, 0.14f));
    g.drawText ("PEDALBOARD", titleArea, juce::Justification::centredLeft, false);

    const auto value = open ? juce::String ("Close") : juce::String ("Open");
    const auto valueArea = juce::Rectangle<float> (textLeft, bounds.getY() + 25.0f,
                                                   textWidth, 24.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.setFont (labelFont (20.0f, true, 0.035f));
    g.drawFittedText (value, valueArea.translated (0.0f, 1.0f).toNearestInt(),
                      juce::Justification::centredLeft, 1, 0.78f);
    g.setColour (open ? colour::labelWhite : juce::Colour (0xffc9c5bc));
    g.drawFittedText (value, valueArea.toNearestInt(),
                      juce::Justification::centredLeft, 1, 0.78f);

    // Tiny amber LED in the right rim.
    const auto led = juce::Point<float> (bounds.getRight() - 16.0f, bounds.getCentreY());

    if (open)
    {
        juce::ColourGradient glow (juce::Colour (0x88ffb347),
                                   led.x, led.y,
                                   juce::Colour (0x00ffb347),
                                   led.x + 11.0f, led.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (led));
    }

    g.setColour (open ? colour::accentAmber : juce::Colour (0xff4a4c4e));
    g.fillEllipse (juce::Rectangle<float> (6.4f, 6.4f).withCentre (led));
    g.setColour (open ? juce::Colour (0xccfff2cf) : juce::Colour (0x66ffffff));
    g.fillEllipse (juce::Rectangle<float> (2.3f, 2.3f)
                       .withCentre (led.translated (-1.3f, -1.3f)));
}
} // namespace latete::ui
