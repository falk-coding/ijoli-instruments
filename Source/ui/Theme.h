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
inline const juce::Colour silk       { 0xffe6dfcc };   // off-white tryck
inline const juce::Colour silkDim    { 0xffa79e8a };   // sekundärt tryck
inline const juce::Colour knobBody   { 0xff1f1c19 };   // svart bakelit
inline const juce::Colour knobSkirt  { 0xff2b2723 };
inline const juce::Colour knobMark   { 0xffe6dfcc };
inline const juce::Colour ledOn      { 0xffd9822b };   // varm bärnsten
inline const juce::Colour ledOff     { 0xff4a3524 };
inline const juce::Colour keyWhite   { 0xffd8d0bc };
inline const juce::Colour keyBlack   { 0xff1f1c19 };
inline const juce::Colour keyMat     { 0xffc9a77a };   // tonmaterial: varm ton på tangenten

// Silkscreen-typsnitt: monospace (DejaVu Sans Mono, inbyggt).
juce::Font silkFont (float height, bool bold = true);
} // namespace blatim::ui::theme
