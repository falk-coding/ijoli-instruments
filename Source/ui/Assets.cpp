#include "Assets.h"
#include "Theme.h"
#include <BinaryData.h>

namespace mdl4::ui
{
namespace
{
    // BinaryData gör "knob_small.png" till "knob_small_png".
    juce::String resourceName (const char* fileName)
    {
        juce::String s (fileName);
        juce::String out;
        for (auto c : s)
        {
            if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '_') out << juce::String::charToString (c);
            else if (c == '.') out << "_";
        }
        return out;
    }
}

juce::Image assets::image (const char* fileName)
{
    int size = 0;
    if (auto* data = Mdl4Assets::getNamedResource (resourceName (fileName).toRawUTF8(), size))
        return juce::ImageCache::getFromMemory (data, size);
    return {};
}

namespace
{
    juce::Typeface::Ptr face (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    juce::Font make (juce::Typeface::Ptr tf, float height, float kerning)
    {
        if (tf == nullptr) return juce::Font (juce::FontOptions (height)).withExtraKerningFactor (kerning);
        return juce::Font (juce::FontOptions (tf).withHeight (height)).withExtraKerningFactor (kerning);
    }
}

juce::Font theme::labelFont (float height, bool bold)
{
    static auto b = face (Mdl4Assets::texgyreheroscnbold_otf, Mdl4Assets::texgyreheroscnbold_otfSize);
    static auto r = face (Mdl4Assets::texgyreheroscnregular_otf, Mdl4Assets::texgyreheroscnregular_otfSize);
    return make (bold ? b : r, height, 0.06f);
}

juce::Font theme::headFont (float height)
{
    static auto b = face (Mdl4Assets::texgyreherosbold_otf, Mdl4Assets::texgyreherosbold_otfSize);
    return make (b, height, 0.14f);
}

juce::Font theme::brandFont (float height)
{
    static auto b = face (Mdl4Assets::MichromaRegular_ttf, Mdl4Assets::MichromaRegular_ttfSize);
    return make (b, height, 0.0f);
}

juce::Font theme::monoFont (float height)
{
    static auto b = face (Mdl4Assets::DejaVuSansMonoBold_ttf, Mdl4Assets::DejaVuSansMonoBold_ttfSize);
    return make (b, height, 0.0f);
}
} // namespace mdl4::ui
