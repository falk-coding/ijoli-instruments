#include "PluginProcessor.h"
#include "../ui/Editor.h"

Ls40Processor::Ls40Processor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Main",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Layer 1", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Layer 2", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Layer 3", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Layer 4", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "LS40", ls40::params::createLayout())
{
    cache.init (apvts);
}

bool Ls40Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
    {
        const auto& set = layouts.outputBuses.getReference (i);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo()) return false;
    }
    return layouts.inputBuses.isEmpty();
}

void Ls40Processor::prepareToPlay (double sampleRate, int)
{
    cache.read (engine.p);
    engine.prepare (sampleRate);
    prepared = true;
}

void Ls40Processor::applyMidiControls (float base)
{
    engine.p.far = base + (1.0f - base) * modWheel;
    engine.p.bend = bendSemis;
}

void Ls40Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2) { midi.clear(); return; }

    cache.read (engine.p);
    const float macroBase = engine.p.far;
    applyMidiControls (macroBase);

    ls40::Transport t;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            t.valid = true;
            t.playing = pos->getIsPlaying();
            t.bpm = pos->getBpm().orFallback (90.0);
            t.ppq = pos->getPpqPosition().orFallback (0.0);
        }
    }
    engine.setTransport (t);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // separata utgångar (lager 1–4) om DAW:en har aktiverat dem
    float* stemBase[ls40::Engine::kStemChannels] = {};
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
        float* st[ls40::Engine::kStemChannels];
        for (int k = 0; k < ls40::Engine::kStemChannels; ++k) st[k] = stemBase[k] != nullptr ? stemBase[k] + from : nullptr;
        engine.render (L + from, R + from, count, st);
    };

    int done = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { renderRange (done, at - done); done = at; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isControllerOfType (1)) { modWheel = (float) m.getControllerValue() / 127.0f; applyMidiControls (macroBase); }
        else if (m.isSustainPedalOn()) engine.setSustain (true);
        else if (m.isSustainPedalOff()) engine.setSustain (false);
        else if (m.isPitchWheel()) { bendSemis = 2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f; applyMidiControls (macroBase); }
    }
    if (done < n) renderRange (done, n - done);
    midi.clear();
}

void Ls40Processor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, ls40::presets::count() - 1, index);
    ls40::presets::apply (apvts, currentProgram);
}

juce::AudioProcessorEditor* Ls40Processor::createEditor()
{
    return new ls40::ui::Editor (*this);
}

void Ls40Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto old = state.getChildWithName ("Samples"); old.isValid()) state.removeChild (old, nullptr);
    state.appendChild (samples.toState(), nullptr);     // inbäddade ljud
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Ls40Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            const auto smp = state.getChildWithName ("Samples");
            samples.fromState (smp);
            if (smp.isValid()) state.removeChild (smp, nullptr);
            apvts.replaceState (state);
            // tvinga in exakt sparat värde (av/på-parametrar kan annars ligga kvar på ett mellanvärde)
            for (auto* prm : getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                {
                    const auto c = state.getChildWithProperty ("id", rp->getParameterID());
                    if (c.isValid() && c.hasProperty ("value"))
                        rp->setValueNotifyingHost (rp->convertTo0to1 ((float) c.getProperty ("value")));
                }
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Ls40Processor(); }
