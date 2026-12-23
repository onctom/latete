#pragma once

#include "Knob.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <atomic>
#include <functional>
#include <memory>

namespace latete::ui
{
//==============================================================================
/** Round chrome stomp switch used on each pedalboard pedal.

    Derived from ToggleButton so a ButtonAttachment drives the matching
    pedal-engage parameter directly.
*/
class PedalFootswitch : public juce::ToggleButton
{
public:
    PedalFootswitch (const juce::String& displayName,
                     std::function<juce::String (bool)> stateFormatter);

    void paint (juce::Graphics& g) override;
    juce::String getTooltip() override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    juce::String displayName;
    std::function<juce::String (bool)> formatState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalFootswitch)
};

//==============================================================================
/** Overlay panel showing the four pre-amp pedals.

    The embedded cleaned photograph provides the board and pedal shells; twelve
    live 3D knobs, four chrome footswitches and four status LEDs are placed over
    the photographed control positions.  Knob legends, pedal names and the
    pre-amp flow readout are painted in the same white condensed type as the
    amplifier front panel. */
class PedalboardPanel : public juce::Component,
                        private juce::AudioProcessorValueTreeState::Listener,
                        private juce::AsyncUpdater
{
public:
    static constexpr int numPedals = 4;
    static constexpr int knobsPerPedal = 3;
    static constexpr int designWidth = 1344;
    static constexpr int designHeight = 756;
    static constexpr float shadowMargin = 16.0f;

    explicit PedalboardPanel (juce::AudioProcessorValueTreeState& stateToUse);
    ~PedalboardPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    Knob& getKnob (int pedal, int knob);
    PedalFootswitch& getFootswitch (int pedal);

    /** True while the pedal's engage parameter is on (for the status LED). */
    bool isPedalEngaged (int pedal) const noexcept;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    juce::Rectangle<float> contentBounds() const;
    juce::Point<float> toPanel (juce::Point<float> imagePoint) const;
    void drawLed (juce::Graphics& g, int pedal) const;
    void drawPedalText (juce::Graphics& g, int pedal) const;

    juce::AudioProcessorValueTreeState& state;

    std::array<std::array<std::unique_ptr<Knob>, knobsPerPedal>, numPedals> knobs;
    std::array<std::unique_ptr<PedalFootswitch>, numPedals> footswitches;

    std::array<std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, knobsPerPedal>, numPedals> knobAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, numPedals> switchAttachments;
    std::array<std::atomic<bool>, numPedals> pedalEnabled {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalboardPanel)
};
} // namespace latete::ui
