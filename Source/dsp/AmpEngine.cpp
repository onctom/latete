#include "AmpEngine.h"

#include "../Parameters.h"

#include <cmath>

namespace latete::dsp
{
namespace
{
//==============================================================================
/** Asymmetric soft-knee valve transfer curve.

    The operating-point bias adds mostly even-order harmonics while the
    tanh curves softly compress both peaks. The output is normalised so the
    small-signal gain around zero is exactly unity; this keeps the clean
    settings clear while the drive control adds warmth and crunch.
*/
inline float valveStage (float input, float bias) noexcept
{
    const auto tb = std::tanh (bias);
    const auto normalise = 1.0f / (1.0f - tb * tb);
    return (std::tanh (input + bias) - tb) * normalise;
}

/** Final safety stage. Transparent up to 0.86, then approaches 0.97
    asymptotically so no trim combination can ever hard-clip the output. */
inline float safetyLimit (float sample) noexcept
{
    constexpr float threshold = 0.86f;
    constexpr float ceiling = 0.97f;

    const auto magnitude = std::abs (sample);

    if (magnitude <= threshold)
        return sample;

    const auto excess = magnitude - threshold;
    const auto shaped = threshold + (ceiling - threshold)
                            * (1.0f - std::exp (-excess / (ceiling - threshold)));

    return std::copysign (shaped, sample);
}

inline float clampKnob (float value) noexcept
{
    return juce::jlimit (Params::knobMin, Params::knobMax, value);
}
} // namespace

//==============================================================================
AmpEngine::AmpEngine() = default;
AmpEngine::~AmpEngine() = default;

void AmpEngine::prepare (double sampleRate, int maximumBlockSize, int channels)
{
    baseSampleRate = juce::jmax (8000.0, sampleRate);
    numChannels = juce::jlimit (1, maxChannels, channels);
    maxBlockSize = juce::jmax (1, maximumBlockSize);
    oversampledRate = baseSampleRate * static_cast<double> (1 << oversamplingLog2);

    // Maximum-quality polyphase IIR half-band filters keep latency tiny and
    // aliasing far below what a native-rate waveshaper would produce.
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        static_cast<size_t> (numChannels),
        static_cast<size_t> (oversamplingLog2),
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true,
        true);
    oversampling->initProcessing (static_cast<size_t> (maxBlockSize));

    latencySamples = juce::jmax (0, juce::roundToInt (oversampling->getLatencyInSamples()));

    dryDelay.assign (static_cast<size_t> (numChannels * juce::jmax (1, latencySamples)), 0.0f);
    dryDelayPosition = 0;
    dryScratch.setSize (numChannels, maxBlockSize);
    dryScratch.clear();

    // Interstage coupling capacitors and fixed voicing filters.
    stage1Coupling.setHighPass (oversampledRate, 28.0, 0.7071067811865476);
    stage2Coupling.setHighPass (oversampledRate, 22.0, 0.7071067811865476);
    cabHighPass.setHighPass (oversampledRate, 68.0, 0.75);
    cabLowResonance.setPeaking (oversampledRate, 112.0, 1.8, 1.5);
    cabLowMidDip.setPeaking (oversampledRate, 340.0, -1.2, 1.0);
    cabPresence.setPeaking (oversampledRate, 2100.0, 1.5, 0.75);
    cabLowPassA.setLowPass (oversampledRate, 5000.0, 0.65);
    cabLowPassB.setLowPass (oversampledRate, 6800.0, 0.55);
    outputDcBlocker.setHighPass (baseSampleRate, 18.0, 0.7071067811865476);

    // Ramp lengths: short for bypass so A/B is snappy, longer for controls.
    inputTrimSm.reset (baseSampleRate, 0.020);
    outputTrimSm.reset (baseSampleRate, 0.020);
    bypassMixSm.reset (baseSampleRate, 0.008);

    for (auto* smoother : { &driveSm, &bassSm, &middleSm, &trebleSm, &contourSm, &masterSm, &brightSm })
        smoother->reset (oversampledRate, 0.025);

    pedalboard.prepare (baseSampleRate, maxBlockSize, numChannels);

    prepared = true;
    reset();
}

void AmpEngine::reset()
{
    if (oversampling != nullptr)
        oversampling->reset();

    pedalboard.reset();

    brightShelf.reset();
    stage1Coupling.reset();
    bassShelf.reset();
    midPeak.reset();
    trebleShelf.reset();
    contourLowShelf.reset();
    contourPeak.reset();
    contourHighShelf.reset();
    stage2Coupling.reset();
    cabHighPass.reset();
    cabLowResonance.reset();
    cabLowMidDip.reset();
    cabPresence.reset();
    cabLowPassA.reset();
    cabLowPassB.reset();
    outputDcBlocker.reset();

    std::fill (dryDelay.begin(), dryDelay.end(), 0.0f);
    dryDelayPosition = 0;
    dryScratch.clear();
    controlCountdown = 0;
    snapNextUpdate = true;
}

void AmpEngine::setParameters (const AmpParams& p)
{
    const auto snap = snapNextUpdate;

    auto update = [snap] (Smoothed& smoother, float target)
    {
        if (snap)
            smoother.setCurrentAndTargetValue (target);
        else
            smoother.setTargetValue (target);
    };

    // Neutral trims and bypass (host rate).
    update (inputTrimSm, juce::jmax (0.0f, p.inputGain));
    update (outputTrimSm, juce::jmax (0.0f, p.outputGain));
    update (bypassMixSm, p.bypassed ? 1.0f : 0.0f);

    // Amp core (oversampled rate).
    update (driveSm, Params::driveToLinear (p.gainKnob));
    update (bassSm, clampKnob (p.bassKnob));
    update (middleSm, clampKnob (p.middleKnob));
    update (trebleSm, clampKnob (p.trebleKnob));
    update (contourSm, clampKnob (p.contourKnob));
    update (masterSm, Params::masterToGain (p.masterKnob));
    update (brightSm, p.bright ? 1.0f : 0.0f);

    pedalboardParams = p.pedals;

    if (snap)
    {
        controlCountdown = 0;
        snapNextUpdate = false;
    }
}

void AmpEngine::updateOversampledCoefficients() noexcept
{
    const auto bright = Params::brightShelfDb * brightSm.getCurrentValue();
    const auto contour = Params::contourToAmount (contourSm.getCurrentValue());

    brightShelf.setHighShelf (oversampledRate, Params::brightShelfHz, bright, 0.8);

    bassShelf.setLowShelf (oversampledRate, 100.0,
                           Params::bassToDb (bassSm.getCurrentValue()), 0.8);
    midPeak.setPeaking (oversampledRate, 700.0,
                        Params::middleToDb (middleSm.getCurrentValue()), 0.78);
    trebleShelf.setHighShelf (oversampledRate, 3200.0,
                              Params::trebleToDb (trebleSm.getCurrentValue()), 0.8);

    // Contour is a broad, musical mid scoop with a touch of low and high
    // compensation, so it stays balanced instead of becoming hollow.
    contourLowShelf.setLowShelf (oversampledRate, 110.0, 1.5 * contour, 0.8);
    contourPeak.setPeaking (oversampledRate, 600.0, -8.0 * contour, 0.65);
    contourHighShelf.setHighShelf (oversampledRate, 3500.0, 1.2 * contour, 0.8);
}

void AmpEngine::processOversampledChunk (juce::dsp::AudioBlock<float>& block) noexcept
{
    const auto numSamples = static_cast<int> (block.getNumSamples());

    for (int i = 0; i < numSamples; ++i)
    {
        // Advance every amp-core smoother once per oversampled frame.
        driveSm.getNextValue();
        bassSm.getNextValue();
        middleSm.getNextValue();
        trebleSm.getNextValue();
        contourSm.getNextValue();
        masterSm.getNextValue();
        brightSm.getNextValue();

        if (controlCountdown <= 0)
        {
            updateOversampledCoefficients();
            controlCountdown = controlInterval;
        }

        --controlCountdown;

        const auto drive = driveSm.getCurrentValue();
        const auto master = masterSm.getCurrentValue();

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto x = block.getSample (channel, static_cast<size_t> (i));

            // 1. Bright input capacitor / high-shelf boost.
            x = brightShelf.process (channel, x);

            // 2. First valve stage: Gain sets how hard this stage is pushed.
            //    The 0.38 trims the stage so low Gain settings stay clean.
            x = valveStage (x * drive * 0.38f, 0.16f);
            x = stage1Coupling.process (channel, x);

            // 3. Three-band tone stack and Contour shaping.
            x = bassShelf.process (channel, x);
            x = midPeak.process (channel, x);
            x = trebleShelf.process (channel, x);
            x = contourLowShelf.process (channel, x);
            x = contourPeak.process (channel, x);
            x = contourHighShelf.process (channel, x);

            // 4. Driver valve: adds a little extra density and compression.
            x = valveStage (x * 1.25f, 0.09f);
            x = stage2Coupling.process (channel, x);

            // 5. Master drives the output stage. Pushing it compresses the
            //    signal like a cooking output transformer, never hard-clips.
            x = valveStage (x * master * 1.15f, 0.07f);

            // 6. Output transformer and classic 4x12 speaker voicing:
            //    tight lows, woody low-mids, a vocal presence region and a
            //    smooth top-end roll-off that keeps distortion free of fizz.
            x = cabHighPass.process (channel, x);
            x = cabLowResonance.process (channel, x);
            x = cabLowMidDip.process (channel, x);
            x = cabPresence.process (channel, x);
            x = cabLowPassA.process (channel, x);
            x = cabLowPassB.process (channel, x);

            block.setSample (channel, static_cast<size_t> (i), x);
        }
    }
}

void AmpEngine::processBaseChunk (juce::AudioBuffer<float>& buffer, int offset, int count) noexcept
{
    auto* dryArray = dryScratch.getArrayOfWritePointers();
    auto* outArray = buffer.getArrayOfWritePointers();

    for (int channel = 0; channel < numChannels; ++channel)
        juce::FloatVectorOperations::copy (dryArray[channel],
                                           outArray[channel] + offset,
                                           count);

    // The four-pedal board sits directly ahead of the valve core and runs at
    // the host rate. With every pedal bypassed it is an exact wire.
    pedalboard.process (buffer, numChannels, offset, count, pedalboardParams);

    // Upsample, run the whole amp at 4x, then downsample in place.
    juce::dsp::AudioBlock<const float> inputBlock (
        buffer.getArrayOfReadPointers(), static_cast<size_t> (numChannels),
        static_cast<size_t> (offset), static_cast<size_t> (count));

    auto oversampled = oversampling->processSamplesUp (inputBlock);
    processOversampledChunk (oversampled);

    juce::dsp::AudioBlock<float> outputBlock (
        outArray, static_cast<size_t> (numChannels),
        static_cast<size_t> (offset), static_cast<size_t> (count));

    oversampling->processSamplesDown (outputBlock);

    // Base-rate finishing: neutral trims, output protection, bypass crossfade.
    for (int i = 0; i < count; ++i)
    {
        const auto inputGain = inputTrimSm.getNextValue();
        const auto outputGain = outputTrimSm.getNextValue();
        const auto bypassAmount = bypassMixSm.getNextValue();
        const auto activeAmount = 1.0f - bypassAmount;

        for (int channel = 0; channel < numChannels; ++channel)
        {
            const auto dry = dryArray[channel][i];
            float alignedDry = dry;

            // Delay the dry path by the oversampler latency so the bypass
            // crossfade stays phase-coherent with the active amp path.
            if (latencySamples > 0)
            {
                const auto index = channel * latencySamples + dryDelayPosition;
                alignedDry = dryDelay[static_cast<size_t> (index)];
                dryDelay[static_cast<size_t> (index)] = dry;
            }

            auto wet = outputBlock.getSample (static_cast<size_t> (channel),
                                              static_cast<size_t> (i));
            wet = outputDcBlocker.process (channel, wet);
            wet *= inputGain * outputGain;
            wet = safetyLimit (wet);

            outputBlock.setSample (static_cast<size_t> (channel), static_cast<size_t> (i),
                                   wet * activeAmount + alignedDry * bypassAmount);
        }

        if (latencySamples > 0)
        {
            ++dryDelayPosition;

            if (dryDelayPosition >= latencySamples)
                dryDelayPosition = 0;
        }
    }
}

void AmpEngine::process (juce::AudioBuffer<float>& buffer)
{
    if (! prepared || oversampling == nullptr)
        return;

    const auto totalSamples = buffer.getNumSamples();

    if (totalSamples <= 0 || buffer.getNumChannels() < numChannels)
        return;

    for (int offset = 0; offset < totalSamples; offset += maxBlockSize)
    {
        const auto count = juce::jmin (maxBlockSize, totalSamples - offset);
        processBaseChunk (buffer, offset, count);
    }
}
} // namespace latete::dsp
