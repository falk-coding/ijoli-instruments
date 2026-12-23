#include "Presets.h"
#include "PresetBank.h"
#include <algorithm>
#include <utility>
#include <vector>

namespace mdl4::presets
{
namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    // Samma stämningar som webbversionen (Dimma, Is, Djup, Gryning). ljus/rorelse = XY-paden.
    const std::vector<Preset>& all()
    {
        static const std::vector<Preset> p {
            { "Mist - Morning Fjord", { { "droneLvl", .55f }, { "droneTone", .3f }, { "sub", .45f }, { "width", .5f }, { "padLvl", .55f }, { "padTone", .35f }, { "glide", .65f }, { "change", 20 },
                                       { "pulseLvl", .22f }, { "steps", 16 }, { "hits", 5 }, { "rot", 0 }, { "dens", .5f }, { "klang", .35f }, { "wind", .22f }, { "sea", .2f },
                                       { "rum", .78f }, { "size", .78f }, { "dark", .55f }, { "eko", .3f }, { "ekoTid", 1 }, { "fb", .45f }, { "warm", .3f }, { "ljus", .42f }, { "rorelse", .35f } } },
            { "Mist - Grey Light",  { { "droneLvl", .6f }, { "droneTone", .22f }, { "sub", .6f }, { "width", .6f }, { "padLvl", .5f }, { "padTone", .28f }, { "glide", .8f }, { "change", 28 },
                                       { "pulseLvl", 0 }, { "dens", .4f }, { "rain", .25f }, { "wind", .1f }, { "rum", .85f }, { "size", .9f }, { "dark", .7f }, { "eko", .2f }, { "fb", .4f },
                                       { "warm", .4f }, { "ljus", .3f }, { "rorelse", .25f } } },
            { "Ice - Cornflower",        { { "droneLvl", .4f }, { "droneTone", .5f }, { "sub", .3f }, { "width", .3f }, { "padLvl", .5f }, { "padTone", .62f }, { "glide", .45f }, { "change", 14 },
                                       { "pulseLvl", .35f }, { "steps", 13 }, { "hits", 5 }, { "rot", 2 }, { "dens", .75f }, { "klang", .6f }, { "wind", .3f }, { "rum", .8f }, { "size", .85f },
                                       { "dark", .2f }, { "eko", .45f }, { "ekoTid", 3 }, { "fb", .55f }, { "warm", .15f }, { "ljus", .7f }, { "rorelse", .5f } } },
            { "Ice - Frost Night",      { { "droneLvl", .45f }, { "droneTone", .4f }, { "sub", .4f }, { "width", .25f }, { "padLvl", .45f }, { "padTone", .5f }, { "glide", .5f }, { "change", 22 },
                                       { "pulseLvl", .3f }, { "steps", 16 }, { "hits", 3 }, { "dens", .6f }, { "klang", .75f }, { "wind", .45f }, { "rum", .9f }, { "size", .95f }, { "dark", .3f },
                                       { "eko", .4f }, { "ekoTid", 4 }, { "fb", .6f }, { "warm", .1f }, { "ljus", .62f }, { "rorelse", .3f } } },
            { "Deep - Seabed",   { { "droneLvl", .7f }, { "droneTone", .18f }, { "sub", .8f }, { "width", .55f }, { "padLvl", .4f }, { "padTone", .2f }, { "glide", .9f }, { "change", 34 },
                                       { "pulseLvl", 0 }, { "dens", .3f }, { "wind", 0 }, { "sea", .35f }, { "rum", .7f }, { "size", .8f }, { "dark", .85f }, { "eko", .15f }, { "fb", .3f },
                                       { "warm", .55f }, { "ljus", .2f }, { "rorelse", .2f } } },
            { "Deep - Below the Surface",   { { "droneLvl", .6f }, { "droneTone", .26f }, { "sub", .65f }, { "width", .45f }, { "padLvl", .5f }, { "padTone", .3f }, { "glide", .7f }, { "change", 24 },
                                       { "pulseLvl", .2f }, { "steps", 12 }, { "hits", 5 }, { "rot", 1 }, { "dens", .5f }, { "klang", .25f }, { "wind", 0 }, { "sea", .6f }, { "rum", .8f },
                                       { "size", .85f }, { "dark", .75f }, { "eko", .35f }, { "ekoTid", 2 }, { "fb", .5f }, { "warm", .45f }, { "ljus", .32f }, { "rorelse", .4f } } },
            { "Dawn - Meadow",      { { "droneLvl", .45f }, { "droneTone", .42f }, { "sub", .35f }, { "width", .35f }, { "padLvl", .5f }, { "padTone", .5f }, { "glide", .5f }, { "change", 16 },
                                       { "pulseLvl", .3f }, { "steps", 16 }, { "hits", 7 }, { "dens", .55f }, { "klang", .4f }, { "wind", .15f }, { "crick", .45f }, { "rum", .7f }, { "size", .7f },
                                       { "dark", .4f }, { "eko", .35f }, { "ekoTid", 1 }, { "fb", .45f }, { "warm", .3f }, { "ljus", .6f }, { "rorelse", .45f } } },
            { "Dawn - After the Rain", { { "droneLvl", .5f }, { "droneTone", .35f }, { "sub", .45f }, { "width", .4f }, { "padLvl", .55f }, { "padTone", .45f }, { "glide", .6f }, { "change", 18 },
                                       { "pulseLvl", .25f }, { "steps", 10 }, { "hits", 4 }, { "dens", .6f }, { "klang", .5f }, { "rain", .5f }, { "wind", .1f }, { "crick", .1f }, { "rum", .75f },
                                       { "size", .75f }, { "dark", .45f }, { "eko", .4f }, { "ekoTid", 1 }, { "fb", .5f }, { "warm", .3f }, { "ljus", .5f }, { "rorelse", .4f } } },
        };
        static const std::vector<Preset> joined = []
        {
            auto v = p;
            for (const auto& b : bank::rows)
                v.push_back ({ b.name, { { "droneLvl", b.droneLvl }, { "droneTone", b.droneTone }, { "sub", b.sub }, { "width", b.width },
                                         { "padLvl", b.padLvl }, { "padTone", b.padTone }, { "glide", b.glide }, { "change", b.change },
                                         { "pulseLvl", b.pulseLvl }, { "steps", (float) b.steps }, { "hits", (float) b.hits }, { "rot", (float) b.rot }, { "dens", b.dens }, { "klang", b.klang },
                                         { "rain", b.rain }, { "wind", b.wind }, { "crick", b.crick }, { "sea", b.sea },
                                         { "rum", b.rum }, { "size", b.size }, { "dark", b.dark }, { "eko", b.eko }, { "ekoTid", (float) b.ekoTid }, { "fb", b.fb },
                                         { "warm", b.warm }, { "ljus", b.ljus }, { "rorelse", b.rorelse }, { "cutoff", b.cutoff }, { "reso", b.reso } } });
            return v;
        }();
        return joined;
    }
}

int count() { return (int) all().size(); }
juce::String name (int i) { return juce::String::fromUTF8 (all()[(size_t) juce::jlimit (0, count() - 1, i)].name); }

void apply (juce::AudioProcessorValueTreeState& s, int index)
{
    const auto& pr = all()[(size_t) juce::jlimit (0, count() - 1, index)];
    // ljud- och spelinställningar återställs; seed, byte, latch, oktav, rum på och volym lämnas orörda
    static const char* keep[] = { "seed", "byte", "latch", "oktav", "fxOn", "vol", "pulseSrc", "pulseTune", "fieldSmp", "arrForm" };
    for (auto* p : s.processor.getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr) continue;
        const auto id = rp->getParameterID();
        if (std::any_of (std::begin (keep), std::end (keep), [&] (const char* k) { return id == k; })) continue;
        float norm = rp->getDefaultValue();
        for (const auto& [pid, val] : pr.v)
            if (id == pid) norm = rp->convertTo0to1 (val);
        rp->setValueNotifyingHost (norm);
    }
}
} // namespace mdl4::presets
