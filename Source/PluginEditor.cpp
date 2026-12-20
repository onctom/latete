#include "PluginEditor.h"

namespace latete
{
LaTeteAudioProcessorEditor::LaTeteAudioProcessorEditor (LaTeteAudioProcessor& processorToControl)
    : AudioProcessorEditor (&processorToControl),
      processorRef (processorToControl),
      mainPanel (processorToControl),
      tooltipWindow (this, 650)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);

    addAndMakeVisible (mainPanel);

    setResizable (true, true);
    setResizeLimits (minimumWidth, minimumHeight, maximumWidth, maximumHeight);

    if (auto* editorConstrainer = getConstrainer())
        editorConstrainer->setFixedAspectRatio (static_cast<double> (preferredWidth)
                                                / static_cast<double> (preferredHeight));

    setSize (preferredWidth, preferredHeight);
}

LaTeteAudioProcessorEditor::~LaTeteAudioProcessorEditor() = default;

void LaTeteAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff090807));
}

void LaTeteAudioProcessorEditor::resized()
{
    const auto width = static_cast<float> (getWidth());
    const auto height = static_cast<float> (getHeight());

    const auto scale = juce::jmin (width / static_cast<float> (preferredWidth),
                                   height / static_cast<float> (preferredHeight));
    const auto offsetX = (width - static_cast<float> (preferredWidth) * scale) * 0.5f;
    const auto offsetY = (height - static_cast<float> (preferredHeight) * scale) * 0.5f;

    mainPanel.setBounds (0, 0, preferredWidth, preferredHeight);
    mainPanel.setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
}
} // namespace latete
