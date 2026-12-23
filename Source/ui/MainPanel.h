#pragma once

#include "PluginProcessor.h"
#include "ui/Knob.h"
#include "ui/Lamp.h"
#include "ui/PedalboardButton.h"
#include "ui/PedalboardPanel.h"
#include "ui/ToggleSwitch.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

namespace latete::ui
{
//==============================================================================
/** The complete amp front panel.

    The embedded skin fills the component; the title, white legends and brand
    mark are painted directly on top, and the live 3D controls are child
    components positioned exactly over the control strip.
*/
class MainPanel : public juce::Component,
                  private juce::AudioProcessorValueTreeState::Listener,
                  private juce::AsyncUpdater
{
public:
    explicit MainPanel (LaTeteAudioProcessor& processorToControl);
    ~MainPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    /** Exposed for headless preview and test helpers. */
    PedalboardButton& getPedalboardButton() noexcept { return *pedalboardButton; }
    PedalboardPanel& getPedalboardPanel() noexcept   { return pedalboardPanel; }

    /** Opens or closes the pedalboard overlay. */
    void setPedalboardOpen (bool shouldBeOpen);
    bool isPedalboardOpen() const noexcept { return pedalboardOpen; }

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    void updateLamp();

    void drawTitle (juce::Graphics& g) const;
    void drawLegends (juce::Graphics& g) const;

    static constexpr int numKnobs = 8;

    LaTeteAudioProcessor& processor;
    PedalboardPanel pedalboardPanel;

    std::array<std::unique_ptr<Knob>, numKnobs> knobs;
    std::unique_ptr<ToggleSwitch> brightSwitch;
    std::unique_ptr<ToggleSwitch> bypassSwitch;
    Lamp lamp;
    std::unique_ptr<PedalboardButton> pedalboardButton;
    bool pedalboardOpen = false;

    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, numKnobs> knobAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> brightAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
} // namespace latete::ui
