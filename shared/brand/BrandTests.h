#pragma once
#include "Brand.h"

namespace falk::brand
{
// Tomt resultat = allt stämmer.
inline juce::StringArray verify()
{
    juce::StringArray bad;
    const auto expect = [&bad] (bool ok, const char* what) { if (! ok) bad.add (what); };
    const auto p = juce::File::createTempFile ("mappar");
    p.createDirectory();
    const auto now = p.getChildFile ("ijoli instruments"), before = p.getChildFile ("Falk Instruments"), sound = before.getChildFile ("AD-6/Kits/My kit.ad6kit");
    expect (dataFolder (p) == now && ! now.exists(), "ny dator: nya mappen, som inte skapas av frågan");
    sound.create(); sound.replaceWithText ("kit");
    expect (dataFolder (p) == now, "den gamla mappen ska aldrig användas");
    expect (sound.loadFileAsString() == "kit", "gamla mappen ska vara orörd");
    p.deleteRecursively();
    return bad;
}
} // namespace falk::brand
