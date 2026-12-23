#pragma once

#include "Parameters.h"
#include "dsp/AmpEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace latete
{
//==============================================================================
class LaTeteAudioProcessor : public juce::AudioProcessor
{
public:
    LaTeteAudioProcessor();
    ~LaTeteAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>& buffer,
                       juce::MidiBuffer& midiMessages) override;

    using juce::AudioProcessor::processBlock;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==========================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    /** Exposes the front-panel Activate/Bypass switch as the host bypass parameter. */
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept       { return apvts; }
    const juce::AudioProcessorValueTreeState& getValueTreeState() const noexcept { return apvts; }

    dsp::AmpEngine& getEngine() noexcept                                   { return engine; }
    const dsp::AmpEngine& getEngine() const noexcept                       { return engine; }

private:
    struct RawPointers
    {
        std::atomic<float>* inputVolume  = nullptr;
        std::atomic<float>* gain         = nullptr;
        std::atomic<float>* bass         = nullptr;
        std::atomic<float>* middle       = nullptr;
        std::atomic<float>* treble       = nullptr;
        std::atomic<float>* contour      = nullptr;
        std::atomic<float>* master       = nullptr;
        std::atomic<float>* outputVolume = nullptr;
        std::atomic<float>* bright       = nullptr;
        std::atomic<float>* bypass       = nullptr;
        PedalboardParameters::RawPointers pedalboard;
    };

    void cacheRawParameterPointers();
    dsp::AmpParams readEngineParams() const;

    juce::AudioProcessorValueTreeState apvts;
    dsp::AmpEngine engine;
    RawPointers raw;
    juce::RangedAudioParameter* bypassParameter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaTeteAudioProcessor)
};
} // namespace latete
