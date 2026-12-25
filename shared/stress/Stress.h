#pragma once
// Gemensamt hårdprov för alla maskiner: det som riktiga DAW:ar, trasiga filer och andra plugins kan hitta på.
// Kör: IJOLI_STRESS=1 <testprogrammet> --test   (IJOLI_STRESS=transport|blocks|midi|input|state|threads kör bara en del)
// Regeln är enkel: ljudet ska alltid vara ändligt och rimligt starkt, maskinen ska hämta sig och inget får krascha.
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include <limits>
#include <thread>

namespace ijoli::stress
{
inline bool wanted() { return juce::SystemStats::getEnvironmentVariable ("IJOLI_STRESS", {}).isNotEmpty(); }

struct Host : juce::AudioPlayHead
{
    PositionInfo info;
    juce::Optional<PositionInfo> getPosition() const override { return info; }
};

template <class Processor>
int run()
{
    using P = std::unique_ptr<Processor>;
    const auto only = juce::SystemStats::getEnvironmentVariable ("IJOLI_STRESS", {});
    int fails = 0;
    juce::String what;
    const auto bad = [&] (const juce::String& s) { ++fails; std::cout << "FEL  " << what << ": " << s << std::endl; };
    const auto part = [&] (const char* name) { const bool on = only == "1" || only == name; if (on) { what = name; std::cout << "-- " << name << std::endl; } return on; };

    const auto make = [] (double sr = 48000.0, int block = 512) { P p = std::make_unique<Processor>(); p->setRateAndBufferSizeDetails (sr, block); p->prepareToPlay (sr, block); return p; };
    juce::Random rnd (4711);
    // Ett block. Ger starkaste värdet, eller -1 om något inte är ett tal.
    const auto block = [&] (Processor& p, int n, juce::MidiBuffer midi = {}, const std::function<float (int, int)>& in = {})
    {
        juce::AudioBuffer<float> buf (juce::jmax (2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), n);
        for (int c = 0; c < buf.getNumChannels(); ++c) for (int i = 0; i < n; ++i) buf.setSample (c, i, p.acceptsMidi() ? 0.0f : in ? in (c, i) : rnd.nextFloat() * 0.4f - 0.2f);
        p.processBlock (buf, midi);
        float peak = 0;
        for (int c = 0; c < buf.getNumChannels(); ++c) for (int i = 0; i < n; ++i) { const float v = buf.getSample (c, i); if (! std::isfinite (v)) return -1.0f; peak = juce::jmax (peak, std::abs (v)); }
        return peak;
    };
    const auto judge = [&] (float peak, const juce::String& where, float limit = 4.0f) { if (peak < 0) bad (where + ": inte ett tal (NaN/Inf)"); else if (peak > limit) bad (where + ": för starkt, " + juce::String (peak, 2)); return peak >= 0 && peak <= limit; };
    const auto chord = [] { juce::MidiBuffer m; for (int n : { 36, 48, 52, 55, 60 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); return m; };
    // Låter den fortfarande som den ska efteråt?
    const auto alive = [&] (Processor& p, const juce::String& where)
    {
        p.setPlayHead (nullptr);
        float peak = 0;
        for (int i = 0; i < 2000 && (i < 200 || peak < 1.0e-4f); ++i) { if (i >= 200) juce::Thread::sleep (5);      // VO-84 läser in orden i en egen tråd
            const float k = block (p, 512, i % 40 == 0 ? chord() : juce::MidiBuffer()); if (k < 0) { bad (where + ": hämtar sig inte"); return; } peak = juce::jmax (peak, k); }
        if (peak < 1.0e-4f) bad (where + ": tyst efteråt");
    };
    const auto randomise = [&] (Processor& p) { for (auto* q : p.getParameters()) q->setValueNotifyingHost (rnd.nextInt (6) == 0 ? (float) rnd.nextInt (2) : rnd.nextFloat()); };
    const auto step = [&] (Processor& p) { return juce::jmax (1, p.getNumPrograms() / 12); };

    if (part ("transport"))
    {
        const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
        struct T { const char* name; double bpm, ppq; int num, den; double a, b; };
        for (const auto& t : { T { "tempo 0", 0, 0, 4, 4, 0, 0 }, T { "tempo negativt", -120, 4, 4, 4, 0, 0 }, T { "tempo NaN", nan, 0, 4, 4, 0, 0 }, T { "tempo jättehögt", 1.0e6, 0, 4, 4, 0, 0 }, T { "tempo pyttelitet", 0.001, 0, 4, 4, 0, 0 },
                               T { "tempo 5", 5, 0, 4, 4, 0, 0 }, T { "tempo 999", 999, 0, 4, 4, 0, 0 },
                               T { "inräkning före noll", 120, -8, 4, 4, 0, 0 }, T { "position NaN", 120, nan, 4, 4, 0, 0 }, T { "position oändlig", 120, inf, 4, 4, 0, 0 }, T { "långt in i låten", 120, 3.0e6, 4, 4, 0, 0 }, T { "jättelångt in", 120, 1.0e12, 4, 4, 0, 0 },
                               T { "taktart 0/0", 120, 0, 0, 0, 0, 0 }, T { "taktart negativ", 120, 0, -4, -4, 0, 0 }, T { "taktart 7/8", 133, 3, 7, 8, 0, 28 }, T { "taktart 1/64", 120, 0, 1, 64, 0, 1 }, T { "taktart 99/1", 120, 0, 99, 1, 0, 400 },
                               T { "loop baklänges", 120, 0, 4, 4, 16, 0 }, T { "loop pytteliten", 120, 0, 4, 4, 4, 4.0001 }, T { "loop negativ", 120, 0, 4, 4, -16, -8 }, T { "loop NaN", 120, 0, 4, 4, nan, nan } })
        {
            auto p = make(); Host h; p->setPlayHead (&h);
            bool ok = true;
            for (int prog = 0; prog < p->getNumPrograms() && ok; prog += step (*p))
            {
                p->setCurrentProgram (prog);
                h.info = {}; h.info.setIsPlaying (true); h.info.setBpm (t.bpm); h.info.setTimeSignature (juce::AudioPlayHead::TimeSignature { t.num, t.den });
                if (t.a != t.b) h.info.setLoopPoints (juce::AudioPlayHead::LoopPoints { t.a, t.b });
                double ppq = t.ppq;
                for (int i = 0; i < 40 && ok; ++i)
                {
                    h.info.setPpqPosition (ppq); h.info.setIsPlaying (i % 17 != 16);
                    if (i == 25) ppq = t.ppq + rnd.nextDouble() * 64.0;     // hopp i låten
                    ok = judge (block (*p, 512, i == 0 ? chord() : juce::MidiBuffer()), juce::String (t.name) + ", ljud " + juce::String (prog));
                    ppq += 512.0 / 48000.0 * t.bpm / 60.0;
                }
            }
            if (ok) alive (*p, t.name);
        }
        // DAW:en säger ingenting alls om tid.
        auto p = make(); Host h; p->setPlayHead (&h); h.info.setIsPlaying (true);
        bool ok = true; for (int i = 0; i < 40 && ok; ++i) ok = judge (block (*p, 512, i == 0 ? chord() : juce::MidiBuffer()), "bara play, ingen tid");
    }

    if (part ("blocks"))
        for (double sr : { 8000.0, 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 384000.0 })
        {
            auto p = make (sr, 64); bool ok = true;
            for (int prog = 0; prog < p->getNumPrograms() && ok; prog += step (*p))
            {
                p->setCurrentProgram (prog);
                for (int n : { 0, 1, 1, 2, 3, 7, 64, 65, 511, 1024, 4096, 8192, 1, 0, 333 })   // större än det som utlovades i prepareToPlay
                {
                    ok = ok && judge (block (*p, n, n == 64 ? chord() : juce::MidiBuffer()), juce::String (sr) + " Hz, ljud " + juce::String (prog) + ", block " + juce::String (n));
                    if (! ok) break;
                }
                if (prog % 3 == 1) { p->releaseResources(); p->prepareToPlay (sr, 256); }
            }
        }

    if (part ("midi"))
    {
        auto p = make();
        for (int round = 0; round < 400; ++round)
        {
            if (round % 25 == 0) { p->setCurrentProgram (rnd.nextInt (p->getNumPrograms())); if (round % 50 == 0) randomise (*p); }
            juce::MidiBuffer m; const int n = 1 + rnd.nextInt (1024);
            for (int k = rnd.nextInt (60); --k >= 0;)
            {
                const int at = rnd.nextInt (n + 200) - 50, ch = 1 + rnd.nextInt (16), a = rnd.nextInt (128), b = rnd.nextInt (128);   // även utanför blocket
                switch (rnd.nextInt (9))
                {
                    case 0: case 1: case 2: m.addEvent (juce::MidiMessage::noteOn (ch, a, (juce::uint8) b), at); break;
                    case 3: m.addEvent (juce::MidiMessage::noteOff (ch, a), at); break;
                    case 4: m.addEvent (juce::MidiMessage::controllerEvent (ch, a, b), at); break;
                    case 5: m.addEvent (juce::MidiMessage::pitchWheel (ch, rnd.nextInt (16384)), at); break;
                    case 6: m.addEvent (juce::MidiMessage::channelPressureChange (ch, a), at); break;
                    case 7: m.addEvent (juce::MidiMessage::programChange (ch, a), at); break;
                    default: { const juce::uint8 s[] { 1, 2, 3 }; m.addEvent (juce::MidiMessage::createSysExMessage (s, 3), at); }
                }
            }
            if (! judge (block (*p, n, m), "varv " + juce::String (round), 8.0f)) break;
        }
        p->reset(); p->setCurrentProgram (0); p->prepareToPlay (48000.0, 512); alive (*p, "efter galen midi");
    }

    if (part ("input") && make()->getTotalNumInputChannels() > 0)
    {
        const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
        for (int prog = 0; prog < make()->getNumPrograms(); prog += 1)
            for (const auto& [name, v] : { std::pair<const char*, float> { "NaN in", nan }, { "Inf in", inf }, { "1e30 in", 1.0e30f }, { "+40 dB in", 100.0f }, { "likspänning in", 1.0f }, { "pyttesmå tal in", 1.0e-39f } })
            {
                auto p = make(); p->setCurrentProgram (prog);
                for (int i = 0; i < 3; ++i) block (*p, 512);
                const float x = v;
                for (int i = 0; i < 4; ++i) if (const float k = block (*p, 512, {}, [x] (int, int s) { return s == 100 || x == 1.0f || x < 1.0e-30f ? x : 0.1f; }); k < 0) { bad (juce::String (name) + " kom ut igen, ljud " + juce::String (prog)); break; }
                float last = 0; bool ok = true;
                for (int i = 0; i < 1500 && ok; ++i) { last = block (*p, 512); ok = last >= 0; }    // 16 sekunder senare
                if (! ok) bad (juce::String (name) + ": trasig för alltid, ljud " + juce::String (prog)); else judge (last, juce::String (name) + " efteråt, ljud " + juce::String (prog));
            }
    }

    if (part ("state"))
    {
        auto good = make(); randomise (*good);
        juce::MemoryBlock saved; good->getStateInformation (saved);
        auto p = make();
        const auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
        const auto text = xml != nullptr ? xml->toString() : juce::String();
        if (text.isEmpty()) bad ("inget sparat läge");
        const auto feed = [&] (const juce::String& t) { if (const auto x = juce::parseXML (t)) { juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (*x, m); p->setStateInformation (m.getData(), (int) m.getSize()); } };
        for (int i = 0; i < 500; ++i)
        {
            if (i % 5 == 0)   // rena skräpbytes och avhuggna filer
            {
                juce::MemoryBlock m (saved); m.setSize ((size_t) rnd.nextInt ((int) saved.getSize() + 1));
                for (int k = 0; k < i % 20 && m.getSize() > 0; ++k) m[(size_t) rnd.nextInt ((int) m.getSize())] = (char) rnd.nextInt (256);
                p->setStateInformation (m.getData(), (int) m.getSize());
            }
            else              // giltig xml med tokiga värden
            {
                static const char* const odd[] { "", "nan", "inf", "-inf", "1e38", "-1e38", "99999999999", "-1", "text", "0", "0.5", "\xc3\xa5\xc3\xa4\xc3\xb6" };
                juce::String t; int from = 0;
                for (int at; (at = text.indexOf (from, "=\"")) >= 0;)
                {
                    const int end = text.indexOf (at + 2, "\""); if (end < 0) break;
                    const bool id = text.substring (0, at).endsWith (" id");
                    t << text.substring (from, at + 2) << (rnd.nextInt (id ? 200 : 12) == 0 ? juce::String::fromUTF8 (odd[rnd.nextInt (juce::numElementsInArray (odd))]) : text.substring (at + 2, end)) << "\"";
                    from = end + 1;
                }
                feed (t + text.substring (from));
            }
            bool ok = true;
            for (int k = 0; k < 3 && ok; ++k) ok = judge (block (*p, 512, k == 0 ? chord() : juce::MidiBuffer()), "trasigt läge " + juce::String (i), 8.0f);
            if (! ok) break;
            if (i % 50 == 49) { std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); ed->createComponentSnapshot (ed->getLocalBounds()); }
        }
        for (auto* q : p->getParameters()) if (! (q->getValue() >= 0.0f && q->getValue() <= 1.0f)) { bad ("parametern " + q->getName (40) + " hamnade utanför"); break; }
        p->setStateInformation (saved.getData(), (int) saved.getSize());
        for (int i = 0; i < p->getParameters().size(); ++i)
            if (const auto val = [i] (Processor& x) { auto* q = x.getParameters()[i]; return q->isBoolean() ? (q->getValue() >= 0.5f ? 1.0f : 0.0f) : q->getValue(); }; std::abs (val (*p) - val (*good)) > 1.0e-4f) { bad ("sparat läge kommer inte tillbaka: " + p->getParameters()[i]->getName (40)); break; }
        // Spara igen ska ge samma sak: annars ändras projektet av att öppnas.
        juce::MemoryBlock again; p->getStateInformation (again);
        auto q = make(); q->setStateInformation (again.getData(), (int) again.getSize());
        juce::MemoryBlock third; q->getStateInformation (third);
        if (again != third)
        {
            const auto text = [] (const juce::MemoryBlock& m) { const auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); return juce::StringArray::fromTokens (x != nullptr ? x->toString() : juce::String(), "<", {}); };
            const auto x = text (again), y = text (third); int k = 0; const auto same = [] (const juce::String& p, const juce::String& q)      // sista decimalen får skilja, inget annat
            {
                const auto head = [] (const juce::String& t) { return t.upToFirstOccurrenceOf (" value=\"", true, false); };
                const auto num = [] (const juce::String& t) { return t.fromFirstOccurrenceOf (" value=\"", false, false).getDoubleValue(); };
                return p == q || (p.contains (" value=\"") && head (p) == head (q) && std::abs (num (p) - num (q)) <= 1.0e-5 * juce::jmax (1.0, std::abs (num (p))));
            };
            while (k < juce::jmin (x.size(), y.size()) && same (x[k], y[k])) ++k;
            if (k < juce::jmax (x.size(), y.size())) bad ("projektet ändras av att öppnas och sparas: " + x[k].substring (0, 160) + " / " + y[k].substring (0, 160));
        }
    }

    if (part ("threads"))   // ljudet i en tråd, allt annat i en annan. Bäst med -fsanitize=thread.
    {
        auto p = make(); std::atomic<bool> stop { false }; std::atomic<float> worst { 0 };
        std::thread audio ([&]
        {
            Host h; juce::Random r (1); double ppq = 0;
            juce::AudioBuffer<float> buf (juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 256);
            p->setPlayHead (&h);
            for (int i = 0; ! stop; ++i)
            {
                h.info.setIsPlaying (i % 300 > 20); h.info.setBpm (128.0); h.info.setPpqPosition (ppq); h.info.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
                ppq += 256.0 / 48000.0 * 128.0 / 60.0;
                juce::MidiBuffer m; if (i % 30 == 0) for (int n : { 36, 48, 55, 60 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); if (i % 30 == 20) for (int n : { 36, 48, 55, 60 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                buf.clear(); if (! p->acceptsMidi()) for (int c = 0; c < 2; ++c) for (int s = 0; s < 256; ++s) buf.setSample (c, s, r.nextFloat() * 0.2f - 0.1f);
                { const juce::ScopedLock sl (p->getCallbackLock()); if (! p->isSuspended()) p->processBlock (buf, m); }
                for (int c = 0; c < buf.getNumChannels(); ++c) for (int s = 0; s < 256; ++s) { const float v = std::abs (buf.getSample (c, s)); if (! (v <= worst.load())) worst = std::isfinite (v) ? v : 1.0e9f; }
            }
            p->setPlayHead (nullptr);
        });
        const auto until = juce::Time::getMillisecondCounter() + 20000;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        juce::MemoryBlock saved; p->getStateInformation (saved);
        for (int i = 0; juce::Time::getMillisecondCounter() < until; ++i)
        {
            switch (rnd.nextInt (6))
            {
                case 0: p->setCurrentProgram (rnd.nextInt (p->getNumPrograms())); break;
                case 1: randomise (*p); break;
                case 2: p->getStateInformation (saved); break;
                case 3: p->setStateInformation (saved.getData(), (int) saved.getSize()); break;
                case 4: ed->createComponentSnapshot (ed->getLocalBounds()); break;
                default: if (i % 10 == 0) { ed.reset(); ed.reset (p->createEditor()); }
            }
            juce::Thread::sleep (3);
        }
        ed.reset(); stop = true; audio.join();
        judge (worst.load() > 1.0e8f ? -1.0f : worst.load(), "under spelning", 8.0f);
        { auto fresh = make(); juce::MemoryBlock start; fresh->getStateInformation (start); p->setStateInformation (start.getData(), (int) start.getSize()); }   // slumpen kan ha tystat allt
        alive (*p, "efter trådprovet");
    }
    std::cout << (fails == 0 ? "HÅRDPROV OK" : juce::String (fails) + " FEL I HÅRDPROVET") << std::endl;
    return fails == 0 ? 0 : 1;
}
} // namespace ijoli::stress
