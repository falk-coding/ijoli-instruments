#include "MidiExport.h"

namespace modell4::midi
{
bool writeChords (const juce::File& file, const std::vector<std::vector<int>>& chords, int barsEach)
{
    constexpr int tpq = 960;
    const int len = tpq * 4 * juce::jmax (1, barsEach);
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, file.getFileNameWithoutExtension()).withTimeStamp (0));
    for (size_t i = 0; i < chords.size(); ++i)
    {
        const double on = (double) i * len, off = on + len - 10.0;
        for (int n : chords[i])
        {
            if (n < 0 || n > 127) continue;
            seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90).withTimeStamp (on));
            seq.addEvent (juce::MidiMessage::noteOff (1, n, (juce::uint8) 0).withTimeStamp (off));
        }
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);
    file.deleteFile();
    juce::FileOutputStream out (file);
    if (! out.openedOk()) return false;
    return mf.writeTo (out);
}

juce::File writeChordsToTemp (const juce::String& name, const std::vector<std::vector<int>>& chords, int barsEach)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("modell4");
    dir.createDirectory();
    auto file = dir.getChildFile (juce::File::createLegalFileName ("modell4 " + name) + ".mid");
    return writeChords (file, chords, barsEach) ? file : juce::File();
}
} // namespace modell4::midi
