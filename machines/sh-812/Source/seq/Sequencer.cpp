#include "Sequencer.h"
#include "music/Arrangement.h"
#include <algorithm>
#include <cmath>

// "nan" eller "inf" i en skadad fil räknas som noll (jlimit släpper igenom dem).
static float number (const juce::String& s) { const float f = s.getFloatValue(); return std::isfinite (f) ? f : 0.0f; }

namespace sh812::seq
{
namespace
{
    uint64_t splitmix (uint64_t x) noexcept
    {
        x += 0x9E3779B97F4A7C15ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return x ^ (x >> 31);
    }

    // Deterministiskt "slumptal" 0..1 per steg – samma värde i realtid och export.
    double hash01 (int64_t n, uint64_t salt) noexcept
    {
        return (double) (splitmix ((uint64_t) n ^ salt) >> 11) * (1.0 / 9007199254740992.0);
    }

    int posMod (int64_t n, int m) noexcept
    {
        const auto r = (int) (n % m);
        return r < 0 ? r + m : r;
    }

    double swingOffset (int64_t n, const Settings& s) noexcept
    {
        return (n % 2 != 0) ? (double) s.swing * s.stepPpq / 3.0 : 0.0;
    }

    double stepStart (int64_t n, const Settings& s) noexcept
    {
        return (double) n * s.stepPpq + swingOffset (n, s);
    }

    // n = steget i låten (slumpen), m = steget sedan senaste mötet (ordningen).
    int pickNote (int64_t n, int64_t m, const Settings& s, const Chord& chord) noexcept
    {
        if (s.mode == Mode::seq)
            return chord.notes[(size_t) (chord.count - 1)];   // senast nedtryckta = grundton

        // Arp: bygg ton-listan (sorterad eller i tryckordning) över valt antal oktaver.
        std::array<int, maxHeld> base {};
        const int count = std::min (chord.count, maxHeld);
        std::copy (chord.notes.begin(), chord.notes.begin() + count, base.begin());
        if (s.arpOrder != ArpOrder::asPlayed)
            std::sort (base.begin(), base.begin() + count);

        const int octaves = std::clamp (s.arpOctaves, 1, 4);
        const int total = count * octaves;
        auto at = [&] (int idx) { return base[(size_t) (idx % count)] + 12 * (idx / count); };

        switch (s.arpOrder)
        {
            case ArpOrder::down:
                return at (total - 1 - posMod (m, total));
            case ArpOrder::upDown:
            {
                if (total == 1) return at (0);
                const int period = 2 * total - 2;
                const int k = posMod (m, period);
                return at (k < total ? k : period - k);
            }
            case ArpOrder::random:
                return at ((int) (hash01 (n, 0xA5A5A5A5ull) * total) % total);
            case ArpOrder::up:
            case ArpOrder::asPlayed:
            default:
                return at (posMod (m, total));
        }
    }
} // namespace

double rateToPpq (int rateIndex) noexcept
{
    static constexpr double values[] { 1.0, 0.5, 1.0 / 3.0, 0.75, 0.25, 1.0 / 6.0, 0.375, 0.125 };
    return values[std::clamp (rateIndex, 0, (int) std::size (values) - 1)];
}

int64_t cycleStep (int64_t n, const Settings& s) noexcept
{
    if (s.meetPpq <= 0.0 || s.stepPpq <= 0.0)
        return n;
    const double perMeet = s.meetPpq / s.stepPpq;
    const double block = std::floor ((double) n / perMeet + 1.0e-9);
    return n - (int64_t) std::ceil (block * perMeet - 1.0e-6);
}

MeetFit meetFit (const Settings& s) noexcept
{
    MeetFit f;
    if (s.meetPpq <= 0.0 || s.stepPpq <= 0.0)
        return f;
    const double steps = s.meetPpq / s.stepPpq;
    const auto whole = (int64_t) std::llround (steps);
    f.grid = whole > 0 && std::abs (steps - (double) whole) < 1.0e-6;
    if (! f.grid)
        return f;
    const int len = std::clamp (s.length, 1, maxSteps);
    f.length = whole % len == 0;
    for (int d = 0; d < maxSteps && f.suggestion == 0; ++d)
        for (const int c : { len + d, len - d })
            if (c >= 1 && c <= maxSteps && whole % c == 0) { f.suggestion = c; break; }
    return f;
}

int barsUntilDownbeat (const Settings& s) noexcept
{
    const double pattern = std::max (1, s.length) * s.stepPpq;
    for (int b = 1; b <= maxMeetBars && pattern > 0.0; ++b)
    {
        const double x = b * s.barPpq / pattern;
        if (std::abs (x - std::round (x)) < 1.0e-6)
            return b;
    }
    return 0;
}

//==============================================================================
void Pattern::setDefault()
{
    resetSteps();
    resetLanes();
}

void Pattern::resetLanes()
{
    for (auto& lane : lanePitch)
        for (auto& v : lane)
            v = 0;
}

void Pattern::lanesFromString (const juce::String& text)
{
    resetLanes();
    auto lanes = juce::StringArray::fromTokens (text, "|", "");
    for (int l = 0; l < std::min (lanes.size(), polyLanes); ++l)
    {
        auto tokens = juce::StringArray::fromTokens (lanes[l], " ", "");
        tokens.removeEmptyStrings();
        for (int i = 0; i < std::min (tokens.size(), polyMaxSteps); ++i)
            lanePitch[(size_t) l][(size_t) i] = juce::jlimit (-24, 24, tokens[i].getIntValue());
    }
}

void Pattern::resetSteps()
{
    for (int i = 0; i < maxSteps; ++i)
    {
        on[(size_t) i] = true;
        accent[(size_t) i] = (i % 4) == 0;
        tie[(size_t) i] = false;
        pitch[(size_t) i] = 0;
        prob[(size_t) i] = 1.0f;
        gate[(size_t) i] = 0.5f;
    }
}

void Pattern::copyFrom (const Pattern& o)
{
    for (size_t i = 0; i < (size_t) maxSteps; ++i)
    {
        on[i] = o.on[i].load();
        accent[i] = o.accent[i].load();
        tie[i] = o.tie[i].load();
        pitch[i] = o.pitch[i].load();
        prob[i] = o.prob[i].load();
        gate[i] = o.gate[i].load();
    }
    for (size_t l = 0; l < (size_t) polyLanes; ++l)
        for (size_t i = 0; i < (size_t) polyMaxSteps; ++i)
            lanePitch[l][i] = o.lanePitch[l][i].load();
}

void Pattern::fromString (const juce::String& text)
{
    resetSteps();
    for (auto& a : accent) a = false;

    auto tokens = juce::StringArray::fromTokens (text, " ", "");
    tokens.removeEmptyStrings();

    for (int i = 0; i < maxSteps; ++i)
    {
        const auto idx = (size_t) i;
        if (tokens.isEmpty())
            break;

        const auto t = tokens[i % tokens.size()];
        if (t.startsWithChar ('.'))
        {
            on[idx] = false;
            continue;
        }

        on[idx] = true;
        accent[idx] = t.containsChar ('!');
        tie[idx] = t.containsChar ('~');
        gate[idx] = t.containsChar ('_') ? 0.95f : (t.containsChar ('\'') ? 0.2f : 0.5f);

        const auto q = t.indexOfChar ('?');
        prob[idx] = q >= 0 ? juce::jlimit (0.0f, 1.0f, number (t.substring (q + 1)) / 100.0f) : 1.0f;

        const auto num = t.initialSectionContainingOnly ("-0123456789");
        pitch[idx] = juce::jlimit (-24, 24, num.getIntValue());
    }
}

void Pattern::applyEuclid (int hits, int steps, int rotate)
{
    steps = std::clamp (steps, 1, maxSteps);
    hits = std::clamp (hits, 0, steps);
    for (int i = 0; i < steps; ++i)
    {
        const int r = posMod ((int64_t) i - rotate, steps);
        on[(size_t) i] = ((r * hits) % steps) < hits;
    }
}

juce::ValueTree Pattern::toTree() const
{
    juce::String sOn, sAcc, sTie, sPitch, sProb, sGate;
    for (size_t i = 0; i < (size_t) maxSteps; ++i)
    {
        sOn << (on[i].load() ? '1' : '0');
        sAcc << (accent[i].load() ? '1' : '0');
        sTie << (tie[i].load() ? '1' : '0');
        sPitch << pitch[i].load() << ' ';
        sProb << juce::roundToInt (prob[i].load() * 100.0f) << ' ';
        sGate << juce::roundToInt (gate[i].load() * 100.0f) << ' ';
    }

    juce::ValueTree t ("Pattern");
    t.setProperty ("on", sOn, nullptr);
    t.setProperty ("accent", sAcc, nullptr);
    t.setProperty ("tie", sTie, nullptr);
    t.setProperty ("pitch", sPitch.trim(), nullptr);
    t.setProperty ("prob", sProb.trim(), nullptr);
    t.setProperty ("gate", sGate.trim(), nullptr);

    juce::String sLanes;
    for (size_t l = 0; l < (size_t) polyLanes; ++l)
    {
        if (l > 0) sLanes << "| ";
        for (size_t i = 0; i < (size_t) polyMaxSteps; ++i)
            sLanes << lanePitch[l][i].load() << ' ';
    }
    t.setProperty ("lanes", sLanes.trim(), nullptr);
    return t;
}

void Pattern::fromTree (const juce::ValueTree& t)
{
    if (! t.isValid())
        return;

    const auto sOn = t.getProperty ("on").toString();
    const auto sAcc = t.getProperty ("accent").toString();
    const auto sTie = t.getProperty ("tie").toString();
    const auto pitches = juce::StringArray::fromTokens (t.getProperty ("pitch").toString(), " ", "");
    const auto probs = juce::StringArray::fromTokens (t.getProperty ("prob").toString(), " ", "");
    const auto gates = juce::StringArray::fromTokens (t.getProperty ("gate").toString(), " ", "");

    // Sparat före v2.2 har 32 steg: steg 33-64 blir en upprepning, så att ett förlängt mönster fortsätter naturligt.
    const int saved = juce::jlimit (1, maxSteps, sOn.length());
    for (int n = 0; n < maxSteps; ++n)
    {
        const auto idx = (size_t) n;
        const int i = n % saved;
        if (i < sOn.length())  on[idx] = sOn[i] == '1';
        if (i < sAcc.length()) accent[idx] = sAcc[i] == '1';
        if (i < sTie.length()) tie[idx] = sTie[i] == '1';
        if (i < pitches.size()) pitch[idx] = juce::jlimit (-24, 24, pitches[i].getIntValue());
        if (i < probs.size())   prob[idx] = juce::jlimit (0.0f, 1.0f, number (probs[i]) / 100.0f);
        if (i < gates.size())   gate[idx] = juce::jlimit (0.05f, 1.0f, number (gates[i]) / 100.0f);
    }

    // Sparat före v1.7 saknar spår -> nollor.
    lanesFromString (t.getProperty ("lanes").toString());
}

//==============================================================================
namespace
{
    int64_t floorDiv (int64_t a, int64_t b) noexcept
    {
        const auto q = a / b;
        return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
    }

    const Settings::Lane& laneOf (const Settings& s, int lane) noexcept
    {
        return s.lanes[(size_t) std::clamp (lane, 0, polyLanes - 1)];
    }

    int lanePulses (const Settings::Lane& l) noexcept { return std::clamp (l.pulses, 1, polyMaxPulses); }
} // namespace

// Antal spelade slag före slag n (räknas från låtens början) -> vilket tonhöjdssteg som gäller.
int64_t polyHitIndex (const Settings& s, int lane, int64_t n) noexcept
{
    const auto& l = laneOf (s, lane);
    if (l.type != 0)
        return n;
    const int p = lanePulses (l);
    const int h = std::clamp (l.hits, 1, p);
    const auto cycle = floorDiv (n, p);
    const int j = posMod (n, p);
    int before = 0;
    for (int k = 0; k < j; ++k)
        if ((k * h) % p < h)
            ++before;
    return cycle * h + before;
}

int64_t polyPulseAt (const Settings& s, int lane, double ppq) noexcept
{
    const double interval = polyIntervalPpq (s, lane);
    auto n = (int64_t) std::floor (ppq / interval) + 1;
    while (polyPulsePpq (s, lane, n) > ppq + 1.0e-9)
        --n;
    return n;
}

double polyIntervalPpq (const Settings& s, int lane) noexcept
{
    const auto& l = laneOf (s, lane);
    const int p = lanePulses (l);
    return l.type == 0 ? s.polyCyclePpq() / p : std::max (1.0 / 64.0, s.stepPpq) * p;
}

double polyPulsePpq (const Settings& s, int lane, int64_t n) noexcept
{
    const auto& l = laneOf (s, lane);
    if (l.type != 0)
        return (double) n * polyIntervalPpq (s, lane);

    // Räkna per cykel så att slagen ligger exakt på cykelns början (inga avrundningsfel över tid).
    const int p = lanePulses (l);
    const auto cycle = floorDiv (n, p);
    return (double) cycle * s.polyCyclePpq() + (double) posMod (n, p) * s.polyCyclePpq() / p;
}

bool polyPulseIsHit (const Settings& s, int lane, int64_t n) noexcept
{
    const auto& l = laneOf (s, lane);
    if (l.type != 0)
        return true;
    const int p = lanePulses (l);
    const int h = std::clamp (l.hits, 1, p);
    return (posMod (n, p) * h) % p < h;
}

namespace
{
    void generatePoly (const Pattern& pattern, const Settings& s, const Chord& chord,
                       double fromPpq, double toPpq, std::vector<NoteEvent>& out)
    {
        struct Hit { NoteEvent e; int lane; };
        // Ingen fast gräns: en lång export (t.ex. en hel låt) kan ha tusentals slag. Återanvänd minnet mellan
        // anropen så att ljudtråden inte allokerar efter första blocken.
        static thread_local std::vector<Hit> hits;
        hits.clear();
        const int root = chord.notes[(size_t) (chord.count - 1)];   // senast nedtryckta = grundton

        for (int lane = 0; lane < polyLanes; ++lane)
        {
            const auto& l = s.lanes[(size_t) lane];
            if (! l.on)
                continue;

            const double interval = polyIntervalPpq (s, lane);
            const auto first = (int64_t) std::floor (fromPpq / interval) - 1;
            const auto last  = (int64_t) std::floor (toPpq / interval) + 1;

            for (int64_t n = first; n <= last; ++n)
            {
                const double on = polyPulsePpq (s, lane, n);
                if (on < fromPpq || on >= toPpq || ! polyPulseIsHit (s, lane, n))
                    continue;

                const int steps = std::clamp (l.steps, 1, polyMaxSteps);
                const auto stepIdx = (size_t) posMod (polyHitIndex (s, lane, n), steps);

                NoteEvent e;
                e.step = n;
                e.ppqOn = on;
                e.ppqOff = on + std::max (0.02, 0.5 * (double) s.gateScale * interval);
                e.note = std::clamp (root + l.pitch + pattern.lanePitch[(size_t) lane][stepIdx].load(), 0, 127);
                e.velocity = 0.78f;
                hits.push_back ({ e, lane });
            }
        }

        const int count = (int) hits.size();
        std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b)
        {
            return a.e.ppqOn != b.e.ppqOn ? a.e.ppqOn < b.e.ppqOn : a.lane < b.lane;
        });

        // Slag från flera spår på samma tid = accent ("där rytmerna möts"). Samma ton på samma tid spelas en gång.
        constexpr double eps = 1.0e-6;
        for (int i = 0; i < count;)
        {
            int j = i + 1;
            while (j < count && hits[(size_t) j].e.ppqOn - hits[(size_t) i].e.ppqOn < eps)
                ++j;

            const bool accent = j - i > 1;
            for (int k = i; k < j; ++k)
            {
                auto e = hits[(size_t) k].e;
                e.ppqOn = hits[(size_t) i].e.ppqOn;
                bool duplicate = false;
                for (int m = i; m < k; ++m)
                    duplicate = duplicate || hits[(size_t) m].e.note == e.note;
                if (duplicate)
                    continue;
                for (int m = k + 1; m < j; ++m)
                    if (hits[(size_t) m].e.note == e.note)
                        e.ppqOff = std::max (e.ppqOff, hits[(size_t) m].e.ppqOff);
                if (accent)
                    e.velocity = 1.0f;
                out.push_back (e);
            }
            i = j;
        }
    }
}

//==============================================================================
static void generateBase (const Pattern& pattern, const Settings& s, const Chord& chord,
                          double fromPpq, double toPpq, std::vector<NoteEvent>& out)
{
    if (s.mode == Mode::off || chord.count <= 0 || s.stepPpq <= 0.0 || toPpq <= fromPpq)
        return;

    if (s.mode == Mode::poly)
    {
        generatePoly (pattern, s, chord, fromPpq, toPpq, out);
        return;
    }

    const int len = std::clamp (s.length, 1, maxSteps);
    const int accLen = std::clamp (s.accentLength, 1, maxSteps);
    const int gateLen = std::clamp (s.gateLength, 1, maxSteps);

    const auto first = (int64_t) std::floor (fromPpq / s.stepPpq) - 1;
    const auto last  = (int64_t) std::floor (toPpq / s.stepPpq) + 1;

    for (int64_t n = first; n <= last; ++n)
    {
        const double on = stepStart (n, s);
        if (on < fromPpq || on >= toPpq)
            continue;

        const auto m = cycleStep (n, s);
        const auto i = (size_t) posMod (m, len);
        if (! pattern.on[i].load())
            continue;

        const float p = pattern.prob[i].load();
        if (p < 1.0f && hash01 (n, 0x5EED5EEDull) >= (double) p)
            continue;

        NoteEvent e;
        e.step = n;
        e.ppqOn = on;
        e.note = std::clamp (pickNote (n, m, s, chord) + pattern.pitch[i].load(), 0, 127);
        e.velocity = pattern.accent[(size_t) posMod (m, accLen)].load() ? 1.0f : 0.78f;
        e.tied = pattern.tie[i].load();

        if (e.tied)
        {
            // Håll till nästa steg med lite överlapp -> legato/glide i synthen.
            e.ppqOff = stepStart (n + 1, s) + 0.02 * s.stepPpq;
        }
        else
        {
            const double g = (double) pattern.gate[(size_t) posMod (m, gateLen)].load() * (double) s.gateScale;
            e.ppqOff = on + std::max (0.02, g * s.stepPpq);
        }

        out.push_back (e);
    }
}

//==============================================================================
void NoteStream::add (const NoteEvent& e, std::vector<Out>& out)
{
    for (int j = 0; j < count; ++j)
    {
        auto& p = pending[(size_t) j];
        if (p.note != e.note)
            continue;

        if (p.tied && p.off >= e.ppqOn - 1.0e-9)
        {
            // Tie till samma ton: förläng i stället för att slå an igen.
            p.off = std::max (p.off, e.ppqOff);
            p.tied = e.tied;
            return;
        }

        if (p.off > e.ppqOn)
        {
            // Överlapp på samma ton: avsluta den gamla precis innan den nya.
            out.push_back ({ e.ppqOn, p.note, 0.0f, false });
            pending[(size_t) j] = pending[(size_t) (count - 1)];
            --count;
        }
        break;
    }

    out.push_back ({ e.ppqOn, e.note, e.velocity, true });

    if (count < (int) pending.size())
        pending[(size_t) count++] = { e.ppqOff, e.note, e.tied };
}

void NoteStream::flushUntil (double ppq, std::vector<Out>& out)
{
    // Släpp i tidsordning.
    for (;;)
    {
        int best = -1;
        for (int j = 0; j < count; ++j)
            if (pending[(size_t) j].off <= ppq && (best < 0 || pending[(size_t) j].off < pending[(size_t) best].off))
                best = j;

        if (best < 0)
            return;

        out.push_back ({ pending[(size_t) best].off, pending[(size_t) best].note, 0.0f, false });
        pending[(size_t) best] = pending[(size_t) (count - 1)];
        --count;
    }
}

void NoteStream::flushAll (double ppq, std::vector<Out>& out)
{
    for (int j = 0; j < count; ++j)
        out.push_back ({ ppq, pending[(size_t) j].note, 0.0f, false });
    count = 0;
}

//==============================================================================
//==============================================================================
// Låt (song): ett lager ovanpå sekvensern/arpen/polyrytmen. Deterministiskt per tonens position i låten,
// så det blir likadant i realtid (block för block) som i en export – men olika i varje takt och fras.
namespace
{
    double smoothstep (double x) noexcept { return x * x * (3.0 - 2.0 * x); }

    // Tätheten 0..1 i en takt: mjuk slumpkurva som byter mål varje fras.
    double songDensity (int64_t bar, int phrase) noexcept
    {
        const int64_t seg = bar >= 0 ? bar / phrase : (bar - phrase + 1) / phrase;
        const double u = (double) (bar - seg * phrase) / (double) phrase;
        const double a = hash01 (seg, 0x534F4E47444E53ull);
        const double b = hash01 (seg + 1, 0x534F4E47444E53ull);
        return a + (b - a) * smoothstep (u);
    }

    void applySong (const Settings& s, std::vector<NoteEvent>& events)
    {
        const int phrase = std::max (1, s.phraseBars);
        const double barPpq = std::max (0.25, s.barPpq);
        static thread_local std::vector<NoteEvent> result;   // återanvänds: ljudtråden ska inte allokera i varje block
        result.clear();

        for (const auto& src : events)
        {
            auto e = src;
            const auto tick = (int64_t) std::llround (e.ppqOn * 960.0);
            const auto bar = (int64_t) std::floor (e.ppqOn / barPpq + 1.0e-9);
            const double inBar = (e.ppqOn - (double) bar * barPpq) / barPpq;          // 0..1 i takten
            const int64_t inPhrase = ((bar % phrase) + phrase) % phrase;
            const double progress = ((double) inPhrase + inBar) / (double) phrase;    // 0..1 i frasen
            const bool phraseDownbeat = inPhrase == 0 && inBar < 1.0e-6;

            if (s.evolve > 0.0f)
            {
                // Tätheten andas: vissa fraser glesare, andra fulla. Frasens första slag och bundna toner sparas.
                const double keep = 1.0 - 0.7 * s.evolve * (1.0 - songDensity (bar, phrase));
                if (! phraseDownbeat && ! e.tied && hash01 (tick, 0x44524F50ull) >= keep)
                    continue;

                // Spänning: styrkan byggs upp genom frasen och faller tillbaka vid nästa (öppnar filtret via Velocity).
                const double arc = (1.0 - 0.3 * s.evolve) + 0.55 * s.evolve * std::pow (progress, 1.3);
                e.velocity = (float) std::clamp ((double) e.velocity * arc, 0.08, 1.0);

                // Lyft mot slutet av frasen: enstaka toner en oktav upp.
                if (progress >= 0.75 && e.note + 12 <= 127 && hash01 (tick, 0x4F4354ull) < 0.3 * s.evolve)
                    e.note += 12;
            }

            // Fill: i frasens sista taktslag blir tonerna rullningar som stiger.
            const bool fillBar = s.fills > 0.0f && inPhrase == phrase - 1 && hash01 (bar, 0x46494C4Cull) < (double) s.fills;
            if (fillBar && inBar >= 0.75 - 1.0e-9)
            {
                const int r = 2 + (int) (hash01 (tick, 0x524F4C4Cull) * 2.0);           // 2–3 slag
                const double span = std::clamp (e.ppqOff - e.ppqOn, s.stepPpq * 0.5, s.stepPpq * 2.0);
                for (int k = 0; k < r; ++k)
                {
                    auto f = e;
                    f.tied = false;
                    f.ppqOn = e.ppqOn + (double) k * span / r;
                    f.ppqOff = f.ppqOn + span / r * 0.8;
                    f.velocity = (float) std::clamp ((double) e.velocity * (0.7 + 0.3 * (k + 1) / r) + 0.1 * inBar, 0.08, 1.0);
                    if (k == r - 1 && f.note + 12 <= 127 && hash01 (tick + k, 0x5550ull) < 0.5)
                        f.note += 12;
                    result.push_back (f);
                }
                continue;
            }
            result.push_back (e);
        }
        events.swap (result);
    }
}

namespace
{
    // Låtform för synthen: tyst/gles intro, uppbyggnad, glest och lågt i breaket, spänning i buildup
    // (tätare, starkare, rullningar), extra styrka på dropet, outro som tunnas ut.
    void applyArrangement (const Settings& s, std::vector<NoteEvent>& events)
    {
        using ijoli::arr::Part;
        static thread_local std::vector<NoteEvent> result;   // återanvänds: ljudtråden ska inte allokera i varje block
        result.clear();
        for (const auto& src : events)
        {
            auto e = src;
            const auto sec = ijoli::arr::sectionAt (s.arrForm, e.ppqOn, s.arrStart, s.arrEnd, s.barPpq);
            const auto tick = (int64_t) std::llround (e.ppqOn * 960.0);
            const double r = hash01 (tick, 0x41525241ull);
            double keep = 1.0, gain = 1.0;
            switch (sec.part)
            {
                case Part::intro:
                    keep = sec.progress < 0.5 ? 0.0 : 0.5;
                    gain = 0.7;
                    break;
                case Part::build:
                    keep = 0.5 + 0.5 * sec.progress;
                    gain = 0.7 + 0.3 * sec.progress;
                    break;
                case Part::breakdown:
                    keep = 0.35;
                    gain = 0.55;
                    break;
                case Part::buildup:
                    keep = 0.5 + 0.5 * sec.progress;
                    gain = 0.5 + 0.5 * sec.progress;
                    break;
                case Part::outro:
                    keep = 1.0 - 0.8 * sec.progress;
                    gain = 1.0 - 0.5 * sec.progress;
                    break;
                case Part::main:
                    gain = sec.drop ? 1.15 : 1.0;
                    break;
                case Part::none:
                default:
                    break;
            }
            if (r >= keep)
                continue;
            e.velocity = (float) std::clamp ((double) e.velocity * gain, 0.08, 1.0);

            if (sec.part == Part::buildup)
            {
                const double barPpq = std::max (0.25, s.barPpq);
                const int fromEnd = sec.partLength - 1 - sec.barInPart;
                const double barStart = s.arrStart + (double) sec.bar * barPpq;
                if (fromEnd == 0 && e.ppqOn >= barStart + 0.875 * barPpq - 1.0e-9)
                    continue;                                   // andningspaus före dropet
                if (fromEnd <= 1)
                {
                    // De två sista takterna: varje ton blir en rullning.
                    const double span = std::clamp (e.ppqOff - e.ppqOn, s.stepPpq * 0.5, s.stepPpq * 2.0);
                    for (int k = 0; k < 2; ++k)
                    {
                        auto f = e;
                        f.tied = false;
                        f.ppqOn = e.ppqOn + k * span / 2.0;
                        f.ppqOff = f.ppqOn + span / 2.0 * 0.8;
                        result.push_back (f);
                    }
                    continue;
                }
            }
            result.push_back (e);
        }
        events.swap (result);
    }
}

namespace
{
    // Ackordföljd: varje ton flyttas till samma plats i det ackord som gäller just då.
    // Körs sist, på färdiga toner -> fungerar likadant för Seq, Arp, Polyrytm och fills.
    void applyChords (const Settings& s, const Chord& chord, std::vector<NoteEvent>& events, size_t first)
    {
        namespace harm = ijoli::harm;
        const auto& prog = harm::progressions[(size_t) std::clamp (s.chordProg - 1, 0, harm::numProgressions - 1)];
        const int key = *std::min_element (chord.notes.begin(), chord.notes.begin() + chord.count) % 12;
        size_t w = first;
        for (size_t i = first; i < events.size(); ++i)
        {
            auto e = events[i];
            const int slot = harm::indexAt (prog.count, s.chordBars, s.arrForm, e.ppqOn + 1.0e-7, s.arrStart, s.arrEnd, s.barPpq);
            const int note = harm::voiceLed (e.note, key, s.chordMode, prog.degree[(size_t) slot]);
            e.note = note < 0 ? note + 12 : (note > 127 ? note - 12 : note);
            // Två toner kan hamna på samma tangent – spela den en gång.
            bool duplicate = false;
            for (size_t k = w; k > first && ! duplicate && e.ppqOn - events[k - 1].ppqOn < 1.0e-6; --k)
                duplicate = events[k - 1].note == e.note;
            if (! duplicate)
                events[w++] = e;
        }
        events.resize (w);
    }
}

static void generateNotes (const Pattern& pattern, const Settings& s, const Chord& chord,
                           double fromPpq, double toPpq, std::vector<NoteEvent>& out)
{
    if (s.evolve <= 0.0f && s.fills <= 0.0f && s.arrForm <= ijoli::arr::off)
    {
        generateBase (pattern, s, chord, fromPpq, toPpq, out);
        return;
    }

    // Generera lite före fönstret: en fill kan dela en ton som började i förra blocket.
    static thread_local std::vector<NoteEvent> tmp;
    tmp.clear();
    generateBase (pattern, s, chord, fromPpq - 2.0 * std::max (0.125, s.stepPpq), toPpq, tmp);
    applySong (s, tmp);
    if (s.arrForm > ijoli::arr::off)
        applyArrangement (s, tmp);
    // Nästan sorterat redan. Sorteras på plats och stabilt (std::stable_sort allokerar).
    for (size_t i = 1; i < tmp.size(); ++i)
        for (size_t k = i; k > 0 && tmp[k].ppqOn < tmp[k - 1].ppqOn; --k)
            std::swap (tmp[k], tmp[k - 1]);
    for (const auto& e : tmp)
        if (e.ppqOn >= fromPpq && e.ppqOn < toPpq)
            out.push_back (e);
}

void generate (const Pattern& pattern, const Settings& s, const Chord& chord,
               double fromPpq, double toPpq, std::vector<NoteEvent>& out)
{
    const auto first = out.size();
    generateNotes (pattern, s, chord, fromPpq, toPpq, out);
    if (s.chordProg > 0 && chord.count > 0)
        applyChords (s, chord, out, first);
}

juce::MidiFile renderMidiFile (const Pattern& pattern, const Settings& settings, const Chord& chord,
                               double fromPpq, double toPpq, double bpm, int timeSigNum, int timeSigDen, bool sectionMap)
{
    constexpr int ticksPerQuarter = 960;

    std::vector<NoteEvent> events;
    // En hårsmån tidigare i båda ändar: avrundning får inte ta bort ett slag precis på gränsen.
    generate (pattern, settings, chord, fromPpq - 1.0e-6, toPpq - 1.0e-6, events);
    for (auto& e : events)
        e.ppqOn = std::max (e.ppqOn, fromPpq);

    std::vector<NoteStream::Out> out;
    NoteStream stream;
    for (const auto& e : events)
    {
        stream.flushUntil (e.ppqOn, out);
        stream.add (e, out);
    }
    stream.flushUntil (toPpq, out);
    stream.flushAll (toPpq, out);   // toner som sträcker sig förbi slutet kortas av vid slutet

    juce::MidiMessageSequence track;
    auto meta = juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / std::max (1.0, bpm)));
    meta.setTimeStamp (0);
    track.addEvent (meta);
    auto sig = juce::MidiMessage::timeSignatureMetaEvent (timeSigNum, timeSigDen);
    sig.setTimeStamp (0);
    track.addEvent (sig);
    // Låtformens delar som markörer (Intro, Build, Break, Buildup, Drop, Outro) – samma takter som i AD-6.
    if (settings.arrForm > ijoli::arr::off)
        for (const auto& [ppq, name] : ijoli::arr::markers (settings.arrForm, settings.arrStart, settings.arrEnd, settings.barPpq))
            if (ppq >= fromPpq && ppq < toPpq)
            {
                auto m = juce::MidiMessage::textMetaEvent (6, name);
                m.setTimeStamp (std::round ((ppq - fromPpq) * ticksPerQuarter));
                track.addEvent (m);
            }

    for (const auto& o : out)
    {
        const double ticks = std::round ((o.ppq - fromPpq) * ticksPerQuarter);
        auto m = o.isOn ? juce::MidiMessage::noteOn (1, o.note, o.velocity)
                        : juce::MidiMessage::noteOff (1, o.note);
        m.setTimeStamp (ticks);
        track.addEvent (m);
    }

    auto end = juce::MidiMessage::endOfTrack();
    end.setTimeStamp (std::round ((toPpq - fromPpq) * ticksPerQuarter));
    track.addEvent (end);
    track.updateMatchedPairs();

    juce::MidiFile file;
    file.setTicksPerQuarterNote (ticksPerQuarter);
    file.addTrack (track);

    // Med låtform och SECTION MAP på: ett andra spår – en ton i början av varje del (karta över låten, syns även i Reason).
    if (sectionMap && settings.arrForm > ijoli::arr::off)
    {
        juce::MidiMessageSequence sections;
        auto name = juce::MidiMessage::textMetaEvent (3, "Sections");
        name.setTimeStamp (0);
        sections.addEvent (name);
        for (const auto& [ppq, part] : ijoli::arr::markers (settings.arrForm, settings.arrStart, settings.arrEnd, settings.barPpq))
        {
            if (ppq < fromPpq || ppq >= toPpq)
                continue;
            const int note = ijoli::arr::sectionNote (part);
            auto on = juce::MidiMessage::noteOn (2, note, 0.8f);
            on.setTimeStamp (std::round ((ppq - fromPpq) * ticksPerQuarter));
            auto off = juce::MidiMessage::noteOff (2, note);
            off.setTimeStamp (std::round ((std::min (ppq + 1.0, toPpq) - fromPpq) * ticksPerQuarter));
            sections.addEvent (on);
            sections.addEvent (off);
        }
        auto endS = juce::MidiMessage::endOfTrack();
        endS.setTimeStamp (std::round ((toPpq - fromPpq) * ticksPerQuarter));
        sections.addEvent (endS);
        sections.updateMatchedPairs();
        file.addTrack (sections);
    }
    return file;
}
} // namespace sh812::seq
