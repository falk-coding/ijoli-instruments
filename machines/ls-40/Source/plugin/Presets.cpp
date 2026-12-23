#include "Presets.h"
#include "PresetBank.h"
#include "Parameters.h"
#include <algorithm>
#include <utility>
#include <vector>

namespace ls40::presets
{
namespace
{
    struct Lay { int src; float level, dist, pitch, stretch, pan, tone = 0.5f; };
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; Lay l[4]; };
    // Samma landskap som webbversionen. Källor: 0 ICE FIELD, 1 NIGHT RADIO, 2 CHOIR, 3 HARBOUR, 4 SUBSTRATE.
    const std::vector<Preset>& all()
    {
        static const std::vector<Preset> p {
            { "Arctic - Polar Night",  { { "size", 18 }, { "dark", .65f }, { "mix", .7f }, { "breath", .55f }, { "coexist", .5f }, { "mystery", .35f }, { "weather", .3f }, { "drone", .4f }, { "droneTone", .25f } },
              { { 0, .75f, .4f, 0, .2f, -.5f }, { 2, .7f, .75f, -12, .8f, .25f }, { 1, .45f, .92f, 0, .3f, .75f }, { 4, .6f, .55f, 0, .6f, -.1f } } },
            { "Coast - Harbour Fog",  { { "size", 12 }, { "dark", .5f }, { "mix", .6f }, { "breath", .4f }, { "coexist", .6f }, { "mystery", .25f }, { "weather", .45f }, { "drone", .25f }, { "droneTone", .4f } },
              { { 3, .7f, .55f, 0, .4f, -.2f }, { 0, .5f, .7f, -5, .5f, .6f }, { 2, .55f, .85f, -12, .9f, -.6f }, { 1, .4f, .95f, -2, .6f, .4f } } },
            { "Radio - Radio Arctic", { { "size", 9 }, { "dark", .4f }, { "mix", .55f }, { "breath", .65f }, { "coexist", .7f }, { "mystery", .75f }, { "weather", .6f }, { "drone", .3f }, { "droneTone", .5f } },
              { { 1, .7f, .6f, 0, .15f, .3f }, { 4, .55f, .5f, 0, .4f, -.3f }, { 0, .5f, .8f, 7, .6f, -.7f }, { 3, .45f, .9f, -12, .85f, .7f } } },
            { "Deep - Substrata",    { { "size", 20 }, { "dark", .75f }, { "mix", .8f }, { "breath", .35f }, { "coexist", .4f }, { "mystery", .2f }, { "weather", .2f }, { "drone", .5f }, { "droneTone", .2f } },
              { { 2, .7f, .6f, -24, .95f, 0 }, { 4, .65f, .4f, 0, .8f, -.4f }, { 0, .45f, .85f, -12, .9f, .6f }, { 3, .4f, .95f, -12, .9f, -.7f } } },
            { "Arctic - Ice Shelf",    { { "size", 22 }, { "dark", .3f }, { "mix", .75f }, { "breath", .6f }, { "coexist", .45f }, { "mystery", .3f }, { "weather", .25f }, { "drone", .2f }, { "droneTone", .55f } },
              { { 0, .8f, .3f, 0, .5f, -.3f }, { 3, .5f, .7f, 12, .7f, .5f }, { 2, .5f, .9f, 0, .85f, -.7f }, { 0, .4f, .95f, -12, .95f, .8f } } },
            { "Coast - Night Ferry",  { { "size", 15 }, { "dark", .6f }, { "mix", .65f }, { "breath", .45f }, { "coexist", .55f }, { "mystery", .5f }, { "weather", .5f }, { "drone", .45f }, { "droneTone", .3f } },
              { { 3, .65f, .65f, -5, .55f, .4f }, { 1, .5f, .85f, 0, .35f, -.6f }, { 4, .6f, .45f, 0, .7f, 0 }, { 2, .45f, .9f, -12, .9f, .7f } } },
        };
        static const std::vector<Preset> joined = []
        {
            auto v = p;
            for (const auto& b : bank::rows)
            {
                Preset q { b.name, { { "size", b.size }, { "dark", b.dark }, { "mix", b.mix }, { "breath", b.breath }, { "coexist", b.coexist },
                                     { "mystery", b.mystery }, { "weather", b.weather }, { "drone", b.drone }, { "droneTone", b.droneTone } }, {} };
                for (int i = 0; i < 4; ++i) q.l[i] = { b.l[i].src, b.l[i].level, b.l[i].dist, b.l[i].pitch, b.l[i].stretch, b.l[i].pan, b.l[i].tone };
                v.push_back (q);
            }
            return v;
        }();
        return joined;
    }

    void set (juce::AudioProcessorValueTreeState& s, const juce::String& pid, float value)
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (s.getParameter (pid)))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    }
}

int count() { return (int) all().size(); }
juce::String name (int i) { return juce::String::fromUTF8 (all()[(size_t) juce::jlimit (0, count() - 1, i)].name); }

void apply (juce::AudioProcessorValueTreeState& s, int index)
{
    const auto& pr = all()[(size_t) juce::jlimit (0, count() - 1, index)];
    // rum och atmosfär: listade värden, annars standard. Seed, makron, attack/release, HOLD och volym lämnas orörda.
    static const char* globals[] = { "size", "dark", "mix", "breath", "coexist", "mystery", "weather", "drone", "droneTone" };
    for (auto* g : globals)
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (s.getParameter (g));
        if (rp == nullptr) continue;
        float norm = rp->getDefaultValue();
        for (const auto& [pid, val] : pr.v) if (juce::String (pid) == g) norm = rp->convertTo0to1 (val);
        rp->setValueNotifyingHost (norm);
    }
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const auto& L = pr.l[i];
        // ett lager med eget ljud (USER) behåller sitt ljud
        const bool user = juce::roundToInt (s.getRawParameterValue (params::layerId (i, "src"))->load()) == Engine::kUserSrc;
        if (! user) set (s, params::layerId (i, "src"), (float) L.src);
        set (s, params::layerId (i, "lvl"), L.level);
        set (s, params::layerId (i, "dist"), L.dist);
        set (s, params::layerId (i, "pitch"), L.pitch);
        set (s, params::layerId (i, "str"), L.stretch);
        set (s, params::layerId (i, "pan"), L.pan);
        set (s, params::layerId (i, "tone"), L.tone);
        set (s, params::layerId (i, "on"), 1.0f);
    }
}
} // namespace ls40::presets
