#pragma once
// Bildfiler från assets/ (inbyggda via BinaryData). Byt en PNG mot en ny med samma namn och bygg om.
// Saknas en fil eller är den trasig returneras en tom bild – komponenterna ritar då en vektorversion.
//
//   panel_bg.png           bakgrundsplatta 1000×470 (eller 2000×940 för skarpare skalning)
//   wear_overlay.png       valfri slitage-/smutsmask 1000×470 med alfa, ritas ovanpå plattan
//   knob_large_strip.png   112×112 per ruta, 128 rutor vertikalt (makrorattarna)
//   knob_small_strip.png   64×64 per ruta, 128 rutor vertikalt (små rattar och stegade vred)
//   switch_toggle_strip.png 48×48 per ruta, 2 rutor vertikalt (ruta 0 = av, ruta 1 = på)
//   logo_mark.png          falk-monogrammet, off-white på transparent, ritas 36 px högt (valfri)
//   pad_rubber_sheet.png   120×120 per ruta, 2 rutor vertikalt (0 = uppe, 1 = nedtryckt) – reserverad
//
// Antal rutor räknas ut från bilden (höjd / bredd), så andra antal fungerar också.
#include <juce_gui_basics/juce_gui_basics.h>

namespace modell4::ui::assets
{
juce::Image image (const char* fileName);   // t.ex. "panel.png"

// Filmstrip: delar upp en bild i kvadratiska rutor. frames() == 0 betyder ingen bild.
struct Filmstrip
{
    juce::Image img;
    bool vertical = true;
    int frames() const noexcept;
    void draw (juce::Graphics& g, juce::Rectangle<float> area, float pos01) const;
};
Filmstrip filmstrip (const char* fileName);
} // namespace modell4::ui::assets
