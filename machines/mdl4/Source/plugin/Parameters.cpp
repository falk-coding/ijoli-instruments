#include "Parameters.h"
#include "kit/TypedValue.h"

namespace mdl4::params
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
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct).withValueFromStringFunction (ijoli::typed::percent));
    }

    // Ordningen här = ordningen i Cache::read().
    const char* const kOrder[] = {
        id::droneLvl, id::droneTone, id::sub, id::width,
        id::padLvl, id::padTone, id::glide, id::change,
        id::pulseLvl, id::steps, id::hits, id::rot, id::dens, id::klang,
        id::rain, id::wind, id::crick, id::sea,
        id::fxOn, id::rum, id::size, id::dark, id::eko, id::ekoTid, id::fb,
        id::warm, id::ljus, id::rorelse, id::vol,
        id::seed, id::byte, id::latch, id::oktav,
        id::fieldSmp, id::pulseSrc, id::pulseTune, id::cutoff, id::reso, id::arrForm
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const Params d;

    l.add (knob (id::droneLvl, "Drone level", d.droneLvl), knob (id::droneTone, "Drone tone", d.droneTone),
           knob (id::sub, "Drone sub", d.sub), knob (id::width, "Drone width", d.width));

    l.add (knob (id::padLvl, "Pad level", d.padLvl), knob (id::padTone, "Pad tone", d.padTone), knob (id::glide, "Pad glide", d.glide));
    l.add (std::make_unique<APF> (juce::ParameterID { id::change, 1 }, S ("Pad evolve"), juce::NormalisableRange<float> (4.0f, 60.0f, 0.0f, 0.6f), d.change,
                                  juce::AudioParameterFloatAttributes().withLabel ("s").withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " s"; })));

    l.add (knob (id::pulseLvl, "Pulse level", d.pulseLvl));
    l.add (std::make_unique<API> (juce::ParameterID { id::steps, 1 }, S ("Pulse steps"), 3, 16, d.steps),
           std::make_unique<API> (juce::ParameterID { id::hits, 1 }, S ("Pulse hits"), 1, 16, d.hits),
           std::make_unique<API> (juce::ParameterID { id::rot, 1 }, S ("Pulse rotate"), 0, 15, d.rot));
    l.add (knob (id::dens, "Pulse density", d.dens), knob (id::klang, "Pulse timbre", d.klang));

    l.add (knob (id::rain, "Rain", d.rain), knob (id::wind, "Wind", d.wind), knob (id::crick, "Crickets", d.crick), knob (id::sea, "Sea", d.sea));

    l.add (std::make_unique<APB> (juce::ParameterID { id::fxOn, 1 }, S ("FX on"), d.fxOn));
    l.add (knob (id::rum, "Reverb", d.rum), knob (id::size, "Size", d.size), knob (id::dark, "Darkness", d.dark), knob (id::eko, "Echo", d.eko));
    l.add (std::make_unique<APC> (juce::ParameterID { id::ekoTid, 1 }, S ("Echo time"), juce::StringArray { "1/8", "3/16", "1/4", "3/8", "1/2" }, d.ekoTid));
    l.add (std::make_unique<APF> (juce::ParameterID { id::fb, 1 }, S ("Feedback"), juce::NormalisableRange<float> (0.0f, 0.9f), d.fb,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v / 0.9f * 100.0f)); })
                                                                      .withValueFromStringFunction ([] (const juce::String& s) { return ijoli::typed::percent (s) * 0.9f; })));

    l.add (knob (id::warm, "Warmth", d.warm), knob (id::ljus, "Bright", d.ljus), knob (id::rorelse, "Motion", d.rorelse), knob (id::vol, "Volume", d.vol));

    l.add (std::make_unique<API> (juce::ParameterID { id::seed, 1 }, S ("Seed"), 1, 999, d.seed));
    l.add (std::make_unique<APC> (juce::ParameterID { id::byte, 1 }, S ("Transition"), juce::StringArray { "Glide", "Direct", "Bar" }, d.byte));
    l.add (std::make_unique<APB> (juce::ParameterID { id::latch, 1 }, S ("Latch"), d.latch));
    l.add (std::make_unique<APC> (juce::ParameterID { id::oktav, 1 }, S ("Octaves"), juce::StringArray { "Free", "Strict" }, d.oktav));
    // ljudluckor och filter
    l.add (knob (id::fieldSmp, "Field sample", d.fieldSmp));
    l.add (std::make_unique<APB> (juce::ParameterID { id::pulseSrc, 1 }, S ("Pulse sample"), d.pulseSample));
    l.add (std::make_unique<API> (juce::ParameterID { id::pulseTune, 1 }, S ("Pulse tune"), -24, 24, 0,
                                  juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v) + " st"; })));
    l.add (std::make_unique<APF> (juce::ParameterID { id::cutoff, 1 }, S ("Cutoff"), juce::NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), d.cutoff,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) {
                                      return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }).withValueFromStringFunction (ijoli::typed::hertz)));
    l.add (knob (id::reso, "Resonance", d.reso));
    l.add (std::make_unique<APC> (juce::ParameterID { id::arrForm, 2 }, S ("Song form"), juce::StringArray { "Off", "Classic", "Long break", "Hypnotic", "Short" }, 0));
    return l;
}

void Cache::init (juce::AudioProcessorValueTreeState& s)
{
    n = 0;
    for (auto* pid : kOrder) v[n++] = s.getRawParameterValue (pid);
    jassert (n == 39);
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
    p.fieldSmp = f(); p.pulseSample = f() > 0.5f; p.pulseTune = (float) k(); p.cutoff = f(); p.reso = f();
    p.arrForm = k();
}
} // namespace mdl4::params
