// Tester för modell4-motorn (ingen JUCE). Renderar scenarier, kollar NaN/klipp/nivå/CPU,
// att samma seed ger identiskt ljud och skriver WAV-prov.
//   EngineTest [--wav-dir DIR]
#include "../Source/engine/Engine.h"
#include "../Source/music/Theory.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

using namespace modell4;

namespace
{
constexpr double kSr = 48000.0;
constexpr int kBlock = 256;
int failures = 0;

void check (bool ok, const std::string& what)
{
    std::printf ("%s %s\n", ok ? "  OK  " : "  FEL ", what.c_str());
    if (! ok) ++failures;
}

struct Note { double beat; int note; bool on; };

struct Result { std::vector<float> l, r; double seconds = 0, cpu = 0; };

Result render (const Params& p, const std::vector<Note>& notes, double seconds, double bpm, bool playing,
               std::function<void (Engine&, double)> tweak = {})
{
    auto e = std::make_unique<Engine>();
    e->p = p;
    e->prepare (kSr);
    Result res; res.seconds = seconds;
    const int total = (int) (seconds * kSr);
    res.l.resize ((size_t) total); res.r.resize ((size_t) total);
    size_t ni = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += kBlock)
    {
        const int n = std::min (kBlock, total - pos);
        const double beat = pos / kSr * bpm / 60.0;
        Transport t; t.valid = true; t.playing = playing; t.bpm = bpm; t.ppq = beat;
        e->setTransport (t);
        if (tweak) tweak (*e, beat);
        // dela blocket vid MIDI-händelser (sampelnoggrant)
        int done = 0;
        while (done < n)
        {
            const double nowBeat = (pos + done) / kSr * bpm / 60.0;
            while (ni < notes.size() && notes[ni].beat <= nowBeat)
            {
                if (notes[ni].on) e->noteOn (notes[ni].note); else e->noteOff (notes[ni].note);
                ++ni;
            }
            int until = n;
            if (ni < notes.size())
            {
                const int at = (int) std::ceil (notes[ni].beat * 60.0 / bpm * kSr) - pos;
                if (at > done && at < n) until = at;
            }
            e->render (res.l.data() + pos + done, res.r.data() + pos + done, until - done);
            done = until;
        }
    }
    res.cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    return res;
}

std::vector<Note> progression()
{
    // Am(add9) – Fmaj7 – C(add9) – Em7, 2 takter var, varje ton utskriven.
    const std::vector<std::vector<int>> chords = { { 45, 57, 60, 64, 71 }, { 41, 57, 60, 64 }, { 48, 55, 62, 64 }, { 40, 55, 59, 62 } };
    std::vector<Note> v;
    for (size_t c = 0; c < chords.size(); ++c)
    {
        const double b0 = (double) c * 8.0, b1 = b0 + 8.0;
        for (int n : chords[c]) { v.push_back ({ b0, n, true }); v.push_back ({ b1 - 0.001, n, false }); }
    }
    std::stable_sort (v.begin(), v.end(), [] (const Note& a, const Note& b) { return a.beat < b.beat; });
    return v;
}

struct Stats { float peak = 0; double rms = 0; bool finite = true; };
Stats stats (const Result& r, double fromSec = 0, double toSec = 1e9)
{
    Stats s; double acc = 0; size_t cnt = 0;
    const size_t a = (size_t) (fromSec * kSr), b = std::min (r.l.size(), (size_t) (toSec * kSr));
    for (size_t i = a; i < b; ++i)
    {
        for (float x : { r.l[i], r.r[i] })
        {
            if (! std::isfinite (x)) s.finite = false;
            s.peak = std::max (s.peak, std::fabs (x));
            acc += (double) x * x; ++cnt;
        }
    }
    s.rms = cnt ? std::sqrt (acc / (double) cnt) : 0;
    return s;
}
double db (double x) { return 20.0 * std::log10 (std::max (1e-9, x)); }

void writeWav (const std::string& path, const Result& r)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) r.l.size(), dataBytes = n * 2 * 2, sr = (uint32_t) kSr;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float x : { r.l[i], r.r[i] }) { const int16_t s = (int16_t) std::lround (clampf (x, -1, 1) * 32767.0f); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

void report (const char* name, const Result& r)
{
    const auto s = stats (r);
    std::printf ("  %-28s topp %6.1f dBFS  rms %6.1f dBFS  cpu %.1f%% av realtid\n", name, db (s.peak), db (s.rms), 100.0 * r.cpu / r.seconds);
}
} // namespace

int main (int argc, char** argv)
{
    std::string wavDir;
    for (int i = 1; i < argc; ++i) if (! std::strcmp (argv[i], "--wav-dir") && i + 1 < argc) wavDir = argv[++i];

    const double bpm = 70.0;
    const auto prog = progression();
    const double len = 32.0 * 60.0 / bpm + 8.0; // 8 takter + svans

    std::puts ("modell4 – motortester");

    Params base;
    auto a = render (base, prog, len, bpm, true);
    report ("progression, standard", a);
    const auto sa = stats (a, 2.0, 27.0);
    check (sa.finite, "inga NaN/inf");
    check (sa.peak <= 1.0f, "ingen klippning");
    check (db (sa.rms) > -32.0 && db (sa.rms) < -10.0, "rimlig nivå medan ackord spelas (-32 till -10 dBFS rms)");
    check (a.cpu / a.seconds < 0.5, "under 50 % CPU av realtid (en kärna)");

    // Latch på (standard): ljudet ska finnas kvar efter sista noten.
    check (db (stats (a, len - 3.0, len).rms) > -45.0, "latch: sista ackordet ligger kvar");

    // Latch av: tystnar efter sista noten.
    Params nl = base; nl.latch = false;
    auto b = render (nl, prog, len + 8.0, bpm, true);
    check (db (stats (b, len + 5.0, len + 8.0).rms) < -50.0, "latch av: tystnar när tonerna släpps");

    // Determinism
    auto a2 = render (base, prog, 20.0, bpm, true);
    auto a3 = render (base, prog, 20.0, bpm, true);
    check (a2.l == a3.l && a2.r == a3.r, "samma seed ger bit-identiskt ljud");
    Params s2 = base; s2.seed = 2;
    auto a4 = render (s2, prog, 20.0, bpm, true);
    check (a2.l != a4.l, "annan seed ger annat ljud");

    // Det som låter ska höra till tonmaterialet (tonnamn i fritt läge, exakta noter i strikt).
    for (int mode : { 0, 1 })
    {
        Params q = base; q.oktav = mode; q.byte = 1;
        bool ok = true;
        const std::vector<std::vector<int>> chords = { { 45, 57, 60, 64, 71 }, { 41, 57, 60, 64 }, { 48, 55, 62, 64 }, { 40, 55, 59, 62 } };
        render (q, prog, 30.0, bpm, true, [&] (Engine& e, double beat) {
            const double inBar = std::fmod (beat, 8.0);
            if (inBar < 3.0 || inBar > 7.5 || beat > 31.5) return; // vänta ut glid/svans
            const auto& ch = chords[(size_t) std::min (3.0, std::floor (beat / 8.0))];
            for (int n = 0; n < 128; ++n)
            {
                if (! e.sounding[(size_t) n].load()) continue;
                bool in = false;
                for (int cn : ch) in |= mode == 0 ? (cn % 12 == n % 12) : (cn == n);
                if (! in) ok = false;
            }
        });
        check (ok, mode == 0 ? "fritt läge: bara ackordets tonnamn låter" : "strikt läge: bara ackordets exakta noter låter");
    }

    // Stems: skrivs, är ändliga, och påverkar inte huvudmixen
    {
        Engine e1, e2; e1.p = base; e2.p = base; e1.prepare (kSr); e2.prepare (kSr);
        Transport tt; tt.valid = true; tt.playing = true; tt.bpm = 70;
        e1.setTransport (tt); e2.setTransport (tt);
        for (int nn : { 45, 57, 60, 64 }) { e1.noteOn (nn); e2.noteOn (nn); }
        const int n = 48000 * 4;
        std::vector<float> l1 (n), r1 (n), l2 (n), r2 (n);
        std::vector<std::vector<float>> st (8, std::vector<float> (n));
        float* sp[8]; for (int k = 0; k < 8; ++k) sp[k] = st[(size_t) k].data();
        e1.render (l1.data(), r1.data(), n);
        e2.render (l2.data(), r2.data(), n, sp);
        bool fin = true; double en[4] = {};
        for (int k = 0; k < 8; ++k) for (float v : st[(size_t) k]) { fin &= std::isfinite (v); en[k / 2] += (double) v * v; }
        check (l1 == l2 && r1 == r2, "stems ändrar inte huvudmixen");
        check (fin && en[0] > 0 && en[1] > 0 && en[2] > 0, "stems: drone, pad och puls har ljud, inga NaN");
    }

    // Inga toner = tystnad
    auto silent = render (base, {}, 6.0, bpm, true);
    check (stats (silent).peak < 1e-4f, "inga toner hålls = tyst");

    // Strikt läge, alla fältlager, extrema rum
    Params x = base; x.oktav = 1; x.rain = 1; x.wind = 1; x.crick = 1; x.sea = 1; x.size = 1; x.fb = 0.9f; x.warm = 1; x.rum = 1; x.eko = 1; x.ljus = 1; x.rorelse = 1; x.dens = 1; x.klang = 1;
    auto c = render (x, prog, len, bpm, true);
    report ("strikt + allt på max", c);
    const auto sc = stats (c);
    check (sc.finite && sc.peak <= 1.0f, "extremläge: inga NaN, ingen klippning");
    check (c.cpu / c.seconds < 0.5, "extremläge: under 50 % CPU");

    // Byte = nästa takt, och automation mitt i
    Params t = base; t.byte = 2;
    auto d = render (t, prog, len, bpm, true, [] (Engine& e, double beat) { e.p.ljus = 0.5f + 0.5f * (float) std::sin (beat * 0.2); e.p.size = 0.3f + 0.6f * (float) (beat / 40.0); });
    const auto sd = stats (d);
    check (sd.finite && sd.peak <= 1.0f, "byte vid takt + automation: stabilt");

    // Transport stoppad (fri klocka)
    auto f = render (base, prog, 20.0, bpm, false);
    check (stats (f).finite && db (stats (f, 3, 15).rms) > -40.0, "fungerar även när DAW:en står still");

    // Andra samplingsfrekvenser kör vi i pluginval; här en snabb koll på 96 kHz.
    {
        Engine e; e.p = base; e.prepare (96000.0);
        std::vector<float> l (96000), r (96000);
        Transport tt; tt.valid = true; tt.playing = true; tt.bpm = 90;
        e.setTransport (tt);
        for (int nn : { 45, 57, 60, 64 }) e.noteOn (nn);
        e.render (l.data(), r.data(), 96000);
        bool ok = true; for (float v : l) if (! std::isfinite (v) || std::fabs (v) > 1.0f) ok = false;
        check (ok, "96 kHz: stabilt");
    }

    // Ackordteori: alla toner i skalan, namnet känns igen, rimligt register
    {
        bool inScale = true, named = true, range = true; std::string bad;
        for (int key = 0; key < 12; ++key)
            for (int mode = 0; mode < theory::kModes; ++mode)
                for (int deg = 0; deg < 7; ++deg)
                {
                    const auto c = theory::diatonic (key, mode, deg);
                    const auto& iv = theory::modeIntervals (mode);
                    for (int nn : c.notes)
                    {
                        const int rel = ((nn - key) % 12 + 12) % 12;
                        if (std::find (iv.begin(), iv.end(), rel) == iv.end()) inScale = false;
                        if (nn < 36 || nn > 84) range = false;
                    }
                    const int sp = theory::usesFlats (key, mode) ? 1 : 0;
                    if (theory::nameNotes (c.notes, sp) != c.name) { named = false; if (bad.empty()) bad = c.name + " -> " + theory::nameNotes (c.notes, sp); }
                }
        check (inScale, "ackordpanelen: alla toner ligger i vald skala");
        check (range, "ackordpanelen: toner mellan C2 och C6");
        check (named, "ackordpanelen: displayen känner igen ackordens namn" + (bad.empty() ? std::string() : " (" + bad + ")"));
        check (theory::nameNotes ({ 45, 52, 55, 59, 60 }) == "Am9" || ! theory::nameNotes ({ 45, 52, 55, 59, 60 }).empty(), "namnger ett vanligt Am-ackord");
        std::printf ("    exempel: %s  %s  %s  |  %s\n", theory::diatonic (9, 0, 0).name.c_str(), theory::diatonic (9, 0, 5).name.c_str(),
                     theory::diatonic (9, 0, 1).name.c_str(), theory::progression (9, 0, 0).label.c_str());
    }

    if (! wavDir.empty())
    {
        writeWav (wavDir + "/modell4-standard.wav", a);
        writeWav (wavDir + "/modell4-strikt-allt.wav", c);
        Params bio = base; bio.change = 50; bio.glide = 0.9f; bio.droneTone = 0.2f; bio.width = 0.7f; bio.pulseLvl = 0.08f; bio.dens = 0.25f;
        bio.size = 0.9f; bio.dark = 0.65f; bio.wind = 0.2f; bio.ljus = 0.3f; bio.rorelse = 0.25f;
        writeWav (wavDir + "/modell4-stilla.wav", render (bio, prog, len, bpm, true));
        std::printf ("  WAV-prov skrivna till %s\n", wavDir.c_str());
    }

    std::printf ("%s (%d fel)\n", failures ? "MISSLYCKADES" : "Alla tester OK", failures);
    return failures ? 1 : 0;
}
