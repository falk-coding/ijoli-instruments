#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include "seq/Sequencer.h"

namespace sh812
{
struct Preset
{
    juce::String name;
    juce::String category;
    // Bara avvikelser från standardvärdena (i riktiga enheter: Hz, sekunder, 0..1, index).
    std::vector<std::pair<const char*, float>> values;
    // Sekvensermönster i textformat (se seq::Pattern::fromString). Tomt = standardmönster.
    juce::String pattern {};
    // Polyrytm-spårens tonhöjdssteg (se seq::Pattern::lanesFromString). Tomt = alla 0.
    juce::String lanes {};
};

const std::vector<Preset>& getFactoryPresets();

// Sätter alla parametrar (först standardvärden, sedan presetens värden) och sekvensermönstret.
void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& preset, seq::Pattern& pattern);
} // namespace sh812
