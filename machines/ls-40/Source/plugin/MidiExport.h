#pragma once
// MIDI-filer för att dras in i DAW:en: enstaka ackord, ackordföljder eller en hel låt (ett spår per roll).
#include <juce_audio_basics/juce_audio_basics.h>
#include "music/Harmony.h"
#include <vector>

namespace ls40::midi
{
struct Song
{
    int key = 9, mode = 0;
    std::vector<int> degrees { 0 };          // ackordföljden, skalsteg 0..6
    int barsPerChord = 2, form = 0;          // form = ijoli::arr::Form
    bool sectionMap = false;                  // extra spår "Sections": en ton där varje del börjar
    double start = 0, end = 512, barPpq = 4, bpm = 120;
    int sigNum = 4, sigDen = 4;
};

juce::MidiFile chordFile (const juce::String& name, const std::vector<std::vector<int>>& chords, int barsEach, double barPpq = 4.0);
juce::MidiFile songFile (const Song&);

bool write (const juce::MidiFile&, const juce::File&);
juce::File writeTemp (const juce::MidiFile&, const juce::String& name);     // tom File om det misslyckas
} // namespace ls40::midi
