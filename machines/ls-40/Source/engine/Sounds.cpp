#include "Sounds.h"
#include "Dsp.h"
#include <array>
#include <mutex>

namespace ls40::sounds
{
namespace
{
    constexpr float kRate = 48000.0f;
    using Buf = SampleBuf;

    void normalise (Buf& b)
    {
        float pk = 0.0f;
        for (float v : b.l) pk = std::max (pk, std::fabs (v));
        for (float v : b.r) pk = std::max (pk, std::fabs (v));
        if (pk <= 1.0e-9f) return;
        const float g = std::min (12.0f, 0.9f / pk);
        for (auto& v : b.l) v *= g;
        for (auto& v : b.r) v *= g;
    }

    // Vind i byar + is som knakar.
    Buf iceField()
    {
        Rng r; r.seed (101);
        const int N = (int) (kRate * 16);
        Buf b; b.l.assign ((size_t) N, 0.0f); b.r.assign ((size_t) N, 0.0f);
        for (auto* ch : { &b.l, &b.r })
        {
            float lp1 = 0, lp2 = 0, bp = 0, bpv = 0, cut = 600, tc = 600, gust = 0.5f, tg = 0.5f;
            for (int i = 0; i < N; ++i)
            {
                if (i % 2048 == 0) { tc = 200.0f + r.uni() * 1300.0f; tg = 0.25f + r.uni() * 0.75f; }
                cut += (tc - cut) * 0.00004f; gust += (tg - gust) * 0.00003f;
                const float w = r.bi(); lp1 += (w - lp1) * 0.08f; lp2 += (lp1 - lp2) * 0.08f;
                const float f = 2.0f * std::sin (kPi * cut / kRate), q = 0.35f;
                bp += f * bpv; bpv += f * (lp2 * 3.0f - bp - q * bpv);
                (*ch)[(size_t) i] = (bpv * 0.9f + lp2 * 0.6f) * gust;
            }
        }
        for (int k = 0; k < 70; ++k)
        {
            const int at = (int) (r.uni() * (float) (N - (int) kRate));
            const int len = (int) (kRate * (0.004f + r.uni() * 0.03f));
            const float a = 0.15f + r.uni() * 0.5f, pan = r.uni();
            float hp = 0, prev = 0;
            for (int j = 0; j < len; ++j)
            {
                const float x = r.bi() * std::exp (-(float) j / ((float) len * 0.25f));
                hp = 0.7f * (hp + x - prev); prev = x;
                b.l[(size_t) (at + j)] += hp * a * (1.0f - pan);
                b.r[(size_t) (at + j)] += hp * a * pan;
            }
        }
        return b;
    }

    struct Biquad
    {
        float b0 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        void bandpass (float fr, float q)
        {
            const float w = kTwoPi * fr / kRate, al = std::sin (w) / (2.0f * q), a0 = 1.0f + al;
            b0 = al / a0; b2 = -al / a0; a1 = -2.0f * std::cos (w) / a0; a2 = (1.0f - al) / a0;
        }
        float run (float x)
        {
            const float y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        }
    };

    // Mumlande röster i en avlägsen radio (formanter på en pulståg, inga riktiga ord).
    Buf nightRadio()
    {
        Rng r; r.seed (202);
        const int N = (int) (kRate * 14);
        static const float V[7][3] = { { 730, 1090, 2440 }, { 270, 2290, 3010 }, { 300, 870, 2240 }, { 530, 1840, 2480 },
                                       { 570, 840, 2410 }, { 440, 1020, 2240 }, { 640, 1190, 2390 } };
        std::vector<float> out ((size_t) N, 0.0f);
        Biquad F[3];
        float cur[3] = { V[0][0], V[0][1], V[0][2] }; const float* tgt = V[0];
        float ph = 0, f0 = 130, base = 130, env = 0;
        int syl = 0, sylLen = 1, seg = 0; bool talking = true;
        for (int i = 0; i < N; ++i)
        {
            if (--syl <= 0)
            {
                if (--seg <= 0) { talking = r.uni() < 0.72f; seg = talking ? 3 + r.range (9) : 1; base = 95.0f + r.uni() * 90.0f; }
                sylLen = syl = (int) (kRate * (talking ? 0.11f + r.uni() * 0.24f : 0.3f + r.uni() * 0.7f));
                tgt = V[r.range (7)];
            }
            const float p = 1.0f - (float) syl / (float) sylLen;
            const float e = talking ? std::pow (std::sin (kPi * p), 0.6f) : 0.0f;
            env += (e - env) * 0.004f;
            for (int k = 0; k < 3; ++k) cur[k] += (tgt[k] - cur[k]) * 0.0015f;
            if (i % 32 == 0) for (int k = 0; k < 3; ++k) F[k].bandpass (cur[k], k ? 9.0f : 6.0f);
            f0 += (base * (1.0f + 0.12f * std::sin ((float) i / kRate * 2.1f + p * 2.0f)) - f0) * 0.002f;
            ph += f0 / kRate; if (ph >= 1.0f) ph -= 1.0f;
            const float src = (ph * 2.0f - 1.0f) * 0.6f + r.bi() * 0.08f;
            out[(size_t) i] = (F[0].run (src) + F[1].run (src) * 0.6f + F[2].run (src) * 0.3f) * env;
        }
        Buf b; b.l.assign ((size_t) N, 0.0f); b.r.assign ((size_t) N, 0.0f);
        float h = 0, pr = 0, lo = 0;
        for (int i = 0; i < N; ++i)
        {
            const float x = out[(size_t) i] * (0.8f + 0.2f * std::sin ((float) i / kRate * kTwoPi * 0.7f));
            h = 0.96f * (h + x - pr); pr = x; lo += (h - lo) * 0.35f;
            const float v = lo * 1.6f + r.bi() * 0.012f;
            b.l[(size_t) i] = v; b.r[(size_t) i] = v * 0.92f;
        }
        return b;
    }

    // Långsam kör/orkester i C moll (transponeras till tonarten).
    Buf choir()
    {
        Rng r; r.seed (303);
        const int N = (int) (kRate * 16);
        Buf b; b.l.assign ((size_t) N, 0.0f); b.r.assign ((size_t) N, 0.0f);
        const int root = 36;
        const int notes[5] = { root, root + 7, root + 15, root + 19, root + 26 };
        constexpr int T = 2048;
        std::vector<float> tab (T + 1);
        for (int i = 0; i <= T; ++i)
        {
            float v = 0;
            for (int h = 1; h <= 14; ++h)
            {
                const float fr = (float) h * 110.0f;
                const float form = std::exp (-std::pow ((fr - 700.0f) / 380.0f, 2.0f)) + 0.6f * std::exp (-std::pow ((fr - 1150.0f) / 300.0f, 2.0f)) + 0.25f;
                v += std::sin (kTwoPi * (float) h * (float) i / (float) T) * form / std::pow ((float) h, 0.7f);
            }
            tab[(size_t) i] = v * 0.22f;
        }
        for (int ni = 0; ni < 5; ++ni)
            for (int v = 0; v < 3; ++v)
            {
                const float f = mtof ((float) notes[ni]) * (1.0f + (float) (v - 1) * 0.0035f);
                const float pan = 0.5f + (r.uni() - 0.5f) * 0.8f, vr = 4.6f + r.uni() * 0.8f, vp = r.uni() * 6.0f;
                const float sw = 0.05f + r.uni() * 0.08f, swp = r.uni() * 6.0f, g = 0.09f / (1.0f + (float) ni * 0.15f);
                double ph = r.uni();
                for (int i = 0; i < N; ++i)
                {
                    const float t = (float) i / kRate;
                    ph += f * (1.0f + 0.003f * std::sin (kTwoPi * vr * t + vp)) / kRate; ph -= std::floor (ph);
                    const float x = (float) ph * (float) T; const int xi = (int) x;
                    const float s = tab[(size_t) xi] + (tab[(size_t) xi + 1] - tab[(size_t) xi]) * (x - (float) xi);
                    const float a = g * (0.55f + 0.45f * std::sin (kTwoPi * sw * t + swp)) * std::min ({ 1.0f, t / 1.5f, (16.0f - t) / 1.5f });
                    b.l[(size_t) i] += s * a * (1.0f - pan); b.r[(size_t) i] += s * a * pan;
                }
            }
        float l1 = 0, l2 = 0;
        for (int i = 0; i < N; ++i)
        {
            l1 += (b.l[(size_t) i] - l1) * 0.25f; l2 += (b.r[(size_t) i] - l2) * 0.25f;
            const float hs = r.bi() * 0.004f;
            b.l[(size_t) i] = l1 + hs; b.r[(size_t) i] = l2 + hs;
        }
        return b;
    }

    // Klockor över vatten + mistlur (C, transponeras).
    Buf harbour()
    {
        Rng r; r.seed (404);
        const int N = (int) (kRate * 16);
        Buf b; b.l.assign ((size_t) N, 0.0f); b.r.assign ((size_t) N, 0.0f);
        const int pent[7] = { 0, 3, 5, 7, 10, 12, 15 };
        float t = 0.4f;
        while (t < 15.0f)
        {
            const int n = 48 + pent[r.range (7)] + (r.uni() < 0.3f ? 12 : 0);
            const float f = mtof ((float) n);
            const int at = (int) (t * kRate), len = std::min (N - at, (int) (kRate * 5));
            const float pan = 0.2f + r.uni() * 0.6f, a = 0.18f + r.uni() * 0.2f, ratio = r.uni() < 0.5f ? 3.5f : 2.76f;
            for (int j = 0; j < len; ++j)
            {
                const float tt = (float) j / kRate, e = std::exp (-tt * 0.9f);
                const float m = std::sin (kTwoPi * f * ratio * tt) * 2.2f * std::exp (-tt * 3.0f);
                const float s = std::sin (kTwoPi * f * tt + m) * e * a * std::min (1.0f, (float) j / 40.0f);
                b.l[(size_t) (at + j)] += s * (1.0f - pan); b.r[(size_t) (at + j)] += s * pan;
            }
            t += 1.4f + r.uni() * 2.8f;
        }
        for (float st : { 1.5f, 9.0f })
        {
            const float f = mtof (24.0f); const int at = (int) (st * kRate), len = (int) (kRate * 4.2f);
            float ph = 0, lp = 0;
            for (int j = 0; j < len && at + j < N; ++j)
            {
                const float tt = (float) j / kRate;
                ph += f * (1.0f + 0.004f * std::sin (tt * 3.0f)) / kRate; ph -= std::floor (ph);
                lp += (ph * 2.0f - 1.0f - lp) * 0.03f;
                const float e = std::min (1.0f, tt / 0.8f) * std::min (1.0f, (4.2f - tt) / 1.2f);
                b.l[(size_t) (at + j)] += lp * e * 0.5f; b.r[(size_t) (at + j)] += lp * e * 0.45f;
            }
        }
        for (int i = 0; i < N; ++i) { const float w = r.bi() * 0.006f; b.l[(size_t) i] += w; b.r[(size_t) i] += w * 0.8f; }
        return b;
    }

    // Låg vibrerande yta (C, transponeras).
    Buf substrate()
    {
        Rng r; r.seed (505);
        const int N = (int) (kRate * 16);
        Buf b; b.l.assign ((size_t) N, 0.0f); b.r.assign ((size_t) N, 0.0f);
        const float f = mtof (24.0f);
        double a = 0, c = 0; float n1 = 0, n2 = 0;
        for (int i = 0; i < N; ++i)
        {
            const float t = (float) i / kRate;
            a += f / kRate; c += f * 1.003f / kRate; a -= std::floor (a); c -= std::floor (c);
            n1 += (r.bi() - n1) * 0.02f; n2 += (r.bi() - n2) * 0.02f;
            const float s = std::sin (kTwoPi * (float) a) * 0.35f + std::sin (2.0f * kTwoPi * (float) c) * 0.08f;
            const float m = 0.6f + 0.4f * std::sin (kTwoPi * 0.07f * t);
            b.l[(size_t) i] = (s + n1 * 0.9f) * m; b.r[(size_t) i] = (s * 0.95f + n2 * 0.9f) * m;
        }
        return b;
    }

    std::array<Buf, kCount>& store()
    {
        static std::array<Buf, kCount> s;
        return s;
    }
    std::once_flag built;
} // namespace

const char* name (int i)
{
    static const char* n[kCount] = { "ICE FIELD", "NIGHT RADIO", "CHOIR", "HARBOUR", "SUBSTRATE" };
    return n[std::max (0, std::min (kCount - 1, i))];
}

bool keyed (int i) { return i >= 2 && i <= 4; }

void buildAll()
{
    std::call_once (built, []
    {
        auto& s = store();
        s[0] = iceField(); s[1] = nightRadio(); s[2] = choir(); s[3] = harbour(); s[4] = substrate();
        for (auto& b : s) { b.rate = kRate; normalise (b); }
    });
}

const SampleBuf& get (int i)
{
    buildAll();
    return store()[(size_t) std::max (0, std::min (kCount - 1, i))];
}
} // namespace ls40::sounds
