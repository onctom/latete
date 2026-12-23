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

juce::String formatPedalSwitch (bool enabled)
{
    return enabled ? "On" : "Off";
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

//==============================================================================
// Pedalboard conversions and display formatting.
float compSensitivityToThresholdDb (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return -6.0f - 42.0f * normalised;
}

float compAttackToMs (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return 0.2f * std::pow (200.0f, normalised);
}

float driveGainToLinear (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return std::pow (10.0f, 1.5f * normalised);
}

float driveToneToHz (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return 600.0f * std::pow (10.0f, normalised);
}

float modRateToHz (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return 0.05f * std::pow (120.0f, normalised);
}

float modDepthToAmount (float knob) noexcept
{
    return juce::jlimit (knobMin, knobMax, knob) / knobMax;
}

float modMixToAmount (float knob) noexcept
{
    return juce::jlimit (knobMin, knobMax, knob) / knobMax;
}

float delayTimeToSeconds (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return 0.02f * std::pow (40.0f, normalised);
}

float delayReverbToSeconds (float knob) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knob) / knobMax;
    return 0.2f * std::pow (20.0f, normalised);
}

float delayMixToAmount (float knob) noexcept
{
    return juce::jlimit (knobMin, knobMax, knob) / knobMax;
}

juce::String formatCompSensitivity (float knobValue)
{
    return juce::String (compSensitivityToThresholdDb (knobValue), 1) + " dB";
}

juce::String formatAttackMs (float knobValue)
{
    const auto ms = compAttackToMs (knobValue);
    return (ms < 10.0f ? juce::String (ms, 2) : juce::String (ms, 1)) + " ms";
}

juce::String formatDriveGain (float knobValue)
{
    return "x" + juce::String (driveGainToLinear (knobValue), 2);
}

juce::String formatToneHz (float knobValue)
{
    const auto hz = driveToneToHz (knobValue);

    if (hz >= 1000.0f)
        return juce::String (hz / 1000.0f, 2) + " kHz";

    return juce::String (hz, 0) + " Hz";
}

juce::String formatRateHz (float knobValue)
{
    return juce::String (modRateToHz (knobValue), 2) + " Hz";
}

juce::String formatPercent (float amountOrKnob, bool knobInput)
{
    const auto amount = knobInput ? juce::jlimit (knobMin, knobMax, amountOrKnob) / knobMax
                                  : juce::jlimit (0.0f, 1.0f, amountOrKnob);
    return juce::String (static_cast<int> (std::lround (amount * 100.0f))) + "%";
}

juce::String formatDelayMs (float knobValue)
{
    const auto ms = delayTimeToSeconds (knobValue) * 1000.0f;
    return juce::String (static_cast<int> (std::lround (ms))) + " ms";
}

juce::String formatReverbSeconds (float knobValue)
{
    const auto seconds = delayReverbToSeconds (knobValue);

    if (seconds < 1.0f)
        return juce::String (static_cast<int> (std::lround (seconds * 1000.0f))) + " ms";

    return juce::String (seconds, 2) + " s";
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
    params.reserve (26);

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

    // Pedalboard: Compressor, Tube Drive, Modulation, Delay + Reverb.
    const auto pedalSwitchText = [] (bool value, int) { return Params::formatPedalSwitch (value); };
    const auto percentText = [] (float value, int) { return Params::formatPercent (value, true); };

    addSwitch (ParamID::compEnabled, "Compressor", Defaults::compEnabled, pedalSwitchText);
    addKnob (ParamID::compLevel, "Comp Level", Defaults::compLevel, trimText, trimFromText);
    addKnob (ParamID::compSens, "Comp Sens", Defaults::compSens,
             [] (float value, int) { return Params::formatCompSensitivity (value); }, unitFromText);
    addKnob (ParamID::compAttack, "Comp Attack", Defaults::compAttack,
             [] (float value, int) { return Params::formatAttackMs (value); }, unitFromText);

    addSwitch (ParamID::driveEnabled, "Drive", Defaults::driveEnabled, pedalSwitchText);
    addKnob (ParamID::driveGain, "Drive Gain", Defaults::driveGain,
             [] (float value, int) { return Params::formatDriveGain (value); }, unitFromText);
    addKnob (ParamID::driveTone, "Drive Tone", Defaults::driveTone,
             [] (float value, int) { return Params::formatToneHz (value); }, unitFromText);
    addKnob (ParamID::driveLevel, "Drive Level", Defaults::driveLevel, trimText, trimFromText);

    addSwitch (ParamID::modEnabled, "Modulation", Defaults::modEnabled, pedalSwitchText);
    addKnob (ParamID::modRate, "Mod Rate", Defaults::modRate,
             [] (float value, int) { return Params::formatRateHz (value); }, unitFromText);
    addKnob (ParamID::modDepth, "Mod Depth", Defaults::modDepth, percentText, unitFromText);
    addKnob (ParamID::modMix, "Mod Mix", Defaults::modMix, percentText, unitFromText);

    addSwitch (ParamID::delayEnabled, "Delay + Reverb", Defaults::delayEnabled, pedalSwitchText);
    addKnob (ParamID::delayTime, "Delay Time", Defaults::delayTime,
             [] (float value, int) { return Params::formatDelayMs (value); }, unitFromText);
    addKnob (ParamID::delayReverb, "Reverb Decay", Defaults::delayReverb,
             [] (float value, int) { return Params::formatReverbSeconds (value); }, unitFromText);
    addKnob (ParamID::delayMix, "Delay Mix", Defaults::delayMix, percentText, unitFromText);

    return { params.begin(), params.end() };
}

//==============================================================================
namespace PedalboardParameters
{
void RawPointers::cache (juce::AudioProcessorValueTreeState& state)
{
    compEnabled  = state.getRawParameterValue (ParamID::compEnabled);
    compLevel    = state.getRawParameterValue (ParamID::compLevel);
    compSens     = state.getRawParameterValue (ParamID::compSens);
    compAttack   = state.getRawParameterValue (ParamID::compAttack);
    driveEnabled = state.getRawParameterValue (ParamID::driveEnabled);
    driveGain    = state.getRawParameterValue (ParamID::driveGain);
    driveTone    = state.getRawParameterValue (ParamID::driveTone);
    driveLevel   = state.getRawParameterValue (ParamID::driveLevel);
    modEnabled   = state.getRawParameterValue (ParamID::modEnabled);
    modRate      = state.getRawParameterValue (ParamID::modRate);
    modDepth     = state.getRawParameterValue (ParamID::modDepth);
    modMix       = state.getRawParameterValue (ParamID::modMix);
    delayEnabled = state.getRawParameterValue (ParamID::delayEnabled);
    delayTime    = state.getRawParameterValue (ParamID::delayTime);
    delayReverb  = state.getRawParameterValue (ParamID::delayReverb);
    delayMix     = state.getRawParameterValue (ParamID::delayMix);
}

dsp::Pedalboard::Params toParams (const RawPointers& raw) noexcept
{
    auto floatValue = [] (const std::atomic<float>* pointer, float fallback) noexcept
    {
        return pointer != nullptr ? pointer->load() : fallback;
    };

    auto flagValue = [] (const std::atomic<float>* pointer, bool fallback) noexcept
    {
        return pointer != nullptr ? pointer->load() > 0.5f : fallback;
    };

    dsp::Pedalboard::Params pedals;

    pedals.compressor.enabled     = flagValue (raw.compEnabled, Defaults::compEnabled);
    pedals.compressor.thresholdDb = Params::compSensitivityToThresholdDb (
        floatValue (raw.compSens, Defaults::compSens));
    pedals.compressor.attackMs    = Params::compAttackToMs (floatValue (raw.compAttack, Defaults::compAttack));
    pedals.compressor.levelGain   = Params::trimToGain (floatValue (raw.compLevel, Defaults::compLevel));

    pedals.drive.enabled   = flagValue (raw.driveEnabled, Defaults::driveEnabled);
    pedals.drive.gain      = Params::driveGainToLinear (floatValue (raw.driveGain, Defaults::driveGain));
    pedals.drive.toneHz    = Params::driveToneToHz (floatValue (raw.driveTone, Defaults::driveTone));
    pedals.drive.levelGain = Params::trimToGain (floatValue (raw.driveLevel, Defaults::driveLevel));

    pedals.phaser.enabled = flagValue (raw.modEnabled, Defaults::modEnabled);
    pedals.phaser.rateHz  = Params::modRateToHz (floatValue (raw.modRate, Defaults::modRate));
    pedals.phaser.depth   = Params::modDepthToAmount (floatValue (raw.modDepth, Defaults::modDepth));
    pedals.phaser.mix     = Params::modMixToAmount (floatValue (raw.modMix, Defaults::modMix));

    pedals.delay.enabled       = flagValue (raw.delayEnabled, Defaults::delayEnabled);
    pedals.delay.delaySeconds  = Params::delayTimeToSeconds (floatValue (raw.delayTime, Defaults::delayTime));
    pedals.delay.reverbSeconds = Params::delayReverbToSeconds (
        floatValue (raw.delayReverb, Defaults::delayReverb));
    pedals.delay.mix = Params::delayMixToAmount (floatValue (raw.delayMix, Defaults::delayMix));

    return pedals;
}
} // namespace PedalboardParameters
} // namespace latete
