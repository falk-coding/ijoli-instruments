#include "Machine.h"
#include "host/HostTime.h"
#include "host/SafeState.h"
#include "brand/Brand.h"
#include "Panel.h"

namespace ijoli::lab
{
namespace
{
    juce::String valueText (const Param& p, float v)
    {
        const juce::String u (p.unit);
        if (u == "%")  return juce::String (juce::roundToInt (v * 100.0f)) + " %";
        if (u == "Hz") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : v < 20.0f ? juce::String (v, 2) + " Hz" : juce::String (juce::roundToInt (v)) + " Hz";
        if (u == "s")  return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        if (u == "ms") return juce::String (v, v < 10.0f ? 1 : 0) + " ms";
        if (u == "dB") return juce::String (v, 1) + " dB";
        if (u == "st") return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
        if (u == "x")  return juce::String (v, 2) + " x";
        return juce::String (juce::roundToInt (v));
    }
    // Det som skrivs in i DAW:en, t.ex. "2.5 kHz", "50 %" eller "500 ms".
    float valueFromText (const Param& p, const juce::String& in)
    {
        const auto s = in.trim().toLowerCase().replaceCharacter (',', '.');
        const juce::String u (p.unit);
        const float x = s.getFloatValue();
        if (u == "%")  return s.containsChar ('%') || x > p.max ? x * 0.01f : x;
        if (u == "Hz") return s.containsChar ('k') ? x * 1000.0f : x;
        if (u == "s")  return s.contains ("ms") ? x * 0.001f : x;
        return x;
    }
    bool whole (const Param& p) { const juce::String u (p.unit); return u == "#" || u == "st"; }

    juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (const auto& p : product().params)
        {
            const juce::ParameterID id { p.id, 1 };
            if (! p.choices.empty())
            {
                juce::StringArray c;
                for (auto* s : p.choices) c.add (juce::String::fromUTF8 (s));
                l.add (std::make_unique<juce::AudioParameterChoice> (id, p.name, c, (int) p.def));
                continue;
            }
            juce::NormalisableRange<float> r (p.min, p.max, whole (p) ? 1.0f : 0.0f);
            if (p.centre > 0.0f) r.setSkewForCentre (p.centre);
            const Param copy = p;
            l.add (std::make_unique<juce::AudioParameterFloat> (id, p.name, r, p.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([copy] (float v, int) { return valueText (copy, v); })
                                                      .withValueFromStringFunction ([copy] (const juce::String& s) { return valueFromText (copy, s); })));
        }
        return l;
    }
}

Machine::BusesProperties Machine::buses()
{
    auto b = BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    return product().isSynth ? b : b.withInput ("Input", juce::AudioChannelSet::stereo(), true);
}

Machine::Machine() : AudioProcessor (buses()), engine (product().makeEngine()), apvts (*this, nullptr, product().treeType, layout())
{
    for (const auto& p : product().params) raw.push_back (apvts.getRawParameterValue (p.id));
    now.resize (raw.size());
    setCurrentProgram (0);
}

bool Machine::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    if (product().isSynth) return l.getMainInputChannelSet().isDisabled();
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainInputChannelSet() == juce::AudioChannelSet::mono();
}

void Machine::prepareToPlay (double sr, int) { engine->prepare (sr); }

void Machine::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    if (licence.locked())   // betan är slut: synten är tyst, effekten släpper igenom ljudet
    {
        processBlockBypassed (buf, midi);
        return;
    }
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples();
    bypassed = false;
    if (buf.getNumChannels() < 2 || n == 0) { midi.clear(); return; }
    if (product().isSynth) buf.clear();
    else if (getMainBusNumInputChannels() == 1) buf.copyFrom (1, 0, buf, 0, 0, n);
    for (size_t i = 0; i < raw.size(); ++i) now[i] = raw[i]->load (std::memory_order_relaxed);

    Transport t;
    if (auto* ph = getPlayHead())
        if (auto pos = ijoli::host::position (*ph))
        {
            t.playing = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
            t.bpm = pos->getBpm().orFallback (120.0);
            t.ppq = pos->getPpqPosition().orFallback (0.0);
            if (auto sig = pos->getTimeSignature()) t.barPpq = juce::jmax (1, sig->numerator) * 4.0 / juce::jmax (1, sig->denominator);
            const auto loop = pos->getLoopPoints();
            const bool has = loop.hasValue() && loop->ppqEnd > loop->ppqStart;
            hasLoop = has;
            if (has) { loopStart = t.arrStart = loop->ppqStart; loopEnd = t.arrEnd = loop->ppqEnd; }
            bpm = t.bpm; barPpq = t.barPpq;
        }
    if (isNonRealtime()) engine->sync (now.data());
    engine->process (buf.getWritePointer (0), buf.getWritePointer (1), n, midi, t, now.data());
    midi.clear();
}

// Avstängd i DAW:en. Synten fortsätter lyssna i tysthet så att hållna toner stämmer när den slås på igen;
// effekten släpper igenom ljudet och glömmer sina svansar.
void Machine::processBlockBypassed (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    if (product().isSynth) { if (! licence.locked()) processBlock (buf, midi); buf.clear(); midi.clear(); return; }
    if (buf.getNumChannels() > 1 && getMainBusNumInputChannels() == 1) buf.copyFrom (1, 0, buf, 0, 0, buf.getNumSamples());
    if (! std::exchange (bypassed, true)) engine->prepare (getSampleRate());
    midi.clear();
}

void Machine::setCurrentProgram (int i)
{
    const auto& pr = product();
    current = juce::jlimit (0, (int) pr.presets.size() - 1, i);
    const auto& preset = pr.presets[(size_t) current];
    for (const auto& p : pr.params)
    {
        if (pr.keepOnPreset.contains (p.id)) continue;
        float v = p.def;
        for (const auto& [id, x] : preset.values) if (juce::StringRef (id) == juce::StringRef (p.id)) v = x;
        auto* prm = apvts.getParameter (p.id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }
    setName (preset.name, false);
}

juce::AudioProcessorEditor* Machine::createEditor() { return new Editor (*this); }

Machine::Range Machine::dragRange() const
{
    Range r;
    r.t.bpm = bpm.load(); r.t.barPpq = barPpq.load();
    static constexpr int bars[] { 0, 4, 8, 16, 32, 64, 128 };
    const int i = product().indexOf ("dragBars");
    const int want = i >= 0 ? bars[juce::jlimit (0, 6, (int) value (i))] : 0;
    if (want == 0 && hasLoop.load()) { r.start = loopStart.load(); r.end = loopEnd.load(); r.fromLoop = true; }
    else r.end = (want == 0 ? 8 : want) * r.t.barPpq;
    return r;
}

juce::ValueTree Machine::capture()
{
    auto s = apvts.copyState();
    if (auto old = s.getChildWithName ("Extra"); old.isValid()) s.removeChild (old, nullptr);
    juce::ValueTree e ("Extra");
    engine->saveExtra (e);
    if (e.getNumProperties() > 0 || e.getNumChildren() > 0) s.appendChild (e, nullptr);
    return s;
}

void Machine::apply (const juce::ValueTree& s, const juce::StringArray& keep)
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm); rp != nullptr && ! keep.contains (rp->getParameterID()))
        {
            const auto c = s.getChildWithProperty ("id", rp->getParameterID());
            rp->setValueNotifyingHost (c.isValid() && c.hasProperty ("value") ? rp->convertTo0to1 ((float) c.getProperty ("value")) : rp->getDefaultValue());
        }
}

juce::File Machine::presetFolder()
{
    return ijoli::brand::dataFolder (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)).getChildFile (product().name).getChildFile ("Presets");
}
juce::Array<juce::File> Machine::userPresets() const
{
    auto f = presetFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + product().extension);
    std::sort (f.begin(), f.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return f;
}
bool Machine::saveUserPreset (const juce::File& f)
{
    const auto xml = capture().createXml();
    if (xml == nullptr || ! f.getParentDirectory().createDirectory() || ! xml->writeTo (f)) return false;
    setName (f.getFileNameWithoutExtension(), true);
    return true;
}
bool Machine::loadUserPreset (const juce::File& f)
{
    const auto xml = ijoli::host::readXml (f);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    const auto s = juce::ValueTree::fromXml (*xml);
    engine->loadExtra (s.getChildWithName ("Extra"));
    apply (s, product().keepOnPreset);
    setName (f.getFileNameWithoutExtension(), true);
    return true;
}

void Machine::getStateInformation (juce::MemoryBlock& d)
{
    auto s = capture();
    s.setProperty ("program", current, nullptr);
    s.setProperty ("presetName", getPresetName(), nullptr);
    s.setProperty ("userPreset", isUserPreset(), nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, d);
}
void Machine::setStateInformation (const void* d, int size)
{
    auto xml = ijoli::host::readState (d, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto s = juce::ValueTree::fromXml (*xml);
    const auto e = s.getChildWithName ("Extra");
    engine->loadExtra (e);
    if (e.isValid()) s.removeChild (e, nullptr);
    apvts.replaceState (s);
    apply (s, {});
    current = juce::jlimit (0, getNumPrograms() - 1, (int) s.getProperty ("program", 0));
    setName (s.getProperty ("presetName", juce::String()).toString(), (bool) s.getProperty ("userPreset", false));
}
} // namespace ijoli::lab

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ijoli::lab::Machine(); }
