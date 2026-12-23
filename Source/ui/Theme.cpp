#include "Theme.h"

#include "LaTeteAssets.h"

#include <cmath>

namespace latete::ui
{
namespace
{
juce::Typeface::Ptr makeTypeface (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};

    return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
}

const juce::Typeface::Ptr& mediumTypeface()
{
    static const auto typeface = makeTypeface (LaTeteAssets::BarlowCondensedMedium_ttf,
                                               LaTeteAssets::BarlowCondensedMedium_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& semiBoldTypeface()
{
    static const auto typeface = makeTypeface (LaTeteAssets::BarlowCondensedSemiBold_ttf,
                                               LaTeteAssets::BarlowCondensedSemiBold_ttfSize);
    return typeface;
}
} // namespace

juce::Font labelFont (float height, bool semiBold, float tracking)
{
    const auto& typeface = semiBold ? semiBoldTypeface() : mediumTypeface();
    return juce::Font (juce::FontOptions (typeface).withHeight (height))
        .withExtraKerningFactor (tracking);
}

const juce::Image& skinImage()
{
    static const auto image = []
    {
        return juce::ImageFileFormat::loadFrom (LaTeteAssets::LaTeteSkin_jpg,
                                                static_cast<size_t> (LaTeteAssets::LaTeteSkin_jpgSize));
    }();

    return image;
}

const juce::Image& logoImage()
{
    static const auto image = []
    {
        return juce::ImageFileFormat::loadFrom (LaTeteAssets::onctom_logo_png,
                                                static_cast<size_t> (LaTeteAssets::onctom_logo_pngSize));
    }();

    return image;
}

const juce::Image& pedalboardImage()
{
    static const auto image = []
    {
        return juce::ImageFileFormat::loadFrom (LaTeteAssets::PedalboardSkin_jpg,
                                                static_cast<size_t> (LaTeteAssets::PedalboardSkin_jpgSize));
    }();

    return image;
}

void drawBrandLogo (juce::Graphics& g)
{
    const auto& image = logoImage();

    if (! image.isValid())
        return;

    const auto destination = layout::logoContent;
    const auto sample = layout::logoSampleBounds;

    {
        // A soft dark seat behind the mark separates it from the concrete
        // backdrop and from the corner of the amp case.
        juce::ColourGradient seat (juce::Colour (0x88000000),
                                   destination.getCentreX(), destination.getCentreY(),
                                   juce::Colour (0x00000000),
                                   destination.getCentreX() + 1.0f, destination.getCentreY(), true);
        seat.addColour (0.58, juce::Colour (0x44000000));
        g.setGradientFill (seat);
        g.fillEllipse (destination.expanded (12.0f, 9.0f));
    }

    juce::Graphics::ScopedSaveState state (g);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (0.97f);
    g.drawImage (image,
                 juce::roundToInt (destination.getX()),
                 juce::roundToInt (destination.getY()),
                 juce::roundToInt (destination.getWidth()),
                 juce::roundToInt (destination.getHeight()),
                 juce::roundToInt (sample.getX()),
                 juce::roundToInt (sample.getY()),
                 juce::roundToInt (sample.getWidth()),
                 juce::roundToInt (sample.getHeight()));
}

void drawLabel (juce::Graphics& g,
                const juce::String& text,
                juce::Rectangle<float> area,
                float fontSize,
                juce::Colour textColour,
                float tracking)
{
    if (text.isEmpty())
        return;

    g.setFont (labelFont (fontSize, true, tracking));

    // Engraved shadow first, then the crisp white lettering.
    g.setColour (juce::Colours::black.withAlpha (0.86f));
    g.drawText (text, area.translated (0.0f, 1.25f), juce::Justification::centred, false);

    g.setColour (textColour);
    g.drawText (text, area, juce::Justification::centred, false);
}
} // namespace latete::ui
