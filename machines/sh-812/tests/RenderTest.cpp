// Automatiska tester för SH-812.
// Kör: Sh812Tests [--wav-dir <mapp>] [--screenshot <fil.png>]
// - Renderar varje preset (ackord + melodi + pitchbend + modhjul) i 44.1 och 96 kHz
// - Fel om: NaN/Inf, klipp över 1.0, tyst preset, röster som aldrig släpps, för hög CPU
// - Testar mono/legato, sustainpedal, all-notes-off och att sparat läge laddas tillbaka exakt
#include "stress/Stress.h"
#include "license/Tests.h"
#include "kit/tests/TypedTests.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "music/Arrangement.h"


namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    if (! ok)
    {
        ++failures;
        std::cout << "  FEL: " << what << std::endl;
    }
}

struct RenderResult
{
    float peak = 0.0f, rms = 0.0f;
    bool finite = true;
    double cpuRatio = 0.0;   // renderingstid / realtid
    int voicesAtEnd = 0;
};

using Event = std::pair<double, juce::MidiMessage>;   // tid i sekunder

RenderResult render (Sh812Processor& proc, double sr, int block, double seconds,
                     const std::vector<Event>& events, juce::AudioBuffer<float>* capture)
{
    proc.setRateAndBufferSizeDetails (sr, block);
    proc.prepareToPlay (sr, block);
    proc.reset();

    const int total = (int) (seconds * sr);
    if (capture != nullptr)
        capture->setSize (2, total);

    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    RenderResult res;
    double sumSq = 0.0;
    size_t nextEvent = 0;

    const auto t0 = juce::Time::getHighResolutionTicks();
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        buffer.setSize (2, n, false, false, true);
        buffer.clear();
        midi.clear();
        while (nextEvent < events.size() && (int) (events[nextEvent].first * sr) < pos + n)
        {
            const int at = std::max (0, (int) (events[nextEvent].first * sr) - pos);
            midi.addEvent (events[nextEvent].second, at);
            ++nextEvent;
        }

        proc.processBlock (buffer, midi);

        for (int ch = 0; ch < 2; ++ch)
        {
            const float* d = buffer.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[i];
                if (! std::isfinite (x)) res.finite = false;
                res.peak = std::max (res.peak, std::abs (x));
                sumSq += (double) x * x;
            }
            if (capture != nullptr)
                capture->copyFrom (ch, pos, buffer, ch, 0, n);
        }
    }
    const auto t1 = juce::Time::getHighResolutionTicks();

    res.cpuRatio = juce::Time::highResolutionTicksToSeconds (t1 - t0) / seconds;
    res.rms = (float) std::sqrt (sumSq / (2.0 * total));
    res.voicesAtEnd = proc.getActiveVoiceCount();
    return res;
}

std::vector<Event> musicalPhrase()
{
    std::vector<Event> e;
    auto on  = [&e] (double t, int n, float v) { e.push_back ({ t, juce::MidiMessage::noteOn (1, n, v) }); };
    auto off = [&e] (double t, int n) { e.push_back ({ t, juce::MidiMessage::noteOff (1, n) }); };

    // Ackord C-moll
    on (0.0, 48, 0.9f); on (0.0, 55, 0.7f); on (0.0, 60, 0.8f); on (0.0, 63, 0.6f);
    off (1.5, 48); off (1.5, 55); off (1.5, 60); off (1.5, 63);

    // Legatomelodi med överlapp
    const int notes[] { 72, 74, 75, 79, 77, 75, 74, 72 };
    double t = 1.8;
    for (size_t i = 0; i < std::size (notes); ++i)
    {
        on (t, notes[i], 0.5f + 0.06f * (float) i);
        off (t + 0.3, notes[i]);
        t += 0.25;
    }

    // Pitchbend och modhjul på en lång ton
    on (4.0, 67, 1.0f);
    for (int i = 0; i <= 20; ++i)
    {
        e.push_back ({ 4.1 + i * 0.03, juce::MidiMessage::pitchWheel (1, 8192 + i * 300) });
        e.push_back ({ 4.1 + i * 0.03, juce::MidiMessage::controllerEvent (1, 1, i * 6) });
    }
    e.push_back ({ 5.0, juce::MidiMessage::pitchWheel (1, 8192) });
    e.push_back ({ 5.0, juce::MidiMessage::controllerEvent (1, 1, 0) });
    off (5.5, 67);

    // Fler toner än röster (röststöld)
    for (int i = 0; i < 12; ++i)
        on (6.0 + i * 0.01, 40 + i * 3, 0.8f);
    for (int i = 0; i < 12; ++i)
        off (6.8, 40 + i * 3);

    std::sort (e.begin(), e.end(), [] (const Event& a, const Event& b) { return a.first < b.first; });
    return e;
}

void writeWav (const juce::File& file, const juce::AudioBuffer<float>& buffer, double sr)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (file.createOutputStream().release());
    if (stream == nullptr)
        return;
    auto options = juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24);
    if (auto writer = wav.createWriterFor (stream, options))
        writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

void testPresets (const juce::File& wavDir)
{
    std::cout << "Presets:" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    const auto phrase = musicalPhrase();
    double worstCpu = 0.0;

    // SH812_PART=K/N kör var N:te preset (för att dela upp körningen på flera processer).
    const auto part = juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("SH812_PART", "0/1"), "/", "");
    const int stride = juce::jmax (1, part[1].getIntValue());
    const int firstPreset = juce::SystemStats::getEnvironmentVariable ("SH812_FIRST", "0").getIntValue();   // t.ex. bara de nyaste
    for (int i = firstPreset + part[0].getIntValue(); i < proc->getNumPrograms(); i += stride)
    {
        proc->setCurrentProgram (i);
        const auto name = proc->getProgramName (i);

        juce::AudioBuffer<float> capture;
        // 14 s: frasen tar ~7 s, resten låter release/delay/reverb klinga ut.
        const auto r = render (*proc, 44100.0, 256, 14.0, phrase, wavDir.exists() ? &capture : nullptr);
        const auto r96 = render (*proc, 96000.0, 333, 8.0, phrase, nullptr);
        worstCpu = std::max ({ worstCpu, r.cpuRatio, r96.cpuRatio });

        std::cout << "  " << juce::String (i + 1).paddedLeft ('0', 2) << " " << name.paddedRight (' ', 20)
                  << " peak " << juce::String (r.peak, 3) << "  rms " << juce::String (r.rms, 4)
                  << "  cpu " << juce::String (r.cpuRatio * 100.0, 1) << "%" << std::endl;

        check (r.finite && r96.finite, name + ": NaN/Inf i utsignalen");
        check (r.peak <= 1.0f && r96.peak <= 1.0f, name + ": klipper över 0 dBFS");
        check (r.rms > 0.005f, name + ": för tyst (rms " + juce::String (r.rms) + ")");
        check (r.peak > 0.05f, name + ": för låg topp");
        check (r.voicesAtEnd == 0, name + ": " + juce::String (r.voicesAtEnd) + " röster ljuder fortfarande efter release");

        if (wavDir.exists())
            writeWav (wavDir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + name + ".wav"), capture, 44100.0);
    }

    std::cout << "  Värsta CPU (en kärna): " << juce::String (worstCpu * 100.0, 1) << "% av realtid" << std::endl;
    check (worstCpu < 0.5, "CPU-last över 50 % av realtid");
}

void testVoiceModesAndPedal()
{
    std::cout << "Röstlägen och sustainpedal:" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));

    auto setParam = [&] (const char* id, float value)
    {
        auto* p = proc->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };

    for (float mode : { 1.0f, 2.0f })
    {
        setParam (sh812::pid::voiceMode, mode);
        setParam (sh812::pid::glide, 0.1f);
        std::vector<Event> e {
            { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) },
            { 0.2, juce::MidiMessage::noteOn (1, 64, 0.8f) },
            { 0.4, juce::MidiMessage::noteOn (1, 67, 0.8f) },
            { 0.6, juce::MidiMessage::noteOff (1, 67) },
            { 0.8, juce::MidiMessage::noteOff (1, 64) },
            { 1.0, juce::MidiMessage::noteOff (1, 60) },
        };
        const auto r = render (*proc, 48000.0, 128, 4.0, e, nullptr);
        check (r.finite && r.peak > 0.05f && r.peak <= 1.0f, "monoläge " + juce::String (mode) + " låter inte rätt");
        check (r.voicesAtEnd == 0, "monoläge " + juce::String (mode) + ": rösten släpps inte");
    }

    setParam (sh812::pid::voiceMode, 0.0f);
    {
        // Pedal ner, tona, släpp tangent -> ska fortfarande ljuda tills pedalen släpps.
        std::vector<Event> e {
            { 0.0, juce::MidiMessage::controllerEvent (1, 64, 127) },
            { 0.1, juce::MidiMessage::noteOn (1, 60, 0.8f) },
            { 0.3, juce::MidiMessage::noteOff (1, 60) },
        };
        auto r = render (*proc, 48000.0, 128, 2.0, e, nullptr);
        check (r.voicesAtEnd == 1, "sustainpedal håller inte tonen");

        e.push_back ({ 2.1, juce::MidiMessage::controllerEvent (1, 64, 0) });
        r = render (*proc, 48000.0, 128, 4.0, e, nullptr);
        check (r.voicesAtEnd == 0, "tonen släpps inte när pedalen släpps");
    }
    {
        std::vector<Event> e {
            { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) },
            { 0.0, juce::MidiMessage::noteOn (1, 64, 0.8f) },
            { 0.5, juce::MidiMessage::allSoundOff (1) },
        };
        const auto r = render (*proc, 48000.0, 128, 0.7, e, nullptr);
        check (r.voicesAtEnd == 0, "All Sound Off stänger inte av rösterna");
    }
    std::cout << "  klart" << std::endl;
}

void testState()
{
    std::cout << "Spara/ladda läge:" << std::endl;
    std::unique_ptr<Sh812Processor> a (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    std::unique_ptr<Sh812Processor> b (dynamic_cast<Sh812Processor*> (createPluginFilter()));

    a->setCurrentProgram (3);
    auto* cutoff = a->apvts.getParameter (sh812::pid::cutoff);
    cutoff->setValueNotifyingHost (0.37f);

    juce::MemoryBlock state;
    a->getStateInformation (state);
    b->setStateInformation (state.getData(), (int) state.getSize());

    check (b->getCurrentProgram() == 3, "presetnummer följer inte med");
    for (auto* p : a->getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        auto* other = b->apvts.getParameter (rp->getParameterID());
        check (other != nullptr && std::abs (other->getValue() - rp->getValue()) < 1.0e-6f,
               "parametern " + rp->getParameterID() + " återställs inte");
    }
    // Som pluginval: slumpade (även "mellanliggande") normaliserade värden på alla parametrar.
    juce::Random rnd (1234);
    for (auto* p : a->getParameters())
        p->setValueNotifyingHost (rnd.nextFloat());
    std::vector<float> saved;
    for (auto* p : a->getParameters())
        saved.push_back (p->getValue());
    juce::MemoryBlock fuzzState;
    a->getStateInformation (fuzzState);
    for (auto* p : a->getParameters())
        p->setValueNotifyingHost (rnd.nextFloat());
    a->setStateInformation (fuzzState.getData(), (int) fuzzState.getSize());
    for (size_t i = 0; i < saved.size(); ++i)
    {
        auto* p = a->getParameters()[(int) i];
        check (std::abs (p->getValue() - saved[i]) < 0.1f, p->getName (32) + " återställs inte från sparat läge (som pluginval)");
    }

    std::cout << "  " << a->getParameters().size() << " parametrar kontrollerade" << std::endl;
}


struct TestPlayHead : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0, loopStart = 16.0, loopEnd = 48.0;
    bool playing = true;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        p.setIsPlaying (playing);
        p.setTimeSignature (TimeSignature { 4, 4 });
        p.setLoopPoints (LoopPoints { loopStart, loopEnd });
        return p;
    }
};

struct SeqNote { double ppq; int note; };

// Kör processorn med transport från ppq 0. Returnerar MIDI-ut (note on) med position i ppq.
std::vector<SeqNote> runTransport (Sh812Processor& proc, TestPlayHead& ph, double bars,
                                   const std::vector<int>& heldNotes, int& onCount, int& offCount)
{
    const double sr = 48000.0;
    const int block = 256;
    proc.setPlayHead (&ph);
    proc.setRateAndBufferSizeDetails (sr, block);
    proc.prepareToPlay (sr, block);

    const double ppqPerSample = ph.bpm / 60.0 / sr;
    const int total = (int) (bars * 4.0 / ppqPerSample);
    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    std::vector<SeqNote> result;
    onCount = offCount = 0;

    for (int pos = 0; pos < total; pos += block)
    {
        ph.ppq = pos * ppqPerSample;
        ph.playing = true;
        buffer.clear();
        midi.clear();
        if (pos == 0)
            for (int n : heldNotes)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);

        proc.processBlock (buffer, midi);
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())
            {
                ++onCount;
                result.push_back ({ ph.ppq + meta.samplePosition * ppqPerSample, m.getNoteNumber() });
            }
            else if (m.isNoteOff())
                ++offCount;
        }
    }

    // Stoppa transporten och släpp tangenterna -> allt ska tystna.
    ph.playing = false;
    for (int i = 0; i < 400; ++i)
    {
        buffer.clear();
        midi.clear();
        if (i == 0)
            for (int n : heldNotes)
                midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        proc.processBlock (buffer, midi);
        for (const auto meta : midi)
            if (meta.getMessage().isNoteOff())
                ++offCount;
    }
    proc.setPlayHead (nullptr);
    return result;
}

std::vector<SeqNote> readMidiFile (const juce::File& f, double offsetPpq)
{
    std::vector<SeqNote> out;
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in))
        return out;
    const double tpq = mf.getTimeFormat();
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        // Sektioner-spåret (låtformens karta) är inte synthens toner.
        bool isSections = false;
        for (const auto* e : *mf.getTrack (t))
            isSections = isSections || (e->message.isTrackNameEvent() && e->message.getTextFromTextMetaEvent() == "Sections");
        if (isSections)
            continue;
        for (const auto* e : *mf.getTrack (t))
            if (e->message.isNoteOn())
                out.push_back ({ offsetPpq + e->message.getTimeStamp() / tpq, e->message.getNoteNumber() });
    }
    return out;
}

bool sameNotes (const std::vector<SeqNote>& a, const std::vector<SeqNote>& b, juce::String& why)
{
    if (a.size() != b.size())
    {
        why = "antal " + juce::String ((int) a.size()) + " mot " + juce::String ((int) b.size());
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (a[i].note != b[i].note || std::abs (a[i].ppq - b[i].ppq) > 0.003)
        {
            why = "ton " + juce::String ((int) i) + ": " + juce::String (a[i].note) + "@" + juce::String (a[i].ppq, 4)
                + " mot " + juce::String (b[i].note) + "@" + juce::String (b[i].ppq, 4);
            return false;
        }
    }
    return true;
}

int findPreset (Sh812Processor& p, const juce::String& name)
{
    for (int i = 0; i < p.getNumPrograms(); ++i)
        if (p.getProgramName (i) == name)
            return i;
    return -1;
}

void testSequencer()
{
    std::cout << "Sekvenser:" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    TestPlayHead ph;

    auto setParam = [&] (const char* id, float value)
    {
        auto* p = proc->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };

    // 1. Seq-läge, 7 steg mot 4/4: MIDI ut ska vara identiskt med exporten.
    const int acid = findPreset (*proc, "Odd Seven Acid");
    check (acid >= 0, "presetet Odd Seven Acid saknas");
    proc->setCurrentProgram (acid);
    setParam (sh812::pid::seqMidiOut, 1.0f);

    int ons = 0, offs = 0;
    const auto live = runTransport (*proc, ph, 8.0, { 48 }, ons, offs);
    check (ons > 20, "sekvensern spelar för få toner (" + juce::String (ons) + ")");
    check (ons == offs, "MIDI ut: " + juce::String (ons) + " note on men " + juce::String (offs) + " note off");
    check (proc->getActiveVoiceCount() == 0, "röster hänger kvar efter stopp");

    // Polymetri: steg 16 (takt 2, slag 1) = mönstersteg 16 % 7 = 2 -> +12 halvtoner.
    bool foundBar2 = false;
    for (const auto& n : live)
        if (std::abs (n.ppq - 4.0) < 0.003)
            foundBar2 = (n.note == 60);
    check (foundBar2, "takt 2 börjar inte på mönstersteg 3 (+12) – polymetrin stämmer inte");

    juce::String why;
    const auto fileAll = proc->writeMidiExport (0.0, 32.0, "test-alla.mid");
    check (fileAll.existsAsFile(), "MIDI-exporten skapade ingen fil");
    const bool sameAll = sameNotes (live, readMidiFile (fileAll, 0.0), why);
    check (sameAll, "export takt 1-9 skiljer sig från uppspelningen: " + why);

    // Export mitt i låten (takt 5-9) ska matcha samma del av uppspelningen.
    std::vector<SeqNote> liveMid;
    for (const auto& n : live)
        if (n.ppq >= 16.0 - 1.0e-6 && n.ppq < 32.0)
            liveMid.push_back (n);
    const auto fileMid = proc->writeMidiExport (16.0, 32.0, "test-mitt.mid");
    const bool sameMid = sameNotes (liveMid, readMidiFile (fileMid, 16.0), why);
    check (sameMid, "export takt 5-9 skiljer sig: " + why);

    // Locators från DAW:en läses av.
    const auto host = proc->getHostInfo();
    check (host.hasLoop && std::abs (host.loopStart - 16.0) < 1e-9 && std::abs (host.loopEnd - 48.0) < 1e-9,
           "locators från DAW:en lästes inte");

    // 2. Bypass efter dragning, och tillbaka.
    proc->sequencerExported();
    check ((int) proc->apvts.getRawParameterValue (sh812::pid::seqMode)->load() == 0, "sekvensern stängs inte av efter export");
    check (proc->isBypassedByExport(), "bypass-flaggan sätts inte");
    proc->reenableSequencer();
    check ((int) proc->apvts.getRawParameterValue (sh812::pid::seqMode)->load() == 2, "Slå på igen återställer inte Seq-läget");

    // I bypass ska inkommande toner spela synthen direkt (och inget MIDI ut).
    proc->sequencerExported();
    {
        int o = 0, f = 0;
        const auto direct = runTransport (*proc, ph, 1.0, { 60 }, o, f);
        check (o == 0, "MIDI ut skickas trots att sekvensern är av");
    }

    // 3. Arp, 5 steg upp/ner över 2 oktaver: bara ackordets toner.
    const int arp = findPreset (*proc, "Five Over Four Arp");
    proc->setCurrentProgram (arp);
    setParam (sh812::pid::seqMidiOut, 1.0f);
    const auto arpNotes = runTransport (*proc, ph, 4.0, { 60, 64, 67 }, ons, offs);
    bool allInChord = ! arpNotes.empty();
    for (const auto& n : arpNotes)
    {
        const int pc = n.note % 12;
        allInChord = allInChord && (pc == 0 || pc == 4 || pc == 7) && n.note >= 60 && n.note < 84;
    }
    check (allInChord, "arpen spelar toner utanför ackordet");
    check (ons == offs && proc->getActiveVoiceCount() == 0, "arpen lämnar hängande toner");

    // 4. Mönstret sparas med projektet.
    proc->getPattern().pitch[3] = 5;
    proc->getPattern().on[4] = false;
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    std::unique_ptr<Sh812Processor> other (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    other->setStateInformation (state.getData(), (int) state.getSize());
    check (other->getPattern().pitch[3].load() == 5 && ! other->getPattern().on[4].load(), "mönstret sparas inte med projektet");

    // 5. Euklid 5 av 8 = 5 träffar.
    sh812::seq::Pattern pat;
    pat.applyEuclid (5, 8, 0);
    int hits = 0;
    for (int i = 0; i < 8; ++i)
        hits += pat.on[(size_t) i].load() ? 1 : 0;
    check (hits == 5, "euklid 5/8 ger " + juce::String (hits) + " träffar");

    std::cout << "  " << live.size() << " toner i 8 takter, export = uppspelning" << std::endl;
}

// Kantfall runt sekvenseraren: MIDI OUT, avstängning, panik, dragning flera gånger, sparat läge, tempobyten.
void testSequencerEdges()
{
    TestPlayHead ph;
    int sounding[128] {};
    auto fresh = [&] (const char* preset)
    {
        std::fill (std::begin (sounding), std::end (sounding), 0);
        auto p = std::make_unique<Sh812Processor>();
        for (int i = 0; i < p->getNumPrograms(); ++i)
            if (p->getProgramName (i).contains (preset)) p->setCurrentProgram (i);
        p->setPlayHead (&ph);
        p->setRateAndBufferSizeDetails (48000.0, 256);
        p->prepareToPlay (48000.0, 256);
        p->apvts.getParameter (sh812::pid::seqMidiOut)->setValueNotifyingHost (1.0f);
        ph.ppq = 0.0; ph.bpm = 120.0; ph.playing = true;
        return p;
    };
    juce::AudioBuffer<float> buffer (2, 256);
    auto run = [&] (Sh812Processor& p, int blocks, const juce::MidiBuffer& in = {}, bool bypassed = false)
    {
        int ons = 0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) midi = in;
            buffer.clear();
            if (bypassed) p.processBlockBypassed (buffer, midi); else p.processBlock (buffer, midi);
            for (const auto meta : midi)
            {
                const auto m = meta.getMessage();
                if (m.isNoteOn()) { ++ons; ++sounding[m.getNoteNumber()]; }
                if (m.isNoteOff()) sounding[m.getNoteNumber()] = 0;
            }
            if (ph.playing) ph.ppq += 256 * ph.bpm / 60.0 / 48000.0;
        }
        return ons;
    };
    auto hanging = [&] { int n = 0; for (int x : sounding) n += x > 0; return n; };
    auto on = [] (std::vector<int> notes) { juce::MidiBuffer m; for (int n : notes) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0); return m; };
    auto off = [] (std::vector<int> notes) { juce::MidiBuffer m; for (int n : notes) m.addEvent (juce::MidiMessage::noteOff (1, n), 0); return m; };
    auto set = [] (Sh812Processor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };

    // MIDI OUT: inget hänger när sekvenseraren stängs av mitt i en ton
    for (int k = 0; k < 12; ++k)
    {
        auto p = fresh ("Odd Seven Acid");
        run (*p, 20 + k, on ({ 45 }));
        p->sequencerExported();
        run (*p, 4);
        check (hanging() == 0, "MIDI OUT hänger efter avstängning");
    }
    // Förbikopplad: tyst, inget hänger, och den hållna tonen spelar igen efteråt. Släppt under tiden = tyst efteråt.
    for (bool release : { false, true })
    {
        auto p = fresh ("Odd Seven Acid");
        run (*p, 40, on ({ 45 }));
        run (*p, 40, release ? off ({ 45 }) : juce::MidiBuffer {}, true);
        check (hanging() == 0 && buffer.getMagnitude (0, 256) == 0.0f, "förbikopplad: hängande ton eller ljud");
        if (release) ph.playing = false;
        const int n = run (*p, 400);
        check (release ? n == 0 : n > 4, "förbikopplad: " + juce::String (n) + " toner efteråt");
    }
    // Panik
    {
        auto p = fresh ("Odd Seven Acid");
        ph.playing = false;
        run (*p, 40, on ({ 45 }));
        juce::MidiBuffer m; m.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        run (*p, 1, m);
        check (run (*p, 400) == 0 && hanging() == 0, "All Notes Off stoppar inte sekvenseraren");
    }
    // Dra, låt klippet spela, dra igen: samma klipp. Även efter spara och öppna.
    {
        auto p = fresh ("Five Over Four Arp");
        run (*p, 10, on ({ 57, 60, 64 }));
        auto read = [&] (Sh812Processor& x) { juce::String s; for (const auto& n : readMidiFile (x.writeMidiExport (0.0, 32.0, "edge.mid"), 0.0)) s << n.note << " "; return s; };
        const auto first = read (*p);
        p->sequencerExported();
        run (*p, 4, off ({ 57, 60, 64 }));
        run (*p, 4, on ({ 84 })); run (*p, 4, off ({ 84 }));
        check (first.isNotEmpty() && read (*p) == first, "andra dragningen ger andra toner");
        juce::MemoryBlock mb; p->getStateInformation (mb);
        Sh812Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        check (read (q) == first, "dragning efter omstart ger andra toner");
        // egen förinställning sparad efter dragningen: sekvenseraren är på
        const auto file = p->saveUserPreset ("AD-HOC edge test");
        if (file.existsAsFile())
        {
            Sh812Processor r;
            const auto copy = file.getSiblingFile ("AD-HOC copy" + file.getFileExtension());
            check (file.copyFileTo (copy) && r.loadUserPreset (copy) && r.getUserPresetName() == "AD-HOC copy", "omdöpt förinställning visar det gamla namnet");
            copy.deleteFile();
            check (r.loadUserPreset (file) && (int) r.apvts.getRawParameterValue (sh812::pid::seqMode)->load() != 0, "förinställning sparad efter dragning får sekvenseraren avstängd");
            file.deleteFile();
        }
    }
    // Tempobyte mitt i ett block: inget steg tappas
    {
        auto p = fresh ("Odd Seven Acid");
        set (*p, sh812::pid::seqLatch, 1.0f);
        auto count = [&] (bool jumps)
        {
            p->prepareToPlay (48000.0, 256); ph.ppq = 0.0; ph.bpm = 120.0; ph.playing = true;
            int n = run (*p, 1, on ({ 45 }));
            juce::Random r (4);
            while (ph.ppq < 64.0)
            {
                const double before = ph.ppq;
                n += run (*p, 1);
                if (jumps && r.nextInt (20) == 0) { ph.ppq = before + 256 * (ph.bpm + 40.0) / 60.0 / 48000.0; }
            }
            run (*p, 1, off ({ 45 }));
            return n;
        };
        const int a = count (false), b = count (true);
        check (std::abs (a - b) <= 1, "tempobyten i blocket: " + juce::String (b) + " toner i stället för " + juce::String (a));
    }
    // Div-spår i Polyrytm: slaget på taktens början finns alltid i exporten
    {
        auto p = fresh ("Odd Seven Acid");
        auto st = p->currentSeqSettings();
        st.mode = sh812::seq::Mode::poly; st.stepPpq = 1.0 / 3.0;
        for (auto& l : st.lanes) l.on = false;
        auto& l = st.lanes[0]; l.on = true; l.type = 1; l.pulses = 5; l.steps = 1; l.pitch = 0;
        sh812::seq::Chord c; c.count = 1; c.notes[0] = 60;
        int missing = 0;
        for (int bar = 0; bar < 1000; bar += 5)
        {
            const double from = bar * 4.0;
            bool hit = false;
            const auto f = sh812::seq::renderMidiFile (p->getPattern(), st, c, from, from + 4.0, 120.0, 4, 4, false);
            for (auto* e : *f.getTrack (0)) hit = hit || (e->message.isNoteOn() && e->message.getTimeStamp() == 0.0);
            missing += hit ? 0 : 1;
        }
        check (missing == 0, "Div 5: " + juce::String (missing) + " av 200 takter saknar första slaget");
    }
    std::cout << "Sekvenserarens kantfall:\n  klart" << std::endl;
}

void testPolyrhythm()
{
    std::cout << "Polyrytm:" << std::endl;
    using namespace sh812::seq;

    // 1. Ren motor: 4 mot 3 i 4/4, en takt. Slag på 0,1,2,3 (grundton) och 0,4/3,8/3 (+7), accent där de möts.
    {
        Pattern pat;
        Settings s;
        s.mode = Mode::poly;
        s.lanes[0] = { true, 0, 4, 16, 0, 1 };
        s.lanes[1] = { true, 0, 3, 16, 7, 1 };
        Chord c;
        c.count = 1;
        c.notes[0] = 60;
        std::vector<NoteEvent> ev;
        generate (pat, s, c, 0.0, 4.0, ev);
        check (ev.size() == 7, "4 mot 3 ger " + juce::String ((int) ev.size()) + " slag i stället för 7");
        int accents = 0, fifths = 0;
        bool sorted = true;
        for (size_t i = 0; i < ev.size(); ++i)
        {
            accents += ev[i].velocity > 0.99f ? 1 : 0;
            fifths += ev[i].note == 67 ? 1 : 0;
            sorted = sorted && (i == 0 || ev[i - 1].ppqOn <= ev[i].ppqOn);
        }
        check (accents == 2, "accent där rytmerna möts: " + juce::String (accents) + " (väntat 2: båda tonerna på slag 1)");
        check (fifths == 3, "spår 2 (+7) spelar " + juce::String (fifths) + " gånger, väntat 3");
        check (sorted, "Polyrytm-händelserna är inte i tidsordning");
        bool third = false;
        for (const auto& e : ev)
            third = third || (e.note == 67 && std::abs (e.ppqOn - 4.0 / 3.0) < 1.0e-9);
        check (third, "spår 2 slår inte på 4/3 kvartsnot");

        // Samma ton från två spår på samma tid spelas en gång.
        s.lanes[1].pitch = 0;
        ev.clear();
        generate (pat, s, c, 0.0, 4.0, ev);
        check (ev.size() == 6, "dubbla toner slås inte ihop (" + juce::String ((int) ev.size()) + ")");

        // Euklid: 8 pulser, 3 hits -> 3 slag per takt. Tonhöjdssteg går ett steg per spelat slag.
        s.lanes[0] = { true, 0, 8, 3, 0, 3 };
        s.lanes[1].on = false;
        pat.lanesFromString ("0 5 12");
        ev.clear();
        generate (pat, s, c, 0.0, 8.0, ev);
        check (ev.size() == 6, "euklid 3 av 8 ger " + juce::String ((int) ev.size()) + " slag på två takter");
        if (ev.size() == 6)
            check (ev[0].note == 60 && ev[1].note == 65 && ev[2].note == 72 && ev[3].note == 60,
                   "tonhöjdsstegen följer inte slagen");

        // Div: var 3:e sextondel.
        s.lanes[0] = { true, 1, 3, 16, 0, 1 };
        s.stepPpq = 0.25;
        ev.clear();
        generate (pat, s, c, 0.0, 3.0, ev);
        check (ev.size() == 4 && std::abs (ev[1].ppqOn - 0.75) < 1.0e-9, "Div 3 slår inte var tredje sextondel");

        // Cykel 2 takter: 3 slag fördelade över 8 kvartsnoter.
        s.lanes[0] = { true, 0, 3, 16, 0, 1 };
        s.polyBars = 2;
        ev.clear();
        generate (pat, s, c, 0.0, 8.0, ev);
        check (ev.size() == 3 && std::abs (ev[1].ppqOn - 8.0 / 3.0) < 1.0e-9, "cykel på 2 takter stämmer inte");

        // Långt in i låten (takt 1000) ska slagen fortfarande ligga exakt på cykeln.
        s.polyBars = 1;
        ev.clear();
        generate (pat, s, c, 4000.0, 4004.0, ev);
        check (ev.size() == 3 && std::abs (ev[0].ppqOn - 4000.0) < 1.0e-9, "slagen glider långt in i låten");
    }

    // 2. Hela pluginet: alla Polyrytm-presets, uppspelning = export, inga hängande toner.
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    TestPlayHead ph;
    auto setParam = [&] (const char* id, float value)
    {
        auto* p = proc->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    auto getParam = [&] (const char* id) { return proc->apvts.getRawParameterValue (id)->load(); };

    int polyPresets = 0;
    for (int i = 0; i < proc->getNumPrograms(); ++i)
    {
        // Alla presets som använder Polyrytm (kategorierna Polyrhythm och Subharmonic; Song testas för sig).
        if (proc->getProgramName (i).startsWith ("Song"))
            continue;
        proc->setCurrentProgram (i);
        if (getParam (sh812::pid::polyOn) < 0.5f)
            continue;
        ++polyPresets;
        const auto name = proc->getProgramName (i);
        setParam (sh812::pid::seqMidiOut, 1.0f);

        int ons = 0, offs = 0;
        const auto live = runTransport (*proc, ph, 8.0, { 48 }, ons, offs);
        check (ons >= 8, name + ": för få toner (" + juce::String (ons) + ")");
        check (ons == offs, name + ": " + juce::String (ons) + " note on men " + juce::String (offs) + " note off");
        check (proc->getActiveVoiceCount() == 0, name + ": röster hänger kvar");

        juce::String why;
        const auto file = proc->writeMidiExport (0.0, 32.0, "test-poly.mid");
        const bool same = sameNotes (live, readMidiFile (file, 0.0), why);
        check (same, name + ": export skiljer sig från uppspelningen: " + why);
    }
    check (polyPresets == 12, "väntade 12 presets med Polyrytm, hittade " + juce::String (polyPresets));

    // 3. Gamla presets har Polyrytm av.
    proc->setCurrentProgram (findPreset (*proc, "Odd Seven Acid"));
    check (getParam (sh812::pid::polyOn) < 0.5f, "Polyrytm är på i ett gammalt preset");

    // 4. Tonhöjdsstegen sparas med projektet; äldre sparat läge utan spår ger nollor.
    proc->setCurrentProgram (findPreset (*proc, "Phase Pluck"));
    proc->getPattern().lanePitch[2][5] = -7;
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    {
        std::unique_ptr<Sh812Processor> other (dynamic_cast<Sh812Processor*> (createPluginFilter()));
        other->setStateInformation (state.getData(), (int) state.getSize());
        check (other->getPattern().lanePitch[2][5].load() == -7 && other->getPattern().lanePitch[0][1].load() == 3,
               "Polyrytm-spårens toner sparas inte med projektet");
        check (other->apvts.getRawParameterValue (sh812::pid::polyOn)->load() > 0.5f, "Polyrytm av/på sparas inte");

        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        auto tree = juce::ValueTree::fromXml (*xml);
        tree.getChildWithName ("Pattern").removeProperty ("lanes", nullptr);
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*tree.createXml(), old);
        other->setStateInformation (old.getData(), (int) old.getSize());
        check (other->getPattern().lanePitch[0][1].load() == 0, "äldre sparat läge utan spår ger inte nollor");
    }

    // 5. Dra MIDI: Polyrytm stängs av och kommer tillbaka.
    proc->sequencerExported();
    check (getParam (sh812::pid::polyOn) < 0.5f && proc->isBypassedByExport(), "Polyrytm stängs inte av efter export");
    {
        const auto file = proc->writeMidiExport (0.0, 16.0, "test-poly-bypass.mid");
        check (! readMidiFile (file, 0.0).empty(), "export i bypass blir tom för Polyrytm");
    }
    proc->sequencerExported();   // andra dragningen i rad
    proc->reenableSequencer();
    check (getParam (sh812::pid::polyOn) > 0.5f, "Slå på igen återställer inte Polyrytm");

    std::cout << "  " << polyPresets << " presets, export = uppspelning, sparat läge ok" << std::endl;
}

void testSubharmonics()
{
    std::cout << "Undertoner:" << std::endl;
    auto measure = [] (int div, int osc) -> double
    {
        std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
        auto set = [&] (const char* id, float v)
        {
            auto* p = proc->apvts.getParameter (id);
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        };
        proc->setCurrentProgram (findPreset (*proc, "Init Poly"));
        set (sh812::pid::mixOsc1, 0.0f);
        set (sh812::pid::mixOsc2, 0.0f);
        set (sh812::pid::osc1Wave, 3.0f);   // sinus -> ren ton att räkna nollgenomgångar på
        set (sh812::pid::osc2Wave, 3.0f);
        set (sh812::pid::osc2Semi, 0.0f);
        set (sh812::pid::osc2Fine, 0.0f);
        set (sh812::pid::drift, 0.0f);
        set (sh812::pid::cutoff, 20000.0f);
        set (sh812::pid::osc3Wave, 3.0f);
        set (sh812::pid::osc3Semi, 0.0f);
        set (sh812::pid::osc3Fine, 0.0f);
        set (osc == 1 ? sh812::pid::mixSubh1 : osc == 2 ? sh812::pid::mixSubh2 : sh812::pid::mixSubh3, 1.0f);
        set (osc == 1 ? sh812::pid::osc1SubDiv : osc == 2 ? sh812::pid::osc2SubDiv : sh812::pid::osc3SubDiv, (float) div);

        const double sr = 48000.0;
        const int block = 480;
        proc->setRateAndBufferSizeDetails (sr, block);
        proc->prepareToPlay (sr, block);
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        int crossings = 0;
        float prev = 0.0f;
        for (int b = 0; b < 150; ++b)   // 1.5 s, räkna den sista sekunden
        {
            buffer.clear();
            midi.clear();
            if (b == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.9f), 0);
            proc->processBlock (buffer, midi);
            const float* d = buffer.getReadPointer (0);
            for (int i = 0; i < block; ++i)
            {
                if (b >= 50 && prev <= 0.0f && d[i] > 0.0f)
                    ++crossings;
                prev = d[i];
            }
        }
        return crossings;
    };

    const auto f1 = measure (4, 1);
    const auto f2 = measure (3, 2);
    const auto f3 = measure (2, 3);
    std::cout << "  A4 / 4 = " << f1 << " Hz, A4 / 3 = " << f2 << " Hz, A4 / 2 = " << f3 << " Hz" << std::endl;
    check (std::abs (f3 - 220.0) <= 2.0, "undertonen på OSC 3 ÷2 ger " + juce::String (f3) + " Hz (väntat 220)");
    check (std::abs (f1 - 110.0) <= 2.0, "undertonen på OSC 1 ÷4 ger " + juce::String (f1) + " Hz (väntat 110)");
    check (std::abs (f2 - 146.67) <= 2.0, "undertonen på OSC 2 ÷3 ger " + juce::String (f2) + " Hz (väntat 147)");
}

void testSongMode()
{
    std::cout << "Låt (song mode):" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    TestPlayHead ph;
    int songs = 0;
    for (int i = 0; i < proc->getNumPrograms(); ++i)
    {
        if (! proc->getProgramName (i).startsWith ("Song"))
            continue;
        proc->setCurrentProgram (i);
        if (proc->apvts.getRawParameterValue (sh812::pid::arrForm)->load() > 0.5f)
            continue;       // presets med låtform följer markörerna – testas i testChords
        ++songs;
        const auto name = proc->getProgramName (i);
        if (auto* p = proc->apvts.getParameter (sh812::pid::seqMidiOut)) p->setValueNotifyingHost (1.0f);

        // 1. Uppspelning = export, block för block (fills delar toner över blockgränser).
        int ons = 0, offs = 0;
        const auto live = runTransport (*proc, ph, 8.0, { 48 }, ons, offs);
        check (ons == offs && proc->getActiveVoiceCount() == 0, name + ": hängande toner");
        juce::String why;
        const auto file8 = proc->writeMidiExport (0.0, 32.0, "test-song8.mid");
        const bool same = sameNotes (live, readMidiFile (file8, 0.0), why);
        check (same, name + ": export skiljer sig från uppspelningen: " + why);

        // 2. Fem minuter i 120 BPM = 150 takter: ska variera och bygga spänning.
        const double end = 600.0;
        const auto file = proc->writeMidiExport (0.0, end, "test-song.mid");
        juce::FileInputStream in (file);
        juce::MidiFile mf;
        if (! (in.openedOk() && mf.readFrom (in)))
        {
            check (false, name + ": exporten kan inte läsas");
            continue;
        }
        const double tpq = mf.getTimeFormat();
        const int bars = (int) (end / 4.0);
        std::vector<juce::String> shape ((size_t) bars);
        std::vector<int> count ((size_t) bars, 0);
        double velStart = 0, velEnd = 0;
        int nStart = 0, nEnd = 0, octaveUps = 0, lastNote = -1;
        const int phrase = sh812::songPhraseBars ((int) proc->apvts.getRawParameterValue (sh812::pid::songPhrase)->load());
        for (int t = 0; t < mf.getNumTracks(); ++t)
            for (const auto* e : *mf.getTrack (t))
                if (e->message.isNoteOn())
                {
                    const double ppq = e->message.getTimeStamp() / tpq;
                    const int bar = (int) (ppq / 4.0);
                    if (bar >= bars) continue;
                    shape[(size_t) bar] << juce::roundToInt ((ppq - bar * 4.0) * 8.0) << ":" << e->message.getNoteNumber() << ",";
                    ++count[(size_t) bar];
                    const int inPhrase = bar % phrase;
                    if (inPhrase == 0) { velStart += e->message.getVelocity(); ++nStart; }
                    if (inPhrase == phrase - 1) { velEnd += e->message.getVelocity(); ++nEnd; }
                    if (lastNote >= 0 && e->message.getNoteNumber() - lastNote >= 12) ++octaveUps;
                    lastNote = e->message.getNoteNumber();
                }
        std::set<juce::String> distinct (shape.begin(), shape.end());
        const int minC = *std::min_element (count.begin(), count.end());
        const int maxC = *std::max_element (count.begin(), count.end());
        velStart /= std::max (1, nStart);
        velEnd /= std::max (1, nEnd);
        std::cout << "  " << name.paddedRight (' ', 24) << (int) distinct.size() << " olika takter av " << bars
                  << ", " << minC << "–" << maxC << " toner/takt, styrka fras-start " << juce::roundToInt (velStart)
                  << " -> fras-slut " << juce::roundToInt (velEnd) << std::endl;
        check ((int) distinct.size() >= bars / 3, name + ": för platt – bara " + juce::String ((int) distinct.size()) + " olika takter");
        check (maxC - minC >= 3, name + ": tätheten varierar för lite");
        check (velEnd > velStart + 8.0, name + ": ingen spänning – styrkan byggs inte upp genom frasen");
        check (octaveUps > 0, name + ": inga oktavlyft");
    }
    check (songs == 4, "väntade 4 Song-presets, hittade " + juce::String (songs));
}

void testArrangement()
{
    std::cout << "Låtform (arrangemang):" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    int song = -1;
    for (int i = 0; i < proc->getNumPrograms(); ++i)
        if (proc->getProgramName (i) == "Song - Acid Night") song = i;
    proc->setCurrentProgram (song);
    if (auto* p = proc->apvts.getParameter (sh812::pid::arrForm))      p->setValueNotifyingHost (p->convertTo0to1 ((float) ijoli::arr::classic));
    if (auto* p = proc->apvts.getParameter (sh812::pid::seqMidiOut))   p->setValueNotifyingHost (1.0f);

    // Klassisk form över 160 takter: intro 0–15, uppbyggnad 16–31, huvuddel 32–63, break 64–87, buildup 88–95, drop 96.
    {   // Sections-spåret är av som standard: ett enda spår, så att inget hamnar på andra syntar
        juce::FileInputStream in (proc->writeMidiExport (0.0, 640.0, "test-arr0.mid"));
        juce::MidiFile mf;
        check (in.openedOk() && mf.readFrom (in) && mf.getNumTracks() == 1, "exporten har extra spår fast Section map är av");
        proc->sectionMap = true;
        juce::MemoryBlock mb;
        proc->getStateInformation (mb);
        proc->sectionMap = false;
        proc->setStateInformation (mb.getData(), (int) mb.getSize());
        check (proc->sectionMap.load(), "Section map sparas inte");
    }
    const auto file = proc->writeMidiExport (0.0, 640.0, "test-arr.mid");
    const auto notes = readMidiFile (file, 0.0);
    auto count = [&] (int fromBar, int toBar)
    {
        int c = 0;
        for (const auto& n : notes) c += (n.ppq >= fromBar * 4.0 && n.ppq < toBar * 4.0) ? 1 : 0;
        return c;
    };
    const double main = count (32, 64) / 32.0, brk = count (64, 88) / 24.0, lastTwo = count (94, 96) / 2.0;
    check (count (0, 8) == 0, "synthen spelar i introts första halva");
    check (brk < main * 0.6 && brk > 0.0, "breaket är inte glest (" + juce::String (brk, 1) + " mot " + juce::String (main, 1) + " toner/takt)");
    check (lastTwo > brk * 1.5, "ingen spänning i buildup (" + juce::String (lastTwo, 1) + " toner/takt)");
    // Andningspaus: inget under sista åttondelen före dropet.
    int inGap = 0;
    for (const auto& n : notes) inGap += (n.ppq >= 95.875 * 4.0 && n.ppq < 96.0 * 4.0) ? 1 : 0;
    check (inGap == 0, "ingen paus före dropet");
    juce::StringArray markers;
    {
        juce::FileInputStream in (file);
        juce::MidiFile mf;
        if (in.openedOk() && mf.readFrom (in))
            for (int t = 0; t < mf.getNumTracks(); ++t)
                for (const auto* e : *mf.getTrack (t))
                    if (e->message.isTextMetaEvent() && e->message.getMetaEventType() == 6)
                        markers.add (e->message.getTextFromTextMetaEvent());
    }
    check (markers.contains ("Break") && markers.contains ("Drop") && markers.contains ("Outro"), "markörerna saknas");
    // Sektioner-spåret: break = F3 (53) på takt 65, drop = A3 (57) på takt 97.
    bool breakNote = false, dropNote = false;
    {
        juce::FileInputStream in (file);
        juce::MidiFile mf;
        if (in.openedOk() && mf.readFrom (in))
            for (int t = 0; t < mf.getNumTracks(); ++t)
            {
                juce::String name;
                for (const auto* e : *mf.getTrack (t))
                {
                    if (e->message.isTrackNameEvent()) name = e->message.getTextFromTextMetaEvent();
                    if (name == "Sections" && e->message.isNoteOn())
                    {
                        const double x = e->message.getTimeStamp() / mf.getTimeFormat();
                        breakNote = breakNote || (std::abs (x - 256.0) < 1e-6 && e->message.getNoteNumber() == 53);
                        dropNote = dropNote || (std::abs (x - 384.0) < 1e-6 && e->message.getNoteNumber() == 57);
                    }
                }
            }
    }
    check (breakNote && dropNote, "Sektioner-spåret saknas eller har fel toner");

    // Live = export: 104 takter med DAW:ns markörer över hela låten.
    TestPlayHead ph;
    ph.loopStart = 0.0;
    ph.loopEnd = 640.0;
    int ons = 0, offs = 0;
    const auto live = runTransport (*proc, ph, 104.0, { 48 }, ons, offs);
    std::vector<SeqNote> exported;
    for (const auto& n : readMidiFile (proc->writeMidiExport (0.0, 640.0, "test-arr2.mid"), 0.0))
        if (n.ppq < 104.0 * 4.0) exported.push_back (n);
    juce::String why;
    const bool same = sameNotes (live, exported, why);
    check (same, "låtform: live skiljer sig från exporten: " + why);
    check (ons == offs && proc->getActiveVoiceCount() == 0, "låtform: hängande toner");
    std::cout << "  huvuddel " << juce::String (main, 1) << ", break " << juce::String (brk, 1) << ", buildup-slut "
              << juce::String (lastTwo, 1) << " toner/takt, " << markers.size() << " markörer, live = export" << std::endl;
}

// v2.2: 64 steg, Meet och triorna.
void testMeet()
{
    std::cout << "Meet:" << std::endl;
    namespace seq = sh812::seq;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    auto setParam = [] (Sh812Processor& pr, const char* id, float value)
    {
        auto* p = pr.apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    TestPlayHead ph;
    juce::String why;
    int ons = 0, offs = 0;

    // Gamla parametrar har samma område som förut (automation), tilläggen är noll.
    for (auto* id : { sh812::pid::seqLength, sh812::pid::seqAccLen, sh812::pid::seqGateLen })
        check (std::abs (proc->apvts.getParameter (id)->convertFrom0to1 (1.0f) - 32.0f) < 0.01f, juce::String (id) + " har fått ett nytt område");
    check (proc->currentSeqSettings().length == 16 && proc->currentSeqSettings().meetPpq <= 0.0, "Meet eller extra steg är inte av som standard");

    // Ett sparat mönster med 32 steg (före v2.2): steg 33-64 upprepar det.
    {
        auto t = proc->getPattern().toTree();
        t.setProperty ("on", juce::String::repeatedString ("10010110", 4), nullptr);
        t.setProperty ("pitch", juce::String::repeatedString ("0 1 2 3 4 5 6 7 ", 4).trim(), nullptr);
        proc->getPattern().fromTree (t);
        bool ok = true;
        for (size_t i = 0; i < 64; ++i)
            ok = ok && proc->getPattern().on[i].load() == (juce::String ("10010110")[(int) i % 8] == '1') && proc->getPattern().pitch[i].load() == (int) i % 8;
        check (ok, "ett gammalt mönster med 32 steg fortsätter inte i steg 33-64");
    }

    // 61 steg med möte var fjärde takt: börjar om på takt 5, 9 ... och export = uppspelning.
    setParam (*proc, sh812::pid::seqMode, 2.0f);
    setParam (*proc, sh812::pid::seqMidiOut, 1.0f);
    setParam (*proc, sh812::pid::seqLength, 32.0f);
    setParam (*proc, sh812::pid::seqLengthX, 29.0f);
    setParam (*proc, sh812::pid::meetBars, 4.0f);
    juce::StringArray tokens;
    for (int i = 0; i < 61; ++i) tokens.add (juce::String (i % 24));
    proc->getPattern().fromString (tokens.joinIntoString (" "));
    const auto live = runTransport (*proc, ph, 12.0, { 48 }, ons, offs);
    check (ons == offs, "Meet: hängande toner");
    check (sameNotes (live, readMidiFile (proc->writeMidiExport (0.0, 48.0, "test-meet.mid"), 0.0), why), "Meet: export skiljer sig: " + why);
    check (live.size() == 192, "Meet: fel antal toner (" + juce::String ((int) live.size()) + ")");
    for (size_t i = 0; i < live.size(); ++i)
        if (live[i].note != 48 + (int) (i % 64 % 61) % 24)
        {
            check (false, "Meet: fel ton på steg " + juce::String ((int) i));
            break;
        }

    // Displayens räkning.
    setParam (*proc, sh812::pid::meetBars, 63.0f);
    auto fit = seq::meetFit (proc->currentSeqSettings());
    check (fit.grid && ! fit.length && fit.suggestion == 63, "61 steg och 63 takter ska ge förslaget 63, inte " + juce::String (fit.suggestion));
    {
        seq::Settings s;
        s.length = 7;
        check (seq::barsUntilDownbeat (s) == 7, "7 steg är tillbaka på taktslaget efter 7 takter");
        s.length = 16;
        check (seq::barsUntilDownbeat (s) == 1, "16 steg är tillbaka varje takt");
        s.stepPpq = 0.75; s.meetPpq = 4.0;
        check (! seq::meetFit (s).grid, "punkterade åttondelar träffar inte varje takt");
        // Alla rater, längder och möten: steget är aldrig negativt, ökar med ett och nollas exakt en gång per möte.
        bool ok = true;
        for (int rate = 0; rate < 8; ++rate)
            for (double bar : { 4.0, 3.0, 3.5 })
                for (int bars : { 1, 5, 63 })
                {
                    s.stepPpq = seq::rateToPpq (rate); s.meetPpq = bars * bar;
                    const auto total = (int64_t) std::ceil (3.0 * s.meetPpq / s.stepPpq - 1.0e-6);
                    int zeros = 0;
                    for (int64_t n = 0; n < total; ++n)
                    {
                        const auto c = seq::cycleStep (n, s);
                        zeros += c == 0;
                        ok = ok && c >= 0 && (n == 0 || c == 0 || c == seq::cycleStep (n - 1, s) + 1);
                    }
                    ok = ok && zeros == 3;
                }
        check (ok, "cycleStep räknar fel för någon kombination");
    }

    // Triorna: tre instanser på samma tangent. De möts på varje möte och aldrig däremellan, och summan klipper inte.
    std::vector<int> trio;
    for (int i = 0; i < proc->getNumPrograms(); ++i)
        if (sh812::getFactoryPresets()[(size_t) i].category == "Trio") trio.push_back (i);
    check (trio.size() == 12, "fel antal trio-presets");
    for (size_t t = 0; t + 2 < trio.size(); t += 3)
    {
        std::vector<seq::Settings> s;
        juce::AudioBuffer<float> sum;
        juce::String line;
        for (size_t k = 0; k < 3; ++k)
        {
            proc->setCurrentProgram (trio[t + k]);
            const auto name = proc->getProgramName (trio[t + k]);
            s.push_back (proc->currentSeqSettings());
            check (name.endsWith (" " + juce::String (s.back().length)), name + ": namnet stämmer inte med längden " + juce::String (s.back().length));
            check (seq::meetFit (s.back()).length, name + ": går inte jämnt upp i mötet");
            setParam (*proc, sh812::pid::seqMidiOut, 1.0f);
            const auto notes = runTransport (*proc, ph, 18.0, { 57 }, ons, offs);
            check (ons == offs && ons > 10, name + ": hängande toner eller för få");
            check (sameNotes (notes, readMidiFile (proc->writeMidiExport (0.0, 72.0, "test-trio.mid"), 0.0), why), name + ": export skiljer sig: " + why);

            // 24 takter ljud i 100 BPM (SH812_TRIO_BARS för längre ljudprov).
            const double trioBars = juce::SystemStats::getEnvironmentVariable ("SH812_TRIO_BARS", "24").getDoubleValue();
            ph.bpm = 100.0;
            proc->setPlayHead (&ph);
            proc->prepareToPlay (44100.0, 512);
            const int total = (int) (trioBars * 4.0 * 0.6 * 44100.0);
            if (sum.getNumSamples() == 0) { sum.setSize (2, total); sum.clear(); }
            juce::AudioBuffer<float> b (2, 512);
            juce::MidiBuffer midi;
            float peak = 0.0f;
            double sq = 0.0;
            for (int pos = 0; pos + 512 <= total; pos += 512)
            {
                ph.ppq = pos / 44100.0 / 0.6;
                ph.playing = true;
                midi.clear();
                if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 57, 0.9f), 0);
                b.clear();
                proc->processBlock (b, midi);
                peak = std::max (peak, b.getMagnitude (0, 512));
                sq += std::pow (b.getRMSLevel (0, 0, 512), 2.0) * 512.0;
                for (int ch = 0; ch < 2; ++ch) sum.addFrom (ch, pos, b, ch, 0, 512);
            }
            ph.playing = false;
            ph.bpm = 120.0;
            line << "  " << name << " topp " << juce::String (peak, 2) << " rms " << juce::String (std::sqrt (sq / total), 3);
        }
        const auto steps = (int64_t) std::llround (s[0].meetPpq / s[0].stepPpq);
        check (std::abs (s[1].meetPpq - s[0].meetPpq) + std::abs (s[2].meetPpq - s[0].meetPpq) < 1.0e-9, "trion har olika möten");
        int meets = 0;
        for (int64_t n = 0; n < 3 * steps; ++n)
        {
            bool all = true;
            for (const auto& x : s) all = all && seq::cycleStep (n, x) % x.length == 0;
            meets += all;
        }
        check (meets == 3, "trion möts " + juce::String (meets) + " gånger på tre möten");
        const float peak = sum.getMagnitude (0, sum.getNumSamples());
        check (peak < 1.0f && peak > 0.3f, "trions summa har toppen " + juce::String (peak));
        std::cout << line << "  = " << juce::String (peak, 2) << std::endl;
        if (const auto dir = juce::SystemStats::getEnvironmentVariable ("SH812_TRIO_DIR", {}); dir.isNotEmpty())
            writeWav (juce::File (dir).getChildFile (proc->getProgramName (trio[t]).upToLastOccurrenceOf (" ", false, false) + ".wav"), sum, 44100.0);
    }
}

// v2.1: ackordföljden i sekvensern.
void testChords()
{
    std::cout << "Ackordföljd:" << std::endl;
    namespace harm = ijoli::harm;
    check (sh812::chordProgNames.size() == harm::numProgressions + 1, "namnlistan över ackordföljder stämmer inte");
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    auto setParam = [&] (const char* id, float value)
    {
        auto* p = proc->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    TestPlayHead ph;
    juce::String why;
    int ons = 0, offs = 0;

    // A-moll, I VI III VII med två takter per ackord: grundtonen ska gå A F C G.
    setParam (sh812::pid::seqMode, 2.0f);
    setParam (sh812::pid::seqMidiOut, 1.0f);
    proc->getPattern().fromString ("0 3 7 12");
    setParam (sh812::pid::seqLength, 4.0f);
    setParam (sh812::pid::chordProg, 1.0f);
    const auto notes = runTransport (*proc, ph, 8.0, { 45 }, ons, offs);
    check (ons == offs, "ackordföljd: hängande toner");
    const int want[4][4] { { 45, 48, 52, 57 }, { 41, 45, 48, 53 }, { 48, 52, 55, 60 }, { 43, 47, 50, 55 } };
    for (int c = 0; c < 4; ++c)
    {
        juce::String got;
        bool ok = true;
        int k = 0;
        for (const auto& n : notes)
            if (n.ppq > c * 8.0 - 0.01 && n.ppq < c * 8.0 + 0.9 && k < 4)
            {
                ok = ok && n.note == want[c][k++];
                got << n.note << " ";
            }
        check (ok && k == 4, "ackord " + juce::String (c + 1) + " har fel toner: " + got);
    }
    check (sameNotes (notes, readMidiFile (proc->writeMidiExport (0.0, 32.0, "test-chords.mid"), 0.0), why),
           "ackordföljd: export skiljer sig från uppspelningen: " + why);

    // Alla presets med ackordföljd, även de med låtform: live med markörer = export, och tonerna byts.
    int found = 0;
    for (int i = 0; i < proc->getNumPrograms(); ++i)
    {
        proc->setCurrentProgram (i);
        if (proc->apvts.getRawParameterValue (sh812::pid::chordProg)->load() < 0.5f)
            continue;
        ++found;
        setParam (sh812::pid::seqMidiOut, 1.0f);
        const bool form = proc->apvts.getRawParameterValue (sh812::pid::arrForm)->load() > 0.5f;
        ph.loopStart = 0.0;
        ph.loopEnd = form ? 512.0 : 64.0;
        const double bars = form ? 40.0 : 16.0;
        const auto live = runTransport (*proc, ph, bars, { 45, 48, 52 }, ons, offs);
        std::vector<SeqNote> exported;
        for (const auto& n : readMidiFile (proc->writeMidiExport (ph.loopStart, ph.loopEnd, "test-chords2.mid"), 0.0))
            if (n.ppq < bars * 4.0) exported.push_back (n);
        const auto name = proc->getProgramName (i);
        check (! live.empty() && sameNotes (live, exported, why), name + ": export skiljer sig: " + why);
        // Långa pads får klinga ut längre än testets svans – då räcker det att varje note-on har en note-off.
        const bool longRelease = proc->apvts.getRawParameterValue (sh812::pid::aRelease)->load() > 1.0f;
        check (ons == offs && (longRelease || proc->getActiveVoiceCount() == 0), name + ": hängande toner");
        const auto with = readMidiFile (proc->writeMidiExport (0.0, ph.loopEnd, "test-chords3.mid"), 0.0);
        setParam (sh812::pid::chordProg, 0.0f);
        const auto without = readMidiFile (proc->writeMidiExport (0.0, ph.loopEnd, "test-chords4.mid"), 0.0);
        check (! sameNotes (with, without, why), name + ": ackordföljden hörs inte");
    }
    check (found >= 12, "för få presets med ackordföljd");
    std::cout << "  " << found << " presets, live = export" << std::endl;
}

// v2.1: LFO 2, matrisen, aftertouch och synkat delay.
void testModulation()
{
    std::cout << "Modulation:" << std::endl;
    std::unique_ptr<Sh812Processor> proc;
    // Startljudet har effekter – mät på rena standardvärden.
    auto fresh = [&]
    {
        proc.reset (dynamic_cast<Sh812Processor*> (createPluginFilter()));
        for (auto* p : proc->getParameters())
            p->setValueNotifyingHost (p->getDefaultValue());
    };
    auto setParam = [&] (const char* id, float value)
    {
        auto* p = proc->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    auto slot = [&] (int m, int src, int dst, float amount)
    {
        setParam (sh812::pid::modSrcIds[m], (float) src);
        setParam (sh812::pid::modDstIds[m], (float) dst);
        setParam (sh812::pid::modAmtIds[m], amount);
    };
    auto rmsBetween = [] (const juce::AudioBuffer<float>& b, int ch, double from, double to)
    {
        return b.getRMSLevel (ch, (int) (from * 48000.0), (int) ((to - from) * 48000.0));
    };
    check (sh812::modSourceNames.size() == (int) sh812::dsp::ModSource::count
           && sh812::modDestNames.size() == (int) sh812::dsp::ModDest::count, "matrisens namnlistor stämmer inte");

    using M = juce::MidiMessage;
    juce::AudioBuffer<float> a, b;
    const std::vector<Event> hold { { 0.0, M::noteOn (1, 48, 0.8f) }, { 1.9, M::noteOff (1, 48) } };

    // Varje mål ska höras, och ingen kombination får ge NaN eller klipp.
    for (int dst = 1; dst < sh812::modDestNames.size(); ++dst)
    {
        fresh();
        setParam (sh812::pid::cutoff, 900.0f);
        setParam (sh812::pid::osc1Wave, 1.0f);
        setParam (sh812::pid::mixOsc3, 0.5f);
        render (*proc, 48000.0, 256, 2.0, hold, &a);
        slot (0, 2, dst, 0.7f);
        setParam (sh812::pid::lfo2Rate, 2.0f);
        const auto r = render (*proc, 48000.0, 256, 2.0, hold, &b);
        double diff = 0.0;
        for (int i = 0; i < a.getNumSamples(); ++i)
            diff += std::abs (a.getSample (0, i) - b.getSample (0, i));
        diff /= a.getNumSamples();
        check (r.finite && r.peak <= 1.0f, "LFO 2 > " + sh812::modDestNames[dst] + ": klipper eller NaN");
        check (diff > 0.002, "LFO 2 > " + sh812::modDestNames[dst] + " hörs inte (" + juce::String (diff, 5) + ")");
    }

    // Aftertouch: tryck på hela klaviaturen respektive bara den ton som spelas öppnar volymen.
    for (int type = 0; type < 3; ++type)
    {
        fresh();
        setParam (sh812::pid::aDecay, 0.01f);
        slot (0, 6, 9, -1.0f);
        std::vector<Event> e { { 0.0, M::noteOn (1, 48, 0.8f) } };
        if (type == 0) e.push_back ({ 1.0, M::channelPressureChange (1, 127) });
        if (type == 1) e.push_back ({ 1.0, M::aftertouchChange (1, 48, 127) });
        if (type == 2) e.push_back ({ 1.0, M::aftertouchChange (1, 50, 127) });
        e.push_back ({ 1.9, M::noteOff (1, 48) });
        render (*proc, 48000.0, 256, 2.0, e, &a);
        const float before = rmsBetween (a, 0, 0.5, 0.9), after = rmsBetween (a, 0, 1.3, 1.7);
        if (type < 2) check (after < before * 0.05f, juce::String (type == 0 ? "kanal" : "poly") + "-aftertouch fungerar inte");
        else          check (after > before * 0.7f, "poly-aftertouch påverkar fel ton");
    }

    // Panorering: tangentläget styr sidan.
    fresh();
    setParam (sh812::pid::spread, 0.0f);
    slot (0, 7, 10, 1.0f);
    render (*proc, 48000.0, 256, 1.0, { { 0.0, M::noteOn (1, 84, 0.8f) } }, &a);
    check (rmsBetween (a, 1, 0.2, 0.8) > 10.0f * rmsBetween (a, 0, 0.2, 0.8), "Key > Pan fungerar inte");

    // Synkad LFO 2: fyrkant på volymen i åttondelar = ljud på första halvan, tystnad på andra. Lika varje gång.
    TestPlayHead ph;
    auto playSynced = [&] (double startPpq, juce::AudioBuffer<float>& out)
    {
        proc->setPlayHead (&ph);
        proc->setRateAndBufferSizeDetails (48000.0, 256);
        proc->prepareToPlay (48000.0, 256);
        out.setSize (2, 256 * 188);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        for (int i = 0; i < 188; ++i)
        {
            ph.ppq = startPpq + i * 256 / 24000.0;
            midi.clear();
            if (i == 0) midi.addEvent (M::noteOn (1, 48, 0.8f), 0);
            proc->processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, i * 256, buf, ch, 0, 256);
        }
        proc->setPlayHead (nullptr);
    };
    fresh();
    setParam (sh812::pid::lfo2Wave, 3.0f);
    setParam (sh812::pid::lfo2Sync, 9.0f);     // 1/8 = 0,25 s i 120 BPM
    slot (0, 2, 9, 1.0f);
    playSynced (0.0, a);
    const float open = rmsBetween (a, 0, 0.51, 0.62), shut = rmsBetween (a, 0, 0.64, 0.74);
    check (shut < open * 0.05f, "synkad LFO 2 följer inte tempot (" + juce::String (open, 3) + "/" + juce::String (shut, 3) + ")");
    playSynced (0.25, a);                      // starta mitt i en åttondel: ska vara tyst direkt
    check (rmsBetween (a, 0, 0.01, 0.11) < open * 0.05f, "synkad LFO 2 är inte låst till låtens position");

    // Synkat delay: ett kort klick ska komma tillbaka efter exakt en punkterad åttondel (0,375 s i 120 BPM).
    fresh();
    setParam (sh812::pid::aDecay, 0.01f); setParam (sh812::pid::aSustain, 0.0f); setParam (sh812::pid::aRelease, 0.01f);
    setParam (sh812::pid::delayMix, 1.0f); setParam (sh812::pid::delayFb, 0.0f); setParam (sh812::pid::delayTime, 0.1f);
    setParam (sh812::pid::delaySync, 8.0f);
    render (*proc, 48000.0, 256, 1.8, { { 1.0, M::noteOn (1, 60, 1.0f) }, { 1.02, M::noteOff (1, 60) } }, &a);
    check (rmsBetween (a, 0, 1.37, 1.41) > 10.0f * rmsBetween (a, 0, 1.2, 1.36), "synkat delay kommer på fel tid");
    std::cout << "  klart" << std::endl;
}

void testStress()
{
    std::cout << "Stresstest (slumpade inställningar):" << std::endl;
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    juce::Random rnd (777);
    std::vector<Event> e;
    for (int n : { 28, 40, 52, 64, 76, 88 })
        e.push_back ({ 0.0, juce::MidiMessage::noteOn (1, n, 1.0f) });
    for (int i = 0; i <= 20; ++i)
        e.push_back ({ 0.05 + i * 0.05, juce::MidiMessage::pitchWheel (1, i * 780) });
    for (int n : { 28, 40, 52, 64, 76, 88 })
        e.push_back ({ 1.2, juce::MidiMessage::noteOff (1, n) });

    int worst = 0;
    double worstCpu = 0.0;
    for (int round = 0; round < 40; ++round)
    {
        for (auto* p : proc->getParameters())
            p->setValueNotifyingHost (rnd.nextFloat());
        // Ingen sekvenser här (testas separat), men extrema filter/feedback/unison.
        proc->apvts.getParameter (sh812::pid::seqMode)->setValueNotifyingHost (0.0f);
        if (round % 3 == 0)
        {
            for (const char* id : { sh812::pid::resonance, sh812::pid::drive, sh812::pid::feedback, sh812::pid::warmth })
                proc->apvts.getParameter (id)->setValueNotifyingHost (1.0f);
            proc->apvts.getParameter (sh812::pid::unison)->setValueNotifyingHost (1.0f);
        }

        const auto r = render (*proc, round % 2 == 0 ? 44100.0 : 96000.0, 197, 1.6, e, nullptr);
        worstCpu = std::max (worstCpu, r.cpuRatio);
        if (! r.finite || r.peak > 1.0001f)   // softClip når exakt 1.0 (+ flyttalsavrundning)
        {
            ++worst;
            check (false, "runda " + juce::String (round) + ": " + (r.finite ? "klipper" : "NaN/Inf"));
        }
    }
    std::cout << "  40 rundor, värsta CPU " << juce::String (worstCpu * 100.0, 1) << "% av realtid" << std::endl;
    check (worstCpu < 0.6, "CPU för hög i värsta fallet");
}

void testUserPresets()
{
    std::cout << "Egna presets:" << std::endl;
    auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SH812PresetTest");
    folder.deleteRecursively();
    Sh812Processor::setUserPresetFolder (folder);

    std::unique_ptr<Sh812Processor> a (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    a->setCurrentProgram (findPreset (*a, "Fat Ladder Bass"));
    a->apvts.getParameter (sh812::pid::cutoff)->setValueNotifyingHost (0.42f);
    a->apvts.getParameter (sh812::pid::seqLength)->setValueNotifyingHost (0.2f);
    a->getPattern().pitch[2] = 7;
    a->getPattern().on[5] = false;

    const auto file = a->saveUserPreset (juce::String::fromUTF8 ("Min Bas/Test: å"));
    check (file.existsAsFile(), "eget preset sparades inte");
    check (Sh812Processor::getUserPresetFiles().size() == 1, "fel antal egna presets");
    check (a->getUserPresetName() == juce::String::fromUTF8 ("Min Bas/Test: å"), "namnet på eget preset följer inte med");

    std::unique_ptr<Sh812Processor> b (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    check (b->loadUserPreset (file), "eget preset gick inte att ladda");
    for (auto* p : a->getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        auto* other = b->apvts.getParameter (rp->getParameterID());
        check (std::abs (other->getValue() - rp->getValue()) < 1.0e-4f, "eget preset: " + rp->getParameterID() + " skiljer sig");
    }
    check (b->getPattern().pitch[2].load() == 7 && ! b->getPattern().on[5].load(), "eget preset: mönstret följer inte med");

    // Namnet överlever spara/ladda av projektet.
    juce::MemoryBlock state;
    b->getStateInformation (state);
    std::unique_ptr<Sh812Processor> c (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    c->setStateInformation (state.getData(), (int) state.getSize());
    check (c->getUserPresetName() == juce::String::fromUTF8 ("Min Bas/Test: å"), "namnet på eget preset sparas inte i projektet");

    // Samma namn = skriv över, inte en ny fil. Fabrikspreset nollställer namnet.
    a->saveUserPreset (juce::String::fromUTF8 ("Min Bas/Test: å"));
    check (Sh812Processor::getUserPresetFiles().size() == 1, "överskrivning skapade en ny fil");
    a->setCurrentProgram (0);
    check (a->getUserPresetName().isEmpty(), "fabrikspreset nollställer inte namnet");
    check (a->saveUserPreset ("   ") == juce::File(), "tomt namn ska inte sparas");

    folder.deleteRecursively();
    Sh812Processor::setUserPresetFolder ({});
    std::cout << "  klart" << std::endl;
}

void snapshot (juce::Component& c, const juce::File& file, float scale = 1.0f)
{
    const auto image = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat png;
    check (out.openedOk() && png.writeImageToStream (image, out), "kunde inte spara skärmdump");
    std::cout << "Skärmdump: " << file.getFullPathName() << " (" << image.getWidth() << "x" << image.getHeight() << ")" << std::endl;
}

void testGuide()
{
    std::cout << "Hjälpsidan:" << std::endl;
    std::unique_ptr<Sh812Processor> p (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto& panel = dynamic_cast<Sh812Editor&> (*ed).getGuide();
    for (const auto& b : ijoli::guide::verify (panel, *p)) check (false, "hjälpsidan: " + b);
    std::cout << "  " << panel.getBook().topics.size() << " sidor" << std::endl;
}

// Fångar vilka ytor som målas om, så att delvis ommålning kan jämföras med en full.
struct RepaintLog : juce::CachedComponentImage
{
    explicit RepaintLog (juce::RectangleList<int>& a) : area (a) {}
    void paint (juce::Graphics&) override {}
    bool invalidateAll() override { area.add (0, 0, Sh812Editor::baseWidth, Sh812Editor::baseHeight); return false; }
    bool invalidate (const juce::Rectangle<int>& r) override { area.add (r); return false; }
    void releaseResources() override {}
    juce::RectangleList<int>& area;
};

// Utseendet: bakgrunden ritas en gång, delvis ommålning = full ommålning, små ytor och låg kostnad under spelning.
void testLook()
{
    std::cout << "Utseendet:" << std::endl;
    for (const char* preset : { "Odd Seven Acid", "Glass Tide 63", "Triplet Cascade" })
    {
        std::unique_ptr<Sh812Processor> p (dynamic_cast<Sh812Processor*> (createPluginFilter()));
        p->setCurrentProgram (findPreset (*p, preset));
        TestPlayHead ph;
        p->setPlayHead (&ph);
        p->setRateAndBufferSizeDetails (48000.0, 512);
        p->prepareToPlay (48000.0, 512);
        juce::RectangleList<int> dirty;   // före fönstret: det målar om sig även när det stängs
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto& e = dynamic_cast<Sh812Editor&> (*ed);
        e.setPanelsVisible (true, true, true);
        ed->setVisible (true);
        e.refreshNow();
        ed->setCachedComponentImage (new RepaintLog (dirty));
        auto screen = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const int builds = e.getBackgroundBuilds();
        dirty.clear();

        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
        double area = 0, ms = 0, worst = 0;
        const int frames = 60;
        for (int f = 0; f < frames; ++f)
        {
            for (int b = 0; b < 3; ++b)   // ca 32 ms ljud per bildruta
            {
                p->processBlock (buf, midi);
                midi.clear();
                ph.ppq += 512.0 / 48000.0 * ph.bpm / 60.0;
            }
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            e.refreshNow();
            for (const auto& r : dirty) area += r.getWidth() * r.getHeight();
            if (! dirty.isEmpty())
            {
                juce::Graphics g (screen);
                g.reduceClipRegion (dirty);
                ed->paintEntireComponent (g, false);
            }
            const double dt = juce::Time::getMillisecondCounterHiRes() - t0;
            ms += dt; worst = std::max (worst, dt);
            dirty.clear();
        }
        check (e.getBackgroundBuilds() == builds, "bakgrunden ritades om under spelning");
        const double share = area / frames / (Sh812Editor::baseWidth * Sh812Editor::baseHeight);
        check (share < 0.08, "för stor yta målas om under spelning: " + juce::String (share * 100.0, 1) + " %");

        const auto full = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        int differs = 0;
        juce::Rectangle<int> where;
        for (int y = 0; y < full.getHeight() - Sh812Editor::keysH; ++y)   // klaviaturen har en egen klocka som inte går i testet
            for (int x = 0; x < full.getWidth(); ++x)
            {
                const auto a = full.getPixelAt (x, y), b = screen.getPixelAt (x, y);
                if (std::abs (a.getRed() - b.getRed()) > 3 || std::abs (a.getGreen() - b.getGreen()) > 3) { ++differs; where = where.getUnion ({ x, y, 1, 1 }); }
            }
        check (differs == 0, "delvis ommålning skiljer sig från full: " + juce::String (differs) + " bildpunkter vid " + where.toString());
        std::cout << "  " << preset << ": " << juce::String (share * 100.0, 1) << " % av ytan, " << juce::String (ms / frames, 2) << " ms per bildruta (värst "
                  << juce::String (worst, 2) << ")" << std::endl;

        // Fälls en del in ändras formen: då ska bakgrunden byggas om direkt, inte sträckas.
        const int folded = e.getBackgroundBuilds();
        e.setPanelsVisible (true, false, true);
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        check (e.getBackgroundBuilds() == folded + 1, "bakgrunden byggs inte om när en del fälls in");
        e.setPanelsVisible (true, true, true);
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);

        // Ny storlek: bakgrunden byggs om en gång, inte för varje steg medan fönstret dras.
        const int before = e.getBackgroundBuilds();
        for (int i = 1; i <= 5; ++i)
        {
            const int w = Sh812Editor::baseWidth + i * 30;
            ed->setSize (w, w * Sh812Editor::baseHeight / Sh812Editor::baseWidth);
            ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        }
        juce::Thread::sleep (170);
        e.refreshNow();
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        check (e.getBackgroundBuilds() == before + 1, "bakgrunden ska byggas en gång efter storleksändring, blev " + juce::String (e.getBackgroundBuilds() - before));
        p->setPlayHead (nullptr);
    }
}

void screenshotGuide (juce::AudioProcessorEditor& ed, Sh812Editor& e, const juce::File& file)
{
    e.clickLogo();
    for (auto [q, tag] : { std::pair { "", "-help" }, std::pair { "how do I make it darker", "-ask" } })
    {
        e.getGuide().setQuestion (q);
        const auto im = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        const auto f = file.getSiblingFile (file.getFileNameWithoutExtension() + tag + ".png");
        f.deleteFile();
        juce::FileOutputStream o (f);
        juce::PNGImageFormat png;
        check (o.openedOk() && png.writeImageToStream (im, o), "kunde inte spara skärmdump (hjälp)");
    }
    e.clickLogo();
}

void screenshot (const juce::File& file)
{
    std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
    proc->setCurrentProgram (findPreset (*proc, "Odd Seven Acid"));
    std::unique_ptr<juce::AudioProcessorEditor> base (proc->createEditor());
    auto* editor = dynamic_cast<Sh812Editor*> (base.get());

    // Kompakt (standard): bara synthenheten.
    check (editor->getHeight() == Sh812Editor::synthH, "editorn startar inte kompakt");
    snapshot (*editor, file);
    snapshot (*editor, file.getSiblingFile (file.getFileNameWithoutExtension() + "-2x.png"), 2.0f);

    screenshotGuide (*editor, *editor, file);

    // Allt utfällt: synth + sekvenser + klaviatur, och storleken följer med.
    editor->setPanelsVisible (true, true, true);
    check (editor->getHeight() == Sh812Editor::baseHeight, "editorn växer inte när delarna fälls ut");
    check ((bool) proc->apvts.state.getProperty ("uiShowSeq", false), "utfällt läge sparas inte");
    snapshot (*editor, file.getSiblingFile (file.getFileNameWithoutExtension() + "-full.png"), 2.0f);

    // Meet med 61 steg (förslaget USE 63) och sida 2.
    proc->setCurrentProgram (findPreset (*proc, "Glass Tide 63"));
    editor->refreshNow();
    snapshot (*editor, file.getSiblingFile (file.getFileNameWithoutExtension() + "-meet.png"));
    proc->apvts.getParameter (sh812::pid::seqLengthX)->setValueNotifyingHost (29.0f / 32.0f);
    editor->refreshNow();
    snapshot (*editor, file.getSiblingFile (file.getFileNameWithoutExtension() + "-meet61.png"));

    // Polyrytm-vyn.
    proc->setCurrentProgram (findPreset (*proc, "Triplet Cascade"));
    editor->refreshNow();
    snapshot (*editor, file.getSiblingFile (file.getFileNameWithoutExtension() + "-poly.png"), 2.0f);

    // Skalning bevaras när man fäller in igen.
    editor->setSize (editor->getWidth() * 3 / 2, editor->getHeight() * 3 / 2);
    editor->setPanelsVisible (false, true, false);
    const int expectedH = juce::roundToInt ((Sh812Editor::synthH + Sh812Editor::unitGap + Sh812Editor::keysH) * 1.5f);
    check (std::abs (editor->getHeight() - expectedH) <= 2, "skalningen följer inte med vid utfällning");
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    ijoli::license::useTestClock();
    if (ijoli::stress::wanted()) return ijoli::stress::run<Sh812Processor>();
    juce::File wavDir, shot;

    for (int i = 1; i + 1 < argc; ++i)
    {
        const juce::String a (argv[i]);
        if (a == "--wav-dir")    wavDir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i]);
        if (a == "--screenshot") shot   = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i]);
    }
    if (wavDir != juce::File())
        wavDir.createDirectory();

    // --midi-dump fil: kontrollsumma av MIDI-exporten (128 takter) per preset. Jämför två versioner för att se att gamla mönster är orörda.
    if (argc > 2 && juce::String (argv[1]) == "--midi-dump")
    {
        std::unique_ptr<Sh812Processor> proc (dynamic_cast<Sh812Processor*> (createPluginFilter()));
        proc->sectionMap = true;   // som före v2.3.2, så att dumpar går att jämföra
        juce::String out;
        for (int i = 0; i < proc->getNumPrograms(); ++i)
        {
            proc->setCurrentProgram (i);
            const auto file = proc->writeMidiExport (0.0, 512.0, "dump.mid");
            juce::MemoryBlock data;
            file.loadFileAsData (data);
            out << i << " " << proc->getProgramName (i) << " " << juce::String::toHexString (data.toBase64Encoding().hashCode64()) << " " << (int) data.getSize() << "\n";
        }
        juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]).replaceWithText (out);
        return 0;
    }

    // SH812_LOOK=1: bara utseendet och skärmdumparna.
    if (juce::SystemStats::getEnvironmentVariable ("SH812_LOOK", {}).isNotEmpty())
        return testLook(), shot != juce::File() ? screenshot (shot) : void(), failures == 0 ? 0 : 1;

    const bool quick = juce::SystemStats::getEnvironmentVariable ("SH812_QUICK", {}).isNotEmpty();
    if (! quick) testPresets (wavDir);
    if (juce::SystemStats::getEnvironmentVariable ("SH812_PART", {}).isNotEmpty() && ! quick)
        return failures == 0 ? 0 : 1;    // delkörning: bara presets
    testVoiceModesAndPedal();
    testState();
    testSequencer();
    testPolyrhythm();
    testSubharmonics();
    testSongMode();
    testArrangement();
    testMeet();
    testSequencerEdges();
    testChords();
    testModulation();
    testGuide();
    {
        Sh812Processor typed;
        const auto bad = ijoli::typed::verify (typed.apvts, { { "cutoff", "1.5 kHz", "1.5 kHz" }, { "cutoff", "800", "800 Hz" } });
        check (bad.isEmpty(), "inskrivet i DAW:en: " + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }
    for (const auto& b : ijoli::license::verifyBeta<Sh812Processor> ("sh-812")) check (false, "beta och licens: " + b);
    testLook();
    testStress();
    testUserPresets();
    if (shot != juce::File())
        screenshot (shot);

    std::cout << (failures == 0 ? "ALLA TESTER OK" : juce::String (failures) + " FEL") << std::endl;
    return failures == 0 ? 0 : 1;
}
