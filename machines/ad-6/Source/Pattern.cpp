#include "Pattern.h"
#include "Parameters.h"
#include "music/Arrangement.h"
#include <algorithm>
#include <cmath>
#include <functional>

// "nan" eller "inf" i en skadad fil räknas som noll (jlimit släpper igenom dem).
static float number (const juce::String& s) { const float f = s.getFloatValue(); return std::isfinite (f) ? f : 0.0f; }

namespace ad6::seq
{
namespace
{
    int posMod (int64_t n, int m) noexcept
    {
        const auto r = (int) (n % m);
        return r < 0 ? r + m : r;
    }

    uint64_t splitmix (uint64_t x) noexcept
    {
        x += 0x9E3779B97F4A7C15ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return x ^ (x >> 31);
    }

    // Deterministiskt "slumptal" 0..1 för (frö, ljud, steg, syfte).
    double hash01 (uint32_t seed, int voice, int64_t step, uint32_t salt) noexcept
    {
        const auto h = splitmix (splitmix ((uint64_t) seed * 0x100000001B3ull ^ (uint64_t) (uint32_t) (voice + 1) * 0x9E37ull ^ salt)
                                 ^ (uint64_t) step);
        return (double) (h >> 11) * (1.0 / 9007199254740992.0);
    }

    template <typename T>
    juce::String join (const Grid<T>& g, int v, std::function<juce::String (T)> f)
    {
        juce::String s;
        for (int i = 0; i < maxSteps; ++i)
            s << f (g[(size_t) v][(size_t) i].load()) << ' ';
        return s.trim();
    }
}

const char* condName (int c) noexcept
{
    static constexpr const char* names[numConds] { "ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1:8", "8:8",
                                                   "FILL", "!FILL", "1ST" };
    return names[std::clamp (c, 0, (int) numConds - 1)];
}

const char* lockSuffix (int l) noexcept
{
    static constexpr const char* s[numLocks] { pid::sTune, pid::sDecay, pid::sTone, pid::sSnap, pid::sDrive, pid::sCutoff, pid::sSStart };
    return s[std::clamp (l, 0, (int) numLocks - 1)];
}

void LockSet::apply (dsp::VoiceParams& p) const noexcept
{
    float* dst[numLocks] { &p.tune, &p.decay, &p.tone, &p.snap, &p.drive, &p.cutoff, &p.sStart };
    for (size_t i = 0; i < (size_t) numLocks; ++i)
        if (isLocked (v[i]))
            *dst[i] = v[i];
}

LockSet Pattern::locks (int voice, int step) const
{
    LockSet s;
    for (size_t l = 0; l < (size_t) numLocks; ++l)
        s.v[l] = lock[l][(size_t) voice][(size_t) step].load();
    return s;
}

void Pattern::clearStep (int voice, int step)
{
    const auto v = (size_t) voice, i = (size_t) step;
    on[v][i] = false;
    velocity[v][i] = 0.8f;
    probability[v][i] = 1.0f;
    ratchet[v][i] = 1;
    nudge[v][i] = 0.0f;
    cond[v][i] = always;
    for (auto& l : lock) l[v][i] = noLock;
}

void Pattern::copyFrom (const Pattern& o)
{
    for (size_t v = 0; v < (size_t) dsp::numVoices; ++v)
        for (size_t i = 0; i < (size_t) maxSteps; ++i)
        {
            on[v][i] = o.on[v][i].load();
            velocity[v][i] = o.velocity[v][i].load();
            probability[v][i] = o.probability[v][i].load();
            ratchet[v][i] = o.ratchet[v][i].load();
            nudge[v][i] = o.nudge[v][i].load();
            cond[v][i] = o.cond[v][i].load();
            for (size_t l = 0; l < (size_t) numLocks; ++l) lock[l][v][i] = o.lock[l][v][i].load();
        }
    seed = o.seed.load();
}

//==============================================================================
void PatternBank::setChain (const juce::String& letters, int bars)
{
    int n = 0;
    for (auto c : letters.toUpperCase())
        if (c >= 'A' && c < 'A' + numSlots && n < maxChain)
            chain[(size_t) n++] = (int) (c - 'A');
    chainBars = juce::jlimit (1, 16, bars);
    chainLen = n;
}

juce::String PatternBank::chainText() const
{
    juce::String s;
    for (int i = 0; i < chainLen.load(); ++i)
        s << juce::String::charToString ((juce::juce_wchar) ('A' + juce::jlimit (0, numSlots - 1, chain[(size_t) i].load())));
    return s;
}

void PatternBank::copyFirstToAll()
{
    for (size_t i = 1; i < slot.size(); ++i)
        slot[i].copyFrom (slot[0]);
}

juce::ValueTree PatternBank::toTree() const
{
    juce::ValueTree t ("Bank");
    t.setProperty ("chain", chainText(), nullptr);
    t.setProperty ("chainBars", chainBars.load(), nullptr);
    for (size_t i = 1; i < slot.size(); ++i)
        t.appendChild (slot[i].toTree(), nullptr);
    return t;
}

void PatternBank::fromTree (const juce::ValueTree& t)
{
    copyFirstToAll();
    for (int i = 0; i < std::min (t.getNumChildren(), numSlots - 1); ++i)
        slot[(size_t) i + 1].fromTree (t.getChild (i));
    setChain (t.getProperty ("chain", "").toString(), t.getProperty ("chainBars", 1));
}

void Pattern::clearVoice (int v)
{
    for (int i = 0; i < maxSteps; ++i)
        clearStep (v, i);
}

void Pattern::clear()
{
    for (int v = 0; v < dsp::numVoices; ++v)
        clearVoice (v);
}

void Pattern::setVoiceFromString (int v, const juce::String& text)
{
    clearVoice (v);
    juce::StringArray tokens;
    if (text.containsAnyOf (" ?*<>/"))
    {
        tokens = juce::StringArray::fromTokens (text, " ", "");
        tokens.removeEmptyStrings();
    }
    else
    {
        for (int i = 0; i < text.length(); ++i)
            tokens.add (juce::String::charToString (text[i]));
    }

    for (int i = 0; i < std::min (tokens.size(), maxSteps); ++i)
    {
        const auto t = tokens[i];
        const auto c = t[0];
        float vel = 0.0f;
        if (c == 'X') vel = 1.0f;
        else if (c == 'x') vel = 0.78f;
        else if (c == 'o') vel = 0.55f;
        else if (c == '-') vel = 0.32f;
        if (vel <= 0.0f)
            continue;

        const auto idx = (size_t) i;
        on[(size_t) v][idx] = true;
        velocity[(size_t) v][idx] = vel;
        if (const int q = t.indexOfChar ('?'); q >= 0)
            probability[(size_t) v][idx] = juce::jlimit (0.0f, 1.0f, number (t.substring (q + 1)) / 100.0f);
        if (const int r = t.indexOfChar ('*'); r >= 0)
            ratchet[(size_t) v][idx] = juce::jlimit (1, maxRatchet, t.substring (r + 1).getIntValue());
        if (const int n = t.indexOfChar ('>'); n >= 0)
            nudge[(size_t) v][idx] = juce::jlimit (-0.5f, 0.5f, number (t.substring (n + 1)) / 100.0f);
        if (const int n = t.indexOfChar ('<'); n >= 0)
            nudge[(size_t) v][idx] = juce::jlimit (-0.5f, 0.5f, -number (t.substring (n + 1)) / 100.0f);
        if (const int n = t.indexOfChar ('/'); n >= 0)
        {
            const auto want = t.substring (n + 1).upToFirstOccurrenceOf ("?", false, false).upToFirstOccurrenceOf ("*", false, false)
                               .upToFirstOccurrenceOf (">", false, false).upToFirstOccurrenceOf ("<", false, false);
            for (int c = 0; c < numConds; ++c)
                if (want.equalsIgnoreCase (condName (c)))
                    cond[(size_t) v][idx] = c;
        }
    }
}

void Pattern::setDefault()
{
    clear();
    seed = 1;
    setVoiceFromString (dsp::kick,      "X . . . X . . . X . . . X . . .");
    setVoiceFromString (dsp::clap,      ". . . . X . . . . . . . X . . .");
    setVoiceFromString (dsp::closedHat, "o . x . o . x . o . x . o . x o?50");
    setVoiceFromString (dsp::openHat,   ". . . . . . . . . . . . . . x .");
}

juce::ValueTree Pattern::toTree() const
{
    juce::ValueTree t ("Pattern");
    t.setProperty ("seed", (int) seed.load(), nullptr);
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        juce::String sOn;
        for (int i = 0; i < maxSteps; ++i)
            sOn << (on[(size_t) v][(size_t) i].load() ? '1' : '0');
        auto pct = [] (float x) { return juce::String (juce::roundToInt (x * 100.0f)); };
        juce::ValueTree vt ("Voice");
        vt.setProperty ("id", voiceInfo[(size_t) v].prefix, nullptr);
        vt.setProperty ("on", sOn, nullptr);
        vt.setProperty ("vel", join<float> (velocity, v, pct), nullptr);
        vt.setProperty ("prob", join<float> (probability, v, pct), nullptr);
        vt.setProperty ("rat", join<int> (ratchet, v, [] (int x) { return juce::String (x); }), nullptr);
        vt.setProperty ("nudge", join<float> (nudge, v, pct), nullptr);
        // Villkor och lås skrivs bara när de används: "steg:värde steg:värde …"
        juce::String conds;
        for (int i = 0; i < maxSteps; ++i)
            if (const int c = cond[(size_t) v][(size_t) i].load(); c != always)
                conds << i << ':' << c << ' ';
        if (conds.isNotEmpty())
            vt.setProperty ("cond", conds.trim(), nullptr);
        for (int l = 0; l < numLocks; ++l)
        {
            juce::String s;
            for (int i = 0; i < maxSteps; ++i)
                if (const float x = lock[(size_t) l][(size_t) v][(size_t) i].load(); isLocked (x))
                    s << i << ':' << juce::String (x, 4) << ' ';
            if (s.isNotEmpty())
                vt.setProperty ("lock" + juce::String (lockSuffix (l)), s.trim(), nullptr);
        }
        t.appendChild (vt, nullptr);
    }
    return t;
}

void Pattern::fromTree (const juce::ValueTree& t)
{
    clear();
    if (! t.isValid())
        return;
    seed = (uint32_t) (int) t.getProperty ("seed", 1);
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        const auto vt = t.getChildWithProperty ("id", voiceInfo[(size_t) v].prefix);
        if (! vt.isValid())
            continue;
        const auto sOn = vt.getProperty ("on").toString();
        auto list = [&vt] (const char* key) { return juce::StringArray::fromTokens (vt.getProperty (key).toString(), " ", ""); };
        const auto vels = list ("vel"), probs = list ("prob"), rats = list ("rat"), nudges = list ("nudge");
        for (int i = 0; i < maxSteps; ++i)
        {
            const auto idx = (size_t) i;
            if (i < sOn.length())    on[(size_t) v][idx] = sOn[i] == '1';
            if (i < vels.size())     velocity[(size_t) v][idx] = juce::jlimit (0.05f, 1.0f, number (vels[i]) / 100.0f);
            // Saknas i sparat läge från v0.1 -> standardvärden (spelar alltid, ett slag, i takt).
            if (i < probs.size())    probability[(size_t) v][idx] = juce::jlimit (0.0f, 1.0f, number (probs[i]) / 100.0f);
            if (i < rats.size())     ratchet[(size_t) v][idx] = juce::jlimit (1, maxRatchet, rats[i].getIntValue());
            if (i < nudges.size())   nudge[(size_t) v][idx] = juce::jlimit (-0.5f, 0.5f, number (nudges[i]) / 100.0f);
        }
        auto pairs = [&vt] (const juce::String& key, auto&& set)
        {
            for (const auto& tok : juce::StringArray::fromTokens (vt.getProperty (key).toString(), " ", ""))
                if (const int i = tok.getIntValue(); tok.containsChar (':') && juce::isPositiveAndBelow (i, maxSteps))
                    set ((size_t) i, tok.fromFirstOccurrenceOf (":", false, false));
        };
        pairs ("cond", [&] (size_t i, const juce::String& x) { cond[(size_t) v][i] = juce::jlimit (0, (int) numConds - 1, x.getIntValue()); });
        // Samma gränser som rattarna, så att en trasig fil aldrig ger orimliga värden till ljudmotorn.
        static constexpr float lo[numLocks] { -24, 0, 0, 0, 0, 40, 0 }, hi[numLocks] { 24, 1, 1, 1, 1, 20000, 1 };
        for (size_t l = 0; l < (size_t) numLocks; ++l)
            pairs ("lock" + juce::String (lockSuffix ((int) l)), [&] (size_t i, const juce::String& x)
                   { lock[l][(size_t) v][i] = juce::jlimit (lo[l], hi[l], number (x)); });
    }
}

//==============================================================================
namespace
{
    // Hur mycket "Evolve" får gallra varje ljud. Kicken bär låten och rörs aldrig.
    constexpr float evolveSensitivity[dsp::numVoices] { 0.0f, 0.5f, 0.3f, 0.9f, 0.7f, 0.8f, 0.6f, 0.9f, 0.9f, 0.9f };

    double smoothstep (double x) noexcept { return x * x * (3.0 - 2.0 * x); }

    // Ljudets täthet 0..1 i en given takt: mjuk slumpkurva som byter mål varje fras.
    double density (uint32_t seed, int voice, int64_t bar, int phrase) noexcept
    {
        const int64_t seg = bar >= 0 ? bar / phrase : (bar - phrase + 1) / phrase;
        const double u = (double) (bar - seg * phrase) / (double) phrase;
        const double a = hash01 (seed, voice, seg, 0x45564F4Cu);
        const double b = hash01 (seed, voice, seg + 1, 0x45564F4Cu);
        return a + (b - a) * smoothstep (u);
    }

    bool fillInBar (uint32_t seed, int64_t bar, const Settings& s) noexcept
    {
        const int phrase = std::max (1, s.phraseBars);
        const int64_t inPhrase = ((bar % phrase) + phrase) % phrase;
        return s.fills > 0.0f && inPhrase == phrase - 1 && hash01 (seed, -1, bar, 0x46494C4Cu) < (double) s.fills;
    }
}

namespace
{
    int64_t floorDiv (int64_t a, int64_t b) noexcept { return a >= 0 ? a / b : -((-a + b - 1) / b); }

    int chainSlot (const Settings& s, int64_t bar) noexcept
    {
        if (s.chainLen <= 0 || s.slots[0] == nullptr)
            return -1;
        return std::clamp (s.chain[(size_t) posMod (floorDiv (bar, std::max (1, s.chainBars)), std::min (s.chainLen, maxChain))], 0, numSlots - 1);
    }

    const Pattern& patternInBar (const Pattern& p, const Settings& s, int64_t bar) noexcept
    {
        const int i = chainSlot (s, bar);
        return i >= 0 && s.slots[(size_t) i] != nullptr ? *s.slots[(size_t) i] : p;
    }

    bool condPasses (int c, int64_t n, int len, int64_t bar, const Settings& s) noexcept
    {
        const int phrase = std::max (1, s.phraseBars), inPhrase = posMod (bar, phrase);
        const auto round = floorDiv (n, len);
        switch (c)
        {
            case c1of2: return posMod (round, 2) == 0;
            case c2of2: return posMod (round, 2) == 1;
            case c1of3: return posMod (round, 3) == 0;
            case c2of3: return posMod (round, 3) == 1;
            case c3of3: return posMod (round, 3) == 2;
            case c1of4: return posMod (round, 4) == 0;
            case c2of4: return posMod (round, 4) == 1;
            case c3of4: return posMod (round, 4) == 2;
            case c4of4: return posMod (round, 4) == 3;
            case c1of8: return posMod (round, 8) == 0;
            case c8of8: return posMod (round, 8) == 7;
            case condFill:    return inPhrase == phrase - 1;
            case condNotFill: return inPhrase != phrase - 1;
            case condFirst:   return inPhrase == 0;
            default: return true;
        }
    }
}

int slotAt (const Settings& s, double ppq) noexcept
{
    return chainSlot (s, (int64_t) std::floor (ppq / std::max (0.25, s.barPpq) + 1.0e-9));
}

double stepStart (int64_t n, const Settings& s) noexcept
{
    const double swing = (n % 2 != 0) ? (double) s.swing * s.stepPpq / 3.0 : 0.0;
    return (double) n * s.stepPpq + swing;
}

void generate (const Pattern& base, const Settings& s, double fromPpq, double toPpq, uint32_t voiceMask,
               std::vector<Hit>& out)
{
    if (s.stepPpq <= 0.0 || toPpq <= fromPpq)
        return;

    // Marginal: nudge/humanize kan flytta ett slag upp till ett halvt steg åt båda håll.
    const auto first = (int64_t) std::floor (fromPpq / s.stepPpq) - 2;
    const auto last  = (int64_t) std::floor (toPpq / s.stepPpq) + 2;
    const auto start = out.size();
    // Med kedja styr A:s frö, så att det aldrig spelar roll vilket mönster som råkar visas i fönstret.
    const uint32_t seed = (s.chainLen > 0 && s.slots[0] != nullptr ? *s.slots[0] : base).seed.load();
    const double h = std::clamp ((double) s.humanize, 0.0, 1.0);

    for (int64_t n = first; n <= last; ++n)
    {
        const auto bar = (int64_t) std::floor ((double) n * s.stepPpq / s.barPpq + 1.0e-9);
        const auto& p = patternInBar (base, s, bar);
        for (int v = 0; v < dsp::numVoices; ++v)
        {
            if ((voiceMask & (1u << v)) == 0 || ! s.enabled[(size_t) v])
                continue;
            const int len = std::clamp (s.length[(size_t) v], 1, maxSteps);
            const auto i = (size_t) posMod (n, len);
            if (! p.on[(size_t) v][i].load() || ! condPasses (p.cond[(size_t) v][i].load(), n, len, bar, s))
                continue;

            float prob = p.probability[(size_t) v][i].load();
            // Evolve: tätheten följer en långsam kurva per ljud – hattar tunnas ut och byggs upp igen, toms kommer och går.
            if (s.evolve > 0.0f || s.fills > 0.0f)
            {
                if (s.evolve > 0.0f)
                {
                    const double d = density (seed, v, bar, std::max (1, s.phraseBars));
                    prob *= (float) (1.0 - evolveSensitivity[v] * s.evolve * (1.0 - d));
                }
                // Under en fill viker hattarna undan.
                if ((v == dsp::closedHat || v == dsp::openHat) && fillInBar (seed, bar, s)
                    && (double) n * s.stepPpq - (double) bar * s.barPpq >= 0.75 * s.barPpq - 1.0e-9)
                    prob *= 0.3f;
            }
            if (prob < 1.0f && hash01 (seed, v, n, 0x50524F42u) >= (double) prob)
                continue;

            double vel = p.velocity[(size_t) v][i].load();
            double t0 = stepStart (n, s) + (double) p.nudge[(size_t) v][i].load() * s.stepPpq;
            if (h > 0.0)
            {
                vel += (hash01 (seed, v, n, 0x56454C00u) - 0.5) * 2.0 * h * 0.25;
                double jitter = (hash01 (seed, v, n, 0x54494D45u) - 0.5) * 2.0 * h * 0.06 * s.stepPpq;
                // Taktens första slag kommer aldrig för tidigt: då hamnar det utanför klippet, loopen eller dropet och försvinner.
                if ((double) n * s.stepPpq - (double) bar * s.barPpq < 1.0e-6)
                    jitter = std::max (0.0, jitter);
                t0 += jitter;
            }
            vel = std::clamp (vel, 0.05, 1.0);

            const int r = std::clamp (p.ratchet[(size_t) v][i].load(), 1, maxRatchet);
            const auto locks = p.locks (v, (int) i);
            for (int k = 0; k < r; ++k)
            {
                const double t = t0 + (double) k * s.stepPpq / (double) r;
                if (t < fromPpq || t >= toPpq)
                    continue;
                out.push_back ({ t, v, (float) std::max (0.05, vel * std::pow (0.82, (double) k)), locks, (double) n * s.stepPpq });
            }
        }
    }
    // Fills: sista taktslaget i frasens sista takt får en fill (toms nedåt + virvel), och nästa fras börjar med cymbal.
    if (s.fills > 0.0f)
    {
        const double barPpq = s.barPpq;
        const auto firstBar = (int64_t) std::floor (fromPpq / barPpq) - 1;
        const auto lastBar  = (int64_t) std::floor (toPpq / barPpq) + 1;
        for (int64_t bar = firstBar; bar <= lastBar; ++bar)
        {
            if (! fillInBar (seed, bar, s))
                continue;
            const double fillStart = (double) bar * barPpq + 0.75 * barPpq;
            const int steps = std::max (2, (int) std::round (0.25 * barPpq / s.stepPpq));
            const int style = (int) (hash01 (seed, -2, bar, 0x5354594Cu) * 3.0);   // tre sorters fills
            for (int k = 0; k < steps; ++k)
            {
                const double t = fillStart + (double) k * s.stepPpq;
                const double ramp = (double) (k + 1) / (double) steps;
                int v;
                if (style == 0)      v = k < steps / 3 ? dsp::tomHigh : (k < 2 * steps / 3 ? dsp::tomMid : dsp::tomLow);
                else if (style == 1) v = (k % 2 == 0) ? dsp::snare : dsp::tomMid;
                else                 v = (k == steps - 1) ? dsp::tomLow : dsp::snare;
                if ((voiceMask & (1u << v)) == 0 || ! s.enabled[(size_t) v])
                    continue;
                // Glest i början, tätt mot slutet – en fill ska bygga.
                if (hash01 (seed, v, (int64_t) (t * 960.0), 0x46494C31u) > 0.35 + 0.65 * ramp)
                    continue;
                if (t >= fromPpq && t < toPpq)
                    out.push_back ({ t, v, (float) (0.45 + 0.55 * ramp), {} });
            }
            // Cymbal på nästa fras första slag.
            const double crash = (double) (bar + 1) * barPpq;
            if ((voiceMask & (1u << dsp::cymbal)) != 0 && s.enabled[(size_t) dsp::cymbal]
                && crash >= fromPpq && crash < toPpq && hash01 (seed, dsp::cymbal, bar, 0x43524153u) < 0.7)
                out.push_back ({ crash, dsp::cymbal, 0.85f, {} });
        }
    }

    // Låtform: vilka ljud som får spela i varje del, virvelrullning i buildup och cymbal på drop.
    if (s.arrForm > ijoli::arr::off)
    {
        using ijoli::arr::Part;
        const auto arrAt = [&s] (double t) { return ijoli::arr::sectionAt (s.arrForm, t, s.arrStart, s.arrEnd, s.barPpq); };
        size_t kept = start;   // sållas på plats: inget minne får begäras i ljudtråden
        for (size_t k = start; k < out.size(); ++k)
        {
            auto h = out[k];
            const auto sec = arrAt (std::max (h.ppq, h.grid));
            const int v = h.voice;
            bool keep = true;
            float gain = 1.0f;
            switch (sec.part)
            {
                case Part::intro:      // bara kick och stängd hihat
                    keep = v == dsp::kick || v == dsp::closedHat;
                    gain = v == dsp::closedHat ? 0.8f : 1.0f;
                    break;
                case Part::build:      // ljuden kommer in ett efter ett
                    keep = v == dsp::kick || v == dsp::closedHat
                        || ((v == dsp::clap || v == dsp::snare || v == dsp::rim) && sec.progress >= 0.25)
                        || sec.progress >= 0.5;
                    gain = (float) (0.75 + 0.25 * sec.progress);
                    break;
                case Part::breakdown:  // tomrum: inga trummor
                case Part::buildup:    // bara rullningen nedan
                    keep = false;
                    break;
                case Part::outro:      // kick och hattar, tonar ut
                    keep = v == dsp::kick || v == dsp::closedHat || v == dsp::openHat;
                    gain = (float) (1.0 - 0.6 * sec.progress);
                    break;
                case Part::main:
                case Part::none:
                default:
                    break;
            }
            if (keep)
            {
                h.velocity = std::clamp (h.velocity * gain, 0.05f, 1.0f);
                out[kept++] = h;
            }
        }
        out.resize (kept);

        // Buildup: virvelrullning som accelererar (1/4 -> 1/8 -> 1/16 -> 1/32) och växer i styrka,
        // med en kort paus (sista åttondelen) före dropet. Drop: cymbal på första slaget.
        const double bp = std::max (0.25, s.barPpq);
        const auto firstBar = (int64_t) std::floor ((fromPpq - s.arrStart) / bp) - 1;
        const auto lastBar  = (int64_t) std::floor ((toPpq - s.arrStart) / bp) + 1;
        for (int64_t b = std::max<int64_t> (0, firstBar); b <= lastBar; ++b)
        {
            const double barStart = s.arrStart + (double) b * bp;
            const auto sec = arrAt (barStart);
            if (sec.part == Part::buildup && (voiceMask & (1u << dsp::snare)) != 0 && s.enabled[(size_t) dsp::snare])
            {
                const int fromEnd = sec.partLength - 1 - sec.barInPart;              // 0 = sista takten
                const int perBeat = fromEnd >= 6 ? 1 : fromEnd >= 4 ? 2 : fromEnd >= 1 ? 4 : 8;
                const int n = (int) std::round (bp * perBeat);
                for (int k = 0; k < n; ++k)
                {
                    const double t = barStart + (double) k * bp / n;
                    if (fromEnd == 0 && t >= barStart + bp * 0.875 - 1.0e-9)
                        break;                                                         // andningspaus före dropet
                    if (t < fromPpq || t >= toPpq)
                        continue;
                    const double prog = ((double) sec.barInPart + (double) k / n) / (double) sec.partLength;
                    out.push_back ({ t, dsp::snare, (float) std::clamp (0.3 + 0.7 * prog, 0.05, 1.0), {} });
                }
            }
            if (sec.drop && (voiceMask & (1u << dsp::cymbal)) != 0 && s.enabled[(size_t) dsp::cymbal]
                && barStart >= fromPpq && barStart < toPpq)
                out.push_back ({ barStart, dsp::cymbal, 1.0f, {} });
        }
    }

    std::stable_sort (out.begin() + (long) start, out.end(), [] (const Hit& a, const Hit& b) { return a.ppq < b.ppq; });
}

juce::MidiFile renderMidiFile (const Pattern& p, const Settings& s, double fromPpq, double toPpq, uint32_t voiceMask,
                               double bpm, int timeSigNum, int timeSigDen,
                               bool oneTrack, bool sectionMap)
{
    constexpr int tpq = 960;
    auto ticks = [fromPpq] (double ppq) { return std::round ((ppq - fromPpq) * tpq); };

    juce::MidiFile file;
    file.setTicksPerQuarterNote (tpq);

    // Spår 0: tempo och taktart.
    juce::MidiMessageSequence conductor;
    auto tempo = juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / std::max (1.0, bpm)));
    tempo.setTimeStamp (0);
    conductor.addEvent (tempo);
    auto sig = juce::MidiMessage::timeSignatureMetaEvent (timeSigNum, timeSigDen);
    sig.setTimeStamp (0);
    conductor.addEvent (sig);
    // Låtformens delar som markörer (Intro, Build, Break, Buildup, Drop, Outro).
    if (s.arrForm > ijoli::arr::off)
        for (const auto& [ppq, name] : ijoli::arr::markers (s.arrForm, s.arrStart, s.arrEnd, s.barPpq))
            if (ppq >= fromPpq && ppq < toPpq)
            {
                auto m = juce::MidiMessage::textMetaEvent (6, name);
                m.setTimeStamp (ticks (ppq));
                conductor.addEvent (m);
            }
    auto endC = juce::MidiMessage::endOfTrack();
    endC.setTimeStamp (ticks (toPpq));
    conductor.addEvent (endC);
    conductor.sort();
    file.addTrack (conductor);

    // Dragningen ska alltid ge det man ser – även ljud som sekvensern stängt av efter en tidigare dragning.
    auto exportSettings = s;
    exportSettings.enabled.fill (true);
    const double maxLen = 0.125;   // 1/32
    juce::MidiMessageSequence together;   // oneTrack: alla ljud i samma spår

    for (int v = 0; v < dsp::numVoices; ++v)
    {
        if ((voiceMask & (1u << v)) == 0)
            continue;
        std::vector<Hit> hits;
        generate (p, exportSettings, fromPpq, toPpq, 1u << v, hits);
        if (hits.empty())
            continue;

        juce::MidiMessageSequence track;
        auto name = juce::MidiMessage::textMetaEvent (3, voiceInfo[(size_t) v].shortName);   // spårnamn
        name.setTimeStamp (0);
        track.addEvent (name);
        const int note = voiceInfo[(size_t) v].midiNote;
        for (size_t k = 0; k < hits.size(); ++k)
        {
            const auto& h = hits[k];
            // Tonen slutar före nästa slag (ratchet) och senast vid exportområdets slut.
            double end = std::min (h.ppq + maxLen, toPpq);
            if (k + 1 < hits.size())
                end = std::min (end, hits[k + 1].ppq - 1.0 / tpq);
            end = std::max (end, h.ppq + 1.0 / tpq);
            auto on = juce::MidiMessage::noteOn (10, note, h.velocity);
            on.setTimeStamp (ticks (h.ppq));
            auto off = juce::MidiMessage::noteOff (10, note);
            off.setTimeStamp (ticks (end));
            track.addEvent (on);
            track.addEvent (off);
        }
        if (oneTrack)
        {
            for (const auto* e : track)
                if (! e->message.isMetaEvent())
                    together.addEvent (e->message);
            continue;
        }
        auto endT = juce::MidiMessage::endOfTrack();
        endT.setTimeStamp (ticks (toPpq));
        track.addEvent (endT);
        track.updateMatchedPairs();
        file.addTrack (track);
    }
    if (oneTrack)
    {
        auto name = juce::MidiMessage::textMetaEvent (3, "AD-6");
        name.setTimeStamp (0);
        together.addEvent (name);
        auto endT = juce::MidiMessage::endOfTrack();
        endT.setTimeStamp (ticks (toPpq));
        together.addEvent (endT);
        together.updateMatchedPairs();
        file.addTrack (together);
        return file;
    }

    // "Dra alla" med låtform: två extra spår att lägga egna ljud på – Riser (en lång ton genom varje buildup)
    // och Impact (ett slag på varje drop). Not C3 (60) så att de går att spela på vilket instrument som helst.
    if (s.arrForm > ijoli::arr::off && voiceMask == 0xFFFFFFFFu)
    {
        using ijoli::arr::Part;
        juce::MidiMessageSequence riser, impact;
        auto nameTrack = [] (juce::MidiMessageSequence& t, const char* n)
        {
            auto m = juce::MidiMessage::textMetaEvent (3, n);
            m.setTimeStamp (0);
            t.addEvent (m);
        };
        nameTrack (riser, "Riser");
        nameTrack (impact, "Impact");
        const double bp = std::max (0.25, s.barPpq);
        double riserStart = -1.0;
        for (double t = s.arrStart; t < toPpq + bp; t += bp)
        {
            const auto sec = ijoli::arr::sectionAt (s.arrForm, t, s.arrStart, s.arrEnd, bp);
            if (sec.part == Part::buildup && sec.barInPart == 0)
                riserStart = t;
            if (sec.drop || (riserStart >= 0.0 && sec.part != Part::buildup))
            {
                if (riserStart >= 0.0)
                {
                    const double a = std::max (riserStart, fromPpq), b = std::min (t, toPpq);
                    if (b > a)
                    {
                        auto on = juce::MidiMessage::noteOn (1, 60, 0.85f);  on.setTimeStamp (ticks (a));
                        auto off = juce::MidiMessage::noteOff (1, 60);       off.setTimeStamp (ticks (b));
                        riser.addEvent (on);
                        riser.addEvent (off);
                    }
                    riserStart = -1.0;
                }
                if (sec.drop && t >= fromPpq && t < toPpq)
                {
                    auto on = juce::MidiMessage::noteOn (1, 60, 1.0f);  on.setTimeStamp (ticks (t));
                    auto off = juce::MidiMessage::noteOff (1, 60);      off.setTimeStamp (ticks (std::min (t + 1.0, toPpq)));
                    impact.addEvent (on);
                    impact.addEvent (off);
                }
            }
        }
        // Sektioner: en ton i början av varje del (karta över låten, se ijoli::arr::sectionNote).
        juce::MidiMessageSequence sections;
        nameTrack (sections, "Sections");
        if (sectionMap)
            for (const auto& [ppq, name] : ijoli::arr::markers (s.arrForm, s.arrStart, s.arrEnd, bp))
        {
            if (ppq < fromPpq || ppq >= toPpq)
                continue;
            const int note = ijoli::arr::sectionNote (name);
            auto on = juce::MidiMessage::noteOn (1, note, 0.8f);  on.setTimeStamp (ticks (ppq));
            auto off = juce::MidiMessage::noteOff (1, note);      off.setTimeStamp (ticks (std::min (ppq + 1.0, toPpq)));
            sections.addEvent (on);
            sections.addEvent (off);
        }
        for (auto* tr : { &riser, &impact, &sections })
        {
            if (tr->getNumEvents() <= 1)
                continue;
            auto endT = juce::MidiMessage::endOfTrack();
            endT.setTimeStamp (ticks (toPpq));
            tr->addEvent (endT);
            tr->updateMatchedPairs();
            file.addTrack (*tr);
        }
    }
    return file;
}
} // namespace ad6::seq
