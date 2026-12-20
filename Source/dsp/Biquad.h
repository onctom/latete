#pragma once

#include <algorithm>
#include <cmath>

namespace latete::dsp
{
//==============================================================================
/** A compact stereo second-order IIR section using Robert Bristow-Johnson's
    cookbook coefficients. Coefficients and state are kept in double precision
    so that the filters stay well behaved even when the amp runs at 4x
    oversampling on high-sample-rate sessions.
*/
struct Biquad
{
    static constexpr int maxChannels = 2;

    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1[maxChannels] { 0.0, 0.0 };
    double z2[maxChannels] { 0.0, 0.0 };

    void reset() noexcept
    {
        for (int channel = 0; channel < maxChannels; ++channel)
        {
            z1[channel] = 0.0;
            z2[channel] = 0.0;
        }
    }

    inline float process (int channel, float sample) noexcept
    {
        const auto x = static_cast<double> (sample);
        const auto y = b0 * x + z1[channel];
        z1[channel] = b1 * x - a1 * y + z2[channel];
        z2[channel] = b2 * x - a2 * y;
        return static_cast<float> (y);
    }

    //==========================================================================
    void setLowShelf (double sampleRate, double frequency, double gainDb, double slope = 0.8) noexcept
    {
        const auto A = std::pow (10.0, gainDb / 40.0);
        const auto w = omega (sampleRate, frequency);
        const auto c = std::cos (w);
        const auto alpha = std::sin (w) * 0.5 * std::sqrt ((A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0);
        const auto twoRootAAlpha = 2.0 * std::sqrt (A) * alpha;

        set (A * ((A + 1.0) - (A - 1.0) * c + twoRootAAlpha),
             2.0 * A * ((A - 1.0) - (A + 1.0) * c),
             A * ((A + 1.0) - (A - 1.0) * c - twoRootAAlpha),
             (A + 1.0) + (A - 1.0) * c + twoRootAAlpha,
             -2.0 * ((A - 1.0) + (A + 1.0) * c),
             (A + 1.0) + (A - 1.0) * c - twoRootAAlpha);
    }

    void setHighShelf (double sampleRate, double frequency, double gainDb, double slope = 0.8) noexcept
    {
        const auto A = std::pow (10.0, gainDb / 40.0);
        const auto w = omega (sampleRate, frequency);
        const auto c = std::cos (w);
        const auto alpha = std::sin (w) * 0.5 * std::sqrt ((A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0);
        const auto twoRootAAlpha = 2.0 * std::sqrt (A) * alpha;

        set (A * ((A + 1.0) + (A - 1.0) * c + twoRootAAlpha),
             -2.0 * A * ((A - 1.0) + (A + 1.0) * c),
             A * ((A + 1.0) + (A - 1.0) * c - twoRootAAlpha),
             (A + 1.0) - (A - 1.0) * c + twoRootAAlpha,
             2.0 * ((A - 1.0) - (A + 1.0) * c),
             (A + 1.0) - (A - 1.0) * c - twoRootAAlpha);
    }

    void setPeaking (double sampleRate, double frequency, double gainDb, double q) noexcept
    {
        const auto A = std::pow (10.0, gainDb / 40.0);
        const auto w = omega (sampleRate, frequency);
        const auto c = std::cos (w);
        const auto alpha = std::sin (w) / (2.0 * std::max (q, 0.05));

        set (1.0 + alpha * A, -2.0 * c, 1.0 - alpha * A,
             1.0 + alpha / A, -2.0 * c, 1.0 - alpha / A);
    }

    void setHighPass (double sampleRate, double frequency, double q = 0.7071067811865476) noexcept
    {
        const auto w = omega (sampleRate, frequency);
        const auto c = std::cos (w);
        const auto alpha = std::sin (w) / (2.0 * std::max (q, 0.05));

        set ((1.0 + c) * 0.5, -(1.0 + c), (1.0 + c) * 0.5,
             1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

    void setLowPass (double sampleRate, double frequency, double q = 0.7071067811865476) noexcept
    {
        const auto w = omega (sampleRate, frequency);
        const auto c = std::cos (w);
        const auto alpha = std::sin (w) / (2.0 * std::max (q, 0.05));

        set ((1.0 - c) * 0.5, 1.0 - c, (1.0 - c) * 0.5,
             1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

private:
    static double omega (double sampleRate, double frequency) noexcept
    {
        const auto safeRate = std::max (sampleRate, 8000.0);
        const auto clamped = std::clamp (frequency, 5.0, safeRate * 0.45);
        return 2.0 * 3.14159265358979323846 * clamped / safeRate;
    }

    void set (double nb0, double nb1, double nb2,
              double na0, double na1, double na2) noexcept
    {
        const auto inverseA0 = 1.0 / na0;
        b0 = nb0 * inverseA0;
        b1 = nb1 * inverseA0;
        b2 = nb2 * inverseA0;
        a1 = na1 * inverseA0;
        a2 = na2 * inverseA0;
    }
};
} // namespace latete::dsp
