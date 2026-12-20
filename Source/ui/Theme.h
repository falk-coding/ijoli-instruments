#pragma once
// Färger och typsnitt. Estetik: 1970/80-talshårdvara – gulnad elfenbensplåt,
// mörkt silkscreen, svarta rattar, diskreta varma LED. Ingen neon, ingen glow.
#include <juce_gui_basics/juce_gui_basics.h>

namespace ls40::ui::theme
{
inline const juce::Colour plate      { 0xffd6c69e };   // gulnad elfenben (åldrad vit lack, bärnstenston)
inline const juce::Colour plateDark  { 0xffc3b088 };   // infällda fält, skuggor i plåten
inline const juce::Colour plateEdge  { 0xffe6d9b6 };   // fasning (ljus kant)
inline const juce::Colour screw      { 0xff9a9384 };
inline const juce::Colour silk       { 0xff241d16 };   // mörkt brunsvart tryck (rubriker)
inline const juce::Colour silkLabel  { 0xff33291f };   // parameteretiketter
inline const juce::Colour silkDim    { 0xff5f513f };   // sekundärt tryck, skalor, ramar
inline const juce::Colour knobBody   { 0xff1f1c19 };   // svart bakelit
inline const juce::Colour knobSkirt  { 0xff2b2723 };
inline const juce::Colour knobMark   { 0xffe6dfcc };
inline const juce::Colour ledOn      { 0xffd67c26 };   // varm bärnsten
inline const juce::Colour ledOff     { 0xff281d15 };   // släckt: nästan svart, tydlig kontrast mot tänd
inline const juce::Colour dispGlass  { 0xff160f0a };   // displayns mörka glas
inline const juce::Colour dispOn     { 0xffe0943c };   // tänd bärnsten (ingen glow)
inline const juce::Colour knobFin    { 0xff38332d };   // vingen på svarta rattar
inline const juce::Colour metalHi    { 0xff9a9182 };   // borstad metallkåpa (stora rattar)
inline const juce::Colour metalLo    { 0xff5d564b };

// Typografi som på riktiga 70/80-talspaneler (alla inbyggda, fria licenser):
//   etiketter  – smal grotesk à la Helvetica Condensed (TeX Gyre Heros Cn), versaler, lite spärrad
//   rubriker   – grotesk à la Helvetica Bold (TeX Gyre Heros), versaler, spärrad
//   varumärke  – bred geometrisk sans à la Eurostile/Microgramma Extended (Michroma), som Roland/Korg-modellnamn
//   display    – monospace (DejaVu Sans Mono), bara i bärnstensdisplayen
juce::Font labelFont (float height, bool bold = true);
juce::Font headFont (float height);
juce::Font brandFont (float height);
juce::Font monoFont (float height);
} // namespace ls40::ui::theme
