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
    std::array<Toggle, 3> toggles;   // pulseSrc (SAMPLE) sitter som liten knapp i PULSE SAMPLE-luckan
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
        { "CONTROL",  500,  74, 290, 180, 1 },
        { "MACRO",    800,  74, 180, 492, 2 },
        { "FIELD",     20, 264, 230, 180, 1 },
        { "SPACE",    260, 264, 300, 180, 1 },
        { "PULSE",    570, 264, 220, 180, 1 },
        { "FIELD SAMPLE",  20, 456, 230, 110, 1 },
        { "FILTER",       260, 456, 300, 110, 2 },
        { "PULSE SAMPLE", 570, 456, 220, 110, 1 },
    }},

    {{
        // drone
        { "droneLvl",  "LEVEL",       80, 122, Kind::Small },
        { "droneTone", "TONE",       190, 122, Kind::Small },
        { "sub",       "SUB",         80, 204, Kind::Small },
        { "width",     "WIDTH",      190, 204, Kind::Small },
        // pad
        { "padLvl",    "LEVEL",      320, 122, Kind::Small },
        { "padTone",   "TONE",       430, 122, Kind::Small },
        { "glide",     "GLIDE",      320, 204, Kind::Small },
        { "change",    "EVOLVE",     430, 204, Kind::Small },
        // control
        { "seed",      "SEED",       553, 150, Kind::Small },
        { "byte",      "TRANSITION", 663, 150, Kind::Stepped },
        // macro
        { "ljus",      "BRIGHT",     890, 150, Kind::Large },
        { "rorelse",   "MOTION",     890, 306, Kind::Large },
        { "vol",       "VOLUME",     890, 462, Kind::Small },
        // field
        { "rain",      "RAIN",        80, 314, Kind::Small },
        { "wind",      "WIND",       190, 314, Kind::Small },
        { "crick",     "CRICKETS",    80, 396, Kind::Small },
        { "sea",       "SEA",        190, 396, Kind::Small },
        // space
        { "rum",       "REVERB",     297, 314, Kind::Small },
        { "size",      "SIZE",       369, 314, Kind::Small },
        { "dark",      "DARKNESS",   441, 314, Kind::Small },
        { "warm",      "WARMTH",     513, 314, Kind::Small },
        { "eko",       "ECHO",       297, 396, Kind::Small },
        { "ekoTid",    "ECHO TIME",  369, 396, Kind::Stepped },
        { "fb",        "FEEDBACK",   441, 396, Kind::Small },
        // pulse
        { "pulseLvl",  "LEVEL",      609, 314, Kind::Small },
        { "steps",     "STEPS",      681, 314, Kind::Small },
        { "hits",      "HITS",       753, 314, Kind::Small },
        { "dens",      "DENSITY",    609, 396, Kind::Small },
        { "klang",     "TIMBRE",     681, 396, Kind::Small },
        { "rot",       "ROTATE",     753, 396, Kind::Small },
        // field sample, filter, pulse sample
        { "fieldSmp",  "LEVEL",       62, 508, Kind::Small },
        { "cutoff",    "CUTOFF",     350, 508, Kind::Small },
        { "reso",      "RESONANCE",  470, 508, Kind::Small },
        { "pulseTune", "TUNE",       612, 508, Kind::Small },
    }},

    {{
        { "latch",    "LATCH",  726,  92 },
        { "oktav",    "STRICT", 726, 176 },
        { "fxOn",     "FX ON",  489, 372 },
    }},

    {{
        { "byte", 663, 150 },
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
    float progX, progY, progW, progH, progGap;           // progressionsrutor, 2 rader med 5 (sista = egen följd)
    Rect saveButton;          // SPARA .MID
    float songHeaderY;        // rubrik "SONG"
    Rect formSel, lenSel, barsSel;   // låtform, längd, takter per ackord
    Rect map;                 // karta över låten
    Rect songTile;            // dragruta för hela låten
};

inline constexpr ChordLayout kChord {
    { 688.0f, 14.0f, 34.0f, 34.0f },
    { 20.0f, 66.0f, 960.0f, 503.0f },
    { 40.0f, 98.0f, 150.0f, 28.0f }, { 206.0f, 98.0f, 190.0f, 28.0f },
    { 420.0f, 98.0f, 540.0f, 28.0f },
    146.0f,
    40.0f, 158.0f, 124.0f, 112.0f, 8.0f,
    288.0f,
    40.0f, 300.0f, 176.0f, 50.0f, 10.0f,
    { 816.0f, 512.0f, 144.0f, 32.0f },
    428.0f,
    { 40.0f, 456.0f, 176.0f, 26.0f }, { 232.0f, 456.0f, 176.0f, 26.0f }, { 424.0f, 456.0f, 120.0f, 26.0f },
    { 40.0f, 500.0f, 504.0f, 44.0f },
    { 560.0f, 442.0f, 240.0f, 102.0f },
};
} // namespace mdl4::ui::layout

// ============================================================================
//  Presetraden i topplisten (pilar + display med ljudets namn).
// ============================================================================
namespace mdl4::ui::layout
{
inline constexpr Rect kPresetBar { 736.0f, 17.0f, 176.0f, 36.0f };
// Loggan = hjälpknappen (monogrammet + texten HELP under). Hjälpsidan ligger på samma yta som CHORDS-sidan.
inline constexpr Rect kHelpButton { 922.0f, 13.0f, 50.0f, 52.0f };
} // namespace mdl4::ui::layout

// ============================================================================
//  Ljudluckor (LOAD-knapp + display med filnamn). Samma referenskoordinater.
// ============================================================================
namespace mdl4::ui::layout
{
struct SampleLayout { Rect fieldSlot, pulseSlot; float loadW, lcdH; };
inline constexpr SampleLayout kSamples {
    { 106.0f, 478.0f, 134.0f, 66.0f },     // FIELD: display överst, LOAD + "OR DROP FILE" under
    { 656.0f, 478.0f, 124.0f, 66.0f },     // PULSE: display överst, LOAD + SAMPLE-knapp (pulseSrc) under
    58.0f, 28.0f,                          // LOAD-bredd, displayhöjd
};

// Kopplingar mellan en sektion och dess ljudlucka: två korta tryckta linjer (x, y, bredd, höjd).
inline constexpr std::array<Rect, 2> kLinks {{
    {  24.0f, 444.0f, 222.0f, 12.0f },     // FIELD → FIELD SAMPLE
    { 574.0f, 444.0f, 212.0f, 12.0f },     // PULSE → PULSE SAMPLE (samma bredd)
}};

// Lägestexter runt stegade vred: avstånd från vredets kant. Sidotexterna linjeras utåt (höger-/vänsterställda).
inline constexpr float kTickGap = 8.0f;

// Displayens fasta kolumner (x från displayens vänsterkant): SEED, övergång, oktavläge, latch. Ackordet högerställs.
inline constexpr std::array<float, 4> kDisplayCols {{ 12.0f, 96.0f, 156.0f, 206.0f }};
} // namespace mdl4::ui::layout
