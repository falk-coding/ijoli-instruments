#pragma once
// Gemensamma ljudbyggstenar. Ren C++, ingen grafik.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ijoli::dsp2
{
constexpr float pi = 3.14159265358979f;
inline float clamp (float x, float a, float b) { return std::min (b, std::max (a, x)); }
inline float mix (float a, float b, float t) { return a + (b - a) * t; }
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

struct Rng
{
    uint32_t s = 0x1234567;
    explicit Rng (uint32_t seed = 1) { s = seed * 2654435761u + 77u; if (s == 0) s = 1; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float bi() { return uni() * 2.0f - 1.0f; }
};
// Samma svar för samma tal: allt som slumpas i mönstren räknas ur positionen i låten.
inline float hash01 (int a, int b, int c)
{
    uint32_t h = (uint32_t) a * 374761393u + (uint32_t) b * 668265263u + (uint32_t) c * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    h = (h ^ (h >> 15)) * 2246822519u; h ^= h >> 13;
    return (float) (h >> 8) * (1.0f / 16777216.0f);
}

struct Smooth
{
    float y = 0, k = 1; bool first = true;
    void prepare (double sr, float ms) { k = 1.0f - std::exp (-1.0f / (float) (sr * ms * 0.001)); first = true; }
    float operator() (float x)
    {
        if (first) { y = x; first = false; }
        y += (x - y) * k;
        if (std::abs (x - y) < 1.0e-6f) y = x;
        return y;
    }
};

// Tillståndsvariabelt filter (stabilt även när det svepas).
struct Svf
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0, lp = 0, bp = 0, hp = 0;
    void set (double sr, float hz, float res)
    {
        g = std::tan (pi * clamp (hz, 10.0f, (float) sr * 0.46f) / (float) sr);
        k = 2.0f - 1.96f * clamp (res, 0.0f, 1.0f);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float operator() (float x)
    {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1; s2 = 2.0f * v2 - s2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
        return lp;
    }
    void reset() { s1 = s2 = 0; }
};

struct OnePole
{
    float y = 0, k = 1;
    void set (double sr, float hz) { k = 1.0f - std::exp (-2.0f * pi * std::min (hz, (float) sr * 0.49f) / (float) sr); }
    float lp (float x) { y += (x - y) * k; return y; }
    float hp (float x) { return x - lp (x); }
};

struct DcBlock { float x1 = 0, y1 = 0; float operator() (float x) { const float y = x - x1 + 0.9995f * y1; x1 = x; y1 = y; return y; } };

// Mjuk mättnad med mindre vikning (första ordningens antiderivata).
struct Tanh
{
    float x1 = 0;
    static float integral (float x) { const float a = std::abs (x); return a > 12.0f ? a - 0.693147f : std::log (std::cosh (a)); }
    float operator() (float x)
    {
        const float d = x - x1;
        const float y = std::abs (d) < 1.0e-2f ? std::tanh (0.5f * (x + x1)) : (float) ((integral (x) - integral (x1)) / d);
        x1 = x;
        return y;
    }
};

class Delay
{
public:
    void prepare (int maxSamples) { size_t n = 1; while (n < (size_t) maxSamples + 8) n <<= 1; b.assign (n, 0.0f); mask = n - 1; w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void write (float x) { b[w] = x; w = (w + 1) & mask; }
    float at (int d) const { return b[(w - (size_t) d - 1) & mask]; }           // d = 0: senast skrivna
    float read (float d) const                                                     // kubisk interpolation
    {
        d = std::max (1.0f, std::min (d, (float) mask - 4.0f));
        const int i = (int) d; const float f = d - (float) i;
        const float ym = at (i - 1), y0 = at (i), y1 = at (i + 1), y2 = at (i + 2);
        const float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }
private:
    std::vector<float> b { 0.0f }; size_t mask = 0, w = 0;
};

// Rum: åtta fördröjningar i ett blandande nät, med svag rörelse så att svansen inte ringer.
class Room
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (int i = 0; i < 8; ++i) { line[i].prepare ((int) (0.2 * sr)); ph[i] = (float) i * 0.79f; damp[i] = {}; low[i] = {}; low[i].set (sr, 70.0f); }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) diff[c][i].prepare ((int) (0.03 * sr));
        pre.prepare ((int) (0.1 * sr));
        sz.prepare (sr, 200.0f);
    }
    // size, dark 0..1; freeze = svansen står kvar.
    void set (float size, float dark, bool freeze)
    {
        target = 0.35f + 0.65f * size; frozen = freeze;
        const float t60 = 0.35f * std::pow (45.0f, size);
        for (int i = 0; i < 8; ++i)
        {
            fb[i] = freeze ? 1.0f : std::pow (10.0f, -3.0f * len (i) * target / t60);
            damp[i].set (sr, freeze ? 20000.0f : 14000.0f * std::pow (0.07f, dark));
        }
    }
    void operator() (float inL, float inR, float& outL, float& outR)
    {
        const float s = sz (target);
        pre.write ((inL + inR) * 0.5f);
        const float early = frozen ? 0.0f : pre.read ((float) (0.012 * sr) * (0.4f + s));
        float x[2] = { frozen ? 0.0f : 0.6f * inL + 0.4f * early, frozen ? 0.0f : 0.6f * inR + 0.4f * early };
        static constexpr float dt[4] { 0.0043f, 0.0067f, 0.0091f, 0.0127f };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 4; ++i)
            {
                const float d = diff[c][i].at ((int) (dt[i] * (c ? 1.07f : 1.0f) * (float) sr));
                const float v = x[c] - 0.62f * d;
                diff[c][i].write (v);
                x[c] = d + 0.62f * v;
            }
        float y[8];
        for (int i = 0; i < 8; ++i)
        {
            ph[i] += (0.23f + 0.071f * (float) i) * 2.0f * pi / (float) sr; if (ph[i] > 2.0f * pi) ph[i] -= 2.0f * pi;
            const float mod = frozen ? 0.0f : (float) sr * 0.00022f * std::sin (ph[i]);
            float v = line[i].read (len (i) * s * (float) sr + mod);
            if (! frozen) { v = damp[i].lp (v); v -= low[i].lp (v) * 0.5f; }
            y[i] = v * fb[i];
        }
        outL = (y[0] - y[2] + y[4] - y[6]) * 0.5f; outR = (y[1] - y[3] + y[5] - y[7]) * 0.5f;
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h << 1)
                for (int j = i; j < i + h; ++j) { const float a = y[j], b = y[j + h]; y[j] = a + b; y[j + h] = a - b; }
        for (int i = 0; i < 8; ++i) line[i].write (y[i] * 0.35355339f + x[i & 1] * 0.5f);
    }
private:
    static float len (int i) { static constexpr float t[8] { 0.0371f, 0.0411f, 0.0533f, 0.0597f, 0.0713f, 0.0797f, 0.0971f, 0.1093f }; return t[i]; }
    double sr = 48000; float target = 0.7f, fb[8] {}, ph[8] {}; bool frozen = false;
    Delay line[8], diff[2][4], pre; OnePole damp[8], low[8]; Smooth sz;
};

// Bandeko: tiden glider som på en riktig bandspelare, varje varv blir mörkare och lite mer mättat.
class TapeEcho
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& d : d2) d.prepare ((int) (4.2 * sr));
        for (int c = 0; c < 2; ++c) { lo[c] = {}; hi[c] = {}; hi[c].set (sr, 110.0f); last[c] = 0; }
        time.prepare (sr, 180.0f); p1 = p2 = 0;
    }
    void set (float seconds, float feedback, float dark, float wowAmount, float spread)
    {
        sec = clamp (seconds, 0.01f, 4.0f); fb = feedback; wow = wowAmount; cross = spread;
        for (auto& f : lo) f.set (sr, 12000.0f * std::pow (0.06f, dark));
    }
    void operator() (float inL, float inR, float& outL, float& outR)
    {
        const float t = time (sec) * (float) sr;
        p1 += 0.55f * 2.0f * pi / (float) sr; if (p1 > 2.0f * pi) p1 -= 2.0f * pi;
        p2 += 6.1f * 2.0f * pi / (float) sr;  if (p2 > 2.0f * pi) p2 -= 2.0f * pi;
        const float m = wow * (float) sr * (0.0016f * std::sin (p1) + 0.00011f * std::sin (p2));
        const float out[2] = { d2[0].read (t + m), d2[1].read (t - m * 0.7f) };
        const float in[2] = { mix (inL, (inL + inR) * 0.7f, cross), mix (inR, 0.0f, cross) };   // cross = studsar mellan sidorna
        for (int c = 0; c < 2; ++c)
        {
            float x = in[c] + fb * mix (out[c], out[1 - c], cross);
            x = hi[c].hp (lo[c].lp (x));
            d2[c].write (std::tanh (x * 0.8f) * 1.25f);
        }
        outL = out[0]; outR = out[1];
    }
private:
    double sr = 48000; Delay d2[2]; OnePole lo[2], hi[2]; Smooth time;
    float sec = 0.3f, fb = 0.4f, wow = 0, cross = 0, p1 = 0, p2 = 0, last[2] {};
};

// Skydd på slutet: under -1 dB händer ingenting.
struct Guard
{
    float env = 1, rel = 0.001f;
    void prepare (double sr) { rel = 1.0f - std::exp (-1.0f / (float) (0.12 * sr)); env = 1; }
    void operator() (float& l, float& r)
    {
        const float p = std::max (std::abs (l), std::abs (r)), want = p > 0.89f ? 0.89f / p : 1.0f;
        env = want < env ? want : env + (want - env) * rel;
        if (env > 0.99999f) env = 1.0f;
        if (env < 1.0f) { l *= env; r *= env; }
        if (! std::isfinite (l) || ! std::isfinite (r)) l = r = 0;
    }
};

// Notvärden i fjärdedelar, gemensam lista för eko, mönster och LFO.
struct Division { const char* name; double beats; };
} // namespace ijoli::dsp2
