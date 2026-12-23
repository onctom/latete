#include "MainPanel.h"
#include "ui/Theme.h"

#include <cmath>

namespace latete::ui
{
namespace
{
struct KnobSpec
{
    const char* parameterID;
    const char* legend;
    float defaultValue;
    bool isTrim;
};

constexpr std::array<KnobSpec, 8> knobSpecs {{
    { ParamID::inputVolume,  "INPUT VOL",  Defaults::inputVolume,  true  },
    { ParamID::gain,         "GAIN",       Defaults::gain,         false },
    { ParamID::bass,         "BASS",       Defaults::bass,         false },
    { ParamID::middle,       "MIDDLE",     Defaults::middle,       false },
    { ParamID::treble,       "TREBLE",     Defaults::treble,       false },
    { ParamID::contour,      "CONTOUR",    Defaults::contour,      false },
    { ParamID::master,       "MASTER",     Defaults::master,       false },
    { ParamID::outputVolume, "OUTPUT VOL", Defaults::outputVolume, true  }
}};

constexpr std::array<const char*, 8> knobLegends {{
    "INPUT VOL", "GAIN", "BASS", "MIDDLE", "TREBLE", "CONTOUR", "MASTER", "OUTPUT VOL"
}};

constexpr float legendFontSize = 14.0f;
constexpr float secondaryLegendFontSize = 12.0f;
constexpr float legendTracking = 0.085f;
constexpr float legendWidth = 136.0f;
} // namespace

//==============================================================================
MainPanel::MainPanel (LaTeteAudioProcessor& processorToControl)
    : processor (processorToControl),
      pedalboardPanel (processorToControl.getValueTreeState())
{
    auto& state = processor.getValueTreeState();

    for (size_t i = 0; i < knobSpecs.size(); ++i)
    {
        const auto& spec = knobSpecs[i];
        const auto displayName = juce::String (spec.legend);

        auto knob = std::make_unique<Knob> (
            displayName,
            static_cast<double> (spec.defaultValue),
            [isTrim = spec.isTrim] (float value)
            {
                return isTrim ? Params::formatTrimDb (value) : Params::formatUnitValue (value);
            });

        addAndMakeVisible (*knob);
        knobAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            state, spec.parameterID, *knob);
        knobs[i] = std::move (knob);
    }

    brightSwitch = std::make_unique<ToggleSwitch> (
        "Bright Boost", true, [] (bool on) { return Params::formatBright (on); });
    addAndMakeVisible (*brightSwitch);
    brightAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        state, ParamID::bright, *brightSwitch);

    // Up = Active (lamp lit), down = Bypass, so the lever points up out of the box.
    bypassSwitch = std::make_unique<ToggleSwitch> (
        "Bypass", false, [] (bool bypassed) { return Params::formatBypass (bypassed); });
    addAndMakeVisible (*bypassSwitch);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        state, ParamID::bypass, *bypassSwitch);

    addAndMakeVisible (lamp);

    pedalboardButton = std::make_unique<PedalboardButton>();
    pedalboardButton->onClick = [this] { setPedalboardOpen (! pedalboardOpen); };
    addAndMakeVisible (*pedalboardButton);

    addAndMakeVisible (pedalboardPanel);
    pedalboardPanel.setVisible (false);

    state.addParameterListener (ParamID::bypass, this);
    updateLamp();
}

MainPanel::~MainPanel()
{
    processor.getValueTreeState().removeParameterListener (ParamID::bypass, this);
    cancelPendingUpdate();
}

void MainPanel::setPedalboardOpen (bool shouldBeOpen)
{
    pedalboardOpen = shouldBeOpen;

    if (pedalboardButton != nullptr)
        pedalboardButton->setOpen (shouldBeOpen);

    pedalboardPanel.setVisible (shouldBeOpen);

    if (shouldBeOpen)
        pedalboardPanel.toFront (false);
}

void MainPanel::parameterChanged (const juce::String& parameterID, float)
{
    if (parameterID == ParamID::bypass)
        triggerAsyncUpdate();
}

void MainPanel::handleAsyncUpdate()
{
    updateLamp();
}

void MainPanel::updateLamp()
{
    const auto bypassed = bypassSwitch != nullptr && bypassSwitch->getToggleState();
    lamp.setLit (! bypassed);
}

//==============================================================================
void MainPanel::resized()
{
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto centreX = layout::knobCentres[i];
        knobs[i]->setBounds (juce::Rectangle<float> (layout::knobSize, layout::knobSize)
                                 .withCentre ({ centreX, layout::knobCentreY })
                                 .getSmallestIntegerContainer());
    }

    auto placeSwitch = [this] (ToggleSwitch& sw, float centreX)
    {
        sw.setBounds (juce::Rectangle<float> (layout::switchSize, layout::switchSize)
                          .withCentre ({ centreX, layout::switchCentreY })
                          .getSmallestIntegerContainer());
    };

    placeSwitch (*brightSwitch, layout::brightSwitchX);
    placeSwitch (*bypassSwitch, layout::bypassSwitchX);

    lamp.setBounds (juce::Rectangle<float> (layout::lampSize, layout::lampSize)
                        .withCentre ({ layout::lampCentreX, layout::lampCentreY })
                        .getSmallestIntegerContainer());

    pedalboardButton->setBounds (juce::Rectangle<float> (layout::pedalboardButtonX,
                                                         layout::pedalboardButtonY,
                                                         layout::pedalboardButtonWidth,
                                                         layout::pedalboardButtonHeight)
                                     .getSmallestIntegerContainer());

    const auto margin = PedalboardPanel::shadowMargin;
    pedalboardPanel.setBounds (juce::Rectangle<float> (layout::pedalboardX - margin,
                                                       layout::pedalboardY - margin,
                                                       layout::pedalboardWidth + 2.0f * margin,
                                                       layout::pedalboardHeight + 2.0f * margin)
                                   .getSmallestIntegerContainer());
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (skinImage(), bounds, juce::RectanglePlacement::stretchToFit);

    drawTitle (g);
    drawLegends (g);
    drawBrandLogo (g);
}

void MainPanel::drawTitle (juce::Graphics& g) const
{
    const auto title = juce::String ("LaTete Amp");
    const auto font = labelFont (23.5f, true, 0.15f);
    const auto textWidth = juce::GlyphArrangement::getStringWidth (font, title);
    const auto titleArea = juce::Rectangle<float> (layout::panelCentreX - textWidth * 0.5f - 12.0f,
                                                   layout::titleTop,
                                                   textWidth + 24.0f,
                                                   layout::titleHeight);
    const auto lineY = layout::titleTop + layout::titleHeight * 0.52f;

    // Fine amber pinstripes flanking the title, fading out towards the knobs.
    const auto gap = textWidth * 0.5f + 24.0f;
    const auto length = 138.0f;

    {
        const auto leftX0 = layout::panelCentreX - gap - length;
        const auto leftX1 = layout::panelCentreX - gap;
        juce::ColourGradient leftLine (juce::Colour (0x00e7b45c), leftX0, lineY,
                                       juce::Colour (0xbbe7b45c), leftX1, lineY, false);
        leftLine.addColour (0.55, juce::Colour (0x55d8a44e));
        g.setGradientFill (leftLine);
        g.fillRect (leftX0, lineY - 0.6f, length, 1.2f);

        const auto rightX0 = layout::panelCentreX + gap;
        const auto rightX1 = rightX0 + length;
        juce::ColourGradient rightLine (juce::Colour (0xbbe7b45c), rightX0, lineY,
                                        juce::Colour (0x00e7b45c), rightX1, lineY, false);
        rightLine.addColour (0.45, juce::Colour (0x55d8a44e));
        g.setGradientFill (rightLine);
        g.fillRect (rightX0, lineY - 0.6f, length, 1.2f);

        // Tiny diamonds terminate the pinstripes next to the lettering.
        for (float x : { leftX1 + 5.0f, rightX0 - 5.0f })
        {
            juce::Path diamond;
            diamond.addQuadrilateral (x, lineY - 2.4f, x + 2.4f, lineY, x, lineY + 2.4f, x - 2.4f, lineY);
            g.setColour (colour::accentAmber.withAlpha (0.9f));
            g.fillPath (diamond);
        }
    }

    g.setFont (font);
    g.setColour (juce::Colours::black.withAlpha (0.88f));
    g.drawText (title, titleArea.translated (0.0f, 1.4f), juce::Justification::centred, false);

    g.setColour (colour::titleIvory);
    g.drawText (title, titleArea, juce::Justification::centred, false);
}

void MainPanel::drawLegends (juce::Graphics& g) const
{
    auto legendArea = [this] (float centreX)
    {
        const auto width = juce::jmax (legendWidth, 164.0f);
        return juce::Rectangle<float> (centreX - width * 0.5f, layout::labelTop,
                                       width, layout::labelHeight);
    };

    for (size_t i = 0; i < knobs.size(); ++i)
        drawLabel (g, knobLegends[i], legendArea (layout::knobCentres[i]),
                   legendFontSize, colour::labelWhite, legendTracking);

    drawLabel (g, "BRIGHT", legendArea (layout::brightSwitchX),
               legendFontSize, colour::labelWhite, legendTracking);
    drawLabel (g, "BYPASS", legendArea (layout::bypassSwitchX),
               legendFontSize, colour::labelWhite, legendTracking);

    const auto accentLegend = colour::labelWhite.withAlpha (0.86f);

    drawLabel (g, "POWER", legendArea (layout::lampCentreX),
               secondaryLegendFontSize, accentLegend, 0.10f);
    drawLabel (g, "INPUT", legendArea (layout::inputJackX),
               secondaryLegendFontSize, accentLegend, 0.10f);
}
} // namespace latete::ui
