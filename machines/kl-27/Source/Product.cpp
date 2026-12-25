// KL-27 – slagen metall. Fysisk modell: klubba, brus eller stråke sätter fart på 30 svängningar per ton, vars inbördes
// förhållanden glider mellan sträng, stav, plåt, klocka, skinn och rör. Två händer spelar ackordet du håller i olika långa mönster.
#include "kit/SynthBase.h"

namespace ijoli::lab
{
namespace
{
using namespace dsp2;
const Choices onOff { "Off", "On" };
const Choices rates { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "3/16", "1/2" };
constexpr double rateBeats[] { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.75, 2.0 };
const Choices times { "1/16", "1/8T", "1/8", "3/16", "1/4", "5/16", "3/8", "1/2", "3/4" };
constexpr double timeBeats[] { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0 };

enum P { hard, noise, bow, pos, stretch, damp, beat, ring, cutoff, reso, drive, width,
         lSteps, lHits, lRot, lRate, lLevel, rSteps, rHits, rRot, rRate, rLevel, rOct,
         play, latch, swing, chance, accent, seed, echo, echoTime, echoFb, reverb, size, arrForm, dragBars, material, decay, vol, count };

const std::vector<Param> params {
    { "hard", "Hardness", "HARDNESS", 0, 1, 0.5f }, { "noise", "Noise", "NOISE", 0, 1, 0.1f }, { "bow", "Bow", "BOW", 0, 1, 0 }, { "pos", "Position", "POSITION", 0.02f, 0.5f, 0.23f },
    { "stretch", "Stretch", "STRETCH", -1, 1, 0 }, { "damp", "Damping", "DAMPING", 0, 1, 0.4f }, { "beat", "Beating", "BEATING", 0, 1, 0.2f }, { "ring", "Ring", "RING", 0, 1, 0.7f },
    { "cutoff", "Cutoff", "CUTOFF", 80, 20000, 20000, 1500, "Hz" }, { "reso", "Resonance", "RESONANCE", 0, 1, 0 }, { "drive", "Drive", "DRIVE", 0, 1, 0 }, { "width", "Width", "WIDTH", 0, 1, 0.6f },
    { "lSteps", "Left Steps", "STEPS", 2, 32, 16, 0, "#" }, { "lHits", "Left Hits", "HITS", 0, 32, 5, 0, "#" }, { "lRot", "Left Rotate", "ROTATE", 0, 31, 0, 0, "#" },
    { "lRate", "Left Rate", "RATE", 0, 7, 3, 0, "", rates }, { "lLevel", "Left Level", "LEVEL", 0, 1, 0.8f },
    { "rSteps", "Right Steps", "STEPS", 2, 32, 12, 0, "#" }, { "rHits", "Right Hits", "HITS", 0, 32, 5, 0, "#" }, { "rRot", "Right Rotate", "ROTATE", 0, 31, 2, 0, "#" },
    { "rRate", "Right Rate", "RATE", 0, 7, 3, 0, "", rates }, { "rLevel", "Right Level", "LEVEL", 0, 1, 0.6f }, { "rOct", "Right Octave", "OCTAVE", 0, 2, 1, 0, "#" },
    { "play", "Hands", "HANDS", 0, 1, 1, 0, "", onOff }, { "latch", "Latch", "LATCH", 0, 1, 0, 0, "", onOff }, { "swing", "Swing", "SWING", 0, 1, 0 },
    { "chance", "Chance", "CHANCE", 0, 1, 1 }, { "accent", "Accent", "ACCENT", 0, 1, 0.5f }, { "seed", "Seed", "SEED", 1, 99, 7, 0, "#" },
    { "echo", "Echo", "ECHO", 0, 1, 0.15f }, { "echoTime", "Echo Time", "TIME", 0, 8, 3, 0, "", times }, { "echoFb", "Echo Feedback", "FEEDBACK", 0, 0.95f, 0.4f },
    { "reverb", "Reverb", "REVERB", 0, 1, 0.25f }, { "size", "Size", "SIZE", 0, 1, 0.5f },
    { "arrForm", "Song Form", "SONG FORM", 0, 4, 0, 0, "", { "Off", "Classic", "Long break", "Hypnotic", "Short" } },
    { "dragBars", "Drag Length", "LENGTH", 0, 6, 0, 0, "", { "DAW loop", "4 bars", "8 bars", "16 bars", "32 bars", "64 bars", "128 bars" } },
    { "material", "Material", "MATERIAL", 0, 5, 2, 0, "x" }, { "decay", "Decay", "DECAY", 0.05f, 20, 2, 2, "s" }, { "vol", "Volume", "VOLUME", 0, 1, 0.7f } };

constexpr int kModes = 30, kVoices = 12;

// Svängningarnas förhållande till grundtonen för varje material.
struct Tables
{
    float ratio[6][kModes] {}, gain[6][kModes] {};
    Tables()
    {
        const float bell[] { 1, 0.5f, 1.2f, 1.5f, 2, 2.51f, 2.66f, 3.01f, 4.1f, 5.43f, 6.8f, 8.21f, 9.3f, 10.7f, 12.1f, 13.7f, 15.2f, 16.9f, 18.5f, 20.3f, 22.0f, 23.9f, 25.7f, 27.6f, 29.5f, 31.5f, 33.6f, 35.8f, 38.0f, 40.2f };
        const float skin[] { 1, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 3.6f, 3.652f, 4.06f, 4.154f, 4.601f, 4.61f, 4.832f, 4.903f, 5.084f, 5.131f, 5.412f, 5.54f, 5.553f, 5.651f, 5.976f, 6.153f, 6.163f, 6.208f, 6.482f, 6.669f, 6.746f, 6.848f };
        std::vector<float> plate;
        for (int m = 1; m < 10; ++m) for (int n = 1; n < 10; ++n) plate.push_back (((float) (m * m) + 1.47f * (float) (n * n)) / 2.47f);
        std::sort (plate.begin(), plate.end());
        for (int k = 0; k < kModes; ++k)
        {
            const float n = (float) (k + 1);
            ratio[0][k] = n;
            ratio[1][k] = std::pow ((2.0f * n + 1.0f) / 3.0f, 2.0f);
            ratio[2][k] = plate[(size_t) k];
            ratio[3][k] = bell[k]; ratio[4][k] = skin[k];
            ratio[5][k] = 2.0f * n - 1.0f;
            gain[0][k] = std::pow (n, -0.75f); gain[1][k] = std::pow (n, -0.9f); gain[2][k] = std::pow (n, -0.35f);
            gain[3][k] = k == 1 ? 0.55f : std::pow (n, -0.5f); gain[4][k] = std::pow (n, -0.8f); gain[5][k] = std::pow (n, -0.9f);
        }
    }
};
const Tables& tables() { static const Tables t; return t; }

struct Voice
{
    int note = -1; bool gate = false; int64_t born = 0; float level = 0, vel = 0;
    float f0 = 220, fine = 1;
    float y1[2][kModes] {}, y2[2][kModes] {}, b1[2][kModes] {}, b2[kModes] {}, g[2][kModes] {};
    int active = 0;
    int pulse = 0, pulseLen = 1; float pulseAmp = 0, burst = 0, burstK = 0, bowEnv = 0; OnePole nlp, blp;
};

class Klang : public SynthEngine
{
public:
    juce::String readoutRight() override
    {
        static const char* n[] { "STRING", "BAR", "PLATE", "BELL", "SKIN", "TUBE" };
        const float m = view[4].load();
        const int a = juce::jlimit (0, 5, juce::roundToInt (m));
        const int b = juce::jlimit (0, 5, (float) a < m ? a + 1 : a - 1);
        return std::abs (m - (float) a) < 0.12f ? juce::String (n[a]) : juce::String (n[std::min (a, b)]) + "/" + n[std::max (a, b)];
    }
protected:
    void prepareSound() override
    {
        for (auto& v : voices) v = {};
        echoLine.prepare (sr); room.prepare (sr); guard.prepare (sr);
        for (auto& s : sm) s.prepare (sr, 15.0f);
        for (int c = 0; c < 2; ++c) { filt[c].reset(); dc[c] = {}; sat[c] = {}; }
        rng = Rng { 5 }; sustain = false; clock = 0; tick = 0; cut = 20000; res = 0;
    }
    void silence() override { for (auto& v : voices) { std::fill (&v.y1[0][0], &v.y1[0][0] + 2 * kModes, 0.0f); std::fill (&v.y2[0][0], &v.y2[0][0] + 2 * kModes, 0.0f); v.bowEnv = 0; v.level = 0; } }
    void pedal (bool d) override { sustain = d; }
    bool patternEnabled (const float* v) const override { return v[play] > 0.5f; }
    bool latchEnabled (const float* v) const override { return v[latch] > 0.5f; }
    int tracks() const override { return 2; }
    juce::String trackName (int k) const override { return k == 0 ? "KL-27 Left" : "KL-27 Right"; }

    void beginBlock (const float* v) override
    {
        echoLine.set ((float) (timeBeats[(int) v[echoTime]] * 60.0 / tp.bpm), v[echoFb], 0.4f, 0.25f, 0.5f);
        room.set (v[size], 0.35f, false);
        view[4] = v[material];
    }

    // Räknar om svängningarna: anropas vid anslag och med jämna mellanrum så att rattarna hörs direkt.
    void tune (Voice& o, const float* v, bool strike)
    {
        const auto& t = tables();
        const float m = clamp (v[material], 0.0f, 5.0f);
        const int a = std::min (4, (int) m); const float fr = m - (float) a;
        const float release = o.gate || sustain ? 1.0f : mix (0.04f, 1.0f, v[ring] * v[ring]);
        const float key = std::pow (220.0f / o.f0, 0.35f);
        o.active = kModes;
        for (int k = 0; k < kModes; ++k)
        {
            float r = t.ratio[a][k] * std::pow (t.ratio[a + 1][k] / t.ratio[a][k], fr);
            r = r > 1.0f ? std::pow (r, 1.0f + v[stretch] * 0.3f) : r;
            const float f = o.f0 * r;
            float amp = mix (t.gain[a][k], t.gain[a + 1][k], fr);
            if (f > (float) sr * 0.45f || f < 16.0f) amp = 0;
            const float t60 = std::max (0.01f, v[decay] * key * release / (1.0f + v[damp] * v[damp] * 6.0f * std::max (0.0f, r - 1.0f)));
            const float R = std::exp (-6.9078f / (t60 * (float) sr));
            o.b2[k] = -R * R;
            const float split = v[beat] * v[beat] * (0.6f + 1.9f * hash01 (k, 3, 1));      // Hz mellan vänster och höger: svävning
            const float where = std::abs (std::sin (pi * (float) (k + 1) * v[pos]));
            const float pan = v[width] * (hash01 (k, o.note, 5) - 0.5f);
            for (int c = 0; c < 2; ++c)
            {
                const float w = 2.0f * pi * std::min (f + (c ? split : -split) * 0.5f, (float) sr * 0.46f) / (float) sr;
                o.b1[c][k] = 2.0f * R * std::cos (w);
                if (strike) o.g[c][k] = amp * (0.15f + 0.85f * where) * std::sin (w) * (1.0f + (c ? pan : -pan) * 1.6f);
            }
        }
    }
    void soundOn (int note, float vel, const float* v) override
    {
        Voice* o = nullptr;
        for (auto& x : voices) if (x.note == note) o = &x;                 // samma ton: slå på det som redan klingar
        const bool fresh = o == nullptr;
        if (fresh)
        {
            o = &voices[0];
            for (auto& x : voices) if (x.note < 0) { o = &x; break; } else if (x.level * (x.gate ? 4.0f : 1.0f) < o->level * (o->gate ? 4.0f : 1.0f)) o = &x;
            *o = {};
            o->note = note;
        }
        o->gate = true; o->born = clock; o->vel = vel;
        o->f0 = 440.0f * std::pow (2.0f, (float) (note - 69) / 12.0f);
        const float h = clamp (v[hard] + (vel - 0.7f) * 0.35f, 0.0f, 1.0f);
        o->pulseLen = std::max (2, (int) (sr * 0.009 * std::pow (0.012f, h)));
        o->pulse = o->pulseLen;
        const float even = 1.0f / std::sqrt (1.0f + v[decay] * 0.35f);                // långa klanger byggs på: lägre anslag, samma styrka
        o->pulseAmp = even * vel * vel * 2.0f / (float) o->pulseLen * (0.75f + h * 0.75f);
        o->burst = even * v[noise] * v[noise] * vel * 0.22f;
        o->burstK = std::exp (-1.0f / (float) (sr * (0.004 + 0.03 * (1.0 - h))));
        o->nlp.set (sr, 700.0f * std::pow (22.0f, h));
        o->blp.set (sr, std::min (9000.0f, o->f0 * (3.0f + 9.0f * h)));
        tune (*o, v, true);
        o->level = std::max (o->level, 0.5f);
    }
    void soundOff (int note) override { for (auto& x : voices) if (x.note == note) x.gate = false; }

    void render (float* L, float* R, int n, const float* v, double) override
    {
        float bl[32], br[32];
        std::fill (bl, bl + n, 0.0f); std::fill (br, br + n, 0.0f);
        const bool retune = (tick++ & 1) == 0;
        for (auto& o : voices)
        {
            if (o.note < 0) continue;
            if (retune) tune (o, v, false);
            float ex[32];
            const float bowTo = o.gate ? v[bow] * v[bow] * o.vel * 0.045f / std::sqrt (1.0f + v[decay] * 2.0f) : 0.0f, bk = 1.0f - std::exp (-1.0f / (float) (sr * 0.12));
            for (int i = 0; i < n; ++i)
            {
                float x = 0;
                if (o.pulse > 0) { const float p = (float) o.pulse / (float) o.pulseLen; x = o.pulseAmp * (0.5f - 0.5f * std::cos (2.0f * pi * p)); --o.pulse; }
                if (o.burst > 1.0e-6f) { x += o.nlp.lp (rng.bi()) * o.burst; o.burst *= o.burstK; }
                o.bowEnv += (bowTo - o.bowEnv) * bk;
                if (o.bowEnv > 1.0e-6f) x += o.blp.lp (rng.bi()) * o.bowEnv;
                ex[i] = x;
            }
            float peak = 0;
            for (int c = 0; c < 2; ++c)
            {
                float* out = c ? br : bl;
                for (int k = 0; k < kModes; ++k)
                {
                    const float g = o.g[c][k];
                    if (g == 0.0f) continue;
                    float a = o.y1[c][k], b = o.y2[c][k];
                    const float b1 = o.b1[c][k], b2 = o.b2[k];
                    for (int i = 0; i < n; ++i) { const float y = b1 * a + b2 * b + g * ex[i]; b = a; a = y; out[i] += y; }
                    o.y1[c][k] = a; o.y2[c][k] = b;
                    peak = std::max (peak, std::abs (a) + std::abs (b));
                }
            }
            o.level = std::max (peak, o.level * 0.9f);
            if (o.level < 2.0e-5f && o.pulse == 0 && o.bowEnv < 1.0e-5f && ! (o.gate && v[bow] > 0)) o.note = -1;
        }
        const float ct = v[cutoff], rt = v[reso];
        cut += (ct - cut) * 0.2f; res += (rt - res) * 0.2f;
        const bool open = cut > 19500.0f && res < 0.001f;
        for (auto& f : filt) f.set (sr, cut, res);
        for (int i = 0; i < n; ++i)
        {
            const float dr = sm[0] (v[drive]), e = sm[1] (v[echo]), rv = sm[2] (v[reverb]), vo = sm[3] (v[vol]);
            float x[2] { bl[i], br[i] };
            const float pre = 1.0f + dr * dr * 14.0f, post = 1.0f / (1.0f + dr * 2.2f);
            for (int c = 0; c < 2; ++c)
            {
                const float f = filt[c] (x[c]);
                if (! open) x[c] = f;
                const float s = sat[c] (x[c] * pre) * post;
                x[c] = mix (x[c], s, std::min (1.0f, dr * 6.0f));
            }
            float el, er, rl, rr;
            echoLine (x[0] * e, x[1] * e, el, er);
            room ((x[0] + el * 0.4f) * rv, (x[1] + er * 0.4f) * rv, rl, rr);
            float l = dc[0] ((x[0] + el + rl * 1.3f) * vo * vo * 1.6f), r = dc[1] ((x[1] + er + rr * 1.3f) * vo * vo * 1.6f);
            for (float* q : { &l, &r }) if (std::abs (*q) > 0.45f) *q = std::copysign (0.45f + 0.42f * std::tanh ((std::abs (*q) - 0.45f) / 0.42f), *q);     // rundar de hårdaste anslagen
            guard (l, r);
            L[i] = l; R[i] = r;
        }
        clock += n;
    }

    // Vänster hand spelar ackordets nedre halva, höger den övre. Allt räknas ur positionen i låten.
    void pattern (double from, double to, const float* v, const Held& h, const Transport& t, std::vector<Hit>& out) const override
    {
        const int half = std::max (1, (h.count + 1) / 2);
        for (int hand = 0; hand < 2; ++hand)
        {
            const int o = hand == 0 ? lSteps : rSteps;
            const int steps = (int) v[o], hits = std::min ((int) v[o + 1], steps), rot = (int) v[o + 2];
            const double len = rateBeats[(int) v[o + 3]];
            if (hits <= 0 || v[o + 4] < 0.001f) continue;
            const double sw = v[swing] * 0.55 * len;
            for (int s = (int) std::floor ((from - sw) / len) - 1; s * len < to; ++s)
            {
                const double at = s * len + ((s & 1) ? sw : 0.0);
                if (at < from || at >= to || ! euclid (s, steps, hits, rot)) continue;
                float odds = v[chance], loud = 1.0f;
                if (t.playing && v[arrForm] > 0.5f)
                {
                    const auto sec = arr::sectionAt ((int) v[arrForm], at, t.arrStart, t.arrEnd, t.barPpq);
                    using arr::Part;
                    const float p = (float) sec.progress;
                    switch (sec.part)
                    {
                        case Part::intro:     if (hand == 1) continue; odds *= 0.4f + 0.6f * p; loud = 0.6f + 0.3f * p; break;
                        case Part::build:     if (hand == 1) odds *= p; break;
                        case Part::breakdown: odds *= hand == 0 ? 0.2f : 0.45f; loud = 0.65f; break;
                        case Part::buildup:   odds *= 0.35f + 0.65f * p; loud = 0.6f + 0.4f * p; break;
                        case Part::outro:     odds *= hand == 1 ? 1.0f - p : 1.0f - 0.6f * p; loud = 1.0f - 0.4f * p; break;
                        default: break;
                    }
                }
                const int sd = (int) v[seed] + hand * 131;
                if (hash01 (s, sd, 1) >= odds) continue;
                const int n = hitsBefore (s, steps, hits, rot);
                int note;
                if (hand == 0) note = h.notes[((n % half) + half) % half];
                else { const int m = std::max (1, h.count - half); const int base = h.count > half ? half : 0; const int i = ((n % (m * 2)) + m * 2) % (m * 2); note = h.notes[base + (i < m ? i : m * 2 - 1 - i)] + 12 * (int) v[rOct]; }
                const bool acc = euclid (s, steps, std::max (1, hits / 3), rot);
                const float vel = clamp (v[o + 4] * loud * (acc ? 1.0f : 1.0f - 0.55f * v[accent]) * (0.92f + 0.16f * hash01 (s, sd, 2)) * mix (0.75f, 1.1f, h.velocity), 0.05f, 1.0f);
                out.push_back ({ at, len * 0.8, juce::jlimit (0, 127, note), std::round (vel * 127.0f) / 127.0f, hand });
            }
        }
    }
    void viewPattern (double ppq, const float* v, bool on) override
    {
        for (int hand = 0; hand < 2; ++hand)
        {
            const int o = hand == 0 ? lSteps : rSteps, steps = (int) v[o];
            const int s = (int) std::floor (ppq / rateBeats[(int) v[o + 3]]);
            view[(size_t) hand] = on ? (float) (((s % steps) + steps) % steps) : -1.0f;
        }
    }
private:
    std::array<Voice, kVoices> voices;
    Rng rng { 5 };
    TapeEcho echoLine; Room room; Guard guard; Smooth sm[4]; Svf filt[2]; DcBlock dc[2]; Tanh sat[2];
    int64_t clock = 0; int tick = 0; float cut = 20000, res = 0; bool sustain = false;
};

#include "Presets.inc"
} // namespace

const Product& product()
{
    static const Product p = []
    {
        Product q {};
        q.name = "KL-27"; q.subtitle = "STRUCK METAL SYNTHESIZER"; q.version = LAB_VERSION; q.treeType = "KL27"; q.extension = ".kl27";
        q.isSynth = true; q.width = 1000; q.height = 664;
        const juce::Colour plate { 0xff56635a }, ink { 0xffe9e4d2 }, key { 0xff38372f }, keyInk { 0xffefe8d6 };
        q.texture = look::Texture::hammer;     q.lacquer = { plate, ink, key, keyInk, 0.14f, 0.22f, 0.28f, 0.34f, 0.6f };
        q.boltedTexture = look::Texture::powder; q.brushed = true;
        q.bolted = { juce::Colour (0xff97948b), juce::Colour (0xff191815), key, keyInk, 0.26f, 0.22f, 0.24f, 0.6f, 0.55f };
        q.knob = Knob::skirt; q.darkScrews = false;
        q.params = params; q.presets = presets;
        q.keepOnPreset = { "arrForm", "dragBars", "latch" };
        q.strips = { { "stripL", 0, lSteps, lHits, lRot, play }, { "stripR", 1, rSteps, rHits, rRot, play } };
        using K = Kind;
        q.modules = {
            { "STRIKE",     {  24,  68, 222, 192 }, 1, { { { "hard" }, { "noise" } }, { { "pos" }, { "bow" } } } },
            { "RESONATOR",  { 256,  68, 222, 192 }, 1, { { { "stretch" }, { "damp" } }, { { "beat" }, { "ring" } } } },
            { "FILTER",     { 488,  68, 222, 192 }, 2, { { { "cutoff", K::silver }, { "reso", K::silver } }, { { "drive" }, { "width" } } } },
            { "PLAY",       { 720,  68,  76, 192 }, 1, { { { "play", K::lamp } }, { { "latch", K::lamp } }, { { "seed" } } } },
            { "LEFT HAND",  {  24, 270, 346, 144 }, 2, { { { "stripL", K::strip } }, { { "lSteps" }, { "lHits" }, { "lRot" }, { "lRate", K::choice, 1.15f }, { "lLevel" } } } },
            { "RIGHT HAND", { 380, 270, 416, 144 }, 2, { { { "stripR", K::strip } }, { { "rSteps" }, { "rHits" }, { "rRot" }, { "rRate", K::choice, 1.15f }, { "rLevel" }, { "rOct" } } } },
            { "GROOVE",     {  24, 424, 284, 116 }, 1, { { { "swing" }, { "chance" }, { "accent" } } } },
            { "SPACE",      { 318, 424, 478, 116 }, 1, { { { "echo" }, { "echoTime", K::choice, 1.2f }, { "echoFb" }, { "reverb" }, { "size" } } } },
            { "SONG",       {  24, 550, 772,  86 }, 1, { { { "arrForm", K::choice }, { "dragBars", K::choice }, { "drag", K::custom, 1.7f } } } },
            { "METAL",      { 810,  68, 170, 568 }, 3, { { { "material", K::big } }, { { "decay", K::big } }, { { "vol" } } } } };
        q.makeEngine = [] { return std::make_unique<Klang>(); };
        return q;
    }();
    return p;
}
} // namespace ijoli::lab
