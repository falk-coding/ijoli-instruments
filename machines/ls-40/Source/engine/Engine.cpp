#include "Engine.h"

namespace ls40
{
namespace
{
    constexpr float kFdnMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.9f, 59.3f, 67.1f, 73.3f };
    constexpr float kBreathHz[4] = { 0.031f, 0.047f, 0.059f, 0.071f };

    inline float onePole (float hz, float sr) { return 1.0f - std::exp (-kTwoPi * hz / sr); }
}

// ------------------------------------------------------------------ rum (FDN, 8 linjer)
void Engine::Fdn::init (float rate, float preMs)
{
    for (int k = 0; k < N; ++k)
    {
        d[k].init ((int) (rate * 0.8f));
        base[k] = kFdnMs[k] * rate / 1000.0f;
        len[k] = base[k];
        lp[k] = 0.0f;
        g[k] = 0.0f;
    }
    const float s = rate / 48000.0f;
    apL[0].init ((int) (142 * s), 0.6f); apL[1].init ((int) (379 * s), 0.6f);
    apR[0].init ((int) (107 * s), 0.6f); apR[1].init ((int) (277 * s), 0.6f);
    pre.init ((int) (rate * 0.1f) + 4);
    preLen = std::max (1, (int) (preMs * rate / 1000.0f));
}

void Engine::Fdn::set (float scale, float t60, float dampHz, float rate)
{
    for (int k = 0; k < N; ++k)
    {
        len[k] += (base[k] * scale - len[k]) * 0.02f;
        g[k] = std::pow (10.0f, -3.0f * len[k] / (t60 * rate));
    }
    damp = onePole (dampHz, rate);
}

void Engine::Fdn::process (float inL, float inR, float& oL, float& oR, float mod)
{
    // predelay (mono summa för fördröjningen, stereo bevaras via diffusorerna)
    pre.push (inL - inR);
    const float side = pre.read ((float) preLen);
    const float mid = inL + inR;
    const float a = apL[1].run (apL[0].run ((mid + side) * 0.5f));
    const float b = apR[1].run (apR[0].run ((mid - side) * 0.5f));
    float y[N];
    for (int k = 0; k < N; ++k)
    {
        const float m = k == 0 ? mod : (k == 1 ? -mod : 0.0f);
        const float raw = d[k].read (len[k] + m);
        lp[k] += (raw - lp[k]) * damp;
        y[k] = lp[k] * g[k];
    }
    for (int h = 1; h < N; h <<= 1)                     // Hadamard (snabb)
        for (int i = 0; i < N; i += h * 2)
            for (int j = i; j < i + h; ++j)
            {
                const float x0 = y[j], x1 = y[j + h];
                y[j] = x0 + x1; y[j + h] = x0 - x1;
            }
    for (int k = 0; k < N; ++k) d[k].push (y[k] * 0.35355339f + ((k & 1) ? b : a) * 0.5f);
    oL = (lp[0] + lp[2] + lp[4] + lp[6]) * 0.5f;
    oR = (lp[1] + lp[3] + lp[5] + lp[7]) * 0.5f;
}

// ------------------------------------------------------------------ uppstart
void Engine::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    ctlDt = (float) kCtl / sr;
    sounds::buildAll();
    for (int i = 0; i <= 512; ++i) hann[i] = 0.5f - 0.5f * std::cos (kTwoPi * (float) i / 512.0f);

    space.init (sr, 35.0f);
    freeze.init (sr, 0.0f);
    echoL.init ((int) (sr * 1.5f)); echoR.init ((int) (sr * 1.5f));
    spaceMod.rate = 0.13f;
    dLfo.rate = 0.043f;
    for (int i = 0; i < kLayers; ++i) { lay[i].breath.rate = kBreathHz[i]; lay[i].breath.ph = 0.25f * (float) i; }
    limRel = std::exp (-1.0f / (0.5f * sr));
    for (auto& v : vo) v = Voice();
    sustain = false;
    holdMute = true; wasHold = false; holdTimer = 0.0f;   // HOLD fångar från första tonen, inte från tystnaden före den
    maxEnv = 0.0f; activeCount = 0;
    for (int i = 0; i < kLayers; ++i) { user[i] = userNext[(size_t) i].load (std::memory_order_acquire); resolveSource (i); }
    sCutLog = std::log (clampf (p.cutoff, 20.0f, 20000.0f)); sRes = p.reso;
    resetGenerative();
    ctlCount = 0;
    control();
}

void Engine::resetGenerative()
{
    rng.seed ((uint64_t) p.seed);
    noise.seed ((uint64_t) p.seed * 7 + 3);
    for (int i = 0; i < kLayers; ++i)
    {
        auto& L = lay[i];
        L.pos = 0.0;
        L.nextSpawn = (double) i * 0.05 * sr;
        for (auto& g : L.g) g.on = false;
    }
    for (auto& e : ev) { e.on = false; for (auto& g : e.g) g.on = false; }
    nextEvent = 3.0 * sr;
}

// ------------------------------------------------------------------ toner (upp till 8 samtidigt)
void Engine::noteOn (int note, float velocity)
{
    if (note < 0 || note > 127) return;
    if (holdMute) { holdMute = false; wasHold = false; }                              // ny ton efter stopp: HOLD fångar på nytt
    Voice* v = nullptr;
    for (auto& x : vo) if (x.note == note) { v = &x; break; }                         // samma ton: spela om
    if (v == nullptr) for (auto& x : vo) if (! x.held && x.env < 1.0e-4f) { v = &x; break; }
    if (v == nullptr) { v = &vo[0]; for (auto& x : vo) if (x.age < v->age) v = &x; }  // stjäl äldsta
    v->note = note;
    v->vel = clampf (0.35f + 0.65f * velocity, 0.0f, 1.0f);
    v->target = 1.0f;
    v->held = true;
    v->sus = false;
    v->age = ++voiceClock;
    songEnded = wasOutro = false;
}

void Engine::noteOff (int note)
{
    for (auto& x : vo)
        if (x.note == note && x.held)
        {
            if (sustain) x.sus = true;
            else { x.held = false; x.target = 0.0f; }
        }
}

void Engine::allNotesOff()
{
    sustain = false;
    for (auto& x : vo) { x.held = x.sus = false; x.target = 0.0f; }
}

void Engine::setSustain (bool down)
{
    sustain = down;
    if (! down) for (auto& x : vo) if (x.sus) { x.sus = false; x.held = false; x.target = 0.0f; }
}

int Engine::lowestActive() const
{
    int n = 999;
    for (const auto& x : vo) if (x.note >= 0 && (x.held || x.env > 1.0e-3f)) n = std::min (n, x.note);
    return n == 999 ? -1 : n;
}

int Engine::pickVoice()
{
    int cand[kVoices], n = 0;
    for (int i = 0; i < kVoices; ++i) if (vo[i].note >= 0 && (vo[i].held || vo[i].env > 1.0e-3f)) cand[n++] = i;
    return n == 0 ? -1 : cand[rng.range (n)];
}

void Engine::setTransport (const Transport& t)
{
    // DAW:en stoppar: släpp allt och tona ut ett fryst HOLD-rum, även om DAW:en inte skickar note-off
    if (t.valid && ! t.playing && wasPlaying) { allNotesOff(); holdMute = true; }
    if (t.valid && t.playing && ! wasPlaying) resetGenerative();     // bounce = uppspelning
    wasPlaying = t.valid && t.playing;
    tr = t;
    songPpq = t.ppq;
}

// Introt väcker ett lager i taget på avstånd, breaken växer och kommer närmare, dropet är rattarnas egna värden.
Engine::SongMix Engine::songTarget (const ijoli::arr::Section& s)
{
    const auto x = (float) s.progress;
    auto mix = [x] (float a, float b) { return a + (b - a) * x; };
    SongMix m;
    auto layers = [&m] (float t) { for (int i = 1; i < kLayers; ++i) m.layer[i] = clampf ((t - 0.2f * (float) i) / 0.3f, 0.0f, 1.0f); };
    switch (s.part)
    {
        case ijoli::arr::Part::intro:     layers (x); m.far = mix (0.35f, 0.15f); m.drone = mix (0.2f, 0.8f); break;
        case ijoli::arr::Part::build:     m.far = mix (0.15f, 0.0f); m.drone = mix (0.8f, 1.0f); break;
        case ijoli::arr::Part::breakdown: m.far = mix (0.0f, -0.3f); m.drone = mix (1.0f, 1.4f); m.mystery = mix (1.2f, 1.8f); m.weather = mix (1.0f, 1.5f); break;
        case ijoli::arr::Part::buildup:   m.far = mix (-0.3f, -0.45f); m.drone = mix (1.4f, 1.1f); m.mystery = 1.8f; m.weather = mix (1.5f, 2.0f); break;
        case ijoli::arr::Part::outro:     layers (1.0f - x); m.far = mix (0.0f, 0.45f); m.drone = mix (1.0f, 0.5f);
                                         m.vol = x < 0.5f ? 1.0f : std::cos ((x - 0.5f) * kPi); break;
        default: break;
    }
    return m;
}

void Engine::resolveSource (int i)
{
    auto& L = lay[i];
    const int src = p.layer[i].src;
    const SampleBuf* nb = nullptr;
    if (src >= 0 && src < sounds::kCount) nb = &sounds::get (src);
    else nb = user[i];
    if (nb != nullptr && nb->l.size() < 64) nb = nullptr;
    L.buf = nb;
}

// ------------------------------------------------------------------ korn
float Engine::readBuf (const std::vector<float>& v, double pos)
{
    const auto n = (double) v.size();
    if (pos < 0.0 || pos >= n - 1.0) return 0.0f;
    const auto i = (size_t) pos;
    const float f = (float) (pos - (double) i);
    return v[i] + (v[i + 1] - v[i]) * f;
}

float Engine::window (int age, int len) const
{
    const float x = (float) age / (float) std::max (1, len) * 512.0f;
    const int i = std::min (511, (int) x);
    return hann[i] + (hann[i + 1] - hann[i]) * (x - (float) i);
}

void Engine::spawnGrain (int i)
{
    auto& L = lay[i];
    const SampleBuf* b = L.buf;
    const auto& lp = p.layer[i];
    const int vi = pickVoice();
    const float durSec = 0.42f * (0.75f + 0.5f * rng.uni());
    if (vi < 0) { L.nextSpawn += durSec / 3.2f * sr; return; }
    const int nAct = std::max (1, std::min (6, activeCount));
    const float clock = (float) (sampleClock / sr);
    const float wow = 1.0f + p.weather * (0.007f * std::sin (clock * kTwoPi * 0.31f + (float) i * 1.7f) + (rng.uni() - 0.5f) * 0.003f);
    float rate = std::pow (2.0f, (lp.pitch + lp.fine / 100.0f) / 12.0f) * wow;
    rate *= std::pow (2.0f, ((float) (vo[vi].note - 60) + p.bend) / 12.0f);            // C4 = originalhöjd, + pitch-hjul
    const double bufDur = (double) b->l.size() / (double) b->rate;
    const double span = (double) (durSec * rate);
    const float st = clampf (lp.stretch + (p.time - 0.5f) * 1.2f, 0.0f, 1.0f);
    const double spray = 0.05 + 0.6 * st;
    const double maxS = std::max (0.01, bufDur - span - 0.01);
    double off = L.pos + ((double) rng.uni() - 0.5) * spray;
    off = std::fmod (std::fmod (off, maxS) + maxS, maxS);

    Grain* slot = &L.g[0];
    for (auto& g : L.g) { if (! g.on) { slot = &g; break; } if (g.age > slot->age) slot = &g; }
    slot->buf = b;
    slot->pos = off * b->rate;
    slot->inc = (double) rate * (double) b->rate / (double) sr;
    slot->len = std::max (16, (int) (durSec * sr));
    // Korta ljud: kornet ska hinna tona ut innan filen tar slut, annars klickar det.
    if (const double left = ((double) b->l.size() - 2.0 - slot->pos) / slot->inc; left < slot->len) slot->len = std::max (16, (int) left);
    slot->age = 0;
    slot->amp = 0.55f * std::pow ((float) nAct, -0.25f);
    slot->voice = vi;
    slot->on = true;

    const double step = durSec / 3.2 / nAct;
    L.pos = std::fmod (L.pos + step * (std::pow (1.0 - st, 2.4) + 0.004), bufDur);
    L.nextSpawn += step * sr;
}

void Engine::spawnEvent()
{
    int cands[kLayers], nc = 0;
    for (int i = 0; i < kLayers; ++i) if (lay[i].buf != nullptr && p.layer[i].on) cands[nc++] = i;
    if (nc == 0) return;
    Event* e = nullptr;
    for (auto& x : ev) if (! x.on) { e = &x; break; }
    if (e == nullptr) return;
    const int li = cands[rng.range (nc)];
    const int vi = pickVoice();
    const int vnote = vi >= 0 ? vo[vi].note : 60;
    static const float pitches[6] = { 0, 0, -5, -12, 7, 12 };
    const float pitch = pitches[rng.range (6)];
    const float lenSec = 1.8f + rng.uni() * 3.2f;
    const float pan = rng.bi() * 0.85f;
    e->buf = lay[li].buf;
    e->inc = std::pow (2.0, (double) (pitch + (float) (vnote - 60)) / 12.0) * (double) e->buf->rate / (double) sr;
    e->src = (double) rng.uni() * (double) e->buf->l.size() / (double) e->buf->rate;
    e->len = (int) (lenSec * sr);
    e->age = 0;
    e->nextGrain = 0;
    const float a = (pan + 1.0f) * kPi * 0.25f;
    e->panL = std::cos (a) * 1.4142f; e->panR = std::sin (a) * 1.4142f;
    const float bp = 700.0f + rng.uni() * 1500.0f;
    e->bpL.set (bp, 1.6f, sr); e->bpR.set (bp, 1.6f, sr);
    for (auto& g : e->g) g.on = false;
    e->on = true;
    eventPan.store (pan, std::memory_order_relaxed);
    eventCount.fetch_add (1, std::memory_order_relaxed);
}

// ------------------------------------------------------------------ kontrollhastighet
void Engine::control()
{
    const float rate = 1.0f / ctlDt;
    const float c = tcCoef (0.08f, rate);

    // låtform: drop och uppstart tar rattarnas värden direkt, övriga delar glider över på någon sekund
    {
        ijoli::arr::Section sec;
        if (p.arrForm > ijoli::arr::off && tr.valid && tr.playing) sec = ijoli::arr::sectionAt (p.arrForm, songPpq, tr.arrStart, tr.arrEnd, tr.barPpq);
        auto t = songTarget (sec);
        // Efter outrot: tyst tills en ny ton spelas, så att svansen inte hoppar upp igen när låten är slut.
        const bool past = p.arrForm > ijoli::arr::off && tr.valid && tr.playing && tr.arrEnd > tr.arrStart && songPpq >= tr.arrEnd;
        if (! past) songEnded = false;
        else if (wasOutro) songEnded = true;
        wasOutro = sec.part == ijoli::arr::Part::outro;
        if (songEnded) t.vol = 0.0f;
        const bool on = sec.part != ijoli::arr::Part::none;
        const float k = ! on || ! songOn || sec.part == ijoli::arr::Part::main ? 1.0f : tcCoef (0.8f, rate);
        songOn = on;
        auto to = [k] (float& v, float target) { v = k >= 1.0f ? target : v + (target - v) * k; };
        for (int i = 0; i < kLayers; ++i) to (sm.layer[i], t.layer[i]);
        to (sm.far, t.far); to (sm.drone, t.drone); to (sm.mystery, t.mystery); to (sm.weather, t.weather); to (sm.vol, t.vol);
    }

    // Vrids MYSTERY upp ska nästa händelse inte vänta på den gamla, långsamma takten.
    if (p.mystery > 0.01f) nextEvent = std::min (nextEvent, 60.0 / (p.mystery * 8.0) * 1.6 * sr);

    // toner: tona in/klinga av
    envA = 1.0f - std::exp (-1.0f / (clampf (p.attack, 0.005f, 10.0f) * sr));
    // RELEASE = tiden till −60 dB (6,9 tidskonstanter)
    envR = 1.0f - std::exp (-1.0f / (clampf (p.release, 0.02f, 30.0f) / 6.9f * sr));
    int nh = 0;
    unsigned long long mask[2] = { 0, 0 };
    for (const auto& x : vo)
        if (x.held) { ++nh; if (x.note >= 0 && x.note < 128) mask[x.note >> 6] |= 1ull << (x.note & 63); }
    heldMask[0].store (mask[0], std::memory_order_relaxed);
    heldMask[1].store (mask[1], std::memory_order_relaxed);
    const int low = lowestActive();
    if (low >= 0) lastNote = low;
    running.store (activeCount > 0, std::memory_order_relaxed);
    lowestNote.store (low, std::memory_order_relaxed);
    notesHeld.store (nh, std::memory_order_relaxed);

    for (int i = 0; i < kLayers; ++i)
    {
        const auto* u = userNext[(size_t) i].load (std::memory_order_acquire);
        if (u != user[i])
        {
            const SampleBuf* old = user[i];
            user[i] = u;
            if (old != nullptr)
            {
                for (auto& g : lay[i].g) if (g.buf == old) g.on = false;
                for (auto& e : ev) if (e.buf == old) e.on = false;
            }
        }
        resolveSource (i);

        auto& L = lay[i];
        const auto& lp = p.layer[i];
        const float d = clampf (lp.dist + (p.far - 0.5f) * 1.2f + sm.far, 0.0f, 1.0f);
        const float lvl = (lp.on && L.buf != nullptr) ? lp.level * (1.0f - 0.7f * d) * sm.layer[i] : 0.0f;
        L.sLevel += (lvl - L.sLevel) * c;
        L.sDry += ((1.0f - 0.55f * d) - L.sDry) * c;
        L.sSend += ((0.15f + 0.95f * d) - L.sSend) * c;
        const float pe = clampf (lp.pan * (0.35f + 0.65f * d), -1.0f, 1.0f);
        const float a = (pe + 1.0f) * kPi * 0.25f;
        L.sPanL += (std::cos (a) * 1.4142f - L.sPanL) * c;
        L.sPanR += (std::sin (a) * 1.4142f - L.sPanR) * c;
        const float br = L.breath.tick (ctlDt);
        const float fc = 15000.0f * std::pow (0.035f, d) * std::pow (2.0f, br * p.breath * 0.75f);
        L.lpL.set (fc, 0.6f, sr); L.lpR.set (fc, 0.6f, sr);
        // TONE: under mitten ett resonant lågpass (ner mot 350 Hz), över mitten ett högpass (upp mot 1,8 kHz),
        // med en topp vid brytfrekvensen. Neutralt i mitten.
        {
            const float t = clampf (lp.tone, 0.0f, 1.0f);
            L.toneHigh = t > 0.5f;
            const float tf = L.toneHigh ? 20.0f * std::pow (90.0f, (t - 0.5f) * 2.0f) : 18000.0f * std::pow (0.0195f, (0.5f - t) * 2.0f);
            L.tonePeak = std::min (1.0f, std::fabs (t - 0.5f) * 4.0f) * 0.9f;
            L.toneL.set (tf, 0.85f, sr); L.toneR.set (tf, 0.85f, sr);
        }
        L.hpC = onePole (20.0f + 220.0f * d * d, sr);
        meter[(size_t) i].store (std::sqrt (L.ms), std::memory_order_relaxed);
    }
    checks.fetch_add (1, std::memory_order_release);
    // samexistens: när ett lager tar plats backar de andra
    for (int i = 0; i < kLayers; ++i)
    {
        float other = 0.0f;
        for (int j = 0; j < kLayers; ++j) if (j != i) other = std::max (other, std::sqrt (lay[j].ms));
        const float t = 1.0f - p.coexist * clampf (other * 3.5f, 0.0f, 0.65f);
        lay[i].duck += (t - lay[i].duck) * tcCoef (0.25f, rate);
    }

    // rum och HOLD
    const float size = clampf (p.size, 3.0f, 24.0f);
    space.set (0.6f + (size - 3.0f) / 21.0f * 2.4f, size, 9000.0f * std::pow (0.08f, p.dark), sr);
    const bool holdOn = p.hold && ! holdMute;
    if (p.hold && ! wasHold) holdTimer = 2.5f;                       // fånga ~2,5 s av rummet, frys sedan
    wasHold = p.hold;
    if (holdTimer > 0.0f) holdTimer -= ctlDt;
    freeze.set (1.6f, holdOn ? 300.0f : 0.6f, 3200.0f, sr);
    freezeIn += (((holdOn && holdTimer > 0.0f) ? 0.25f : 0.0f) - freezeIn) * tcCoef (0.2f, rate);
    freezeOut += ((holdOn ? 0.5f : 0.0f) - freezeOut) * tcCoef (holdOn ? 0.8f : 1.5f, rate);

    // drone i tonarten
    dRoot = mtof (24.0f + (float) (lastNote % 12) + p.bend);                                // drone på lägsta tonen
    dSaw1.inc = dRoot * std::pow (2.0f, -4.0f / 1200.0f) / sr;
    dSaw2.inc = dRoot * 1.4983f * std::pow (2.0f, 4.0f / 1200.0f) / sr;
    dSine.inc = dRoot / sr;
    dLpL.set (70.0f * std::pow (18.0f, p.droneTone) * std::pow (2.0f, dLfo.tick (ctlDt) * 700.0f / 1200.0f), 0.9f, sr);

    sVol += (p.vol * sm.vol - sVol) * c;
    sMix += (p.mix - sMix) * c;
    updateFilter (c);
}

// CUTOFF/RESONANCE i MASTER. Mellan 16 och 20 kHz tonas filtret ut, så att helt öppet är exakt det ofiltrerade ljudet.
void Engine::updateFilter (float c)
{
    static const float top = std::log (20000.0f), fade = std::log (16000.0f);
    sCutLog += (std::log (clampf (p.cutoff, 20.0f, 20000.0f)) - sCutLog) * c;
    sRes += (p.reso - sRes) * c;
    const float mix = clampf ((top - sCutLog) / (top - fade), 0.0f, 1.0f);
    if (mix < 1.0e-3f) { filtMix = 0.0f; filtL.clear(); filtR.clear(); return; }
    filtMix = mix;
    const float fc = std::exp (sCutLog), q = 0.707f + sRes * 8.0f;
    filtL.set (fc, q, sr); filtR.set (fc, q, sr);
}

// ------------------------------------------------------------------ ljud
void Engine::render (float* L, float* R, int n, float* const* stems)
{
    const float msC = onePole (1.6f, sr);
    const int echoDelay = (int) (0.62f * sr);
    const float echoC = onePole (1800.0f, sr), hissA = std::exp (-kTwoPi * 3500.0f / sr);
    const float crkRate = 27.0f / sr;
    const double ppqStep = tr.bpm / 60.0 / (double) sr;
    const float dcA = std::exp (-kTwoPi * 20.0f / sr);

    for (int s = 0; s < n; ++s)
    {
        if (ctlCount == 0) control();
        if (++ctlCount >= kCtl) ctlCount = 0;
        ++sampleClock;
        songPpq += ppqStep;

        // tonernas kurvor
        maxEnv = 0.0f; activeCount = 0;
        for (auto& v : vo)
        {
            if (v.note < 0) continue;
            v.env += (v.target - v.env) * (v.target > v.env ? envA : envR);
            if (! v.held && v.env < 1.0e-5f) { v.env = 0.0f; v.note = -1; continue; }
            maxEnv = std::max (maxEnv, v.env * v.vel);
            ++activeCount;
        }

        float dryL = 0, dryR = 0, sendL = 0, sendR = 0;

        // lager
        for (int i = 0; i < kLayers; ++i)
        {
            auto& Ly = lay[i];
            if (activeCount > 0 && p.layer[i].on && Ly.buf != nullptr)
            {
                Ly.nextSpawn -= 1.0;
                if (Ly.nextSpawn <= 0.0) spawnGrain (i);
            }
            else Ly.nextSpawn = std::max (0.0, Ly.nextSpawn - 1.0);

            float gl = 0, gr = 0;
            for (auto& g : Ly.g)
            {
                if (! g.on) continue;
                float w = window (g.age, g.len) * g.amp;
                if (g.voice >= 0) w *= vo[g.voice].env * vo[g.voice].vel;
                const float xl = readBuf (g.buf->l, g.pos);
                const float xr = g.buf->r.empty() ? xl : readBuf (g.buf->r, g.pos);
                gl += xl * w; gr += xr * w;
                g.pos += g.inc;
                if (++g.age >= g.len) g.on = false;
            }
            Ly.hpL += (gl - Ly.hpL) * Ly.hpC; Ly.hpR += (gr - Ly.hpR) * Ly.hpC;
            float vl = Ly.lpL.lp (gl - Ly.hpL), vr = Ly.lpR.lp (gr - Ly.hpR);
            {
                const auto ol = Ly.toneL.run (vl), orr = Ly.toneR.run (vr);
                vl = (Ly.toneHigh ? ol.hp : ol.lp) + ol.bp * Ly.tonePeak;
                vr = (Ly.toneHigh ? orr.hp : orr.lp) + orr.bp * Ly.tonePeak;
            }
            const float g = Ly.duck * Ly.sLevel;
            vl *= g; vr *= g;
            Ly.ms += ((vl * vl + vr * vr) * 0.5f - Ly.ms) * msC;
            const float oL = vl * Ly.sPanL, oR = vr * Ly.sPanR;
            dryL += oL * Ly.sDry; dryR += oR * Ly.sDry;
            sendL += oL * Ly.sSend; sendR += oR * Ly.sSend;
            if (stems != nullptr)
            {
                if (stems[i * 2] != nullptr) stems[i * 2][s] = oL * Ly.sDry;
                if (stems[i * 2 + 1] != nullptr) stems[i * 2 + 1][s] = oR * Ly.sDry;
            }
        }

        // avlägsna händelser
        if (p.mystery > 0.01f && maxEnv > 0.05f)
        {
            nextEvent -= 1.0;
            if (nextEvent <= 0.0) { spawnEvent(); nextEvent = 60.0 / (p.mystery * sm.mystery * 8.0) * (0.4 + 1.2 * rng.uni()) * sr; }
        }
        float evL = 0, evR = 0;
        for (auto& e : ev)
        {
            if (! e.on) continue;
            if (e.age < e.len && e.age >= e.nextGrain)
            {
                Grain* slot = &e.g[0];
                for (auto& g : e.g) { if (! g.on) { slot = &g; break; } if (g.age > slot->age) slot = &g; }
                const double bufDur = (double) e.buf->l.size() / (double) e.buf->rate;
                const double rate = e.inc * sr / e.buf->rate;
                const double maxS = std::max (0.01, bufDur - 0.3 * rate - 0.01);
                slot->buf = e.buf;
                slot->pos = std::fmod (std::fmod (e.src, maxS) + maxS, maxS) * e.buf->rate;
                slot->inc = e.inc;
                slot->len = (int) (0.3f * sr);
                slot->age = 0; slot->amp = 0.4f; slot->on = true;
                e.src += 0.02;
                e.nextGrain += (int) (0.09f * sr);
            }
            float x = 0; bool any = false;
            for (auto& g : e.g)
            {
                if (! g.on) continue;
                any = true;
                const float w = window (g.age, g.len) * g.amp;
                const float xl = readBuf (g.buf->l, g.pos);
                const float xr = g.buf->r.empty() ? xl : readBuf (g.buf->r, g.pos);
                x += (xl + xr) * 0.5f * w;
                g.pos += g.inc;
                if (++g.age >= g.len) g.on = false;
            }
            const float t = (float) e.age / (float) e.len;
            const float env = t < 0.4f ? t / 0.4f : std::max (0.0f, (1.0f - t) / 0.6f);
            x *= env * 0.55f * maxEnv;
            evL += e.bpL.run (x * e.panL).bp;
            evR += e.bpR.run (x * e.panR).bp;
            if (++e.age >= e.len && ! any) e.on = false;
        }

        // eko (bara händelserna)
        const float eRL = echoL.read ((float) echoDelay), eRR = echoR.read ((float) echoDelay);
        echoLpL += (eRL - echoLpL) * echoC; echoLpR += (eRR - echoLpR) * echoC;
        echoL.push (evL * 0.5f + echoLpL * 0.45f); echoR.push (evR * 0.5f + echoLpR * 0.45f);

        // drone
        const float ds = dLpL.lp (dSaw1.saw() * 0.16f + dSaw2.saw() * 0.16f + dSine.sine() * 0.5f) * p.drone * sm.drone * 0.35f * maxEnv;

        // rum
        const float inL = sendL + evL * 0.9f + ds * 0.6f + echoLpL, inR = sendR + evR * 0.9f + ds * 0.6f + echoLpR;
        float spL, spR, frL, frR;
        const float mod = spaceMod.tick (1.0f / sr) * 5.0f * sr / 48000.0f;
        space.process (inL, inR, spL, spR, mod);
        freeze.process (spL * freezeIn, spR * freezeIn, frL, frR, 0.0f);

        // väder
        const float nL = noise.bi(), nR = noise.bi();
        hissHp = hissA * (hissHp + nL - hissPrev); hissPrev = nL;
        if (noise.uni() < crkRate) crk = noise.bi() * std::pow (noise.uni(), 3.0f) * 0.9f;
        const float crackle = crk * nR; crk *= crkDec;
        const float wx = (hissHp * p.weather * 0.018f + crackle * p.weather * 0.35f) * sm.weather * maxEnv;

        // master
        const float dm = 1.0f - sMix * 0.45f, wm = sMix * 1.1f, vol = sVol * 1.9f;
        float outL = (dryL * dm + ds + spL * wm + frL * freezeOut + echoLpL * 0.25f + evL * 0.12f + wx) * vol;
        float outR = (dryR * dm + ds + spR * wm + frR * freezeOut + echoLpR * 0.25f + evR * 0.12f + wx) * vol;
        if (filtMix > 0.0f)
        {
            outL += (filtL.lp (outL) - outL) * filtMix;
            outR += (filtR.lp (outR) - outR) * filtMix;
        }
        const float hl = dcA * (dcL + outL - dcPL), hr = dcA * (dcR + outR - dcPR);
        dcPL = outL; dcPR = outR; dcL = hl; dcR = hr;
        const float pk = std::max (std::fabs (hl), std::fabs (hr));
        limEnv = pk > limEnv ? pk : limEnv * limRel;
        const float lg = limEnv > 0.89f ? 0.89f / limEnv : 1.0f;
        L[s] = clampf (hl * lg, -1.0f, 1.0f);
        R[s] = clampf (hr * lg, -1.0f, 1.0f);
    }
}
} // namespace ls40
