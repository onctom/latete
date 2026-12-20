#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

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

float parseTrimDb (const juce::String& text);
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace latete
