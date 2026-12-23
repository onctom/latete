#include "PedalboardPanel.h"
#include "Theme.h"

#include "Parameters.h"

#include <cmath>

namespace latete::ui
{
namespace
{
constexpr float sourceWidth = static_cast<float> (PedalboardPanel::designWidth);
constexpr float sourceHeight = static_cast<float> (PedalboardPanel::designHeight);
constexpr float knobSize = 54.0f;
constexpr float knobDrawScale = knobSize / 68.0f;
constexpr float footswitchSize = 48.0f;
constexpr float panelCornerRadius = 16.0f;

struct KnobSpec
{
    const char* parameterID;
    const char* legend;
    float defaultValue;
    std::function<juce::String (float)> formatter;
    juce::Point<float> imageCentre;
};

struct PedalSpec
{
    const char* name;
    const char* enableParameterID;
    std::array<KnobSpec, 3> knobs;
    juce::Point<float> ledCentre;
    juce::Point<float> footswitchCentre;
    juce::Point<float> titleCentre;
};

const std::array<PedalSpec, 4>& pedalSpecs()
{
    static const std::array<PedalSpec, 4> specs {{
        {
            "Compressor", ParamID::compEnabled,
            {{
                { ParamID::compLevel, "LEVEL", Defaults::compLevel,
                  [] (float value) { return Params::formatTrimDb (value); }, { 166.5f, 255.5f } },
                { ParamID::compSens, "SENS", Defaults::compSens,
                  [] (float value) { return Params::formatCompSensitivity (value); }, { 277.5f, 255.5f } },
                { ParamID::compAttack, "ATTACK", Defaults::compAttack,
                  [] (float value) { return Params::formatAttackMs (value); }, { 222.0f, 319.5f } },
            }},
            { 223.5f, 419.5f }, { 223.5f, 470.0f }, { 223.5f, 534.0f }
        },
        {
            "Tube Drive", ParamID::driveEnabled,
            {{
                { ParamID::driveGain, "DRIVE", Defaults::driveGain,
                  [] (float value) { return Params::formatDriveGain (value); }, { 466.5f, 255.5f } },
                { ParamID::driveLevel, "LEVEL", Defaults::driveLevel,
                  [] (float value) { return Params::formatTrimDb (value); }, { 578.5f, 257.0f } },
                { ParamID::driveTone, "TONE", Defaults::driveTone,
                  [] (float value) { return Params::formatToneHz (value); }, { 522.5f, 319.5f } },
            }},
            { 522.0f, 419.5f }, { 522.5f, 469.5f }, { 522.5f, 534.0f }
        },
        {
            "Modulation", ParamID::modEnabled,
            {{
                { ParamID::modRate, "RATE", Defaults::modRate,
                  [] (float value) { return Params::formatRateHz (value); }, { 765.5f, 259.0f } },
                { ParamID::modDepth, "DEPTH", Defaults::modDepth,
                  [] (float value) { return Params::formatPercent (value, true); }, { 876.5f, 257.5f } },
                { ParamID::modMix, "MIX", Defaults::modMix,
                  [] (float value) { return Params::formatPercent (value, true); }, { 821.5f, 321.0f } },
            }},
            { 820.5f, 419.0f }, { 821.5f, 470.0f }, { 821.5f, 534.0f }
        },
        {
            "Delay + Reverb", ParamID::delayEnabled,
            {{
                { ParamID::delayTime, "TIME", Defaults::delayTime,
                  [] (float value) { return Params::formatDelayMs (value); }, { 1065.0f, 255.5f } },
                { ParamID::delayReverb, "DECAY", Defaults::delayReverb,
                  [] (float value) { return Params::formatReverbSeconds (value); }, { 1176.0f, 255.0f } },
                { ParamID::delayMix, "MIX", Defaults::delayMix,
                  [] (float value) { return Params::formatPercent (value, true); }, { 1120.0f, 317.0f } },
            }},
            { 1120.5f, 419.0f }, { 1120.0f, 470.0f }, { 1114.5f, 534.0f }
        }
    }};

    return specs;
}

std::function<juce::String (bool)> footswitchFormatter()
{
    return [] (bool engaged) { return engaged ? juce::String ("Engaged") : juce::String ("Bypassed"); };
}
} // namespace

//==============================================================================
PedalFootswitch::PedalFootswitch (const juce::String& nameToShow,
                                  std::function<juce::String (bool)> stateFormatter)
    : displayName (nameToShow),
      formatState (std::move (stateFormatter))
{
    setButtonText ({});
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::String PedalFootswitch::getTooltip()
{
    const auto engaged = getToggleState();
    const auto state = formatState != nullptr ? formatState (engaged)
                                              : juce::String (engaged ? "Engaged" : "Bypassed");
    return displayName + ": " + state;
}

void PedalFootswitch::mouseEnter (const juce::MouseEvent& event)
{
    juce::ToggleButton::mouseEnter (event);
    repaint();
}

void PedalFootswitch::mouseExit (const juce::MouseEvent& event)
{
    juce::ToggleButton::mouseExit (event);
    repaint();
}

void PedalFootswitch::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto hot = isMouseOverOrDragging();
    const auto engaged = getToggleState();

    // Hover halo.
    if (hot)
    {
        juce::ColourGradient halo (juce::Colour (0x38ffc66a),
                                   centre.x, centre.y,
                                   juce::Colour (0x00ffc66a),
                                   centre.x + 25.0f, centre.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (juce::Rectangle<float> (50.0f, 50.0f).withCentre (centre));
    }

    // Contact shadow under the mounted switch.
    {
        g.setColour (juce::Colours::black.withAlpha (0.62f));
        g.fillEllipse (juce::Rectangle<float> (37.0f, 37.0f)
                           .withCentre (centre.translated (0.8f, 2.4f)));
        g.setColour (juce::Colours::black.withAlpha (0.32f));
        g.fillEllipse (juce::Rectangle<float> (43.0f, 42.0f)
                           .withCentre (centre.translated (0.4f, 1.6f)));
    }

    // Brushed steel mounting nut / washer.
    const auto washerSize = 43.0f;
    const auto washer = juce::Rectangle<float> (washerSize, washerSize).withCentre (centre);

    {
        juce::ColourGradient chrome (juce::Colour (0xfffaf8f2),
                                     centre.x - 15.0f, centre.y - 16.0f,
                                     juce::Colour (0xff4c4a45),
                                     centre.x + 16.0f, centre.y + 17.0f, false);
        chrome.addColour (0.28, juce::Colour (0xffd4d0c6));
        chrome.addColour (0.55, juce::Colour (0xff98948a));
        chrome.addColour (0.80, juce::Colour (0xff64615a));
        g.setGradientFill (chrome);
        g.fillEllipse (washer);

        // Concentric lathe rings.
        for (float radius = 15.6f; radius < 20.8f; radius += 1.1f)
        {
            const auto even = static_cast<int> (radius * 10.0f) % 2 == 0;
            g.setColour (even ? juce::Colour (0x16ffffff) : juce::Colour (0x1a000000));
            g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre),
                           0.65f);
        }

        g.setColour (juce::Colour (0xdd12110f));
        g.drawEllipse (washer.reduced (0.4f), 1.15f);
    }

    // Recessed inner collar.
    const auto collarSize = 30.0f;
    const auto collar = juce::Rectangle<float> (collarSize, collarSize).withCentre (centre);
    {
        juce::ColourGradient recess (juce::Colour (0xff2c2a27),
                                     centre.x - 10.0f, centre.y - 10.0f,
                                     juce::Colour (0xffc9c4ba),
                                     centre.x + 10.0f, centre.y + 10.0f, false);
        recess.addColour (0.45, juce::Colour (0xff67635c));
        g.setGradientFill (recess);
        g.fillEllipse (collar);
        g.setColour (juce::Colour (0xee0d0c0a));
        g.drawEllipse (collar.reduced (0.4f), 1.2f);
    }

    // Raised cylindrical plunger; lit slightly brighter when engaged.
    const auto plungerSize = 25.0f;
    const auto plungerCentre = centre.translated (0.0f, engaged ? -0.4f : 0.3f);
    const auto plunger = juce::Rectangle<float> (plungerSize, plungerSize).withCentre (plungerCentre);
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (juce::Rectangle<float> (plungerSize + 2.0f, plungerSize + 2.0f)
                           .withCentre (plungerCentre.translated (0.0f, 1.2f)));

        juce::ColourGradient metal (juce::Colour (engaged ? 0xfffff9ec : 0xffe9e4d9),
                                    plungerCentre.x - 8.0f, plungerCentre.y - 9.0f,
                                    juce::Colour (engaged ? 0xff706c64 : 0xff3c3a35),
                                    plungerCentre.x + 9.0f, plungerCentre.y + 10.0f, false);
        metal.addColour (0.30, juce::Colour (0xffc7c2b7));
        metal.addColour (0.58, juce::Colour (0xff9b968d));
        metal.addColour (0.82, juce::Colour (0xff5f5c55));
        g.setGradientFill (metal);
        g.fillEllipse (plunger);

        g.setColour (juce::Colour (0xdd11100e));
        g.drawEllipse (plunger.reduced (0.3f), 1.0f);

        // Top-left specular sweep.
        auto glint = juce::Path();
        glint.addCentredArc (plungerCentre.x, plungerCentre.y, 10.2f, 10.2f,
                             0.0f, juce::MathConstants<float>::pi * 1.05f,
                             juce::MathConstants<float>::pi * 1.62f, true);
        g.setColour (juce::Colour (0xdafffff8));
        g.strokePath (glint, juce::PathStrokeType (1.15f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));

        // Small machined dimple at the centre.
        g.setColour (juce::Colour (0x331b1916));
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f)
                           .withCentre (plungerCentre.translated (0.3f, 0.3f)));
        g.setColour (juce::Colour (0x55ffffff));
        g.drawEllipse (juce::Rectangle<float> (6.0f, 6.0f)
                           .withCentre (plungerCentre.translated (-0.4f, -0.4f)), 0.7f);
    }

    if (hot)
    {
        g.setColour (juce::Colour (0x55ffc66a));
        g.drawEllipse (washer.reduced (0.8f), 1.4f);
    }
}

//==============================================================================
PedalboardPanel::PedalboardPanel (juce::AudioProcessorValueTreeState& stateToUse)
    : state (stateToUse)
{
    const auto& specs = pedalSpecs();

    for (size_t pedal = 0; pedal < specs.size(); ++pedal)
    {
        const auto& spec = specs[pedal];
        const auto displayName = juce::String (spec.name);

        if (auto* raw = state.getRawParameterValue (spec.enableParameterID))
            pedalEnabled[pedal].store (raw->load() > 0.5f);

        state.addParameterListener (spec.enableParameterID, this);

        auto footswitch = std::make_unique<PedalFootswitch> (displayName, footswitchFormatter());
        addAndMakeVisible (*footswitch);
        switchAttachments[pedal] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            state, spec.enableParameterID, *footswitch);
        footswitches[pedal] = std::move (footswitch);

        for (size_t knob = 0; knob < spec.knobs.size(); ++knob)
        {
            const auto& knobSpec = spec.knobs[knob];

            auto control = std::make_unique<Knob> (juce::String (knobSpec.legend),
                                                   static_cast<double> (knobSpec.defaultValue),
                                                   knobSpec.formatter,
                                                   knobDrawScale);
            addAndMakeVisible (*control);
            knobAttachments[pedal][knob] =
                std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                    state, knobSpec.parameterID, *control);
            knobs[pedal][knob] = std::move (control);
        }
    }

    setOpaque (false);
}

PedalboardPanel::~PedalboardPanel()
{
    cancelPendingUpdate();

    for (const auto& spec : pedalSpecs())
        state.removeParameterListener (spec.enableParameterID, this);
}

Knob& PedalboardPanel::getKnob (int pedal, int knob)
{
    jassert (juce::isPositiveAndBelow (pedal, numPedals));
    jassert (juce::isPositiveAndBelow (knob, knobsPerPedal));
    return *knobs[static_cast<size_t> (pedal)][static_cast<size_t> (knob)];
}

PedalFootswitch& PedalboardPanel::getFootswitch (int pedal)
{
    jassert (juce::isPositiveAndBelow (pedal, numPedals));
    return *footswitches[static_cast<size_t> (pedal)];
}

bool PedalboardPanel::isPedalEngaged (int pedal) const noexcept
{
    if (! juce::isPositiveAndBelow (pedal, numPedals))
        return false;

    return pedalEnabled[static_cast<size_t> (pedal)].load();
}

void PedalboardPanel::parameterChanged (const juce::String&, float)
{
    triggerAsyncUpdate();
}

void PedalboardPanel::handleAsyncUpdate()
{
    bool changed = false;

    for (size_t pedal = 0; pedal < pedalSpecs().size(); ++pedal)
    {
        const auto id = pedalSpecs()[pedal].enableParameterID;
        const auto current = state.getRawParameterValue (id) != nullptr
                                 ? state.getRawParameterValue (id)->load() > 0.5f
                                 : false;

        if (pedalEnabled[pedal].exchange (current) != current)
            changed = true;
    }

    if (changed)
        repaint();
}

//==============================================================================
juce::Rectangle<float> PedalboardPanel::contentBounds() const
{
    return getLocalBounds().toFloat().reduced (shadowMargin).withSizeKeepingCentre (
        juce::jmax (1.0f, static_cast<float> (getWidth()) - 2.0f * shadowMargin),
        juce::jmax (1.0f, static_cast<float> (getHeight()) - 2.0f * shadowMargin));
}

juce::Point<float> PedalboardPanel::toPanel (juce::Point<float> imagePoint) const
{
    const auto content = contentBounds();
    return { content.getX() + imagePoint.x * content.getWidth() / sourceWidth,
             content.getY() + imagePoint.y * content.getHeight() / sourceHeight };
}

void PedalboardPanel::resized()
{
    const auto& specs = pedalSpecs();

    for (size_t pedal = 0; pedal < specs.size(); ++pedal)
    {
        for (size_t knob = 0; knob < specs[pedal].knobs.size(); ++knob)
        {
            const auto centre = toPanel (specs[pedal].knobs[knob].imageCentre);
            knobs[pedal][knob]->setBounds (
                juce::Rectangle<float> (knobSize, knobSize).withCentre (centre)
                    .getSmallestIntegerContainer());
        }

        const auto footCentre = toPanel (specs[pedal].footswitchCentre);
        footswitches[pedal]->setBounds (
            juce::Rectangle<float> (footswitchSize, footswitchSize).withCentre (footCentre)
                .getSmallestIntegerContainer());
    }
}

//==============================================================================
void PedalboardPanel::paint (juce::Graphics& g)
{
    const auto content = contentBounds();
    juce::Path panel;
    panel.addRoundedRectangle (content, panelCornerRadius);

    // Seated shadow so the board floats over the speaker grille.
    juce::DropShadow (juce::Colours::black.withAlpha (0.78f), 22, { 0, 9 }).drawForPath (g, panel);

    // Dark studio base behind the embedded pedalboard photograph.
    {
        juce::Graphics::ScopedSaveState clip (g);
        juce::Path clipPath;
        clipPath.addRoundedRectangle (content, panelCornerRadius);
        g.reduceClipRegion (clipPath);

        g.setColour (juce::Colour (0xff242424));
        g.fillRect (content);

        const auto& image = pedalboardImage();

        if (image.isValid())
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (image, content, juce::RectanglePlacement::stretchToFit);
        }

        // Soft inner vignette anchors the overlay over the grille.
        juce::ColourGradient vignette (juce::Colour (0x00000000),
                                       content.getCentreX(), content.getCentreY(),
                                       juce::Colour (0x44000000),
                                       content.getCentreX(), content.getBottom(), true);
        vignette.addColour (0.72, juce::Colour (0x00000000));
        g.setGradientFill (vignette);
        g.fillRect (content);
    }

    // Dark outer rim and fine warm highlight.
    g.setColour (juce::Colour (0xdd0c0c0b));
    g.strokePath (panel, juce::PathStrokeType (2.0f));

    juce::Path innerRim;
    innerRim.addRoundedRectangle (content.reduced (2.2f), panelCornerRadius - 1.6f);
    g.setColour (juce::Colour (0x3cfff1da));
    g.strokePath (innerRim, juce::PathStrokeType (1.0f));

    // --- Header --------------------------------------------------------------
    const auto titleCentre = toPanel ({ 672.0f, 47.0f });
    const auto titleArea = juce::Rectangle<float> (content.getCentreX() - 220.0f,
                                                   titleCentre.y - 15.0f,
                                                   440.0f, 30.0f);
    drawLabel (g, "PEDALBOARD", titleArea, 23.0f, colour::titleIvory, 0.17f);

    // Amber hairline under the title.
    {
        const auto lineY = titleCentre.y + 17.0f;
        const auto centreX = content.getCentreX();
        const auto halfWidth = 88.0f;
        const auto gap = 5.0f;

        juce::ColourGradient leftLine (juce::Colour (0x00e7b45c), centreX - halfWidth, lineY,
                                       juce::Colour (0xcce7b45c), centreX - gap, lineY, false);
        leftLine.addColour (0.55, juce::Colour (0x66d8a44e));
        g.setGradientFill (leftLine);
        g.fillRect (centreX - halfWidth, lineY - 0.55f, halfWidth - gap, 1.1f);

        juce::ColourGradient rightLine (juce::Colour (0xcce7b45c), centreX + gap, lineY,
                                        juce::Colour (0x00e7b45c), centreX + halfWidth, lineY, false);
        rightLine.addColour (0.45, juce::Colour (0x66d8a44e));
        g.setGradientFill (rightLine);
        g.fillRect (centreX + gap, lineY - 0.55f, halfWidth - gap, 1.1f);

        juce::Path diamond;
        diamond.addQuadrilateral (centreX, lineY - 2.4f,
                                  centreX + 2.4f, lineY,
                                  centreX, lineY + 2.4f,
                                  centreX - 2.4f, lineY);
        g.setColour (colour::accentAmber.withAlpha (0.95f));
        g.fillPath (diamond);
    }

    const auto subtitleCentre = toPanel ({ 672.0f, 84.0f });
    drawLabel (g, "PRE-AMP PEDALBOARD  /  BEFORE THE VALVE CORE",
               juce::Rectangle<float> (content.getCentreX() - 210.0f,
                                       subtitleCentre.y - 7.0f, 420.0f, 14.0f),
               9.6f, colour::labelWhite.withAlpha (0.68f), 0.12f);

    // --- Pedal LEDs, names and knob legends ----------------------------------
    for (int pedal = 0; pedal < numPedals; ++pedal)
    {
        drawLed (g, pedal);
        drawPedalText (g, pedal);
    }

    // --- Footer --------------------------------------------------------------
    const auto footerCentre = toPanel ({ 672.0f, 678.0f });
    drawLabel (g, "COMPRESSOR  /  TUBE DRIVE  /  MODULATION  /  DELAY + REVERB",
               juce::Rectangle<float> (content.getCentreX() - 360.0f,
                                       footerCentre.y - 8.0f, 720.0f, 16.0f),
               11.0f, colour::labelWhite.withAlpha (0.84f), 0.13f);

    const auto hintCentre = toPanel ({ 672.0f, 706.0f });
    drawLabel (g, "CLICK A FOOTSWITCH TO ENGAGE  /  DRAG KNOBS TO SHAPE",
               juce::Rectangle<float> (content.getCentreX() - 320.0f,
                                       hintCentre.y - 7.0f, 640.0f, 14.0f),
               9.2f, colour::labelWhite.withAlpha (0.56f), 0.11f);
}

void PedalboardPanel::drawLed (juce::Graphics& g, int pedal) const
{
    const auto centre = toPanel (pedalSpecs()[static_cast<size_t> (pedal)].ledCentre);
    const auto lit = isPedalEngaged (pedal);

    if (lit)
    {
        // Warm spill onto the painted pedal face.
        juce::ColourGradient glow (juce::Colour (0xb0ff8a3a),
                                   centre.x, centre.y,
                                   juce::Colour (0x00ff6a20),
                                   centre.x + 22.0f, centre.y, true);
        glow.addColour (0.42, juce::Colour (0x66ff6a20));
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (44.0f, 44.0f).withCentre (centre));
    }

    // Dark bezel seat.
    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.fillEllipse (juce::Rectangle<float> (13.4f, 14.0f)
                       .withCentre (centre.translated (0.0f, 1.1f)));

    const auto lens = juce::Rectangle<float> (11.2f, 11.2f).withCentre (centre);

    if (lit)
    {
        juce::ColourGradient lensFill (juce::Colour (0xffffe9b8),
                                       centre.x - 2.4f, centre.y - 2.8f,
                                       juce::Colour (0xffe84d12),
                                       centre.x + 3.4f, centre.y + 3.8f, false);
        lensFill.addColour (0.42, juce::Colour (0xffff9f38));
        g.setGradientFill (lensFill);
        g.fillEllipse (lens);

        g.setColour (juce::Colour (0xffee8a2c));
        g.fillEllipse (juce::Rectangle<float> (6.2f, 6.2f).withCentre (centre));
        g.setColour (juce::Colour (0xfffff4d4));
        g.fillEllipse (juce::Rectangle<float> (3.0f, 2.6f)
                           .withCentre (centre.translated (-1.3f, -1.5f)));
    }
    else
    {
        juce::ColourGradient lensFill (juce::Colour (0xff6f2a1f),
                                       centre.x - 2.4f, centre.y - 2.8f,
                                       juce::Colour (0xff260c08),
                                       centre.x + 3.4f, centre.y + 3.8f, false);
        g.setGradientFill (lensFill);
        g.fillEllipse (lens);

        g.setColour (juce::Colour (0x40ffffff));
        g.fillEllipse (juce::Rectangle<float> (3.2f, 2.4f)
                           .withCentre (centre.translated (-1.6f, -1.8f)));
    }

    g.setColour (juce::Colour (0xd8140d09));
    g.drawEllipse (lens.reduced (0.25f), 1.15f);
}

void PedalboardPanel::drawPedalText (juce::Graphics& g, int pedal) const
{
    const auto& spec = pedalSpecs()[static_cast<size_t> (pedal)];

    // Pedal name below the footswitch.
    const auto titleCentre = toPanel (spec.titleCentre);
    const auto titleArea = juce::Rectangle<float> (titleCentre.x - 74.0f,
                                                   titleCentre.y - 9.0f,
                                                   148.0f, 18.0f);
    drawLabel (g, juce::String (spec.name).toUpperCase(), titleArea,
               12.4f, colour::labelWhite, 0.10f);

    // Knob legends just beneath each live knob.
    for (const auto& knob : spec.knobs)
    {
        const auto knobCentre = toPanel (knob.imageCentre);
        const auto legendArea = juce::Rectangle<float> (knobCentre.x - 32.0f,
                                                        knobCentre.y + knobSize * 0.5f + 1.5f,
                                                        64.0f, 12.0f);

        g.setFont (labelFont (9.8f, true, 0.065f));
        g.setColour (juce::Colours::black.withAlpha (0.86f));
        g.drawText (knob.legend, legendArea.translated (0.0f, 0.95f),
                    juce::Justification::centred, false);
        g.setColour (colour::labelWhite.withAlpha (0.96f));
        g.drawText (knob.legend, legendArea, juce::Justification::centred, false);
    }
}
} // namespace latete::ui
