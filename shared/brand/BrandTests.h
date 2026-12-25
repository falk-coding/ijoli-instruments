#pragma once
#include "Brand.h"

namespace ijoli::brand
{
// Tomt resultat = allt stämmer.
inline juce::StringArray verify()
{
    juce::StringArray bad;
    const auto expect = [&bad] (bool ok, const char* what) { if (! ok) bad.add (what); };
    const auto p = juce::File::createTempFile ("mappar");
    p.createDirectory();
    const auto now = p.getChildFile ("ijoli instruments");
    p.getChildFile ("Something else/AD-6/Kits").createDirectory();
    expect (dataFolder (p) == now && ! now.exists(), "alltid mappen ijoli instruments, som inte skapas av frågan");
    p.deleteRecursively();
    return bad;
}
} // namespace ijoli::brand
