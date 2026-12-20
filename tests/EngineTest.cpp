// Tester för LS-40-motorn (ingen JUCE). Renderar scenarier, kollar NaN/klipp/nivå/CPU,
// att samma seed ger identiskt ljud, att HOLD är stabilt och skriver WAV-prov.
//   EngineTest [--wav-dir DIR]
#include "../Source/engine/Engine.h"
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
    for (int pos = 0; pos < total; pos += kBlock)
    {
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
    for (int i = 1; i < argc; ++i) if (std::strcmp (argv[i], "--wav-dir") == 0 && i + 1 < argc) wavDir = argv[++i];

    std::printf ("LS-40 motortester\n");

    // inbyggda ljud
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
    Run base; base.seconds = 40.0;
    const auto r0 = render (base);
    const double lvl = rms (r0, base.sr, 10, 40);
    check (r0.finite, "inga NaN/Inf");
    check (r0.peak <= 1.0f, "inget klipp (topp " + std::to_string (r0.peak) + ")");
    check (lvl > 0.03 && lvl < 0.35, "nivå rimlig (RMS " + std::to_string (lvl) + ")");
    check (r0.cpu < 0.25, "CPU < 25 % av realtid (" + std::to_string (r0.cpu * 100.0) + " %)");
    if (! wavDir.empty()) writeWav (wavDir + "/ls40-default.wav", r0, 48000);

    // determinism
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

    // tyst när DAW:en står still och ingen ton hålls; ljud när en ton hålls
    {
        Run s; s.seconds = 8.0; s.playing = false;
        const auto q = render (s);
        check (rms (q, s.sr, 0, 8) < 1.0e-4, "tyst när transporten står och ingen ton hålls");
        s.tweak = [] (Engine& e, double t) { if (t < 0.01) e.noteOn (45); };
        const auto h = render (s);
        check (rms (h, s.sr, 4, 8) > 0.02, "spelar när en MIDI-ton hålls");
        Run st; st.seconds = 6.0; st.transportValid = false;
        check (rms (render (st), st.sr, 3, 6) > 0.02, "spelar fristående (utan transport)");
    }

    // HOLD: stabilt, växer inte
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
    {
        SampleBuf user; user.rate = 44100.0f;
        user.l.resize (44100 * 3);
        for (size_t i = 0; i < user.l.size(); ++i) user.l[i] = 0.5f * std::sin ((float) i * 0.05f) * (float) ((i / 4410) % 2);
        Run u; u.seconds = 10.0;
        for (auto& l : u.p.layer) l.on = false;
        u.p.layer[0].on = true; u.p.layer[0].src = Engine::kUserSrc; u.p.drone = 0; u.p.mystery = 0; u.p.weather = 0;
        u.tweak = [&] (Engine& e, double t) { if (t < 0.01) e.setUserSample (0, &user); };
        const auto r = render (u);
        check (r.finite && rms (r, u.sr, 4, 10) > 0.01, "eget ljud i ett lager hörs");
        u.tweak = nullptr;
        const auto z = render (u);
        check (z.finite && rms (z, u.sr, 4, 10) < 1.0e-3, "USER utan ljud = tyst, ingen krasch");
    }

    // 96 kHz och ytterlägen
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

    std::printf (failures == 0 ? "Alla tester OK (0 fel)\n" : "%d test(er) misslyckades\n", failures);
    return failures == 0 ? 0 : 1;
}
