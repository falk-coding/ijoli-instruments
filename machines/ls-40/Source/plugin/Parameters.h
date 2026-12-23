#pragma once
// Parameterkoppling: det enda stället där JUCE-parametrar möter motorns Params.
// UI:t använder bara parameter-id:n härifrån, aldrig motorn direkt.
#include <juce_audio_processors/juce_audio_processors.h>
#include "../engine/Engine.h"

namespace ls40::params
{
// Id:n får inte bytas efter release (sparade projekt och automation pekar på dem).
// Lager: "l1src", "l1lvl", "l1dist", "l1pitch", "l1str", "l1pan", "l1tone", "l1fine", "l1on" (l1..l4).
namespace id
{
    inline constexpr const char* size = "size", *dark = "dark", *mix = "mix", *hold = "hold";
    inline constexpr const char* breath = "breath", *coexist = "coexist", *mystery = "mystery", *weather = "weather";
    inline constexpr const char* drone = "drone", *droneTone = "droneTone", *attack = "attack", *release = "release", *seed = "seed";
    inline constexpr const char* far = "far", *time = "time", *vol = "vol";
    // tillagd i v0.2: låtform, av som standard
    inline constexpr const char* arrForm = "arrForm";
    // tillagda i v0.3: filter i MASTER, helt öppet som standard
    inline constexpr const char* cutoff = "cutoff", *reso = "reso";
}
juce::String layerId (int layer, const char* what);   // layerId (0, "dist") -> "l1dist"

// Namn på källorna (inbyggda + USER), samma ordning som valparametern.
juce::StringArray sourceNames();

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

struct Cache
{
    void init (juce::AudioProcessorValueTreeState& s);
    void read (Params& p) const;
private:
    std::atomic<float>* v[64] {};
    int n = 0;
};
} // namespace ls40::params
