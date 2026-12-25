#pragma once
// LS-40 – generativt sample-landskap. Ingen JUCE: samma kod används av pluginet och av testerna.
// Fyra granulära lager placeras på olika avstånd i ett gemensamt rum. Allt andas tillsammans.
// Ett instrument: tyst tills MIDI-toner spelas. Varje ton transponerar lagren (C4 = originalhöjd), ackord fungerar.
#include "Dsp.h"
#include "Sounds.h"
#include "music/Arrangement.h"
#include <array>
#include <atomic>

namespace ls40
{
struct LayerParams
{
    int src = 0;                 // 0..4 inbyggda ljud, 5 = eget ljud (USER)
    float level = 0.7f, dist = 0.5f, pitch = 0.0f, stretch = 0.4f, pan = 0.0f;
    float tone = 0.5f;           // klang: 0 mörk (resonant lågpass), 0,5 neutral, 1 ljus (högpass)
    float fine = 0.0f;           // finstämning i cent (±100)
    bool on = true;
};

struct Params
{
    LayerParams layer[4] { { 0, 0.7f, 0.45f, 0.0f, 0.25f, -0.55f, 0.5f, 0.0f, true }, { 2, 0.75f, 0.7f, -12.0f, 0.75f, 0.2f, 0.5f, 0.0f, true },
                           { 1, 0.55f, 0.88f, 0.0f, 0.35f, 0.7f, 0.5f, 0.0f, true }, { 3, 0.6f, 0.62f, 0.0f, 0.5f, -0.15f, 0.5f, 0.0f, true } };
    float size = 14.0f, dark = 0.55f, mix = 0.65f; bool hold = false;     // rum
    float breath = 0.5f, coexist = 0.5f, mystery = 0.4f, weather = 0.35f; // atmosfär
    float drone = 0.35f, droneTone = 0.35f; int seed = 17;
    float attack = 0.8f, release = 4.0f;                                   // tonernas ton-/avklingning (sekunder)
    float far = 0.5f, time = 0.5f, vol = 0.8f;                             // makro
    float cutoff = 20000.0f, reso = 0.0f;                                  // makro: lågpass på hela ljudet. 20 kHz = filtret är helt bortkopplat
    int arrForm = 0;                                                       // låtform (ijoli::arr), 0 = av. Gäller bara när DAW:en spelar.
    float bend = 0.0f;                                                     // pitch-hjul (halvtoner), ingen parameter
};

struct Transport
{
    bool valid = false, playing = false;
    double bpm = 90.0, ppq = 0.0;
    double barPpq = 4.0, arrStart = 0.0, arrEnd = 0.0;   // låtformens gränser (arrEnd <= arrStart = inget slut)
};

class Engine
{
public:
    static constexpr int kLayers = 4, kUserSrc = 5;
    static constexpr int kStemChannels = 8;   // lager 1–4, L/R, torra före rummet

    Params p;

    void prepare (double sampleRate);
    void noteOn (int note, float velocity = 1.0f);
    void noteOff (int note);
    void allNotesOff();
    void setSustain (bool down);           // pedal (CC64): släppta toner ligger kvar tills pedalen går upp
    void setTransport (const Transport& t);
    // Eget ljud per lager (trådsäkert; se sampleChecks för när det gamla får frigöras).
    uint32_t sampleChecks() const { return checks.load (std::memory_order_acquire); }      // två fler sedan bytet = det gamla ljudet används inte
    void setUserSample (int layer, const SampleBuf* s) { userNext[(size_t) layer].store (s, std::memory_order_release); }
    void render (float* L, float* R, int n, float* const* stems = nullptr);

    // För GUI och tester.
    std::array<std::atomic<float>, kLayers> meter {};     // lagrens nivå (RMS)
    std::atomic<int> eventCount { 0 };                     // ökar vid varje avlägsen händelse
    std::atomic<float> eventPan { 0.0f };
    std::atomic<int> lowestNote { -1 };                     // lägsta ton som låter (-1 = ingen)
    std::atomic<int> notesHeld { 0 };                       // antal nedtryckta toner
    std::array<std::atomic<unsigned long long>, 2> heldMask {}; // vilka toner som hålls (bit per MIDI-not)
    std::atomic<bool> running { false };                    // något låter (en ton hålls eller klingar av)

private:
    static constexpr int kCtl = 32, kGrains = 24, kEvents = 4, kEventGrains = 6;
    float sr = 48000.0f, ctlDt = kCtl / 48000.0f;
    int ctlCount = 0;
    long long sampleClock = 0;
    Rng rng, noise;
    Transport tr; bool wasPlaying = false;
    static constexpr int kVoices = 8;
    struct Voice { int note = -1; float vel = 0, env = 0, target = 0; long long age = 0; bool held = false, sus = false; };
    Voice vo[kVoices];
    long long voiceClock = 0;
    bool sustain = false;
    float maxEnv = 0.0f, envA = 0.001f, envR = 0.0001f;
    int activeCount = 0, lastNote = 57;
    int pickVoice();
    float hann[513] {};

    struct Grain { const SampleBuf* buf = nullptr; double pos = 0, inc = 1; int len = 0, age = 0, voice = -1; float amp = 0; bool on = false; };
    static float readBuf (const std::vector<float>& v, double pos);
    float window (int age, int len) const;

    struct Layer
    {
        Grain g[kGrains];
        double pos = 0;               // läsposition i källan (sekunder)
        double nextSpawn = 0;         // sampel till nästa korn
        float hpL = 0, hpR = 0, hpC = 0.01f;
        Svf lpL, lpR, toneL, toneR; bool toneHigh = false; float tonePeak = 0.0f;
        Lfo breath;
        float sLevel = 0, sDry = 1, sSend = 0.2f, sPanL = 0.7f, sPanR = 0.7f, duck = 1.0f, ms = 0.0f;
        const SampleBuf* source() const { return buf; }
        const SampleBuf* buf = nullptr;
    };
    Layer lay[kLayers];
    std::array<std::atomic<const SampleBuf*>, kLayers> userNext {};
    std::atomic<uint32_t> checks { 0 };
    const SampleBuf* user[kLayers] {};
    void resolveSource (int i);
    void spawnGrain (int i);

    // avlägsna händelser
    struct Event { bool on = false; Grain g[kEventGrains]; const SampleBuf* buf = nullptr; double src = 0, inc = 1;
                   int len = 0, age = 0, nextGrain = 0; float panL = 0.7f, panR = 0.7f; Svf bpL, bpR; };
    Event ev[kEvents];
    double nextEvent = 0;
    void spawnEvent();

    // rum: huvudrum + frysrum (HOLD)
    struct Fdn
    {
        static constexpr int N = 8;
        DelayLine d[N]; float len[N] {}, base[N] {}, g[N] {}, lp[N] {};
        Allpass apL[2], apR[2];
        DelayLine pre; int preLen = 1;
        float damp = 0.5f;
        void init (float sr, float preMs);
        void set (float scale, float t60, float dampHz, float sr);
        void process (float inL, float inR, float& oL, float& oR, float mod);
    };
    Fdn space, freeze;
    float freezeIn = 0.0f, freezeOut = 0.0f, holdTimer = 0.0f; bool wasHold = false, holdMute = false;
    Lfo spaceMod;

    // eko för händelser
    DelayLine echoL, echoR; float echoLpL = 0, echoLpR = 0;

    // väder
    float hissHp = 0, hissPrev = 0, crk = 0, crkDec = 0.85f;

    // drone
    Osc dSaw1, dSaw2, dSine; Svf dLpL; Lfo dLfo; float dRoot = 55.0f;

    // master
    float dcL = 0, dcR = 0, dcPL = 0, dcPR = 0, limEnv = 0, limRel = 0.9999f;
    float sVol = 0, sMix = 0.65f;
    Svf filtL, filtR; float sCutLog = std::log (20000.0f), sRes = 0.0f, filtMix = 0.0f;   // filtMix 0 = originalljudet, bit för bit

    // låtform: lagren kommer och går, breaken drar landskapet närmare. Allt exakt 1 (och 0) när formen är av.
    struct SongMix { float layer[kLayers] { 1, 1, 1, 1 }; float far = 0, drone = 1, mystery = 1, weather = 1, vol = 1; };
    SongMix sm;
    bool songEnded = false, wasOutro = false;   // låten har tonat ut
    bool songOn = false;
    double songPpq = 0.0;
    static SongMix songTarget (const ijoli::arr::Section&);

    void resetGenerative();
    void control();
    void updateFilter (float c);
    int lowestActive() const;
};
} // namespace ls40
