#include "Theory.h"
#include "music/Harmony.h"
#include <algorithm>

namespace ls40::theory
{
namespace
{
    const std::array<std::array<int, 7>, kModes> kIntervals {{
        { 0, 2, 3, 5, 7, 8, 10 },   // moll (eolisk)
        { 0, 2, 3, 5, 7, 9, 10 },   // dorisk
        { 0, 1, 3, 5, 7, 8, 10 },   // frygisk
        { 0, 2, 4, 6, 7, 9, 11 },   // lydisk
        { 0, 2, 4, 5, 7, 9, 10 },   // mixolydisk
        { 0, 2, 4, 5, 7, 9, 11 },   // dur (jonisk)
    }};
    const char* kModeNames[kModes] = { "MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD.", "MAJOR" };
    const char* kNotes[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const char* kSharp[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const char* kFlat[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

    const char* kRomanUp[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    const char* kRomanLo[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };

    int pitch (int mode, int idx)     // skalsteg (kan vara > 6) → halvtoner över tonika
    {
        const auto& s = kIntervals[(size_t) mode];
        return 12 * (idx / 7) + s[(size_t) (idx % 7)];
    }

    struct Tmpl { const char* suffix; std::vector<int> pcs; };
    const std::vector<Tmpl>& templates()
    {
        static const std::vector<Tmpl> t {
            { "m9", { 0, 3, 7, 10, 2 } }, { "maj9", { 0, 4, 7, 11, 2 } }, { "9", { 0, 4, 7, 10, 2 } },
            { "m7b5", { 0, 3, 6, 10 } }, { "m7b5", { 0, 3, 6, 10, 2 } },
            { "m11", { 0, 3, 7, 10, 2, 5 } }, { "maj7#11", { 0, 4, 7, 11, 6 } },
            { "m7", { 0, 3, 7, 10 } }, { "maj7", { 0, 4, 7, 11 } }, { "7", { 0, 4, 7, 10 } },
            { "m(add9)", { 0, 3, 7, 2 } }, { "(add9)", { 0, 4, 7, 2 } },
            { "m", { 0, 3, 7 } }, { "", { 0, 4, 7 } }, { "dim", { 0, 3, 6 } },
            { "sus2", { 0, 2, 7 } }, { "sus4", { 0, 5, 7 } }, { "5", { 0, 7 } },
            { "m11", { 0, 3, 7, 10, 5 } }, { "m7b5", { 0, 3, 6, 10, 5 } },
            { "maj7(add11)", { 0, 4, 7, 11, 5 } }, { "7(add11)", { 0, 4, 7, 10, 5 } }, { "maj9#11", { 0, 4, 7, 11, 2, 6 } },
        };
        return t;
    }
}

// Förtecken: titta på motsvarande durtonart (t.ex. A moll → C dur, D dorisk → C dur).
bool usesFlats (int keyPc, int mode)
{
    static const int toMajor[kModes] = { 3, -2, -4, -5, -7, 0 };
    const int major = (((keyPc + toMajor[std::clamp (mode, 0, kModes - 1)]) % 12) + 12) % 12;
    return major == 5 || major == 10 || major == 3 || major == 8 || major == 1 || major == 6;
}

const char* modeName (int mode) { return kModeNames[std::clamp (mode, 0, kModes - 1)]; }
const std::array<int, 7>& modeIntervals (int mode) { return kIntervals[(size_t) std::clamp (mode, 0, kModes - 1)]; }
const char* noteName (int pc) { return kNotes[((pc % 12) + 12) % 12]; }

Chord diatonic (int keyPc, int mode, int degree)
{
    mode = std::clamp (mode, 0, kModes - 1);
    degree = ((degree % 7) + 7) % 7;
    Chord c; c.degree = degree;
    const int root = pitch (mode, degree);
    const int i3 = pitch (mode, degree + 2) - root;
    const int i5 = pitch (mode, degree + 4) - root;
    const int i7 = pitch (mode, degree + 6) - root;
    int i2 = pitch (mode, degree + 8) - root - 12;         // nona, en oktav ner
    const bool flat9 = i2 == 1;
    if (flat9) i2 = pitch (mode, degree + 3) - root;       // liten nona skär – använd undecima i stället

    int bass = 36 + ((keyPc % 12) + 12) % 12 + root;
    while (bass > 47) bass -= 12;
    c.notes = { bass, bass + i5 + 12, bass + i7 + 12, bass + i2 + 24, bass + i3 + 24 };
    std::sort (c.notes.begin(), c.notes.end());
    c.notes.erase (std::unique (c.notes.begin(), c.notes.end()), c.notes.end());

    const bool minor = i3 == 3, dim = i5 == 6;
    std::string q;
    if (dim) q = "m7b5";
    else if (minor) q = flat9 ? "m11" : "m9";
    else q = flat9 ? (i7 == 11 ? "maj7(add11)" : "7(add11)") : (i7 == 11 ? "maj9" : "9");
    const int rootPc = (((keyPc + root) % 12) + 12) % 12;
    c.name = std::string ((usesFlats (keyPc, mode) ? kFlat : kSharp)[rootPc]) + q;
    c.roman = minor || dim ? kRomanLo[degree] : kRomanUp[degree];
    if (dim) c.roman += "°";
    return c;
}

Progression progression (int keyPc, int mode, int index)
{
    const auto& p = ijoli::harm::progressions[std::clamp (index, 0, ijoli::harm::numProgressions - 1)];
    return progression (keyPc, mode, std::vector<int> (p.degree.begin(), p.degree.begin() + p.count));
}

Progression progression (int keyPc, int mode, const std::vector<int>& degrees)
{
    Progression pr;
    pr.degrees = degrees;
    for (size_t i = 0; i < pr.degrees.size(); ++i)
    {
        if (i) pr.label += " - ";
        pr.label += diatonic (keyPc, mode, pr.degrees[i]).roman;
    }
    return pr;
}

std::string nameNotes (const std::vector<int>& notes, int spelling)
{
    const char* const* names = spelling == 0 ? kSharp : (spelling == 1 ? kFlat : kNotes);
    if (notes.empty()) return {};
    bool has[12] = {};
    int lowest = 128;
    for (int n : notes) { has[((n % 12) + 12) % 12] = true; lowest = std::min (lowest, n); }
    int count = 0; for (bool b : has) count += b ? 1 : 0;
    // försök med basen som grundton först, sedan övriga tonnamn
    std::vector<int> roots { ((lowest % 12) + 12) % 12 };
    for (int pc = 0; pc < 12; ++pc) if (has[pc] && pc != roots[0]) roots.push_back (pc);
    for (int r : roots)
        for (const auto& t : templates())
        {
            if ((int) t.pcs.size() != count) continue;
            bool ok = true;
            for (int iv : t.pcs) ok &= has[(r + iv) % 12];
            if (ok)
            {
                std::string s = std::string (names[r]) + t.suffix;
                if (r != roots[0]) s += "/" + std::string (names[roots[0]]);
                return s;
            }
        }
    return {};
}
} // namespace ls40::theory
