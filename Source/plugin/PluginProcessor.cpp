#include "PluginProcessor.h"
#include "../ui/Editor.h"

BlatimProcessor::BlatimProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLATIM", blatim::params::createLayout())
{
    cache.init (apvts);
}

bool BlatimProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BlatimProcessor::prepareToPlay (double sampleRate, int)
{
    cache.read (engine.p);
    engine.prepare (sampleRate);
    prepared = true;
}

void BlatimProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2) { midi.clear(); return; }

    cache.read (engine.p);

    blatim::Transport t;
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
    int done = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { engine.render (L + done, R + done, at - done); done = at; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    if (done < n) engine.render (L + done, R + done, n - done);
    midi.clear();
}

juce::AudioProcessorEditor* BlatimProcessor::createEditor()
{
    return new blatim::ui::Editor (*this);
}

void BlatimProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void BlatimProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlatimProcessor(); }
