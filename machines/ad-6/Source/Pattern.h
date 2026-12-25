#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <atomic>
#include <vector>
#include "Voices.h"

// Mönster och sekvenserare. All tid räknas i PPQ (kvartsnoter från låtens början), så att samma
// mönster alltid hamnar på samma ställe och MIDI-exporten blir identisk med uppspelningen.
// Slumpen (probability, humanize) är deterministisk: den beror på ljud, stegets position i låten och
// mönstrets frö. Samma takt låter alltid likadant – tills man trycker Reroll (nytt frö).
namespace ad6::seq
{
inline constexpr int maxSteps = 32;
inline constexpr int maxRatchet = 4;
inline constexpr int numSlots = 4;          // mönster A–D
inline constexpr int maxChain = 16;

// Villkor per steg. Allt räknas från positionen i låten, så uppspelning = export.
// "a:b" = slaget spelas varv a av b (ljudets eget varv, dvs. dess steglängd). fill/notFill = frasens sista takt
// eller alla andra, first = frasens första takt (frasens längd = Phrase). Ordningen sparas i projekt: nya sist.
enum Cond { always = 0, c1of2, c2of2, c1of3, c2of3, c3of3, c1of4, c2of4, c3of4, c4of4, c1of8, c8of8, condFill, condNotFill, condFirst, numConds };
const char* condName (int cond) noexcept;   // "1:2", "FILL" …

// Parameterlås: ett steg kan ha ett eget värde för de här rattarna. Ordningen är låst (sparas i projekt).
enum Lock { lkTune = 0, lkDecay, lkTone, lkSnap, lkDrive, lkCutoff, lkStart, numLocks };
inline constexpr float noLock = -1.0e9f;
inline bool isLocked (float v) noexcept { return v > -1.0e8f; }
const char* lockSuffix (int lock) noexcept;  // parametersuffix (pid::sTune …)
struct LockSet
{
    std::array<float, numLocks> v;
    LockSet() { v.fill (noLock); }
    bool any() const noexcept { for (float x : v) if (isLocked (x)) return true; return false; }
    void apply (dsp::VoiceParams& p) const noexcept;
};

template <typename T>
using Grid = std::array<std::array<std::atomic<T>, maxSteps>, dsp::numVoices>;

struct Pattern
{
    // Atomics: GUI skriver, ljudtråden läser.
    Grid<bool> on;
    Grid<float> velocity;      // 0.05..1
    Grid<float> probability;   // 0..1 (1 = spelar alltid)
    Grid<int> ratchet;         // 1..4 slag inom steget
    Grid<float> nudge;         // -0.5..0.5 av ett steg (negativt = tidigare)
    Grid<int> cond;            // Cond
    std::array<Grid<float>, numLocks> lock;   // låsta värden (riktiga enheter) eller noLock
    std::atomic<uint32_t> seed { 1 };

    Pattern() { setDefault(); }

    void clear();
    void clearVoice (int voice);
    void clearStep (int voice, int step);   // av, med standardvärden
    void copyFrom (const Pattern& other);
    LockSet locks (int voice, int step) const;
    void setDefault();      // ett enkelt technomönster att starta från

    // Ett ljuds steg som text. Antingen ett tecken per steg ("x...x...") eller tokens med mellanslag:
    //   "."  tyst          "X" 100 %   "x" 78 %   "o" 55 %   "-" 32 % (spökslag)
    //   Tillägg: "?66" = 66 % sannolikhet, "*3" = ratchet 3, ">12" / "<8" = 12 % senare / 8 % tidigare.
    //            "/1:2" = villkor (1:2 … 8:8, /fill, /!fill, /1st).
    //   Ex: "X . x?66 . o>12 . X*2 . "
    void setVoiceFromString (int voice, const juce::String& steps);

    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree& tree);
};

// Fyra mönster och kedjan mellan dem. Tom kedja = det valda mönstret spelas hela tiden.
struct PatternBank
{
    std::array<Pattern, numSlots> slot;
    std::array<std::atomic<int>, maxChain> chain {};
    std::atomic<int> chainLen { 0 };
    std::atomic<int> chainBars { 1 };                 // takter per bokstav

    void setChain (const juce::String& letters, int bars);   // "AAAB"; andra tecken hoppas över
    juce::String chainText() const;
    void copyFirstToAll();
    juce::ValueTree toTree() const;                   // B–D och kedjan (A sparas som förut i "Pattern")
    void fromTree (const juce::ValueTree& tree);      // saknas noden (äldre projekt): B–D = kopior av A, ingen kedja
};

// Det som gäller just nu (läses en gång per block / per export).
struct Settings
{
    double stepPpq = 0.25;
    float swing = 0.0f;                           // 0..1, fördröjer vartannat steg upp till 1/3 steg
    float humanize = 0.0f;                        // 0..1, små variationer i tid och styrka
    // Låt (song): gör långa exporter levande. Allt beror på takten i låten -> export = uppspelning.
    float evolve = 0.0f;                          // 0..1, varje ljuds täthet varierar långsamt över låten
    float fills = 0.0f;                           // 0..1, chans till fill (toms/virvel) i sista takten av en fras
    int phraseBars = 8;                           // frasens längd i takter
    double barPpq = 4.0;                          // en takts längd (från taktarten)
    // Låtform (ijoli::arr): intro, uppbyggnad, huvuddel, break 32 takter med buildup, drop, outro.
    // arrStart/arrEnd = arrangemangets gränser (markörerna / exportområdet). arrEnd <= arrStart = inget slut.
    int arrForm = 0;
    double arrStart = 0.0, arrEnd = 0.0;
    // Kedja: chainLen 0 = mönstret som skickas till generate(). Annars väljer takten i låten mönster ur slots.
    std::array<const Pattern*, numSlots> slots {};
    std::array<int, maxChain> chain {};
    int chainLen = 0, chainBars = 1;
    std::array<int, dsp::numVoices> length {};    // 1..32 per ljud
    std::array<bool, dsp::numVoices> enabled {};  // spelar sekvensern ljudet?

    Settings() { length.fill (16); enabled.fill (true); }
};

struct Hit
{
    double ppq = 0;
    int voice = 0;
    float velocity = 1;
    LockSet locks {};
    double grid = -1.0e18;   // slagets plats i rutnätet före nudge/humanize: avgör vilken del av låtformen det hör till
};

// Vilket mönster (0..3) kedjan spelar vid ppq, eller -1 utan kedja.
int slotAt (const Settings& s, double ppq) noexcept;

double stepStart (int64_t step, const Settings& s) noexcept;

// Alla slag med start i [fromPpq, toPpq), sorterade i tid. voiceMask: vilka ljud (bit per ljud).
void generate (const Pattern& p, const Settings& s, double fromPpq, double toPpq, uint32_t voiceMask,
               std::vector<Hit>& out);

// MIDI-fil (960 tick/kvartsnot), tid 0 = fromPpq. Ett spår per ljud (typ 1-fil med tempospår först).
// Bara ljud i voiceMask som har slag tas med. Tonlängd: 1/32 (kortare vid ratchet).
juce::MidiFile renderMidiFile (const Pattern& p, const Settings& s, double fromPpq, double toPpq, uint32_t voiceMask,
                               double bpm, int timeSigNum, int timeSigDen,
                               bool oneTrack = false,      // alla ljud i ett enda klipp (GM-noterna)
                               bool sectionMap = false);   // extra spår "Sections": en ton där varje del i låtformen börjar
} // namespace ad6::seq
