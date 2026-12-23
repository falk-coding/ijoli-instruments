#pragma once
// Gemensam kontroll av slutdatum och licens. Tomt svar = allt stämmer. Nycklarna här gäller bara i testerna.
#include "guide/GuidePanel.h"

namespace falk::license
{
template <class Processor>
juce::StringArray verifyBeta (const juce::String& product)
{
    static constexpr juce::uint8 testKey[32] { 0xda,0xa5,0xb8,0x0c,0xab,0x15,0x29,0x02,0x1e,0xa6,0x2e,0x4b,0x82,0xb9,0xa4,0x8a,0x17,0xb1,0xf9,0x82,0xa4,0x9f,0xbb,0xbc,0xf3,0x69,0xca,0x9c,0xa8,0xee,0x27,0xa3, };
    const juce::String all ("FALK-MXxhbGx8VGVzdCDDhXNhfFQxxpqe6_YeUrGMZ0ksSAzDcSBLwrFBEU3sLQtLjtnGQJP9lr-uC6_M752gjfUQIjjbbzaEpTMmVssbyuPWVbz1DQ");
    const juce::String some ("FALK-MXxhZC02LGtsLTI3fFRlc3R8VDKyHDy7wGAoywoNCWcHlDA8V2_sMmFeituKDL-sS1sxQkCvR8sJtcX18LZw2RWYopmNgKLlmw_pA8mYasUB1gYP");   // ad-6, kl-27
    const juce::String foreign ("FALK-MXxhbGx8VGVzdHxUM8SRkmvO7cym8fbYMeACyYIkMpwNXqaW_ciJUbiY-tqAEmn0CkDsPet8r0qG1vFsDJqh7H4CFQOI69peYllbQAk");   // annan nyckel
    juce::StringArray bad;
    const auto before = testing();
    testing().key = testKey;
    testing().file = juce::File::createTempFile (".licence");
    const auto day = [] (int month, int d, int h, int m) { testing().now = juce::Time (2027, month - 1, d, h, m).toMilliseconds(); };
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
        expect (! g->enterLicence ({}) && ! g->enterLicence ("FALK-") && ! g->enterLicence ("hello") && ! g->enterLicence (foreign), "falsk licens godkändes");
        for (int at : { 7, 20, 60, 100 })
            expect (! g->enterLicence (all.replaceSection (at, 1, all[at] == 'A' ? "B" : "A")), "ändrad licens godkändes");
        const bool covered = product == "ad-6" || product == "kl-27";
        if (! covered) expect (! g->enterLicence (some), "licens för andra maskiner godkändes");
        expect (late->licence.locked() && ! testing().file.existsAsFile(), "fel licens sparades");
        bool told = false; g->onUnlocked = [&told] { told = true; };
        expect (g->enterLicence ("  " + (covered ? some : all.substring (0, 40) + "\r\n " + all.substring (40)) + "\n") && told, "riktig licens godkändes inte");
    }
    expect (! late->licence.locked() && play (*late) > 0.001f, "upplåst men tyst");
    expect (late->licence.tagline ("X") == "X", "betaraden finns kvar efter licens");
    expect (other->licence.locked() && other->licence.refresh() && ! other->licence.locked(), "en andra instans ska låsas upp av filen");
    auto fresh = make();
    expect (! fresh->licence.locked() && fresh->licence.owner().startsWith ("Test"), "licensen ska finnas kvar nästa gång");
    testing().file.deleteFile();
    testing() = before;
    bad.removeDuplicates (false);
    return bad;
}
} // namespace falk::license
