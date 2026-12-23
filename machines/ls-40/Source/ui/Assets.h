#pragma once
// Bilder från assets/ (inbyggda via BinaryData). I dag bara logo_mark.png (falk-monogrammet); allt annat ritas i kod.
#include <juce_gui_basics/juce_gui_basics.h>

namespace ls40::ui::assets
{
juce::Image image (const char* fileName);
} // namespace ls40::ui::assets
