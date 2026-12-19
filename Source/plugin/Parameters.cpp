#include "Parameters.h"

namespace modell4::params
{
namespace
{
    using APF = juce::AudioParameterFloat;
    using API = juce::AudioParameterInt;
    using APC = juce::AudioParameterChoice;
    using APB = juce::AudioParameterBool;

    juce::String S (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); }

    std::unique_ptr<APF> knob (const char* pid, const char* name, float def)
    {
        return std::make_unique<APF> (juce::ParameterID { pid, 1 }, S (name), juce::NormalisableRange<float> (0.0f, 1.0f), def,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct));
    }

    // Ordningen här = ordningen i Cache::read().
    const char* const kOrder[] = {
        id::droneLvl, id::droneTone, id::sub, id::width,
        id::padLvl, id::padTone, id::glide, id::change,
        id::pulseLvl, id::steps, id::hits, id::rot, id::dens, id::klang,
        id::rain, id::wind, id::crick, id::sea,
        id::fxOn, id::rum, id::size, id::dark, id::eko, id::ekoTid, id::fb,
        id::warm, id::ljus, id::rorelse, id::vol,
        id::seed, id::byte, id::latch, id::oktav
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const Params d;

    l.add (knob (id::droneLvl, "Drone nivå", d.droneLvl), knob (id::droneTone, "Drone ton", d.droneTone),
           knob (id::sub, "Drone sub", d.sub), knob (id::width, "Drone bredd", d.width));

    l.add (knob (id::padLvl, "Pad nivå", d.padLvl), knob (id::padTone, "Pad ton", d.padTone), knob (id::glide, "Pad glid", d.glide));
    l.add (std::make_unique<APF> (juce::ParameterID { id::change, 1 }, S ("Pad förändring"), juce::NormalisableRange<float> (4.0f, 60.0f, 0.0f, 0.6f), d.change,
                                  juce::AudioParameterFloatAttributes().withLabel ("s").withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " s"; })));

    l.add (knob (id::pulseLvl, "Puls nivå", d.pulseLvl));
    l.add (std::make_unique<API> (juce::ParameterID { id::steps, 1 }, S ("Puls steg"), 3, 16, d.steps),
           std::make_unique<API> (juce::ParameterID { id::hits, 1 }, S ("Puls slag"), 1, 16, d.hits),
           std::make_unique<API> (juce::ParameterID { id::rot, 1 }, S ("Puls rotation"), 0, 15, d.rot));
    l.add (knob (id::dens, "Puls täthet", d.dens), knob (id::klang, "Puls klang", d.klang));

    l.add (knob (id::rain, "Regn", d.rain), knob (id::wind, "Vind", d.wind), knob (id::crick, "Syrsor", d.crick), knob (id::sea, "Hav", d.sea));

    l.add (std::make_unique<APB> (juce::ParameterID { id::fxOn, 1 }, S ("Rum på"), d.fxOn));
    l.add (knob (id::rum, "Rum", d.rum), knob (id::size, "Storlek", d.size), knob (id::dark, "Mörker", d.dark), knob (id::eko, "Eko", d.eko));
    l.add (std::make_unique<APC> (juce::ParameterID { id::ekoTid, 1 }, S ("Ekotid"), juce::StringArray { "1/8", "3/16", "1/4", "3/8", "1/2" }, d.ekoTid));
    l.add (std::make_unique<APF> (juce::ParameterID { id::fb, 1 }, S ("Återkoppling"), juce::NormalisableRange<float> (0.0f, 0.9f), d.fb,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v / 0.9f * 100.0f)); })));

    l.add (knob (id::warm, "Värme", d.warm), knob (id::ljus, "Ljus", d.ljus), knob (id::rorelse, "Rörelse", d.rorelse), knob (id::vol, "Volym", d.vol));

    l.add (std::make_unique<API> (juce::ParameterID { id::seed, 1 }, S ("Seed"), 1, 999, d.seed));
    l.add (std::make_unique<APC> (juce::ParameterID { id::byte, 1 }, S ("Ackordbyte"), juce::StringArray { "Glid", "Direkt", "Takt" }, d.byte));
    l.add (std::make_unique<APB> (juce::ParameterID { id::latch, 1 }, S ("Latch"), d.latch));
    l.add (std::make_unique<APC> (juce::ParameterID { id::oktav, 1 }, S ("Oktaver"), juce::StringArray { "Fri", "Strikt" }, d.oktav));
    return l;
}

void Cache::init (juce::AudioProcessorValueTreeState& s)
{
    n = 0;
    for (auto* pid : kOrder) v[n++] = s.getRawParameterValue (pid);
    jassert (n == 33);
}

void Cache::read (Params& p) const
{
    int i = 0;
    auto f = [&] { return v[i++]->load (std::memory_order_relaxed); };
    auto k = [&] { return juce::roundToInt (f()); };
    p.droneLvl = f(); p.droneTone = f(); p.sub = f(); p.width = f();
    p.padLvl = f(); p.padTone = f(); p.glide = f(); p.change = f();
    p.pulseLvl = f(); p.steps = k(); p.hits = k(); p.rot = k(); p.dens = f(); p.klang = f();
    p.rain = f(); p.wind = f(); p.crick = f(); p.sea = f();
    p.fxOn = f() > 0.5f; p.rum = f(); p.size = f(); p.dark = f(); p.eko = f(); p.ekoTid = k(); p.fb = f();
    p.warm = f(); p.ljus = f(); p.rorelse = f(); p.vol = f();
    p.seed = k(); p.byte = k(); p.latch = f() > 0.5f; p.oktav = k();
}
} // namespace modell4::params
