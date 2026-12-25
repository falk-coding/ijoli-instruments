// FX-1 – sex effekter i en låda. Allt avstängt = exakt samma ljud ut som in.
#include "kit/Product.h"
#include "kit/Dsp.h"

namespace ijoli::lab
{
namespace
{
using namespace dsp2;
const Choices onOff { "Off", "On" };
const Choices times { "1/32", "1/16", "1/8T", "1/8", "3/16", "1/4", "5/16", "3/8", "1/2", "3/4" };
constexpr double timeBeats[] { 0.125, 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0 };
const Choices sweeps { "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" };
constexpr double sweepBeats[] { 0.5, 1, 2, 4, 8, 16, 32, 64 };
constexpr double pumpBeats[] { 1.0, 0.5, 2.0, 0.75 };

enum P { driveOn, driveType, drive, driveTone, crush, driveMix,
         filterOn, filterType, cutoff, reso, move, moveRate,
         modOn, modType, modRate, modDepth, modFb, modMix,
         echoOn, echoTime, echoPing, echoFb, echoTone, echoWow, echoMix,
         revOn, revFreeze, revSize, revDark, revDuck, revMix,
         compOn, squeeze, attack, release, pump, pumpRate, compMix,
         input, width, mixAll, output, order, count };

const std::vector<Param> params {
    { "driveOn", "Drive On", "ON", 0, 1, 0, 0, "", onOff }, { "driveType", "Drive Type", "TYPE", 0, 2, 0, 0, "", { "Tape", "Tube", "Fuzz" } },
    { "drive", "Drive", "DRIVE", 0, 1, 0.35f }, { "driveTone", "Drive Tone", "TONE", 0, 1, 0.5f }, { "crush", "Crush", "CRUSH", 0, 1, 0 }, { "driveMix", "Drive Mix", "MIX", 0, 1, 1 },
    { "filterOn", "Filter On", "ON", 0, 1, 0, 0, "", onOff }, { "filterType", "Filter Type", "TYPE", 0, 2, 0, 0, "", { "Low pass", "Band pass", "High pass" } },
    { "cutoff", "Cutoff", "CUTOFF", 30, 20000, 4000, 1000, "Hz" }, { "reso", "Resonance", "RESONANCE", 0, 1, 0.2f }, { "move", "Move", "MOVE", 0, 1, 0 }, { "moveRate", "Move Rate", "MOVE RATE", 0, 7, 3, 0, "", sweeps },
    { "modOn", "Chorus On", "ON", 0, 1, 0, 0, "", onOff }, { "modType", "Chorus Type", "TYPE", 0, 2, 0, 0, "", { "Chorus", "Flanger", "Phaser" } },
    { "modRate", "Chorus Rate", "RATE", 0.02f, 8, 0.5f, 0.7f, "Hz" }, { "modDepth", "Chorus Depth", "DEPTH", 0, 1, 0.5f }, { "modFb", "Chorus Feedback", "FEEDBACK", 0, 0.95f, 0.2f }, { "modMix", "Chorus Mix", "MIX", 0, 1, 0.5f },
    { "echoOn", "Echo On", "ON", 0, 1, 0, 0, "", onOff }, { "echoTime", "Echo Time", "TIME", 0, 9, 4, 0, "", times }, { "echoPing", "Ping-Pong", "PING", 0, 1, 1, 0, "", onOff },
    { "echoFb", "Echo Feedback", "FEEDBACK", 0, 1.05f, 0.45f }, { "echoTone", "Echo Dark", "DARK", 0, 1, 0.4f }, { "echoWow", "Echo Wow", "WOW", 0, 1, 0.2f }, { "echoMix", "Echo Mix", "MIX", 0, 1, 0.3f },
    { "revOn", "Reverb On", "ON", 0, 1, 0, 0, "", onOff }, { "revFreeze", "Freeze", "FREEZE", 0, 1, 0, 0, "", onOff },
    { "revSize", "Reverb Size", "SIZE", 0, 1, 0.5f }, { "revDark", "Reverb Dark", "DARK", 0, 1, 0.4f }, { "revDuck", "Reverb Duck", "DUCK", 0, 1, 0 }, { "revMix", "Reverb Mix", "MIX", 0, 1, 0.3f },
    { "compOn", "Compressor On", "ON", 0, 1, 0, 0, "", onOff }, { "squeeze", "Squeeze", "SQUEEZE", 0, 1, 0.4f }, { "attack", "Attack", "ATTACK", 0.1f, 80, 10, 10, "ms" }, { "release", "Release", "RELEASE", 20, 1000, 150, 150, "ms" },
    { "pump", "Pump", "PUMP", 0, 1, 0 }, { "pumpRate", "Pump Rate", "PUMP RATE", 0, 3, 0, 0, "", { "1/4", "1/8", "1/2", "3/16" } }, { "compMix", "Compressor Mix", "MIX", 0, 1, 1 },
    { "input", "Input", "INPUT", -24, 24, 0, 0, "dB" }, { "width", "Width", "WIDTH", 0, 2, 1 }, { "mix", "Mix", "MIX", 0, 1, 1 }, { "output", "Output", "OUTPUT", -24, 24, 0, 0, "dB" },
    { "order", "Order", "ORDER", 0, 3, 0, 0, "", { "Drive first", "Comp first", "Space first", "Chorus first" } } };

class Box : public Engine
{
public:
    void prepare (double sampleRate) override
    {
        sr = sampleRate;
        for (auto& s : on) s.prepare (sr, 8.0f);
        for (auto& s : sm) s.prepare (sr, 15.0f);
        for (auto& s : knob) s.prepare (sr, 15.0f);
        for (int c = 0; c < 2; ++c)
        {
            sat[c] = {}; dc[c] = {}; tone[c] = {}; filt[c].reset(); line[c].prepare ((int) (0.05 * sr)); hold[c] = 0; fbk[c] = 0; bump[c] = {}; bump[c].set (sr, 90.0f);
            for (auto& s : ap[c]) s = 0;
        }
        echo.prepare (sr); room.prepare (sr);
        env = 0; holdPhase = 1; lfo = 0; duck = 0; pumpSmooth = {}; pumpSmooth.set (sr, 90.0f); freePpq = 0; cut = 0;
        for (auto& v : view) v = 0.0f;
    }

    void process (float* L, float* R, int n, const juce::MidiBuffer&, const Transport& t, const float* v) override
    {
        const double step = t.bpm / 60.0 / sr;
        double pos = t.playing ? t.ppq : freePpq;
        static constexpr int orders[4][6] { { 0, 1, 2, 3, 4, 5 }, { 5, 0, 1, 2, 3, 4 }, { 3, 4, 0, 1, 2, 5 }, { 2, 0, 1, 3, 4, 5 } };
        const int* ord = orders[(int) v[order]];
        static constexpr int flags[] { driveOn, filterOn, modOn, echoOn, revOn, compOn };
        echo.set ((float) (timeBeats[(int) v[echoTime]] / (t.bpm / 60.0)), v[echoFb], v[echoTone], v[echoWow], v[echoPing]);
        room.set (v[revSize], v[revDark], v[revFreeze] > 0.5f);
        auto snap = [] (float x, float to, float tol) { return std::abs (x - to) < tol ? to : x; };        // mittlägen är exakta
        const float ga = dbToGain (snap (v[input], 0, 0.01f)), go = dbToGain (snap (v[output], 0, 0.01f)), wide = snap (v[width], 1, 0.001f), blend = snap (v[mixAll], 1, 0.001f);
        float worst = 0;
        for (int i = 0; i < n; ++i, pos += step)
        {
            if ((i & 15) == 0) control (v, pos);
            const float inG = sm[0] (ga), outG = sm[1] (go), wd = sm[2] (wide), mx = sm[3] (blend);
            const float dryL = std::isfinite (L[i]) ? L[i] : 0.0f, dryR = std::isfinite (R[i]) ? R[i] : 0.0f;    // ett trasigt sampel från en annan plugin ska inte fastna i ekot
            float x[2] { dryL, dryR };
            bool touched = inG != 1.0f || outG != 1.0f || wd != 1.0f;
            if (inG != 1.0f) { x[0] *= inG; x[1] *= inG; }
            for (int k = 0; k < 6; ++k)
            {
                const int m = ord[k];
                const float a = on[m] (v[flags[m]]);
                if (a == 0.0f)
                {
                    if (awake[m]) sleep (m);
                    if (m == 2) for (int c = 0; c < 2; ++c) line[c].write (x[c]);        // redan full när den slås på: inget hopp
                    continue;
                }
                awake[m] = touched = true;
                float y[2] { x[0], x[1] };
                switch (m)
                {
                    case 0: doDrive (y, v); break;
                    case 1: doFilter (y, v); break;
                    case 2: doMod (y, v); break;
                    case 3: doEcho (y, v); break;
                    case 4: doRoom (y, v); break;
                    default: doComp (y, v, pos, t.playing); worst = std::max (worst, reduction); break;
                }
                for (int c = 0; c < 2; ++c) x[c] = a == 1.0f ? y[c] : mix (x[c], y[c], a);
            }
            if (wd != 1.0f) { const float m = (x[0] + x[1]) * 0.5f, s = (x[0] - x[1]) * 0.5f * wd; x[0] = m + s; x[1] = m - s; }
            if (mx != 1.0f) { x[0] = mix (dryL, x[0], mx); x[1] = mix (dryR, x[1], mx); }
            if (outG != 1.0f) { x[0] *= outG; x[1] *= outG; }
            for (int c = 0; c < 2; ++c) if (! std::isfinite (x[c])) { x[c] = 0; bad = true; }          // före skyddet nedan: det gör NaN till en siffra
            if (touched) for (float& y : x) y = clamp (y, -4.0f, 4.0f);              // skydd för öron och högtalare, +12 dB över full nivå
            L[i] = x[0]; R[i] = x[1];
        }
        if (bad) { bad = false; prepare (sr); }
        freePpq = t.playing ? pos : std::fmod (pos, 4096.0);
        view[0] = clamp (worst / 18.0f, 0.0f, 1.0f);
    }
    juce::String readout() override
    {
        static const char* nm[] { "DRIVE", "FILTER", "CHORUS", "ECHO", "REVERB", "COMP" };
        juce::StringArray s;
        for (int i = 0; i < 6; ++i) if (view[(size_t) (2 + i)].load() > 0.5f) s.add (nm[i]);
        return s.isEmpty() ? juce::String ("ALL OFF - CLEAN SIGNAL") : s.joinIntoString (" ");
    }

private:
    double sr = 48000, freePpq = 0;
    Smooth on[6], sm[4], knob[5];   // knob: drive, drivens, chorusens, ekots och rummets blandning (inga knäppar när de vrids)
    bool awake[6] {}, bad = false;
    Tanh sat[2]; DcBlock dc[2]; OnePole tone[2], bump[2]; float hold[2] {}, holdPhase = 1;
    Svf filt[2]; float cut = 0;
    Delay line[2]; float fbk[2] {}, lfo = 0, ap[2][6] {};
    TapeEcho echo; Room room; float duck = 0;
    float env = 0, reduction = 0, atkK = 0.1f, relK = 0.1f, threshold = 0, slope = 0, makeup = 1; OnePole pumpSmooth;

    void sleep (int m)          // avstängd effekt glömmer sin svans, så att den inte hoppar fram senare
    {
        awake[m] = false;
        if (m == 0) knob[0].first = knob[1].first = true;
        if (m >= 2 && m <= 4) knob[m].first = true;
        if (m == 3) echo.prepare (sr);
        if (m == 4) room.prepare (sr);
        if (m == 2) for (int c = 0; c < 2; ++c) { fbk[c] = 0; for (auto& s : ap[c]) s = 0; }
        if (m == 1) for (auto& f : filt) f.reset();
        if (m == 5) env = 0;
    }
    void control (const float* v, double pos)
    {
        for (int i = 0; i < 6; ++i) view[(size_t) (2 + i)] = v[i == 0 ? driveOn : i == 1 ? filterOn : i == 2 ? modOn : i == 3 ? echoOn : i == 4 ? revOn : compOn];
        const double ph = pos / sweepBeats[(int) v[moveRate]];
        const float sweep = -std::cos (2.0f * pi * (float) (ph - std::floor (ph)));            // börjar nere
        const float target = std::log2 (v[cutoff]) + sweep * v[move] * 3.0f;
        cut = cut == 0.0f ? target : cut + (target - cut) * 0.12f;
        for (auto& f : filt) f.set (sr, clamp (std::pow (2.0f, cut), 25.0f, 20000.0f), v[reso]);
        const float tn = v[driveTone];
        for (auto& f : tone) f.set (sr, tn < 0.5f ? 600.0f * std::pow (33.0f, tn * 2.0f) : 20.0f * std::pow (30.0f, tn * 2.0f - 1.0f));
        atkK = 1.0f - std::exp (-1.0f / (float) (sr * v[attack] * 0.001)); relK = 1.0f - std::exp (-1.0f / (float) (sr * v[release] * 0.001));
        threshold = -4.0f - 32.0f * v[squeeze]; slope = 1.0f - 1.0f / (1.2f + 8.0f * v[squeeze]);
        makeup = dbToGain (-threshold * slope * 0.42f);
    }
    void doDrive (float* x, const float* v)
    {
        const float d = knob[0] (v[drive]), dm = knob[1] (v[driveMix]), g = std::pow (10.0f, d * (v[driveType] > 1.5f ? 2.3f : 1.6f));
        const int ty = (int) v[driveType];
        const float level = ty == 0 ? std::pow (g, -0.62f) : ty == 1 ? std::pow (g, -0.66f) : std::pow (g, -0.8f) * 0.9f;
        holdPhase += ty >= 0 ? 1.0f - v[crush] * 0.965f * (0.4f + 0.6f * v[crush]) : 1.0f;
        const bool take = holdPhase >= 1.0f; if (take) holdPhase -= 1.0f;
        for (int c = 0; c < 2; ++c)
        {
            float y = x[c];
            if (ty == 0) { y += bump[c].lp (y) * 0.35f * d; y = sat[c] (y * g) * level * 1.05f; }
            else if (ty == 1) { const float b = 0.35f * d; y = dc[c] (sat[c] (y * g + b) - std::tanh (b)) * level * 1.1f; }
            else { const float s = sat[c] (y * g * 1.6f); y = dc[c] (clamp (s * 1.5f + 0.12f * s * s, -0.85f, 1.0f)) * level * 1.35f; }
            const float l = tone[c].lp (y);
            y = v[driveTone] < 0.499f ? l : v[driveTone] > 0.501f ? y - l : y;
            if (v[crush] > 0.001f)
            {
                const float q = std::pow (2.0f, 15.0f - 11.0f * v[crush]);
                if (take) hold[c] = std::round (y * q) / q;
                y = hold[c];
            }
            x[c] = mix (x[c], y, dm);
        }
    }
    void doFilter (float* x, const float* v)
    {
        const int ty = (int) v[filterType];
        for (int c = 0; c < 2; ++c) { filt[c] (x[c]); const float y = ty == 0 ? filt[c].lp : ty == 1 ? filt[c].bp * (0.4f + filt[c].k * 0.6f) : filt[c].hp; x[c] = std::abs (y) < 1.0f ? y : std::copysign (1.0f + std::tanh (std::abs (y) - 1.0f), y); }
    }
    void doMod (float* x, const float* v)
    {
        lfo += v[modRate] / (float) sr; if (lfo >= 1.0f) lfo -= 1.0f;
        const int ty = (int) v[modType];
        const float mm = knob[2] (v[modMix]), fb = ty == 0 ? std::min (0.8f, v[modFb]) : v[modFb];     // chorusen summerar två ekon: över 0,8 växer slingan av sig själv
        for (int c = 0; c < 2; ++c)
        {
            const float p = 2.0f * pi * (lfo + (c ? 0.25f : 0.0f)), s = std::sin (p);
            float y;
            if (ty == 2)
            {
                const float f = 200.0f * std::pow (2.0f, (s * 0.5f + 0.5f) * v[modDepth] * 5.0f), g = std::tan (pi * std::min (0.45f, f / (float) sr)), a = (g - 1.0f) / (g + 1.0f);
                y = x[c] + fbk[c] * v[modFb] * 0.9f;
                for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; }
                fbk[c] = std::tanh (y);
                x[c] = mix (x[c], y, mm);                       // hälften av varje = djupast
            }
            else
            {
                const float base = ty == 0 ? 0.011f : 0.0032f, swing = ty == 0 ? 0.0048f : 0.0029f;
                line[c].write (std::tanh ((x[c] + fbk[c] * fb) * 0.8f) * 1.25f);
                y = line[c].read ((base + swing * v[modDepth] * s) * (float) sr);
                if (ty == 0) y = 0.62f * (y + line[c].read ((base * 1.55f + swing * v[modDepth] * std::sin (p * 1.0f + 2.1f)) * (float) sr));
                fbk[c] = y;
                x[c] = ty == 0 ? x[c] * (1.0f - 0.4f * mm) + y * mm : mix (x[c], y, mm);
            }
        }
    }
    void doEcho (float* x, const float* v)
    {
        float l, r; echo (x[0], x[1], l, r);
        const float m = knob[3] (v[echoMix]), dry = std::min (1.0f, 2.0f - 2.0f * m), wet = std::min (1.0f, 2.0f * m);
        x[0] = x[0] * dry + l * wet; x[1] = x[1] * dry + r * wet;
    }
    void doRoom (float* x, const float* v)
    {
        float l, r; room (x[0], x[1], l, r);
        const float p = std::max (std::abs (x[0]), std::abs (x[1]));
        duck += (p - duck) * (p > duck ? 0.01f : 0.00012f);
        const float d = 1.0f / (1.0f + v[revDuck] * duck * 14.0f), m = knob[4] (v[revMix]), dry = std::min (1.0f, 2.0f - 2.0f * m), wet = std::min (1.0f, 2.0f * m) * 1.2f * d;
        x[0] = x[0] * dry + l * wet; x[1] = x[1] * dry + r * wet;
    }
    void doComp (float* x, const float* v, double pos, bool)
    {
        const float p = std::max (std::abs (x[0]), std::abs (x[1]));
        const float over = std::max (0.0f, 20.0f * std::log10 (p + 1.0e-6f) - threshold) * slope;
        env += (over - env) * (over > env ? atkK : relK);
        const double ph = pos / pumpBeats[(int) v[pumpRate]];
        const float f = (float) (ph - std::floor (ph)), dip = (1.0f - f) * (1.0f - f);
        const float pg = 1.0f - v[pump] * pumpSmooth.lp (dip) * 0.98f;
        const float g = dbToGain (-env) * (1.0f + (makeup - 1.0f) * std::min (1.0f, v[squeeze] * 4.0f));
        reduction = env + (v[pump] > 0.001f ? -20.0f * std::log10 (std::max (0.02f, pg)) : 0.0f);
        for (int c = 0; c < 2; ++c) x[c] = mix (x[c], x[c] * g, v[compMix]) * pg;
    }
};

#include "Presets.inc"
} // namespace

const Product& product()
{
    static const Product p = []
    {
        Product q {};
        q.name = "FX-1"; q.subtitle = "SIX EFFECTS IN ONE BOX"; q.version = LAB_VERSION; q.treeType = "FX1"; q.extension = ".fx1";
        q.isSynth = false; q.width = 1000; q.height = 634;
        const juce::Colour key { 0xff2b2f33 }, keyInk { 0xffece7da };
        q.texture = look::Texture::powder;       q.lacquer = { juce::Colour (0xff3b454f), juce::Colour (0xffe6e2d6), key, keyInk, 0.12f, 0.2f, 0.3f, 0.4f, 0.6f };
        q.boltedTexture = look::Texture::enamel; q.brushed = false;
        q.bolted = { juce::Colour (0xffc9c0a6), juce::Colour (0xff1d1b17), key, keyInk, 0.2f, 0.16f, 0.25f, 0.5f, 0.55f };
        q.knob = Knob::collar; q.darkScrews = false;
        q.params = params; q.presets = presets;
        q.keepOnPreset = { "input" };
        q.strips = { { "reduction", 0 } };
        using K = Kind;
        const float x[] { 24, 283, 542 }, y1 = 68, y2 = 342, w = 251, h = 264;
        q.modules = {
            { "DRIVE",  { x[0], y1, w, h }, 1, { { { "driveType", K::choice, 1.5f }, { "driveOn", K::lamp } }, { { "drive" }, { "driveTone" } }, { { "crush" }, { "driveMix" } } } },
            { "FILTER", { x[1], y1, w, h }, 2, { { { "filterType", K::choice, 1.5f }, { "filterOn", K::lamp } }, { { "cutoff", K::silver }, { "reso", K::silver } }, { { "move" }, { "moveRate", K::choice } } } },
            { "CHORUS", { x[2], y1, w, h }, 1, { { { "modType", K::choice, 1.5f }, { "modOn", K::lamp } }, { { "modRate" }, { "modDepth" } }, { { "modFb" }, { "modMix" } } } },
            { "ECHO",   { x[0], y2, w, h }, 1, { { { "echoTime", K::choice, 1.2f }, { "echoPing", K::lamp }, { "echoOn", K::lamp } }, { { "echoFb" }, { "echoTone" } }, { { "echoWow" }, { "echoMix" } } } },
            { "REVERB", { x[1], y2, w, h }, 1, { { { "revFreeze", K::lamp, 1.2f }, { "revOn", K::lamp } }, { { "revSize" }, { "revDark" } }, { { "revDuck" }, { "revMix" } } } },
            { "COMP",   { x[2], y2, w, h }, 2, { { { "pumpRate", K::choice, 1.5f }, { "compOn", K::lamp } }, { { "reduction", K::strip } }, { { "squeeze" }, { "attack" }, { "release" } }, { { "pump" }, { "compMix" } } } },
            { "MASTER", { 806, y1, 170, 538 }, 3, { { { "order", K::choice } }, { { "mix", K::big } }, { { "output", K::big } }, { { "input" }, { "width" } } } } };
        q.makeEngine = [] { return std::make_unique<Box>(); };
        return q;
    }();
    return p;
}
} // namespace ijoli::lab
