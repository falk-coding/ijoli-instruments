#pragma once
// Varumärket – GEMENSAMT för alla maskiner. Namnet skrivs alltid med gemener.
// Till och med ver.1.0.0 hette vi Falk Instruments. Tillverkarkoden (Falk) och BUNDLE_ID ligger kvar för alltid:
// DAW:ar hittar gamla projekt på dem.
#include <juce_core/juce_core.h>

namespace falk::brand
{
inline const char* const name = "ijoli instruments";
inline const char* const site = "instruments.ijoli.se";

// Mappen för egna ljud (i Dokument). Den från tiden som Falk Instruments används inte längre (Hans, 2026-12-25): inget var släppt då.
inline juce::File dataFolder (const juce::File& parent) { return parent.getChildFile (name); }
} // namespace falk::brand
