#pragma once
// Pulsens mönster: en ren funktion av (seed, åttondelssteg, toner, låtdel). Motorn och MIDI-exporten använder
// samma funktion, så att den exporterade filen är exakt det som hörs.
#include "music/Arrangement.h"
#include <cstdint>
#include <cstdlib>

namespace mdl4::pulse
{
struct Settings
{
    int seed = 1, steps = 16, hits = 5, rot = 0;
    float dens = 0.7f, motion = 0.4f;
    bool strict = false;                 // STRICT: exakt de hållna tonerna
};
struct Hit { int note = 60; float vel = 0, delay = 0, pan = 0; bool bright = false; };   // delay 0..1 (av 8 ms)

// Kandidater ur de hållna tonerna (128 flaggor): pad = 45–76, puls (strikt läge) = exakta noter.
template <class IsOn>
inline void candidates (IsOn&& on, bool strict, std::vector<int>& pad, std::vector<int>& exact)
{
    bool pc[12] = {};
    pad.clear(); exact.clear();
    for (int n = 0; n < 128; ++n) if (on (n)) { pc[n % 12] = true; exact.push_back (n); }
    if (strict) { pad = exact; return; }
    if (! exact.empty())
        for (int n = 45; n <= 76; ++n) if (pc[n % 12]) pad.push_back (n);
}

// Låtdelens täthet och styrka (1, 1 när låtformen är av).
struct Shape { float dens = 1, vel = 1; };
inline Shape shape (const ijoli::arr::Section& s)
{
    const auto p = (float) s.progress;
    switch (s.part)
    {
        case ijoli::arr::Part::intro:     return { 0.0f, 1.0f };
        case ijoli::arr::Part::build:     return { 0.35f + 0.65f * p, 0.6f + 0.4f * p };
        case ijoli::arr::Part::breakdown: return { 0.45f * (1.0f - 0.5f * p), 0.8f };
        case ijoli::arr::Part::buildup:   return { 0.4f + 1.0f * p, 0.7f + 0.6f * p };
        case ijoli::arr::Part::outro:     return { 1.0f - p, 1.0f - 0.5f * p };
        default:                         return {};
    }
}

struct Rnd   // splitmix: nytt frö per steg
{
    uint64_t s;
    float uni()
    {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z ^= z >> 31;
        return (float) (z >> 40) * (1.0f / 16777216.0f);
    }
    int range (int n) { return n > 0 ? std::min (n - 1, (int) (uni() * (float) n)) : 0; }
};

inline bool stepAt (const Settings& q, long long e, const std::vector<int>& pad, const std::vector<int>& exact, Shape sh, Hit& out)
{
    if (pad.empty()) return false;
    Rnd r { (uint64_t) std::max (0, q.seed) * 0xD1B54A32D192ED03ull ^ (uint64_t) (e + 1000003) * 0xABC98388FB8FAC03ull };
    const float uPlay = r.uni(), uVoice = r.uni(), uOct = r.uni(), uVel = r.uni(), uDelay = r.uni(), uPan = r.uni(), uRatio = r.uni();

    const int steps = std::max (1, q.steps), hits = std::min (std::max (0, q.hits), steps);
    const int s = (int) (((e % steps) + steps) % steps);
    const int ri = (s + std::max (0, q.rot)) % steps;
    const bool hit = (ri * hits) % steps < hits;
    float amt = 0.0f;
    if (hit && uPlay < q.dens * (0.45f + q.motion * 0.8f) * sh.dens) amt = 1.0f;
    else if (! hit && uPlay < q.motion * 0.06f * q.dens * sh.dens) amt = 0.35f;
    if (amt <= 0.0f) return false;

    if (q.strict) out.note = exact[(size_t) std::min ((int) exact.size() - 1, (int) (uVoice * (float) exact.size()))];
    else
    {
        // en av fyra stämmor i paddens läge, en oktav (ibland två) upp
        static constexpr int target[4] { 50, 55, 60, 64 };
        int best[4] {};
        for (int k = 0; k < 4; ++k)
        {
            int bd = 1000;
            for (int c : pad)
            {
                bool taken = false;
                if (pad.size() >= 4) for (int j = 0; j < k; ++j) taken |= best[j] == c;
                if (! taken && std::abs (c - target[k]) < bd) { bd = std::abs (c - target[k]); best[k] = c; }
            }
        }
        out.note = best[std::min (3, (int) (uVoice * 4.0f))] + 12 + (uOct < 0.35f ? 12 : 0);
    }
    out.note = std::min (127, out.note);
    out.vel = (0.1f + uVel * 0.1f) * amt * sh.vel;
    out.delay = amt >= 1.0f ? uDelay : 0.0f;
    out.pan = (uPan * 2.0f - 1.0f) * 0.6f;
    out.bright = uRatio < 0.2f;
    return true;
}
} // namespace mdl4::pulse
