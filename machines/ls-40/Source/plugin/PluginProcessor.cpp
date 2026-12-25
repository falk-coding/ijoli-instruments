#include "PluginProcessor.h"
#include "host/HostTime.h"
#include "host/SafeState.h"
#include "brand/Brand.h"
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
    presetName = ls40::presets::name (0);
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
    const ijoli::license::Silence whenEnded { licence, buffer, midi };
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
        if (auto pos = ijoli::host::position (*ph))
        {
            t.valid = true;
            t.playing = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
            t.bpm = pos->getBpm().orFallback (90.0);
            t.ppq = pos->getPpqPosition().orFallback (0.0);
            if (auto sig = pos->getTimeSignature())
            {
                hostSigNum = juce::jmax (1, sig->numerator);
                hostSigDen = juce::jmax (1, sig->denominator);
            }
            const auto loop = pos->getLoopPoints();
            const bool has = loop.hasValue() && loop->ppqEnd > loop->ppqStart;
            hostHasLoop = has;
            if (has) { hostLoopStart = loop->ppqStart; hostLoopEnd = loop->ppqEnd; }
            hostBpm = t.bpm;
            hostPpq = t.ppq;
            hostPlaying = t.playing;
        }
    }
    t.barPpq = hostSigNum.load() * 4.0 / hostSigDen.load();
    if (const int bars = songBars.load(); bars > 0) t.arrEnd = bars * t.barPpq;
    else if (hostHasLoop.load()) { t.arrStart = hostLoopStart.load(); t.arrEnd = hostLoopEnd.load(); }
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
    setPresetName (ls40::presets::name (currentProgram), false);
}

juce::AudioProcessorEditor* Ls40Processor::createEditor()
{
    return new ls40::ui::Editor (*this);
}

// ------------------------------------------------------------------ låten
void Ls40Processor::setSongBars (int bars)
{
    songBars = juce::jlimit (0, 1024, bars);
    apvts.state.setProperty ("songBars", songBars.load(), nullptr);
    projectChanged();
}

void Ls40Processor::setSectionMap (bool on)
{
    sectionMap = on;
    apvts.state.setProperty ("sectionMap", on, nullptr);
    projectChanged();
}

Ls40Processor::SongRange Ls40Processor::songRange() const
{
    SongRange r;
    r.sigNum = hostSigNum.load(); r.sigDen = hostSigDen.load();
    r.barPpq = r.sigNum * 4.0 / r.sigDen;
    r.bpm = hostBpm.load();
    if (songBars.load() > 0) r.end = songBars.load() * r.barPpq;
    else if (hostHasLoop.load()) { r.start = hostLoopStart.load(); r.end = hostLoopEnd.load(); r.fromLocators = true; }
    else r.end = 128 * r.barPpq;
    return r;
}

// ------------------------------------------------------------------ sparat läge och egna presets
juce::ValueTree Ls40Processor::captureState()
{
    auto state = apvts.copyState();
    if (auto old = state.getChildWithName ("Samples"); old.isValid()) state.removeChild (old, nullptr);
    state.appendChild (samples.toState(), nullptr);     // inbäddade ljud
    return state;
}

// Sätter varje parameter till exakt sparat värde (saknade i filen: standardvärde).
void Ls40Processor::applyParameters (const juce::ValueTree& state, const juce::StringArray& keep)
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm); rp != nullptr && ! keep.contains (rp->getParameterID()))
        {
            const auto c = state.getChildWithProperty ("id", rp->getParameterID());
            rp->setValueNotifyingHost (c.isValid() && c.hasProperty ("value") ? rp->convertTo0to1 ((float) c.getProperty ("value")) : rp->getDefaultValue());
        }
}

juce::File Ls40Processor::presetFolder()
{
    return ijoli::brand::dataFolder (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)).getChildFile ("LS-40").getChildFile ("Presets");
}

juce::Array<juce::File> Ls40Processor::userPresets() const
{
    auto files = presetFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + presetExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return files;
}

bool Ls40Processor::saveUserPreset (const juce::File& file)
{
    const auto xml = captureState().createXml();
    if (xml == nullptr || ! file.getParentDirectory().createDirectory() || ! xml->writeTo (file)) return false;
    setPresetName (file.getFileNameWithoutExtension(), true);
    return true;
}

bool Ls40Processor::loadUserPreset (const juce::File& file)
{
    const auto xml = ijoli::host::readXml (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    const auto state = juce::ValueTree::fromXml (*xml);
    samples.fromState (state.getChildWithName ("Samples"));
    applyParameters (state, { "vol", "arrForm" });      // volymen och låtformen hör till projektet, inte till ljudet
    setPresetName (file.getFileNameWithoutExtension(), true);
    return true;
}

void Ls40Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = captureState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("presetName", getPresetName(), nullptr);
    state.setProperty ("userPreset", isUserPreset(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Ls40Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = ijoli::host::readState (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            const auto smp = state.getChildWithName ("Samples");
            samples.fromState (smp);
            if (smp.isValid()) state.removeChild (smp, nullptr);
            apvts.replaceState (state);
            applyParameters (state, {});   // av/på-parametrar kan annars ligga kvar på ett mellanvärde
            currentProgram = juce::jlimit (0, ls40::presets::count() - 1, (int) state.getProperty ("program", 0));
            setPresetName (state.getProperty ("presetName", juce::String()).toString(), (bool) state.getProperty ("userPreset", false));
            songBars = juce::jlimit (0, 1024, (int) state.getProperty ("songBars", 0));
            sectionMap = (bool) state.getProperty ("sectionMap", false);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Ls40Processor(); }
