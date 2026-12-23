#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace latete::ui
{
//==============================================================================
/** Dark glass dock button that opens or closes the pedalboard overlay.

    Mirrors the LoadButton styling: a circular icon disc, a tracked uppercase
    title, a larger state line and a small amber LED that lights while the
    pedalboard is open.
*/
class PedalboardButton : public juce::Button
{
public:
    PedalboardButton();

    void setOpen (bool shouldBeOpen);
    bool isOpen() const noexcept { return open; }

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

private:
    bool open = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalboardButton)
};
} // namespace latete::ui
