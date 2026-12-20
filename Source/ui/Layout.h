#pragma once
// ============================================================================
//  mdl4 – ALL LAYOUT PÅ ETT STÄLLE: struct PanelLayout / kLayout nedan.
//  Koordinater i referensstorleken 1000 × 580 (= panel_bg.png). Fönstret skalas proportionellt.
//  Rattarnas storlek = filmstrip-rutornas storlek (small 64, large 112), toggle 48, pad 120.
//  Ändra här för att flytta saker. Inget här rör DSP eller parameterkopplingar.
//  tools/preview.py läser också den här filen – behåll radformatet för knobs/toggles/sections.
// ============================================================================
#include <array>

namespace mdl4::ui::layout
{
enum class Kind { Small, Large, Stepped };   // Stepped = vred för val-parametrar (använder small-strippen)

struct Knob    { const char* param; const char* label; float cx, cy; Kind kind; };   // mittpunkt
struct Toggle  { const char* param; const char* label; float x, y; };                // övre vänstra hörn
struct Pad     { const char* id;    const char* label; float x, y; };                // övre vänstra hörn (reserverad)
struct Section { const char* label; float x, y, w, h, frame; };   // frame: 1 = sliten tryckt ram, 2 = tydligare ram + infälld platta
struct Tick    { const char* param; float cx, cy; };                                 // lägestext runt ett vred
struct Rect    { float x, y, w, h; };

struct PanelLayout
{
    float refW, refH;
    float knobSmall, knobLarge, knobStepped, toggleSize, padSize, labelGap;
    float logoX, logoY;              // produktnamn + undertitel (vänster)
    float markX, markY;              // falk-monogrammet (höger)
    float midiLedX, midiLedY;
    Rect display;                     // försänkt bärnstensdisplay i topplisten
    std::array<Section, 10> sections;
    std::array<Knob, 34> knobs;
    std::array<Toggle, 4> toggles;
    std::array<Tick, 1> ticks;
    std::array<Pad, 0> pads;
};

inline constexpr PanelLayout kLayout {
    1000.0f, 580.0f,                 // referensstorlek
    64.0f, 112.0f, 64.0f, 48.0f, 120.0f, 10.0f,
    28.0f, 16.0f,                    // produktnamn
    928.0f, 16.0f,                   // monogram (övre vänstra hörn, 36 högt)
    262.0f, 40.0f,                   // MIDI-LED
    { 340.0f, 20.0f, 320.0f, 30.0f },  // display

    {{
        { "DRONE",     20,  74, 230, 180, 2 },
        { "PAD",      260,  74, 230, 180, 1 },
        { "PULSE",    500,  74, 290, 180, 1 },
        { "MACRO",    800,  74, 180, 370, 2 },
        { "FIELD",     20, 264, 230, 180, 1 },
        { "SPACE",    260, 264, 330, 180, 1 },
        { "CONTROL",  600, 264, 190, 180, 1 },
        { "FIELD SAMPLE",  20, 456, 300, 110, 1 },
        { "PULSE SAMPLE", 330, 456, 330, 110, 1 },
        { "FILTER",       670, 456, 310, 110, 2 },
    }},

    {{
        // drone
        { "droneLvl",  "LEVEL",        80, 122, Kind::Small },
        { "droneTone", "TONE",        190, 122, Kind::Small },
        { "sub",       "SUB",         80, 204, Kind::Small },
        { "width",     "WIDTH",      190, 204, Kind::Small },
        // pad
        { "padLvl",    "LEVEL",       320, 122, Kind::Small },
        { "padTone",   "TONE",        430, 122, Kind::Small },
        { "glide",     "GLIDE",       320, 204, Kind::Small },
        { "change",    "EVOLVE", 430, 204, Kind::Small },
        // puls
        { "pulseLvl",  "LEVEL",       545, 122, Kind::Small },
        { "steps",     "STEPS",       645, 122, Kind::Small },
        { "hits",      "HITS",       745, 122, Kind::Small },
        { "dens",      "DENSITY",     545, 204, Kind::Small },
        { "klang",     "TIMBRE",      645, 204, Kind::Small },
        { "rot",       "ROTATE",   745, 204, Kind::Small },
        // makro
        { "ljus",      "BRIGHT",       890, 148, Kind::Large },
        { "rorelse",   "MOTION",    890, 284, Kind::Large },
        { "vol",       "VOLUME",      890, 394, Kind::Small },
        // fält
        { "rain",      "RAIN",        80, 314, Kind::Small },
        { "wind",      "WIND",       190, 314, Kind::Small },
        { "crick",     "CRICKETS",      80, 396, Kind::Small },
        { "sea",       "SEA",        190, 396, Kind::Small },
        // rum
        { "rum",       "REVERB",        300, 314, Kind::Small },
        { "size",      "SIZE",    380, 314, Kind::Small },
        { "dark",      "DARKNESS",     460, 314, Kind::Small },
        { "warm",      "WARMTH",      540, 314, Kind::Small },
        { "eko",       "ECHO",        300, 396, Kind::Small },
        { "ekoTid",    "ECHO TIME",     380, 396, Kind::Stepped },
        { "fb",        "FEEDBACK", 460, 396, Kind::Small },
        // styrning
        { "seed",      "SEED",       650, 320, Kind::Small },
        // ljudluckor och filter
        { "fieldSmp",  "LEVEL",       70, 508, Kind::Small },
        { "pulseTune", "TUNE",       440, 508, Kind::Small },
        { "cutoff",    "CUTOFF",     765, 508, Kind::Small },
        { "reso",      "RESONANCE",  885, 508, Kind::Small },
        { "byte",      "TRANSITION",       740, 320, Kind::Stepped },
    }},

    {{
        { "fxOn",  "FX ON",  516, 380 },
        { "latch", "LATCH",  626, 380 },
        { "oktav", "STRICT", 716, 380 },
        { "pulseSrc", "SAMPLE", 350, 480 },
    }},

    {{
        { "byte", 740, 320 },
    }},

    {},
};
} // namespace mdl4::ui::layout

// ============================================================================
//  ACKORD-sidan (ligger över rattsektionerna när knappen ACKORD är intryckt).
//  Samma referenskoordinater som panelen.
// ============================================================================
namespace mdl4::ui::layout
{
struct ChordLayout
{
    Rect pageButton;          // knappen ACKORD i topplisten (fyrkant)
    Rect page;                // hela sidan
    Rect keySel, modeSel;     // väljare för tonart och läge
    Rect hint;                // instruktionstext
    float chordHeaderY;       // rubrik "ACKORD"
    float chordX, chordY, chordW, chordH, chordGap;      // 7 ackordrutor
    float progHeaderY;        // rubrik "PROGRESSIONER"
    float progX, progY, progW, progH, progGap;           // 4 progressionsrutor
    Rect saveButton;          // SPARA .MID
};

inline constexpr ChordLayout kChord {
    { 688.0f, 14.0f, 34.0f, 34.0f },
    { 20.0f, 66.0f, 960.0f, 384.0f },
    { 40.0f, 98.0f, 150.0f, 28.0f }, { 206.0f, 98.0f, 190.0f, 28.0f },
    { 420.0f, 98.0f, 540.0f, 28.0f },
    148.0f,
    40.0f, 162.0f, 124.0f, 112.0f, 8.0f,
    292.0f,
    40.0f, 306.0f, 222.0f, 80.0f, 10.0f,
    { 816.0f, 398.0f, 144.0f, 32.0f },
};
} // namespace mdl4::ui::layout

// ============================================================================
//  Ljudluckor (LOAD-knapp + display med filnamn). Samma referenskoordinater.
// ============================================================================
namespace mdl4::ui::layout
{
struct SampleLayout { Rect fieldSlot, pulseSlot; float loadW; };
inline constexpr SampleLayout kSamples {
    { 118.0f, 492.0f, 190.0f, 30.0f },
    { 486.0f, 492.0f, 162.0f, 30.0f },
    52.0f,
};
} // namespace mdl4::ui::layout
