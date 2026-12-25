#pragma once
#include "../brand/BrandTests.h"
// Gemensam kontroll av slutdatum och licens. Tomt svar = allt stämmer. Nycklarna här gäller bara i testerna.
#include "guide/GuidePanel.h"
#include <iostream>

namespace ijoli::license
{
template <class Processor>
juce::StringArray verifyBeta (const juce::String& product)
{
    // Nyckeln görs av en fast text (site/licence.test.mjs använder samma) och öppnar ingenting på riktigt. Datorn heter "studio" i testerna.
    static constexpr juce::uint8 testKey[32] { 0x9f,0x00,0x2e,0x86,0xb8,0x6c,0x4c,0xc9,0x95,0x5a,0x8d,0x9f,0x34,0xe9,0xac,0x0c,0x43,0x0a,0x9a,0xc3,0x54,0x14,0x1c,0x53,0x80,0x18,0x3b,0xa6,0x55,0xb8,0x0a,0xae };
    const juce::String all ("IJOLI-MnxhbGx8VGVzdCDDhXx0ZXN0QGV4YW1wbGUuY29tfHRlc3RhbGwwMDAwMDAwMDH5qB3Yi5_nOHbpyKnWEf-pc-MLKfVGpepO57QMOugDCq1uPYimlWKJ-9wU8WpVlEMDf6i6G78GusFN4hfdQrwE");
    const juce::String some ("IJOLI-MnxhZC02LGtsLTI3fFRlc3R8dGVzdEBleGFtcGxlLmNvbXx0ZXN0c29tZTAwMDAwMDAxehs_6sB8qbOFj5WTIwifYfHU_ECSDGZPPISHYpQqT0e5HWDhi13VGWvEcs9N1CjfivVkJYIdt-NEOp588g6SBA");   // ad-6, kl-27
    const juce::String foreign ("IJOLI-MnxhbGx8VGVzdHx0ZXN0QGV4YW1wbGUuY29tfHRlc3RhbGwwMDAwMDAwMDElmPyVGlXmMmsfhaadXNGI7Hkb6ARiHUQtciga57kEGX0TRo7ZUfPuMxFi6wmmNsLVO1lc_qWecbwNjpVfYiUM");   // annan nyckel
    const juce::String old ("IJOLI-MXxhbGx8VGVzdHwxid1IZ3fgzugqe45EtPZijcqpricFXUKgKuLaPlEkjN2a-lMmYu0yRzHWvrj4J-avSIGhUVz1mW47Bu3G_jA_DA");   // utan datorgräns, gäller inte längre
    const juce::String allHere ("IJOLIA-QXx0ZXN0YWxsMDAwMDAwMDAxfGRmMjBiNjk2NzdjNjYzYmQ0ZTU2M2E0ODExMWFhZTYzyomx-JUMCmyw5QUm2EIqKkxeqf_Yjj8Shu37T7rVKMGr8TY-K3rGMW19DsRZnZH_RAxgIIoe1uVbCsqcmThuCw");
    const juce::String someHere ("IJOLIA-QXx0ZXN0c29tZTAwMDAwMDAxfGFhYmEzYjY4NDY1Mzg0YmE0MGJhZDYzNmVhODk0M2Ezvd3AxF8u1oPpEG_FzleVwDfsLgmVxHKHtaOfwceG6Xt-KRsWa_RgaVaIUwyaVQexaypV0fhCpyqWvBxrpdy8Cg");
    const juce::String allLaptop ("IJOLIA-QXx0ZXN0YWxsMDAwMDAwMDAxfDA4NWM2MThlZGU1NzQ2NzU4OTYwMjkwMGU4NWU4MDJmoSLRQkjt7oD_g77EVLUqrevSzT6RgOjrctDB4pNuA9crDGvE-ay97SBZvl3M-y8ai9ASUv4cpG6RGVjr7Pq3Cg");
    juce::StringArray bad;
    const auto before = testing();
    testing().key = testKey;
    testing().file = juce::File::createTempFile (".licence");
    testing().device = "studio";
    testing().post = testing().check = [] (juce::String) { return juce::String(); };   // inget test får prata med den riktiga servern
    const auto day = [] (int month, int d, int h, int m) { testing().now = juce::Time (2027, month - 1, d, h, m).toMilliseconds(); };
    bad.addArray (brand::verify());
    const auto expect = [&bad] (bool ok, const char* what) { if (! ok) bad.add (what); };

    const auto make = [] { auto p = std::make_unique<Processor>(); p->setNonRealtime (true); p->setRateAndBufferSizeDetails (48000.0, 512); p->prepareToPlay (48000.0, 512); return p; };
    // Starkaste ljudet under två sekunder. För effekten: största skillnaden mot det som skickas in när dry = true.
    const auto play = [] (Processor& p, bool dry = false)
    {
        juce::AudioBuffer<float> buf (juce::jmax (2, p.getTotalNumOutputChannels()), 512);
        juce::Random rnd (1); float peak = 0;
        for (int b = 0; b < 190; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) for (int n : { 36, 48, 52, 55, 60 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
            buf.clear();
            std::vector<float> in;
            if (! p.acceptsMidi()) for (int i = 0; i < 512; ++i) { in.push_back (rnd.nextFloat() * 0.4f - 0.2f); buf.setSample (0, i, in.back()); buf.setSample (1, i, in.back()); }
            p.processBlock (buf, midi);
            for (int c = 0; c < buf.getNumChannels(); ++c)
                for (int i = 0; i < 512; ++i) peak = juce::jmax (peak, std::abs (buf.getSample (c, i) - (dry && ! in.empty() ? in[(size_t) i] : 0.0f)));
        }
        return peak;
    };
    std::function<guide::Panel* (juce::Component&)> find = [&find] (juce::Component& c) -> guide::Panel*
    {
        if (auto* g = dynamic_cast<guide::Panel*> (&c)) return g;
        for (auto* k : c.getChildren()) if (auto* g = find (*k)) return g;
        return nullptr;
    };

    {
        // SHA-512 för alla längder 0-259: annars nekas äkta licenser med vissa namnlängder.
        juce::MemoryBlock all512, in; juce::uint8 h[64];
        for (int n = 0; n < 260; ++n) { sha512 (static_cast<const juce::uint8*> (in.getData()), in.getSize(), h); all512.append (h, 64); const auto c = (juce::uint8) n; in.append (&c, 1); }
        sha512 (static_cast<const juce::uint8*> (all512.getData()), all512.getSize(), h);
        expect (juce::String::toHexString (h, 64, 0) == "07a4303a896861cbd92e9635e5df16d9efb8c7a290e085ef8507140ed236e10825ff228fcd7ef4e63e3bd0c8d30ffc16dec525003ca0a62ab7193e44ccb68b18", "SHA-512 räknar fel");
    }

    day (2, 28, 23, 58);
    auto running = make();
    expect (! running->licence.locked() && play (*running) > 0.001f, "sista dagen ska allt fungera");
    expect (running->licence.tagline ("X") == juce::String ("BETA UNTIL ") + lastDay, "slutdatumet syns inte på panelen");
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (running->createEditor());
        auto* g = find (*ed);
        expect (g != nullptr && ! g->isVisible(), "hjälpen ska vara stängd under betan");
    }

    day (3, 1, 0, 1);
    expect (! running->licence.locked() && play (*running) > 0.001f, "en laddad synt får aldrig tystna mitt i");
    auto late = make(), other = make();
    juce::MemoryBlock state;
    running->getStateInformation (state);
    late->setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < late->getParameters().size(); ++i)
        expect (std::abs (late->getParameters()[i]->getValue() - running->getParameters()[i]->getValue()) < 1.0e-4f, "projektets inställningar ska finnas kvar efter slutdatumet");
    expect (late->licence.locked() && play (*late, true) == 0.0f, "efter slutdatumet ska synten vara tyst och effekten neutral");
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (late->createEditor());
        auto* g = find (*ed);
        expect (g != nullptr && g->isVisible() && g->licenceVisible(), "licenssidan ska visas efter slutdatumet");
        if (g == nullptr) return bad;
        expect (! g->enterLicence ({}) && ! g->enterLicence ("IJOLI-") && ! g->enterLicence ("hello") && ! g->enterLicence (foreign), "falsk licens godkändes");
        for (int at : { 7, 20, 60, 100 })
            expect (! g->enterLicence (all.replaceSection (at, 1, all[at] == 'A' ? "B" : "A")), "ändrad licens godkändes");
        const bool covered = product == "ad-6" || product == "kl-27";
        if (! covered) expect (! g->enterLicence (some), "licens för andra maskiner godkändes");
        expect (! g->enterLicence (old), "gammal licens utan datorgräns godkändes");
        expect (! g->enterLicence (allHere), "svar utan licens godkändes");
        expect (late->licence.locked() && ! late->licence.isWaiting() && ! testing().file.existsAsFile(), "fel licens sparades");

        bool told = false; g->onUnlocked = [&told] { told = true; };
        const auto& mine = covered ? some : all; const auto& here = covered ? someHere : allHere;
        juce::String asked;
        const auto server = [&asked] (const juce::String& reply) { testing().post = [&asked, reply] (juce::String q) { asked = q; return reply; }; };
        const auto wait = [g] { for (int i = 0; i < 500 && ! g->pollLicence(); ++i) juce::Thread::sleep (10); };
        const auto shut = [&] { return late->licence.locked() && late->licence.isWaiting() && ! told && play (*late, true) == 0.0f; };

        g->enterLicence ("  " + mine.substring (0, 40) + "\r\n " + mine.substring (40) + "\n"); wait();
        expect (shut() && g->licenceMessage().contains ("No answer"), "utan svar från servern ska licensen vänta");
        server (R"({"ok":false,"message":"This licence is already used on 3 computers."})"); g->activateLicence(); wait();
        expect (shut() && g->licenceMessage().contains ("already used on 3"), "serverns nej visas inte");
        const auto q = juce::JSON::parse (asked);
        expect (q["licence"].toString() == mine && q["code"].toString().length() == 32 && q["system"].toString().isNotEmpty() && q.getDynamicObject()->getProperties().size() == 3, "fel fråga till servern");
        for (const auto& wrong : { allLaptop, here.replaceSection (20, 1, here[20] == 'A' ? "B" : "A"), covered ? allHere : someHere, juce::String ("[]"), mine })
        {
            server ("{\"ok\":true,\"activation\":\"" + wrong + "\"}"); g->activateLicence(); wait();
            expect (shut() && ! g->enterLicence (wrong == mine ? juce::String ("IJOLIA-") : wrong), "svar för en annan dator eller licens godkändes");
            if (late->licence.isAsking()) wait();
        }
        {
            // Pluginen tas bort medan servern dröjer: får inte hänga eller krascha.
            testing().post = [] (juce::String) { juce::Thread::sleep (200); return juce::String(); };
            auto gone = make();
            expect (gone->licence.isWaiting(), "nästa instans ska veta att licensen väntar");
            gone->licence.activate();
        }
        expect (late->licence.request() == mine + "." + q["code"].toString() + "." + q["system"].toString(), "fel begäran för datorer utan internet");
        if (covered) { server ("{\"ok\":true,\"activation\":\"" + here + "\"}"); g->activateLicence(); expect (late->licence.isAsking(), "frågan ska gå i bakgrunden"); wait(); }
        else         expect (g->enterLicence (here + "\n"), "svaret från sidan godkändes inte");   // utan internet
        expect (told && late->licence.isLicensed() && g->licenceMessage().isEmpty(), "riktig licens godkändes inte");
    }
    expect (! late->licence.locked() && play (*late) > 0.001f, "upplåst men tyst");
    expect (late->licence.tagline ("X") == "X", "betaraden finns kvar efter licens");
    expect (other->licence.locked(), "den andra instansen ska vara låst än så länge");
    other->licence.follow();
    expect (! other->licence.locked() && play (*other) > 0.001f, "en andra instans ska låsas upp av filen utan att panelen öppnas");
    {
        // Filen går inte att läsa just nu (antivirus på Windows): då får inget skriva över den. Efteråt är allt som förut.
        const auto kept = testing().file.loadFileAsString();
        const bool covered = product == "ad-6" || product == "kl-27";
        testing().post = [] (juce::String) { return juce::String(); };       // den förra svarsfunktionen pekar på variabler som inte finns längre
        testing().unreadable = true;
        auto p = make(); expect (p->licence.locked(), "oläsbar fil");
        p->licence.enter (covered ? some : all);
        for (int i = 0; i < 500 && p->licence.isAsking(); ++i) { juce::String m; p->licence.poll (m); juce::Thread::sleep (5); }
        testing().now += 40 * 24 * 3600 * (juce::int64) 1000; other->licence.keepChecked(); testing().now -= 40 * 24 * 3600 * (juce::int64) 1000;
        testing().unreadable = false;
        expect (testing().file.loadFileAsString() == kept && ! make()->licence.locked(), "en oläsbar licensfil skrevs över");

        // Inklistrat från ett mejl: osynliga tecken, hårda blanksteg, radbrytningar och text runt om.
        const auto& l = covered ? some : all;
        const juce::String nbsp (juce::CharPointer_UTF8 ("\xc2\xa0")), zero (juce::CharPointer_UTF8 ("\xe2\x80\x8b")), bom (juce::CharPointer_UTF8 ("\xef\xbb\xbf"));
        for (const auto& t : { bom + l, nbsp + l + zero, l.substring (0, 60) + zero + l.substring (60), "See instruments.ijoli.se and soundcloud.com/ijoli-instruments\r\nIJOLI-instruments license:\r\n\r\n" + l + "\r\n\r\nijoli-instruments", "This is your license:\r\n\r\n" + l + "\r\n\r\n1. Install the machines", l.substring (0, 70) + "\n" + l.substring (70) + "\nHello Hans", l + " Good luck!", "> " + l.substring (0, 50) + "\n> " + l.substring (50) })
            expect (read (t).valid() && read (t).text == l, "en licens inklistrad från ett mejl godkändes inte");
    }
    testing().post = [] (juce::String) { jassertfalse; return juce::String(); };
    auto fresh = make();
    expect (! fresh->licence.locked() && ! fresh->licence.isAsking() && fresh->licence.owner().startsWith ("Test") && fresh->licence.owner().contains ("test@example.com"), "licensen ska finnas kvar nästa gång, utan internet");
    {
        // Månadskontrollen: frågar först efter 30 dagar, bara ett uttryckligt nej låser, och då först vid nästa laddning.
        int asks = 0; juce::String reply;
        testing().check = [&] (juce::String) { ++asks; return reply; };
        const auto visit = [&] { auto p = make(); for (int i = 0; i < 300; ++i) { p->licence.keepChecked(); if (! p->licence.isChecking()) break; juce::Thread::sleep (5); } p->licence.keepChecked(); return p; };
        const auto start = testing().now;
        const auto after = [&] (double days) { testing().now = start + (juce::int64) (days * 24.0 * 3600.0 * 1000.0); };
        after (29); visit(); expect (asks == 0, "månadskontrollen frågar för tidigt");
        after (30.1); auto p = visit(); expect (asks == 1 && ! p->licence.locked() && ! make()->licence.locked(), "utan internet ska allt fungera");
        after (30.5); visit(); expect (asks == 1, "månadskontrollen tjatar");
        for (const auto* odd : { "<html>Log in to the hotel wifi</html>", R"({"ok":false,"message":"Licences are not open yet."})", R"({"active":"false"})", "[]" })
        { reply = odd; testing().now += 2 * 24 * 3600 * (juce::int64) 1000; visit(); expect (! make()->licence.locked(), "ett konstigt svar låste en betald licens"); }
        expect (asks == 5, "månadskontrollen ska försöka igen nästa dag");
        reply = R"({"ok":true,"active":true})"; after (60); visit(); after (89); visit(); expect (asks == 6 && ! make()->licence.locked(), "ett ja ska gälla i 30 dagar");
        const auto kept = testing().file.loadFileAsString();
        reply = R"({"ok":true,"active":false})"; after (91); p = visit();
        expect (asks == 7 && ! p->licence.locked() && play (*p) > 0.001f, "ett nej får aldrig tysta en synt som är igång");
        auto next = make(); expect (next->licence.locked() && next->licence.isWaiting(), "en borttagen dator ska vara låst nästa gång");
        visit(); expect (asks == 7, "en låst dator ska inte fråga");
        testing().file.replaceWithText (kept);
        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (fresh->createEditor());
            auto* g = find (*ed);
            for (int i = 0; g != nullptr && i < 300 && asks == 7; ++i) { g->poll(); juce::Thread::sleep (5); }
            expect (asks == 8 && ! fresh->licence.locked(), "panelen sköter inte månadskontrollen");
        }
        fresh.reset();
        testing().file.replaceWithText (kept); testing().now = start;
    }
    testing().device = "laptop";
    auto copied = make();
    expect (copied->licence.locked() && copied->licence.isWaiting(), "en kopierad licensfil får inte låsa upp en annan dator");
    testing().device = "studio";

    // Hela vägen mot den riktiga serverkoden (site/licence.test.mjs beskriver hur den startas).
    if (const auto address = juce::SystemStats::getEnvironmentVariable ("IJOLI_LICENCE_SERVER", {}); address.isNotEmpty())
    {
        testing().post = testing().check = nullptr; testing().server = address;
        juce::StringArray lines; lines.addLines (juce::SystemStats::getEnvironmentVariable ("IJOLI_LICENCE_TEXT", {}));
        for (int n = 1; n <= 4; ++n)
        {
            testing().device = "e2e " + juce::String (n);
            testing().file.deleteFile();
            auto p = make();
            juce::String message = p->licence.enter (lines[0]);
            for (int i = 0; i < 1500 && ! p->licence.poll (message); ++i) juce::Thread::sleep (10);
            expect (p->licence.isLicensed() == (n < 4), "riktig server: fel svar för en av datorerna");
            if (n == 4) expect (message.contains ("already used on 3 computers"), "riktig server: fel text");
            else
            {
                testing().now += 31 * 24 * 3600 * (juce::int64) 1000;
                p->licence.keepChecked();
                expect (p->licence.isChecking(), "riktig server: månadskontrollen startade inte");
                for (int i = 0; i < 1500 && p->licence.isChecking(); ++i) { juce::Thread::sleep (10); p->licence.keepChecked(); }
                const auto lastLine = testing().file.loadFileAsString().trimEnd().fromLastOccurrenceOf (" ", false, false).getLargeIntValue();
                expect (lastLine - testing().now / 1000 > 29 * 24 * 3600 && ! make()->licence.locked(), "riktig server: månadskontrollen fick inget ja");
            }
        }
        testing().server = "http://127.0.0.1:9";   // ingen som svarar
        auto p = make(); juce::String message; p->licence.activate();
        for (int i = 0; i < 1500 && ! p->licence.poll (message); ++i) juce::Thread::sleep (10);
        expect (message.contains ("No answer") && p->licence.locked(), "riktig server: tystnad ska ge tydlig text");
        std::cout << "licens mot riktig server: provad" << std::endl;
    }
    testing().file.deleteFile();
    testing() = before;
    bad.removeDuplicates (false);
    return bad;
}
} // namespace ijoli::license
