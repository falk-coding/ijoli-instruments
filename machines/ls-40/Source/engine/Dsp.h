#pragma once
// Små DSP-byggstenar utan beroenden. Allt är deterministiskt.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ls40
{
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float mtof (float m) { return 440.0f * std::pow (2.0f, (m - 69.0f) / 12.0f); }
inline float clampf (float v, float a, float b) { return std::min (b, std::max (a, v)); }
inline float tcCoef (float seconds, float rate) { return seconds <= 0 ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * rate)); }

// xorshift64 – snabb och reproducerbar.
struct Rng
{
    uint64_t s = 0x9E3779B97F4A7C15ull;
    void seed (uint64_t v)
    {
        s = v * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull;
        if (s == 0) s = 1;
        next(); next();
    }
    uint64_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    float uni() { return (float) (next() >> 40) * (1.0f / 16777216.0f); } // [0,1)
    float bi() { return uni() * 2.0f - 1.0f; }
    int range (int n) { return n > 0 ? std::min (n - 1, (int) (uni() * (float) n)) : 0; }
};

struct Pink
{
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    float next (Rng& r)
    {
        const float w = r.bi();
        b0 = 0.99886f * b0 + w * 0.0555179f; b1 = 0.99332f * b1 + w * 0.0750759f;
        b2 = 0.96900f * b2 + w * 0.1538520f; b3 = 0.86650f * b3 + w * 0.3104856f;
        b4 = 0.55000f * b4 + w * 0.5329522f; b5 = -0.7616f * b5 - w * 0.0168980f;
        const float y = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f) * 0.11f;
        b6 = w * 0.115926f;
        return y;
    }
};

struct Osc
{
    float ph = 0, inc = 0;
    static float blep (float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    void adv() { ph += inc; if (ph >= 1.0f) ph -= 1.0f; }
    float saw() { const float y = 2.0f * ph - 1.0f - blep (ph, inc); adv(); return y; }
    float tri() { const float y = 4.0f * std::fabs (ph - 0.5f) - 1.0f; adv(); return y; }
    float sine() { const float y = std::sin (kTwoPi * ph); adv(); return y; }
};

// Lågfrekvent sinus (kontrollhastighet).
struct Lfo
{
    float ph = 0, rate = 0.1f;
    float tick (float dt) { ph += rate * dt; if (ph >= 1.0f) ph -= std::floor (ph); return std::sin (kTwoPi * ph); }
};

// TPT state variable filter.
struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1.4f;
    void set (float fc, float q, float sr)
    {
        fc = clampf (fc, 10.0f, sr * 0.45f);
        const float g = std::tan (kPi * fc / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    struct Out { float lp, bp, hp; };
    Out run (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        return { v2, v1 * k, v0 - k * v1 - v2 };
    }
    float lp (float v) { return run (v).lp; }
    void clear() { ic1 = ic2 = 0; }
};

// Fördröjningslinje med bråkdelsläsning.
struct DelayLine
{
    std::vector<float> buf; int w = 0;
    void init (int n) { buf.assign ((size_t) std::max (4, n), 0.0f); w = 0; }
    void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    float read (float d) const
    {
        const int n = (int) buf.size();
        d = clampf (d, 1.0f, (float) (n - 2));
        float rp = (float) w - d; while (rp < 0) rp += (float) n;
        if (rp >= (float) n) rp = 0.0f;      // w - d strax under noll avrundas till n: då läste vi förbi slutet
        const int i0 = (int) rp; const int i1 = (i0 + 1) % n; const float f = rp - (float) i0;
        return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * f;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
};

struct Allpass
{
    DelayLine d; int len = 1; float g = 0.7f;
    void init (int n, float gain) { d.init (n + 2); len = n; g = gain; }
    float run (float x)
    {
        const float z = d.read ((float) len);
        const float v = x + g * z;
        d.push (v);
        return z - g * v;
    }
};
} // namespace ls40
