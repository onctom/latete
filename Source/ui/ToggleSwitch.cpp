#include "ToggleSwitch.h"
#include "Theme.h"

#include <cmath>

namespace latete::ui
{
namespace
{
juce::Path makeHexagon (juce::Point<float> centre, float radius) noexcept
{
    juce::Path hexagon;

    for (int i = 0; i < 6; ++i)
    {
        const auto angle = juce::MathConstants<float>::pi / 3.0f * static_cast<float> (i);
        const auto point = juce::Point<float> (centre.x + std::cos (angle) * radius,
                                               centre.y + std::sin (angle) * radius);

        if (i == 0)
            hexagon.startNewSubPath (point);
        else
            hexagon.lineTo (point);
    }

    hexagon.closeSubPath();
    return hexagon;
}
} // namespace

//==============================================================================
ToggleSwitch::ToggleSwitch (const juce::String& nameToShow,
                            bool pointsUpWhenOn,
                            std::function<juce::String (bool)> stateText)
    : displayName (nameToShow),
      upWhenOn (pointsUpWhenOn),
      formatState (std::move (stateText))
{
    setButtonText ({});
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::String ToggleSwitch::getTooltip()
{
    const auto on = getToggleState();
    const auto state = formatState != nullptr ? formatState (on) : juce::String (on ? "On" : "Off");
    return displayName + ": " + state;
}

void ToggleSwitch::mouseEnter (const juce::MouseEvent& event)
{
    juce::ToggleButton::mouseEnter (event);
    repaint();
}

void ToggleSwitch::mouseExit (const juce::MouseEvent& event)
{
    juce::ToggleButton::mouseExit (event);
    repaint();
}

void ToggleSwitch::paint (juce::Graphics& g)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    const auto nutCentre = centre.translated (0.0f, -3.0f);
    const auto hot = isMouseOverOrDragging();

    const auto toggleState = getToggleState();
    const auto batonUp = upWhenOn ? toggleState : ! toggleState;
    const auto direction = batonUp ? -1.0f : 1.0f;

    // Ambient hover halo.
    if (hot)
    {
        juce::ColourGradient halo (juce::Colour (0x30ffc86a),
                                   nutCentre.x, nutCentre.y,
                                   juce::Colour (0x00ffc86a),
                                   nutCentre.x + 29.0f, nutCentre.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (juce::Rectangle<float> (58.0f, 58.0f).withCentre (nutCentre));
    }

    // --- Hex nut shadow ---------------------------------------------------
    {
        auto shadow = makeHexagon (nutCentre.translated (0.0f, 1.0f), 18.8f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.82f), 7, { 0, 3 }).drawForPath (g, shadow);
    }

    // --- Hexagonal mounting nut ------------------------------------------
    {
        const auto outerHex = makeHexagon (nutCentre, 18.4f);
        g.setColour (juce::Colour (0xff171512));
        g.fillPath (outerHex);

        const auto nutHex = makeHexagon (nutCentre, 17.5f);
        juce::ColourGradient metal (juce::Colour (0xffe6e1d8),
                                    nutCentre.x - 11.0f, nutCentre.y - 12.0f,
                                    juce::Colour (0xff55514a),
                                    nutCentre.x + 12.0f, nutCentre.y + 12.0f, false);
        metal.addColour (0.28, juce::Colour (0xffc5c0b6));
        metal.addColour (0.58, juce::Colour (0xff979188));
        metal.addColour (0.82, juce::Colour (0xff6b665e));
        g.setGradientFill (metal);
        g.fillPath (nutHex);

        // Fine horizontal brushing on the nut flats.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (nutHex);
            for (int i = -8; i <= 8; ++i)
            {
                const auto y = nutCentre.y + static_cast<float> (i) * 1.25f;
                g.setColour ((i % 2 == 0) ? juce::Colour (0x13ffffff) : juce::Colour (0x16000000));
                g.drawLine (nutCentre.x - 19.0f, y, nutCentre.x + 19.0f, y, 0.7f);
            }
        }

        g.setColour (juce::Colour (0xaa0b0a08));
        g.strokePath (nutHex, juce::PathStrokeType (1.0f));

        // Chamfered inner step.
        const auto stepHex = makeHexagon (nutCentre, 14.2f);
        juce::ColourGradient step (juce::Colour (0xffb9b3a9),
                                   nutCentre.x - 9.0f, nutCentre.y - 10.0f,
                                   juce::Colour (0xff4e4a44),
                                   nutCentre.x + 9.0f, nutCentre.y + 10.0f, false);
        g.setGradientFill (step);
        g.fillPath (stepHex);
        g.setColour (juce::Colour (0x66120f0c));
        g.strokePath (stepHex, juce::PathStrokeType (0.8f));

        // Raised circular boss.
        const auto bossRect = juce::Rectangle<float> (25.2f, 25.2f).withCentre (nutCentre);
        juce::ColourGradient boss (juce::Colour (0xfff0ebe2),
                                   nutCentre.x - 6.5f, nutCentre.y - 7.5f,
                                   juce::Colour (0xff5d5851),
                                   nutCentre.x + 8.0f, nutCentre.y + 8.5f, false);
        boss.addColour (0.36, juce::Colour (0xffc7c1b7));
        boss.addColour (0.72, juce::Colour (0xff8b857c));
        g.setGradientFill (boss);
        g.fillEllipse (bossRect);
        g.setColour (juce::Colour (0xbb0b0a08));
        g.drawEllipse (bossRect, 1.0f);

        // Recessed collar and dark socket.
        const auto collarRect = juce::Rectangle<float> (19.4f, 19.4f).withCentre (nutCentre);
        juce::ColourGradient collar (juce::Colour (0xff57524b),
                                     nutCentre.x - 5.0f, nutCentre.y - 6.0f,
                                     juce::Colour (0xffd5cfc5),
                                     nutCentre.x + 5.5f, nutCentre.y + 6.0f, false);
        collar.addColour (0.46, juce::Colour (0xff8e887f));
        g.setGradientFill (collar);
        g.fillEllipse (collarRect);
        g.setColour (juce::Colour (0xe60b0a08));
        g.drawEllipse (collarRect, 1.1f);

        g.setColour (juce::Colour (0xff13110f));
        g.fillEllipse (juce::Rectangle<float> (12.4f, 12.4f).withCentre (nutCentre));

        // Chrome glint along the upper-left rim of the boss.
        auto glint = juce::Path();
        glint.addCentredArc (nutCentre.x, nutCentre.y, 11.9f, 11.9f, 0.0f,
                             juce::MathConstants<float>::pi * 1.08f,
                             juce::MathConstants<float>::pi * 1.58f, true);
        g.setColour (juce::Colour (0xccfff9ec));
        g.strokePath (glint, juce::PathStrokeType (1.05f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // --- Toggle baton -----------------------------------------------------
    {
        const auto pivot = nutCentre;
        const auto tipY = pivot.y + direction * 15.5f;
        const auto topY = juce::jmin (pivot.y, tipY) - 5.0f;
        const auto bottomY = juce::jmax (pivot.y, tipY) + 5.0f;
        const juce::Rectangle<float> batonRect (pivot.x - 5.0f, topY, 10.0f, bottomY - topY);

        juce::Path baton;
        baton.addRoundedRectangle (batonRect, 5.0f);

        juce::DropShadow (juce::Colours::black.withAlpha (0.70f), 5, { 1, 3 }).drawForPath (g, baton);

        juce::ColourGradient cylinder (juce::Colour (0xff3a3631),
                                       batonRect.getX(), batonRect.getY(),
                                       juce::Colour (0xff34302c),
                                       batonRect.getRight(), batonRect.getY(), false);
        cylinder.addColour (0.08, juce::Colour (0xff6a655d));
        cylinder.addColour (0.23, juce::Colour (0xffefebe2));
        cylinder.addColour (0.40, juce::Colour (0xffc7c1b7));
        cylinder.addColour (0.64, juce::Colour (0xff9a958b));
        cylinder.addColour (0.86, juce::Colour (0xff666159));
        g.setGradientFill (cylinder);
        g.fillPath (baton);

        g.setColour (juce::Colour (0xee12100d));
        g.strokePath (baton, juce::PathStrokeType (0.9f));

        // Long soft specular streak along the baton.
        const auto lineTop = topY + 6.0f;
        const auto lineBottom = bottomY - 6.0f;
        g.setColour (juce::Colour (0x88fffaf0));
        g.drawLine (pivot.x - 1.75f, lineTop, pivot.x - 1.75f, lineBottom, 1.15f);

        // Rounded tip highlight.
        const auto tipYPosition = batonUp ? topY + 2.0f : bottomY - 4.8f;
        g.setColour (juce::Colour (0x88fffdf6));
        g.fillEllipse (pivot.x - 2.2f, tipYPosition, 4.0f, 2.8f);

        // A small dark seat at the pivot keeps the baton anchored in the nut.
        g.setColour (juce::Colour (0x66000000));
        g.fillEllipse (juce::Rectangle<float> (9.6f, 7.2f)
                           .withCentre ({ pivot.x, pivot.y + (batonUp ? 3.4f : -3.4f) }));
    }
}
} // namespace latete::ui
