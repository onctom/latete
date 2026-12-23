#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace latete::ui
{
//==============================================================================
/** Design-space geometry of the 1344 x 756 skin.

    The control coordinates line up with the photographed hardware positions,
    so the custom 3D controls sit exactly where the original knobs and switches
    were on the supplied artwork.
*/
namespace layout
{
inline constexpr int designWidth = 1344;
inline constexpr int designHeight = 756;

inline constexpr float panelCentreX = 675.0f;
inline constexpr float knobCentreY = 516.5f;
inline constexpr float switchCentreY = 516.5f;
inline constexpr float lampCentreX = 1146.5f;
inline constexpr float lampCentreY = 516.0f;

inline constexpr float titleTop = 456.0f;
inline constexpr float titleHeight = 24.0f;
inline constexpr float labelTop = 549.5f;
inline constexpr float labelHeight = 16.0f;

inline constexpr float knobSize = 68.0f;
inline constexpr float switchSize = 68.0f;
inline constexpr float lampSize = 74.0f;

inline constexpr std::array<float, 8> knobCentres {
    274.5f, 357.0f, 464.0f, 547.0f, 630.5f, 713.5f, 821.5f, 904.5f
};

inline constexpr float brightSwitchX = 1006.5f;
inline constexpr float bypassSwitchX = 1075.0f;
inline constexpr float inputJackX = 195.0f;

/** Visible artwork bounds of the brand logo in the bottom-right corner. */
inline const juce::Rectangle<float> logoContent { 1212.0f, 618.0f, 116.0f, 119.0f };

/** Non-transparent bounding box inside the 1024 x 1024 onctom_logo.png. */
inline const juce::Rectangle<float> logoSampleBounds { 206.0f, 194.0f, 612.0f, 629.0f };

/** Pedalboard overlay floating over the amp cabinet. */
inline constexpr float pedalboardX = 214.0f;
inline constexpr float pedalboardY = 120.0f;
inline constexpr float pedalboardWidth = 916.0f;
inline constexpr float pedalboardHeight = 515.0f;

/** Bottom-left dock button that opens or closes the pedalboard overlay. */
inline constexpr float pedalboardButtonX = 104.0f;
inline constexpr float pedalboardButtonY = 664.0f;
inline constexpr float pedalboardButtonWidth = 244.0f;
inline constexpr float pedalboardButtonHeight = 60.0f;
} // namespace layout

//==============================================================================
namespace colour
{
inline const juce::Colour labelWhite   { 0xfff6f0e3 };
inline const juce::Colour titleIvory   { 0xfff4ead4 };
inline const juce::Colour accentAmber  { 0xffe7b45c };
inline const juce::Colour accentDim    { 0xff9a8054 };
inline const juce::Colour brassLight   { 0xfff0ddb0 };
inline const juce::Colour brassMid     { 0xffb89b61 };
inline const juce::Colour brassDark    { 0xff5e4a2a };
inline const juce::Colour inkBlack     { 0xff090807 };
} // namespace colour

//==============================================================================
/** Creates a condensed label typeface at the requested pixel height. */
juce::Font labelFont (float height, bool semiBold = true, float tracking = 0.08f);

/** Embedded, control-free version of the supplied amp photograph. */
const juce::Image& skinImage();

/** Embedded onctom_logo.png brand mark. */
const juce::Image& logoImage();

/** Embedded, control-free version of the supplied pedalboard photograph. */
const juce::Image& pedalboardImage();

/** Draws the brand mark at its designed bottom-right position. */
void drawBrandLogo (juce::Graphics& g);

/** Draws tracked white text with a subtle engraved shadow. */
void drawLabel (juce::Graphics& g,
                const juce::String& text,
                juce::Rectangle<float> area,
                float fontSize,
                juce::Colour textColour,
                float tracking = 0.09f);

} // namespace latete::ui
