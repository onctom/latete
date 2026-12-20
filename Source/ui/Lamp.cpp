#include "Lamp.h"

#include <cmath>

namespace latete::ui
{
Lamp::Lamp()
{
    setInterceptsMouseClicks (false, false);
    setWantsKeyboardFocus (false);
}

void Lamp::setLit (bool shouldBeLit)
{
    if (lit == shouldBeLit)
        return;

    lit = shouldBeLit;
    repaint();
}

void Lamp::paint (juce::Graphics& g)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    constexpr float bezelRadius = 20.6f;
    constexpr float lensRadius = 15.6f;

    // --- Warm spill onto the panel when lit -------------------------------
    if (lit)
    {
        juce::ColourGradient glow (juce::Colour (0x99ff9d33),
                                   centre.x, centre.y,
                                   juce::Colour (0x00ff8a22),
                                   centre.x + 36.0f, centre.y, true);
        glow.addColour (0.30, juce::Colour (0x66ff9b35));
        glow.addColour (0.62, juce::Colour (0x22ff8f2a));
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (72.0f, 72.0f).withCentre (centre));
    }

    // --- Contact shadow ----------------------------------------------------
    {
        juce::Path shadowPath;
        shadowPath.addEllipse (juce::Rectangle<float> (bezelRadius * 2.0f, bezelRadius * 2.0f)
                                   .withCentre (centre.translated (0.0f, 1.2f)));
        juce::DropShadow (juce::Colours::black.withAlpha (0.86f), 7, { 0, 3 })
            .drawForPath (g, shadowPath);
    }

    // --- Chrome bezel ------------------------------------------------------
    {
        auto bezel = juce::Rectangle<float> (bezelRadius * 2.0f, bezelRadius * 2.0f).withCentre (centre);

        juce::ColourGradient metal (juce::Colour (0xfff2eee5),
                                    centre.x - 13.0f, centre.y - 15.0f,
                                    juce::Colour (0xff33302b),
                                    centre.x + 14.0f, centre.y + 15.0f, false);
        metal.addColour (0.24, juce::Colour (0xffc9c3b8));
        metal.addColour (0.52, juce::Colour (0xff8d877e));
        metal.addColour (0.78, juce::Colour (0xff5b564f));
        g.setGradientFill (metal);
        g.fillEllipse (bezel);

        g.setColour (juce::Colour (0xee060505));
        g.drawEllipse (bezel.reduced (0.4f), 1.1f);

        // Raised inner lip around the jewel.
        const auto lip = juce::Rectangle<float> (36.0f, 36.0f).withCentre (centre);
        juce::ColourGradient lipGradient (juce::Colour (0xff514c45),
                                          centre.x - 8.0f, centre.y - 9.0f,
                                          juce::Colour (0xffd8d2c7),
                                          centre.x + 9.0f, centre.y + 9.0f, false);
        lipGradient.addColour (0.45, juce::Colour (0xff948e84));
        g.setGradientFill (lipGradient);
        g.fillEllipse (lip);
        g.setColour (juce::Colour (0xdd060505));
        g.drawEllipse (lip, 1.0f);

        auto glint = juce::Path();
        glint.addCentredArc (centre.x, centre.y, bezelRadius - 1.3f, bezelRadius - 1.3f,
                             0.0f, juce::MathConstants<float>::pi * 1.06f,
                             juce::MathConstants<float>::pi * 1.60f, true);
        g.setColour (juce::Colour (0xdffffff6));
        g.strokePath (glint, juce::PathStrokeType (1.15f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // --- Jewelled lens -----------------------------------------------------
    {
        const auto lens = juce::Rectangle<float> (lensRadius * 2.0f, lensRadius * 2.0f).withCentre (centre);

        juce::ColourGradient glass (
            lit ? juce::Colour (0xfffff6d2) : juce::Colour (0xff6a3426),
            centre.x - 3.5f, centre.y - 4.0f,
            lit ? juce::Colour (0xff7c2108) : juce::Colour (0xff170a08),
            centre.x - 3.5f + lensRadius * 1.15f, centre.y - 4.0f, true);

        if (lit)
        {
            glass.addColour (0.22, juce::Colour (0xffffcf68));
            glass.addColour (0.50, juce::Colour (0xfff08a26));
            glass.addColour (0.76, juce::Colour (0xffcf4e12));
            glass.addColour (0.92, juce::Colour (0xff8f2709));
        }
        else
        {
            glass.addColour (0.34, juce::Colour (0xff48201a));
            glass.addColour (0.70, juce::Colour (0xff2a110d));
            glass.addColour (0.90, juce::Colour (0xff1a0b09));
        }

        g.setGradientFill (glass);
        g.fillEllipse (lens);

        // Recessed dark seat line around the glass.
        g.setColour (juce::Colour (0xee070605));
        g.drawEllipse (lens.reduced (0.3f), 1.25f);

        // Faceted inner ring typical of a leaded jewel lamp.
        const auto facet = juce::Rectangle<float> (23.4f, 23.4f).withCentre (centre);
        g.setColour (lit ? juce::Colour (0x66ffe6b0) : juce::Colour (0x22b98a78));
        g.drawEllipse (facet, 0.7f);
    }

    // --- Specular highlight ------------------------------------------------
    {
        const auto highlight = centre.translated (-4.8f, -5.6f);
        juce::ColourGradient shine (juce::Colour (lit ? 0xeefffdf2 : 0x88d8c4bc),
                                    highlight.x, highlight.y,
                                    juce::Colour (0x00ffffff),
                                    highlight.x + 6.5f, highlight.y + 2.0f, true);
        g.setGradientFill (shine);
        g.fillEllipse (juce::Rectangle<float> (12.0f, 8.6f).withCentre (highlight));

        g.setColour (juce::Colour (lit ? 0xccffffff : 0x55d9c7bf));
        g.fillEllipse (highlight.x - 3.6f, highlight.y - 1.9f, 2.4f, 1.8f);
    }

    // --- Hot core when lit -------------------------------------------------
    if (lit)
    {
        juce::ColourGradient core (juce::Colour (0xccfffce8),
                                   centre.x - 1.0f, centre.y - 0.5f,
                                   juce::Colour (0x00fff3c4),
                                   centre.x + 8.0f, centre.y - 0.5f, true);
        g.setGradientFill (core);
        g.fillEllipse (juce::Rectangle<float> (16.0f, 15.0f).withCentre (centre.translated (-1.0f, -0.5f)));
    }
}
} // namespace latete::ui
