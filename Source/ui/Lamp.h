#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace latete::ui
{
//==============================================================================
/** Jewel pilot lamp in a chrome bezel.

    Lit when the amp is Active, dark when the Bypass switch is down. The glow
    spills softly onto the surrounding panel so the state reads at a glance.
*/
class Lamp : public juce::Component
{
public:
    Lamp();

    void setLit (bool shouldBeLit);
    bool isLit() const noexcept { return lit; }

    void paint (juce::Graphics& g) override;

private:
    bool lit = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Lamp)
};
} // namespace latete::ui
