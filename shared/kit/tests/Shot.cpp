// Tester och skärmdumpar, lika för alla nya maskiner.
// Kör: <Shot> --test [--quick] | --levels | --wav <mapp> | <fil.png> [--2x] [--help[=fråga]] [--preset N] [noter ...]
#include "stress/Stress.h"
#include "license/Tests.h"
#include "kit/Panel.h"
#include "kit/Dsp.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>
#include <iostream>
using namespace ijoli::lab;

namespace
{
int failures = 0;
void check (bool ok, const juce::String& what) { std::cout << (ok ? "  OK   " : "  FEL  ") << what << std::endl; if (! ok) ++failures; }
void check (bool ok, const char* what) { check (ok, juce::String::fromUTF8 (what)); }
juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

struct Head : juce::AudioPlayHead
{
    bool playing = true; double ppq = 0, bpm = 130;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (ppq); p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};
juce::StringArray values (Machine& p) { juce::StringArray s; for (auto* prm : p.getParameters()) s.add (prm->getCurrentValueAsText()); return s; }
void put (Machine& m, const char* id, float v) { if (auto* p = m.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
std::vector<int> notes() { return juce::String (product().name) == "VO-84" ? std::vector<int> { 36, 41 } : std::vector<int> { 45, 57, 60, 64 }; }

// Kör maskinen: toner i början, släpps efter hold sekunder. Effekten får trummor + ackord in.
juce::AudioBuffer<float> render (Machine& m, double sr, double seconds, double hold, int block = 512, Head* head = nullptr, bool freshPrepare = true)
{
    m.setNonRealtime (true);
    m.setPlayHead (head);
    if (freshPrepare) { m.setRateAndBufferSizeDetails (sr, block); m.prepareToPlay (sr, block); }
    const int total = (int) (seconds * sr), off = (int) (hold * sr);
    juce::AudioBuffer<float> out (2, total), b (2, block);
    ijoli::dsp2::Rng rng (3);
    for (int i = 0; i < total; i += block)
    {
        const int n = juce::jmin (block, total - i);
        juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), 2, n);
        part.clear();
        juce::MidiBuffer midi;
        if (product().isSynth)
        {
            if (i == 0) for (int k : notes()) midi.addEvent (juce::MidiMessage::noteOn (1, k, 0.8f), 0);
            if (off >= i && off < i + n) for (int k : notes()) midi.addEvent (juce::MidiMessage::noteOff (1, k), off - i);
        }
        else
            for (int s = 0; s < n && i + s < off; ++s)
            {
                const double t = (i + s) / sr, beat = std::fmod (t, 60.0 / 130.0);
                const float kick = (float) (std::sin (300.0 * (1.0 - std::exp (-beat * 30.0)) / 30.0 * 6.0 + beat * 330.0) * std::exp (-beat * 9.0)) * 0.55f;
                const float chord = (float) (std::sin (t * 1382.0) + std::sin (t * 1644.0) + std::sin (t * 2071.0)) * 0.07f, hat = rng.bi() * 0.12f * (float) std::exp (-std::fmod (t, 30.0 / 130.0) * 50.0);
                part.setSample (0, s, kick + chord + hat); part.setSample (1, s, kick + chord * 0.8f - hat);
            }
        m.processBlock (part, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, i, part, c, 0, n);
        if (head != nullptr) head->ppq += n * head->bpm / 60.0 / sr;
    }
    m.setPlayHead (nullptr);
    return out;
}
struct Stat { float peak = 0, rms = 0, jump = 0, dc = 0; bool finite = true; };
Stat stat (const juce::AudioBuffer<float>& b, int from, int to)
{
    Stat s; double sum = 0, mean = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = from; i < to; ++i)
        {
            const float x = b.getSample (c, i);
            if (! std::isfinite (x)) { s.finite = false; continue; }
            s.peak = juce::jmax (s.peak, std::abs (x)); sum += x * x; mean += x;
        }
    s.rms = (float) std::sqrt (sum / juce::jmax (1, 2 * (to - from))); s.dc = (float) (mean / juce::jmax (1, 2 * (to - from)));
    return s;
}
bool same (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, float tol = 0)
{
    for (int c = 0; c < 2; ++c) for (int i = 0; i < juce::jmin (a.getNumSamples(), b.getNumSamples()); ++i) if (std::abs (a.getSample (c, i) - b.getSample (c, i)) > tol) return false;
    return true;
}
float worstDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) { float w = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < juce::jmin (a.getNumSamples(), b.getNumSamples()); ++i) w = juce::jmax (w, std::abs (a.getSample (c, i) - b.getSample (c, i))); return w; }

struct RepaintLog : juce::CachedComponentImage
{
    RepaintLog (juce::RectangleList<int>& a, juce::Component& c) : area (a), comp (c) {}
    void paint (juce::Graphics&) override {}
    bool invalidateAll() override { area.add (comp.getLocalBounds()); return false; }
    bool invalidate (const juce::Rectangle<int>& r) override { area.add (r); return false; }
    void releaseResources() override {}
    juce::RectangleList<int>& area; juce::Component& comp;
};

void look()
{
    Machine p;
    p.setCurrentProgram (1);
    p.setNonRealtime (true);
    Head head; p.setPlayHead (&head);
    p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
    juce::RectangleList<int> dirty;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto& e = dynamic_cast<Editor&> (*ed);
    ed->setVisible (true);
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    buf.clear(); p.processBlock (buf, midi);
    e.refreshNow();
    auto shot = [&] { return ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); };
    ed->setCachedComponentImage (new RepaintLog (dirty, *ed));
    auto screen = shot();
    const int builds = e.getBackgroundBuilds();
    dirty.clear();
    for (int k : notes()) midi.addEvent (juce::MidiMessage::noteOn (1, k, 0.8f), 0);
    double area = 0, ms = 0; const int frames = 60;
    for (int f = 0; f < frames; ++f)
    {
        for (int b = 0; b < 3; ++b)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) buf.setSample (c, i, product().isSynth ? 0.0f : 0.6f * std::sin ((float) i * 0.05f) * (float) (f % 7) / 6.0f);
            p.processBlock (buf, midi); midi.clear(); head.ppq += 512 * head.bpm / 60.0 / 48000.0;
        }
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        e.refreshNow();
        for (const auto& r : dirty) area += r.getWidth() * r.getHeight();
        if (! dirty.isEmpty()) { juce::Graphics g (screen); g.reduceClipRegion (dirty); ed->paintEntireComponent (g, false); }
        ms += juce::Time::getMillisecondCounterHiRes() - t0;
        dirty.clear();
    }
    check (e.getBackgroundBuilds() == builds, "utseendet: bakgrunden ritas inte om under spelning");
    const double share = area / frames / (ed->getWidth() * ed->getHeight());
    check (share < 0.12, u ("utseendet: ") + juce::String (share * 100.0, 1) + u (" % av ytan och ") + juce::String (ms / frames, 2) + " ms per bildruta");
    const auto full = shot();
    int differs = 0;
    for (int y = 0; y < full.getHeight(); ++y)
        for (int x = 0; x < full.getWidth(); ++x)
        {
            const auto a = full.getPixelAt (x, y), b = screen.getPixelAt (x, y);
            if (std::abs (a.getRed() - b.getRed()) > 3 || std::abs (a.getGreen() - b.getGreen()) > 3) ++differs;
        }
    check (differs == 0, u ("utseendet: delvis ommålning = full (") + juce::String (differs) + " avvikande bildpunkter)");
    const int before = e.getBackgroundBuilds();
    for (int i = 1; i <= 5; ++i) { ed->setSize (1000 + i * 50, juce::roundToInt ((1000 + i * 50) * product().height / product().width)); shot(); }
    juce::Thread::sleep (170); e.refreshNow(); shot();
    check (e.getBackgroundBuilds() == before + 1, "utseendet: bakgrunden byggs en gång efter storleksändring");
    ed->setCachedComponentImage (nullptr);
    p.setPlayHead (nullptr);
}

int run (bool quick)
{
    const auto& pr = product();
    Machine a, b;
    // beskrivningen hänger ihop: alla id finns, alla rattar syns på panelen
    {
        juce::StringArray bad, shown, names, seen;
        for (const auto& p : pr.presets) for (const auto& [id, v] : p.values)
        {
            const int i = pr.indexOf (id);
            if (i < 0) { bad.add (u ("okänt id i preset: ") + id); continue; }
            const auto& q = pr.params[(size_t) i];
            if (v < q.min || v > q.max) bad.add (juce::String (p.name) + ": " + id + u (" utanför området"));
        }
        for (const auto& m : pr.modules) for (const auto& r : m.rows) for (const auto& i : r) if (i.kind != Kind::custom && i.kind != Kind::strip) { if (pr.indexOf (i.id) < 0) bad.add (juce::String ("panelen: ") + i.id); shown.add (i.id); }
        for (const auto& p : pr.params) if (! shown.contains (p.id)) bad.add (juce::String (p.id) + " saknas på panelen");
        for (int i = 0; i < a.getNumPrograms(); ++i) { names.addIfNotAlreadyThere (a.getProgramName (i)); a.setCurrentProgram (i); seen.addIfNotAlreadyThere (values (a).joinIntoString ("|")); }
        if (names.size() != a.getNumPrograms() || seen.size() != names.size()) bad.add ("presets: dubbletter");
        check (bad.isEmpty(), bad.isEmpty() ? u ("beskrivningen: ") + juce::String (pr.params.size()) + " parametrar, " + juce::String (names.size()) + " presets" : bad.joinIntoString ("; "));
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (b.createEditor());
        const auto bad = ijoli::guide::verify (dynamic_cast<Editor&> (*ed).getPanel().getGuide(), b);
        check (bad.isEmpty(), u ("hjälpsidan: ") + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }
    {
        const auto bad = ijoli::license::verifyBeta<Machine> (juce::String (product().name).toLowerCase());
        check (bad.isEmpty(), "beta och licens: " + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }
    look();

    // värden som skrivs in i DAW:en
    {
        juce::StringArray bad;
        for (const auto& p : pr.params)
        {
            if (! p.choices.empty()) continue;
            auto* q = a.apvts.getParameter (p.id);
            for (float x : { 0.0f, 0.3f, 0.7f, 1.0f })
            {
                const auto s = q->getText (x, 64);
                if (q->getText (q->getValueForText (s), 64) != s) bad.add (juce::String (p.id) + " " + s);
            }
        }
        check (bad.isEmpty(), u ("inskrivna värden: ") + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
    }

    // ljudet: alla presets
    for (double sr : quick ? std::vector<double> { 48000.0 } : std::vector<double> { 44100.0, 96000.0 })
    {
        juce::StringArray bad; double worst = 0; juce::String worstName;
        for (int i = 0; i < a.getNumPrograms(); ++i)
        {
            a.setCurrentProgram (i);
            Head h;
            const double secs = sr > 50000 ? 3.0 : 6.0;
            if (pr.isSynth) render (a, sr, 0.05, 0.01);            // förbered (rösten räknas fram) utanför tidmätningen
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const auto o = render (a, sr, secs, secs * 0.6, 512, &h);
            const double cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / (secs * 1000.0);
            if (cpu > worst) { worst = cpu; worstName = a.getProgramName (i); }
            const auto s = stat (o, 0, (int) (secs * 0.6 * sr));
            if (! s.finite) bad.add (a.getProgramName (i) + ": NaN");
            if (s.peak > (pr.isSynth ? 0.9f : 3.5f)) bad.add (a.getProgramName (i) + ": topp " + juce::String (s.peak, 2));
            if (s.rms < 0.012f) bad.add (a.getProgramName (i) + ": tyst " + juce::String (s.rms, 4));
            if (std::abs (s.dc) > 0.01f) bad.add (a.getProgramName (i) + ": likspänning " + juce::String (s.dc, 4));
        }
        check (bad.isEmpty(), juce::String (sr / 1000.0, 1) + " kHz, alla presets: " + (bad.isEmpty() ? juce::String ("OK") : bad.joinIntoString ("; ")));
        check (worst < (sr > 50000 ? 0.5 : 0.25), u ("högsta CPU: ") + juce::String (worst * 100.0, 1) + u (" % av en kärna (") + worstName + ")");
    }

    // stress: slumpade värden hela tiden, olika blockstorlekar
    {
        a.setNonRealtime (false); a.setRateAndBufferSizeDetails (48000.0, 1024); a.prepareToPlay (48000.0, 1024);
        juce::Random r (5); bool fine = true; float peak = 0; Head h; a.setPlayHead (&h);
        for (int k = 0; k < (quick ? 600 : 2500); ++k)
        {
            for (int j = 0; j < 4; ++j) a.getParameters()[r.nextInt (a.getParameters().size())]->setValueNotifyingHost (r.nextInt (5) == 0 ? (float) r.nextInt (2) : r.nextFloat());
            const int n = 1 + r.nextInt (1024);
            juce::AudioBuffer<float> x (2, n); juce::MidiBuffer m;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) x.setSample (c, i, pr.isSynth ? 0.0f : r.nextFloat() * 1.6f - 0.8f);
            if (r.nextInt (3) == 0) m.addEvent (juce::MidiMessage::noteOn (1, r.nextInt (128), r.nextFloat() * 0.9f + 0.1f), r.nextInt (n));
            if (r.nextInt (3) == 0) m.addEvent (juce::MidiMessage::noteOff (1, r.nextInt (128)), r.nextInt (n));
            if (r.nextInt (60) == 0) h.ppq = r.nextFloat() * 300.0 - 20.0;
            if (r.nextInt (40) == 0) h.playing = ! h.playing;
            a.processBlock (x, m); h.ppq += n * h.bpm / 60.0 / 48000.0;
            const auto s = stat (x, 0, n); fine = fine && s.finite; peak = juce::jmax (peak, s.peak);
        }
        a.setPlayHead (nullptr);
        check (fine && (pr.isSynth ? peak < 1.0f : peak < 4.01f), u ("stresstest: inga NaN, topp ") + juce::String (peak, 2));
    }

    // samma sak två gånger = samma ljud, och blockstorleken spelar ingen roll för var slagen hamnar
    a.setCurrentProgram (1);
    {
        Head h1, h2, h3;
        const auto x = render (a, 48000.0, 4.0, 3.5, 512, &h1), y = render (a, 48000.0, 4.0, 3.5, 512, &h2), z = render (a, 48000.0, 4.0, 3.5, 160, &h3);
        const auto sx = stat (x, 0, x.getNumSamples()), sz = stat (z, 0, z.getNumSamples());
        check (worstDiff (x, y) < 0.02f, u ("upprepning: samma ljud (största skillnad ") + juce::String (worstDiff (x, y), 5) + ")");
        check (std::abs (sx.rms - sz.rms) < sx.rms * 0.08f, "blockstorlek: samma nivå");
    }

    if (! pr.isSynth)
    {
        // allt av = exakt samma ljud ut
        a.setCurrentProgram (0); put (a, "input", 0); a.setNonRealtime (false); a.setRateAndBufferSizeDetails (48000.0, 512); a.prepareToPlay (48000.0, 512);
        juce::Random r (1); bool equal = true; juce::MidiBuffer m;
        for (int k = 0; k < 50; ++k)
        {
            juce::AudioBuffer<float> x (2, 512), y;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) x.setSample (c, i, r.nextFloat() * 4.0f - 2.0f);
            y.makeCopyOf (x); a.processBlock (x, m); equal = equal && same (x, y);
        }
        check (equal, "allt av: bit-identiskt ut");
        // av/på utan knäpp
        const char* flags[] { "driveOn", "filterOn", "modOn", "echoOn", "revOn", "compOn" };
        for (auto* f : flags)
        {
            a.setCurrentProgram (0); a.prepareToPlay (48000.0, 64); float last = 0, jump = 0; int at = 0;
            for (int k = 0; k < 200; ++k)
            {
                if (k == 60) put (a, f, 1);
                if (k == 130) put (a, f, 0);
                juce::AudioBuffer<float> x (2, 64);
                for (int i = 0; i < 64; ++i, ++at) for (int c = 0; c < 2; ++c) x.setSample (c, i, 0.4f * std::sin ((float) at * 0.02f));
                a.processBlock (x, m);
                for (int i = 0; i < 64; ++i) { jump = juce::jmax (jump, std::abs (x.getSample (0, i) - last)); last = x.getSample (0, i); }
            }
            check (jump < 0.06f, u ("av/på utan knäpp: ") + f + " " + juce::String (jump, 3));
        }
        // rattar som hoppar (automation) knäpper inte
        const std::pair<const char*, const char*> knobs[] { { "driveOn", "driveMix" }, { "driveOn", "drive" }, { "modOn", "modMix" }, { "echoOn", "echoMix" }, { "revOn", "revMix" } };
        for (const auto& [f, knob] : knobs)
        {
            a.setCurrentProgram (0); a.prepareToPlay (48000.0, 64); put (a, f, 1); put (a, knob, 0); float last = 0, jump = 0; int at = 0;
            for (int k = 0; k < 800; ++k)
            {
                if (k == 700) put (a, knob, 1);
                juce::AudioBuffer<float> x (2, 64);
                for (int i = 0; i < 64; ++i, ++at) for (int c = 0; c < 2; ++c) x.setSample (c, i, 0.4f * std::sin ((float) at * 0.02f));
                a.processBlock (x, m);
                for (int i = 0; i < 64; ++i) { if (k >= 690) jump = juce::jmax (jump, std::abs (x.getSample (0, i) - last)); last = x.getSample (0, i); }
            }
            check (jump < 0.06f, u ("ratt som hoppar: ") + knob + " " + juce::String (jump, 3));
        }
        // ett trasigt sampel (NaN) från en annan plugin får inte fastna
        for (auto* f : flags)
        {
            a.setCurrentProgram (0); put (a, f, 1); a.prepareToPlay (48000.0, 512); float after = 0; bool finite = true;
            for (int k = 0; k < 400; ++k)
            {
                juce::AudioBuffer<float> x (2, 512); x.clear();
                if (k == 4) x.setSample (0, 100, std::numeric_limits<float>::quiet_NaN());
                a.processBlock (x, m);
                const auto s = stat (x, 0, 512); finite = finite && s.finite; if (k > 300) after = juce::jmax (after, s.peak);
            }
            check (finite && after < 1.0e-3f, u ("NaN in fastnar inte: ") + f + " " + juce::String (after, 5));
        }
        // chorus med full feedback klingar ut
        {
            a.setCurrentProgram (0); put (a, "modOn", 1); put (a, "modType", 0); put (a, "modFb", 1);
            const auto o = render (a, 48000.0, 20.0, 1.0);
            check (stat (o, 48000 * 19, 48000 * 20).peak < 0.01f, u ("chorus med full feedback klingar ut: ") + juce::String (stat (o, 48000 * 19, 48000 * 20).peak, 5));
        }
        // förbikopplad: ljudet går igenom och gamla ekon hoppar inte fram efteråt
        {
            a.setCurrentProgram (0); put (a, "echoOn", 1); put (a, "echoFb", 0.9f); render (a, 48000.0, 2.0, 2.0);
            juce::AudioBuffer<float> x (2, 512); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) x.setSample (c, i, 0.25f);
            a.processBlockBypassed (x, m); const bool through = x.getSample (0, 511) == 0.25f && x.getSample (1, 511) == 0.25f;
            float late = 0; for (int k = 0; k < 200; ++k) { x.clear(); a.processBlock (x, m); late = juce::jmax (late, stat (x, 0, 512).peak); }
            check (through && late < 1.0e-3f, u ("förbikopplad: ") + juce::String (late, 5));
        }
        // frys: svansen står kvar
        a.setCurrentProgram (0); put (a, "revOn", 1); put (a, "revMix", 1); put (a, "revFreeze", 0);
        render (a, 48000.0, 2.0, 2.0); put (a, "revFreeze", 1);
        const auto fz = render (a, 48000.0, 12.0, 0.0, 512, nullptr, false);
        const float e1 = stat (fz, 48000, 96000).rms, e2 = stat (fz, 480000, 576000).rms;
        check (e1 > 0.005f && std::abs (20.0f * std::log10 (e2 / e1)) < 1.0f, u ("frys: ") + juce::String (20.0f * std::log10 (e2 / e1), 2) + " dB efter 9 s");
        put (a, "revFreeze", 0);
    }
    else
    {
        // klingar ut
        a.setCurrentProgram (0); put (a, "director", 0); put (a, "latch", 0); put (a, "reverb", 0); put (a, "echo", 0);
        const auto o = render (a, 48000.0, 14.0, 1.0);
        check (stat (o, 48000 * 13, 48000 * 14).peak < 1.0e-4f, u ("klingar ut efter släppt tangent: ") + juce::String (stat (o, 48000 * 13, 48000 * 14).peak, 6));

        if (pr.indexOf ("play") >= 0)
        {
            // ackord mitt på ett slag: första slaget hörs, hur DAW:en än avrundar tonens plats
            auto setup = [&] { a.setCurrentProgram (0); for (const char* id : { "echo", "reverb", "bow", "swing" }) put (a, id, 0); put (a, "chance", 1); put (a, "decay", 0.1f); };
            auto firstSound = [&] (double bpm, bool playing, double beat, int shift, double idle)
            {
                Head h; h.playing = playing; h.bpm = bpm; a.setPlayHead (&h); a.prepareToPlay (48000.0, 256);
                const double per = bpm / 60.0 / 48000.0; const int on = (int) (playing ? std::floor (beat / per) + shift : idle * 48000.0), end = on + 24000;
                int heard = -1;
                for (int i = 0; i < end; i += 256)
                {
                    juce::AudioBuffer<float> x (2, 256); juce::MidiBuffer mm; h.ppq = i * per;
                    if (on >= i && on < i + 256) for (int k : notes()) mm.addEvent (juce::MidiMessage::noteOn (1, k, 0.8f), on - i);
                    a.processBlock (x, mm);
                    for (int s = 0; s < 256 && heard < 0; ++s) if (i + s >= on && std::abs (x.getSample (0, s)) > 1.0e-3f) heard = i + s - on;
                }
                a.setPlayHead (nullptr);
                return heard;
            };
            setup();
            int late = 0, lateFree = 0;
            for (int bpm = 100; bpm <= 150; bpm += 3) for (int shift : { 0, 1 }) { const int d = firstSound (bpm, true, 4.0, shift, 0); late += d < 0 || d > 960; }
            for (double idle : { 0.0, 0.3, 1.0, 1.37, 2.2 }) { const int d = firstSound (120, false, 0, 0, idle); lateFree += d < 0 || d > 960; }
            check (late == 0, u ("ackord på slaget: ") + juce::String (late) + u (" av 34 utan första slag"));
            check (lateFree == 0, u ("stillastående DAW: ") + juce::String (lateFree) + u (" av 5 utan första slag"));
            put (a, "play", 0);
            Machine z; z.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> x (2, 256); juce::MidiBuffer mm; mm.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0); z.processBlock (x, mm);
            Transport t; int top = 0; const auto f = z.getEngine().exportMidi (z.snapshot().data(), 0, 16, t);
            for (int k = 0; k < f.getNumTracks(); ++k) for (auto* e : *f.getTrack (k)) if (e->message.isNoteOn()) top = juce::jmax (top, (int) e->message.getVelocity());
            check (top > 110, "MIDI-filen har anslaget som spelades: " + juce::String (top));
        }
        if (juce::String (pr.name) == "VO-84")
        {
            // belopp som fick talsyntesen att krascha
            juce::ValueTree lines ("Extra");
            for (auto* s : { "It cost $1,234,567 million.", "$1,000,000 million", "$4,000,000 trillion", "$5 million, $1,000,000 and 1,000 billion", "$,,, million", "US$9,999,999,999 billion", "$1,234.56 million", "-$1,111,111 zillion" })
            { juce::ValueTree l ("Line"); l.setProperty ("text", s, nullptr); l.setProperty ("cast", 1, nullptr); lines.appendChild (l, nullptr); }
            Machine z; z.getEngine().loadExtra (lines); z.setNonRealtime (true); z.prepareToPlay (48000.0, 512);
            int heard = 0;
            for (int k = 0; k < 8; ++k)
            {
                float peak = 0;
                for (int b2 = 0; b2 < 60; ++b2) { juce::AudioBuffer<float> x (2, 512); juce::MidiBuffer mm; if (b2 == 0) mm.addEvent (juce::MidiMessage::noteOn (1, 36 + k, 0.8f), 0); z.processBlock (x, mm); peak = juce::jmax (peak, stat (x, 0, 512).peak); }
                heard += peak > 0.02f;
            }
            check (heard >= 7, u ("stora belopp läses utan krasch: ") + juce::String (heard) + " av 8");
        }

        // MIDI-filen = det som spelas
        a.setCurrentProgram (0); put (a, "director", 1); put (a, "chance", 0.8f);
        for (int form : { 0, 1, 4 })
        {
            put (a, "arrForm", (float) form);
            const auto v = a.snapshot(); Transport t; t.bpm = 130;
            const auto f1 = a.getEngine().exportMidi (v.data(), 16.0, 16.0 + 512.0, t), f2 = a.getEngine().exportMidi (v.data(), 16.0, 16.0 + 512.0, t);
            juce::MemoryOutputStream m1, m2; f1.writeTo (m1); f2.writeTo (m2);
            juce::MemoryInputStream in (m1.getData(), m1.getDataSize(), false); juce::MidiFile r; const bool ok = r.readFrom (in);
            int n = 0; bool paired = true; double last = 0; juce::StringArray names;
            for (int k = 0; k < r.getNumTracks(); ++k) for (auto* e : *r.getTrack (k))
            {
                if (e->message.isTrackNameEvent()) names.add (e->message.getTextFromTextMetaEvent());
                if (e->message.isNoteOn()) { ++n; paired = paired && e->noteOffObject != nullptr; } last = juce::jmax (last, e->message.getTimeStamp());
            }
            check (ok && n > 20 && paired && last <= 512.0 * 960.0 && m1.getMemoryBlock() == m2.getMemoryBlock(), "MIDI-fil, form " + juce::String (form) + ": " + names.joinIntoString (", ") + ", " + juce::String (n) + " noter");
        }
        put (a, "arrForm", 0);
        {
            put (a, "echo", 0); put (a, "reverb", 0); put (a, "decay", 0.08f); put (a, "noise", 0); put (a, "beat", 0);
            Head h; const double secs = 60.0 / 130.0 * 16.0;
            const auto o2 = render (a, 48000.0, secs, secs, 512, &h);
            const auto v = a.snapshot(); Transport t; t.bpm = 130;
            const auto f = a.getEngine().exportMidi (v.data(), 0.0, 16.0, t);
            int hits = 0, heard = 0;
            for (int k = 0; k < f.getNumTracks(); ++k) for (auto* e : *f.getTrack (k)) if (e->message.isNoteOn())
            {
                const int at = (int) (e->message.getTimeStamp() / 960.0 * 60.0 / 130.0 * 48000.0);
                if (at < 480 || at + 1500 > o2.getNumSamples()) continue;
                ++hits; heard += stat (o2, at, at + 1200).rms > 0.6f * stat (o2, at - 480, at - 40).rms && stat (o2, at, at + 1200).peak > 0.01f ? 1 : 0;
            }
            check (hits > 0 && heard >= hits * 9 / 10, "uppspelning = export: " + juce::String (heard) + " av " + juce::String (hits) + u (" slag hörs där filen säger"));
        }
    }

    // sparat läge
    {
        a.setCurrentProgram (3);
        juce::Random r (7);
        for (auto* p : a.getParameters()) p->setValueNotifyingHost (r.nextFloat());
        juce::ValueTree lines ("Extra");
        for (int i = 0; i < 8; ++i) { juce::ValueTree l ("Line"); l.setProperty ("text", "Test line " + juce::String (i), nullptr); l.setProperty ("cast", i % 6, nullptr); lines.appendChild (l, nullptr); }
        a.getEngine().loadExtra (lines);
        juce::MemoryBlock mb, mc; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize()); b.getStateInformation (mc);
        juce::ValueTree x ("Extra"), y ("Extra"); a.getEngine().saveExtra (x); b.getEngine().saveExtra (y);
        check (values (a) == values (b) && b.getCurrentProgram() == 3 && b.getPresetName() == a.getPresetName() && x.isEquivalentTo (y), "spara/ladda: alla parametrar, preset och repliker");
        const auto dir = juce::File::createTempFile ("presets"); dir.createDirectory();
        const auto file = dir.getChildFile (juce::String ("My sound") + pr.extension);
        Machine c;
        check (a.saveUserPreset (file) && c.loadUserPreset (file) && c.isUserPreset() && c.getPresetName() == "My sound", "egen preset: sparas och laddas");
        file.replaceWithText ("trasig fil"); check (! c.loadUserPreset (file), "egen preset: trasig fil ger fel utan krasch");
        dir.deleteRecursively();
    }
    std::cout << (failures ? "MISSLYCKADES" : "Alla tester OK") << std::endl;
    return failures ? 1 : 0;
}
void wav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile(); juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (f), sr, 2, 16, {}, 0));
    if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    ijoli::license::useTestClock();
    if (ijoli::stress::wanted()) return ijoli::stress::run<Machine>();
    juce::StringArray args; for (int i = 1; i < argc; ++i) args.add (juce::String::fromUTF8 (argv[i]));
    if (args.isEmpty()) return 1;
    if (args[0] == "--test") return run (args.contains ("--quick"));
    Machine m;
    if (args[0] == "--levels" || args[0] == "--wav")
    {
        // Nivån mäts bara där det låter. --set id=värde ändrar en ratt, --only N ett enda ljud.
        const int only = args.contains ("--only") ? args[args.indexOf ("--only") + 1].getIntValue() : -1;
        for (int i = 0; i < m.getNumPrograms(); ++i)
        {
            if (only >= 0 && i != only) continue;
            m.setCurrentProgram (i);
            for (const auto& x : args) if (x.startsWith ("--set=")) put (m, x.fromFirstOccurrenceOf ("=", false, false).upToFirstOccurrenceOf (":", false, false).toRawUTF8(), x.fromLastOccurrenceOf (":", false, false).getFloatValue());
            Head h; const auto o = render (m, 48000.0, 8.0, 7.0, 512, &h); const auto all = stat (o, 0, 48000 * 7); auto s = all; double sum = 0; int cnt = 0;
            for (int k = 0; k + 2400 <= 48000 * 7; k += 2400) if (const auto q = stat (o, k, k + 2400).rms; q > all.rms * 0.3f) { sum += q * q; ++cnt; }
            s.rms = (float) std::sqrt (sum / juce::jmax (1, cnt));
            std::cout << i << "\t" << juce::String (20.0 * std::log10 (s.rms + 1e-9), 1) << " dB\t" << juce::String (s.peak, 2) << "\t" << m.getProgramName (i) << std::endl;
            if (args[0] == "--wav") wav (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]).getChildFile (juce::String (i).paddedLeft ('0', 2) + " " + m.getProgramName (i) + ".wav"), o, 48000.0);
        }
        return 0;
    }
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (args[0]);
    juce::MidiBuffer midi; juce::String ask; bool help = false; float scale = 1.0f;
    for (int i = 1; i < args.size(); ++i)
    {
        if (args[i] == "--2x") scale = 2.0f;
        else if (args[i].startsWith ("--help")) { help = true; ask = args[i].fromFirstOccurrenceOf ("=", false, false); }
        else if (args[i] == "--preset") m.setCurrentProgram (args[++i].getIntValue());
        else midi.addEvent (juce::MidiMessage::noteOn (1, args[i].getIntValue(), (juce::uint8) 100), 0);
    }
    Head h; m.setPlayHead (&h); m.setNonRealtime (true); m.setRateAndBufferSizeDetails (48000.0, 512); m.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    for (int b = 0; b < 100; ++b) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) buf.setSample (c, i, 0.6f * std::sin ((float) i * 0.1f)); m.processBlock (buf, midi); midi.clear(); h.ppq += 512 * h.bpm / 60.0 / 48000.0; }
    std::unique_ptr<juce::AudioProcessorEditor> ed (m.createEditor());
    auto& e = dynamic_cast<Editor&> (*ed);
    ed->setVisible (true);
    if (help) { e.getPanel().toggleGuide(); if (ask.isNotEmpty()) e.getPanel().getGuide().setQuestion (ask); }
    e.refreshNow();
    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    file.deleteFile(); juce::FileOutputStream out (file); juce::PNGImageFormat png;
    return out.openedOk() && png.writeImageToStream (image, out) ? 0 : 1;
}
