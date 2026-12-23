#pragma once

#include "Biquad.h"
#include "Pedalboard.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <memory>
#include <vector>

namespace latete::dsp
{
//==============================================================================
/** Snapshot of the physical values that drive the amp core. */
struct AmpParams
{
    float inputGain   = 1.0f;  // linear, neutral trim
    float outputGain  = 1.0f;  // linear, neutral trim
    float gainKnob    = 4.0f;  // 0..10
    float bassKnob    = 5.0f;  // 0..10
    float middleKnob  = 5.0f;  // 0..10
    float trebleKnob  = 5.0f;  // 0..10
    float contourKnob = 2.5f;  // 0..10
    float masterKnob  = 5.0f;  // 0..10
    bool  bright      = false;
    bool  bypassed    = false;
    Pedalboard::Params pedals;             // four-pedal board at the amp input
};

//==============================================================================
/** Latency-compensated, 4x oversampled valve amp core.

    Signal flow (all valve stages and tone filters run at 4x the host rate):

      input -> pedalboard (Compressor -> Tube Drive -> Modulation -> Delay+Reverb)
        -> bright boost -> first valve stage (Gain)
        -> interstage coupling -> Bass / Middle / Treble / Contour
        -> driver valve -> Master -> push-pull-inspired output stage
        -> transformer & speaker voicing
        -> safety waveshaper -> click-free active/bypass crossfade

    Input Volume and Output Volume are clean post-chain trims, so they never
    change how hard the pedalboard or amp is driven or how it sounds; only the
    pedal controls, Gain and Master shape drive and tone.
*/
class AmpEngine
{
public:
    static constexpr int maxChannels = 2;
    static constexpr int oversamplingLog2 = 2; // 4x oversampling

    AmpEngine();
    ~AmpEngine();

    /** Allocates the oversampler and filter state. Call before processing. */
    void prepare (double sampleRate, int maximumBlockSize, int numChannels);

    /** Clears filter, oversampler and delay state without changing parameters. */
    void reset();

    /** Updates the targets of the internal parameter smoothers. */
    void setParameters (const AmpParams& newParameters);

    /** Processes in place. Chunks larger than the prepared block size safely. */
    void process (juce::AudioBuffer<float>& buffer);

    int getLatencySamples() const noexcept                 { return latencySamples; }
    bool isPrepared() const noexcept                       { return prepared; }
    double getOversampledSampleRate() const noexcept       { return oversampledRate; }
    int getPreparedBlockSize() const noexcept              { return maxBlockSize; }
    int getPreparedChannels() const noexcept               { return numChannels; }

private:
    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    void updateOversampledCoefficients() noexcept;
    void processOversampledChunk (juce::dsp::AudioBlock<float>& oversampled) noexcept;
    void processBaseChunk (juce::AudioBuffer<float>& buffer, int offset, int count) noexcept;

    double baseSampleRate = 48000.0;
    double oversampledRate = 192000.0;
    int maxBlockSize = 0;
    int numChannels = 0;
    int latencySamples = 0;
    bool prepared = false;
    bool snapNextUpdate = true;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // Four-pedal board runs at the host rate ahead of the oversampled core.
    Pedalboard pedalboard;
    Pedalboard::Params pedalboardParams;

    // Neutral trims and bypass mix run at the host sample rate.
    Smoothed inputTrimSm, outputTrimSm, bypassMixSm;

    // Amp controls run at the oversampled rate.
    Smoothed driveSm, bassSm, middleSm, trebleSm, contourSm, masterSm, brightSm;

    // Tone stack (oversampled).
    Biquad brightShelf, stage1Coupling, bassShelf, midPeak, trebleShelf;
    Biquad contourLowShelf, contourPeak, contourHighShelf, stage2Coupling;

    // Output transformer and speaker voicing (oversampled).
    Biquad cabHighPass, cabLowResonance, cabLowMidDip, cabPresence, cabLowPassA, cabLowPassB;

    // DC blocker at the host rate.
    Biquad outputDcBlocker;

    // Aligned dry path for transparent, click-free bypass.
    std::vector<float> dryDelay;
    int dryDelayPosition = 0;
    juce::AudioBuffer<float> dryScratch;

    int controlCountdown = 0;
    static constexpr int controlInterval = 32; // oversampled samples between coefficient updates

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmpEngine)
};
} // namespace latete::dsp
