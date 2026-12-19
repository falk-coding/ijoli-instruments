#pragma once
// Fabrikspresets (visas som program i DAW:en). Värden i parametrarnas egna enheter.
#include <juce_audio_processors/juce_audio_processors.h>

namespace modell4::presets
{
int count();
juce::String name (int index);
void apply (juce::AudioProcessorValueTreeState&, int index);   // ej listade parametrar → standardvärde
} // namespace modell4::presets
