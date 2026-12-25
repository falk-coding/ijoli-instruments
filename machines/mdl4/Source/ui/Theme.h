#pragma once
// Färger, material och typsnitt. Svartbrun skrynkellack med off-white, graverat tryck och en brungrå, påskruvad Macro-plåt.
// Ljus, rattar och displayer ritas av look/Hardware.h (gemensam för ijoli instruments-familjen).
#include <juce_gui_basics/juce_gui_basics.h>
#include "look/Hardware.h"

namespace mdl4::ui::theme
{
inline const juce::Colour plate      { 0xff3f3831 };
inline const juce::Colour plateDark  { 0xff2c2722 };
inline const juce::Colour silk       { 0xffe6dcc4 };   // tryck och rubriker
inline const juce::Colour silkLabel  { 0xffd9cfb6 };
inline const juce::Colour silkDim    { 0xffb5ab93 };   // sekundärt tryck
inline const juce::Colour knobBody   { 0xff1f1c19 };
inline const juce::Colour knobMark   { 0xffe6dfcc };
inline const juce::Colour key        { 0xff3a342d };   // tryckknappar
inline const juce::Colour keyInk     { 0xffefe8d6 };
inline const juce::Colour ledOn      { 0xffd67c26 };
inline const juce::Colour dispGlass  { 0xff160f0a };
inline const juce::Colour dispOn     { 0xffe79a3e };
inline const juce::Colour wingBody   { 0xff1f1c19 }, wingFin { 0xff38332d };
inline const ijoli::look::MacroColours macroKnob {};

//                                         plåt   tryck knapp knapptext  ljus  fall   vinjett kant  rattskugga
inline const ijoli::look::Material lacquer    { plate, silk, key, keyInk, 0.09f, 0.26f, 0.34f, 0.2f, 0.72f };
inline const ijoli::look::Material macroPlate { juce::Colour (0xff5b5145), silk, key, keyInk, 0.16f, 0.24f, 0.18f, 0.34f, 0.72f };
constexpr bool darkScrews = true;
constexpr float recessLight = 0.12f, tileDepth = 0.2f;   // CHORDS-sidans rutor: ljuset i underkanten och djupet

// Typografi som på riktiga 70/80-talspaneler (alla inbyggda, fria licenser):
//   etiketter  – smal grotesk à la Helvetica Condensed (TeX Gyre Heros Cn), versaler, lite spärrad
//   rubriker   – grotesk à la Helvetica Bold (TeX Gyre Heros), versaler, spärrad
//   varumärke  – bred geometrisk sans à la Eurostile/Microgramma Extended (Michroma), som Roland/Korg-modellnamn
//   display    – monospace (DejaVu Sans Mono), bara i bärnstensdisplayen
juce::Font labelFont (float height, bool bold = true);
juce::Font headFont (float height);
juce::Font brandFont (float height);
juce::Font monoFont (float height);
// Samma typsnitt med storleken som bokstavens em-mått (som i skisserna), inte radhöjden.
inline juce::Font em (const juce::Font& f, float px) { return f.withPointHeight (px); }
} // namespace mdl4::ui::theme
