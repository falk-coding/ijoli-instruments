#pragma once
// Skriver ackord som en standard-MIDI-fil (varje ton utskriven) för att dras in i DAW:en.
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace modell4::midi
{
// chords: ett ackord per steg, barsEach takter (4/4) per ackord. Returnerar en fil i en temporär mapp.
juce::File writeChordsToTemp (const juce::String& name, const std::vector<std::vector<int>>& chords, int barsEach);
bool writeChords (const juce::File& file, const std::vector<std::vector<int>>& chords, int barsEach);
} // namespace modell4::midi
