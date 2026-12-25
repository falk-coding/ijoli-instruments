#pragma once
// Gemensamt för syntarna: hållna toner, latch, mönster ur positionen i låten (uppspelning = export) och MIDI-fil.
#include "Product.h"
#include "Dsp.h"
#include "music/Arrangement.h"

namespace ijoli::lab
{
struct Held { int count = 0; int notes[16] {}; float velocity = 0.8f; };
struct Hit { double ppq, length; int note; float velocity; int track; };

inline bool euclid (int step, int steps, int hits, int rotate)
{
    if (hits <= 0) return false;
    const int s = (((step + rotate) % steps) + steps) % steps;
    return (s * hits) % steps < hits;
}
// Antal slag före steget, räknat från låtens början (så att tonföljden är densamma varje gång).
inline int hitsBefore (int step, int steps, int hits, int rotate)
{
    const int cycle = (int) std::floor ((double) step / steps), in = step - cycle * steps;
    int n = 0;
    for (int i = 0; i < in; ++i) n += euclid (i, steps, hits, rotate) ? 1 : 0;
    return cycle * hits + n;
}

class SynthEngine : public Engine
{
public:
    void prepare (double sampleRate) override
    {
        sr = sampleRate; hits.reserve (512); offs.reserve (512); offs.clear();
        phys = {}; held = {}; freePpq = 0; expected = -1; samplePos = 0; playedTo = longAgo; restart = false;
        prepareSound();
    }

    void process (float* L, float* R, int n, const juce::MidiBuffer& midi, const Transport& t, const float* v) override
    {
        values = v; tp = t;
        const double perSample = t.bpm / 60.0 / sr;
        double pos;
        if (t.playing ? std::abs (t.ppq - expected) >= 0.02 : expected >= 0) playedTo = longAgo;    // start, stopp eller hopp
        if (t.playing) { pos = std::abs (t.ppq - expected) < 0.02 ? expected : t.ppq; expected = t.ppq + n * perSample; freePpq = 0; }
        else { pos = freePpq; expected = -1; }
        const double step = t.playing ? (expected - pos) / n : perSample;
        const bool patternOn = patternEnabled (v);
        if (patternOn != wasPattern) { stopAll(); wasPattern = patternOn; }
        if (latched && ! latchEnabled (v)) { latched = false; copyHeld(); }
        if (latchEnabled (v) && phys.count > 0) latched = true;      // LATCH kan slås på medan ackordet hålls
        beginBlock (v);

        int done = 0;
        auto run = [&] (int to)
        {
            while (done < to)
            {
                const int len = std::min (32, to - done);
                const double a = pos + done * step, b = pos + (done + len) * step;
                hits.clear();
                // Börjar mönstret nu? Se ett och ett halvt sampel bakåt: DAW:en avrundar tonens plats, och ettan får inte missas.
                if (patternOn && (held.count > 0 || ! patternNeedsNotes())) { pattern (std::min (a, std::max (a - 1.5 * step, playedTo)), b, v, held, tp, hits); playedTo = b; }
                std::sort (hits.begin(), hits.end(), [] (const Hit& x, const Hit& y) { return x.ppq < y.ppq; });
                int at = 0;
                size_t h = 0;
                while (at < len)
                {
                    // nästa händelse: slag eller släpp
                    int next = len;
                    if (h < hits.size()) next = std::min (next, juce::jlimit (at, len - 1, (int) ((hits[h].ppq - a) / step)));
                    for (const auto& o : offs) next = (int) std::min<int64_t> (next, std::max<int64_t> (at, o.when - samplePos));
                    if (next > at) { render (L + done + at, R + done + at, next - at, v, a + at * step); at = next; }
                    for (size_t i = 0; i < offs.size();)
                        if (offs[i].when - samplePos <= at) { soundOff (offs[i].note); offs[i] = offs.back(); offs.pop_back(); } else ++i;
                    while (h < hits.size() && (int) ((hits[h].ppq - a) / step) <= at)
                    {
                        const auto& x = hits[h++];
                        soundOn (x.note, x.velocity, v);
                        for (size_t i = 0; i < offs.size();) if (offs[i].note == x.note) { offs[i] = offs.back(); offs.pop_back(); } else ++i;
                        if (offs.size() < 500) offs.push_back ({ samplePos + at + std::max<int64_t> (1, (int64_t) (x.length / step)), x.note });
                    }
                }
                samplePos += len;
                done += len;
            }
        };
        for (const auto meta : midi)
        {
            run (juce::jlimit (0, n, meta.samplePosition));
            handle (meta.getMessage(), v, patternOn);
            if (std::exchange (restart, false) && ! t.playing) { pos = -done * step; playedTo = longAgo; }      // stillastående DAW: mönstret börjar från början med ackordet
        }
        run (n);
        if (! t.playing) freePpq = pos + n * step;
        viewPattern (pos + n * step, v, patternOn && (held.count > 0 || ! patternNeedsNotes()));
    }

    juce::String readout() override
    {
        static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        juce::StringArray s;
        for (int i = 0; i < 128; ++i) if ((mask[(size_t) (i >> 6)].load() >> (i & 63)) & 1u) s.add (juce::String (nm[i % 12]) + juce::String (i / 12 - 2));
        return s.isEmpty() ? juce::String ("PLAY A NOTE") : s.size() > 5 ? juce::String (s.size()) + " NOTES" : s.joinIntoString (" ");
    }

    bool canDrag() const override { return true; }
    juce::MidiFile exportMidi (const float* v, double from, double to, const Transport& t) override
    {
        Held h;
        h.velocity = lastVelocity.load();
        for (int i = 0; i < 128 && h.count < 16; ++i) if ((lastMask[(size_t) (i >> 6)].load() >> (i & 63)) & 1u) h.notes[h.count++] = i;
        if (h.count == 0) for (int nn : { 45, 57, 60, 64 }) h.notes[h.count++] = nn;
        std::vector<Hit> all;
        Transport x = t; x.playing = true; x.arrStart = from; x.arrEnd = to;
        pattern (from, to - 1.0e-6, v, h, x, all);
        juce::MidiFile f;
        f.setTicksPerQuarterNote (960);
        juce::MidiMessageSequence tempo;
        tempo.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / std::max (1.0, t.bpm))));
        f.addTrack (tempo);
        for (int k = 0; k < tracks(); ++k)
        {
            juce::MidiMessageSequence s;
            s.addEvent (juce::MidiMessage::textMetaEvent (3, trackName (k)));
            for (const auto& e : all)
                if (e.track == k)
                {
                    const double on = std::round ((e.ppq - from) * 960.0);
                    s.addEvent (juce::MidiMessage::noteOn (1, e.note, e.velocity), on);
                    s.addEvent (juce::MidiMessage::noteOff (1, e.note), std::min (on + std::max (1.0, std::round (e.length * 960.0)), (to - from) * 960.0));
                }
            s.sort(); s.updateMatchedPairs();
            if (s.getNumEvents() > 1) f.addTrack (s);
        }
        return f;
    }

protected:
    virtual void prepareSound() = 0;
    virtual void beginBlock (const float*) {}
    virtual void render (float* L, float* R, int n, const float* v, double ppq) = 0;
    virtual void soundOn (int note, float velocity, const float* v) = 0;
    virtual void soundOff (int note) = 0;
    virtual void silence() = 0;
    virtual void pedal (bool) {}
    virtual bool patternEnabled (const float*) const { return false; }
    virtual bool latchEnabled (const float*) const { return false; }
    virtual void pattern (double, double, const float*, const Held&, const Transport&, std::vector<Hit>&) const {}
    virtual void viewPattern (double, const float*, bool) {}
    virtual bool patternNeedsNotes() const { return true; }       // false: mönstret spelar av sig självt
    virtual bool livePlay() const { return false; }               // true: tangenterna låter även när mönstret går
    virtual int tracks() const { return 1; }
    virtual juce::String trackName (int) const { return product().name; }

    double sr = 48000;
    const float* values = nullptr;
    Transport tp;
    Held held;

private:
    struct Off { int64_t when; int note; };
    std::vector<Hit> hits;
    std::vector<Off> offs;
    Held phys;                        // toner som är nertryckta just nu
    bool latched = false, wasPattern = false;
    static constexpr double longAgo = -1.0e18;
    double freePpq = 0, expected = -1, playedTo = longAgo;      // playedTo: hit har mönstret spelats
    bool restart = false;
    std::atomic<float> lastVelocity { 0.8f };
    int64_t samplePos = 0;
    std::array<std::atomic<uint64_t>, 2> mask {}, lastMask {};

    void stopAll() { for (const auto& o : offs) soundOff (o.note); offs.clear(); for (int i = 0; i < phys.count; ++i) soundOff (phys.notes[i]); }
    void copyHeld() { held = phys; publish(); }
    void publish()
    {
        uint64_t m[2] {};
        for (int i = 0; i < held.count; ++i) m[held.notes[i] >> 6] |= (uint64_t) 1 << (held.notes[i] & 63);
        for (size_t i = 0; i < 2; ++i) { mask[i] = m[i]; if (held.count > 0) lastMask[i] = m[i]; }
    }
    void handle (const juce::MidiMessage& m, const float* v, bool patternOn)
    {
        const int note = m.getNoteNumber();
        if (m.isNoteOn())
        {
            const bool fresh = phys.count == 0;
            if (fresh && held.count == 0) restart = true;
            int at = 0;
            while (at < phys.count && phys.notes[at] < note) ++at;
            if ((at >= phys.count || phys.notes[at] != note) && phys.count < 16)
            {
                for (int i = phys.count; i > at; --i) phys.notes[i] = phys.notes[i - 1];
                phys.notes[at] = note; ++phys.count;
            }
            lastVelocity = phys.velocity = m.getFloatVelocity();
            latched = latchEnabled (v);
            copyHeld();
            if (! patternOn || livePlay()) soundOn (note, m.getFloatVelocity(), v);
        }
        else if (m.isNoteOff())
        {
            for (int i = 0; i < phys.count; ++i)
                if (phys.notes[i] == note) { for (int j = i; j + 1 < phys.count; ++j) phys.notes[j] = phys.notes[j + 1]; --phys.count; break; }
            if (! latched) copyHeld();
            if (! patternOn || livePlay()) soundOff (note);
        }
        else if (m.isSustainPedalOn()) pedal (true);
        else if (m.isSustainPedalOff()) pedal (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { stopAll(); phys = {}; latched = false; pedal (false); copyHeld(); if (m.isAllSoundOff()) silence(); }
    }
};
} // namespace ijoli::lab
