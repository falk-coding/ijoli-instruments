#pragma once
// Varumärket – GEMENSAMT för alla maskiner. Namnet skrivs alltid med gemener.
// Tillverkarkoden (Ijol) och BUNDLE_ID (se.ijoli.instruments.*) gäller från ver.1.1.0 och får aldrig ändras: DAW:ar hittar projekten på dem.
#include <juce_core/juce_core.h>

namespace ijoli::brand
{
inline const char* const name = "ijoli instruments";
inline const char* const site = "instruments.ijoli.se";

// Mappen för egna ljud (i Dokument).
inline juce::File dataFolder (const juce::File& parent) { return parent.getChildFile (name); }
} // namespace ijoli::brand
