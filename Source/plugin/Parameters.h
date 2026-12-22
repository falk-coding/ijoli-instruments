#pragma once
// Parameterkoppling: det enda stället där JUCE-parametrar möter motorns Params.
// UI:t använder bara parameter-id:n härifrån, aldrig motorn direkt.
#include <juce_audio_processors/juce_audio_processors.h>
#include "../engine/Engine.h"

namespace mdl4::params
{
// Id:n får inte bytas efter release (sparade projekt och automation pekar på dem).
namespace id
{
    inline constexpr const char* droneLvl = "droneLvl", *droneTone = "droneTone", *sub = "sub", *width = "width";
    inline constexpr const char* padLvl = "padLvl", *padTone = "padTone", *glide = "glide", *change = "change";
    inline constexpr const char* pulseLvl = "pulseLvl", *steps = "steps", *hits = "hits", *rot = "rot", *dens = "dens", *klang = "klang";
    inline constexpr const char* rain = "rain", *wind = "wind", *crick = "crick", *sea = "sea";
    inline constexpr const char* fxOn = "fxOn", *rum = "rum", *size = "size", *dark = "dark", *eko = "eko", *ekoTid = "ekoTid", *fb = "fb";
    inline constexpr const char* warm = "warm", *ljus = "ljus", *rorelse = "rorelse", *vol = "vol";
    inline constexpr const char* seed = "seed", *byte = "byte", *latch = "latch", *oktav = "oktav";
    // tillagda i v0.3 (ljudluckor och filter)
    inline constexpr const char* fieldSmp = "fieldSmp", *pulseSrc = "pulseSrc", *pulseTune = "pulseTune", *cutoff = "cutoff", *reso = "reso";
    // tillagd i v0.4: låtform, av som standard
    inline constexpr const char* arrForm = "arrForm";
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

// Snabba pekare till råvärdena, hämtas en gång.
struct Cache
{
    void init (juce::AudioProcessorValueTreeState& s);
    void read (Params& p) const;
private:
    std::atomic<float>* v[40] {};
    int n = 0;
};
} // namespace mdl4::params
