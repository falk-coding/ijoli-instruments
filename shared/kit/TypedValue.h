#pragma once
// Tolkar värden som skrivs in i DAW:en ("30 %", "1.5 kHz", "250 ms"). Utan detta läser JUCE bara talet, och "30 %" blir 100 %.
#include <juce_audio_processors/juce_audio_processors.h>

namespace ijoli::typed
{
inline juce::String clean (const juce::String& s) { return s.trim().toLowerCase().replaceCharacter (',', '.'); }
inline float number (const juce::String& s) { return clean (s).getFloatValue(); }

// "30", "30 %" -> 0.3
inline float percent (const juce::String& s) { return number (s) * 0.01f; }
// "800", "800 Hz", "1.5 kHz", "1.5k"
inline float hertz (const juce::String& s) { return number (s) * (clean (s).containsChar ('k') ? 1000.0f : 1.0f); }
// "250 ms", "0.25", "2 s". Ett tal utan enhet som är större än max läses som millisekunder.
inline float seconds (const juce::String& s, float max)
{
    const float x = number (s);
    const auto c = clean (s);
    return c.contains ("ms") || (! c.containsChar ('s') && x > max) ? x * 0.001f : x;
}
// "C", "L30", "R30", "-30"
inline float pan (const juce::String& s)
{
    const auto c = clean (s);
    const float x = c.retainCharacters ("0123456789.").getFloatValue() * 0.01f;
    return c.startsWithChar ('l') || c.startsWithChar ('-') ? -x : x;
}
// "neutral", "dark 40", "bright 40", "-40" (0.5 är mitten)
inline float tone (const juce::String& s)
{
    const auto c = clean (s);
    const float x = c.retainCharacters ("0123456789.").getFloatValue() * 0.005f;
    return c.startsWithChar ('d') || c.startsWithChar ('-') ? 0.5f - x : 0.5f + x;
}
}
