#pragma once
// Musikteori för ackordpanelen och displayen. Ren C++ (ingen JUCE, ingen grafik).
#include <array>
#include <string>
#include <vector>

namespace ls40::theory
{
inline constexpr int kModes = 6;
const char* modeName (int mode);                 // "MINOR", "DORIAN", ...
const std::array<int, 7>& modeIntervals (int mode);
const char* noteName (int pc);                   // "C", "C#", ...

struct Chord
{
    int degree = 0;                 // 0..6
    std::vector<int> notes;         // MIDI-noter, stigande (bas först)
    std::string name;               // t.ex. "Am9", "Fmaj9", "Bm7b5"
    std::string roman;              // t.ex. "i", "VI", "ii°"
};

// Ambient-voicing för en skalsteg-ackord: bas i oktav 2, öppet läge ovanför (kvint, sept, nona, ters).
Chord diatonic (int keyPc, int mode, int degree);

struct Progression
{
    std::vector<int> degrees;       // skalsteg 0..6
    std::string label;              // t.ex. "i – VI – III – VII"
};
Progression progression (int keyPc, int mode, int index);                         // de gemensamma följderna (Harmony.h)
Progression progression (int keyPc, int mode, const std::vector<int>& degrees);  // egen följd

// Ska tonarten skrivas med b (true) eller # (false)?
bool usesFlats (int keyPc, int mode);

// Namnge en uppsättning toner (MIDI-noter). Tom sträng om inget känt ackord.
// spelling: -1 = blandat (C# Eb F# Ab Bb), 0 = #, 1 = b.
std::string nameNotes (const std::vector<int>& notes, int spelling = -1);
} // namespace ls40::theory
