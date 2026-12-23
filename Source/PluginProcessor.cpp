#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Version.h"

namespace latete
{
namespace
{
float floatValue (const std::atomic<float>* pointer, float fallback) noexcept
{
    return pointer != nullptr ? pointer->load() : fallback;
}

bool flagValue (const std::atomic<float>* pointer, bool fallback) noexcept
{
    return pointer != nullptr ? pointer->load() > 0.5f : fallback;
}
} // namespace

//==============================================================================
LaTeteAudioProcessor::LaTeteAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cacheRawParameterPointers();

    bypassParameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (ParamID::bypass));
    jassert (bypassParameter != nullptr);
}

LaTeteAudioProcessor::~LaTeteAudioProcessor() = default;

//==============================================================================
void LaTeteAudioProcessor::cacheRawParameterPointers()
{
    raw.inputVolume  = apvts.getRawParameterValue (ParamID::inputVolume);
    raw.gain         = apvts.getRawParameterValue (ParamID::gain);
    raw.bass         = apvts.getRawParameterValue (ParamID::bass);
    raw.middle       = apvts.getRawParameterValue (ParamID::middle);
    raw.treble       = apvts.getRawParameterValue (ParamID::treble);
    raw.contour      = apvts.getRawParameterValue (ParamID::contour);
    raw.master       = apvts.getRawParameterValue (ParamID::master);
    raw.outputVolume = apvts.getRawParameterValue (ParamID::outputVolume);
    raw.bright       = apvts.getRawParameterValue (ParamID::bright);
    raw.bypass       = apvts.getRawParameterValue (ParamID::bypass);
    raw.pedalboard.cache (apvts);
}

dsp::AmpParams LaTeteAudioProcessor::readEngineParams() const
{
    dsp::AmpParams params;

    params.inputGain   = Params::trimToGain (floatValue (raw.inputVolume, Defaults::inputVolume));
    params.outputGain  = Params::trimToGain (floatValue (raw.outputVolume, Defaults::outputVolume));
    params.gainKnob    = floatValue (raw.gain, Defaults::gain);
    params.bassKnob    = floatValue (raw.bass, Defaults::bass);
    params.middleKnob  = floatValue (raw.middle, Defaults::middle);
    params.trebleKnob  = floatValue (raw.treble, Defaults::treble);
    params.contourKnob = floatValue (raw.contour, Defaults::contour);
    params.masterKnob  = floatValue (raw.master, Defaults::master);
    params.bright      = flagValue (raw.bright, Defaults::bright);
    params.bypassed    = flagValue (raw.bypass, Defaults::bypass);
    params.pedals      = PedalboardParameters::toParams (raw.pedalboard);

    return params;
}

//==============================================================================
void LaTeteAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto channels = juce::jlimit (1, dsp::AmpEngine::maxChannels,
                                        juce::jmax (1, getTotalNumOutputChannels()));

    engine.prepare (sampleRate, juce::jmax (1, samplesPerBlock), channels);
    setLatencySamples (engine.getLatencySamples());
    engine.setParameters (readEngineParams());
}

void LaTeteAudioProcessor::releaseResources()
{
    engine.reset();
}

bool LaTeteAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
           || input == juce::AudioChannelSet::stereo();
}

//==============================================================================
void LaTeteAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = totalInputChannels; channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);

    engine.setParameters (readEngineParams());
    engine.process (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* LaTeteAudioProcessor::createEditor()
{
    return new LaTeteAudioProcessorEditor (*this);
}

bool LaTeteAudioProcessor::hasEditor() const                  { return true; }
const juce::String LaTeteAudioProcessor::getName() const      { return productName; }
bool LaTeteAudioProcessor::acceptsMidi() const                { return false; }
bool LaTeteAudioProcessor::producesMidi() const               { return false; }
bool LaTeteAudioProcessor::isMidiEffect() const               { return false; }
double LaTeteAudioProcessor::getTailLengthSeconds() const     { return 5.0; }

int LaTeteAudioProcessor::getNumPrograms()                    { return 1; }
int LaTeteAudioProcessor::getCurrentProgram()                 { return 0; }
void LaTeteAudioProcessor::setCurrentProgram (int)            {}
const juce::String LaTeteAudioProcessor::getProgramName (int) { return "Init"; }
void LaTeteAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void LaTeteAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("pluginVersion", versionString, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LaTeteAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* LaTeteAudioProcessor::getBypassParameter() const
{
    return bypassParameter;
}
} // namespace latete

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new latete::LaTeteAudioProcessor();
}
