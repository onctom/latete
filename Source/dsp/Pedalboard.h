#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <vector>

namespace latete::dsp
{
//==============================================================================
/** Four pedals processed in series at the amp input, before the valve core:


        Compressor -> Tube Drive -> Modulation (phaser) -> Delay + Reverb

    Each pedal has its own click-free engage crossfade.  When a pedal is fully
    bypassed its processing is skipped and its state is reset, so a freshly
    engaged delay or reverb starts from silence rather than replaying stale
    audio.
*/
class Pedalboard
{
public:
    struct CompressorParams
    {
        bool  enabled     = false;
        float thresholdDb = -27.0f;  // -48 dB (low sensitivity) .. -6 dB
        float attackMs    = 2.83f;   // 0.2 ms .. 40 ms
        float levelGain   = 1.0f;    // output trim into the amp input
    };

    struct DriveParams
    {
        bool  enabled   = false;
        float gain      = 5.62f;     // 1x .. 31.6x pre-gain into the clipper
        float toneHz    = 1900.0f;   // post-clipping low-pass corner, 600 Hz .. 6 kHz
        float levelGain = 1.0f;
    };

    struct PhaserParams
    {
        bool  enabled = false;
        float rateHz  = 0.55f;       // 0.05 Hz .. 6 Hz
        float depth   = 0.5f;        // 0 .. 1 LFO sweep width
        float mix     = 0.5f;        // 0 .. 1 dry/wet balance
    };

    struct DelayReverbParams
    {
        bool  enabled       = false;
        float delaySeconds  = 0.25f; // 20 ms .. 800 ms
        float reverbSeconds = 1.26f; // RT60 0.2 s .. 4 s
        float mix           = 0.5f;  // 0 .. 1 dry/wet balance
    };

    struct Params
    {
        CompressorParams compressor;
        DriveParams drive;
        PhaserParams phaser;
        DelayReverbParams delay;
    };

    Pedalboard();
    ~Pedalboard();

    /** Allocates delay/reverb lines and resets all pedals. Call when audio is stopped. */
    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void release();

    /** Clears every stage delay, filter and envelope and re-arms the engage ramps. */
    void reset() noexcept;

    /** Audio-thread only. Processes the pedalboard in place over the given range. */
    void process (juce::AudioBuffer<float>& buffer,
                  int numChannels,
                  int offset,
                  int numSamples,
                  const Params& params) noexcept;

private:
    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    struct CompressorState
    {
        float envelope = 0.0f;
    };

    struct DriveState
    {
        float lowPass = 0.0f;
        float dcPrevIn = 0.0f;
        float dcPrevOut = 0.0f;
    };

    struct PhaserState
    {
        std::array<float, 4> xPrev {};
        std::array<float, 4> yPrev {};
    };

    struct DelayReverbState
    {
        std::vector<float> delayLine;
        int delayWrite = 0;

        std::array<std::vector<float>, 4> combs;
        std::array<int, 4> combIndex {};
        std::array<float, 4> combDamped {};

        std::array<std::vector<float>, 2> allPass;
        std::array<int, 2> allPassIndex {};

        void clear();
    };

    void prepareDelayReverb (double sampleRate, int numChannels);
    void resetCompressor() noexcept;
    void resetDrive() noexcept;
    void resetPhaser() noexcept;
    void resetDelayReverb() noexcept;

    double sampleRate = 48000.0;
    double sampleRateScale = 1.0;
    bool prepared = false;
    int maxChannels = 2;

    std::array<CompressorState, 2> compressorState {};
    std::array<DriveState, 2> driveState {};
    std::array<PhaserState, 2> phaserState {};
    std::array<DelayReverbState, 2> delayState {};

    int delayLineSize = 0;
    std::array<int, 4> combLengths {};
    std::array<int, 2> allPassLengths {};

    bool compressorEngaged = false;
    bool driveEngaged = false;
    bool phaserEngaged = false;
    bool delayEngaged = false;

    Smoothed compressorEnable;
    Smoothed compressorLevel;
    Smoothed compressorThreshold;
    Smoothed driveEnable;
    Smoothed driveGain;
    Smoothed driveTone;
    Smoothed driveLevel;
    Smoothed phaserEnable;
    Smoothed phaserRate;
    Smoothed phaserDepth;
    Smoothed phaserMix;
    Smoothed delayEnable;
    Smoothed delayTimeSamples;
    Smoothed delayMix;

    double phaserLfoPhase = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Pedalboard)
};
} // namespace latete::dsp
