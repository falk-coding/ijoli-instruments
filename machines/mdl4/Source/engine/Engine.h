#pragma once
// mdl4 – generativ ambientmotor. Ingen JUCE: samma kod används av pluginet och av testerna.
// Tonmaterialet = de MIDI-toner som hålls (eller ligger kvar via Latch).
#include "Dsp.h"
#include "../music/Pulse.h"
#include <array>
#include <atomic>

namespace mdl4
{
// Ett inläst ljud (från FIELD- eller PULSE-luckan). Ägs av pluginet; motorn läser bara.
struct SampleBuf
{
    std::vector<float> l, r;      // r tom = mono
    float rate = 48000.0f;
};

struct Params
{
    // drone
    float droneLvl = 0.55f, droneTone = 0.35f, sub = 0.5f, width = 0.4f;
    // pad
    float padLvl = 0.5f, padTone = 0.4f, glide = 0.55f, change = 18.0f;
    // puls
    float pulseLvl = 0.3f; int steps = 16, hits = 5, rot = 0; float dens = 0.7f, klang = 0.4f;
    // fält
    float rain = 0.0f, wind = 0.15f, crick = 0.0f, sea = 0.0f, fieldSmp = 0.7f;
    // puls: eget ljud i stället för FM-klockor
    bool pulseSample = false; float pulseTune = 0.0f;   // halvtoner
    // filter (resonant lågpass på alla lager, före rum och eko)
    float cutoff = 20000.0f, reso = 0.0f;
    // rum
    bool fxOn = true; float rum = 0.7f, size = 0.7f, dark = 0.5f, eko = 0.3f; int ekoTid = 1; float fb = 0.45f;
    // master och styrning
    float warm = 0.3f, ljus = 0.5f, rorelse = 0.4f, vol = 0.8f;
    int seed = 1;
    int byte = 0;      // 0 glid, 1 direkt, 2 nästa takt
    bool latch = false;   // av som standard: tyst när inga tangenter hålls
    int oktav = 0;     // 0 fri, 1 strikt
    int arrForm = 0;   // låtform (ijoli::arr), 0 = av. Gäller bara när DAW:en spelar.
};

struct Transport
{
    bool valid = false, playing = false;
    double bpm = 70.0, ppq = 0.0;
    int beatsPerBar = 4;
    double barPpq = 4.0, arrStart = 0.0, arrEnd = 0.0;   // låtformens gränser (arrEnd <= arrStart = inget slut)
};

class Engine
{
public:
    Params p;

    void prepare (double sampleRate);
    void noteOn (int note);
    void noteOff (int note);
    void allNotesOff();
    void setSustain (bool down);           // pedal (CC64): släppta toner ligger kvar tills pedalen går upp
    // Byt ljud i luckorna (trådsäkert; pekaren måste leva tills nästa byte + ett block).
    uint32_t sampleChecks() const { return checks.load (std::memory_order_acquire); }      // två fler sedan bytet = det gamla ljudet används inte
    void setFieldSample (const SampleBuf* s) { fieldNext.store (s, std::memory_order_release); }
    void setPulseSample (const SampleBuf* s) { pulseNext.store (s, std::memory_order_release); }
    void setTransport (const Transport& t);
    // stems (valfritt): 8 pekare – drone L/R, pad L/R, puls L/R, fält L/R – torra lager före rum och master.
    // nullptr (eller en enskild nullptr) = skriv inte.
    static constexpr int kStemChannels = 8;
    void render (float* L, float* R, int n, float* const* stems = nullptr);

    // För GUI/tester: tonmaterial och toner som låter (bitmask per MIDI-not).
    std::array<std::atomic<bool>, 128> material {};
    std::array<std::atomic<bool>, 128> sounding {};
    struct PulseLog { long long step; pulse::Hit hit; };
    std::vector<PulseLog>* pulseLog = nullptr;    // bara för tester

private:
    static constexpr int kCtl = 32;           // kontrollhastighet i sampel
    static constexpr int kPad = 4, kBells = 16, kDrops = 24, kCrick = 3;

    float sr = 48000.0f, ctlDt = kCtl / 48000.0f;
    int ctlCount = 0;
    Rng rng, noiseRng;
    Transport tr;
    bool wasPlaying = false;
    double eighthPos = 0.0;      // position i åttondelar
    long long lastEighth = -1;

    // MIDI / tonmaterial
    std::array<bool, 128> keys {};
    std::array<bool, 128> mat {};
    std::array<bool, 128> sus {};
    bool sustain = false;
    int keysDown = 0;
    bool matDirty = false, pendingBar = false;
    long long lastBar = -1;
    std::vector<int> padCands, pulseCands;
    int matCount() const;
    void buildCands();
    void applyMaterial (bool instant);
    void resetGenerative();

    // låtform: lagrens nivåer per del. Allt exakt 1 (och 0) när formen är av, så att ljudet är oförändrat.
    struct SongMix { float drone = 1, sub = 1, pad = 1, field = 1, room = 1, vol = 1, bright = 0; };
    SongMix sm;
    bool songEnded = false, wasOutro = false;   // låten har tonat ut
    int lastStrict = 0;
    bool songOn = false;
    ijoli::arr::Section section (double ppq) const;
    static SongMix songTarget (const ijoli::arr::Section&);

    float gate = 0.0f;           // mjuk till/från när tonmaterial finns

    // drone
    struct DroneGroup { Osc saw[3]; Lfo breathe, drift[3]; float on = 1.0f, onT = 1.0f, semis = 0; };
    DroneGroup dg[3];            // grundton, oktav, kvint
    Osc subA, subB, subC;
    float droneNote = 45.0f, droneTarget = 45.0f, droneGlideC = 0.01f, subFifthOn = 0, subFifthT = 0;
    Svf droneF; Lfo droneLfo; bool droneActive = false;

    // pad
    struct PadVoice { Osc o[3]; Lfo breathe, det[3]; float semi = 60, target = 60, glideC = 0.01f, breatheGain = 0.5f; int note = 60; };
    PadVoice pv[kPad];
    Svf padFL, padFR; Lfo padLfo;
    long long nextChange = 0, sampleClock = 0;
    void movePad();
    void assignPad (bool fresh, float glideSeconds);

    // puls
    struct Bell { bool on = false; int delay = 0; float cph = 0, mph = 0, cinc = 0, minc = 0, beta = 0, betaC = 1, amp = 0, peak = 0, att = 0, decC = 1, pl = 0.7f, pr = 0.7f; int note = 0; bool attack = true; };
    Bell bells[kBells];
    Svf pulseFL, pulseFR;
    void pulseStep (long long step);
    void trigBell (const pulse::Hit&);

    // fält
    Pink pinkA, pinkB, pinkC, pinkD, pinkE;
    Svf rainHpL, rainLpL, rainHpR, rainLpR, windBp[2], seaLp;
    Lfo windL1[2], windL2[2], windAmp[2]; float windGain[2] { 0.6f, 0.6f };
    struct Drop { bool on = false; Osc o; float f = 0, fEnd = 0, fC = 0, amp = 0, peak = 0, decC = 1, pl = 0, pr = 0; int age = 0; };
    Drop drops[kDrops];
    struct Cricket { Osc o; float pan = 0; long long next = 0, start = -1; int n = 0; float v = 0; };
    Cricket crk[kCrick];
    float seaAmp = 0.12f, seaCut = 280.0f; long long waveStart = 0; float wavePer = 9.0f;

    // rum
    static constexpr int kLines = 8;
    DelayLine fdn[kLines]; float fdnLen[kLines] {}, fdnLenT[kLines] {}, fdnLp[kLines] {}, fdnG[kLines] {};
    Allpass diff[4];
    Lfo fdnMod[2]; float modA = 0, modB = 0;
    Svf revHp;
    float revDampC = 0.5f, revOutGain = 0.3f;
    DelayLine dlyL, dlyR; float dlyT = 0, dlyTT = 0; Svf dlyLp;
    void updateRoom();

    // ljudluckor
    std::atomic<const SampleBuf*> fieldNext { nullptr }, pulseNext { nullptr };
    std::atomic<uint32_t> checks { 0 };
    const SampleBuf* fieldBuf = nullptr;
    const SampleBuf* pulseBuf = nullptr;
    double fieldPos = 0.0;
    struct SVoice { bool on = false; int delay = 0; double pos = 0, inc = 1; float amp = 0, peak = 0, att = 0, decC = 1, pl = 0.7f, pr = 0.7f; int note = 0; bool attack = true; };
    static constexpr int kSVoices = 16;
    SVoice svoices[kSVoices];
    void trigSample (int note, float vel, int delay, float pan);
    static float readBuf (const std::vector<float>& v, double pos);

    // filter
    Svf filtL, filtR, filtS, filtD;
    float sCutLog = 9.9f, sRes = 0.0f, sFieldSmp = 0.7f;

    // master
    Svf hpL, hpR;
    float limEnv = 0.0f, limRel = 0.9999f;
    int uiCount = 0;

    // utjämnade nivåer
    float sDrone = 0, sSub = 0, sPad = 0, sPulse = 0, sRain = 0, sWind = 0, sSea = 0, sRum = 0, sEko = 0, sFb = 0, sVol = 0, sWarm = 0, sFx = 1;

    void control();
};
} // namespace mdl4
