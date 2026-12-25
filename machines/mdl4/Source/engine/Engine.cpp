#include "Engine.h"

namespace mdl4
{
namespace
{
    constexpr float kFdnMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.9f, 59.3f, 67.1f, 73.3f };
    constexpr float kEkoMult[5] = { 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
    constexpr float kPadPan[4] = { -0.5f, -0.15f, 0.15f, 0.5f };
    inline void panGains (float pan, float& l, float& r)
    {
        const float a = (clampf (pan, -1.0f, 1.0f) + 1.0f) * kPi * 0.25f;
        l = std::cos (a); r = std::sin (a);
    }
    inline float cents (float c) { return std::pow (2.0f, c / 1200.0f); }
}

void Engine::prepare (double sampleRate)
{
    allNotesOff();   // note-off kan ha gått förlorade medan pluginen var avstängd
    lastStrict = p.oktav;
    sr = (float) sampleRate;
    ctlDt = (float) kCtl / sr;
    ctlCount = 0;

    // Fasta LFO-hastigheter (oberoende av seed, så att seed bara styr det generativa).
    Rng fixed; fixed.seed (20261218);
    for (auto& g : dg)
    {
        g.breathe.rate = 0.025f + fixed.uni() * 0.05f;
        for (auto& d : g.drift) d.rate = 0.04f + fixed.uni() * 0.05f;
    }
    for (auto& v : pv)
    {
        v.breathe.rate = 0.018f + fixed.uni() * 0.04f;
        for (auto& d : v.det) d.rate = 0.07f + fixed.uni() * 0.15f;
    }
    droneLfo.rate = 0.021f; padLfo.rate = 0.013f;
    for (int i = 0; i < 2; ++i)
    {
        windL1[i].rate = 0.031f + (float) i * 0.017f;
        windL2[i].rate = 0.093f + (float) i * 0.04f;
        windAmp[i].rate = 0.05f + (float) i * 0.03f;
    }
    fdnMod[0].rate = 0.11f; fdnMod[1].rate = 0.17f;
    const float crickF[3] = { 4300.0f, 4750.0f, 5150.0f }, crickP[3] = { -0.7f, 0.2f, 0.75f };
    for (int i = 0; i < kCrick; ++i) { crk[i].o.inc = crickF[i] / sr; crk[i].pan = crickP[i]; }

    rainHpL.set (900, 0.5f, sr); rainHpR.set (900, 0.5f, sr);
    rainLpL.set (7500, 0.5f, sr); rainLpR.set (7500, 0.5f, sr);
    revHp.set (140, 0.5f, sr);
    hpL.set (26, 0.6f, sr); hpR.set (26, 0.6f, sr);
    dlyLp.set (2800, 0.4f, sr);

    const int maxLine = (int) (sr * 0.4f);
    for (int i = 0; i < kLines; ++i)
    {
        fdn[i].init (maxLine);
        fdnLen[i] = fdnLenT[i] = kFdnMs[i] * 1.7f * sr / 1000.0f;
        fdnLp[i] = 0;
    }
    const int apLen[4] = { 142, 107, 379, 277 };
    for (int i = 0; i < 4; ++i) diff[i].init ((int) ((float) apLen[i] * sr / 44100.0f), 0.65f);
    dlyL.init ((int) (sr * 4.1f)); dlyR.init ((int) (sr * 4.1f));
    dlyT = dlyTT = 0.43f;
    limRel = std::exp (-1.0f / (0.25f * sr));

    sDrone = p.droneLvl; sSub = p.sub; sPad = p.padLvl; sPulse = p.pulseLvl;
    sRain = p.rain; sWind = p.wind; sSea = p.sea; sRum = p.rum; sEko = p.eko; sFb = p.fb;
    sVol = p.vol; sWarm = p.warm; sFx = p.fxOn ? 1.0f : 0.0f;
    sCutLog = std::log (clampf (p.cutoff, 20.0f, 20000.0f)); sRes = p.reso; sFieldSmp = p.fieldSmp;

    padCands.reserve (128); pulseCands.reserve (128);
    resetGenerative();
}

void Engine::resetGenerative()
{
    rng.seed ((uint64_t) std::max (0, p.seed) + 1);
    noiseRng.seed ((uint64_t) std::max (0, p.seed) * 7919u + 3);
    pinkA = {}; pinkB = {}; pinkC = {}; pinkD = {}; pinkE = {};
    for (auto& g : dg)
    {
        for (auto& o : g.saw) o.ph = rng.uni();
        g.breathe.ph = rng.uni();
        for (auto& d : g.drift) d.ph = rng.uni();
    }
    subA.ph = subB.ph = subC.ph = 0;
    for (auto& v : pv)
    {
        for (auto& o : v.o) o.ph = rng.uni();
        v.breathe.ph = rng.uni();
        for (auto& d : v.det) d.ph = rng.uni();
    }
    droneLfo.ph = padLfo.ph = 0.0f;
    for (int i = 0; i < 2; ++i) { windL1[i].ph = rng.uni(); windL2[i].ph = rng.uni(); windAmp[i].ph = rng.uni(); }
    for (auto& b : bells) b.on = false;
    for (auto& v : svoices) v.on = false;
    fieldPos = 0.0;
    for (auto& d : drops) d.on = false;
    for (auto& c : crk) { c.next = sampleClock + (long long) (rng.uni() * sr); c.start = -1; c.o.ph = 0; }
    waveStart = sampleClock; wavePer = 7.0f + rng.uni() * 5.0f;
    nextChange = sampleClock + (long long) (5.0f * sr);
    if (matCount() > 0) { buildCands(); assignPad (true, 0.0f); }
}

int Engine::matCount() const
{
    int n = 0;
    for (bool b : mat) n += b ? 1 : 0;
    return n;
}

void Engine::noteOn (int note)
{
    if (note < 0 || note > 127) return;
    if (p.latch && keysDown == 0 && ! sustain) { mat.fill (false); sus.fill (false); }
    if (! keys[(size_t) note]) { keys[(size_t) note] = true; ++keysDown; }
    mat[(size_t) note] = true;
    sus[(size_t) note] = false;
    matDirty = true;
    songEnded = wasOutro = false;
    ctlCount = 0;      // tonerna gäller från nästa sampel (pulsen på samma taktslag ska få det nya ackordet)
}

void Engine::setSustain (bool down)
{
    sustain = down;
    if (down) return;
    const bool keep = p.latch && keysDown == 0;     // LATCH: ackordet ligger kvar även när pedalen släpps
    for (size_t n = 0; n < 128; ++n)
        if (sus[n]) { sus[n] = false; if (! keep) { mat[n] = false; matDirty = true; } }
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127 || ! keys[(size_t) note]) return;
    keys[(size_t) note] = false;
    keysDown = std::max (0, keysDown - 1);
    if (sustain) { sus[(size_t) note] = true; return; }
    // Latch: senaste hållna ackordet ligger kvar när allt släpps.
    if (keysDown > 0 || ! p.latch) { mat[(size_t) note] = false; matDirty = true; }
}

void Engine::allNotesOff()
{
    // "All notes off" (panik, eller DAW:en stoppar) släpper allt, även ett låst ackord.
    keys.fill (false); keysDown = 0;
    sus.fill (false); sustain = false;
    mat.fill (false); matDirty = true;
}

void Engine::buildCands()
{
    pulse::candidates ([this] (int n) { return mat[(size_t) n]; }, p.oktav != 0, padCands, pulseCands);
    if (pulseCands.empty()) return;
    const int lowest = pulseCands.front();
    bool pc[12] = {};
    for (int n : pulseCands) pc[n % 12] = true;

    if (p.oktav == 0) // fri: samma tonnamn i valfri oktav
    {
        int d = lowest;
        while (d > 47) d -= 12;
        while (d < 36) d += 12;
        droneTarget = (float) d;
    }
    else // strikt: exakt de noter som hålls
    {
        droneTarget = (float) lowest;
    }
    const int fifth = ((int) droneTarget + 7) % 12;
    dg[2].onT = pc[fifth] ? 1.0f : 0.0f;
    subFifthT = pc[fifth] ? 1.0f : 0.0f;
}

void Engine::assignPad (bool fresh, float glideSeconds)
{
    if (padCands.empty()) return;
    const float coef = tcCoef (std::max (0.01f, glideSeconds), sr / (float) kCtl);
    const bool distinct = padCands.size() >= (size_t) kPad;
    bool taken[128] = {};
    auto nearest = [&] (float target)
    {
        int best = -1; float bd = 1e9f;
        for (int c : padCands)
        {
            if (distinct && taken[c]) continue;
            const float d = std::fabs ((float) c - target);
            if (d < bd) { bd = d; best = c; }
        }
        return best < 0 ? padCands.front() : best;
    };

    int order[kPad] = { 0, 1, 2, 3 };
    if (! fresh) std::sort (order, order + kPad, [&] (int a, int b) { return pv[a].target < pv[b].target; });
    const float start[kPad] = { 50.0f, 55.0f, 60.0f, 64.0f };
    for (int k = 0; k < kPad; ++k)
    {
        auto& v = pv[order[k]];
        const int c = nearest (fresh ? start[k] : v.target);
        taken[c] = true;
        v.note = c; v.target = (float) c; v.glideC = coef;
        if (fresh) v.semi = (float) c;
    }
}

void Engine::applyMaterial (bool instant)
{
    buildCands();
    if (padCands.empty()) return;
    const bool fromSilence = gate < 0.02f;
    const float glideSec = instant ? 0.03f : 0.3f + p.glide * 3.5f;
    assignPad (fromSilence, glideSec);
    droneGlideC = tcCoef (fromSilence ? 0.01f : glideSec, sr / (float) kCtl);
    if (fromSilence) droneNote = droneTarget;
}

void Engine::movePad()
{
    const int n = (int) padCands.size();
    if (n < 2) return;
    auto& v = pv[rng.range (kPad)];
    int idx = 0;
    for (int i = 0; i < n; ++i) if (std::abs (padCands[(size_t) i] - v.note) < std::abs (padCands[(size_t) idx] - v.note)) idx = i;
    int opts[4]; int no = 0;
    for (int d : { -2, -1, 1, 2 })
    {
        const int j = idx + d;
        if (j < 0 || j >= n) continue;
        const int c = padCands[(size_t) j];
        bool clash = false;
        if (n > kPad) for (auto& w : pv) if (&w != &v && w.note == c) clash = true;
        if (! clash) opts[no++] = c;
    }
    if (no == 0) return;
    const int c = opts[rng.range (no)];
    v.note = c; v.target = (float) c;
    v.glideC = tcCoef (0.3f + p.glide * 3.5f, sr / (float) kCtl);
}

void Engine::setTransport (const Transport& t)
{
    // Pulsen slår tre sampel efter slaget (se render): en start strax efter slaget ska inte ge steget före också.
    auto first = [&] (double pos) { return (long long) std::ceil (pos - 3.0 * t.bpm / 30.0 / sr) - 1; };
    const bool start = t.valid && t.playing && ! wasPlaying;
    const bool stop = t.valid && ! t.playing && wasPlaying;
    tr = t;
    if (stop) allNotesOff();   // stoppad låt = tyst, även med LATCH
    if (start)
    {
        resetGenerative();
        eighthPos = t.ppq * 2.0;
        lastEighth = first (eighthPos);
    }
    else if (t.valid && t.playing)
    {
        const double host = t.ppq * 2.0;
        if (std::fabs (host - eighthPos) > 0.25) // loop eller hopp
        {
            eighthPos = host;
            lastEighth = first (eighthPos);
        }
        else eighthPos = host;   // följ DAW:en: annars glider klockan isär när tempot ändras
    }
    wasPlaying = t.valid && t.playing;
}

void Engine::trigBell (const pulse::Hit& h)
{
    const int note = h.note, delay = (int) (h.delay * 0.008f * sr);
    const float vel = h.vel;
    int slot = -1; float quiet = 1e9f;
    for (int i = 0; i < kBells; ++i)
    {
        if (! bells[i].on) { slot = i; break; }
        if (bells[i].amp < quiet) { quiet = bells[i].amp; slot = i; }
    }
    auto& b = bells[slot];
    const float f = mtof ((float) note);
    const float ratio = h.bright ? 3.0f : 2.0f;
    const float pan = h.pan;
    if (p.pulseSample && pulseBuf != nullptr && ! pulseBuf->l.empty()) { trigSample (note, vel, delay, pan); return; }
    const float dec = 0.8f + p.klang * 4.2f;
    const float bright = std::pow (2.0f, (p.ljus - 0.5f) * 2.4f);
    b.on = true; b.delay = delay; b.note = note;
    b.cph = 0; b.mph = 0; b.cinc = f / sr; b.minc = f * ratio / sr;
    b.beta = (0.3f + p.klang * 3.0f) * bright / ratio;
    b.betaC = std::exp (std::log (0.03f) / (dec * 0.5f * sr));
    b.amp = 0; b.peak = vel; b.att = vel / (0.006f * sr); b.attack = true;
    b.decC = std::exp (-1.0f / (dec / 5.0f * sr));
    panGains (pan, b.pl, b.pr);
}

float Engine::readBuf (const std::vector<float>& v, double pos)
{
    const size_t n = v.size();
    if (n == 0 || pos < 0.0) return 0.0f;
    const size_t i0 = (size_t) pos;
    if (i0 + 1 >= n) return i0 < n ? v[i0] : 0.0f;
    const float f = (float) (pos - (double) i0);
    return v[i0] + (v[i0 + 1] - v[i0]) * f;
}

void Engine::trigSample (int note, float vel, int delay, float pan)
{
    int slot = -1; float quiet = 1e9f;
    for (int i = 0; i < kSVoices; ++i)
    {
        if (! svoices[i].on) { slot = i; break; }
        if (svoices[i].amp < quiet) { quiet = svoices[i].amp; slot = i; }
    }
    auto& v = svoices[slot];
    const float dec = 0.8f + p.klang * 4.2f;
    v.on = true; v.delay = delay; v.note = note; v.pos = 0.0;
    v.inc = (double) pulseBuf->rate / (double) sr * std::pow (2.0, ((double) note - 60.0 + (double) p.pulseTune) / 12.0);
    v.amp = 0.0f; v.peak = vel * 3.0f; v.att = v.peak / (0.003f * sr); v.attack = true;
    v.decC = std::exp (-1.0f / (dec / 3.0f * sr));
    panGains (pan, v.pl, v.pr);
}

void Engine::pulseStep (long long e)
{
    if (gate < 0.3f || padCands.empty() || p.pulseLvl <= 0.0001f) return;
    pulse::Settings q;
    q.seed = p.seed; q.steps = p.steps; q.hits = p.hits; q.rot = p.rot;
    q.dens = p.dens; q.motion = p.rorelse; q.strict = p.oktav != 0;
    pulse::Hit h;
    if (! pulse::stepAt (q, e, padCands, pulseCands, pulse::shape (section ((double) e * 0.5)), h)) return;
    trigBell (h);
    if (pulseLog != nullptr) pulseLog->push_back ({ e, h });
}

ijoli::arr::Section Engine::section (double ppq) const
{
    if (p.arrForm <= ijoli::arr::off || ! tr.valid || ! tr.playing) return {};
    return ijoli::arr::sectionAt (p.arrForm, ppq, tr.arrStart, tr.arrEnd, tr.barPpq);
}

// Introt öppnar långsamt, breaken byter sub och puls mot rum, fält och ljus, dropet är rattarnas egna värden.
Engine::SongMix Engine::songTarget (const ijoli::arr::Section& s)
{
    const auto x = (float) s.progress;
    auto mix = [x] (float a, float b) { return a + (b - a) * x; };
    SongMix m;
    switch (s.part)
    {
        case ijoli::arr::Part::intro:
            m.drone = mix (0.7f, 1.0f); m.sub = mix (0.3f, 0.8f); m.pad = mix (0.0f, 0.6f); m.bright = mix (-1.0f, -0.4f); break;
        case ijoli::arr::Part::build:
            m.sub = mix (0.8f, 1.0f); m.pad = mix (0.6f, 1.0f); m.bright = mix (-0.4f, 0.0f); break;
        case ijoli::arr::Part::breakdown:
            m.drone = mix (0.8f, 0.5f); m.sub = mix (0.4f, 0.1f); m.pad = mix (1.0f, 1.2f);
            m.field = mix (1.2f, 1.9f); m.room = mix (1.05f, 1.25f); m.bright = mix (0.0f, 0.5f); break;
        case ijoli::arr::Part::buildup:
            m.drone = mix (0.5f, 0.7f); m.sub = mix (0.1f, 0.0f); m.pad = mix (1.2f, 1.1f);
            m.field = mix (1.9f, 1.3f); m.room = 1.25f; m.bright = mix (0.5f, 1.1f); break;
        case ijoli::arr::Part::outro:
            m.sub = mix (0.8f, 0.2f); m.pad = mix (1.0f, 0.4f); m.drone = mix (1.0f, 0.8f); m.bright = mix (0.0f, -1.0f);
            m.vol = x < 0.5f ? 1.0f : std::cos ((x - 0.5f) * kPi); break;
        default: break;
    }
    return m;
}

void Engine::updateRoom()
{
    const float scale = 0.6f + p.size * 1.6f;
    const float t60 = 1.8f + p.size * 10.0f;
    for (int i = 0; i < kLines; ++i)
    {
        fdnLenT[i] = kFdnMs[i] * scale * sr / 1000.0f;
        fdnLen[i] += (fdnLenT[i] - fdnLen[i]) * 0.02f;
        fdnG[i] = std::pow (10.0f, -3.0f * fdnLen[i] / (t60 * sr));
    }
    const float fc = 1200.0f + std::pow (1.0f - p.dark, 1.5f) * 10000.0f;
    revDampC = 1.0f - std::exp (-kTwoPi * fc / sr);
    revOutGain = 0.55f / std::sqrt (t60 / 4.0f);
    const double bpm = tr.valid && tr.bpm > 1.0 ? tr.bpm : 70.0;
    dlyTT = std::min (3.9f, (float) (60.0 / bpm) * kEkoMult[std::clamp (p.ekoTid, 0, 4)]);
    dlyT += (dlyTT - dlyT) * 0.05f;
}

void Engine::control()
{
    const float c = tcCoef (0.08f, sr / (float) kCtl);
    {
        // drop och uppstart tar rattarnas värden direkt, övriga delar glider över på någon sekund
        const auto sec = section (eighthPos * 0.5);
        auto t = songTarget (sec);
        // Efter outrot: tyst tills en ny ton spelas, så att svansen inte hoppar upp igen när låten är slut.
        const bool past = p.arrForm > ijoli::arr::off && tr.valid && tr.playing && tr.arrEnd > tr.arrStart && eighthPos * 0.5 >= tr.arrEnd;
        if (! past) songEnded = false;
        else if (wasOutro) songEnded = true;
        wasOutro = sec.part == ijoli::arr::Part::outro;
        if (songEnded) t.vol = 0.0f;
        const bool on = sec.part != ijoli::arr::Part::none;
        const float k = ! on || ! songOn || sec.part == ijoli::arr::Part::main ? 1.0f : tcCoef (0.8f, sr / (float) kCtl);
        songOn = on;
        auto to = [k] (float& v, float target) { v = k >= 1.0f ? target : v + (target - v) * k; };
        to (sm.drone, t.drone); to (sm.sub, t.sub); to (sm.pad, t.pad); to (sm.field, t.field);
        to (sm.room, t.room); to (sm.vol, t.vol); to (sm.bright, t.bright);
    }
    sDrone += (p.droneLvl * sm.drone - sDrone) * c; sSub += (p.sub * sm.sub - sSub) * c; sPad += (p.padLvl * sm.pad - sPad) * c;
    sPulse += (p.pulseLvl - sPulse) * c; sRain += (p.rain * sm.field - sRain) * c; sWind += (p.wind * sm.field - sWind) * c;
    sSea += (p.sea * sm.field - sSea) * c; sRum += (p.rum * sm.room - sRum) * c; sEko += (p.eko - sEko) * c; sFb += (p.fb - sFb) * c;
    sVol += (p.vol * sm.vol - sVol) * c; sWarm += (p.warm - sWarm) * c; sFx += ((p.fxOn ? 1.0f : 0.0f) - sFx) * c;
    sFieldSmp += (p.fieldSmp * sm.field - sFieldSmp) * c;
    sCutLog += (std::log (clampf (p.cutoff, 20.0f, 20000.0f)) - sCutLog) * c;
    sRes += (p.reso - sRes) * c;
    {
        const float fc = std::exp (sCutLog), q = 0.707f + sRes * 8.0f;
        filtL.set (fc, q, sr); filtR.set (fc, q, sr); filtS.set (fc, q, sr); filtD.set (fc, q, sr);
    }

    // tonmaterial och ackordbyten
    const long long bar = (long long) std::floor (eighthPos / 2.0 / std::max (0.25, tr.barPpq));
    if (p.oktav != lastStrict) { lastStrict = p.oktav; matDirty = true; }
    if (matDirty)
    {
        matDirty = false;
        for (int n = 0; n < 128; ++n) material[(size_t) n].store (mat[(size_t) n], std::memory_order_relaxed);
        if (p.byte == 2 && tr.playing && gate > 0.02f) pendingBar = true;
        else { pendingBar = false; applyMaterial (p.byte == 1); }
    }
    if (pendingBar && (bar != lastBar || ! tr.playing)) { pendingBar = false; applyMaterial (false); }
    lastBar = bar;

    const bool has = matCount() > 0 && ! padCands.empty();
    gate += ((has ? 1.0f : 0.0f) - gate) * tcCoef (has ? 1.5f : 3.0f, sr / (float) kCtl);

    const float bright = std::pow (2.0f, (p.ljus - 0.5f) * 2.4f + sm.bright);
    const float motion = p.rorelse;

    // drone
    droneNote += (droneTarget - droneNote) * droneGlideC;
    const float offs[3] = { 0.0f, 12.0f, 7.0f };
    for (int g = 0; g < 3; ++g)
    {
        auto& G = dg[g];
        if (g < 2) G.onT = 1.0f;
        G.on += (G.onT - G.on) * tcCoef (1.0f, sr / (float) kCtl);
        const float f = mtof (droneNote + offs[g]);
        for (int k = 0; k < 3; ++k)
        {
            const float ct = (float) (k - 1) * p.width * 16.0f + G.drift[k].tick (ctlDt) * 3.0f;
            G.saw[k].inc = f * cents (ct) / sr;
        }
        G.semis = 0.5f + 0.22f * G.breathe.tick (ctlDt);
    }
    subFifthOn += (subFifthT - subFifthOn) * tcCoef (1.0f, sr / (float) kCtl);
    const float rf = mtof (droneNote);
    subA.inc = rf * 0.5f / sr; subB.inc = rf * 0.75f / sr; subC.inc = rf * 0.5f / sr;
    const float dc = std::min (9000.0f, 110.0f * std::pow (2.0f, p.droneTone * 6.0f) * bright);
    droneF.set (std::max (40.0f, dc + droneLfo.tick (ctlDt) * dc * 0.5f * motion), 0.7f, sr);

    // pad
    const float detc[3] = { -7.0f, 7.0f, 0.0f };
    for (auto& v : pv)
    {
        v.semi += (v.target - v.semi) * v.glideC;
        const float f = mtof (v.semi);
        for (int k = 0; k < 3; ++k) v.o[k].inc = f * cents (detc[k] + v.det[k].tick (ctlDt) * 4.0f) / sr;
    }
    const float pc = std::min (12000.0f, 220.0f * std::pow (2.0f, p.padTone * 5.4f) * bright);
    const float pcut = std::max (40.0f, pc + padLfo.tick (ctlDt) * pc * 0.6f * motion);
    padFL.set (pcut, 0.45f, sr); padFR.set (pcut, 0.45f, sr);
    for (auto& v : pv) v.breatheGain = 0.5f + 0.22f * v.breathe.tick (ctlDt);

    if (sampleClock >= nextChange)
    {
        if (gate > 0.5f) movePad();
        nextChange = sampleClock + (long long) (p.change * (0.6f + rng.uni() * 0.8f) / (0.6f + motion * 0.8f) * sr);
    }

    // puls
    const float pcf = std::min (14000.0f, 1400.0f * std::pow (2.0f, p.ljus * 3.2f));
    pulseFL.set (pcf, 0.5f, sr); pulseFR.set (pcf, 0.5f, sr);

    // fält
    for (int i = 0; i < 2; ++i)
    {
        const float cf = 480.0f + 170.0f * (float) i + windL1[i].tick (ctlDt) * 250.0f + windL2[i].tick (ctlDt) * 110.0f;
        windBp[i].set (std::max (60.0f, cf), 1.2f, sr);
        windGain[i] = 0.6f + 0.35f * windAmp[i].tick (ctlDt);
    }
    float wt = (float) (sampleClock - waveStart) / sr;
    if (wt >= wavePer) { waveStart = sampleClock; wavePer = 7.0f + rng.uni() * 5.0f; wt = 0.0f; }
    const bool rise = wt < wavePer * 0.45f;
    const float wc = tcCoef (rise ? wavePer * 0.18f : wavePer * 0.2f, sr / (float) kCtl);
    seaAmp += ((rise ? 1.0f : 0.12f) - seaAmp) * wc;
    seaCut += ((rise ? 1500.0f : 280.0f) - seaCut) * wc;
    seaLp.set (seaCut, 0.5f, sr);

    updateRoom();
    modA = fdnMod[0].tick (ctlDt) * 6.0f * sr / 48000.0f;
    modB = fdnMod[1].tick (ctlDt) * 6.0f * sr / 48000.0f;

    // visning
    if (++uiCount >= 16)
    {
        uiCount = 0;
        bool snd[128] = {};
        if (gate > 0.05f)
        {
            snd[std::clamp ((int) droneTarget, 0, 127)] = true; // målton, även under glid
            for (auto& v : pv) snd[std::clamp (v.note, 0, 127)] = true;
        }
        for (auto& b : bells) if (b.on && b.delay == 0 && b.amp > 0.005f) snd[b.note] = true;
        for (auto& v : svoices) if (v.on && v.delay == 0 && v.amp > 0.005f) snd[std::clamp (v.note, 0, 127)] = true;
        for (int n = 0; n < 128; ++n) sounding[(size_t) n].store (snd[n], std::memory_order_relaxed);
    }
}

void Engine::render (float* L, float* R, int n, float* const* stems)
{
    const double bpm = tr.valid && tr.bpm > 1.0 ? tr.bpm : 70.0;
    const double eighthPerSample = bpm / 60.0 * 2.0 / (double) sr;
    if (auto* fb = fieldNext.load (std::memory_order_acquire); fb != fieldBuf) { fieldBuf = fb; fieldPos = 0.0; }
    if (auto* pb = pulseNext.load (std::memory_order_acquire); pb != pulseBuf) { pulseBuf = pb; for (auto& v : svoices) v.on = false; }

    for (int i = 0; i < n; ++i)
    {
        if (ctlCount == 0) control();
        if (++ctlCount >= kCtl) ctlCount = 0;

        // klocka för pulsen
        // tre sampel efter taktslaget: ett ackord på samma slag har då alltid hunnit fram, även med avrundade noter
        const long long e = (long long) std::floor (eighthPos - 3.0 * eighthPerSample);
        if (e > lastEighth) { lastEighth = e; pulseStep (e); }
        eighthPos += eighthPerSample;

        // drone (mono)
        float ds = 0.0f;
        for (int g = 0; g < 3; ++g)
        {
            auto& G = dg[g];
            float s = 0.0f;
            for (auto& o : G.saw) s += o.saw();
            ds += s * 0.055f * G.semis * G.on;
        }
        const float sub = subA.sine() * 0.55f + subB.sine() * 0.28f * subFifthOn + subC.tri() * 0.12f;
        const float drone = (droneF.lp (ds) + sub * sSub * 0.9f) * sDrone * 0.6f * gate;

        // pad (stereo)
        float pl = 0.0f, pr = 0.0f;
        for (int k = 0; k < kPad; ++k)
        {
            auto& v = pv[k];
            const float s = (v.o[0].saw() * 0.045f + v.o[1].saw() * 0.045f + v.o[2].tri() * 0.09f) * v.breatheGain;
            float gl, gr; panGains (kPadPan[k], gl, gr);
            pl += s * gl; pr += s * gr;
        }
        const float pg = sPad * 0.7f * gate * 1.41f;
        const float padL = padFL.lp (pl) * pg, padR = padFR.lp (pr) * pg;

        // puls
        float bl = 0.0f, br = 0.0f;
        for (auto& b : bells)
        {
            if (! b.on) continue;
            if (b.delay > 0) { --b.delay; continue; }
            if (b.attack) { b.amp += b.att; if (b.amp >= b.peak) { b.amp = b.peak; b.attack = false; } }
            else b.amp *= b.decC;
            b.beta *= b.betaC;
            const float y = std::sin (kTwoPi * b.cph + b.beta * std::sin (kTwoPi * b.mph)) * b.amp;
            b.cph += b.cinc; if (b.cph >= 1.0f) b.cph -= 1.0f;
            b.mph += b.minc; if (b.mph >= 1.0f) b.mph -= 1.0f;
            bl += y * b.pl; br += y * b.pr;
            if (! b.attack && b.amp < 1e-5f) b.on = false;
        }
        if (pulseBuf != nullptr)
        {
            const auto& pbuf = *pulseBuf;
            const bool stereo = ! pbuf.r.empty();
            for (auto& v : svoices)
            {
                if (! v.on) continue;
                if (v.delay > 0) { --v.delay; continue; }
                if (v.attack) { v.amp += v.att; if (v.amp >= v.peak) { v.amp = v.peak; v.attack = false; } }
                else v.amp *= v.decC;
                const float sl = readBuf (pbuf.l, v.pos), sr2 = stereo ? readBuf (pbuf.r, v.pos) : sl;
                bl += sl * v.amp * v.pl; br += sr2 * v.amp * v.pr;
                v.pos += v.inc;
                if (v.pos >= (double) pbuf.l.size() - 1.0 || (! v.attack && v.amp < 1e-5f)) v.on = false;
            }
        }
        const float pulseL = pulseFL.lp (bl) * sPulse * 1.3f, pulseR = pulseFR.lp (br) * sPulse * 1.3f;

        // fält
        float fl = 0.0f, fr = 0.0f;
        if (sRain > 0.0001f)
        {
            fl += rainLpL.lp (rainHpL.run (pinkA.next (noiseRng)).hp) * sRain * 0.16f;
            fr += rainLpR.lp (rainHpR.run (pinkB.next (noiseRng)).hp) * sRain * 0.16f;
        }
        if (p.rain > 0.0f && rng.uni() < 45.0f * std::pow (p.rain, 1.2f) / sr)
        {
            for (auto& d : drops)
            {
                if (d.on) continue;
                d.on = true; d.age = 0;
                d.f = 1700.0f + rng.uni() * 3800.0f; d.fEnd = d.f * 0.55f;
                d.fC = std::pow (0.55f, 1.0f / (0.02f * sr));
                d.amp = 0.0f; d.peak = (0.015f + rng.uni() * 0.045f) * p.rain;
                d.decC = std::exp (-1.0f / (0.007f * sr));
                d.o.ph = 0.0f;
                panGains (rng.bi(), d.pl, d.pr);
                break;
            }
        }
        for (auto& d : drops)
        {
            if (! d.on) continue;
            const int atk = (int) (0.001f * sr);
            if (d.age < atk) d.amp = d.peak * (float) d.age / (float) atk; else d.amp *= d.decC;
            if (d.f > d.fEnd) d.f *= d.fC;
            d.o.inc = d.f / sr;
            const float y = d.o.sine() * d.amp;
            fl += y * d.pl; fr += y * d.pr;
            if (++d.age > (int) (0.12f * sr)) d.on = false;
        }
        if (sWind > 0.0001f)
        {
            const float w0 = windBp[0].run (pinkC.next (noiseRng)).bp * windGain[0];
            const float w1 = windBp[1].run (pinkD.next (noiseRng)).bp * windGain[1];
            float a, b; panGains (-0.6f, a, b);
            fl += (w0 * a + w1 * b) * sWind * 1.3f;
            fr += (w0 * b + w1 * a) * sWind * 1.3f;
        }
        for (auto& c : crk)
        {
            const float y = c.o.sine();
            if (p.crick <= 0.0f) { c.start = -1; continue; }
            if (c.next < sampleClock - (long long) sr) c.next = sampleClock + (long long) (rng.uni() * sr);
            if (sampleClock >= c.next)
            {
                c.start = sampleClock; c.n = 3 + (rng.uni() < 0.5f ? 1 : 0);
                c.v = 0.035f * p.crick * (0.6f + 0.4f * rng.uni());
                c.next += (long long) ((0.5f + rng.uni() * 0.9f) * sr);
            }
            if (c.start >= 0)
            {
                const float t = (float) (sampleClock - c.start) / sr;
                const int pi = (int) (t / 0.034f);
                if (pi < c.n)
                {
                    const float tp = t - (float) pi * 0.034f;
                    const float env = tp < 0.005f ? tp / 0.005f : (tp < 0.02f ? 1.0f - (tp - 0.005f) / 0.015f : 0.0f);
                    float a, b; panGains (c.pan, a, b);
                    fl += y * env * c.v * a; fr += y * env * c.v * b;
                }
                else c.start = -1;
            }
        }
        if (sSea > 0.0001f)
        {
            const float s = seaLp.lp (pinkE.next (noiseRng)) * seaAmp * sSea * 1.1f;
            fl += s * 0.7f; fr += s * 0.7f;
        }
        if (fieldBuf != nullptr && ! fieldBuf->l.empty() && sFieldSmp > 0.0001f)
        {
            const auto& fb = *fieldBuf;
            const double len = (double) fb.l.size();
            const double xf = std::min (len * 0.25, (double) fb.rate * 0.5);   // överkors i loopskarven
            const bool stereo = ! fb.r.empty();
            float a = readBuf (fb.l, fieldPos), ar = stereo ? readBuf (fb.r, fieldPos) : a;
            if (fieldPos >= len - xf)
            {
                const double bp = fieldPos - (len - xf);
                const float t = (float) (bp / xf);
                const float b = readBuf (fb.l, bp), brr = stereo ? readBuf (fb.r, bp) : b;
                a = a * std::sqrt (1.0f - t) + b * std::sqrt (t);
                ar = ar * std::sqrt (1.0f - t) + brr * std::sqrt (t);
            }
            fl += a * sFieldSmp * 0.8f; fr += ar * sFieldSmp * 0.8f;
            fieldPos += (double) fb.rate / (double) sr;
            if (fieldPos >= len) fieldPos -= (len - xf);
        }
        fl *= gate; fr *= gate;

        // eko (pingpong)
        const float dOutL = dlyL.read (dlyT * sr), dOutR = dlyR.read (dlyT * sr);
        dlyL.push (filtD.lp ((pulseL + pulseR) * 0.5f) + dlyLp.lp (dOutR) * sFb);
        dlyR.push (dOutL);
        const float ekoG = sEko * sFx;

        // reverb (FDN)
        float rin = drone * 0.55f + (padL + padR) * 0.5f * 0.85f + (pulseL + pulseR) * 0.5f * 0.65f
                  + (fl + fr) * 0.5f * 0.22f + (dOutL + dOutR) * 0.5f * ekoG * 0.6f;
        rin = filtS.lp (rin);
        rin = revHp.run (rin).hp;
        for (auto& a : diff) rin = a.run (rin);
        float y[kLines];
        for (int k = 0; k < kLines; ++k)
        {
            float len = fdnLen[k];
            if (k == 0) len += modA; else if (k == 5) len += modB;
            const float raw = fdn[k].read (len);
            fdnLp[k] += (raw - fdnLp[k]) * revDampC;
            y[k] = fdnLp[k];
        }
        float v[kLines];
        for (int k = 0; k < kLines; ++k) v[k] = y[k];
        for (int h = 1; h < kLines; h <<= 1)
            for (int a = 0; a < kLines; a += h * 2)
                for (int b = a; b < a + h; ++b) { const float x0 = v[b], x1 = v[b + h]; v[b] = x0 + x1; v[b + h] = x0 - x1; }
        constexpr float norm = 0.35355339f;
        for (int k = 0; k < kLines; ++k) fdn[k].push (rin * ((k & 1) ? -0.5f : 0.5f) + v[k] * norm * fdnG[k]);
        const float revL = (y[0] - y[2] + y[4] - y[6]) * revOutGain;
        const float revR = (y[1] - y[3] + y[5] - y[7]) * revOutGain;
        const float wet = sRum * 1.1f * sFx;

        if (stems != nullptr)
        {
            const float v[kStemChannels] = { drone * 0.75f, drone * 0.75f, padL * 0.75f, padR * 0.75f,
                                             pulseL * 0.6f, pulseR * 0.6f, fl * 0.75f, fr * 0.75f };
            for (int k = 0; k < kStemChannels; ++k) if (stems[k] != nullptr) stems[k][i] = v[k];
        }

        const float dryL = filtL.lp (drone + padL + pulseL * 0.8f + fl);
        const float dryR = filtR.lp (drone + padR + pulseR * 0.8f + fr);
        float outL = dryL + dOutL * ekoG + revL * wet;
        float outR = dryR + dOutR * ekoG + revR * wet;
        outL *= 0.75f; outR *= 0.75f;

        // master: värme, lågcut, limiter
        const float k = 1.0f + sWarm * 5.0f, tk = std::tanh (k);
        outL = std::tanh (outL * k) / tk; outR = std::tanh (outR * k) / tk;
        outL = hpL.run (outL).hp; outR = hpR.run (outR).hp;
        const float pk = std::max (std::fabs (outL), std::fabs (outR));
        limEnv = pk > limEnv ? pk : limEnv * limRel;
        const float lg = limEnv > 0.89f ? 0.89f / limEnv : 1.0f;
        L[i] = clampf (outL * lg * sVol, -1.0f, 1.0f);
        R[i] = clampf (outR * lg * sVol, -1.0f, 1.0f);
        ++sampleClock;
    }
    checks.fetch_add (1, std::memory_order_release);
}
} // namespace mdl4
