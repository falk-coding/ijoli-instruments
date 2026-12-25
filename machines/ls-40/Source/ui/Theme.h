#pragma once
// Färger, material och typsnitt. Krackelerad, gulnad emalj med mörkt, graverat tryck och en skitig, svart, påskruvad Master-plåt.
// Ljus, rattar och displayer ritas av look/Hardware.h (gemensam för ijoli instruments-familjen).
#include <juce_gui_basics/juce_gui_basics.h>
#include "look/Hardware.h"

namespace ls40::ui::theme
{
inline const juce::Colour plate      { 0xffd2bf92 };
inline const juce::Colour plateDark  { 0xffb8a477 };
inline const juce::Colour silk       { 0xff2b2118 };   // tryck och rubriker
inline const juce::Colour silkLabel  { 0xff33291f };
inline const juce::Colour silkDim    { 0xff42351f };   // sekundärt tryck
inline const juce::Colour knobBody   { 0xff1f1c19 };
inline const juce::Colour knobMark   { 0xffe6dfcc };
inline const juce::Colour key        { 0xff3a302a };   // tryckknappar
inline const juce::Colour keyInk     { 0xffefe8d6 };
inline const juce::Colour ledOn      { 0xffd67c26 };
inline const juce::Colour dispGlass  { 0xff160f0a };
inline const juce::Colour dispOn     { 0xffe79a3e };
inline const juce::Colour wingBody   { 0xff3a2415 }, wingFin { 0xff6a4429 };
inline const ijoli::look::MacroColours macroKnob { juce::Colour (0xff2a1a10), juce::Colour (0xff4a2f1d), juce::Colour (0xfff3ead6), juce::Colour (0xffb5a588) };

//                                         plåt   tryck knapp knapptext  ljus  fall   vinjett kant  rattskugga
inline const ijoli::look::Material lacquer    { plate, silk, key, keyInk, 0.24f, 0.2f, 0.5f, 0.7f, 0.42f, juce::Colour (104, 58, 12) };
inline const ijoli::look::Material macroPlate { juce::Colour (0xff2b2824), juce::Colour (0xffe6dcc4), key, keyInk, 0.2f, 0.2f, 0.25f, 0.3f, 0.72f, juce::Colour (8, 5, 2) };
constexpr bool darkScrews = false;
constexpr float recessLight = 0.75f, tileDepth = 0.13f;   // CHORDS-sidans rutor: ljuset i underkanten och djupet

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
} // namespace ls40::ui::theme
