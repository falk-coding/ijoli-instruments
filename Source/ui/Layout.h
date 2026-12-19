#pragma once
// ============================================================================
//  modell4 – ALL LAYOUT PÅ ETT STÄLLE: struct PanelLayout / kLayout nedan.
//  Koordinater i referensstorleken 1000 × 470 (= panel_bg.png). Fönstret skalas proportionellt.
//  Rattarnas storlek = filmstrip-rutornas storlek (small 64, large 112), toggle 48, pad 120.
//  Ändra här för att flytta saker. Inget här rör DSP eller parameterkopplingar.
//  tools/preview.py läser också den här filen – behåll radformatet för knobs/toggles/sections.
// ============================================================================
#include <array>

namespace modell4::ui::layout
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
    std::array<Section, 7> sections;
    std::array<Knob, 30> knobs;
    std::array<Toggle, 3> toggles;
    std::array<Tick, 1> ticks;
    std::array<Pad, 0> pads;
};

inline constexpr PanelLayout kLayout {
    1000.0f, 470.0f,                 // referensstorlek
    64.0f, 112.0f, 64.0f, 48.0f, 120.0f, 10.0f,
    28.0f, 16.0f,                    // produktnamn
    928.0f, 16.0f,                   // monogram (övre vänstra hörn, 36 högt)
    262.0f, 40.0f,                   // MIDI-LED
    { 340.0f, 20.0f, 320.0f, 30.0f },  // display

    {{
        { "DRONE",     20,  74, 230, 180, 2 },
        { "PAD",      260,  74, 230, 180, 1 },
        { "PULS",     500,  74, 290, 180, 1 },
        { "MAKRO",    800,  74, 180, 370, 2 },
        { "FÄLT",      20, 264, 230, 180, 1 },
        { "RUM",      260, 264, 330, 180, 1 },
        { "STYRNING", 600, 264, 190, 180, 1 },
    }},

    {{
        // drone
        { "droneLvl",  "NIVÅ",        80, 122, Kind::Small },
        { "droneTone", "TON",        190, 122, Kind::Small },
        { "sub",       "SUB",         80, 204, Kind::Small },
        { "width",     "BREDD",      190, 204, Kind::Small },
        // pad
        { "padLvl",    "NIVÅ",       320, 122, Kind::Small },
        { "padTone",   "TON",        430, 122, Kind::Small },
        { "glide",     "GLID",       320, 204, Kind::Small },
        { "change",    "FÖRÄNDRING", 430, 204, Kind::Small },
        // puls
        { "pulseLvl",  "NIVÅ",       545, 122, Kind::Small },
        { "steps",     "STEG",       645, 122, Kind::Small },
        { "hits",      "SLAG",       745, 122, Kind::Small },
        { "dens",      "TÄTHET",     545, 204, Kind::Small },
        { "klang",     "KLANG",      645, 204, Kind::Small },
        { "rot",       "ROTATION",   745, 204, Kind::Small },
        // makro
        { "ljus",      "LJUS",       890, 148, Kind::Large },
        { "rorelse",   "RÖRELSE",    890, 284, Kind::Large },
        { "vol",       "VOLYM",      890, 394, Kind::Small },
        // fält
        { "rain",      "REGN",        80, 314, Kind::Small },
        { "wind",      "VIND",       190, 314, Kind::Small },
        { "crick",     "SYRSOR",      80, 396, Kind::Small },
        { "sea",       "HAV",        190, 396, Kind::Small },
        // rum
        { "rum",       "RUM",        300, 314, Kind::Small },
        { "size",      "STORLEK",    380, 314, Kind::Small },
        { "dark",      "MÖRKER",     460, 314, Kind::Small },
        { "warm",      "VÄRME",      540, 314, Kind::Small },
        { "eko",       "EKO",        300, 396, Kind::Small },
        { "ekoTid",    "EKOTID",     380, 396, Kind::Stepped },
        { "fb",        "ÅTERKOPPL.", 460, 396, Kind::Small },
        // styrning
        { "seed",      "SEED",       650, 320, Kind::Small },
        { "byte",      "BYTE",       740, 320, Kind::Stepped },
    }},

    {{
        { "fxOn",  "RUM PÅ", 516, 380 },
        { "latch", "LATCH",  626, 380 },
        { "oktav", "STRIKT", 716, 380 },
    }},

    {{
        { "byte", 740, 320 },
    }},

    {},
};
} // namespace modell4::ui::layout

// ============================================================================
//  ACKORD-sidan (ligger över rattsektionerna när knappen ACKORD är intryckt).
//  Samma referenskoordinater som panelen.
// ============================================================================
namespace modell4::ui::layout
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
} // namespace modell4::ui::layout
