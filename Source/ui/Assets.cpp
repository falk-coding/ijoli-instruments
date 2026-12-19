#include "Assets.h"
#include "Theme.h"
#include <BinaryData.h>

namespace blatim::ui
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
    if (auto* data = BlatimAssets::getNamedResource (resourceName (fileName).toRawUTF8(), size))
        return juce::ImageCache::getFromMemory (data, size);
    return {};
}

int assets::Filmstrip::frames() const noexcept
{
    if (! img.isValid()) return 0;
    const int w = img.getWidth(), h = img.getHeight();
    return vertical ? juce::jmax (1, h / juce::jmax (1, w)) : juce::jmax (1, w / juce::jmax (1, h));
}

void assets::Filmstrip::draw (juce::Graphics& g, juce::Rectangle<float> area, float pos01) const
{
    const int n = frames();
    if (n == 0) return;
    const int idx = juce::jlimit (0, n - 1, juce::roundToInt (pos01 * (float) (n - 1)));
    const int side = vertical ? img.getWidth() : img.getHeight();
    const auto src = vertical ? juce::Rectangle<int> (0, idx * side, side, side) : juce::Rectangle<int> (idx * side, 0, side, side);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (img, area.getX(), area.getY(), area.getWidth(), area.getHeight(), src.getX(), src.getY(), src.getWidth(), src.getHeight());
}

assets::Filmstrip assets::filmstrip (const char* fileName)
{
    Filmstrip f;
    f.img = image (fileName);
    if (f.img.isValid()) f.vertical = f.img.getHeight() >= f.img.getWidth();
    return f;
}

juce::Font theme::silkFont (float height, bool bold)
{
    static juce::Typeface::Ptr tfBold = juce::Typeface::createSystemTypefaceFor (
        BlatimAssets::DejaVuSansMonoBold_ttf, (size_t) BlatimAssets::DejaVuSansMonoBold_ttfSize);
    static juce::Typeface::Ptr tfReg = juce::Typeface::createSystemTypefaceFor (
        BlatimAssets::DejaVuSansMono_ttf, (size_t) BlatimAssets::DejaVuSansMono_ttfSize);
    auto tf = bold ? tfBold : tfReg;
    if (tf != nullptr) return juce::Font (juce::FontOptions (tf).withHeight (height));
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}
} // namespace blatim::ui
