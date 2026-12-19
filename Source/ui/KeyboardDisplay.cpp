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
    const float ledRow = area.getHeight() * 0.18f;
    auto keys = area.withTrimmedTop (ledRow + 4.0f);

    // infällt fält
    g.setColour (theme::plateDark);
    g.fillRect (keys.expanded (3.0f, 3.0f));

    int whites = 0;
    for (int n = lo; n <= hi; ++n) if (! isBlack (n)) ++whites;
    const float ww = keys.getWidth() / (float) whites;

    // Tonnamn som klingar i någon oktav (för LED-raden i fritt läge räcker exakt not).
    std::array<float, 128> xCentre {};
    int wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlack (n)) continue;
        auto k = juce::Rectangle<float> (keys.getX() + (float) wi * ww, keys.getY(), ww, keys.getHeight()).reduced (0.6f, 0.0f);
        g.setColour (matNow[(size_t) n] ? theme::keyMat : theme::keyWhite);
        g.fillRect (k);
        g.setColour (theme::plateDark);
        g.drawRect (k, 0.6f);
        xCentre[(size_t) n] = k.getCentreX();
        if (n % 12 == 0)
        {
            g.setColour (theme::silkDim.darker (0.6f));
            g.setFont (theme::silkFont (juce::jmax (9.0f, ww * 0.55f), false));
            g.drawText ("C" + juce::String (n / 12 - 1), k.withTrimmedTop (k.getHeight() * 0.72f), juce::Justification::centred, false);
        }
        ++wi;
    }
    wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlack (n)) { ++wi; continue; }
        const float bw = ww * 0.62f;
        auto k = juce::Rectangle<float> (keys.getX() + (float) wi * ww - bw * 0.5f, keys.getY(), bw, keys.getHeight() * 0.6f);
        g.setColour (matNow[(size_t) n] ? theme::keyMat.darker (0.45f) : theme::keyBlack);
        g.fillRect (k);
        xCentre[(size_t) n] = k.getCentreX();
    }

    // LED-rad: en diskret lampa per tangent
    const float d = juce::jmin (ledRow * 0.42f, ww * 0.26f);
    for (int n = lo; n <= hi; ++n)
    {
        const float x = xCentre[(size_t) n];
        const float y = area.getY() + (isBlack (n) ? ledRow * 0.28f : ledRow * 0.72f);
        LookAndFeel::drawLed (g, { x - d * 0.5f, y - d * 0.5f, d, d }, sndNow[(size_t) n]);
    }
}
} // namespace blatim::ui
