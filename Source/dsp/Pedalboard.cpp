#include "Pedalboard.h"

#include <algorithm>
#include <cmath>

namespace latete::dsp
{
namespace
{
constexpr float twoPi = juce::MathConstants<float>::twoPi;
constexpr double twoPiD = juce::MathConstants<double>::twoPi;
constexpr float compressorRatio = 4.0f;
constexpr float compressorReleaseMs = 140.0f;
constexpr float delayFeedback = 0.35f;

float clampGain (float gain) noexcept
{
    return std::isfinite (gain) ? juce::jlimit (0.0f, 8.0f, gain) : 1.0f;
}

float clampFrequency (float frequency, double sampleRate, float upperLimit) noexcept
{
    const auto upper = juce::jmin (upperLimit, static_cast<float> (sampleRate * 0.45));
    return juce::jlimit (20.0f, juce::jmax (21.0f, upper), frequency);
}

float asymmetricClip (float input) noexcept
{
    constexpr float bias = 0.14f;
    return std::tanh (input + bias) - std::tanh (bias);
}

int scaledLength (int baseLength, double scale, int channelOffset) noexcept
{
    return juce::jmax (16, static_cast<int> (std::lround (static_cast<double> (baseLength) * scale))
                              + channelOffset);
}
} // namespace

//==============================================================================
void Pedalboard::DelayReverbState::clear()
{
    delayLine.assign (delayLine.size(), 0.0f);
    delayWrite = 0;

    for (auto& comb : combs)
        comb.assign (comb.size(), 0.0f);

    for (auto& all : allPass)
        all.assign (all.size(), 0.0f);

    combIndex.fill (0);
    combDamped.fill (0.0f);
    allPassIndex.fill (0);
}

//==============================================================================
Pedalboard::Pedalboard() = default;
Pedalboard::~Pedalboard() = default;

void Pedalboard::prepare (double newSampleRate, int maximumBlockSize, int numChannels)
{
    juce::ignoreUnused (maximumBlockSize);

    sampleRate = (std::isfinite (newSampleRate) && newSampleRate > 0.0) ? newSampleRate : 48000.0;
    sampleRateScale = sampleRate / 44100.0;
    maxChannels = juce::jlimit (1, 2, numChannels);

    // Delay line covers the full 800 ms range plus modulation headroom.
    delayLineSize = juce::jmax (64, static_cast<int> (std::ceil (sampleRate * 1.15)) + 4);

    // Four parallel comb filters and two series all-pass sections per channel.
    constexpr std::array<int, 4> combBase { 1557, 1617, 1491, 1422 };
    constexpr std::array<int, 2> allPassBase { 556, 441 };

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto offset = channel == 0 ? 0 : 23;

        for (size_t i = 0; i < combBase.size(); ++i)
        {
            combLengths[i] = scaledLength (combBase[i], sampleRateScale, offset);
            delayState[static_cast<size_t> (channel)].combs[i].assign (static_cast<size_t> (combLengths[i]), 0.0f);
        }

        for (size_t i = 0; i < allPassBase.size(); ++i)
        {
            allPassLengths[i] = scaledLength (allPassBase[i], sampleRateScale, offset);
            delayState[static_cast<size_t> (channel)].allPass[i].assign (static_cast<size_t> (allPassLengths[i]), 0.0f);
        }

        delayState[static_cast<size_t> (channel)].delayLine.assign (static_cast<size_t> (delayLineSize), 0.0f);
    }

    // Shared smoothing rates.
    compressorEnable.reset (sampleRate, 0.008);
    compressorLevel.reset (sampleRate, 0.015);
    compressorThreshold.reset (sampleRate, 0.015);

    driveEnable.reset (sampleRate, 0.008);
    driveGain.reset (sampleRate, 0.015);
    driveTone.reset (sampleRate, 0.020);
    driveLevel.reset (sampleRate, 0.015);

    phaserEnable.reset (sampleRate, 0.008);
    phaserRate.reset (sampleRate, 0.030);
    phaserDepth.reset (sampleRate, 0.020);
    phaserMix.reset (sampleRate, 0.015);

    delayEnable.reset (sampleRate, 0.008);
    delayTimeSamples.reset (sampleRate, 0.045);
    delayMix.reset (sampleRate, 0.015);

    reset();
    prepared = true;
}

void Pedalboard::reset() noexcept
{
    resetCompressor();
    resetDrive();
    resetPhaser();
    resetDelayReverb();
    phaserLfoPhase = 0.0;

    compressorEngaged = false;
    driveEngaged = false;
    phaserEngaged = false;
    delayEngaged = false;

    compressorEnable.reset (sampleRate, 0.008);
    compressorLevel.reset (sampleRate, 0.015);
    compressorThreshold.reset (sampleRate, 0.015);
    driveEnable.reset (sampleRate, 0.008);
    driveGain.reset (sampleRate, 0.015);
    driveTone.reset (sampleRate, 0.020);
    driveLevel.reset (sampleRate, 0.015);
    phaserEnable.reset (sampleRate, 0.008);
    phaserRate.reset (sampleRate, 0.030);
    phaserDepth.reset (sampleRate, 0.020);
    phaserMix.reset (sampleRate, 0.015);
    delayEnable.reset (sampleRate, 0.008);
    delayTimeSamples.reset (sampleRate, 0.045);
    delayMix.reset (sampleRate, 0.015);

    for (auto* smoother : { &compressorEnable, &compressorLevel, &compressorThreshold,
                            &driveEnable, &driveGain, &driveTone, &driveLevel,
                            &phaserEnable, &phaserRate, &phaserDepth, &phaserMix,
                            &delayEnable, &delayTimeSamples, &delayMix })
        smoother->setCurrentAndTargetValue (0.0f);
}

void Pedalboard::release()
{
    prepared = false;
    reset();

    for (auto& state : delayState)
        state = {};
}

void Pedalboard::resetCompressor() noexcept
{
    for (auto& state : compressorState)
        state.envelope = 0.0f;
}

void Pedalboard::resetDrive() noexcept
{
    for (auto& state : driveState)
        state = {};
}

void Pedalboard::resetPhaser() noexcept
{
    for (auto& state : phaserState)
        state = {};
}

void Pedalboard::resetDelayReverb() noexcept
{
    for (auto& state : delayState)
        state.clear();
}

//==============================================================================
void Pedalboard::process (juce::AudioBuffer<float>& buffer,
                          int numChannels,
                          int offset,
                          int numSamples,
                          const Params& params) noexcept
{
    if (! prepared || numSamples <= 0)
        return;

    const auto channels = juce::jlimit (0, maxChannels,
                                        juce::jmin (numChannels, buffer.getNumChannels()));

    if (channels <= 0 || offset < 0 || offset + numSamples > buffer.getNumSamples())
        return;

    juce::ScopedNoDenormals noDenormals;

    float* channelData[2] { nullptr, nullptr };

    for (int channel = 0; channel < channels; ++channel)
        channelData[channel] = buffer.getWritePointer (channel) + offset;

    const auto fs = static_cast<float> (sampleRate);

    //==========================================================================
    // 1. OTA-style compressor --------------------------------------------------
    {
        const auto& p = params.compressor;
        compressorEnable.setTargetValue (p.enabled ? 1.0f : 0.0f);

        if (compressorEnable.getCurrentValue() <= 0.0f && ! p.enabled)
        {
            compressorEnable.skip (numSamples);
            if (compressorEngaged)
            {
                resetCompressor();
                compressorEngaged = false;
            }
        }
        else
        {
            if (! compressorEngaged)
            {
                resetCompressor();
                compressorLevel.setCurrentAndTargetValue (clampGain (p.levelGain));
                compressorThreshold.setCurrentAndTargetValue (juce::jlimit (-60.0f, 0.0f, p.thresholdDb));
                compressorEngaged = true;
            }
            else
            {
                compressorLevel.setTargetValue (clampGain (p.levelGain));
                compressorThreshold.setTargetValue (juce::jlimit (-60.0f, 0.0f, p.thresholdDb));
            }

            const auto attackMs = juce::jlimit (0.1f, 100.0f, p.attackMs);
            const auto attackCoeff = std::exp (-1.0f / (attackMs * 0.001f * fs));
            const auto releaseCoeff = std::exp (-1.0f / (compressorReleaseMs * 0.001f * fs));

            for (int i = 0; i < numSamples; ++i)
            {
                const auto enableMix = compressorEnable.getNextValue();
                const auto threshold = compressorThreshold.getNextValue();
                const auto level = compressorLevel.getNextValue();

                for (int channel = 0; channel < channels; ++channel)
                {
                    auto& data = channelData[channel][i];
                    const auto input = data;
                    auto& state = compressorState[static_cast<size_t> (channel)];

                    const auto magnitude = std::abs (input);
                    const auto coefficient = magnitude > state.envelope ? attackCoeff : releaseCoeff;
                    state.envelope = coefficient * state.envelope + (1.0f - coefficient) * magnitude;

                    const auto envelopeDb = 20.0f * std::log10 (juce::jmax (1.0e-6f, state.envelope));
                    auto gain = 1.0f;

                    if (envelopeDb > threshold)
                    {
                        const auto over = envelopeDb - threshold;
                        const auto gainDb = (1.0f / compressorRatio - 1.0f) * over;
                        gain = std::pow (10.0f, gainDb / 20.0f);
                    }

                    const auto wet = input * gain * level;
                    data = input + enableMix * (wet - input);
                }
            }

            if (! p.enabled && compressorEnable.getCurrentValue() <= 0.0f)
            {
                resetCompressor();
                compressorEngaged = false;
            }
        }
    }

    //==========================================================================
    // 2. Tube drive ------------------------------------------------------------
    {
        const auto& p = params.drive;
        driveEnable.setTargetValue (p.enabled ? 1.0f : 0.0f);

        if (driveEnable.getCurrentValue() <= 0.0f && ! p.enabled)
        {
            driveEnable.skip (numSamples);
            if (driveEngaged)
            {
                resetDrive();
                driveEngaged = false;
            }
        }
        else
        {
            if (! driveEngaged)
            {
                resetDrive();
                driveGain.setCurrentAndTargetValue (clampGain (p.gain));
                driveTone.setCurrentAndTargetValue (juce::jlimit (200.0f, 12000.0f, p.toneHz));
                driveLevel.setCurrentAndTargetValue (clampGain (p.levelGain));
                driveEngaged = true;
            }
            else
            {
                driveGain.setTargetValue (clampGain (p.gain));
                driveTone.setTargetValue (juce::jlimit (200.0f, 12000.0f, p.toneHz));
                driveLevel.setTargetValue (clampGain (p.levelGain));
            }

            for (int i = 0; i < numSamples; ++i)
            {
                const auto enableMix = driveEnable.getNextValue();
                const auto gain = driveGain.getNextValue();
                const auto toneHz = clampFrequency (driveTone.getNextValue(), sampleRate, 12000.0f);
                const auto level = driveLevel.getNextValue();
                const auto toneCoeff = 1.0f - std::exp (-twoPi * toneHz / fs);

                for (int channel = 0; channel < channels; ++channel)
                {
                    auto& data = channelData[channel][i];
                    const auto input = data;
                    auto& state = driveState[static_cast<size_t> (channel)];

                    const auto driven = asymmetricClip (input * gain);

                    // Remove the DC offset created by asymmetric clipping.
                    const auto dcBlocked = driven - state.dcPrevIn + 0.996f * state.dcPrevOut;
                    state.dcPrevIn = driven;
                    state.dcPrevOut = dcBlocked;

                    state.lowPass += toneCoeff * (dcBlocked - state.lowPass);

                    const auto wet = state.lowPass * level;
                    data = input + enableMix * (wet - input);
                }
            }

            if (! p.enabled && driveEnable.getCurrentValue() <= 0.0f)
            {
                resetDrive();
                driveEngaged = false;
            }
        }
    }

    //==========================================================================
    // 3. Four-stage phaser -----------------------------------------------------
    {
        const auto& p = params.phaser;
        phaserEnable.setTargetValue (p.enabled ? 1.0f : 0.0f);

        if (phaserEnable.getCurrentValue() <= 0.0f && ! p.enabled)
        {
            phaserEnable.skip (numSamples);
            phaserRate.skip (numSamples);
            phaserDepth.skip (numSamples);
            phaserMix.skip (numSamples);

            if (phaserEngaged)
            {
                resetPhaser();
                phaserEngaged = false;
            }
        }
        else
        {
            if (! phaserEngaged)
            {
                resetPhaser();
                phaserLfoPhase = 0.0;
                phaserRate.setCurrentAndTargetValue (juce::jmax (0.01f, p.rateHz));
                phaserDepth.setCurrentAndTargetValue (juce::jlimit (0.0f, 1.0f, p.depth));
                phaserMix.setCurrentAndTargetValue (juce::jlimit (0.0f, 1.0f, p.mix));
                phaserEngaged = true;
            }
            else
            {
                phaserRate.setTargetValue (juce::jmax (0.01f, p.rateHz));
                phaserDepth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.depth));
                phaserMix.setTargetValue (juce::jlimit (0.0f, 1.0f, p.mix));
            }

            constexpr std::array<float, 4> stageFactors { 0.80f, 1.00f, 1.30f, 1.70f };
            constexpr float sweepOctaves = 1.4f;
            constexpr float centreHz = 600.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const auto enableMix = phaserEnable.getNextValue();
                const auto rate = juce::jmax (0.01f, phaserRate.getNextValue());
                const auto depth = phaserDepth.getNextValue();
                const auto mix = phaserMix.getNextValue();

                phaserLfoPhase += static_cast<double> (rate) / sampleRate;

                if (phaserLfoPhase >= 1.0)
                    phaserLfoPhase -= std::floor (phaserLfoPhase);

                const auto lfo = 0.5f + 0.5f
                                   * static_cast<float> (std::sin (twoPiD * phaserLfoPhase));
                const auto centre = centreHz
                                    * std::exp2 (sweepOctaves * depth * (2.0f * lfo - 1.0f));

                for (int channel = 0; channel < channels; ++channel)
                {
                    auto& data = channelData[channel][i];
                    const auto input = data;
                    auto& state = phaserState[static_cast<size_t> (channel)];
                    auto wet = input;

                    for (size_t stage = 0; stage < stageFactors.size(); ++stage)
                    {
                        const auto frequency = clampFrequency (centre * stageFactors[stage],
                                                               sampleRate, 10000.0f);
                        const auto w0 = std::tan (juce::MathConstants<float>::pi * frequency / fs);
                        const auto coefficient = (1.0f - w0) / (1.0f + w0);

                        const auto stageInput = wet;
                        const auto stageOutput = coefficient * (stageInput + state.yPrev[stage])
                                                 - state.xPrev[stage];
                        state.xPrev[stage] = stageInput;
                        state.yPrev[stage] = stageOutput;
                        wet = stageOutput;
                    }

                    const auto blended = input * (1.0f - mix) + wet * mix;
                    data = input + enableMix * (blended - input);
                }
            }

            if (! p.enabled && phaserEnable.getCurrentValue() <= 0.0f)
            {
                resetPhaser();
                phaserEngaged = false;
            }
        }
    }

    //==========================================================================
    // 4. Digital delay + reverb -------------------------------------------------
    {
        const auto& p = params.delay;
        delayEnable.setTargetValue (p.enabled ? 1.0f : 0.0f);

        if (delayEnable.getCurrentValue() <= 0.0f && ! p.enabled)
        {
            delayEnable.skip (numSamples);
            delayTimeSamples.skip (numSamples);
            delayMix.skip (numSamples);

            if (delayEngaged)
            {
                resetDelayReverb();
                delayEngaged = false;
            }
        }
        else
        {
            const auto targetDelaySamples = juce::jlimit (16.0f,
                                                          static_cast<float> (delayLineSize - 4),
                                                          juce::jmax (0.005f, p.delaySeconds) * fs);

            if (! delayEngaged)
            {
                resetDelayReverb();
                delayTimeSamples.setCurrentAndTargetValue (targetDelaySamples);
                delayMix.setCurrentAndTargetValue (juce::jlimit (0.0f, 1.0f, p.mix));
                delayEngaged = true;
            }
            else
            {
                delayTimeSamples.setTargetValue (targetDelaySamples);
                delayMix.setTargetValue (juce::jlimit (0.0f, 1.0f, p.mix));
            }

            const auto reverbSeconds = juce::jlimit (0.15f, 8.0f, p.reverbSeconds);
            std::array<std::array<float, 4>, 2> combFeedback {};

            for (int channel = 0; channel < channels; ++channel)
            {
                for (size_t comb = 0; comb < 4; ++comb)
                {
                    const auto delaySeconds = static_cast<double> (combLengths[comb]) / sampleRate;
                    const auto feedback = std::pow (10.0, -3.0 * delaySeconds / reverbSeconds);
                    combFeedback[static_cast<size_t> (channel)][comb] =
                        static_cast<float> (juce::jlimit (0.20, 0.945, feedback));
                }
            }

            for (int i = 0; i < numSamples; ++i)
            {
                const auto enableMix = delayEnable.getNextValue();
                const auto delaySamples = juce::jlimit (12.0f,
                                                        static_cast<float> (delayLineSize - 3),
                                                        delayTimeSamples.getNextValue());
                const auto mix = delayMix.getNextValue();

                for (int channel = 0; channel < channels; ++channel)
                {
                    auto& data = channelData[channel][i];
                    const auto input = data;
                    auto& state = delayState[static_cast<size_t> (channel)];

                    // Fractional delay read with linear interpolation.
                    auto readPosition = static_cast<float> (state.delayWrite) - delaySamples;
                    if (readPosition < 0.0f)
                        readPosition += static_cast<float> (delayLineSize);

                    const auto baseIndex = static_cast<int> (readPosition);
                    const auto index0 = baseIndex % delayLineSize;
                    const auto index1 = (index0 + 1) % delayLineSize;
                    const auto fraction = readPosition - static_cast<float> (baseIndex);
                    const auto delayed = state.delayLine[static_cast<size_t> (index0)]
                                         + fraction * (state.delayLine[static_cast<size_t> (index1)]
                                                       - state.delayLine[static_cast<size_t> (index0)]);

                    state.delayLine[static_cast<size_t> (state.delayWrite)] = input + delayFeedback * delayed;
                    if (++state.delayWrite >= delayLineSize)
                        state.delayWrite = 0;

                    // Parallel four-comb / two-all-pass reverb tail.
                    float reverb = 0.0f;

                    for (size_t comb = 0; comb < 4; ++comb)
                    {
                        auto& line = state.combs[comb];
                        const auto length = static_cast<int> (line.size());
                        auto& index = state.combIndex[comb];
                        const auto output = line[static_cast<size_t> (index)];

                        state.combDamped[comb] = output * 0.75f + state.combDamped[comb] * 0.25f;
                        line[static_cast<size_t> (index)] = input
                                                           + state.combDamped[comb]
                                                                 * combFeedback[static_cast<size_t> (channel)][comb];
                        if (++index >= length)
                            index = 0;

                        reverb += output;
                    }

                    reverb *= 0.25f;

                    for (size_t allPass = 0; allPass < 2; ++allPass)
                    {
                        auto& line = state.allPass[allPass];
                        const auto length = static_cast<int> (line.size());
                        auto& index = state.allPassIndex[allPass];
                        const auto buffered = line[static_cast<size_t> (index)];

                        const auto output = -reverb + buffered;
                        line[static_cast<size_t> (index)] = reverb + buffered * 0.5f;
                        if (++index >= length)
                            index = 0;

                        reverb = output;
                    }

                    const auto wet = delayed * 0.80f + reverb * 0.65f;
                    data = input + enableMix * (input * (1.0f - mix) + wet * mix - input);
                }
            }

            if (! p.enabled && delayEnable.getCurrentValue() <= 0.0f)
            {
                resetDelayReverb();
                delayEngaged = false;
            }
        }
    }
}
} // namespace latete::dsp
