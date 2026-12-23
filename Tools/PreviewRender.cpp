#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <iostream>

//==============================================================================
/** Renders the complete editor to a PNG without opening a window.

    Usage: LaTetePreview [output.png] [scale] [--bypass] [--bright] [--hot]
                         [--pedals] [--engaged]
*/
int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    auto outputPath = juce::String ("latete-preview.png");
    auto scale = 1.5f;
    auto showBypass = false;
    auto showBright = false;
    auto showHot = false;
    auto showPedals = false;
    auto engagePedals = false;
    auto positionalCount = 0;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String argument (argv[i]);

        if (argument == "--bypass")
            showBypass = true;
        else if (argument == "--bright")
            showBright = true;
        else if (argument == "--hot")
            showHot = true;
        else if (argument == "--pedals")
            showPedals = true;
        else if (argument == "--engaged")
            engagePedals = true;
        else if (positionalCount == 0)
        {
            outputPath = argument;
            ++positionalCount;
        }
        else if (positionalCount == 1)
        {
            scale = argument.getFloatValue();
            ++positionalCount;
        }
    }

    const auto workingDirectory = juce::File::getCurrentWorkingDirectory();
    const auto output = workingDirectory.getChildFile (outputPath);
    scale = juce::jlimit (0.5f, 3.0f, scale);

    latete::LaTeteAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();

    auto setParameter = [&state] (const char* id, float plainValue)
    {
        if (auto* parameter = state.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    };

    if (showHot)
    {
        // Classic rock crunch showcase: pushed gain, a touch of scoop and
        // extra bite from the Bright capacitor.
        setParameter (latete::ParamID::inputVolume, 5.0f);
        setParameter (latete::ParamID::gain, 8.3f);
        setParameter (latete::ParamID::bass, 6.2f);
        setParameter (latete::ParamID::middle, 4.8f);
        setParameter (latete::ParamID::treble, 6.3f);
        setParameter (latete::ParamID::contour, 4.5f);
        setParameter (latete::ParamID::master, 5.4f);
        setParameter (latete::ParamID::outputVolume, 4.6f);
        setParameter (latete::ParamID::bright, 1.0f);
    }
    else if (showBright)
    {
        setParameter (latete::ParamID::bright, 1.0f);
        setParameter (latete::ParamID::gain, 6.0f);
        setParameter (latete::ParamID::treble, 6.0f);
    }

    setParameter (latete::ParamID::bypass, showBypass ? 1.0f : 0.0f);

    if (showPedals || engagePedals)
    {
        // Showcase the four-pedal board with a musical spread of knob
        // positions; --engaged engages every pedal as well.
        setParameter (latete::ParamID::compLevel, 5.8f);
        setParameter (latete::ParamID::compSens, 6.4f);
        setParameter (latete::ParamID::compAttack, 3.8f);
        setParameter (latete::ParamID::driveGain, 6.4f);
        setParameter (latete::ParamID::driveTone, 5.4f);
        setParameter (latete::ParamID::driveLevel, 4.8f);
        setParameter (latete::ParamID::modRate, 4.4f);
        setParameter (latete::ParamID::modDepth, 6.2f);
        setParameter (latete::ParamID::modMix, 5.5f);
        setParameter (latete::ParamID::delayTime, 5.9f);
        setParameter (latete::ParamID::delayReverb, 6.1f);
        setParameter (latete::ParamID::delayMix, 5.2f);
    }

    if (engagePedals)
    {
        setParameter (latete::ParamID::compEnabled, 1.0f);
        setParameter (latete::ParamID::driveEnabled, 1.0f);
        setParameter (latete::ParamID::modEnabled, 1.0f);
        setParameter (latete::ParamID::delayEnabled, 1.0f);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Could not create the editor\n";
        return 1;
    }

    editor->setSize (latete::ui::layout::designWidth, latete::ui::layout::designHeight);

    if (showPedals || engagePedals)
    {
        for (int i = 0; i < editor->getNumChildComponents(); ++i)
        {
            if (auto* panel = dynamic_cast<latete::ui::MainPanel*> (editor->getChildComponent (i)))
            {
                panel->setPedalboardOpen (true);
                break;
            }
        }
    }

    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
        messageManager->runDispatchLoopUntil (80);

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);

    output.getParentDirectory().createDirectory();
    output.deleteFile();

    juce::FileOutputStream stream (output);

    if (! stream.openedOk())
    {
        std::cerr << "Could not open " << output.getFullPathName() << " for writing\n";
        return 1;
    }

    juce::PNGImageFormat png;

    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "Could not encode the PNG\n";
        return 1;
    }

    std::cout << "Wrote " << output.getFullPathName()
              << " (" << image.getWidth() << " x " << image.getHeight() << ")\n";

    return 0;
}
