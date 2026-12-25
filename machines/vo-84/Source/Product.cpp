// VO-84 – åtta filmrepliker på tangenterna. Rösten räknas fram i datorn (Flite) i en bakgrundstråd; allt annat sker i realtid.
#include "kit/SynthBase.h"
#include "kit/Panel.h"
#include "Script.h"
#include "speech.h"
#include <mutex>
#include <map>

namespace ijoli::lab
{
namespace
{
using namespace dsp2;
const Choices onOff { "Off", "On" };
const Choices times { "1/16", "1/8T", "1/8", "3/16", "1/4", "5/16", "3/8", "1/2", "3/4" };
constexpr double timeBeats[] { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0 };
constexpr double stutterBeats[] { 0, 1, 0.5, 0.25, 0.125 };
constexpr int directorBars[] { 0, 1, 2, 4, 8, 16 };
constexpr int kLines = 8, kFirstKey = 36, kMelodyFrom = 48;

enum P { genre, voice, drama, pitch, speed, depth, dbl, robot, source, grit, hiss, wobble,
         mode, chop, reverse, stutter, repeats, line, cutoff, reso, echo, echoTime, echoFb, reverb, size,
         director, chance, seed, arrForm, dragBars, vol, count };

const std::vector<Param> params {
    { "genre", "Genre", "GENRE", 0, 5, 0, 0, "", { "Trailer", "Cop", "Sci-fi", "Horror", "Action", "Noir" } },
    { "voice", "Voice", "VOICE", 0, 6, 0, 0, "", { "As cast", "Narrator", "Actress", "Stranger", "Villain", "Computer", "Android" } },
    { "drama", "Drama", "DRAMA", 0, 2, 1 }, { "pitch", "Pitch", "PITCH", -24, 24, 0, 0, "st" }, { "speed", "Speed", "SPEED", 0.4f, 2, 1, 0, "x" },
    { "depth", "Chest", "CHEST", 0, 1, 0.3f }, { "double", "Double", "DOUBLE", 0, 1, 0 }, { "robot", "Robot", "ROBOT", 0, 1, 0 },
    { "source", "Source", "SOURCE", 0, 8, 1, 0, "", { "Clean", "Cinema", "VHS", "TV set", "Telephone", "Radio", "Megaphone", "Intercom", "Dream" } },
    { "grit", "Grit", "GRIT", 0, 1, 0.1f }, { "hiss", "Hiss", "HISS", 0, 1, 0.1f }, { "wobble", "Wobble", "WOBBLE", 0, 1, 0.05f },
    { "mode", "Mode", "MODE", 0, 2, 0, 0, "", { "One shot", "Gate", "Loop" } }, { "chop", "Chop", "CHOP", 0, 1, 0, 0, "", { "Whole line", "Word by word" } },
    { "reverse", "Reverse", "REVERSE", 0, 1, 0, 0, "", onOff }, { "stutter", "Stutter", "STUTTER", 0, 4, 0, 0, "", { "Off", "1/4", "1/8", "1/16", "1/32" } }, { "repeats", "Repeats", "REPEATS", 1, 8, 3, 0, "#" },
    { "line", "Melody Line", "MELODY LINE", 0, 7, 0, 0, "", { "Line 1", "Line 2", "Line 3", "Line 4", "Line 5", "Line 6", "Line 7", "Line 8" } },
    { "cutoff", "Cutoff", "CUTOFF", 80, 20000, 20000, 1500, "Hz" }, { "reso", "Resonance", "RESONANCE", 0, 1, 0 },
    { "echo", "Echo", "ECHO", 0, 1, 0 }, { "echoTime", "Echo Time", "TIME", 0, 8, 4, 0, "", times }, { "echoFb", "Echo Feedback", "FEEDBACK", 0, 0.95f, 0.35f }, { "reverb", "Reverb", "REVERB", 0, 1, 0.12f }, { "size", "Size", "SIZE", 0, 1, 0.45f },
    { "director", "Director", "DIRECTOR", 0, 5, 0, 0, "", { "Off", "Every bar", "2 bars", "4 bars", "8 bars", "16 bars" } }, { "chance", "Chance", "CHANCE", 0, 1, 0.7f }, { "seed", "Seed", "SEED", 1, 99, 7, 0, "#" },
    { "arrForm", "Song Form", "SONG FORM", 0, 4, 0, 0, "", { "Off", "Classic", "Long break", "Hypnotic", "Short" } },
    { "dragBars", "Drag Length", "LENGTH", 0, 6, 0, 0, "", { "DAW loop", "4 bars", "8 bars", "16 bars", "32 bars", "64 bars", "128 bars" } },
    { "vol", "Volume", "VOLUME", 0, 1, 0.75f } };

struct SourceTone { float lo, hi, bump, amount, drive, noise; };
constexpr SourceTone tones[] { { 45, 7800, 1000, 0, 0, 0 }, { 80, 7000, 2600, 0.25f, 0.2f, 0.25f }, { 110, 4600, 1800, 0.2f, 0.25f, 0.7f }, { 260, 4400, 1400, 0.6f, 0.3f, 0.4f },
                               { 380, 3000, 1500, 0.9f, 0.45f, 0.5f }, { 480, 3400, 1900, 1.0f, 0.8f, 0.9f }, { 560, 3800, 1700, 2.0f, 0.9f, 0.3f }, { 420, 2500, 1100, 1.3f, 0.7f, 0.6f }, { 160, 2300, 700, 0.3f, 0, 0.2f } };

struct Clip { std::vector<float> pcm; double rate = 16000; std::vector<int> words; float at (int i) const { return i >= 0 && i < (int) pcm.size() ? pcm[(size_t) i] : 0.0f; } };
using ClipPtr = std::shared_ptr<const Clip>;

ClipPtr speak (const juce::String& text, int role, float dramaAmount)
{
    static std::mutex one;                                  // Flite är inte trådsäker: en i taget, även mellan flera VO-84
    const std::lock_guard<std::mutex> lock (one);
    auto c = std::make_shared<Clip>();
    short* pcm = nullptr; int rate = 0, words[64], nw = 0;
    const int n = text.isEmpty() ? 0 : speechRender (vo::safeForSpeech (text).toRawUTF8(), role, dramaAmount, &pcm, &rate, words, 64, &nw);
    if (n <= 0) return c;
    c->rate = rate;
    int a = 0, b = n;
    while (a < n && std::abs (pcm[a]) < 160) ++a;          // tystnaden runt repliken bort, så att den börjar på slaget
    while (b > a && std::abs (pcm[b - 1]) < 160) --b;
    a = std::max (0, a - rate / 250); b = std::min (n, b + rate / 25);
    double sum = 0; int cnt = 0; float peak = 0.01f;
    for (int i = a; i < b; ++i) { const float x = (float) pcm[i] / 32768.0f; c->pcm.push_back (x); peak = std::max (peak, std::abs (x)); if (std::abs (x) > 0.02f) { sum += x * x; ++cnt; } }
    speechFree (pcm);
    const float gain = std::min (0.2f / (float) std::sqrt (sum / std::max (1, cnt) + 1.0e-6), 0.95f / peak);      // alla röster lika starka
    const int len = (int) c->pcm.size(), fade = std::min (len / 2, rate / 200);
    for (int i = 0; i < len; ++i) c->pcm[(size_t) i] *= gain * std::min (1.0f, (float) std::min (i, len - 1 - i) / (float) std::max (1, fade));
    for (int i = 0; i < nw; ++i) { const int w = std::max (0, words[i] - a); if (w < len - 64 && (c->words.empty() || w > c->words.back() + rate / 20)) c->words.push_back (w); }
    if (c->words.empty() || c->words[0] > rate / 20) c->words.insert (c->words.begin(), 0); else c->words[0] = 0;
    return c;
}

// Läser klippet i korta, överlappande bitar som passas ihop: tempo och tonhöjd kan ändras var för sig.
struct Reader
{
    double time = 0; float a = 0, b = 0; bool two = false; float frac = 0;
    static constexpr int len = 512, half = 256;
    void start (double at) { time = at; a = (float) at; frac = (float) half; two = false; b = 0; first = true; }
    bool first = true; float adv = 0;
    template <typename Get> float next (Get&& get, float pitchStep, double timeStep)
    {
        // a = början på den äldre biten, adv = hur långt in i den vi är (halv bit = dags för nästa)
        if (first) { first = false; adv = 0; b = a; }
        if (adv >= (float) half) { adv -= (float) half; const float cont = b + (float) half; a = cont; b = match (get, cont, (float) time); }
        const float w = 0.5f - 0.5f * std::cos (pi * adv / (float) half);
        const float x = b == a ? read (get, b + adv) : read (get, a + adv) * (1.0f - w) + read (get, b + adv) * w;
        adv += pitchStep; time += timeStep;
        return x;
    }
private:
    template <typename Get> static float read (Get&& get, float p)
    {
        const int i = (int) std::floor (p); const float f = p - (float) i, ym = get (i - 1), y0 = get (i), y1 = get (i + 1), y2 = get (i + 2);
        const float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }
    template <typename Get> static float match (Get&& get, float cont, float want)
    {
        if (std::abs (want - cont) < 2.0f) return cont;                 // samma tempo: läs rakt på, helt orört ljud
        float ref[half / 4]; const int c = (int) cont;
        for (int i = 0; i < half / 4; ++i) ref[i] = get (c + i * 4);
        float best = -1.0e9f; int at = 0;
        for (int o = -150; o <= 150; o += 2)
        {
            float s = 0, e = 1.0e-4f;
            for (int i = 0; i < half / 4; ++i) { const float y = get ((int) want + o + i * 4); s += ref[i] * y; e += y * y; }
            s /= std::sqrt (e);
            if (s > best) { best = s; at = o; }
        }
        return (float) ((int) want + at) + (cont - (float) c);
    }
};

struct Play
{
    ClipPtr clip; Reader r, low; int note = -1, line = 0, from = 0, to = 0; bool gate = false, dying = false;
    float vel = 0, env = 0, ratio = 1; double age = 0; int done = 0;
};

class Speaker : public SynthEngine, private juce::Thread
{
public:
    Speaker() : juce::Thread ("VO-84 voice")
    {
        static const char* const first[] { "In a city without mercy, one night watchman had nothing left to lose.", "This summer, the night has a new sound.", "Commander Hale, this is control. Do you copy?",
                                           "It is coming from the boiler room.", "I was not programmed to dance. I learned.", "Put the synthesizer on the ground and step away.",
                                           "You have five minutes before I stop being polite.", "The machine does not sleep. The machine does not forget." };
        static constexpr int cast[] { 3, 0, 1, 2, 5, 0, 3, 4 };
        for (int i = 0; i < kLines; ++i) { text[i] = first[i]; role[i] = cast[i]; }
    }
    ~Speaker() override { signalThreadShouldExit(); notify(); stopThread (20000); }

    void sync (const float* v) override
    {
        want (v);
        for (int i = 0; i < 4000 && done.load() != asked.load(); ++i) { notify(); juce::Thread::sleep (5); }
    }
    void saveExtra (juce::ValueTree& t) override
    {
        const juce::ScopedLock sl (lock);
        for (int i = 0; i < kLines; ++i) { juce::ValueTree l ("Line"); l.setProperty ("text", text[i], nullptr); l.setProperty ("cast", role[i], nullptr); t.appendChild (l, nullptr); }
    }
    void loadExtra (const juce::ValueTree& t) override
    {
        if (t.getNumChildren() == 0) return;
        {
            const juce::ScopedLock sl (lock);
            for (int i = 0; i < kLines && i < t.getNumChildren(); ++i) { text[i] = vo::cleanLine (t.getChild (i)["text"].toString()); role[i] = juce::jlimit (0, kSpeechVoices - 1, (int) t.getChild (i)["cast"]); }
        }
        ++revision; ++asked; notify();
    }

    // Panelen
    juce::String getLine (int i) const { const juce::ScopedLock sl (lock); return text[i]; }
    int getRole (int i) const { const juce::ScopedLock sl (lock); return role[i]; }
    void setLine (int i, const juce::String& s, int r) { { const juce::ScopedLock sl (lock); text[i] = vo::cleanLine (s); role[i] = (r + kSpeechVoices) % kSpeechVoices; } ++revision; ++asked; notify(); }
    int getRevision() const { return revision.load(); }
    bool busy() const { return done.load() != asked.load(); }
    void audition (int i) { tapped = i; }

    juce::String readout() override
    {
        const int l = (int) view[0].load() - 1;
        if (l >= 0 && l < kLines) return getLine (l).toUpperCase();
        return busy() ? "RECORDING..." : "STAND BY - PLAY C1 TO G1";
    }

protected:
    void prepareSound() override
    {
        if (! isThreadRunning()) startThread (juce::Thread::Priority::low);
        for (auto& p : plays) p = {};
        echoLine.prepare (sr); room.prepare (sr); guard.prepare (sr);
        for (auto& s : sm) s.prepare (sr, 15.0f);
        for (int c = 0; c < 2; ++c) filt[c].reset();
        for (auto& f : tone) f.reset();
        for (auto& f : bump) f.reset();
        for (auto& w : word) w = 0;
        comb.prepare ((int) (0.05 * sr)); chest = {}; chest.set (sr, 150.0f); dc = {}; sat = {}; crackle = {}; crackle.set (sr, 3200.0f);
        rng = Rng { 84 }; pop = 0; level = air = 0; cut = 20000; res = 0; ph1 = ph2 = ring = 0; wasPlaying = false;
    }
    void silence() override { for (auto& p : plays) p.dying = true; }
    bool patternEnabled (const float* v) const override { return v[director] > 0.5f; }
    bool patternNeedsNotes() const override { return false; }
    bool livePlay() const override { return true; }
    juce::String trackName (int) const override { return "VO-84 Lines"; }

    void beginBlock (const float* v) override
    {
        want (v);
        if (tp.playing && ! wasPlaying) for (auto& w : word) w = 0;     // orden börjar om när låten startar
        wasPlaying = tp.playing;
        if (const int t = tapped.exchange (-1); t >= 0) { soundOn (kFirstKey + t, 0.8f, v); for (auto& p : plays) if (p.note == kFirstKey + t && ! p.dying && v[mode] > 0.5f) p.gate = false; }
        const juce::ScopedTryLock sl (clipLock);
        if (sl.isLocked()) for (int i = 0; i < kLines; ++i) if (now[i] != ready[i]) now[i] = ready[i];
        echoLine.set ((float) (timeBeats[(int) v[echoTime]] * 60.0 / tp.bpm), v[echoFb], 0.35f, 0.2f, 0.4f);
        room.set (v[size], 0.35f, false);
        const auto& s = tones[(int) v[source]];
        for (int i = 0; i < 2; ++i) { tone[i].set (sr, s.lo, 0.35f); tone[2 + i].set (sr, s.hi, 0.35f); }
        bump[0].set (sr, s.bump, 0.55f);
    }
    void soundOn (int note, float vel, const float* v) override
    {
        const bool melody = note >= kMelodyFrom;
        const int l = melody ? (int) v[line] : note - kFirstKey;
        if (l < 0 || l >= kLines) return;
        const auto& c = now[l];
        if (c == nullptr || c->pcm.empty()) return;
        for (auto& p : plays) if (p.note >= 0 && (! melody || p.note < kMelodyFrom || p.note == note)) p.dying = true;       // en replik i taget; melodin får klinga i ackord
        Play* o = nullptr;
        for (auto& p : plays) if (p.note < 0) { o = &p; break; }
        if (o == nullptr) { o = &plays[0]; for (auto& p : plays) if (p.age > o->age) o = &p; }
        o->clip = c; o->note = note; o->line = l; o->vel = 0.35f + 0.65f * vel; o->gate = true; o->dying = false; o->env = 0; o->age = 0; o->done = 0;
        o->ratio = melody ? std::pow (2.0f, (float) (note - 60) / 12.0f) : 1.0f;
        o->from = 0; o->to = (int) c->pcm.size();
        if (v[chop] > 0.5f)
        {
            const int n = (int) c->words.size(), w = word[l]++ % n;
            o->from = c->words[(size_t) w]; if (w + 1 < n) o->to = c->words[(size_t) w + 1];
        }
        o->r.start (0); o->low.start (0);
        ringHz = melody ? 440.0f * std::pow (2.0f, (float) (note - 81) / 12.0f) : 98.0f;
    }
    void soundOff (int note) override
    {
        const int m = values != nullptr ? (int) values[mode] : 0;
        for (auto& p : plays) if (p.note == note) { p.gate = false; if (m == 1 || m == 2) p.dying = true; }
    }

    void render (float* L, float* R, int n, const float* v, double) override
    {
        float buf[32] {};
        const bool rev = v[reverse] > 0.5f, two = v[dbl] > 0.001f;
        if (two && ! wasDouble) for (auto& p : plays) if (p.note >= 0) p.low.start (p.r.time);      // oktaven går in där rösten är
        wasDouble = two;
        const float up = 1.0f - std::exp (-1.0f / (float) (sr * 0.0015)), dn = std::exp (-1.0f / (float) (sr * 0.004));
        const double slice = stutterBeats[(int) v[stutter]] * 60.0 / tp.bpm * sr;
        const float wob = v[wobble] * v[wobble], base = std::pow (2.0f, v[pitch] / 12.0f);
        int speaking = -1; float where = 0;
        ph1 += (float) n * 0.63f / (float) sr; ph2 += (float) n * 5.3f / (float) sr; ph1 -= std::floor (ph1); ph2 -= std::floor (ph2);
        const float bend = 1.0f + wob * (0.055f * std::sin (2.0f * pi * ph1) + 0.022f * std::sin (2.0f * pi * ph2));
        for (auto& p : plays)
        {
            if (p.note < 0) continue;
            const Clip& c = *p.clip;
            const int from = p.from, to = p.to;
            auto get = [&] (int i) { i = rev ? to - 1 - i : from + i; return i >= from && i < to ? c.pcm[(size_t) i] : 0.0f; };
            const float k = (float) (c.rate / sr), ps = k * p.ratio * base * bend; const double ts = k * v[speed] * bend;
            for (int i = 0; i < n; ++i)
            {
                float x = p.r.next (get, ps, ts);
                if (two) x = x * (1.0f - 0.35f * v[dbl]) + p.low.next (get, ps * 0.5f, ts) * v[dbl] * 1.1f;
                float edge = 1.0f;
                if (slice > 0 && p.done < (int) v[repeats])
                {
                    const float f = (float) (sr * 0.002);
                    edge = std::min (1.0f, (float) std::min (p.age + 1.0, slice - p.age) / f);
                }
                p.env = p.dying ? p.env * dn : p.env + (1.0f - p.env) * up;
                buf[i] += x * p.env * p.vel * std::max (0.0f, edge);
                p.age += 1.0;
                if (slice > 0 && p.done < (int) v[repeats] && p.age >= slice) { p.age = 0; ++p.done; p.r.start (0); p.low.start (0); }
                else if (p.r.time >= (double) (to - from))
                {
                    if ((int) v[mode] == 2 && p.gate && ! p.dying) { p.r.start (0); p.low.start (0); p.age = 0; }
                    else { p.dying = true; if (p.r.time > (double) (to - from) + 600) { p.note = -1; break; } }
                }
                if (p.dying && p.env < 1.0e-4f) { p.note = -1; break; }
            }
            if (p.note >= 0) { speaking = p.line; where = (float) (p.r.time / std::max (1, to - from)); }
        }
        view[0] = (float) (speaking + 1); view[1] = clamp (where, 0.0f, 1.0f);

        const auto& s = tones[(int) v[source]];
        cut += (v[cutoff] - cut) * 0.2f; res += (v[reso] - res) * 0.2f;
        for (auto& f : filt) f.set (sr, cut, res);
        const bool open = cut > 19500.0f && res < 0.001f, on = speaking >= 0;
        const float airTo = on ? 1.0f : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float x = buf[i];
            const float ch = sm[0] (v[depth]), rb = sm[1] (v[robot]), gr = sm[2] (v[grit]), e = sm[3] (v[echo]), rv = sm[4] (v[reverb]), vo = sm[5] (v[vol]);
            x += chest.lp (x) * ch * 2.2f;
            const float a = std::abs (x); level += (a - level) * (a > level ? 0.01f : 0.0003f);
            x *= 1.0f / (0.55f + level * (1.5f + ch * 2.0f));                      // jämn röst, som med en kompressor i studion
            if (rb > 0.001f)
            {
                ring += ringHz / (float) sr; ring -= std::floor (ring);
                const float metal = x * (std::sin (2.0f * pi * ring) > 0 ? 1.0f : -0.35f);
                const float y = metal * 0.55f + comb.read ((float) sr / ringHz) * 0.78f;
                comb.write (y);
                x = mix (x, y * 0.75f, rb);
            }
            const float drv = clamp (gr * gr * 1.1f + s.drive * 0.12f, 0.0f, 1.0f);
            for (int k = 0; k < 2; ++k) { tone[k] (x); x = tone[k].hp; }
            bump[0] (x); x += bump[0].bp * s.amount * 0.6f;
            if (drv > 0.001f) x = mix (x, sat (x * (1.0f + drv * 22.0f)) * (0.75f / (1.0f + drv * 1.4f)), std::min (1.0f, drv * 5.0f));
            for (int k = 2; k < 4; ++k) x = tone[k] (x);
            air += (airTo - air) * (airTo > air ? 0.0006f : 0.00006f);             // bruset hör till bandet: kommer och går med repliken
            const float h = v[hiss] * v[hiss] * (0.35f + s.noise);
            if (h > 0 && air > 1.0e-4f)
            {
                float z = crackle.lp (rng.bi()) * 0.05f;
                if (rng.uni() < 5.0f * v[hiss] / (float) sr) pop = rng.bi() * 0.5f;
                pop *= 0.93f;
                x += (z + pop * 0.5f) * h * air;
            }
            const float f = filt[0] (x);
            if (! open) x = f;
            x = dc (x);
            float el, er, rl, rr;
            echoLine (x * e, x * e, el, er);
            room ((x + el * 0.4f) * rv, (x + er * 0.4f) * rv, rl, rr);
            const float g = vo * vo * 1.7f;
            float l = (x + el + rl * 1.4f) * g, r = (x + er + rr * 1.4f) * g;
            guard (l, r);
            L[i] = l; R[i] = r;
        }
    }

    // Regissören: en replik då och då, räknat ur platsen i låten. Fler i break och buildup, färre när det dunkar.
    void pattern (double from, double to, const float* v, const Held&, const Transport& t, std::vector<Hit>& out) const override
    {
        const int bars = directorBars[(int) v[director]];
        if (bars == 0 || ! t.playing) return;
        const double len = bars * t.barPpq;
        for (int s = (int) std::floor (from / len); s * len < to; ++s)
        {
            const double at = s * len;
            if (at < from) continue;
            float odds = v[chance];
            if (v[arrForm] > 0.5f)
            {
                using arr::Part;
                switch (arr::sectionAt ((int) v[arrForm], at, t.arrStart, t.arrEnd, t.barPpq).part)
                {
                    case Part::intro: case Part::outro: odds *= 0.6f; break;
                    case Part::breakdown: case Part::buildup: odds = std::min (1.0f, odds * 1.4f); break;
                    default: odds *= 0.35f; break;
                }
            }
            if (hash01 (s, (int) v[seed], 1) >= odds) continue;
            const int block = (s >= 0 ? s : s - 3) / 4, in = ((s % 4) + 4) % 4;            // fyra olika repliker i rad innan någon får komma igen
            const int l = ((int) (hash01 (block, (int) v[seed], 2) * 8.0f) + in * 3) % kLines;
            out.push_back ({ at, std::min (len, 2.0 * t.barPpq) - 0.05, kFirstKey + l, 100.0f / 127.0f, 0 });
        }
    }

private:
    mutable juce::CriticalSection lock;                 // repliker: panelen och bakgrundstråden, aldrig ljudtråden
    juce::String text[kLines]; int role[kLines] {};
    juce::CriticalSection clipLock;
    ClipPtr ready[kLines], now[kLines];
    std::vector<ClipPtr> alive;                         // håller klippen vid liv, så att inget frigörs i ljudtråden
    std::map<juce::String, ClipPtr> cache;
    std::atomic<int> asked { 1 }, done { 0 }, revision { 0 }, tapped { -1 }, wantVoice { 0 }, wantDrama { 10 };

    void want (const float* v)
    {
        const int a = (int) v[voice], d = juce::roundToInt (v[drama] * 10.0f);
        if (a != wantVoice.load() || d != wantDrama.load()) { wantVoice = a; wantDrama = d; ++asked; }
    }
    void run() override
    {
        while (! threadShouldExit())
        {
            const int job = asked.load();
            if (job == done.load()) { wait (60); continue; }
            const int all = wantVoice.load(); const float d = (float) wantDrama.load() * 0.1f;
            bool complete = true;
            for (int i = 0; i < kLines && complete; ++i)
            {
                juce::String t; int r;
                { const juce::ScopedLock sl (lock); t = text[i]; r = all > 0 ? all - 1 : role[i]; }
                const auto key = juce::String (r) + "|" + juce::String (d, 1) + "|" + t;
                auto& c = cache[key];
                if (c == nullptr) c = speak (t, r, d);
                alive.push_back (c);
                { const juce::ScopedLock sl (clipLock); ready[i] = c; }
                if (threadShouldExit()) return;
                complete = i + 1 == kLines || asked.load() == job;
            }
            if (complete) done = job;
            if (cache.size() > 64) cache.clear();
            alive.erase (std::unique (alive.begin(), alive.end()), alive.end());
            if (alive.size() > 48) alive.erase (std::remove_if (alive.begin(), alive.end(), [] (const ClipPtr& c) { return c.use_count() == 1; }), alive.end());
        }
    }

    std::array<Play, 12> plays; int word[kLines] {};
    TapeEcho echoLine; Room room; Guard guard; Smooth sm[6]; Svf filt[2], tone[4], bump[1]; OnePole chest, crackle; DcBlock dc; Tanh sat; Delay comb; Rng rng { 84 };
    float level = 0, air = 0, cut = 20000, res = 0, ph1 = 0, ph2 = 0, ring = 0, ringHz = 98, pop = 0; bool wasPlaying = false, wasDouble = false;
};

//==============================================================================
// Manuset: åtta rader på ett glas. Klicka på texten och skriv, byt roll, slå tärning eller provlyssna.
class ScriptView : public juce::Component, public Ticking, public juce::SettableTooltipClient, private juce::TextEditor::Listener
{
public:
    explicit ScriptView (Machine& m) : mc (m), eng (dynamic_cast<Speaker&> (m.getEngine()))
    {
        setTitle ("Script");
        editor.setMultiLine (false); editor.setInputRestrictions (160); editor.addListener (this);
        editor.setSelectAllWhenFocused (true);
        for (auto [id, c] : { std::pair { (int) juce::TextEditor::backgroundColourId, glassColour }, { (int) juce::TextEditor::textColourId, look::amberText }, { (int) juce::TextEditor::outlineColourId, look::amberText.withAlpha (0.4f) },
                              { (int) juce::TextEditor::focusedOutlineColourId, look::amberText }, { (int) juce::TextEditor::highlightColourId, look::amberText.withAlpha (0.35f) }, { (int) juce::TextEditor::highlightedTextColourId, look::amberText } }) editor.setColour (id, c);
        editor.setColour (juce::CaretComponent::caretColourId, look::amberText);
        addChildComponent (editor);
    }
    bool tick() override
    {
        const int l = (int) eng.view[0].load(), rev = eng.getRevision(), all = (int) mc.value (voice), p = l > 0 ? (int) (eng.view[1].load() * 60.0f) : 0;
        if (rev != shownRev || all != shownAll) { shownRev = rev; shownAll = all; speaking = l; prog = p; repaint(); return true; }
        if (l == speaking && p == prog) return false;
        if (speaking > 0) repaint (row (speaking - 1).expanded (0.0f, 5.0f).getSmallestIntegerContainer());
        if (l > 0) repaint (row (l - 1).expanded (0.0f, 5.0f).getSmallestIntegerContainer());
        speaking = l; prog = p;
        return true;
    }
    void paint (juce::Graphics& g) override
    {
        look::drawGlass (g, getLocalBounds().toFloat().reduced (2.0f), true);
        static const char* const keys[] { "C1", "C#1", "D1", "D#1", "E1", "F1", "F#1", "G1" };
        static const char* const names[] { "NARRATOR", "ACTRESS", "STRANGER", "VILLAIN", "COMPUTER", "ANDROID" };
        const int all = (int) mc.value (voice);
        for (int i = 0; i < kLines; ++i)
        {
            const auto r = row (i);
            if (! g.clipRegionIntersects (r.expanded (0.0f, 5.0f).getSmallestIntegerContainer())) continue;
            const bool on = speaking == i + 1;
            if (on) { g.setColour (look::amberText.withAlpha (0.13f)); g.fillRect (r.reduced (3.0f, 1.0f).withWidth ((r.getWidth() - 6.0f) * juce::jlimit (0.0f, 1.0f, (float) prog / 60.0f))); }
            auto in = r.reduced (10.0f, 0.0f);
            const float a = on ? 1.0f : 0.82f;
            g.setFont (font::mono (10.5f)); look::drawAmberText (g, keys[i], in.removeFromLeft (30.0f), juce::Justification::centredLeft, 0.6f);
            auto dice = in.removeFromRight (24.0f), play = in.removeFromRight (24.0f), role = in.removeFromRight (80.0f);
            g.setFont (font::label (10.0f)); look::drawAmberText (g, names[all > 0 ? all - 1 : eng.getRole (i)], role, juce::Justification::centredLeft, all > 0 ? 0.45f : 0.75f);
            Look::arrow (g, play.getCentre(), true, 4.0f);
            g.setColour (look::amberText.withAlpha (0.85f));
            const auto d = dice.withSizeKeepingCentre (12.0f, 12.0f);
            g.drawRoundedRectangle (d, 2.5f, 1.2f);
            for (auto q : { juce::Point<float> { -3.0f, -3.0f }, { 3.0f, 3.0f }, { 0.0f, 0.0f } }) g.fillEllipse (juce::Rectangle<float> (2.2f, 2.2f).withCentre (d.getCentre() + q));
            auto t = eng.getLine (i);
            auto f = font::mono (11.0f);
            const auto box = in.withTrimmedRight (10.0f);
            const float w = juce::GlyphArrangement::getStringWidth (f, t);
            if (w > box.getWidth()) f = f.withHorizontalScale (juce::jmax (0.6f, box.getWidth() / w));
            g.setFont (f);
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (box.getSmallestIntegerContainer());
            look::drawAmberText (g, t.isEmpty() ? juce::String ("(empty)") : t, box, juce::Justification::centredLeft, t.isEmpty() ? 0.35f : a);
        }
    }
    void paintStatic (juce::Graphics& g) override { look::drawGlassSpill (g, getLocalBounds().toFloat().reduced (2.0f)); }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const float x = (float) (getWidth() - e.x);
        setTooltip (x < 36 ? "New random line in the chosen genre" : x < 60 ? "Listen" : x < 140 ? "Change who says it" : "Click to write your own line");
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        finish();
        const int i = juce::jlimit (0, kLines - 1, (int) (((float) e.y - 5.0f) / rowHeight()));
        const float x = (float) (getWidth() - e.x);
        if (x < 36) eng.setLine (i, vo::writeLine ((int) mc.value (genre), rnd), eng.getRole (i));
        else if (x < 60) { eng.audition (i); tick(); return; }
        else if (x < 140) eng.setLine (i, eng.getLine (i), eng.getRole (i) + (e.mods.isRightButtonDown() ? -1 : 1));
        else
        {
            editing = i;
            editor.setFont (font::mono (11.0f));
            editor.setBounds (row (i).reduced (34.0f, 1.0f).withTrimmedRight (110.0f).toNearestInt());
            editor.setText (eng.getLine (i), false); editor.setVisible (true); editor.grabKeyboardFocus();
        }
        if (editing < 0) mc.projectChanged();
        tick();
    }
    void newScript()
    {
        finish();
        juce::StringArray used;
        for (int i = 0; i < kLines; ++i)
        {
            juce::String s;
            for (int k = 0; k < 30; ++k) { s = vo::writeLine ((int) mc.value (genre), rnd); if (! used.contains (s.substring (0, 12))) break; }
            used.add (s.substring (0, 12));
            eng.setLine (i, s, rnd.nextInt (kSpeechVoices));
        }
        mc.projectChanged();
    }
private:
    Machine& mc; Speaker& eng; juce::TextEditor editor; juce::Random rnd { juce::Time::currentTimeMillis() };
    int editing = -1, speaking = 0, prog = 0, shownRev = -1, shownAll = -1;
    float rowHeight() const { return ((float) getHeight() - 10.0f) / (float) kLines; }
    juce::Rectangle<float> row (int i) const { return { 2.0f, 5.0f + rowHeight() * (float) i, (float) getWidth() - 4.0f, rowHeight() }; }
    void finish() { if (editing >= 0) { const int i = editing; editing = -1; if (editor.getText() != eng.getLine (i)) { eng.setLine (i, editor.getText(), eng.getRole (i)); mc.projectChanged(); } editor.setVisible (false); } }
    void textEditorReturnKeyPressed (juce::TextEditor&) override { finish(); }
    void textEditorEscapeKeyPressed (juce::TextEditor&) override { editing = -1; editor.setVisible (false); }
    void textEditorFocusLost (juce::TextEditor&) override { finish(); }
};

class NewScript : public juce::Component, public juce::SettableTooltipClient
{
public:
    NewScript() { setTooltip ("Eight new random lines in the chosen genre"); setTitle ("New script"); }
    void paint (juce::Graphics& g) override { Look::key (g, getLocalBounds().toFloat().withSizeKeepingCentre ((float) getWidth() - 4.0f, 26.0f).translated (0.0f, -6.5f), "NEW SCRIPT", isMouseButtonDown()); }
    void mouseDown (const juce::MouseEvent&) override { repaint(); if (auto* p = getParentComponent()) for (auto* c : p->getChildren()) if (auto* s = dynamic_cast<ScriptView*> (c)) s->newScript(); }
    void mouseUp (const juce::MouseEvent&) override { repaint(); }
};

#include "Presets.inc"
} // namespace

const Product& product()
{
    static const Product p = []
    {
        Product q {};
        q.name = "VO-84"; q.subtitle = "MOVIE VOICE MACHINE"; q.version = LAB_VERSION; q.treeType = "VO84"; q.extension = ".vo84";
        q.isSynth = true; q.width = 1000; q.height = 700;
        const juce::Colour key { 0xff2b2522 }, keyInk { 0xfff0e6d4 };
        q.texture = look::Texture::hammer;        q.lacquer = { juce::Colour (0xff6b3226), juce::Colour (0xfff0e4cc), key, keyInk, 0.13f, 0.22f, 0.3f, 0.36f, 0.6f };
        q.boltedTexture = look::Texture::wrinkle; q.brushed = false;
        q.bolted = { juce::Colour (0xff1f1c1a), juce::Colour (0xffd9cfbd), key, keyInk, 0.2f, 0.2f, 0.3f, 0.5f, 0.6f };
        q.knob = Knob::skirt; q.darkScrews = false;
        q.params = params; q.presets = presets;
        q.keepOnPreset = { "arrForm", "dragBars", "director", "chance", "seed", "genre", "line" };
        using K = Kind;
        q.modules = {
            { "SCRIPT",   {  24,  68, 952, 246 }, 3, { { { "script", K::custom } }, { { "genre", K::choice }, { "newscript", K::custom, 0.8f }, { "voice", K::choice }, { "line", K::choice }, { "mode", K::choice }, { "chop", K::choice } } } },
            { "VOICE",    {  24, 326, 478, 112 }, 1, { { { "drama" }, { "pitch" }, { "speed" }, { "depth" }, { "double" }, { "robot" } } } },
            { "FILM",     { 512, 326, 464, 112 }, 1, { { { "source", K::choice, 1.5f }, { "grit" }, { "hiss" }, { "wobble" } } } },
            { "STUTTER",  {  24, 448, 300, 112 }, 1, { { { "stutter", K::choice, 1.2f }, { "repeats" }, { "reverse", K::lamp } } } },
            { "FILTER",   { 334, 448, 168, 112 }, 2, { { { "cutoff", K::silver }, { "reso", K::silver } } } },
            { "SPACE",    { 512, 448, 464, 112 }, 1, { { { "echo" }, { "echoTime", K::choice, 1.2f }, { "echoFb" }, { "reverb" }, { "size" } } } },
            { "DIRECTOR", {  24, 570, 832, 104 }, 2, { { { "director", K::choice, 1.3f }, { "chance" }, { "seed" }, { "arrForm", K::choice, 1.3f }, { "dragBars", K::choice, 1.3f }, { "drag", K::custom, 1.9f } } } },
            { "OUT",      { 866, 570, 110, 104 }, 1, { { { "vol" } } } } };
        q.makeEngine = [] { return std::make_unique<Speaker>(); };
        q.makeCustom = [] (Machine& m, const char* id) -> std::unique_ptr<juce::Component>
        {
            if (juce::StringRef (id) == juce::StringRef ("script")) return std::make_unique<ScriptView> (m);
            return std::make_unique<NewScript>();
        };
        return q;
    }();
    return p;
}
} // namespace ijoli::lab
