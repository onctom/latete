#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace latete::ui
{
//==============================================================================
/** A physical-looking chrome toggle switch mounted on a hexagonal nut.

    The component is a juce::ToggleButton so ButtonAttachment can bind it
    directly to a boolean parameter.  upWhenOn chooses whether the baton points
    up for the "on" state (Bright) or for the "off" state (Bypass, so that the
    default active state points up).
*/
class ToggleSwitch : public juce::ToggleButton
{
public:
    ToggleSwitch (const juce::String& displayName,
                  bool upWhenOn,
                  std::function<juce::String (bool)> stateFormatter);

    void paint (juce::Graphics& g) override;
    juce::String getTooltip() override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    juce::String displayName;
    bool upWhenOn = true;
    std::function<juce::String (bool)> formatState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToggleSwitch)
};
} // namespace latete::ui
