#pragma once
// Varumärket – GEMENSAMT för alla maskiner. Namnet skrivs alltid med gemener.
// Till och med ver.1.0.0 hette vi Falk Instruments. Tillverkarkoden (Falk), BUNDLE_ID och licensprefixen (FALK-) ligger kvar för alltid:
// DAW:ar hittar gamla projekt på dem.
#include <juce_core/juce_core.h>

namespace falk::brand
{
inline const char* const name = "ijoli instruments";
inline const char* const site = "instruments.ijoli.se";
inline const char* const oldName = "Falk Instruments";

// Mappen för egna ljud (i Dokument) och licensen (i programdata). Den som redan har den gamla mappen fortsätter med den, så att inget
// försvinner och maskiner av olika version delar samma licens. Ingenting flyttas. Finns båda gäller den nya.
inline juce::File dataFolder (const juce::File& parent)
{
    const auto now = parent.getChildFile (name), before = parent.getChildFile (oldName);
    return ! now.isDirectory() && before.isDirectory() ? before : now;
}
} // namespace falk::brand
