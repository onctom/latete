#include "Parameters.h"

#include <cmath>

namespace latete::Params
{
float dbToGain (float decibels) noexcept
{
    return std::pow (10.0f, decibels / 20.0f);
}

float gainToDb (float gain) noexcept
{
    return 20.0f * std::log10 (juce::jmax (gain, 1.0e-9f));
}

float trimToGain (float knobValue) noexcept
{
    const auto knob = juce::jlimit (knobMin, knobMax, knobValue);

    // The bottom of the travel is true silence; everything above it follows
    // a piecewise-linear dB law so the centre detent is exactly unity.
    if (knob <= 0.0001f)
        return 0.0f;

    const auto normalised = knob / knobMax;

    const auto decibels = normalised <= 0.5f
                              ? -24.0f + 48.0f * normalised   // -24 dB .. 0 dB
                              : 24.0f * normalised - 12.0f;   // 0 dB .. +12 dB

    return dbToGain (decibels);
}

float driveToDb (float gainKnob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, gainKnob) / knobMax;
    return maxDriveDb * std::pow (normalised, 1.25f);
}

float driveToLinear (float gainKnob) noexcept
{
    return dbToGain (driveToDb (gainKnob));
}

float masterToGain (float masterKnob) noexcept
{
    const auto knob = juce::jlimit (knobMin, knobMax, masterKnob);

    if (knob <= 0.0001f)
        return 0.0f;

    const auto normalised = knob / knobMax;

    // Below the centre detent the master simply attenuates the power stage.
    // Above it, the extra level pushes the output valves into musical
    // compression without ever reaching hard clipping.
    const auto decibels = normalised <= 0.5f
                              ? -60.0f + 120.0f * normalised
                              : maxMasterBoostDb * (2.0f * normalised - 1.0f);

    return dbToGain (decibels);
}

float bassToDb (float bassKnob) noexcept
{
    return (juce::jlimit (knobMin, knobMax, bassKnob) - 5.0f) * 1.8f;
}

float middleToDb (float middleKnob) noexcept
{
    return (juce::jlimit (knobMin, knobMax, middleKnob) - 5.0f) * 1.7f;
}

float trebleToDb (float trebleKnob) noexcept
{
    // A small baked-in touch of air keeps the centre position from sounding
    // dull; the whole range spans roughly -7 dB to +9 dB.
    return (juce::jlimit (knobMin, knobMax, trebleKnob) - 5.0f) * 1.6f + 0.7f;
}

float contourToAmount (float contourKnob) noexcept
{
    return juce::jlimit (knobMin, knobMax, contourKnob) / knobMax;
}

juce::String formatTrimDb (float knobValue)
{
    const auto gain = trimToGain (knobValue);

    if (gain <= 1.0e-5f)
        return "-inf dB";

    const auto decibels = gainToDb (gain);

    if (std::abs (decibels) < 0.05f)
        return "0.0 dB";

    return (decibels > 0.0f ? "+" : "") + juce::String (decibels, 1) + " dB";
}

juce::String formatUnitValue (float knobValue)
{
    return juce::String (knobValue, 1);
}

juce::String formatBright (bool brightEnabled)
{
    return brightEnabled ? "On" : "Off";
}

juce::String formatBypass (bool bypassed)
{
    return bypassed ? "Bypassed" : "Active";
}

float parseTrimDb (const juce::String& text)
{
    const auto cleaned = text.trim().toLowerCase();

    if (cleaned.contains ("inf"))
        return 0.0f;

    const auto decibels = cleaned.retainCharacters ("-+0123456789.").getFloatValue();

    if (decibels <= -24.0f)
        return 0.0f;

    const auto clampedDb = juce::jlimit (trimMinDb, trimMaxDb, decibels);
    const auto normalised = clampedDb <= 0.0f
                                ? (clampedDb - (-24.0f)) / 48.0f
                                : (clampedDb + 12.0f) / 24.0f;

    return juce::jlimit (knobMin, knobMax, normalised * knobMax);
}
} // namespace latete::Params

//==============================================================================
namespace latete
{
namespace
{
juce::NormalisableRange<float> makeKnobRange()
{
    return juce::NormalisableRange<float> (Params::knobMin, Params::knobMax, 0.01f);
}

float parseUnitValue (const juce::String& text)
{
    return juce::jlimit (Params::knobMin,
                         Params::knobMax,
                         text.retainCharacters ("-+0123456789.").getFloatValue());
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (10);

    auto addKnob = [&params] (const char* id,
                              const juce::String& name,
                              float defaultValue,
                              std::function<juce::String (float, int)> toText,
                              std::function<float (const juce::String&)> fromText)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 },
            name,
            makeKnobRange(),
            defaultValue,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction (std::move (toText))
                .withValueFromStringFunction (std::move (fromText))));
    };

    auto addSwitch = [&params] (const char* id,
                                const juce::String& name,
                                bool defaultValue,
                                std::function<juce::String (bool, int)> toText)
    {
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { id, 1 },
            name,
            defaultValue,
            juce::AudioParameterBoolAttributes()
                .withStringFromValueFunction (std::move (toText))));
    };

    const auto unitText = [] (float value, int) { return Params::formatUnitValue (value); };
    const auto unitFromText = [] (const juce::String& text) { return parseUnitValue (text); };
    const auto trimText = [] (float value, int) { return Params::formatTrimDb (value); };
    const auto trimFromText = [] (const juce::String& text) { return Params::parseTrimDb (text); };

    // Front-panel order, left to right: Input Volume, Gain, Bass, Middle,
    // Treble, Contour, Master, Output Volume, Bright, Active/Bypass.
    addKnob (ParamID::inputVolume, "Input Volume", Defaults::inputVolume, trimText, trimFromText);
    addKnob (ParamID::gain, "Gain", Defaults::gain, unitText, unitFromText);
    addKnob (ParamID::bass, "Bass", Defaults::bass, unitText, unitFromText);
    addKnob (ParamID::middle, "Middle", Defaults::middle, unitText, unitFromText);
    addKnob (ParamID::treble, "Treble", Defaults::treble, unitText, unitFromText);
    addKnob (ParamID::contour, "Contour", Defaults::contour, unitText, unitFromText);
    addKnob (ParamID::master, "Master", Defaults::master, unitText, unitFromText);
    addKnob (ParamID::outputVolume, "Output Volume", Defaults::outputVolume, trimText, trimFromText);

    addSwitch (ParamID::bright, "Bright Boost", Defaults::bright,
               [] (bool value, int) { return Params::formatBright (value); });
    addSwitch (ParamID::bypass, "Bypass", Defaults::bypass,
               [] (bool value, int) { return Params::formatBypass (value); });

    return { params.begin(), params.end() };
}
} // namespace latete
