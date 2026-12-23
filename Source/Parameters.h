#pragma once

#include "dsp/Pedalboard.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace latete
{
//==============================================================================
/** Parameter identifiers shared by the processor, editor, DSP and tests. */
namespace ParamID
{
inline constexpr const char* inputVolume  = "inputVolume";
inline constexpr const char* gain         = "gain";
inline constexpr const char* bass         = "bass";
inline constexpr const char* middle       = "middle";
inline constexpr const char* treble       = "treble";
inline constexpr const char* contour      = "contour";
inline constexpr const char* master       = "master";
inline constexpr const char* outputVolume = "outputVolume";
inline constexpr const char* bright       = "bright";
inline constexpr const char* bypass       = "bypass";

// Pedalboard (at the amp input, ahead of the valve core): each pedal has an engage switch plus three knobs.
inline constexpr const char* compEnabled  = "compEnabled";
inline constexpr const char* compLevel    = "compLevel";
inline constexpr const char* compSens     = "compSens";
inline constexpr const char* compAttack   = "compAttack";
inline constexpr const char* driveEnabled = "driveEnabled";
inline constexpr const char* driveGain    = "driveGain";
inline constexpr const char* driveTone    = "driveTone";
inline constexpr const char* driveLevel   = "driveLevel";
inline constexpr const char* modEnabled   = "modEnabled";
inline constexpr const char* modRate      = "modRate";
inline constexpr const char* modDepth     = "modDepth";
inline constexpr const char* modMix       = "modMix";
inline constexpr const char* delayEnabled = "delayEnabled";
inline constexpr const char* delayTime    = "delayTime";
inline constexpr const char* delayReverb  = "delayReverb";
inline constexpr const char* delayMix     = "delayMix";
} // namespace ParamID

//==============================================================================
/** Factory defaults, shared by the parameter layout, editor, DSP and tests. */
namespace Defaults
{
inline constexpr float inputVolume  = 5.0f;  // 0 dB trim
inline constexpr float gain         = 4.0f;  // warm, clean-ish edge
inline constexpr float bass         = 5.0f;  // flat
inline constexpr float middle       = 5.0f;  // flat
inline constexpr float treble       = 5.0f;  // gentle sparkle
inline constexpr float contour      = 2.5f;  // light mid scoop
inline constexpr float master       = 5.0f;  // 0 dB
inline constexpr float outputVolume = 5.0f;  // 0 dB trim
inline constexpr bool  bright       = false;
inline constexpr bool  bypass       = false; // Active

// Pedalboard defaults: all pedals bypassed, knobs centred on their range.
inline constexpr bool  compEnabled  = false;
inline constexpr bool  driveEnabled = false;
inline constexpr bool  modEnabled   = false;
inline constexpr bool  delayEnabled = false;
inline constexpr float compLevel    = 5.0f;
inline constexpr float compSens     = 5.0f;
inline constexpr float compAttack   = 5.0f;
inline constexpr float driveGain    = 5.0f;
inline constexpr float driveTone    = 5.0f;
inline constexpr float driveLevel   = 5.0f;
inline constexpr float modRate      = 5.0f;
inline constexpr float modDepth     = 5.0f;
inline constexpr float modMix       = 5.0f;
inline constexpr float delayTime    = 5.0f;
inline constexpr float delayReverb  = 5.0f;
inline constexpr float delayMix     = 5.0f;
} // namespace Defaults

//==============================================================================
/** Panel markings, physical ranges and conversions used by the DSP. */
namespace Params
{
inline constexpr float knobMin = 0.0f;
inline constexpr float knobMax = 10.0f;

/** Input/Output Volume trims: 0 mutes, 5 is 0 dB, 10 is +12 dB. */
inline constexpr float trimMinDb = -24.0f;
inline constexpr float trimMaxDb = 12.0f;

/** Maximum gain-stage drive in dB at Gain = 10. */
inline constexpr float maxDriveDb = 30.0f;

/** Maximum power-stage boost in dB above Master = 5 (0 dB). */
inline constexpr float maxMasterBoostDb = 9.0f;

/** Fixed bright-boost shelf. */
inline constexpr float brightShelfHz = 2400.0f;
inline constexpr float brightShelfDb = 4.0f;

float dbToGain (float decibels) noexcept;
float gainToDb (float gain) noexcept;

/** Clean, tone-neutral level trims (0..10 -> 0..13.5 linear gain). */
float trimToGain (float knobValue) noexcept;

/** Gain knob (0..10) to the first-stage drive in dB (0..30 dB). */
float driveToDb (float gainKnob) noexcept;
float driveToLinear (float gainKnob) noexcept;

/** Master knob (0..10): muted at 0, 0 dB at 5, +9 dB at 10. */
float masterToGain (float masterKnob) noexcept;

/** Three-band tone stack gains in dB. 5.0 is the flat centre position. */
float bassToDb (float bassKnob) noexcept;
float middleToDb (float middleKnob) noexcept;
float trebleToDb (float trebleKnob) noexcept;

/** Contour knob (0..10): 0 is flat, 10 is the deepest broad mid scoop. */
float contourToAmount (float contourKnob) noexcept;

juce::String formatTrimDb (float knobValue);
juce::String formatUnitValue (float knobValue);
juce::String formatBright (bool brightEnabled);
juce::String formatBypass (bool bypassed);
juce::String formatPedalSwitch (bool enabled);

float parseTrimDb (const juce::String& text);

/** Pedalboard knob laws (all knob inputs are 0..10). */
float compSensitivityToThresholdDb (float knob) noexcept; // -6 dB .. -48 dB
float compAttackToMs (float knob) noexcept;               // 0.2 ms .. 40 ms
float driveGainToLinear (float knob) noexcept;            // 1x .. 31.6x
float driveToneToHz (float knob) noexcept;                // 600 Hz .. 6 kHz
float modRateToHz (float knob) noexcept;                  // 0.05 Hz .. 6 Hz
float modDepthToAmount (float knob) noexcept;             // 0 .. 1
float modMixToAmount (float knob) noexcept;               // 0 .. 1
float delayTimeToSeconds (float knob) noexcept;           // 20 ms .. 800 ms
float delayReverbToSeconds (float knob) noexcept;         // 0.2 s .. 4 s
float delayMixToAmount (float knob) noexcept;             // 0 .. 1

juce::String formatCompSensitivity (float knobValue);
juce::String formatAttackMs (float knobValue);
juce::String formatDriveGain (float knobValue);
juce::String formatToneHz (float knobValue);
juce::String formatRateHz (float knobValue);
juce::String formatPercent (float amountOrKnob, bool knobInput = true);
juce::String formatDelayMs (float knobValue);
juce::String formatReverbSeconds (float knobValue);
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

//==============================================================================
/** Real-time-safe mapping from the 16 pedalboard APVTS parameters to
    dsp::Pedalboard::Params. */
namespace PedalboardParameters
{
struct RawPointers
{
    std::atomic<float>* compEnabled  = nullptr;
    std::atomic<float>* compLevel    = nullptr;
    std::atomic<float>* compSens     = nullptr;
    std::atomic<float>* compAttack   = nullptr;
    std::atomic<float>* driveEnabled = nullptr;
    std::atomic<float>* driveGain    = nullptr;
    std::atomic<float>* driveTone    = nullptr;
    std::atomic<float>* driveLevel   = nullptr;
    std::atomic<float>* modEnabled   = nullptr;
    std::atomic<float>* modRate      = nullptr;
    std::atomic<float>* modDepth     = nullptr;
    std::atomic<float>* modMix       = nullptr;
    std::atomic<float>* delayEnabled = nullptr;
    std::atomic<float>* delayTime    = nullptr;
    std::atomic<float>* delayReverb  = nullptr;
    std::atomic<float>* delayMix     = nullptr;

    void cache (juce::AudioProcessorValueTreeState& state);
};

dsp::Pedalboard::Params toParams (const RawPointers& raw) noexcept;
} // namespace PedalboardParameters
} // namespace latete
