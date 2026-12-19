#include "KeyboardDisplay.h"

namespace blatim::ui
{
namespace
{
    bool isBlack (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
}

KeyboardDisplay::KeyboardDisplay (const Flags& material, const Flags& sounding, int lowNote, int highNote)
    : mat (material), snd (sounding), lo (lowNote), hi (highNote)
{
    setInterceptsMouseClicks (false, false);
}

bool KeyboardDisplay::poll()
{
    bool changed = false;
    for (int n = 0; n < 128; ++n)
    {
        const bool m = mat[(size_t) n].load (std::memory_order_relaxed), s = snd[(size_t) n].load (std::memory_order_relaxed);
        changed |= (m != matNow[(size_t) n]) || (s != sndNow[(size_t) n]);
        matNow[(size_t) n] = m; sndNow[(size_t) n] = s;
    }
    return changed;
}

void KeyboardDisplay::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    // infälld bädd + filtlist
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (area);
    const float feltH = area.getHeight() * 0.07f;
    g.setColour (theme::felt);
    g.fillRect (area.withHeight (feltH).reduced (2.0f, 0.0f).translated (0, 2.0f));
    auto keys = area.reduced (2.0f).withTrimmedTop (feltH + 1.0f);

    int whites = 0;
    for (int n = lo; n <= hi; ++n) if (! isBlack (n)) ++whites;
    const float ww = keys.getWidth() / (float) whites;

    auto tint = [&] (juce::Colour base, int n)
    {
        if (sndNow[(size_t) n]) return base.interpolatedWith (theme::keyPlay, 0.55f);
        if (matNow[(size_t) n]) return base.interpolatedWith (theme::keyMat, 0.45f);
        return base;
    };

    // vita tangenter
    int wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlack (n)) continue;
        auto k = juce::Rectangle<float> (keys.getX() + (float) wi * ww, keys.getY(), ww, keys.getHeight()).reduced (0.7f, 0.0f);
        const bool down = sndNow[(size_t) n];
        const float lip = k.getHeight() * (down ? 0.035f : 0.075f);
        const auto col = tint (theme::keyWhite, n);
        g.setColour (col);
        g.fillRect (k.withTrimmedBottom (lip));
        g.setColour (tint (theme::keyLip, n));
        g.fillRect (k.withTop (k.getBottom() - lip));
        // svag skugga från filtlisten
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.28f), 0, k.getY(), juce::Colours::transparentBlack, 0, k.getY() + k.getHeight() * 0.12f, false));
        g.fillRect (k.withHeight (k.getHeight() * 0.12f));
        if (n % 12 == 0)
        {
            g.setColour (theme::plateDark.withAlpha (0.55f));
            g.setFont (theme::silkFont (juce::jmax (8.5f, ww * 0.4f), false));
            g.drawText ("C" + juce::String (n / 12 - 1), k.withTrimmedTop (k.getHeight() * 0.7f).withTrimmedBottom (lip), juce::Justification::centred, false);
        }
        ++wi;
    }

    // svarta tangenter med skugga
    wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlack (n)) { ++wi; continue; }
        const float bw = ww * 0.6f;
        auto k = juce::Rectangle<float> (keys.getX() + (float) wi * ww - bw * 0.5f, keys.getY(), bw, keys.getHeight() * 0.6f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (k.translated (bw * 0.16f, 2.5f).expanded (1.0f, 0.0f), 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (k.translated (bw * 0.3f, 4.5f), 2.0f);
        const bool down = sndNow[(size_t) n];
        g.setColour (tint (theme::keyBlack, n));
        g.fillRect (k);
        // ovansida och framkant
        const float front = k.getHeight() * (down ? 0.07f : 0.13f);
        g.setColour (tint (theme::keyBlackTop, n));
        g.fillRect (k.reduced (bw * 0.1f, 0.0f).withTrimmedBottom (front));
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawLine (k.getX() + bw * 0.12f, k.getY() + 1.0f, k.getX() + bw * 0.12f, k.getBottom() - front, 1.0f);
    }
}
} // namespace blatim::ui
