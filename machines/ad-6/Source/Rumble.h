#pragma once

#include "Voices.h"
#include <vector>

// Rumble (omgjord i v1.1): den rullande basen mellan kickarna i mörk techno.
//   1. Sub: en ton på kickens egen tonhöjd som pulserar på 16-delarna efter varje kick. Fasen är låst till kickens
//      svans, så de två förstärker varandra i stället för att släcka ut varandra.
//   2. Rum: kickens anslag i en tät, mörk efterklang (stereo, utan botten) som ger smuts och djup runt suben.
// Båda viker undan när kicken slår. Amount är ren nivå, efter mättningen.
namespace ad6::dsp
{
struct RumbleParams
{
    float amount = 0;     // 0..1 (0 = av)
    float decay = 0.5f;   // 0..1: korta, separata pulser -> sammanhängande matta (och längre rum)
    float tone = 160;     // Hz, lågpass: bara sub -> mer övertoner och rum
    float drive = 0.4f;   // 0..1 mättning (samma toppnivå, mer övertoner)
    float duck = 0.7f;    // 0..1 hur mycket kicken trycker undan mullret
};

class Rumble
{
public:
    struct Out { float l = 0, r = 0; };

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        static constexpr float ms[numLines] { 31.3f, 37.9f, 43.1f, 53.7f, 61.1f, 71.9f, 83.3f, 97.7f };
        for (size_t i = 0; i < numLines; ++i)
            lines[i].assign ((size_t) std::max (8.0f, ms[i] * 0.001f * sr) + 1, 0.0f);
        reset();
    }

    void reset()
    {
        for (auto& l : lines) std::fill (l.begin(), l.end(), 0.0f);
        pos.fill (0);
        damp.fill (0);
        lastDecay = -1.0f;
        for (auto* f : { &roomIn, &subLp, &subLp2, &subHp, &roomLpL, &roomLpR, &roomHpL, &roomHpR }) f->reset();
        amt = env = target = duckEnv = phase = offset = level = 0;
        pulse = numPulses;
        sinceKick = 0;
    }

    // Kicken slår. strength: velocity och Level. sixteenth: sekunder. swing: 0..1 som sekvenserarens.
    void kick (float strength, double sixteenth, float swing) noexcept
    {
        level = strength;
        step = std::max (0.02, sixteenth) * sr;
        swingDelay = (double) swing * step / 3.0;
        sinceKick = 0;
        pulse = 0;
        target = 0;
        duckHold = (int) (0.45 * step);
        ducking = true;
        offset = phase - std::floor (phase);          // glid in i kickens nya fas i stället för att hoppa
        if (offset > 0.5f) offset -= 1.0f;
    }

    // in: kickens torra signal. kickPhase/kickHz: kickens oscillator (fasen gäller bara när kickActive).
    Out process (float in, const RumbleParams& p, bool kickActive, float kickPhase, float kickHz) noexcept
    {
        amt += 0.002f * (p.amount - amt);
        if (p.amount <= 0.0001f && amt < 1.0e-4f)
        {
            amt = 0;
            if (p.amount <= 0.0f)
            {
                if (! idle) { idle = true; for (auto* f : { &roomIn, &subLp, &subLp2, &subHp, &roomLpL, &roomLpR, &roomHpL, &roomHpR }) f->reset(); damp.fill (0); clearAt = clearPos = 0; }
                clearSome();   // rummet töms lite i taget, så att en gammal svans inte kommer tillbaka när Amount höjs
                pulse = numPulses; target = env = 0; return {};
            }
        }

        idle = false;

        // ---- pulser: 16-delarna efter kicken, stigande in mot nästa slag. Utan ny kick klingar de ut.
        const float dec = std::clamp (p.decay, 0.0f, 1.0f);
        if (pulse < numPulses && (double) sinceKick >= (pulse + 1) * step + (pulse % 2 == 0 ? swingDelay : 0.0))
        {
            static constexpr float shape[] { 0.72f, 0.86f, 1.0f };
            target = pulse < 3 ? shape[pulse] : 0.8f * std::pow (0.35f + 0.5f * dec, (float) (pulse - 2));
            rising = true;
            ++pulse;
        }
        ++sinceKick;
        if (rising)
        {
            env += (target * 1.05f - env) * (1.0f - std::exp (-1.0f / (0.008f * sr)));
            if (env >= target) rising = false;
        }
        else
            env *= std::exp (-1.0f / (float) (step * (0.28 + 2.2 * dec * dec)));

        // ---- ducking: ner på några millisekunder, håll under kickens kropp, upp igen före första pulsen
        if (ducking && --duckHold <= 0) ducking = false;
        duckEnv += ((ducking ? 1.0f : 0.0f) - duckEnv) * (1.0f - std::exp (-1.0f / (ducking ? 0.003f * sr : (float) (0.22 * step))));
        const float duck = 1.0f - std::clamp (p.duck, 0.0f, 1.0f) * duckEnv;

        // ---- sub
        if (kickActive)
        {
            offset *= std::exp (-1.0f / (0.02f * sr));
            phase = kickPhase + offset;
        }
        else
        {
            phase += kickHz / sr;
            if (phase >= 1.0f) phase -= 1.0f;
        }
        const float d = std::clamp (p.drive, 0.0f, 1.0f), g = 1.0f + 7.0f * d * d, bias = 0.35f * d;
        const float cut = std::max (p.tone, kickHz * 1.4f);
        float sub = (std::tanh (g * std::sin (twoPi * phase) * env + bias) - std::tanh (bias)) / std::tanh (g);
        sub = subLp.process (sub, cut, 0.7f, sr)[0];
        sub = subLp2.process (sub, cut, 0.6f, sr)[0];
        sub = subHp.process (sub, 24.0f, 0.7f, sr)[2];

        // ---- rum
        if (std::abs (dec - lastDecay) > 1.0e-6f)
        {
            lastDecay = dec;
            const float t60 = 0.35f * std::pow (8.0f, dec);   // 0,35–2,8 s
            for (size_t i = 0; i < numLines; ++i)
                gains[i] = std::pow (10.0f, -3.0f * (float) lines[i].size() / (t60 * sr));
        }
        const float send = roomIn.process (in, 90.0f, 0.7f, sr)[2] * 0.5f;
        std::array<float, numLines> o {};
        float sum = 0;
        for (size_t i = 0; i < numLines; ++i) sum += o[i] = lines[i][pos[i]];
        for (size_t i = 0; i < numLines; ++i)
        {
            damp[i] += 0.3f * (o[i] - sum * (2.0f / (float) numLines) - damp[i]);   // Householder-matris, mörk
            lines[i][pos[i]] = send + damp[i] * gains[i];
            if (++pos[i] >= lines[i].size()) pos[i] = 0;
        }
        const float roomCut = std::min (p.tone * 2.2f, 1200.0f), rg = 1.0f + 5.0f * d;
        auto room = [&] (float x, Svf& lp, Svf& hp)
        {
            x = std::tanh (lp.process (x, roomCut, 0.7f, sr)[0] * rg) / std::sqrt (rg);
            return hp.process (x, 80.0f, 0.7f, sr)[2];       // bottnen är subens: mono och ren
        };
        const float rl = room (o[0] - o[2] + o[4] - o[6], roomLpL, roomHpL);
        const float rr = room (o[1] - o[3] + o[5] - o[7], roomLpR, roomHpR);

        const float gain = amt * duck;
        const float s = sub * 0.55f * level;                 // rummet följer redan kickens nivå
        return { gain * (s + 0.55f * rl), gain * (s + 0.55f * rr) };
    }

private:
    void clearSome() noexcept
    {
        for (int left = 64; left > 0 && clearAt < numLines; --left)
        {
            lines[clearAt][clearPos] = 0.0f;
            if (++clearPos >= lines[clearAt].size()) { clearPos = 0; ++clearAt; }
        }
    }

    static constexpr size_t numLines = 8;
    static constexpr int numPulses = 11;
    float sr = 44100.0f;
    std::array<std::vector<float>, numLines> lines;
    std::array<size_t, numLines> pos {};
    std::array<float, numLines> damp {}, gains {};
    Svf roomIn, subLp, subLp2, subHp, roomLpL, roomLpR, roomHpL, roomHpR;
    float lastDecay = -1.0f, amt = 0, env = 0, target = 0, duckEnv = 0, phase = 0, offset = 0, level = 0;
    double step = 5000.0, swingDelay = 0;
    int pulse = numPulses, duckHold = 0;
    int64_t sinceKick = 0;
    bool rising = false, ducking = false, idle = true;
    size_t clearAt = numLines, clearPos = 0;
};
} // namespace ad6::dsp
