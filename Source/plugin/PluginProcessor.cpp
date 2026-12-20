#include "PluginProcessor.h"
#include "../ui/Editor.h"

Mdl4Processor::Mdl4Processor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Main",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Drone", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Pad",   juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Pulse",  juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Field",  juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "MDL4", mdl4::params::createLayout())
{
    cache.init (apvts);
}

bool Mdl4Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
    {
        const auto& set = layouts.outputBuses.getReference (i);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo()) return false;
    }
    return layouts.inputBuses.isEmpty();
}

void Mdl4Processor::prepareToPlay (double sampleRate, int)
{
    cache.read (engine.p);
    engine.prepare (sampleRate);
    prepared = true;
}

void Mdl4Processor::applyMidiControls (float base)
{
    engine.p.rorelse = base + (1.0f - base) * modWheel;

}

void Mdl4Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2) { midi.clear(); return; }

    cache.read (engine.p);
    const float macroBase = engine.p.rorelse;
    applyMidiControls (macroBase);

    mdl4::Transport t;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            t.valid = true;
            t.playing = pos->getIsPlaying();
            t.bpm = pos->getBpm().orFallback (70.0);
            t.ppq = pos->getPpqPosition().orFallback (0.0);
            if (auto sig = pos->getTimeSignature()) t.beatsPerBar = juce::jmax (1, sig->numerator * 4 / juce::jmax (1, sig->denominator));
        }
    }
    engine.setTransport (t);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // separata utgångar (drone, pad, puls, fält) om DAW:en har aktiverat dem
    float* stemBase[mdl4::Engine::kStemChannels] = {};
    bool anyStem = false;
    for (int b = 1; b < getBusCount (false) && b <= 4; ++b)
    {
        auto bus = getBusBuffer (buffer, false, b);
        if (bus.getNumChannels() >= 2)
        {
            stemBase[(b - 1) * 2] = bus.getWritePointer (0);
            stemBase[(b - 1) * 2 + 1] = bus.getWritePointer (1);
            anyStem = true;
        }
    }
    auto renderRange = [&] (int from, int count)
    {
        if (! anyStem) { engine.render (L + from, R + from, count); return; }
        float* st[mdl4::Engine::kStemChannels];
        for (int k = 0; k < mdl4::Engine::kStemChannels; ++k) st[k] = stemBase[k] != nullptr ? stemBase[k] + from : nullptr;
        engine.render (L + from, R + from, count, st);
    };

    int done = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { renderRange (done, at - done); done = at; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isControllerOfType (1)) { modWheel = (float) m.getControllerValue() / 127.0f; applyMidiControls (macroBase); }
    }
    if (done < n) renderRange (done, n - done);
    midi.clear();
}

void Mdl4Processor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, mdl4::presets::count() - 1, index);
    mdl4::presets::apply (apvts, currentProgram);
}

juce::AudioProcessorEditor* Mdl4Processor::createEditor()
{
    return new mdl4::ui::Editor (*this);
}

void Mdl4Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto old = state.getChildWithName ("Samples"); old.isValid()) state.removeChild (old, nullptr);
    state.appendChild (samples.toState(), nullptr);     // inbäddade ljud
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Mdl4Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            const auto smp = state.getChildWithName ("Samples");
            samples.fromState (smp);
            if (smp.isValid()) state.removeChild (smp, nullptr);
            apvts.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Mdl4Processor(); }
