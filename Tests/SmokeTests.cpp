#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"
#include "dsp/AmpEngine.h"
#include "ui/Theme.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <vector>

namespace
{
int currentTestFailures = 0;

void reportFailure (const char* expression, const char* file, int line, const juce::String& detail = {})
{
    ++currentTestFailures;
    std::cerr << "  FAIL " << file << ":" << line << "  " << expression;

    if (detail.isNotEmpty())
        std::cerr << "  [" << detail << "]";

    std::cerr << "\n";
}

#define CHECK(expression) \
    do { if (! (expression)) reportFailure (#expression, __FILE__, __LINE__); } while (false)

#define CHECK_NEAR(actual, expected, tolerance) \
    do { \
        const auto actualValue_ = static_cast<double> (actual); \
        const auto expectedValue_ = static_cast<double> (expected); \
        if (! (std::abs (actualValue_ - expectedValue_) <= static_cast<double> (tolerance))) \
            reportFailure (#actual " ~= " #expected, __FILE__, __LINE__, \
                           juce::String (actualValue_, 6) + " vs " + juce::String (expectedValue_, 6)); \
    } while (false)

constexpr double kPi = juce::MathConstants<double>::pi;

//==============================================================================
juce::RangedAudioParameter* parameterFor (juce::AudioProcessorValueTreeState& state, const char* id)
{
    return dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (id));
}

void setPlainValue (juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    if (auto* parameter = parameterFor (state, id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float plainValue (juce::AudioProcessorValueTreeState& state, const char* id)
{
    if (auto* parameter = parameterFor (state, id))
        return parameter->convertFrom0to1 (parameter->getValue());

    return std::numeric_limits<float>::quiet_NaN();
}

latete::dsp::AmpParams makeEngineParams()
{
    latete::dsp::AmpParams params;
    params.inputGain   = 1.0f;
    params.outputGain  = 1.0f;
    params.gainKnob    = latete::Defaults::gain;
    params.bassKnob    = latete::Defaults::bass;
    params.middleKnob  = latete::Defaults::middle;
    params.trebleKnob  = latete::Defaults::treble;
    params.contourKnob = latete::Defaults::contour;
    params.masterKnob  = latete::Defaults::master;
    params.bright      = latete::Defaults::bright;
    params.bypassed    = latete::Defaults::bypass;
    return params;
}

/** Renders a sine tone through a fresh engine in fixed-size blocks. */
juce::AudioBuffer<float> renderSine (const latete::dsp::AmpParams& params,
                                     double sampleRate,
                                     double frequency,
                                     float amplitude,
                                     int numSamples,
                                     int blockSize = 480,
                                     int channels = 1)
{
    latete::dsp::AmpEngine engine;
    engine.prepare (sampleRate, blockSize, channels);
    engine.setParameters (params);

    juce::AudioBuffer<float> output (channels, numSamples);
    output.clear();

    juce::AudioBuffer<float> block (channels, blockSize);

    for (int start = 0; start < numSamples; start += blockSize)
    {
        const auto count = juce::jmin (blockSize, numSamples - start);
        block.setSize (channels, count, false, false, true);

        for (int channel = 0; channel < channels; ++channel)
        {
            for (int i = 0; i < count; ++i)
            {
                const auto phase = 2.0 * kPi * frequency
                                   * static_cast<double> (start + i) / sampleRate;
                block.setSample (channel, i, amplitude * static_cast<float> (std::sin (phase)));
            }
        }

        engine.process (block);

        for (int channel = 0; channel < channels; ++channel)
            output.copyFrom (channel, start, block, channel, 0, count);
    }

    return output;
}

struct ToneStats
{
    float peak = 0.0f;
    float rms = 0.0f;
    float dc = 0.0f;
    float thd = 0.0f;          // ratio, e.g. 0.05 = 5 %
    float fundamental = 0.0f;
    float hardFraction = 0.0f; // share of samples pinned close to full scale
};

/** Measures peak, RMS and total harmonic distortion over a steady window that
    holds an integer number of fundamental cycles. */
ToneStats analyseTone (const juce::AudioBuffer<float>& buffer,
                       double sampleRate,
                       double frequency,
                       int startSample,
                       int numSamples)
{
    ToneStats stats;
    const auto total = buffer.getNumSamples();
    const auto first = juce::jmax (0, startSample);
    const auto last = juce::jmin (total, startSample + numSamples);
    const auto count = last - first;

    if (count <= 0)
        return stats;

    double sumSq = 0.0;
    double sum = 0.0;
    int pinned = 0;

    for (int i = first; i < last; ++i)
    {
        const auto x = static_cast<double> (buffer.getSample (0, i));
        sum += x;
        sumSq += x * x;
        stats.peak = juce::jmax (stats.peak, static_cast<float> (std::abs (x)));

        // Samples sitting flat against the 0.97 safety ceiling.
        if (std::abs (x) > 0.9695)
            ++pinned;
    }

    stats.dc = static_cast<float> (sum / count);
    stats.rms = static_cast<float> (std::sqrt (sumSq / count));
    stats.hardFraction = static_cast<float> (pinned) / static_cast<float> (count);

    auto harmonicAmplitude = [&] (int harmonic)
    {
        const auto omega = 2.0 * kPi * frequency * static_cast<double> (harmonic) / sampleRate;
        double re = 0.0;
        double im = 0.0;

        for (int i = first; i < last; ++i)
        {
            const auto x = static_cast<double> (buffer.getSample (0, i));
            const auto phase = omega * static_cast<double> (i);
            re += x * std::cos (phase);
            im += x * std::sin (phase);
        }

        return 2.0 * std::sqrt (re * re + im * im) / static_cast<double> (count);
    };

    const auto h1 = harmonicAmplitude (1);
    double harmonicsSq = 0.0;

    for (int harmonic = 2; harmonic <= 12; ++harmonic)
    {
        const auto amplitude = harmonicAmplitude (harmonic);
        harmonicsSq += amplitude * amplitude;
    }

    stats.fundamental = static_cast<float> (h1);
    stats.thd = h1 > 1.0e-9 ? static_cast<float> (std::sqrt (harmonicsSq) / h1) : 0.0f;
    return stats;
}

float steadyRms (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples = -1)
{
    const auto first = juce::jmax (0, startSample);
    const auto last = numSamples < 0 ? buffer.getNumSamples()
                                     : juce::jmin (buffer.getNumSamples(), startSample + numSamples);
    double sum = 0.0;

    for (int i = first; i < last; ++i)
    {
        const auto x = static_cast<double> (buffer.getSample (0, i));
        sum += x * x;
    }

    return last > first ? static_cast<float> (std::sqrt (sum / static_cast<double> (last - first))) : 0.0f;
}

double toDb (double linear)
{
    return 20.0 * std::log10 (std::max (linear, 1.0e-9));
}

/** RMS of a low-level test tone for the given engine parameters. */
float toneRms (const latete::dsp::AmpParams& params, double sampleRate, double frequency)
{
    constexpr int numSamples = 28800; // 0.6 s
    const auto buffer = renderSine (params, sampleRate, frequency, 0.04f, numSamples, 480);
    return steadyRms (buffer, numSamples / 2);
}

/** RMS change in dB when a control is moved away from its default. */
float levelChangeDb (latete::dsp::AmpParams changed, double frequency)
{
    auto reference = makeEngineParams();
    reference.gainKnob = 1.5f;
    changed.gainKnob = 1.5f;
    changed.inputGain = 1.0f;
    changed.outputGain = 1.0f;

    const auto referenceRms = toneRms (reference, 48000.0, frequency);
    const auto changedRms = toneRms (changed, 48000.0, frequency);
    return static_cast<float> (toDb (changedRms / referenceRms));
}

//==============================================================================
void testParametersAndMetadata()
{
    latete::LaTeteAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    CHECK (processor.getName() == "LaTete");
    CHECK (processor.hasEditor());
    CHECK (! processor.acceptsMidi());
    CHECK (! processor.producesMidi());
    CHECK (! processor.isMidiEffect());
    CHECK (processor.getNumPrograms() == 1);
    CHECK (processor.getTailLengthSeconds() > 0.0);

    const std::vector<juce::String> expectedIds {
        latete::ParamID::inputVolume, latete::ParamID::gain, latete::ParamID::bass,
        latete::ParamID::middle, latete::ParamID::treble, latete::ParamID::contour,
        latete::ParamID::master, latete::ParamID::outputVolume, latete::ParamID::bright,
        latete::ParamID::bypass
    };

    CHECK (processor.getParameters().size() == static_cast<int> (expectedIds.size()));

    for (const auto& id : expectedIds)
    {
        auto* parameter = parameterFor (state, id.toRawUTF8());
        CHECK (parameter != nullptr);

        if (parameter != nullptr)
            CHECK (parameter->getParameterID() == id);
    }

    auto* input = parameterFor (state, latete::ParamID::inputVolume);
    auto* gain = parameterFor (state, latete::ParamID::gain);
    auto* bass = parameterFor (state, latete::ParamID::bass);
    auto* middle = parameterFor (state, latete::ParamID::middle);
    auto* treble = parameterFor (state, latete::ParamID::treble);
    auto* contour = parameterFor (state, latete::ParamID::contour);
    auto* master = parameterFor (state, latete::ParamID::master);
    auto* output = parameterFor (state, latete::ParamID::outputVolume);
    auto* bright = parameterFor (state, latete::ParamID::bright);
    auto* bypass = parameterFor (state, latete::ParamID::bypass);

    CHECK (input != nullptr && input->getName (64) == "Input Volume");
    CHECK (gain != nullptr && gain->getName (64) == "Gain");
    CHECK (bass != nullptr && bass->getName (64) == "Bass");
    CHECK (middle != nullptr && middle->getName (64) == "Middle");
    CHECK (treble != nullptr && treble->getName (64) == "Treble");
    CHECK (contour != nullptr && contour->getName (64) == "Contour");
    CHECK (master != nullptr && master->getName (64) == "Master");
    CHECK (output != nullptr && output->getName (64) == "Output Volume");
    CHECK (bright != nullptr && bright->getName (64) == "Bright Boost");
    CHECK (bypass != nullptr && bypass->getName (64) == "Bypass");

    // Front-panel order matches the physical layout, left to right.
    CHECK (input != nullptr && gain != nullptr && input->getParameterIndex() < gain->getParameterIndex());
    CHECK (master != nullptr && output != nullptr && master->getParameterIndex() < output->getParameterIndex());
    CHECK (output != nullptr && bright != nullptr && output->getParameterIndex() < bright->getParameterIndex());
    CHECK (bright != nullptr && bypass != nullptr && bright->getParameterIndex() < bypass->getParameterIndex());

    CHECK_NEAR (plainValue (state, latete::ParamID::inputVolume), latete::Defaults::inputVolume, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::gain), latete::Defaults::gain, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::bass), latete::Defaults::bass, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::middle), latete::Defaults::middle, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::treble), latete::Defaults::treble, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::contour), latete::Defaults::contour, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::master), latete::Defaults::master, 1.0e-4);
    CHECK_NEAR (plainValue (state, latete::ParamID::outputVolume), latete::Defaults::outputVolume, 1.0e-4);
    CHECK (plainValue (state, latete::ParamID::bright) < 0.5f);
    CHECK (plainValue (state, latete::ParamID::bypass) < 0.5f);

    // Neutral input/output trims: mute at 0, -24..0 dB below centre, 0..+12 dB above.
    CHECK_NEAR (latete::Params::trimToGain (0.0f), 0.0f, 1.0e-7);
    CHECK_NEAR (latete::Params::trimToGain (5.0f), 1.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::trimToGain (2.5f), latete::Params::dbToGain (-12.0f), 1.0e-5);
    CHECK_NEAR (latete::Params::trimToGain (10.0f), latete::Params::dbToGain (12.0f), 1.0e-4);
    CHECK (latete::Params::trimToGain (6.0f) > latete::Params::trimToGain (4.0f));

    // Gain drive: 0..30 dB with a musical taper.
    CHECK_NEAR (latete::Params::driveToDb (0.0f), 0.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::driveToDb (10.0f), 30.0f, 1.0e-4);
    CHECK_NEAR (latete::Params::driveToDb (5.0f), 30.0f * std::pow (0.5f, 1.25f), 1.0e-3);
    CHECK (latete::Params::driveToLinear (7.0f) > latete::Params::driveToLinear (5.0f));

    // Master: mute, -60..0 dB below centre, 0..+9 dB above.
    CHECK_NEAR (latete::Params::masterToGain (0.0f), 0.0f, 1.0e-7);
    CHECK_NEAR (latete::Params::masterToGain (2.5f), latete::Params::dbToGain (-30.0f), 1.0e-4);
    CHECK_NEAR (latete::Params::masterToGain (5.0f), 1.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::masterToGain (10.0f), latete::Params::dbToGain (9.0f), 1.0e-4);

    // Tone stack ranges.
    CHECK_NEAR (latete::Params::bassToDb (5.0f), 0.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::bassToDb (10.0f), 9.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::bassToDb (0.0f), -9.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::middleToDb (5.0f), 0.0f, 1.0e-5);
    CHECK_NEAR (latete::Params::middleToDb (10.0f), 8.5f, 1.0e-5);
    CHECK_NEAR (latete::Params::middleToDb (0.0f), -8.5f, 1.0e-5);
    CHECK_NEAR (latete::Params::trebleToDb (5.0f), 0.7f, 1.0e-5);
    CHECK_NEAR (latete::Params::trebleToDb (10.0f), 8.7f, 1.0e-5);
    CHECK_NEAR (latete::Params::trebleToDb (0.0f), -7.3f, 1.0e-5);
    CHECK_NEAR (latete::Params::contourToAmount (0.0f), 0.0f, 1.0e-6);
    CHECK_NEAR (latete::Params::contourToAmount (10.0f), 1.0f, 1.0e-6);

    // Display formatting and parsing.
    CHECK (latete::Params::formatTrimDb (5.0f) == "0.0 dB");
    CHECK (latete::Params::formatTrimDb (7.5f) == "+6.0 dB");
    CHECK (latete::Params::formatTrimDb (10.0f) == "+12.0 dB");
    CHECK (latete::Params::formatTrimDb (2.5f) == "-12.0 dB");
    CHECK (latete::Params::formatTrimDb (0.0f) == "-inf dB");
    CHECK (latete::Params::formatUnitValue (6.27f) == "6.3");
    CHECK (latete::Params::formatBright (false) == "Off");
    CHECK (latete::Params::formatBright (true) == "On");
    CHECK (latete::Params::formatBypass (false) == "Active");
    CHECK (latete::Params::formatBypass (true) == "Bypassed");

    CHECK_NEAR (latete::Params::parseTrimDb ("+6.0 dB"), 7.5f, 1.0e-2);
    CHECK_NEAR (latete::Params::parseTrimDb ("-12.0 dB"), 2.5f, 1.0e-2);
    CHECK_NEAR (latete::Params::parseTrimDb ("0.0 dB"), 5.0f, 1.0e-2);
    CHECK_NEAR (latete::Params::parseTrimDb ("-inf dB"), 0.0f, 1.0e-6);
    CHECK_NEAR (latete::Params::parseTrimDb ("+99 dB"), 10.0f, 1.0e-6);

    if (input != nullptr)
    {
        CHECK (input->getText (input->convertTo0to1 (5.0f), 32) == "0.0 dB");
        CHECK (input->getText (input->convertTo0to1 (10.0f), 32) == "+12.0 dB");
    }

    if (bright != nullptr)
        CHECK (bright->getText (bright->convertTo0to1 (0.0f), 32) == "Off");

    if (bypass != nullptr)
        CHECK (bypass->getText (bypass->convertTo0to1 (0.0f), 32) == "Active");

    // The host bypass parameter is the front-panel Bypass switch itself.
    CHECK (processor.getBypassParameter() != nullptr);
    CHECK (processor.getBypassParameter() == state.getParameter (latete::ParamID::bypass));
}

void testStateRoundTrip()
{
    latete::LaTeteAudioProcessor source;
    auto& sourceState = source.getValueTreeState();

    setPlainValue (sourceState, latete::ParamID::inputVolume, 7.2f);
    setPlainValue (sourceState, latete::ParamID::gain, 8.4f);
    setPlainValue (sourceState, latete::ParamID::bass, 6.1f);
    setPlainValue (sourceState, latete::ParamID::middle, 3.3f);
    setPlainValue (sourceState, latete::ParamID::treble, 6.6f);
    setPlainValue (sourceState, latete::ParamID::contour, 4.4f);
    setPlainValue (sourceState, latete::ParamID::master, 5.9f);
    setPlainValue (sourceState, latete::ParamID::outputVolume, 2.1f);
    setPlainValue (sourceState, latete::ParamID::bright, 1.0f);
    setPlainValue (sourceState, latete::ParamID::bypass, 1.0f);

    juce::MemoryBlock blob;
    source.getStateInformation (blob);
    CHECK (blob.getSize() > 0);

    latete::LaTeteAudioProcessor restored;
    restored.setStateInformation (blob.getData(), static_cast<int> (blob.getSize()));

    auto& restoredState = restored.getValueTreeState();

    CHECK_NEAR (plainValue (restoredState, latete::ParamID::inputVolume), 7.2f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::gain), 8.4f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::bass), 6.1f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::middle), 3.3f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::treble), 6.6f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::contour), 4.4f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::master), 5.9f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::outputVolume), 2.1f, 1.0e-3);
    CHECK (plainValue (restoredState, latete::ParamID::bright) > 0.5f);
    CHECK (plainValue (restoredState, latete::ParamID::bypass) > 0.5f);

    // Garbage input must be ignored safely.
    const char junk[] = "not a valid state";
    restored.setStateInformation (junk, static_cast<int> (sizeof (junk)));
    CHECK_NEAR (plainValue (restoredState, latete::ParamID::gain), 8.4f, 1.0e-3);
}

void testBusesAndHostBypass()
{
    latete::LaTeteAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    auto makeLayout = [] (juce::AudioChannelSet input, juce::AudioChannelSet output)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (input);
        layout.outputBuses.add (output);
        return layout;
    };

    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                         juce::AudioChannelSet::mono())));
    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                         juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                            juce::AudioChannelSet::mono())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                            juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::create5point1(),
                                                            juce::AudioChannelSet::create5point1())));

    processor.prepareToPlay (48000.0, 512);

    const auto latency = processor.getLatencySamples();
    CHECK (latency > 0);
    CHECK (latency == processor.getEngine().getLatencySamples());
    CHECK_NEAR (processor.getEngine().getOversampledSampleRate(), 192000.0, 1.0e-6);

    auto* bypass = processor.getBypassParameter();
    CHECK (bypass != nullptr);

    if (bypass == nullptr)
        return;

    // 1. Bypass: the output is the latency-aligned, untouched dry signal.
    bypass->setValueNotifyingHost (1.0f);
    CHECK (state.getRawParameterValue (latete::ParamID::bypass)->load() > 0.5f);

    juce::MidiBuffer midi;
    constexpr int totalSamples = 4096;
    juce::AudioBuffer<float> buffer (2, totalSamples);
    juce::Random rng (20260101);

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < totalSamples; ++i)
            buffer.setSample (channel, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.5f);

    juce::AudioBuffer<float> original;
    original.makeCopyOf (buffer);

    // Make sure a host-supplied bypass automation has been picked up, then
    // let the short bypass crossfade finish before checking the dry path.
    setPlainValue (state, latete::ParamID::bypass, 1.0f);

    {
        juce::AudioBuffer<float> settle (2, 1024);
        settle.clear();
        processor.processBlock (settle, midi);
        processor.processBlock (settle, midi);
    }

    processor.processBlock (buffer, midi);

    auto worstDifference = 0.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < totalSamples; ++i)
        {
            const auto expected = i >= latency ? original.getSample (channel, i - latency) : 0.0f;
            worstDifference = juce::jmax (worstDifference,
                                          std::abs (buffer.getSample (channel, i) - expected));
        }
    }

    CHECK_NEAR (worstDifference, 0.0f, 1.0e-6f);

    // 2. Back to Active through the host bypass parameter: the amp colours the sound again.
    bypass->setValueNotifyingHost (0.0f);
    CHECK (state.getRawParameterValue (latete::ParamID::bypass)->load() < 0.5f);

    setPlainValue (state, latete::ParamID::bypass, 0.0f);
    setPlainValue (state, latete::ParamID::gain, 8.0f);

    // Let the 8 ms crossfade finish.
    for (int block = 0; block < 4; ++block)
    {
        juce::AudioBuffer<float> settle (2, 512);
        settle.clear();
        processor.processBlock (settle, midi);
    }

    juce::AudioBuffer<float> probe (2, 4096);

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < probe.getNumSamples(); ++i)
            probe.setSample (channel, i,
                             0.25f * std::sin (2.0 * kPi * 1000.0 * static_cast<double> (i) / 48000.0));

    juce::AudioBuffer<float> dryCopy;
    dryCopy.makeCopyOf (probe);
    processor.processBlock (probe, midi);

    const auto stats = analyseTone (probe, 48000.0, 1000.0, 1920, 1920);
    CHECK (stats.thd > 0.02f);          // clearly driven, not a clean copy
    CHECK (stats.peak < 0.9701f);

    auto dryDifference = 0.0f;
    for (int i = 2048; i < 4096; ++i)
        dryDifference = juce::jmax (dryDifference, std::abs (probe.getSample (0, i) - dryCopy.getSample (0, i)));
    CHECK (dryDifference > 0.005f);
}

void testBypassCrossfadeIsClickFree()
{
    latete::LaTeteAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto* bypass = processor.getBypassParameter();
    CHECK (bypass != nullptr);

    if (bypass == nullptr)
        return;

    constexpr double sampleRate = 48000.0;
    constexpr double frequency = 220.0;
    constexpr float amplitude = 0.15f;
    constexpr int blockSize = 256;
    const auto latency = processor.getLatencySamples();

    juce::MidiBuffer midi;
    std::vector<float> inputSamples;
    std::vector<float> outputSamples;
    inputSamples.reserve (16384);
    outputSamples.reserve (16384);

    auto runBlock = [&] (int blockStart)
    {
        juce::AudioBuffer<float> buffer (2, blockSize);

        for (int i = 0; i < blockSize; ++i)
        {
            const auto x = amplitude * static_cast<float> (
                std::sin (2.0 * kPi * frequency * static_cast<double> (blockStart + i) / sampleRate));
            buffer.setSample (0, i, x);
            buffer.setSample (1, i, x);

            if (blockStart + i < static_cast<int> (inputSamples.size()))
            {
                inputSamples[static_cast<size_t> (blockStart + i)] = x;
            }
            else
            {
                inputSamples.push_back (x);
            }
        }

        processor.processBlock (buffer, midi);

        for (int i = 0; i < blockSize; ++i)
        {
            const auto index = static_cast<size_t> (blockStart + i);

            if (index < outputSamples.size())
                outputSamples[index] = buffer.getSample (0, i);
            else
                outputSamples.push_back (buffer.getSample (0, i));
        }
    };

    int sampleCursor = 0;

    // 0.25 s of Active amp to reach a steady state.
    for (int block = 0; block < 48; ++block)
    {
        runBlock (sampleCursor);
        sampleCursor += blockSize;
    }

    const auto switchPosition = static_cast<int> (outputSamples.size());

    // Flip Bypass several times while audio keeps running.
    for (int flip = 0; flip < 4; ++flip)
    {
        bypass->setValueNotifyingHost (flip % 2 == 0 ? 1.0f : 0.0f);

        for (int block = 0; block < 6; ++block)
        {
            runBlock (sampleCursor);
            sampleCursor += blockSize;
        }
    }

    // End on Bypassed and let the crossfade finish.
    bypass->setValueNotifyingHost (1.0f);

    for (int block = 0; block < 12; ++block)
    {
        runBlock (sampleCursor);
        sampleCursor += blockSize;
    }

    // No click: adjacent sample steps stay close to the natural slope of the tone.
    auto maxStep = 0.0f;

    for (int i = switchPosition; i < static_cast<int> (outputSamples.size()); ++i)
        maxStep = juce::jmax (maxStep, std::abs (outputSamples[static_cast<size_t> (i)]
                                                 - outputSamples[static_cast<size_t> (i - 1)]));

    CHECK (maxStep < 0.08f);

    // After the final fade the output is exactly the latency-aligned dry signal.
    auto dryError = 0.0f;
    const auto tailStart = static_cast<int> (outputSamples.size()) - 512;

    for (int i = tailStart; i < static_cast<int> (outputSamples.size()); ++i)
    {
        const auto expected = i >= latency ? inputSamples[static_cast<size_t> (i - latency)] : 0.0f;
        dryError = juce::jmax (dryError, std::abs (outputSamples[static_cast<size_t> (i)] - expected));
    }

    CHECK_NEAR (dryError, 0.0f, 1.0e-5f);

    // The engine really changed the sound while Active.
    auto wetDifference = 0.0f;

    for (int i = switchPosition - 512; i < switchPosition; ++i)
    {
        const auto expected = i >= latency ? inputSamples[static_cast<size_t> (i - latency)] : 0.0f;
        wetDifference = juce::jmax (wetDifference,
                                    std::abs (outputSamples[static_cast<size_t> (i)] - expected));
    }

    CHECK (wetDifference > 0.01f);
}

void testGainRangeAndHarmonicContent()
{
    struct GainPoint
    {
        float gain;
        ToneStats stats;
    };

    std::vector<GainPoint> points;
    constexpr float inputAmplitude = 0.25f;
    constexpr double frequency = 1000.0;
    constexpr int totalSamples = 28800; // 0.6 s

    for (float gainKnob : { 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f })
    {
        auto params = makeEngineParams();
        params.gainKnob = gainKnob;

        const auto buffer = renderSine (params, 48000.0, frequency, inputAmplitude,
                                        totalSamples, 480);

        // 0.3 s steady window starting at 0.3 s = 300 cycles at 1 kHz.
        points.push_back ({ gainKnob, analyseTone (buffer, 48000.0, frequency, 14400, 14400) });
    }

    // Louder Gain pushes the output level up...
    for (size_t i = 1; i < points.size(); ++i)
        CHECK (points[i].stats.peak > points[i - 1].stats.peak);

    // ...and adds progressively more musical harmonics.
    for (size_t i = 1; i < points.size(); ++i)
        CHECK (points[i].stats.thd >= points[i - 1].stats.thd - 0.002f);

    // Clean and warm at low Gain, crunchy classic rock at high Gain, never fuzz or metal.
    CHECK (points.front().stats.thd < 0.03f);
    CHECK (points.front().stats.thd > 0.002f);
    CHECK (points[2].stats.thd < 0.10f);        // default Gain = 4 stays clear
    CHECK (points.back().stats.thd > 0.10f);    // Gain = 10 crunches
    CHECK (points.back().stats.thd < 0.45f);    // but stays musical, not buzz-saw metal

    // Nothing is hard-clipped: the waveform keeps headroom and only softly rounds off.
    for (const auto& point : points)
    {
        CHECK (point.stats.peak < 0.9701f);
        CHECK (point.stats.hardFraction < 0.01f);
        CHECK (std::abs (point.stats.dc) < 0.02f);
    }

    // A hotter input at high Gain is still controlled by the output stage and safety stage.
    auto hot = makeEngineParams();
    hot.gainKnob = 10.0f;
    const auto hotBuffer = renderSine (hot, 48000.0, 220.0, 0.5f, totalSamples, 480);
    const auto hotStats = analyseTone (hotBuffer, 48000.0, 220.0, 14400, 14400);
    CHECK (hotStats.peak < 0.9701f);
    CHECK (hotStats.thd > 0.08f);
    CHECK (hotStats.thd < 0.5f);
    CHECK (hotStats.hardFraction < 0.02f);
    std::cout << "      hot input (gain 10, 0.5 peak): peak=" << juce::String (hotStats.peak, 3)
              << " thd=" << juce::String (hotStats.thd * 100.0f, 1) << "% pinned="
              << juce::String (hotStats.hardFraction * 100.0f, 2) << "%\n";

    std::cout << "      gain sweep (peak / THD):";

    for (const auto& point : points)
        std::cout << "  g" << static_cast<int> (point.gain) << "="
                  << juce::String (point.stats.peak, 2) << "/"
                  << juce::String (point.stats.thd * 100.0f, 1) << "%";

    std::cout << "\n";
}

void testInputAndOutputTrimsAreNeutral()
{
    auto base = makeEngineParams();
    base.gainKnob = 6.0f;
    base.bassKnob = 7.0f;
    base.middleKnob = 3.5f;
    base.trebleKnob = 6.0f;
    base.contourKnob = 4.0f;
    base.bright = true;

    auto renderWithTrims = [&base] (float inputKnob, float outputKnob)
    {
        auto params = base;
        params.inputGain = latete::Params::trimToGain (inputKnob);
        params.outputGain = latete::Params::trimToGain (outputKnob);
        return renderSine (params, 48000.0, 1000.0, 0.12f, 24000, 480);
    };

    const auto reference = renderWithTrims (5.0f, 5.0f);
    const auto inputBoost = renderWithTrims (6.25f, 5.0f);  // +3 dB
    const auto outputBoost = renderWithTrims (5.0f, 6.25f); // +3 dB
    const auto bothBoost = renderWithTrims (6.25f, 6.25f);  // +6 dB
    const auto inputCut = renderWithTrims (4.375f, 5.0f);   // -3 dB
    const auto mutedInput = renderWithTrims (0.0f, 5.0f);
    const auto mutedOutput = renderWithTrims (5.0f, 0.0f);

    const auto baseRms = steadyRms (reference, 14400, 9600);
    const auto baseStats = analyseTone (reference, 48000.0, 1000.0, 14400, 9600);
    CHECK (baseRms > 0.05f);
    CHECK (baseStats.thd > 0.02f); // the amp is genuinely overdriven, so a trim-before-drive bug would show

    auto compareShape = [&baseStats, &reference] (const juce::AudioBuffer<float>& processed,
                                                  double expectedRatio, const char* label)
    {
        const auto rms = steadyRms (processed, 14400, 9600);
        const auto ratio = static_cast<double> (rms) / static_cast<double> (baseStats.rms);
        CHECK_NEAR (ratio, expectedRatio, expectedRatio * 0.003);

        const auto stats = analyseTone (processed, 48000.0, 1000.0, 14400, 9600);
        CHECK_NEAR (stats.thd, baseStats.thd, 0.0005);

        auto worst = 0.0f;

        for (int i = 14400; i < 14400 + 9600; ++i)
        {
            const auto expected = reference.getSample (0, i) * static_cast<float> (expectedRatio);
            worst = juce::jmax (worst, std::abs (processed.getSample (0, i) - expected));
        }

        CHECK (worst < 0.002f);

        if (worst >= 0.002f)
            std::cerr << "      trim shape mismatch: " << label << " worst=" << worst << "\n";
    };

    const auto plus3 = static_cast<double> (latete::Params::dbToGain (3.0f));
    const auto minus3 = static_cast<double> (latete::Params::dbToGain (-3.0f));

    compareShape (inputBoost, plus3, "input +3 dB");
    compareShape (outputBoost, plus3, "output +3 dB");
    compareShape (bothBoost, plus3 * plus3, "input + output +6 dB");
    compareShape (inputCut, minus3, "input -3 dB");

    // Zero on either trim is true silence, whichever trim is used.
    CHECK (steadyRms (mutedInput, 4800) < 1.0e-6f);
    CHECK (steadyRms (mutedOutput, 4800) < 1.0e-6f);

    // Bypass ignores the trims completely: the dry signal passes at unity.
    latete::dsp::AmpParams bypassed = base;
    bypassed.bypassed = true;
    bypassed.inputGain = latete::Params::trimToGain (10.0f);
    bypassed.outputGain = latete::Params::trimToGain (10.0f);

    latete::dsp::AmpEngine engine;
    engine.prepare (48000.0, 480, 1);
    engine.setParameters (bypassed);

    const auto latency = engine.getLatencySamples();
    juce::AudioBuffer<float> impulse (1, 2048);
    impulse.clear();
    impulse.setSample (0, 0, 0.5f);
    engine.process (impulse);

    CHECK_NEAR (impulse.getSample (0, latency), 0.5f, 1.0e-6f);

    for (int i = 0; i < 2048; ++i)
    {
        if (i != latency)
            CHECK_NEAR (impulse.getSample (0, i), 0.0f, 1.0e-6f);
    }
}

void testMasterAndLimiterSafety()
{
    constexpr double sampleRate = 48000.0;

    // Master at 0 mutes the amp.
    {
        auto params = makeEngineParams();
        params.masterKnob = 0.0f;
        const auto buffer = renderSine (params, sampleRate, 440.0, 0.4f, 14400, 480);
        CHECK (steadyRms (buffer, 4800) < 1.0e-5f);
    }

    // Turning Master up drives the output stage harder.
    float previousPeak = 0.0f;

    for (float masterKnob : { 3.0f, 5.0f, 7.0f, 10.0f })
    {
        auto params = makeEngineParams();
        params.gainKnob = 7.0f;
        params.masterKnob = masterKnob;

        const auto buffer = renderSine (params, sampleRate, 1000.0, 0.25f, 19200, 480);
        const auto stats = analyseTone (buffer, sampleRate, 1000.0, 9600, 9600);

        CHECK (stats.peak >= previousPeak - 0.002f);
        CHECK (stats.peak < 0.9701f);
        previousPeak = stats.peak;
    }

    CHECK (previousPeak > 0.5f);

    // Every control at its maximum with a hot input: the safety stage still holds
    // the output below full scale, with no NaN, no runaway DC and no hard clipping.
    {
        auto params = makeEngineParams();
        params.inputGain = latete::Params::trimToGain (10.0f);
        params.outputGain = latete::Params::trimToGain (10.0f);
        params.gainKnob = 10.0f;
        params.bassKnob = 10.0f;
        params.middleKnob = 10.0f;
        params.trebleKnob = 10.0f;
        params.contourKnob = 0.0f;
        params.masterKnob = 10.0f;
        params.bright = true;

        const auto buffer = renderSine (params, sampleRate, 1200.0, 0.95f, 28800, 480, 2);
        auto peak = 0.0f;
        auto allFinite = true;

        for (int channel = 0; channel < 2; ++channel)
        {
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const auto x = buffer.getSample (channel, i);
                allFinite = allFinite && std::isfinite (x);
                peak = juce::jmax (peak, std::abs (x));
            }
        }

        CHECK (allFinite);
        CHECK (peak <= 0.9701f);
        CHECK (peak > 0.6f);

        const auto stats = analyseTone (buffer, sampleRate, 1200.0, 14400, 14400);
        CHECK (std::abs (stats.dc) < 0.02f);
        CHECK (stats.rms > 0.2f);
    }
}

void testToneStackContourAndBright()
{
    // All measurements are paired against the flat-ish reference at the same
    // frequency, at low drive so the tone filters dominate.
    auto modified = [] (std::function<void (latete::dsp::AmpParams&)> change)
    {
        auto params = makeEngineParams();
        change (params);
        return params;
    };

    // Bass: big low-end lift at 100 Hz, almost nothing at 3.2 kHz.
    CHECK (levelChangeDb (modified ([] (auto& p) { p.bassKnob = 10.0f; }), 100.0) > 2.5f);
    CHECK (std::abs (levelChangeDb (modified ([] (auto& p) { p.bassKnob = 10.0f; }), 3200.0)) < 0.9f);
    CHECK (levelChangeDb (modified ([] (auto& p) { p.bassKnob = 0.0f; }), 100.0) < -2.5f);

    // Middle: focused 700 Hz lift that leaves the lows alone.
    CHECK (levelChangeDb (modified ([] (auto& p) { p.middleKnob = 10.0f; }), 700.0) > 4.5f);
    CHECK (std::abs (levelChangeDb (modified ([] (auto& p) { p.middleKnob = 10.0f; }), 100.0)) < 1.0f);
    CHECK (levelChangeDb (modified ([] (auto& p) { p.middleKnob = 0.0f; }), 700.0) < -4.5f);

    // Treble: presence shelf at 3.2 kHz without muddying the bass.
    CHECK (levelChangeDb (modified ([] (auto& p) { p.trebleKnob = 10.0f; }), 3200.0) > 2.5f);
    CHECK (std::abs (levelChangeDb (modified ([] (auto& p) { p.trebleKnob = 10.0f; }), 100.0)) < 1.0f);
    CHECK (levelChangeDb (modified ([] (auto& p) { p.trebleKnob = 0.0f; }), 3200.0) < -2.5f);

    // Contour: broad mid scoop around 600 Hz with a touch of low/high compensation.
    const auto contourScoop = levelChangeDb (modified ([] (auto& p) { p.contourKnob = 8.0f; }), 600.0);
    const auto contourLow = levelChangeDb (modified ([] (auto& p) { p.contourKnob = 8.0f; }), 100.0);
    CHECK (contourScoop < -3.0f);
    CHECK (contourScoop > -11.0f);
    CHECK (contourLow > -0.5f);
    CHECK (std::abs (levelChangeDb (modified ([] (auto& p) { p.contourKnob = 0.0f; }), 600.0)) < 4.0f);

    // Bright: top-end shelf around 2.4 kHz that stays clean in the lows.
    const auto brightHigh = levelChangeDb (modified ([] (auto& p) { p.bright = true; }), 2400.0);
    const auto brightLow = levelChangeDb (modified ([] (auto& p) { p.bright = true; }), 100.0);
    CHECK (brightHigh > 1.3f);
    CHECK (brightHigh < 4.5f);
    CHECK (std::abs (brightLow) < 0.6f);

    // Speaker / cabinet voicing at the default setting relative to 1 kHz:
    // warm low end, slightly scooped low-mids, vocal presence, smooth top roll-off.
    auto flat = makeEngineParams();
    flat.gainKnob = 1.5f;
    const auto rms1k = toneRms (flat, 48000.0, 1000.0);

    auto responseDb = [&] (double frequency)
    {
        return toDb (toneRms (flat, 48000.0, frequency) / rms1k);
    };

    std::cout << "      cab voicing vs 1 kHz:";

    for (double frequency : { 82.0, 100.0, 400.0, 2000.0, 4000.0, 6000.0, 10000.0 })
        std::cout << "  " << static_cast<int> (frequency) << "Hz="
                  << juce::String (static_cast<float> (responseDb (frequency)), 1) << "dB";

    std::cout << "\n";

    CHECK (responseDb (100.0) > 0.5);
    CHECK (responseDb (400.0) < 0.0);
    CHECK (responseDb (2000.0) > 0.2);
    CHECK (responseDb (6000.0) < -3.0);
    CHECK (responseDb (10000.0) < -10.0);
}

void testStabilityAcrossSampleRatesAndChannels()
{
    auto extreme = makeEngineParams();
    extreme.inputGain = latete::Params::trimToGain (10.0f);
    extreme.outputGain = latete::Params::trimToGain (10.0f);
    extreme.gainKnob = 10.0f;
    extreme.bassKnob = 8.0f;
    extreme.middleKnob = 9.0f;
    extreme.trebleKnob = 9.0f;
    extreme.contourKnob = 1.0f;
    extreme.masterKnob = 9.0f;
    extreme.bright = true;

    for (double sampleRate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
    {
        for (int channels : { 1, 2 })
        {
            latete::dsp::AmpEngine engine;
            constexpr int blockSize = 256;
            engine.prepare (sampleRate, blockSize, channels);
            engine.setParameters (extreme);

            CHECK (engine.isPrepared());
            CHECK_NEAR (engine.getOversampledSampleRate(), sampleRate * 4.0, 1.0e-6);
            CHECK (engine.getLatencySamples() >= 0);

            juce::AudioBuffer<float> buffer (channels, blockSize);
            juce::Random rng (4242 + channels);
            auto peak = 0.0f;
            auto allFinite = true;

            for (int block = 0; block < 40; ++block)
            {
                for (int channel = 0; channel < channels; ++channel)
                {
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const auto noise = rng.nextFloat() * 2.0f - 1.0f;
                        const auto tone = std::sin (2.0 * kPi * 330.0
                                                    * static_cast<double> (block * blockSize + i)
                                                    / sampleRate);
                        buffer.setSample (channel, i,
                                          0.7f * noise * static_cast<float> (tone + 0.35));
                    }
                }

                engine.process (buffer);

                for (int channel = 0; channel < channels; ++channel)
                {
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const auto x = buffer.getSample (channel, i);
                        allFinite = allFinite && std::isfinite (x);
                        peak = juce::jmax (peak, std::abs (x));
                    }
                }
            }

            CHECK (allFinite);
            CHECK (peak <= 0.9701f);
            CHECK (peak > 0.1f);
        }
    }

    // Re-preparing on a new sample rate/block size must work cleanly.
    latete::dsp::AmpEngine engine;
    engine.prepare (44100.0, 128, 2);
    engine.prepare (96000.0, 1024, 2);
    CHECK (engine.getPreparedBlockSize() == 1024);
    CHECK_NEAR (engine.getOversampledSampleRate(), 384000.0, 1.0e-6);
}

void testChunkingAndChannelIsolation()
{
    auto params = makeEngineParams();
    params.gainKnob = 6.3f;
    params.bassKnob = 6.5f;
    params.trebleKnob = 4.2f;
    params.contourKnob = 5.0f;
    params.masterKnob = 6.0f;
    params.bright = true;

    constexpr int totalSamples = 4096;

    auto fillInput = [] (juce::AudioBuffer<float>& buffer, double sampleRate, int startOffset)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto n = startOffset + i;
            const auto t = static_cast<double> (n) / sampleRate;
            buffer.setSample (0, i, 0.3f * static_cast<float> (std::sin (2.0 * kPi * 220.0 * t)));
            buffer.setSample (1, i, 0.2f * static_cast<float> (std::sin (2.0 * kPi * 660.0 * t)
                                                                  + 0.4 * std::sin (2.0 * kPi * 110.0 * t)));
        }
    };

    // One large buffer, internally split into prepared-size chunks.
    juce::AudioBuffer<float> single (2, totalSamples);
    fillInput (single, 48000.0, 0);

    {
        latete::dsp::AmpEngine engine;
        engine.prepare (48000.0, 512, 2);
        engine.setParameters (params);
        engine.process (single);
    }

    // The same audio fed in smaller, uneven host blocks.
    juce::AudioBuffer<float> chunked (2, totalSamples);

    {
        latete::dsp::AmpEngine engine;
        engine.prepare (48000.0, 512, 2);
        engine.setParameters (params);

        int offset = 0;
        int step = 173;

        while (offset < totalSamples)
        {
            const auto count = juce::jmin (step, totalSamples - offset);
            juce::AudioBuffer<float> block (2, count);
            fillInput (block, 48000.0, offset);
            engine.process (block);

            for (int channel = 0; channel < 2; ++channel)
                chunked.copyFrom (channel, offset, block, channel, 0, count);

            offset += count;
            step = step == 173 ? 331 : (step == 331 ? 64 : 173);
        }
    }

    auto worstChunkDifference = 0.0f;

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < totalSamples; ++i)
            worstChunkDifference = juce::jmax (worstChunkDifference,
                                               std::abs (single.getSample (channel, i)
                                                         - chunked.getSample (channel, i)));

    CHECK (worstChunkDifference < 1.0e-5f);

    // Left channel only: the right channel must stay perfectly silent.
    {
        auto hot = params;
        hot.gainKnob = 10.0f;
        hot.masterKnob = 10.0f;

        latete::dsp::AmpEngine engine;
        engine.prepare (48000.0, 256, 2);
        engine.setParameters (hot);

        juce::AudioBuffer<float> block (2, 256);
        auto rightPeak = 0.0f;
        auto leftPeak = 0.0f;

        for (int iteration = 0; iteration < 20; ++iteration)
        {
            for (int i = 0; i < 256; ++i)
            {
                const auto n = iteration * 256 + i;
                block.setSample (0, i, 0.4f * static_cast<float> (
                    std::sin (2.0 * kPi * 440.0 * static_cast<double> (n) / 48000.0)));
                block.setSample (1, i, 0.0f);
            }

            engine.process (block);

            for (int i = 0; i < 256; ++i)
            {
                leftPeak = juce::jmax (leftPeak, std::abs (block.getSample (0, i)));
                rightPeak = juce::jmax (rightPeak, std::abs (block.getSample (1, i)));
            }
        }

        CHECK (leftPeak > 0.1f);
        CHECK (rightPeak < 1.0e-6f);
    }

    // Processing without prepare must be a harmless no-op.
    {
        latete::dsp::AmpEngine engine;
        juce::AudioBuffer<float> buffer (2, 64);
        buffer.clear();
        buffer.setSample (0, 0, 0.5f);
        engine.process (buffer);
        CHECK_NEAR (buffer.getSample (0, 0), 0.5f, 1.0e-7f);
    }
}

void testEditorLayoutAndBranding()
{
    latete::LaTeteAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();
    setPlainValue (state, latete::ParamID::gain, 6.0f);
    setPlainValue (state, latete::ParamID::bright, 1.0f);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    CHECK (editor != nullptr);

    if (editor == nullptr)
        return;

    CHECK (editor->getWidth() == 1344);
    CHECK (editor->getHeight() == 756);

    if (auto* constrainer = editor->getConstrainer())
    {
        CHECK (constrainer->getMinimumWidth() <= 1344);
        CHECK (constrainer->getMinimumHeight() <= 756);
        CHECK (constrainer->getMaximumWidth() >= 1344);
        CHECK (constrainer->getMaximumHeight() >= 756);
    }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    CHECK (image.isValid());
    CHECK (image.getWidth() == 1344);
    CHECK (image.getHeight() == 756);

    if (! image.isValid())
        return;

    // Background photo: plenty of tonal variation rather than a flat fill.
    int brightPixels = 0;
    int blueLogoPixels = 0;
    int amberLampPixels = 0;
    int brassPixels = 0;

    auto isInside = [] (int x, int y, juce::Rectangle<int> rect)
    {
        return rect.contains (x, y);
    };

    const juce::Rectangle<int> legendBand (140, 548, 1060, 22);
    const juce::Rectangle<int> titleBand (480, 456, 400, 26);
    const juce::Rectangle<int> logoBox (1206, 612, 132, 132);
    const juce::Rectangle<int> lampBox (1124, 494, 46, 46);
    const juce::Rectangle<int> knobBand (240, 484, 700, 64);

    for (int y = 0; y < image.getHeight(); ++y)
    {
        for (int x = 0; x < image.getWidth(); ++x)
        {
            const auto pixel = image.getPixelAt (x, y);
            const auto r = static_cast<int> (pixel.getRed());
            const auto g = static_cast<int> (pixel.getGreen());
            const auto b = static_cast<int> (pixel.getBlue());

            if ((legendBand.contains (x, y) || titleBand.contains (x, y))
                && r > 200 && g > 190 && b > 160)
                ++brightPixels;

            if (isInside (x, y, logoBox) && b > 130 && b > r + 40 && g > 60)
                ++blueLogoPixels;

            if (isInside (x, y, lampBox) && r > 200 && g > 110 && b < 140)
                ++amberLampPixels;

            if (isInside (x, y, knobBand) && r > 110 && g > 90 && b > 40 && r > b + 30)
                ++brassPixels;
        }
    }

    CHECK (brightPixels > 600);     // title and white legends are drawn
    CHECK (blueLogoPixels > 250);   // oncTom mark present bottom-right
    CHECK (amberLampPixels > 120);  // pilot lamp glows while Active
    CHECK (brassPixels > 1500);     // brass knobs rendered on the control strip

    // The embedded skin and logo assets decode and have the expected dimensions.
    CHECK (latete::ui::skinImage().isValid());
    CHECK (latete::ui::skinImage().getWidth() == 1344);
    CHECK (latete::ui::skinImage().getHeight() == 756);
    CHECK (latete::ui::logoImage().isValid());
    CHECK (latete::ui::logoImage().getWidth() == 1024);
    CHECK (latete::ui::logoImage().getHeight() == 1024);

    // Bypass darkens the lamp and redraws the panel without errors.
    setPlainValue (state, latete::ParamID::bypass, 1.0f);

    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
        messageManager->runDispatchLoopUntil (40);

    const auto bypassedImage = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    CHECK (bypassedImage.isValid());

    int bypassedAmberPixels = 0;

    for (int y = lampBox.getY(); y < lampBox.getBottom(); ++y)
    {
        for (int x = lampBox.getX(); x < lampBox.getRight(); ++x)
        {
            const auto pixel = bypassedImage.getPixelAt (x, y);
            const auto r = static_cast<int> (pixel.getRed());
            const auto g = static_cast<int> (pixel.getGreen());
            const auto b = static_cast<int> (pixel.getBlue());

            if (r > 200 && g > 110 && b < 140)
                ++bypassedAmberPixels;
        }
    }

    CHECK (bypassedAmberPixels < amberLampPixels / 4);
}
} // namespace

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const std::vector<std::pair<juce::String, std::function<void()>>> tests {
        { "Parameters, conversions and metadata", testParametersAndMetadata },
        { "APVTS state round trip", testStateRoundTrip },
        { "Buses, latency and host bypass", testBusesAndHostBypass },
        { "Bypass crossfade is click-free", testBypassCrossfadeIsClickFree },
        { "Gain range, harmonic content and soft clipping", testGainRangeAndHarmonicContent },
        { "Input/Output Volume trims are tone- and drive-neutral", testInputAndOutputTrimsAreNeutral },
        { "Master drive and safety limiter", testMasterAndLimiterSafety },
        { "Tone stack, Contour, Bright and cabinet voicing", testToneStackContourAndBright },
        { "Stability across sample rates, channel counts and re-prepare", testStabilityAcrossSampleRatesAndChannels },
        { "Chunk-size invariance and channel isolation", testChunkingAndChannelIsolation },
        { "Editor layout, branding and lamp state", testEditorLayoutAndBranding }
    };

    std::cout << "LaTete " << latete::versionString << " smoke tests\n";
    std::cout << "----------------------------------------\n";

    auto failedTests = 0;

    for (const auto& [name, function] : tests)
    {
        currentTestFailures = 0;
        function();

        if (currentTestFailures == 0)
        {
            std::cout << "PASS  " << name << "\n";
        }
        else
        {
            ++failedTests;
            std::cout << "FAIL  " << name << " (" << currentTestFailures << " failure(s))\n";
        }
    }

    std::cout << "----------------------------------------\n";

    if (failedTests > 0)
    {
        std::cout << failedTests << " test(s) failed\n";
        return 1;
    }

    std::cout << "All " << tests.size() << " tests passed\n";
    return 0;
}
