#pragma once
// Värden som skrivs in i DAW:en ska betyda samma sak som det DAW:en visar.
#include <juce_audio_processors/juce_audio_processors.h>

namespace falk::typed
{
struct Case { const char* id; const char* text; const char* shows; };

inline juce::StringArray verify (juce::AudioProcessorValueTreeState& s, std::initializer_list<Case> cases)
{
    juce::StringArray bad;
    int seen = 0;
    for (auto* base : s.processor.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (base);
        if (p == nullptr) continue;
        ++seen;
        for (float x : { 0.0f, 0.1f, 0.3f, 0.5f, 0.7f, 0.9f, 1.0f })
        {
            const auto t = p->getText (p->convertTo0to1 (p->convertFrom0to1 (x)), 64), back = p->getText (p->getValueForText (t), 64);
            if (back != t) { bad.add (p->paramID + ": " + t + " -> " + back); break; }
        }
    }
    if (seen == 0) bad.add ("no parameters");
    for (const auto& c : cases)
    {
        auto* p = s.getParameter (c.id);
        const auto got = p == nullptr ? juce::String ("missing") : p->getText (p->getValueForText (c.text), 64);
        if (got != c.shows) bad.add (juce::String (c.id) + ": " + c.text + " -> " + got);
    }
    return bad;
}
}
