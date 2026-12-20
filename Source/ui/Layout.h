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
enum class Kind { Small, Large, Stepped };   // Stepped = vred för val-parametrar (använder small-strippen)

struct Knob    { const char* param; const char* label; float cx, cy; Kind kind; };   // mittpunkt
struct Toggle  { const char* param; const char* label; float x, y; };                // övre vänstra hörn
struct Section { const char* label; float x, y, w, h, frame; };   // frame: 1 = sliten tryckt ram, 2 = tydligare ram + infälld platta
struct Rect    { float x, y, w, h; };

struct PanelLayout
{
    float refW, refH;
    float knobSmall, knobLarge, knobStepped, toggleSize, labelGap;
    float logoX, logoY;              // produktnamn + undertitel (vänster)
    float markX, markY;              // falk-monogrammet (höger)
    float midiLedX, midiLedY;
    Rect display;                     // försänkt bärnstensdisplay i topplisten
    std::array<Section, 7> sections;
    std::array<Knob, 30> knobs;
    std::array<Toggle, 1> toggles;
};

inline constexpr PanelLayout kLayout {
    1000.0f, 580.0f,                 // referensstorlek
    64.0f, 112.0f, 64.0f, 48.0f, 10.0f,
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
        { "l1lvl",   "LEVEL",     70, 194, Kind::Small },
        { "l1dist",  "DISTANCE", 155, 194, Kind::Small },
        { "l1pitch", "PITCH",     70, 280, Kind::Small },
        { "l1str",   "STRETCH",  155, 280, Kind::Small },
        // lager 2
        { "l2lvl",   "LEVEL",    265, 194, Kind::Small },
        { "l2dist",  "DISTANCE", 350, 194, Kind::Small },
        { "l2pitch", "PITCH",    265, 280, Kind::Small },
        { "l2str",   "STRETCH",  350, 280, Kind::Small },
        // lager 3
        { "l3lvl",   "LEVEL",    460, 194, Kind::Small },
        { "l3dist",  "DISTANCE", 545, 194, Kind::Small },
        { "l3pitch", "PITCH",    460, 280, Kind::Small },
        { "l3str",   "STRETCH",  545, 280, Kind::Small },
        // lager 4
        { "l4lvl",   "LEVEL",    655, 194, Kind::Small },
        { "l4dist",  "DISTANCE", 740, 194, Kind::Small },
        { "l4pitch", "PITCH",    655, 280, Kind::Small },
        { "l4str",   "STRETCH",  740, 280, Kind::Small },
        // makro
        { "far",     "FAR",      890, 168, Kind::Large },
        { "time",    "TIME",     890, 330, Kind::Large },
        { "vol",     "VOLUME",   890, 484, Kind::Small },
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
        { "key",     "KEY",       649, 492, Kind::Stepped },
        { "seed",    "SEED",      745, 492, Kind::Small },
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

// Displayens fasta kolumner (x från displayens vänsterkant): SEED, tonart, HOLD/FREE, PLAY/IDLE. Höger: antal lager.
inline constexpr std::array<float, 4> kDisplayCols {{ 12.0f, 92.0f, 146.0f, 196.0f }};
} // namespace ls40::ui::layout
