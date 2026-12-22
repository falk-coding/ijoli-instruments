#pragma once
// ============================================================================
//  LS-40 – ALL LAYOUT PÅ ETT STÄLLE: struct PanelLayout / kLayout nedan.
//  Koordinater i referensstorleken 1000 × 580 (= panel_bg.png). Fönstret skalas proportionellt.
//  Rattarnas storlek = filmstrip-rutornas storlek (small 64, large 112), toggle 48.
//  Ändra här för att flytta saker. Inget här rör DSP eller parameterkopplingar.
//  tools/preview.py läser också den här filen – behåll radformatet för knobs/toggles/sections.
// ============================================================================
#include <array>

namespace ls40::ui::layout
{
enum class Kind { Small, Large, Stepped, Mini };   // Stepped = vred för val-parametrar, Mini = lagrens rattar (båda använder small-strippen)

struct Knob    { const char* param; const char* label; float cx, cy; Kind kind; };   // mittpunkt
struct Toggle  { const char* param; const char* label; float x, y; };                // övre vänstra hörn
struct Section { const char* label; float x, y, w, h, frame; };   // frame: 1 = sliten tryckt ram, 2 = tydligare ram + infälld platta
struct Rect    { float x, y, w, h; };

struct PanelLayout
{
    float refW, refH;
    float knobSmall, knobLarge, knobStepped, toggleSize, labelGap, knobMini;
    float logoX, logoY;              // produktnamn + undertitel (vänster)
    float markX, markY;              // falk-monogrammet (höger)
    float midiLedX, midiLedY;
    Rect display;                     // försänkt bärnstensdisplay i topplisten
    std::array<Section, 7> sections;
    std::array<Knob, 39> knobs;
    std::array<Toggle, 1> toggles;
};

inline constexpr PanelLayout kLayout {
    1000.0f, 580.0f,                 // referensstorlek
    64.0f, 112.0f, 64.0f, 48.0f, 10.0f, 52.0f,
    28.0f, 16.0f,                    // produktnamn
    928.0f, 16.0f,                   // monogram (övre vänstra hörn, 36 högt)
    262.0f, 40.0f,                   // MIDI-LED
    { 340.0f, 20.0f, 320.0f, 30.0f },  // display

    {{
        { "LAYER 1",     20,  74, 185, 262, 1 },
        { "LAYER 2",    215,  74, 185, 262, 1 },
        { "LAYER 3",    410,  74, 185, 262, 1 },
        { "LAYER 4",    605,  74, 185, 262, 1 },
        { "MACRO",      800,  74, 180, 492, 2 },
        { "SPACE",       20, 346, 380, 220, 2 },
        { "ATMOSPHERE", 410, 346, 380, 220, 1 },
    }},

    {{
        // lager 1
        { "l1lvl", "LEVEL", 53, 196, Kind::Mini },
        { "l1dist", "DISTANCE", 112, 196, Kind::Mini },
        { "l1tone", "TONE", 171, 196, Kind::Mini },
        { "l1pitch", "PITCH", 53, 272, Kind::Mini },
        { "l1fine", "FINE", 112, 272, Kind::Mini },
        { "l1str", "STRETCH", 171, 272, Kind::Mini },
        // lager 2
        { "l2lvl", "LEVEL", 248, 196, Kind::Mini },
        { "l2dist", "DISTANCE", 307, 196, Kind::Mini },
        { "l2tone", "TONE", 366, 196, Kind::Mini },
        { "l2pitch", "PITCH", 248, 272, Kind::Mini },
        { "l2fine", "FINE", 307, 272, Kind::Mini },
        { "l2str", "STRETCH", 366, 272, Kind::Mini },
        // lager 3
        { "l3lvl", "LEVEL", 443, 196, Kind::Mini },
        { "l3dist", "DISTANCE", 502, 196, Kind::Mini },
        { "l3tone", "TONE", 561, 196, Kind::Mini },
        { "l3pitch", "PITCH", 443, 272, Kind::Mini },
        { "l3fine", "FINE", 502, 272, Kind::Mini },
        { "l3str", "STRETCH", 561, 272, Kind::Mini },
        // lager 4
        { "l4lvl", "LEVEL", 638, 196, Kind::Mini },
        { "l4dist", "DISTANCE", 697, 196, Kind::Mini },
        { "l4tone", "TONE", 756, 196, Kind::Mini },
        { "l4pitch", "PITCH", 638, 272, Kind::Mini },
        { "l4fine", "FINE", 697, 272, Kind::Mini },
        { "l4str", "STRETCH", 756, 272, Kind::Mini },
        // makro
        { "far",     "FAR",      890, 168, Kind::Large },
        { "time",    "TIME",     890, 330, Kind::Large },
        { "seed",    "SEED",     848, 484, Kind::Small },
        { "vol",     "VOLUME",   932, 484, Kind::Small },
        // rum
        { "size",    "SIZE",      262, 404, Kind::Small },
        { "dark",    "DARKNESS",  350, 404, Kind::Small },
        { "mix",     "SPACE MIX", 262, 494, Kind::Small },
        // atmosfär
        { "breath",  "BREATH",    457, 400, Kind::Small },
        { "coexist", "COEXIST",   553, 400, Kind::Small },
        { "mystery", "MYSTERY",   649, 400, Kind::Small },
        { "weather", "WEATHER",   745, 400, Kind::Small },
        { "drone",   "DRONE",     457, 492, Kind::Small },
        { "droneTone", "DRONE TONE", 553, 492, Kind::Small },
        { "attack",  "ATTACK",    649, 492, Kind::Small },
        { "release", "RELEASE",   745, 492, Kind::Small },
    }},

    {{
        { "hold", "HOLD", 326, 466 },
    }},
};

// Lagerluckor: display med pilar (källa) överst, LOAD + ON under. En per lager (x, y, bredd, höjd).
struct SlotLayout { std::array<Rect, 4> slots; float lcdH, loadW, arrowW; };
inline constexpr SlotLayout kSlots {
    {{ { 32.0f, 94.0f, 161.0f, 62.0f }, { 227.0f, 94.0f, 161.0f, 62.0f }, { 422.0f, 94.0f, 161.0f, 62.0f }, { 617.0f, 94.0f, 161.0f, 62.0f } }},
    28.0f, 52.0f, 18.0f,
};

// Lagrens signal-LED (mittpunkt), uppe till höger i varje lagerram.
inline constexpr std::array<Rect, 4> kSignalLeds {{
    { 188.0f, 84.0f, 7.0f, 7.0f }, { 383.0f, 84.0f, 7.0f, 7.0f }, { 578.0f, 84.0f, 7.0f, 7.0f }, { 773.0f, 84.0f, 7.0f, 7.0f },
}};

// Fältkartan i SPACE: lyssnaren i mitten, lagren på sitt avstånd (x, y, bredd, höjd – kvadrat).
inline constexpr Rect kMap { 36.0f, 368.0f, 176.0f, 176.0f };

// Displayens fasta kolumner (x från displayens vänsterkant): SEED, lägsta ton, HOLD/FREE, (ledig). Höger: antal toner.
inline constexpr std::array<float, 4> kDisplayCols {{ 12.0f, 92.0f, 168.0f, 210.0f }};
} // namespace ls40::ui::layout

// ============================================================================
//  ACKORD-sidan (ligger över rattsektionerna när knappen ACKORD är intryckt).
//  Samma referenskoordinater som panelen.
// ============================================================================
namespace ls40::ui::layout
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
} // namespace ls40::ui::layout

// ============================================================================
//  Presetraden i topplisten (pilar + display med ljudets namn).
// ============================================================================
namespace ls40::ui::layout
{
inline constexpr Rect kPresetBar { 736.0f, 17.0f, 176.0f, 36.0f };
// Loggan = hjälpknappen (monogrammet + texten HELP under). Hjälpsidan ligger på samma yta som CHORDS-sidan.
inline constexpr Rect kHelpButton { 922.0f, 13.0f, 50.0f, 52.0f };
} // namespace ls40::ui::layout
