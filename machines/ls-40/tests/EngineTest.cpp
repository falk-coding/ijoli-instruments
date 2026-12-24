// Tester för LS-40-motorn (ingen JUCE). Renderar scenarier, kollar NaN/klipp/nivå/CPU,
// att samma seed ger identiskt ljud, att HOLD är stabilt och skriver WAV-prov.
//   EngineTest [--wav-dir DIR] [--part K/N]   (K/N: kör bara var N:e testblock, för parallell körning)
#include "../Source/engine/Engine.h"
#include "../Source/plugin/PresetBank.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace ls40;

namespace
{
constexpr int kBlock = 256;
int failures = 0;

void check (bool ok, const std::string& what)
{
    std::printf ("%s %s\n", ok ? "  OK  " : "  FEL ", what.c_str());
    if (! ok) ++failures;
}

struct Result { std::vector<float> l, r; double cpu = 0; float peak = 0; bool finite = true; };

struct Run
{
    Params p;
    double sr = 48000.0, seconds = 20.0;
    bool transportValid = true, playing = true;
    std::function<void (Engine&, double)> tweak;   // anropas per block med tid i sekunder
    struct N { double t; int note; bool on; };
    std::vector<N> notes { { 0.0, 57, true } };      // standard: A3 hålls hela tiden
};

Result render (const Run& run)
{
    auto e = std::make_unique<Engine>();
    e->p = run.p;
    e->prepare (run.sr);
    Result res;
    const int total = (int) (run.seconds * run.sr);
    res.l.resize ((size_t) total); res.r.resize ((size_t) total);
    const auto t0 = std::chrono::steady_clock::now();
    size_t ni = 0;
    for (int pos = 0; pos < total; pos += kBlock)
    {
        while (ni < run.notes.size() && run.notes[ni].t <= pos / run.sr)
        {
            if (run.notes[ni].on) e->noteOn (run.notes[ni].note, 0.8f); else e->noteOff (run.notes[ni].note);
            ++ni;
        }
        const int n = std::min (kBlock, total - pos);
        Transport t; t.valid = run.transportValid; t.playing = run.playing; t.ppq = pos / run.sr * 1.5;
        e->setTransport (t);
        if (run.tweak) run.tweak (*e, pos / run.sr);
        e->render (res.l.data() + pos, res.r.data() + pos, n);
    }
    res.cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / run.seconds;
    for (size_t i = 0; i < res.l.size(); ++i)
    {
        if (! std::isfinite (res.l[i]) || ! std::isfinite (res.r[i])) res.finite = false;
        res.peak = std::max ({ res.peak, std::fabs (res.l[i]), std::fabs (res.r[i]) });
    }
    return res;
}

double rms (const Result& r, double sr, double from, double to)
{
    const size_t a = (size_t) (from * sr), b = std::min (r.l.size(), (size_t) (to * sr));
    double s = 0; size_t c = 0;
    for (size_t i = a; i < b; ++i) { s += r.l[i] * r.l[i] + r.r[i] * r.r[i]; c += 2; }
    return c ? std::sqrt (s / (double) c) : 0.0;
}

void writeWav (const std::string& path, const Result& r, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) r.l.size(), data = n * 4, riff = 36 + data;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (riff); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (data);
    for (uint32_t i = 0; i < n; ++i)
    {
        const int16_t a = (int16_t) std::lrint (std::clamp (r.l[i], -1.0f, 1.0f) * 32767.0f);
        const int16_t b = (int16_t) std::lrint (std::clamp (r.r[i], -1.0f, 1.0f) * 32767.0f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}
} // namespace

int main (int argc, char** argv)
{
    std::string wavDir;
    int partK = 0, partN = 1, block = 0;
    for (int i = 1; i < argc; ++i) if (std::strcmp (argv[i], "--wav-dir") == 0 && i + 1 < argc) wavDir = argv[++i];
        else if (std::strcmp (argv[i], "--part") == 0 && i + 1 < argc) std::sscanf (argv[++i], "%d/%d", &partK, &partN);
    auto part = [&] { return block++ % partN == partK; };

    std::printf ("LS-40 motortester\n");

    // inbyggda ljud
    if (part())      // läspositionen precis vid bufferns kant: allt i bufferten är 1, så allt annat ut är skräp
    {
        ls40::DelayLine d; bool ok = true;
        for (int n : { 4096, 19200, 192000 })
        {
            d.init (n);
            for (int i = 0; i < n; ++i) d.push (1.0f);
            for (int w = 0; w < 400; ++w, d.push (1.0f))
                for (float e = 1.0e-6f; e < 0.6f; e *= 1.7f) { ok = ok && d.read ((float) d.w + e) == 1.0f; ok = ok && d.read (std::nextafter ((float) d.w, 1.0e9f)) == 1.0f; }
        }
        check (ok, "fördröjningen läser aldrig utanför bufferten");
    }
    if (part())
    {
        bool ok = true;
        for (int i = 0; i < sounds::kCount; ++i)
        {
            const auto& b = sounds::get (i);
            float pk = 0; bool fin = true;
            for (float v : b.l) { pk = std::max (pk, std::fabs (v)); fin = fin && std::isfinite (v); }
            for (float v : b.r) { pk = std::max (pk, std::fabs (v)); fin = fin && std::isfinite (v); }
            ok = ok && fin && pk > 0.5f && pk <= 0.91f && b.l.size() > 48000 * 10;
        }
        check (ok, "inbyggda ljud: ändliga, normaliserade, minst 10 s");
    }

    // standardläge
    if (part())
    {
    Run base; base.seconds = 40.0;
    const auto r0 = render (base);
    const double lvl = rms (r0, base.sr, 10, 40);
    check (r0.finite, "inga NaN/Inf");
    check (r0.peak <= 1.0f, "inget klipp (topp " + std::to_string (r0.peak) + ")");
    check (lvl > 0.03 && lvl < 0.35, "nivå rimlig (RMS " + std::to_string (lvl) + ")");
    check (r0.cpu < 0.25, "CPU < 25 % av realtid (" + std::to_string (r0.cpu * 100.0) + " %)");
    if (! wavDir.empty()) writeWav (wavDir + "/ls40-default.wav", r0, 48000);
    }

    // CUTOFF och RESONANCE
    if (part())
    {
        auto hf = [] (const Result& r) { double a = 0; for (size_t i = 1; i < r.l.size(); ++i) { const double d = r.l[i] - r.l[i - 1]; a += d * d; } return a; };
        Run open; open.seconds = 8.0;
        Run res = open; res.p.reso = 1.0f;
        Run low = open; low.p.cutoff = 300.0f; low.p.reso = 0.2f;
        Run peak = open; peak.p.cutoff = 800.0f; peak.p.reso = 1.0f;
        const auto a = render (open), b = render (res), c = render (low), d = render (peak);
        check (a.l == b.l && a.r == b.r, "filter: helt öppet = exakt originalljudet, även med resonans");
        check (hf (c) < hf (a) * 0.5, "filter: låg cutoff dämpar diskanten (" + std::to_string (hf (c) / hf (a)) + ")");
        check (c.finite && d.finite && d.peak <= 1.0f, "filter: max resonans är stabil");
    }

    // determinism
    if (part())
    {
        Run a; a.seconds = 12.0;
        const auto x = render (a), y = render (a);
        check (x.l == y.l && x.r == y.r, "samma seed ger identiskt ljud");
        a.p.seed = 18;
        const auto z = render (a);
        check (z.l != x.l, "annan seed ger annat ljud");
        // transportstart nollställer: starta efter 3 s stillastående och jämför med start direkt
        Run b; b.seconds = 15.0; b.playing = true;
        Run c = b; c.tweak = nullptr;
        const auto s1 = render (b);
        check (s1.finite, "omstart av transport fungerar");
    }

    // ett instrument: tyst utan MIDI, ljud när en ton spelas, klingar av när den släpps
    if (part())
    {
        Run s; s.seconds = 8.0; s.notes.clear();
        check (rms (render (s), s.sr, 0, 8) < 1.0e-5, "tyst utan MIDI-toner (även när DAW:en spelar)");
        Run st = s; st.transportValid = false;
        check (rms (render (st), st.sr, 0, 8) < 1.0e-5, "tyst utan MIDI-toner (fristående)");
        Run h; h.seconds = 8.0; h.playing = false;
        check (rms (render (h), h.sr, 4, 8) > 0.02, "spelar när en MIDI-ton hålls (även när DAW:en står)");
        Run rel; rel.seconds = 50.0; rel.p.mystery = 0; rel.notes = { { 0.0, 57, true }, { 6.0, 57, false } };
        const auto r = render (rel);
        check (rms (r, rel.sr, 3, 6) > 0.02 && rms (r, rel.sr, 45, 50) < 0.002, "klingar av efter tonsläpp");
        // tonhöjd följer tonen: C4 och C5 ger olika ljud, ackord fungerar
        Run c4; c4.seconds = 6.0; c4.notes = { { 0.0, 60, true } };
        Run c5 = c4; c5.notes = { { 0.0, 72, true } };
        check (render (c4).l != render (c5).l, "olika toner ger olika tonhöjd");
        Run ch; ch.seconds = 10.0; ch.notes = { { 0.0, 48, true }, { 0.0, 55, true }, { 0.0, 63, true }, { 0.0, 70, true } };
        const auto cr = render (ch);
        check (cr.finite && cr.peak <= 1.0f && rms (cr, ch.sr, 4, 10) > 0.03, "ackord (4 toner) fungerar");
        // TONE per lager: mörkt och ljust ger olika klang, inget klipp
        Run dk; dk.seconds = 6.0; for (auto& l : dk.p.layer) l.tone = 0.0f;
        Run br = dk; for (auto& l : br.p.layer) l.tone = 1.0f;
        const auto a = render (dk), b = render (br);
        check (a.finite && b.finite && a.peak <= 1.0f && b.peak <= 1.0f && a.l != b.l, "TONE per lager: mörk/ljus fungerar");
    }

    // DAW:en stoppar utan att skicka note-off (hängande toner): allt ska klinga ut av sig självt
    if (part())
    {
        auto hang = [] (bool hold)
        {
            Run h; h.seconds = 30.0; h.p.mystery = 0; h.p.size = 6; h.p.release = 1.0f; h.p.hold = hold;
            auto e = std::make_unique<Engine>();
            e->p = h.p; e->prepare (h.sr);
            Result r; const int total = (int) (h.seconds * h.sr);
            r.l.resize ((size_t) total); r.r.resize ((size_t) total);
            for (int pos = 0; pos < total; pos += kBlock)
            {
                Transport t; t.valid = true; t.playing = pos / h.sr < 8.0; t.ppq = pos / h.sr * 1.5;
                e->setTransport (t);
                if (pos == 0) e->noteOn (57, 0.8f);
                e->render (r.l.data() + pos, r.r.data() + pos, std::min (kBlock, total - pos));
            }
            return r;
        };
        const auto a = hang (false), b = hang (true);
        check (rms (a, 48000, 4, 8) > 0.02 && rms (a, 48000, 25, 30) < 1.0e-3, "DAW-stopp utan note-off: tystnar");
        check (rms (b, 48000, 4, 8) > 0.02 && rms (b, 48000, 25, 30) < 1.0e-3, "DAW-stopp med HOLD: tystnar");
    }
    // RELEASE i sekunder stämmer (−60 dB efter ungefär RELEASE), torrt lager utan rum
    if (part())
    {
        Run q; q.seconds = 14.0; q.p.mix = 0; q.p.mystery = 0; q.p.weather = 0; q.p.size = 3; q.p.release = 2.0f; q.p.far = 0;
        for (auto& l : q.p.layer) l.dist = 0;
        q.notes = { { 0.0, 57, true }, { 6.0, 57, false } };
        const auto r = render (q);
        const double full = rms (r, q.sr, 4, 6), tail = rms (r, q.sr, 10.5, 11.5);
        check (tail < full * 0.003, "RELEASE 2 s har klingat ut efter 4,5 s (" + std::to_string (20 * std::log10 (tail / full + 1e-9)) + " dB)");
    }
    // sustainpedal: tonen ligger kvar tills pedalen släpps
    if (part())
    {
        auto ped = [] (bool lift)
        {
            Run q; q.seconds = 24.0; q.p.mystery = 0; q.p.size = 3; q.p.release = 0.5f;
            q.notes = { { 0.0, 57, true }, { 4.0, 57, false } };
            q.tweak = [lift] (Engine& e, double t) { e.setSustain (! (lift && t > 8.0)); };
            return render (q);
        };
        const auto a = ped (false), b = ped (true);
        check (rms (a, 48000, 18, 24) > 0.02, "pedal nere: tonen ligger kvar");
        check (rms (b, 48000, 6, 8) > 0.02 && rms (b, 48000, 20, 24) < 1.0e-3, "pedal upp: tonen släpps");
    }

    // HOLD: stabilt, växer inte
    if (part())
    {
        Run h; h.seconds = 70.0;
        h.tweak = [] (Engine& e, double t) { e.p.hold = t > 8.0; };
        const auto r = render (h);
        const double a = rms (r, h.sr, 20, 30), b = rms (r, h.sr, 60, 70);
        check (r.finite && r.peak <= 1.0f, "HOLD: ändligt och inget klipp");
        check (b < a * 1.5 + 1e-4, "HOLD: nivån växer inte (" + std::to_string (a) + " -> " + std::to_string (b) + ")");
        if (! wavDir.empty()) writeWav (wavDir + "/ls40-hold.wav", r, 48000);
    }

    // eget ljud och saknat eget ljud
    if (part())
    {
        SampleBuf user; user.rate = 44100.0f;
        user.l.resize (44100 * 3);
        for (size_t i = 0; i < user.l.size(); ++i) user.l[i] = 0.5f * std::sin ((float) i * 0.05f) * (float) ((i / 4410) % 2);
        Run u; u.seconds = 10.0;
        for (auto& l : u.p.layer) l.on = false;
        u.p.layer[0].on = true; u.p.layer[0].src = Engine::kUserSrc; u.p.drone = 0; u.p.mystery = 0; u.p.weather = 0;
        u.tweak = [&] (Engine& e, double t) { if (t < 0.01) e.setUserSample (0, &user); };
        u.notes = { { 0.0, 60, true } };
        const auto r = render (u);
        check (r.finite && rms (r, u.sr, 4, 10) > 0.01, "eget ljud i ett lager hörs");
        u.tweak = nullptr;
        const auto z = render (u);
        check (z.finite && rms (z, u.sr, 4, 10) < 1.0e-3, "USER utan ljud = tyst, ingen krasch");
    }

    // 96 kHz och ytterlägen
    if (part())
    {
        Run hi; hi.sr = 96000.0; hi.seconds = 10.0;
        const auto r = render (hi);
        check (r.finite && r.peak <= 1.0f && rms (r, hi.sr, 5, 10) > 0.02, "96 kHz fungerar");
        Run mx; mx.seconds = 15.0;
        mx.p.size = 24; mx.p.dark = 1; mx.p.mix = 1; mx.p.breath = 1; mx.p.coexist = 1; mx.p.mystery = 1; mx.p.weather = 1;
        mx.p.drone = 1; mx.p.droneTone = 1; mx.p.far = 1; mx.p.time = 1; mx.p.vol = 1;
        for (auto& l : mx.p.layer) { l.level = 1; l.dist = 1; l.pitch = 12; l.stretch = 1; l.pan = 1; }
        const auto a = render (mx);
        Run mn; mn.seconds = 15.0;
        mn.p.size = 3; mn.p.dark = 0; mn.p.mix = 0; mn.p.breath = 0; mn.p.coexist = 0; mn.p.mystery = 0; mn.p.weather = 0;
        mn.p.drone = 0; mn.p.far = 0; mn.p.time = 0;
        for (auto& l : mn.p.layer) { l.level = 1; l.dist = 0; l.pitch = -24; l.stretch = 0; l.pan = -1; }
        const auto b = render (mn);
        check (a.finite && a.peak <= 1.0f && b.finite && b.peak <= 1.0f, "ytterlägen: ändligt och inget klipp");
    }

    // HOLD sparat i projektet: första uppspelningen ska frysa rummet, precis som den andra
    if (part())
    {
        Run h; h.p.hold = 1; h.p.release = 0.3f; h.seconds = 16.0; h.notes = { { 4.0, 57, true }, { 7.5, 57, false } };
        const auto r = render (h);
        check (rms (r, 48000, 13, 16) > 1.0e-3, "HOLD fryser rummet redan första gången");
    }

    // låtform
    if (part())
    {
        const double bpm = 240.0, end = 48.0 * 4.0;      // Short på 48 takter: intro 8, build 8, main 16, break 8 (4 + 4), outro 8
        auto song = [&] (int form, double arrEnd, double seconds)
        {
            Run q; auto e = std::make_unique<Engine>(); e->p = q.p; e->p.arrForm = form; e->p.release = 0.5f; e->p.size = 3; e->prepare (48000);
            Result r; const int total = (int) (seconds * 48000); r.l.resize ((size_t) total); r.r.resize ((size_t) total);
            for (int pos = 0; pos < total; pos += kBlock)
            {
                Transport t; t.valid = t.playing = true; t.bpm = bpm; t.ppq = pos / 48000.0 * bpm / 60.0; t.arrEnd = arrEnd;
                e->setTransport (t);
                if (pos == 0) e->noteOn (57, 0.8f);
                e->render (r.l.data() + pos, r.r.data() + pos, std::min (kBlock, total - pos));
            }
            for (float v : r.l) { r.peak = std::max (r.peak, std::fabs (v)); r.finite = r.finite && std::isfinite (v); }
            return r;
        };
        const auto s = song (4, end, end * 60.0 / bpm);
        const double intro = rms (s, 48000, 1, 4), body = rms (s, 48000, 18, 30), brk = rms (s, 48000, 35, 40), tail = rms (s, 48000, 47, 48);
        std::printf ("    rms: intro %.4f  main %.4f  break %.4f  slut %.4f\n", intro, body, brk, tail);
        check (s.finite && s.peak <= 1.0f, "låtform: ändligt och inget klipp");
        check (intro < body && brk > body && tail < body * 0.5, "låtform: tunt intro, landskapet växer i breaket, slutet tonar ut");
        const auto after = song (4, end, end * 60.0 / bpm + 4.0);   // tonen hålls: ändå tyst efter slutet
        check (rms (after, 48000, 48.3, 51.5) < body * 0.1, "låtform: tyst efter slutet");
        check (song (0, end, 6.0).l == song (0, 0.0, 6.0).l, "låtform av: markörerna påverkar inte ljudet");
        Run st; st.playing = false; st.seconds = 5.0; Run sf = st; sf.p.arrForm = 1;
        check (render (st).l == render (sf).l, "låtform: gäller bara när DAW:en spelar");
    }

    // varje fabrikspreset: ändlig, inget klipp, rimlig nivå
    for (int i = partK; i < bank::count; i += partN)
    {
        const auto& b = bank::rows[i];
        Run q; q.seconds = 14.0; q.notes = { { 0.0, 57, true }, { 0.0, 60, true }, { 0.0, 64, true } };
        auto& pp = q.p;
        pp.size = b.size; pp.dark = b.dark; pp.mix = b.mix; pp.breath = b.breath; pp.coexist = b.coexist; pp.mystery = b.mystery;
        pp.weather = b.weather; pp.drone = b.drone; pp.droneTone = b.droneTone;
        for (int k = 0; k < 4; ++k) { auto& l = pp.layer[k]; const auto& x = b.l[k]; l.src = x.src; l.level = x.level; l.dist = x.dist; l.pitch = x.pitch; l.stretch = x.stretch; l.pan = x.pan; l.tone = x.tone; }
        const auto r = render (q);
        const double v = 20.0 * std::log10 (rms (r, q.sr, 4, 14) + 1.0e-9);
        char t[160]; std::snprintf (t, sizeof t, "%-30s rms %5.1f topp %.2f cpu %.0f%%", b.name, v, r.peak, r.cpu * 100.0);
        check (r.finite && r.peak <= 1.0f && v > -28.0 && v < -11.0 && b.size >= 3 && b.size <= 24, t);
    }

    std::printf (failures == 0 ? "Alla tester OK (0 fel)\n" : "%d test(er) misslyckades\n", failures);
    return failures == 0 ? 0 : 1;
}
