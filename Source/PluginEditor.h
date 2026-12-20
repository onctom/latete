#pragma once

#include "PluginProcessor.h"
#include "ui/MainPanel.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace latete
{
//==============================================================================
/** Resizable 16:9 editor that scales the complete amp front panel as one piece. */
class LaTeteAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LaTeteAudioProcessorEditor (LaTeteAudioProcessor& processorToControl);
    ~LaTeteAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int preferredWidth = ui::layout::designWidth;
    static constexpr int preferredHeight = ui::layout::designHeight;
    static constexpr int minimumWidth = 806;
    static constexpr int minimumHeight = 453;
    static constexpr int maximumWidth = 2016;
    static constexpr int maximumHeight = 1134;

    LaTeteAudioProcessor& processorRef;
    ui::MainPanel mainPanel;
    juce::TooltipWindow tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaTeteAudioProcessorEditor)
};
} // namespace latete
