#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace latete::ui
{
//==============================================================================
/** A tactile brass-on-black rotary control drawn entirely with vector graphics.

    The component is a juce::Slider so it supports vertical drag, mouse-wheel,
    host automation and keyboard accessibility through SliderAttachment.
*/
class Knob : public juce::Slider
{
public:
    Knob (const juce::String& displayName,
          double defaultValue,
          std::function<juce::String (float)> valueFormatter,
          float visualScale = 1.0f);

    void paint (juce::Graphics& g) override;
    juce::String getTooltip() override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    void drawTicks (juce::Graphics& g, juce::Point<float> centre, float proportion, bool hot) const;
    void drawBody (juce::Graphics& g, juce::Point<float> centre, bool hot) const;
    void drawPointer (juce::Graphics& g, juce::Point<float> centre, float proportion) const;

    juce::String displayName;
    std::function<juce::String (float)> formatValue;
    float drawScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};
} // namespace latete::ui
