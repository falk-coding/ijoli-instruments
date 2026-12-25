#pragma once
// Tester av pluginlagret (körs med <Shot> --test): sparat läge, egna presets, MIDI-export av låten.
#include "license/Tests.h"
#include "kit/tests/TypedTests.h"
#include "../Source/plugin/PluginProcessor.h"
#include "guide/GuidePanel.h"
#include "../Source/ui/Editor.h"
#include <functional>
#include <iostream>

namespace plugintest
{
inline int failures = 0;
inline void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  OK   " : "  FEL  ") << what << std::endl;
    if (! ok) ++failures;
}

inline void check (bool ok, const char* what) { check (ok, juce::String::fromUTF8 (what)); }

inline juce::StringArray values (Ls40Processor& p)
{
    juce::StringArray s;
    for (auto* prm : p.getParameters()) s.add (prm->getCurrentValueAsText());
    return s;
}

// Fångar vilka ytor som målas om, så att delvis ommålning kan jämföras med en full.
struct RepaintLog : juce::CachedComponentImage
{
    RepaintLog (juce::RectangleList<int>& a, juce::Component& c) : area (a), comp (c) {}
    void paint (juce::Graphics&) override {}
    bool invalidateAll() override { area.add (comp.getLocalBounds()); return false; }
    bool invalidate (const juce::Rectangle<int>& r) override { area.add (r); return false; }
    void releaseResources() override {}
    juce::RectangleList<int>& area;
    juce::Component& comp;
};

// Utseendet: bakgrunden ritas en gång, delvis ommålning = full ommålning, små ytor och låg kostnad under spelning.
inline void look()
{
    Ls40Processor p;
    p.setPlayConfigDetails (0, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
    juce::RectangleList<int> dirty;                       // måste leva längre än fönstret
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto& e = dynamic_cast<ls40::ui::Editor&> (*ed);
    ed->setVisible (true);
    e.refreshNow();
    auto shot = [&] { return ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); };
    ed->setCachedComponentImage (new RepaintLog (dirty, *ed));
    auto screen = shot();
    const int builds = e.getBackgroundBuilds();
    dirty.clear();

    juce::AudioBuffer<float> buf (p.getTotalNumOutputChannels(), 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
    double area = 0, ms = 0;
    const int frames = 60;
    for (int f = 0; f < frames; ++f)
    {
        for (int b = 0; b < 3; ++b) { p.processBlock (buf, midi); midi.clear(); }
        if (f == 20) midi.addEvent (juce::MidiMessage::noteOn (1, 64, 0.8f), 0);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        e.refreshNow();
        for (const auto& r : dirty) area += r.getWidth() * r.getHeight();
        if (! dirty.isEmpty())
        {
            juce::Graphics g (screen);
            g.reduceClipRegion (dirty);
            ed->paintEntireComponent (g, false);
        }
        ms += juce::Time::getMillisecondCounterHiRes() - t0;
        dirty.clear();
    }
    check (e.getBackgroundBuilds() == builds, "utseendet: bakgrunden ritas inte om under spelning");
    const double share = area / frames / (ed->getWidth() * ed->getHeight());
    check (share < 0.08, juce::String::fromUTF8 ("utseendet: ") + juce::String (share * 100.0, 1) + juce::String::fromUTF8 (" % av ytan och ") + juce::String (ms / frames, 2) + " ms per bildruta");
    const auto full = shot();
    int differs = 0;
    for (int y = 0; y < full.getHeight(); ++y)
        for (int x = 0; x < full.getWidth(); ++x)
        {
            const auto a = full.getPixelAt (x, y), b = screen.getPixelAt (x, y);
            if (std::abs (a.getRed() - b.getRed()) > 3 || std::abs (a.getGreen() - b.getGreen()) > 3) ++differs;
        }
    check (differs == 0, juce::String::fromUTF8 ("utseendet: delvis ommålning = full (") + juce::String (differs) + " avvikande bildpunkter)");

    // ny storlek: bakgrunden byggs en gång när man släppt, inte för varje steg
    const int before = e.getBackgroundBuilds();
    for (int i = 1; i <= 5; ++i) { ed->setSize (1000 + i * 50, (1000 + i * 50) * 58 / 100); shot(); }
    juce::Thread::sleep (170);
    e.refreshNow();
    shot();
    check (e.getBackgroundBuilds() == before + 1, "utseendet: bakgrunden byggs en gång efter storleksändring");
    ed->setCachedComponentImage (nullptr);
}

inline int run()
{
    using namespace ijoli;
    Ls40Processor a, b;
    a.setPlayConfigDetails (0, 2, 48000.0, 512); a.prepareToPlay (48000.0, 512);

    // alla fabrikspresets: unika namn, varje värde inom parameterns område
    {
        juce::StringArray names;
        for (int i = 0; i < a.getNumPrograms(); ++i) names.addIfNotAlreadyThere (a.getProgramName (i));
        check (names.size() == a.getNumPrograms() && names.size() >= 56, "presets: " + juce::String (names.size()) + " unika namn");
        juce::StringArray seen;
        for (int i = 0; i < a.getNumPrograms(); ++i) { a.setCurrentProgram (i); seen.addIfNotAlreadyThere (values (a).joinIntoString ("|")); }
        check (seen.size() == names.size(), "presets: alla ger olika inställningar");
    }

    // hjälpsidan: text till varje ratt, inga döda ljudnamn, allt går att söka fram
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (b.createEditor());
        ijoli::guide::Panel* panel = nullptr;
        std::function<void (juce::Component*)> look = [&] (juce::Component* c)
        {
            if (auto* p = dynamic_cast<ijoli::guide::Panel*> (c)) panel = p;
            for (auto* k : c->getChildren()) look (k);
        };
        look (ed.get());
        check (panel != nullptr, "hjälpsidan finns");
        if (panel != nullptr)
        {
            const auto bad = ijoli::guide::verify (*panel, b);
            check (bad.isEmpty(), "hjälpsidan: " + (bad.isEmpty() ? juce::String ((int) panel->getBook().topics.size()) + " sidor" : bad.joinIntoString ("; ")));
        }
    }

    {
        const auto bad = ijoli::typed::verify (b.apvts, { { "l1lvl", "40", "40" }, { "l1lvl", "40 %", "40" }, { "l1pan", "L30", "L30" }, { "l1pan", "-30", "L30" }, { "l1pan", "R55", "R55" }, { "l1pan", "C", "C" }, { "l1tone", "dark 40", "dark 40" }, { "l1tone", "bright 20", "bright 20" }, { "l1tone", "neutral", "neutral" }, { "l1pitch", "+12 st", "+12 st" }, { "l1fine", "-7", "-7 ct" }, { "attack", "500 ms", "500 ms" }, { "attack", "0.5", "500 ms" }, { "attack", "250", "250 ms" }, { "release", "2 s", "2.0 s" }, { "size", "14", "14.0 s" },
            { "cutoff", "1.5 kHz", "1.5 kHz" }, { "cutoff", "1.5k", "1.5 kHz" }, { "cutoff", "800", "800 Hz" } });
        check (bad.isEmpty(), "inskrivet i DAW:en: " + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }

    {
        const auto bad = ijoli::license::verifyBeta<Ls40Processor> ("ls-40");
        check (bad.isEmpty(), "beta och licens: " + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }
    look();

    // sparat läge
    a.setCurrentProgram (20);
    a.setSongBars (160);
    a.apvts.state.setProperty ("chordProg", 3, nullptr);
    a.apvts.state.setProperty ("userProg", "0,3,4", nullptr);
    juce::Random rnd (7);
    for (auto* prm : a.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
    juce::MemoryBlock mb; a.getStateInformation (mb);
    b.setStateInformation (mb.getData(), (int) mb.getSize());
    check (values (a) == values (b), "spara/ladda: alla parametrar");
    check (b.getSongBars() == 160 && b.getCurrentProgram() == 20 && b.getPresetName() == a.getPresetName()
           && b.apvts.state.getProperty ("userProg").toString() == "0,3,4" && (int) b.apvts.state.getProperty ("chordProg") == 3, "spara/ladda: preset, låtlängd och följd");

    // egen preset (i en tillfällig mapp), inklusive inläst ljud
    {
        const auto dir = juce::File::createTempFile ("presets"); dir.createDirectory();
        const auto wav = dir.getChildFile ("tone.wav");
        {
            juce::AudioBuffer<float> buf (1, 4800);
            for (int i = 0; i < 4800; ++i) buf.setSample (0, i, 0.5f * std::sin ((float) i * 0.05f));
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), 48000.0, 1, 16, {}, 0));
            w->writeFromAudioSampleBuffer (buf, 0, 4800);
        }
        juce::String err;
        a.getSamples().load (0, wav, err);
        {
            // Flera ljudbyten mellan två block: motorn får aldrig läsa ett ljud som redan är borta (kör med minneskontroll för att se det).
            Ls40Processor q; q.setRateAndBufferSizeDetails (48000.0, 512); q.prepareToPlay (48000.0, 512);
            using Slots = std::decay_t<decltype (q.getSamples())>;
            for (auto* p : q.getParameters())
                if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (p); w != nullptr && (w->paramID.endsWith ("src") || w->paramID.endsWith ("Src") || w->paramID == "fieldSmp" || w->paramID == "pulseLvl"))
                    p->setValueNotifyingHost (1.0f);
            float peak = 0; bool finite = true;
            for (int k = 0; k < 60; ++k)
            {
                for (int again = 0; again < 1 + k % 4; ++again)
                    for (int i = 0; i < Slots::numSlots; ++i) if ((k + again) % 7 == 3) q.getSamples().clear (i); else q.getSamples().load (i, wav, err);
                for (int n = 0; n < k % 5; ++n)
                {
                    juce::AudioBuffer<float> buf (juce::jmax (2, q.getTotalNumOutputChannels()), 512); buf.clear(); juce::MidiBuffer m;
                    if (n == 0) m.addEvent (juce::MidiMessage::noteOn (1, 48 + k % 12, (juce::uint8) 100), 0);
                    q.processBlock (buf, m);
                    for (int i = 0; i < 512; ++i) { const float v = buf.getSample (0, i); finite = finite && std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); }
                }
            }
            check (finite && peak > 0.001f && peak < 4.0f, "egna ljud: många snabba byten under spelning");
        }
        const auto file = dir.getChildFile (juce::String ("My sound") + Ls40Processor::presetExtension);
        check (a.saveUserPreset (file) && a.isUserPreset() && a.getPresetName() == "My sound", "egen preset: sparas");
        const auto before = values (a);
        Ls40Processor c;
        const auto vol = c.apvts.getParameter ("vol")->getValue(); const auto form = c.apvts.getParameter ("arrForm")->getValue();
        check (c.loadUserPreset (file) && c.getSamples().hasSample (0), "egen preset: laddas med ljudfil");
        int diff = 0;
        for (int i = 0; i < before.size(); ++i) diff += before[i] != values (c)[i];
        check (diff <= 2 && c.apvts.getParameter ("vol")->getValue() == vol && c.apvts.getParameter ("arrForm")->getValue() == form, "egen preset: samma ljud, volym och låtform lämnas");
        file.replaceWithText ("trasig fil");
        check (! c.loadUserPreset (file), "egen preset: trasig fil ger fel utan krasch");
        dir.deleteRecursively();
    }

    // låten som MIDI
    for (int form : { 0, 1, 4 })
    for (bool map : { false, true })
    {
        ls40::midi::Song s;
        s.degrees = { 0, 5, 2, 6 }; s.form = form; s.sectionMap = map; s.start = 16.0; s.end = 16.0 + 128 * 4.0;
        juce::MemoryOutputStream mo; ls40::midi::songFile (s).writeTo (mo);
        juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false);
        juce::MidiFile mf; const bool ok = mf.readFrom (mi);
        juce::StringArray names; int notes = 0; bool paired = true; double last = 0;
        for (int t = 0; t < mf.getNumTracks(); ++t)
            for (auto* ev : *mf.getTrack (t))
            {
                if (ev->message.isTrackNameEvent()) names.add (ev->message.getTextFromTextMetaEvent());
                if (ev->message.isNoteOn()) { ++notes; paired = paired && ev->noteOffObject != nullptr; last = juce::jmax (last, ev->message.getTimeStamp()); }
            }
        juce::String want ("Chords,Bass");
        if (form > 0 && map) want << ",Sections";
        check (ok && names.joinIntoString (",") == want && notes > 100 && paired && last < 128 * 4 * 960.0,
               juce::String::fromUTF8 ("låt som MIDI (form ") + juce::String (form) + juce::String::fromUTF8 ("): spåren ") + names.joinIntoString (", ") + ", " + juce::String (notes) + " noter");
    }
    std::cout << (failures ? "MISSLYCKADES" : "Alla plugintester OK") << std::endl;
    return failures ? 1 : 0;
}
} // namespace plugintest
