#include "Knob.h"
#include "Theme.h"

#include <cmath>

namespace latete::ui
{
namespace
{
constexpr float twoPi = juce::MathConstants<float>::twoPi;
constexpr float halfPi = juce::MathConstants<float>::halfPi;
constexpr float sweep = 1.5f * juce::MathConstants<float>::pi; // 270 degrees

constexpr float knurlRadius = 24.0f;
constexpr float collarRadius = 21.3f;
constexpr float faceRadius = 19.0f;

juce::Point<float> radialPoint (juce::Point<float> centre, float radius, float thetaFromTop) noexcept
{
    // Clockwise from 12 o'clock.
    return { centre.x + std::sin (thetaFromTop) * radius,
             centre.y - std::cos (thetaFromTop) * radius };
}
} // namespace

//==============================================================================
Knob::Knob (const juce::String& nameToShow,
            double defaultValue,
            std::function<juce::String (float)> valueFormatter,
            float visualScale)
    : displayName (nameToShow),
      formatValue (std::move (valueFormatter)),
      drawScale (juce::jlimit (0.35f, 2.0f, visualScale))
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (1.25f * juce::MathConstants<float>::pi,
                         2.75f * juce::MathConstants<float>::pi,
                         true);
    setRange (0.0, 10.0, 0.01);
    setDoubleClickReturnValue (true, defaultValue);
    setMouseDragSensitivity (240);
    setVelocityBasedMode (false);
    setScrollWheelEnabled (true);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

juce::String Knob::getTooltip()
{
    const auto value = formatValue != nullptr ? formatValue (static_cast<float> (getValue()))
                                              : juce::String (getValue(), 2);
    return displayName + ": " + value;
}

void Knob::mouseEnter (const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter (event);
    repaint();
}

void Knob::mouseExit (const juce::MouseEvent& event)
{
    juce::Slider::mouseExit (event);
    repaint();
}

void Knob::mouseDown (const juce::MouseEvent& event)
{
    juce::Slider::mouseDown (event);
    repaint();
}

void Knob::mouseUp (const juce::MouseEvent& event)
{
    juce::Slider::mouseUp (event);
    repaint();
}

void Knob::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto proportion = juce::jlimit (0.0f, 1.0f, static_cast<float> (getValue() / 10.0));
    const auto hot = isMouseOverOrDragging();

    juce::Graphics::ScopedSaveState scaled (g);

    if (std::abs (drawScale - 1.0f) > 1.0e-6f)
        g.addTransform (juce::AffineTransform::scale (drawScale, drawScale, centre.x, centre.y));

    drawTicks (g, centre, proportion, hot);
    drawBody (g, centre, hot);
    drawPointer (g, centre, proportion);
}

void Knob::drawTicks (juce::Graphics& g, juce::Point<float> centre, float proportion, bool hot) const
{
    constexpr int tickCount = 11;

    for (int i = 0; i < tickCount; ++i)
    {
        const auto tickProportion = static_cast<float> (i) / static_cast<float> (tickCount - 1);
        const auto theta = (tickProportion - 0.5f) * sweep;
        const auto isCentre = (i == tickCount / 2);
        const auto inner = isCentre ? 26.3f : 27.0f;
        const auto outer = isCentre ? 30.4f : 29.8f;

        const auto from = radialPoint (centre, inner, theta);
        const auto to = radialPoint (centre, outer, theta);

        // Tiny engraved shadow under every tick.
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.drawLine (juce::Line<float> (from.translated (0.0f, 0.9f), to.translated (0.0f, 0.9f)), 1.9f);

        const auto reached = tickProportion <= proportion + 0.0005f;
        const auto tickColour = reached
                                    ? colour::accentAmber.withAlpha (hot ? 1.0f : 0.94f)
                                    : colour::accentDim.withAlpha (hot ? 0.78f : 0.58f);

        g.setColour (tickColour);
        g.drawLine (juce::Line<float> (from, to), isCentre ? 1.75f : 1.45f);

        if (reached && isCentre)
        {
            g.setColour (juce::Colour (0x66ffe2a0));
            g.fillEllipse (juce::Rectangle<float> (3.2f, 3.2f).withCentre (to.translated (0.0f, -0.2f)));
        }
    }
}

void Knob::drawBody (juce::Graphics& g, juce::Point<float> centre, bool hot) const
{
    const auto outerCircle = juce::Rectangle<float> (knurlRadius * 2.0f, knurlRadius * 2.0f).withCentre (centre);

    // Soft contact shadow on the panel.
    {
        auto shadowPath = juce::Path();
        shadowPath.addEllipse (outerCircle.translated (0.0f, 1.2f));
        juce::DropShadow (juce::Colours::black.withAlpha (hot ? 0.85f : 0.80f), 7, { 0, 3 })
            .drawForPath (g, shadowPath);
    }

    // A faint amber halo on hover makes the control feel alive.
    if (hot)
    {
        juce::ColourGradient halo (juce::Colour (0x35ffc86a),
                                   centre.x, centre.y,
                                   juce::Colour (0x00ffc86a),
                                   centre.x + knurlRadius + 5.0f, centre.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (outerCircle.expanded (5.5f));
    }

    // --- Knurled skirt ----------------------------------------------------
    {
        juce::Graphics::ScopedSaveState clip (g);
        juce::Path skirt;
        skirt.addEllipse (outerCircle);
        g.reduceClipRegion (skirt);

        juce::ColourGradient base (juce::Colour (0xff51473a), centre.x - 16.0f, centre.y - 18.0f,
                                   juce::Colour (0xff070707), centre.x + 17.0f, centre.y + 19.0f, false);
        base.addColour (0.42, juce::Colour (0xff211d18));
        g.setGradientFill (base);
        g.fillRect (outerCircle.expanded (2.0f));

        constexpr int ridgeCount = 40;
        for (int i = 0; i < ridgeCount; ++i)
        {
            const auto theta = twoPi * static_cast<float> (i) / static_cast<float> (ridgeCount) + 0.04f;
            const auto from = radialPoint (centre, collarRadius - 0.6f, theta);
            const auto to = radialPoint (centre, knurlRadius - 0.1f, theta);

            // Each ridge has a dark flank and a lit brass flank.
            const auto lit = (i % 2 == 0);
            g.setColour (lit ? juce::Colour (0xff2b2117).withAlpha (0.70f)
                             : juce::Colour (0xff070606).withAlpha (0.72f));
            g.drawLine (juce::Line<float> (from, to), 1.9f);

            const auto thetaLit = theta + 0.065f;
            g.setColour (lit ? juce::Colour (0xffd8bd84).withAlpha (0.70f)
                             : juce::Colour (0xff9d8658).withAlpha (0.42f));
            g.drawLine (juce::Line<float> (radialPoint (centre, collarRadius + 0.3f, thetaLit),
                                              radialPoint (centre, knurlRadius - 0.5f, thetaLit)),
                        1.15f);
        }

        // Directional light across the ridges.
        juce::ColourGradient lighting (juce::Colour (0x55fff1d0),
                                       centre.x - 19.0f, centre.y - 19.0f,
                                       juce::Colour (0xcc050505),
                                       centre.x + 20.0f, centre.y + 20.0f, false);
        lighting.addColour (0.45, juce::Colour (0x11000000));
        g.setGradientFill (lighting);
        g.fillRect (outerCircle.expanded (2.0f));
    }

    // Deep outer rim line.
    g.setColour (juce::Colour (0xee030303));
    g.drawEllipse (outerCircle.reduced (0.5f), 1.2f);

    // Top-left glint on the rim, shadow on the opposite side.
    {
        auto glint = juce::Path();
        glint.addCentredArc (centre.x, centre.y, knurlRadius - 0.7f, knurlRadius - 0.7f,
                             0.0f, juce::MathConstants<float>::pi * 1.05f,
                             juce::MathConstants<float>::pi * 1.72f, true);
        g.setColour (juce::Colour (0x99f7e5bf));
        g.strokePath (glint, juce::PathStrokeType (1.05f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // --- Brass collar -----------------------------------------------------
    {
        const auto collar = juce::Rectangle<float> (collarRadius * 2.0f, collarRadius * 2.0f).withCentre (centre);

        juce::ColourGradient brass (colour::brassLight, centre.x - 14.0f, centre.y - 16.0f,
                                    colour::brassDark, centre.x + 14.0f, centre.y + 16.0f, false);
        brass.addColour (0.30, juce::Colour (0xffd1b67c));
        brass.addColour (0.62, juce::Colour (0xff8f7645));
        brass.addColour (0.84, juce::Colour (0xff6a5431));
        g.setGradientFill (brass);
        g.fillEllipse (collar);

        g.setColour (juce::Colour (0xdd0b0907));
        g.drawEllipse (collar.reduced (0.4f), 1.0f);

        auto collarGlint = juce::Path();
        collarGlint.addCentredArc (centre.x, centre.y, collarRadius - 1.1f, collarRadius - 1.1f,
                                   0.0f, juce::MathConstants<float>::pi * 1.08f,
                                   juce::MathConstants<float>::pi * 1.56f, true);
        g.setColour (juce::Colour (0xdffff6e1));
        g.strokePath (collarGlint, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
    }

    // --- Spun-brass face --------------------------------------------------
    {
        const auto face = juce::Rectangle<float> (faceRadius * 2.0f, faceRadius * 2.0f).withCentre (centre);

        juce::Graphics::ScopedSaveState clip (g);
        juce::Path facePath;
        facePath.addEllipse (face);
        g.reduceClipRegion (facePath);

        g.setColour (juce::Colour (0xff806a42));
        g.fillRect (face);

        // Alternating spun-metal wedges with a directional sheen built in.
        constexpr int wedges = 72;
        for (int i = 0; i < wedges; ++i)
        {
            const auto a0 = twoPi * static_cast<float> (i) / static_cast<float> (wedges);
            const auto a1 = twoPi * static_cast<float> (i + 1) / static_cast<float> (wedges) + 0.004f;
            const auto mid = 0.5f * (a0 + a1);

            // Key light comes from the upper left (angles run clockwise from 12 o'clock).
            const auto light = 0.5f + 0.5f * std::cos (mid + 0.95f);
            const auto spun = (i % 2 == 0) ? 1.0f : 0.74f;
            const auto brightness = juce::jlimit (0.05f, 1.0f, (0.28f + 0.60f * light) * spun + 0.06f);

            const auto wedgeColour = juce::Colour (0xff3a2c18)
                                         .interpolatedWith (juce::Colour (0xfff6e4b8), brightness);
            juce::Path wedge;
            const auto pieRadius = faceRadius + 0.6f;
            wedge.addPieSegment (centre.x - pieRadius, centre.y - pieRadius,
                                 pieRadius * 2.0f, pieRadius * 2.0f, a0, a1, 0.0f);
            g.setColour (wedgeColour);
            g.fillPath (wedge);
        }

        // Fine lathe rings.
        for (float radius = 3.0f; radius < faceRadius; radius += 1.45f)
        {
            g.setColour ((static_cast<int> (radius * 10.0f) % 2 == 0)
                             ? juce::Colour (0x16fff6df)
                             : juce::Colour (0x1e000000));
            g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), 0.6f);
        }

        // Specular sheen in the upper-left quadrant.
        {
            juce::ColourGradient sheen (juce::Colour (0x66fff9e8),
                                        centre.x - faceRadius * 0.42f, centre.y - faceRadius * 0.46f,
                                        juce::Colour (0x00fff9e8),
                                        centre.x - faceRadius * 0.42f + faceRadius * 1.35f,
                                        centre.y - faceRadius * 0.46f, true);
            sheen.addColour (0.50, juce::Colour (0x1ffff6dd));
            g.setGradientFill (sheen);
            g.fillEllipse (face);
        }

        // Darkened edge gives the face its domed depth.
        {
            juce::ColourGradient vignette (juce::Colour (0x00000000),
                                           centre.x - 2.0f, centre.y - 2.5f,
                                           juce::Colour (0xc0000000),
                                           centre.x - 2.0f + faceRadius * 1.08f, centre.y - 2.5f, true);
            vignette.addColour (0.68, juce::Colour (0x08000000));
            g.setGradientFill (vignette);
            g.fillEllipse (face);
        }
    }

    // Inner bevel between the collar and the face.
    g.setColour (juce::Colour (0xaa090705));
    g.drawEllipse (juce::Rectangle<float> (faceRadius * 2.0f, faceRadius * 2.0f).withCentre (centre), 1.05f);

    auto bevelGlint = juce::Path();
    bevelGlint.addCentredArc (centre.x, centre.y, faceRadius - 0.4f, faceRadius - 0.4f,
                              0.0f, juce::MathConstants<float>::pi * 1.07f,
                              juce::MathConstants<float>::pi * 1.62f, true);
    g.setColour (juce::Colour (0xccfff4db));
    g.strokePath (bevelGlint, juce::PathStrokeType (0.9f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
}

void Knob::drawPointer (juce::Graphics& g, juce::Point<float> centre, float proportion) const
{
    const auto theta = (proportion - 0.5f) * sweep;

    juce::Graphics::ScopedSaveState rotated (g);
    g.addTransform (juce::AffineTransform::rotation (theta, centre.x, centre.y));

    const auto pointerX = centre.x;
    const auto top = centre.y - faceRadius + 2.8f;
    const auto length = 9.2f;

    // Engraved dark slot.
    g.setColour (juce::Colour (0xf20b0907));
    g.fillRoundedRectangle (pointerX - 1.55f, top, 3.1f, length, 1.35f);

    // Soft inner edge and a warm catch-light down one side.
    g.setColour (juce::Colour (0x55000000));
    g.drawRoundedRectangle (pointerX - 1.55f, top, 3.1f, length, 1.35f, 0.7f);
    g.setColour (juce::Colour (0x99fbe9c1));
    g.fillRoundedRectangle (pointerX + 0.55f, top + 0.9f, 0.75f, length - 2.0f, 0.37f);

    // Small bright pin near the outer end to read clearly at every angle.
    g.setColour (juce::Colour (0xfff8e8c4));
    g.fillEllipse (pointerX - 0.1f, top - 0.2f, 2.4f, 2.1f);
}
} // namespace latete::ui
