#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <vector>
#include "music/Harmony.h"

// Sekvenser/arpeggiator. All tidsberäkning utgår från låtens position i PPQ (kvartsnoter från takt 1),
// så att samma mönster alltid hamnar på samma ställe – och så att en MIDI-export blir identisk med
// det som spelas. Samma kod används för realtid och export.
namespace sh812::seq
{
inline constexpr int maxSteps = 64;
inline constexpr int baseSteps = 32;       // parametrarna seqLength m.fl. går till 32, resten ligger i seqLengthX m.fl. (gammal automation behåller sin betydelse)
inline constexpr int maxMeetBars = 256;
inline constexpr int maxHeld = 16;
inline constexpr int polyLanes = 4;        // Polyrytm: antal spår
inline constexpr int polyMaxSteps = 8;     // tonhöjdssteg per spår
inline constexpr int polyMaxPulses = 16;

// off/arp/seq motsvarar parametern seqMode. poly = Polyrytm-läget (egen av/på-parameter, polyOn).
enum class Mode { off = 0, arp, seq, poly };
enum class ArpOrder { up = 0, down, upDown, random, asPlayed };

inline const juce::StringArray modeNames { "Off", "Arp", "Seq" };
inline const juce::StringArray rateNames { "1/4", "1/8", "1/8T", "1/8D", "1/16", "1/16T", "1/16D", "1/32" };
inline const juce::StringArray arpOrderNames { "Up", "Down", "Up/Down", "Random", "As Played" };
inline const juce::StringArray polyTypeNames { "Bar", "Div" };   // slag per takt / klockdelare

double rateToPpq (int rateIndex) noexcept;

// Stegdata. Atomics: GUI skriver, ljudtråden läser.
struct Pattern
{
    std::array<std::atomic<bool>, maxSteps> on, accent, tie;
    std::array<std::atomic<int>, maxSteps> pitch;      // -24..24 halvtoner
    std::array<std::atomic<float>, maxSteps> prob;     // 0..1
    std::array<std::atomic<float>, maxSteps> gate;     // 0.05..1 av steget

    // Polyrytm: tonhöjdssteg per spår (-24..24 halvtoner), går ett steg för varje slag spåret spelar.
    std::array<std::array<std::atomic<int>, polyMaxSteps>, polyLanes> lanePitch;

    Pattern() { setDefault(); }

    void setDefault();          // allt (steg + spår)
    void resetSteps();          // bara stegsekvenserarens steg
    void resetLanes();          // bara Polyrytm-spårens tonhöjder
    void copyFrom (const Pattern& other);

    // Kompakt textformat för presets: ett token per steg, separerade med mellanslag.
    //   "."      = av
    //   "7"      = på, +7 halvtoner          "-5" = på, -5 halvtoner
    //   "!"      = accent                    "~"  = tie/slide till nästa steg
    //   "?60"    = 60 % sannolikhet          "_"  = lång gate (95 %)   "'" = kort gate (20 %)
    // Exempel: "0! 0 12 . 3~ 5 . 7?50"
    void fromString (const juce::String& text);

    // Polyrytm-spårens tonhöjder: spår separerade med "|", steg med mellanslag. Ex: "0 7 12 | 0 | -12 -5"
    // Rör inte stegen. Tomt = alla 0.
    void lanesFromString (const juce::String& text);

    // Euklidisk rytm: sprider `hits` jämnt över `steps` steg, roterat `rotate` steg.
    void applyEuclid (int hits, int steps, int rotate);

    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree& tree);
};

// Parametrar som gäller just nu (läses en gång per block / per export).
struct Settings
{
    Mode mode = Mode::off;
    double stepPpq = 0.25;
    float swing = 0.0f;        // 0..1, fördröjer varannan ton upp till 1/3 steg
    float gateScale = 1.0f;
    ArpOrder arpOrder = ArpOrder::up;
    int arpOctaves = 1;
    int length = 16, accentLength = 16, gateLength = 16;
    // Meet: mönstret börjar om från steg 1 var meetPpq:e kvartsnot, räknat från låtens början. 0 = av.
    // Samma värde i flera instanser -> alla möts på samma taktslag, vilka längder de än har.
    double meetPpq = 0.0;

    // Polyrytm (används när mode == poly)
    struct Lane
    {
        bool on = false;
        int type = 0;          // 0 = Bar (pulses slag per cykel), 1 = Div (ett slag var pulses:e steg av Rate)
        int pulses = 4;        // 1..16
        int hits = 16;         // euklidisk gallring: så många av pulses spelas (>= pulses = alla). Bara Bar.
        int pitch = 0;         // -24..24
        int steps = 1;         // 1..8 tonhöjdssteg ur Pattern::lanePitch
    };
    std::array<Lane, polyLanes> lanes {};
    int polyBars = 1;          // cykelns längd i takter (Bar-spår)
    double barPpq = 4.0;       // en takts längd i kvartsnoter (från taktarten)

    // Låt (song, v1.9): gör långa exporter levande. Allt beror på positionen i låten -> export = uppspelning.
    float evolve = 0.0f;       // 0..1: tätheten andas per fras, styrkan byggs upp genom frasen, oktavlyft mot slutet
    float fills = 0.0f;        // 0..1: chans till fill (rullningar som stiger) i frasens sista taktslag
    int phraseBars = 8;        // frasens längd i takter
    // Låtform (ijoli::arr, samma som AD-6): intro, uppbyggnad, huvuddel, break 32 takter med buildup, drop, outro.
    int arrForm = 0;
    // Ackordföljd (ijoli::harm, samma som mdl4 och LS-40): flyttar tonerna i tonarten för den lägsta hållna tangenten.
    int chordProg = 0;                     // 0 = av, annars ijoli::harm::progressions[chordProg - 1]
    int chordMode = 0;
    int chordBars = 2;
    double arrStart = 0.0, arrEnd = 0.0;   // arrangemangets gränser (markörerna / exportområdet)

    double polyCyclePpq() const noexcept { return std::max (1, polyBars) * std::max (0.25, barPpq); }
};

// Steget räknat från senaste mötet (utan Meet: från låtens början). Mönster, accenter och gate läses med det.
int64_t cycleStep (int64_t n, const Settings& s) noexcept;

// Går mönsterlängden jämnt upp i mötet?
struct MeetFit
{
    bool grid = false;       // mötet hamnar på ett steg (t.ex. inte alltid med punkterade steg)
    bool length = false;     // mönstret hinner precis klart
    int suggestion = 0;      // närmaste längd som går jämnt upp
};
MeetFit meetFit (const Settings& s) noexcept;
// Så många takter det tar innan mönstret börjar på taktens första slag igen (0 = mer än maxMeetBars).
int barsUntilDownbeat (const Settings& s) noexcept;

// Polyrytm: tidpunkt (PPQ) för slag `n` på spår `lane`, och om slaget spelas (euklid).
// Slagens numrering börjar vid låtens början. Används av motorn och av GUI:ts ringar.
double polyPulsePpq (const Settings& s, int lane, int64_t n) noexcept;
double polyIntervalPpq (const Settings& s, int lane) noexcept;
bool polyPulseIsHit (const Settings& s, int lane, int64_t n) noexcept;
// Antal spelade slag före slag n (avgör vilket tonhöjdssteg som gäller).
int64_t polyHitIndex (const Settings& s, int lane, int64_t n) noexcept;
// Senaste slaget som startat vid eller före ppq.
int64_t polyPulseAt (const Settings& s, int lane, double ppq) noexcept;

// Ackordet/grundtonen som sekvensern spelar från.
struct Chord
{
    int count = 0;
    std::array<int, maxHeld> notes {};          // i tryckordning
};

struct NoteEvent
{
    double ppqOn = 0, ppqOff = 0;
    int note = 60;
    float velocity = 0.8f;
    bool tied = false;
    int64_t step = 0;
};

// Alla toner vars start ligger i [fromPpq, toPpq).
void generate (const Pattern& pattern, const Settings& settings, const Chord& chord,
               double fromPpq, double toPpq, std::vector<NoteEvent>& out);

// Håller reda på klingande toner: slår ihop tie på samma ton och kortar överlapp, så att
// realtid och export ger exakt samma noter.
class NoteStream
{
public:
    struct Out { double ppq; int note; float velocity; bool isOn; };

    void add (const NoteEvent& e, std::vector<Out>& out);
    // Släpp alla toner som slutar före `ppq`.
    void flushUntil (double ppq, std::vector<Out>& out);
    // Släpp allt nu (t.ex. när transporten stoppas). Tidpunkt = `ppq`.
    void flushAll (double ppq, std::vector<Out>& out);
    bool isEmpty() const noexcept { return count == 0; }

private:
    struct Pending { double off; int note; bool tied; };
    std::array<Pending, 64> pending {};
    int count = 0;
};

// Bygger en MIDI-fil (960 tick/kvartsnot) med mönstret från fromPpq till toPpq. Tid 0 i filen = fromPpq.
juce::MidiFile renderMidiFile (const Pattern& pattern, const Settings& settings, const Chord& chord,
                               double fromPpq, double toPpq, double bpm, int timeSigNum, int timeSigDen,
                               bool sectionMap = false);   // extra spår "Sections": en ton där varje del i låtformen börjar
} // namespace sh812::seq
