#include "Parameters.h"

namespace ls40::params
{
namespace
{
    using APF = juce::AudioParameterFloat;
    using API = juce::AudioParameterInt;
    using APC = juce::AudioParameterChoice;
    using APB = juce::AudioParameterBool;

    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); }

    std::unique_ptr<APF> knob (const juce::String& pid, const juce::String& name, float def)
    {
        return std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct));
    }

    const char* const kLayerParts[] = { "src", "lvl", "dist", "pitch", "str", "pan", "on" };
    const char* const kGlobal[] = { id::size, id::dark, id::mix, id::hold, id::breath, id::coexist, id::mystery, id::weather,
                                    id::drone, id::droneTone, id::key, id::seed, id::far, id::time, id::vol };
    const char* const kNotes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

juce::String layerId (int layer, const char* what) { return "l" + juce::String (layer + 1) + what; }

juce::StringArray sourceNames()
{
    juce::StringArray s;
    for (int i = 0; i < sounds::kCount; ++i) s.add (juce::String (sounds::name (i)));
    s.add ("USER");
    return s;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const Params d;
    const auto srcNames = sourceNames();
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const auto& ld = d.layer[i];
        const juce::String pre = "Layer " + juce::String (i + 1) + " ";
        l.add (std::make_unique<APC> (juce::ParameterID { layerId (i, "src"), 1 }, pre + "source", srcNames, ld.src));
        l.add (knob (layerId (i, "lvl"), pre + "level", ld.level));
        l.add (knob (layerId (i, "dist"), pre + "distance", ld.dist));
        l.add (std::make_unique<API> (juce::ParameterID { layerId (i, "pitch"), 1 }, pre + "pitch", -24, 12, juce::roundToInt (ld.pitch),
                                      juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v) + " st"; })));
        l.add (knob (layerId (i, "str"), pre + "stretch", ld.stretch));
        l.add (std::make_unique<APF> (juce::ParameterID { layerId (i, "pan"), 1 }, pre + "pan", juce::NormalisableRange<float> (-1.0f, 1.0f), ld.pan,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) {
                                          const int p = juce::roundToInt (v * 100.0f);
                                          return p == 0 ? juce::String ("C") : (p < 0 ? "L" + juce::String (-p) : "R" + juce::String (p)); })));
        l.add (std::make_unique<APB> (juce::ParameterID { layerId (i, "on"), 1 }, pre + "on", true));
    }
    l.add (std::make_unique<APF> (juce::ParameterID { id::size, 1 }, "Space size", juce::NormalisableRange<float> (3.0f, 24.0f, 0.0f, 0.6f), d.size,
                                  juce::AudioParameterFloatAttributes().withLabel ("s").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " s"; })));
    l.add (knob (id::dark, "Darkness", d.dark), knob (id::mix, "Space mix", d.mix));
    l.add (std::make_unique<APB> (juce::ParameterID { id::hold, 1 }, "Hold", false));
    l.add (knob (id::breath, "Breath", d.breath), knob (id::coexist, "Coexist", d.coexist), knob (id::mystery, "Mystery", d.mystery), knob (id::weather, "Weather", d.weather));
    l.add (knob (id::drone, "Drone", d.drone), knob (id::droneTone, "Drone tone", d.droneTone));
    l.add (std::make_unique<APC> (juce::ParameterID { id::key, 1 }, "Key", juce::StringArray (kNotes, 12), d.key));
    l.add (std::make_unique<API> (juce::ParameterID { id::seed, 1 }, "Seed", 1, 999, d.seed));
    l.add (knob (id::far, "Far", d.far), knob (id::time, "Time", d.time), knob (id::vol, "Volume", d.vol));
    return l;
}

void Cache::init (juce::AudioProcessorValueTreeState& s)
{
    n = 0;
    for (int i = 0; i < Engine::kLayers; ++i)
        for (auto* part : kLayerParts) v[n++] = s.getRawParameterValue (layerId (i, part));
    for (auto* pid : kGlobal) v[n++] = s.getRawParameterValue (pid);
    jassert (n == 43);
}

void Cache::read (Params& p) const
{
    int i = 0;
    auto f = [&] { return v[i++]->load (std::memory_order_relaxed); };
    auto k = [&] { return juce::roundToInt (f()); };
    for (auto& L : p.layer)
    {
        L.src = k(); L.level = f(); L.dist = f(); L.pitch = (float) k(); L.stretch = f(); L.pan = f(); L.on = f() > 0.5f;
    }
    p.size = f(); p.dark = f(); p.mix = f(); p.hold = f() > 0.5f;
    p.breath = f(); p.coexist = f(); p.mystery = f(); p.weather = f();
    p.drone = f(); p.droneTone = f(); p.key = k(); p.seed = k();
    p.far = f(); p.time = f(); p.vol = f();
}
} // namespace ls40::params
