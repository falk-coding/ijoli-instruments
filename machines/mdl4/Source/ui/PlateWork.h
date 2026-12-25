#pragma once
// Synterns egen plåt: frontpanelen och den påskruvade Macro-plåten. Ritas bara i bakgrunden (en gång per storlek).
#include "Theme.h"

namespace mdl4::ui::plate
{
namespace look = ijoli::look;

inline void panel (juce::Graphics& g, float w, float h, float pixelScale)
{
    look::drawPlate (g, { 0.0f, 0.0f, w, h }, theme::lacquer, look::makeTile (look::Texture::wrinkle, pixelScale), pixelScale);
}

inline void recess (juce::Graphics& g, juce::Rectangle<float> r, bool deep)
{
    look::drawRecess (g, r, 5.0f, deep ? 0.2f : 0.1f, 0.12f);
}

inline void bolted (juce::Graphics& g, juce::Rectangle<float> r, float pixelScale)
{
    look::drawPlateShadow (g, r, 4.0f, look::black (0.65f));
    juce::Graphics::ScopedSaveState save (g);
    juce::Path p;
    p.addRoundedRectangle (r, 4.0f);
    g.reduceClipRegion (p);
    look::drawPlate (g, r, theme::macroPlate, look::makeTile (look::Texture::powder, pixelScale), pixelScale);
    juce::Random rnd (9);
    for (int i = 0; i < 260; ++i)              // fin borstning
    {
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.055f));
        g.fillRect (r.getX(), r.getY() + rnd.nextFloat() * r.getHeight(), r.getWidth(), 0.6f);
    }
}

inline void wearAround (juce::Graphics&, juce::Point<float>, float) {}   // LS-40 har nött emalj runt rattarna
} // namespace mdl4::ui::plate
