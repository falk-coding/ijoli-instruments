#pragma once

// Ackordföljder – GEMENSAM för ijoli instruments SH-812, mdl4 och LS-40 (samma fil i alla tre repona).
// Ändra den bara i alla tre samtidigt: med samma tonart, följd, takter per ackord och låtform ska synthen, ambienten
// och landskapet byta ackord på exakt samma takter. Nya följder läggs ALLTID sist (index sparas i projekt).
//
// Allt räknas från låtens position, så att uppspelning och MIDI-export blir identiska.
#include "music/Arrangement.h"
#include <array>

namespace ijoli::harm
{
inline constexpr int numModes = 6;
inline constexpr const char* modeNames[numModes] { "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Major" };
inline constexpr int scales[numModes][7] {
    { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 2, 4, 5, 7, 9, 11 } };

// Skalsteg 0..6 (0 = grundackordet). De fyra första är mdl4:s ursprungliga följder.
struct Progression { int count; std::array<int, 8> degree; };
inline constexpr Progression progressions[] {
    { 4, { 0, 5, 2, 6 } }, { 4, { 0, 3, 5, 4 } }, { 4, { 0, 6, 5, 6 } }, { 4, { 5, 3, 0, 4 } },
    { 2, { 0, 5 } },       { 2, { 0, 1 } },       { 4, { 0, 0, 3, 5 } }, { 4, { 0, 2, 5, 3 } },
    { 8, { 0, 0, 5, 5, 2, 2, 6, 4 } } };
inline constexpr int numProgressions = (int) (sizeof (progressions) / sizeof (progressions[0]));

// Vilket ackord i följden (0..count-1) gäller vid ppq?
// Utan låtform: ett ackord per `barsPerChord` takter från takt 1.
// Med låtform: varje del börjar om på första ackordet. Intro och outro vilar på första ackordet, och buildup
// ligger kvar på det sista så att dropet löser upp spänningen.
inline int indexAt (int count, int barsPerChord, int form, double ppq, double startPpq, double endPpq, double barPpq) noexcept
{
    count = std::max (1, count);
    barsPerChord = std::max (1, barsPerChord);
    barPpq = std::max (0.25, barPpq);
    const auto s = arr::sectionAt (form, ppq, startPpq, endPpq, barPpq);
    switch (s.part)
    {
        case arr::Part::intro:
        case arr::Part::outro:   return 0;
        case arr::Part::buildup: return count - 1;
        case arr::Part::none:    break;
        default:                 return (s.barInPart / barsPerChord) % count;
    }
    const auto bar = (long long) std::floor (ppq / barPpq + 1.0e-9);
    const auto len = (long long) barsPerChord;
    const long long slot = bar >= 0 ? bar / len : -((-bar + len - 1) / len);
    return (int) (((slot % count) + count) % count);
}

// Flyttar en ton `degree` skalsteg uppåt i tonarten (keyPc 0..11). Toner utanför skalan följer med skaltonen under.
inline int transpose (int note, int keyPc, int mode, int degree) noexcept
{
    const auto& sc = scales[std::clamp (mode, 0, numModes - 1)];
    const int rel = note - keyPc;
    const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    const int pc = rel - 12 * oct;
    int i = 6;
    while (i > 0 && sc[i] > pc) --i;
    const int to = i + degree;
    const int toOct = to >= 0 ? to / 7 : -((-to + 6) / 7);
    return keyPc + 12 * (oct + toOct) + sc[to - 7 * toOct] + (pc - sc[i]);
}

// Närmaste förflyttning: steg över en kvint läggs en oktav ner, så att basen inte klättrar iväg.
inline int voiceLed (int note, int keyPc, int mode, int degree) noexcept
{
    return transpose (note, keyPc, mode, degree > 3 ? degree - 7 : degree);
}

struct Chord { double start, end; int index; };

// Alla ackord i [from, to) som sammanhängande bitar. Ett nytt ackord börjar när index ändras, vid varje ny del
// (så att klippet går att klippa isär per del) och senast efter `barsPerChord` takter.
inline std::vector<Chord> chords (int count, int barsPerChord, int form, double from, double to, double barPpq)
{
    std::vector<Chord> out;
    barPpq = std::max (0.25, barPpq);
    auto lastPart = arr::Part::none;
    int bars = 0;
    for (double t = from; t < to - 1.0e-9; t += barPpq)
    {
        const int i = indexAt (count, barsPerChord, form, t, from, to, barPpq);
        const auto part = arr::sectionAt (form, t, from, to, barPpq).part;
        if (out.empty() || out.back().index != i || part != lastPart || bars >= std::max (1, barsPerChord))
        {
            out.push_back ({ t, std::min (to, t + barPpq), i });
            bars = 1;
        }
        else
        {
            out.back().end = std::min (to, t + barPpq);
            ++bars;
        }
        lastPart = part;
    }
    return out;
}
} // namespace ijoli::harm
