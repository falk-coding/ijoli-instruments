#include "MidiExport.h"
#include "../music/Theory.h"

namespace mdl4::midi
{
namespace
{
    constexpr int tpq = 960;

    juce::MidiMessageSequence track (const juce::String& name)
    {
        juce::MidiMessageSequence s;
        s.addEvent (juce::MidiMessage::textMetaEvent (3, name).withTimeStamp (0));
        return s;
    }
    void note (juce::MidiMessageSequence& s, int n, int vel, double fromPpq, double toPpq)
    {
        if (n < 0 || n > 127) return;
        const double on = std::round (fromPpq * tpq), off = juce::jmax (on + 1.0, std::round (toPpq * tpq));
        s.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) juce::jlimit (1, 127, vel)).withTimeStamp (on));
        s.addEvent (juce::MidiMessage::noteOff (1, n, (juce::uint8) 0).withTimeStamp (off));
    }
    int chordVelocity (ijoli::arr::Part p)
    {
        using ijoli::arr::Part;
        switch (p)
        {
            case Part::intro: case Part::outro: return 64;
            case Part::build:                   return 78;
            case Part::breakdown:               return 98;
            case Part::buildup:                 return 108;
            default:                            return 90;
        }
    }
}

juce::MidiFile chordFile (const juce::String& name, const std::vector<std::vector<int>>& chords, int barsEach, double barPpq)
{
    const double len = barPpq * juce::jmax (1, barsEach);
    auto seq = track (name);
    for (size_t i = 0; i < chords.size(); ++i)
        for (int n : chords[i]) note (seq, n, 90, (double) i * len, (double) (i + 1) * len - 10.0 / tpq);
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);
    return mf;
}

juce::MidiFile songFile (const Song& s)
{
    using namespace ijoli;
    juce::MidiMessageSequence conductor;
    conductor.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / juce::jmax (1.0, s.bpm))).withTimeStamp (0));
    conductor.addEvent (juce::MidiMessage::timeSignatureMetaEvent (s.sigNum, s.sigDen).withTimeStamp (0));
    const auto marks = arr::markers (s.form, s.start, s.end, s.barPpq);
    for (const auto& [ppq, name] : marks) conductor.addEvent (juce::MidiMessage::textMetaEvent (6, name).withTimeStamp (std::round ((ppq - s.start) * tpq)));

    auto chords = track ("Chords"), bass = track ("Bass"), sections = track ("Sections");
    const auto cs = harm::chords ((int) s.degrees.size(), s.barsPerChord, s.form, s.start, s.end, s.barPpq);
    std::vector<std::vector<int>> held;
    for (const auto& c : cs)
    {
        held.push_back (theory::diatonic (s.key, s.mode, s.degrees[(size_t) c.index]).notes);
        const auto part = arr::sectionAt (s.form, c.start, s.start, s.end, s.barPpq).part;
        const double on = c.start - s.start, off = c.end - s.start - 10.0 / tpq;
        for (int n : held.back()) note (chords, n, chordVelocity (part), on, off);
        // basen vilar i introt och breaken, så att dropet får tillbaka den
        if (part != arr::Part::intro && part != arr::Part::breakdown && part != arr::Part::buildup)
            note (bass, held.back().front() - (held.back().front() >= 40 ? 12 : 0), 96, on, off);
    }
    for (const auto& [ppq, name] : marks) note (sections, arr::sectionNote (name), 100, ppq - s.start, ppq - s.start + 1.0);
// <pulse>
    auto pulses = track ("Pulse");
    std::vector<int> pad, exact;
    size_t ci = 0;
    const auto first = (long long) std::ceil (s.start * 2.0 - 1.0e-9);
    for (long long e = first; (double) e * 0.5 < s.end - 1.0e-9; ++e)
    {
        const double at = (double) e * 0.5;
        while (ci + 1 < cs.size() && cs[ci].end <= at + 1.0e-9) ++ci;
        const auto& h = held[ci];
        pulse::candidates ([&h] (int n) { return std::find (h.begin(), h.end(), n) != h.end(); }, s.pulse.strict, pad, exact);
        pulse::Hit hit;
        if (! pulse::stepAt (s.pulse, e, pad, exact, pulse::shape (arr::sectionAt (s.form, at, s.start, s.end, s.barPpq)), hit)) continue;
        const double on = at - s.start + hit.delay * 0.008 * s.bpm / 60.0;
        note (pulses, hit.note, juce::roundToInt (hit.vel * 550.0f), on, on + 0.45);
    }
// </pulse>

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (conductor);
    auto add = [&mf] (juce::MidiMessageSequence& t) { t.sort(); t.updateMatchedPairs(); mf.addTrack (t); };
    add (chords);
    add (bass);
// <pulse>
    add (pulses);
// </pulse>
    if (s.sectionMap && ! marks.empty()) add (sections);
    return mf;
}

bool write (const juce::MidiFile& mf, const juce::File& file)
{
    file.deleteFile();
    juce::FileOutputStream out (file);
    return out.openedOk() && mf.writeTo (out);
}

juce::File writeTemp (const juce::MidiFile& mf, const juce::String& name)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mdl4");
    dir.createDirectory();
    auto file = dir.getChildFile (juce::File::createLegalFileName ("mdl4 " + name) + ".mid");
    return write (mf, file) ? file : juce::File();
}
} // namespace mdl4::midi
