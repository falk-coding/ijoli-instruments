#pragma once
// Färger och typsnitt. Estetik: 1970/80-talshårdvara – matt varm mörk plåt,
// off-white silkscreen, diskreta varma LED. Ingen neon, ingen glow.
#include <juce_gui_basics/juce_gui_basics.h>

namespace blatim::ui::theme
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
inline const juce::Colour keyWhite   { 0xffd6cdb6 };   // gulnad elfenben
inline const juce::Colour keyLip     { 0xffb3a98f };   // framkant på vit tangent
inline const juce::Colour keyBlack   { 0xff1c1917 };
inline const juce::Colour keyBlackTop{ 0xff2e2a26 };
inline const juce::Colour keyMat     { 0xffd2ab7a };   // tonmaterial: svag varm ton
inline const juce::Colour keyPlay    { 0xffc98a45 };   // låter nu: varmare
inline const juce::Colour felt       { 0xff4a2321 };   // filtlist ovanför tangenterna
inline const juce::Colour knobRed    { 0xff70221a };   // makrorattar: matt vintage-röd
inline const juce::Colour knobRedFin { 0xff9c3a2c };
inline const juce::Colour knobFin    { 0xff38332d };   // vingen på svarta rattar
inline const juce::Colour metalHi    { 0xff9a9182 };   // borstad metallkåpa (stora rattar)
inline const juce::Colour metalLo    { 0xff5d564b };

// Silkscreen-typsnitt: monospace (DejaVu Sans Mono, inbyggt).
juce::Font silkFont (float height, bool bold = true);
} // namespace blatim::ui::theme
