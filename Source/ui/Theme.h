#pragma once
// Färger och typsnitt. Estetik: 1970/80-talshårdvara – matt varm mörk plåt,
// off-white silkscreen, diskreta varma LED. Ingen neon, ingen glow.
#include <juce_gui_basics/juce_gui_basics.h>

namespace modell4::ui::theme
{
inline const juce::Colour plate      { 0xff3b342d };   // varm mörkgrå/brun plåt, matt och lite sliten
inline const juce::Colour plateDark  { 0xff2c2722 };   // infällda fält
inline const juce::Colour plateEdge  { 0xff4a4239 };   // fasning
inline const juce::Colour screw      { 0xff6b6357 };
inline const juce::Colour silk       { 0xffddd3bb };   // off-white tryck (rubriker)
inline const juce::Colour silkLabel  { 0xffc4b89c };   // parameteretiketter, något dovare
inline const juce::Colour silkDim    { 0xffa1977f };   // sekundärt tryck, skalor
inline const juce::Colour knobBody   { 0xff1f1c19 };   // svart bakelit
inline const juce::Colour knobSkirt  { 0xff2b2723 };
inline const juce::Colour knobMark   { 0xffe6dfcc };
inline const juce::Colour ledOn      { 0xffd9822b };   // varm bärnsten
inline const juce::Colour ledOff     { 0xff4a3524 };
inline const juce::Colour dispGlass  { 0xff160f0a };   // displayns mörka glas
inline const juce::Colour dispOn     { 0xffe0943c };   // tänd bärnsten (ingen glow)
inline const juce::Colour dispOff    { 0xff20160e };   // släckta segment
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
} // namespace modell4::ui::theme
