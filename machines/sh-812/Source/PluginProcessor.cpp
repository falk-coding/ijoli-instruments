#include "PluginProcessor.h"
#include "host/HostTime.h"
#include "host/SafeState.h"
#include "brand/Brand.h"
#include "PluginEditor.h"

Sh812Processor::Sh812Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SH812", sh812::createParameterLayout())
{
    params.bind (apvts);
    work.setSize (2, workSize);
    genEvents.reserve (256);
    outEvents.reserve (512);
    for (auto& n : exportNotes)
        n = 60;
    exportCount = 1;

    // Första ljudet när pluginet öppnas: ett fett lead (värden kan alltid välja annat).
    const auto& presets = sh812::getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name == "Three Osc Lead")
            setCurrentProgram ((int) i);
}

bool Sh812Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet().isDisabled();
}

void Sh812Processor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    engine.prepare (sr, samplesPerBlock);
    chorus.prepare (sr);
    delay.prepare (sr);
    reverb.prepare (sr);
    dcL.prepare ((float) sr);
    dcR.prepare ((float) sr);
    masterGain.reset (sr, 0.05);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (params.master->load()));
    work.setSize (2, workSize, false, false, true);
    engineMidi.ensureSize (4096);
    seqOutMidi.ensureSize (4096);
    keyboardState.reset();
    reset();
}

void Sh812Processor::reset()
{
    engine.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
    dcL.reset();
    dcR.reset();
    noteStream = {};
    physical = {};
    latched = {};
    hostWasPlaying = freeRunning = false;
    currentStep = -1;
}

//==============================================================================
sh812::seq::Settings Sh812Processor::currentSeqSettings() const
{
    using namespace sh812::seq;
    Settings s;
    s.mode = (Mode) juce::jlimit (0, 2, (int) params.seqMode->load());
    s.stepPpq = rateToPpq ((int) params.seqRate->load());
    s.swing = params.seqSwing->load();
    s.gateScale = params.seqGate->load();
    s.arpOrder = (ArpOrder) juce::jlimit (0, 4, (int) params.arpOrder->load());
    s.arpOctaves = (int) params.arpOctaves->load();
    auto steps = [] (const std::atomic<float>* base, const std::atomic<float>* extra) { return juce::jlimit (1, maxSteps, (int) base->load() + (int) extra->load()); };
    s.length = steps (params.seqLength, params.seqLengthX);
    s.accentLength = steps (params.seqAccLen, params.seqAccLenX);
    s.gateLength = steps (params.seqGateLen, params.seqGateLenX);

    s.barPpq = hostTsNum.load() * 4.0 / juce::jmax (1, hostTsDen.load());
    s.meetPpq = params.meetBars->load() * s.barPpq;
    s.evolve = params.songEvolve->load();
    s.fills = params.songFills->load();
    s.phraseBars = sh812::songPhraseBars ((int) params.songPhrase->load());
    // Låtform: live räknas den från DAW:ns markörer (utan markörer: från takt 1, utan slut).
    s.arrForm = (int) params.arrForm->load();
    s.arrStart = hostHasLoop.load() ? hostLoopStart.load() : 0.0;
    s.arrEnd = hostHasLoop.load() ? hostLoopEnd.load() : 0.0;
    s.chordProg = (int) params.chordProg->load();
    s.chordMode = (int) params.chordMode->load();
    s.chordBars = sh812::chordBarsValue ((int) params.chordBars->load());
    s.polyBars = (int) params.polyBars->load();
    for (size_t l = 0; l < (size_t) polyLanes; ++l)
    {
        const auto& P = params.polyLane[l];
        auto& L = s.lanes[l];
        L.on = P.on->load() > 0.5f;
        L.type = (int) P.type->load();
        L.pulses = (int) P.pulses->load();
        L.hits = (int) P.hits->load();
        L.pitch = (int) P.pitch->load();
        L.steps = (int) P.steps->load();
    }
    if (params.polyOn->load() > 0.5f)
        s.mode = Mode::poly;
    return s;
}

int Sh812Processor::effectiveSeqMode() const noexcept
{
    return params.polyOn->load() > 0.5f ? 3 : (int) params.seqMode->load();
}

Sh812Processor::HostInfo Sh812Processor::getHostInfo() const
{
    HostInfo h;
    h.hasLoop = hostHasLoop.load();
    h.loopStart = hostLoopStart.load();
    h.loopEnd = hostLoopEnd.load();
    h.timeSigNum = hostTsNum.load();
    h.timeSigDen = hostTsDen.load();
    h.bpm = hostBpmAtomic.load();
    return h;
}

sh812::seq::Chord Sh812Processor::getExportChord() const
{
    sh812::seq::Chord c;
    c.count = juce::jlimit (1, sh812::seq::maxHeld, exportCount.load());
    for (int i = 0; i < c.count; ++i)
        c.notes[(size_t) i] = exportNotes[(size_t) i].load();
    return c;
}

juce::File Sh812Processor::writeMidiExport (double fromPpq, double toPpq, const juce::String& fileName) const
{
    auto settings = currentSeqSettings();
    if (settings.mode == sh812::seq::Mode::off)
        settings.mode = polyBeforeExport ? sh812::seq::Mode::poly
                                         : (sh812::seq::Mode) juce::jlimit (1, 2, modeBeforeExport);

    // Låtformen sträcks över det dragna området. Dras bara en bit av låten mellan DAW:ens markörer följer den låtens form, som i uppspelningen.
    if (settings.arrEnd <= settings.arrStart || fromPpq < settings.arrStart - 1.0e-6 || toPpq > settings.arrEnd + 1.0e-6)
    {
        settings.arrStart = fromPpq;
        settings.arrEnd = toPpq;
    }
    const auto host = getHostInfo();
    const auto midiFile = sh812::seq::renderMidiFile (pattern, settings, getExportChord(), fromPpq, toPpq,
                                                      host.bpm, host.timeSigNum, host.timeSigDen, sectionMap.load());

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SH-812");
    dir.createDirectory();
    auto file = dir.getChildFile (juce::File::createLegalFileName (fileName));
    file.deleteFile();

    juce::FileOutputStream out (file);
    if (! out.openedOk() || ! midiFile.writeTo (out, 1))
        return {};
    out.flush();
    return file;
}

void Sh812Processor::sequencerExported()
{
    if (effectiveSeqMode() == 0)
    {
        bypassedByExport = true;   // redan av (t.ex. andra dragningen i rad) – behåll det vi minns
        return;
    }

    const int mode = (int) params.seqMode->load();
    modeBeforeExport = mode;
    polyBeforeExport = params.polyOn->load() > 0.5f;

    for (auto* id : { sh812::pid::seqMode, sh812::pid::polyOn })
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
    bypassedByExport = true;
}

void Sh812Processor::reenableSequencer()
{
    if (polyBeforeExport)
    {
        if (auto* p = apvts.getParameter (sh812::pid::polyOn))
            p->setValueNotifyingHost (1.0f);
        if (auto* p = apvts.getParameter (sh812::pid::seqMode))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, 2, modeBeforeExport)));
    }
    else if (auto* p = apvts.getParameter (sh812::pid::seqMode))
    {
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (1, 2, modeBeforeExport)));
    }
    bypassedByExport = false;
}

//==============================================================================
void Sh812Processor::notePressed (int note)
{
    if (physical.count == 0)
        latched.count = 0;   // nytt ackord ersätter det gamla

    // Ta bort dublett, lägg sist.
    int w = 0;
    for (int i = 0; i < physical.count; ++i)
        if (physical.notes[(size_t) i] != note)
            physical.notes[(size_t) w++] = physical.notes[(size_t) i];
    physical.count = w;
    if (physical.count < sh812::seq::maxHeld)
        physical.notes[(size_t) physical.count++] = note;

    latched = physical;
    if (bypassedByExport && effectiveSeqMode() == 0)
        return;   // klippet spelar: minns ackordet som drogs, inte klippets toner
    exportCount = physical.count;
    for (int i = 0; i < physical.count; ++i)
        exportNotes[(size_t) i] = physical.notes[(size_t) i];
}

void Sh812Processor::noteReleased (int note)
{
    int w = 0;
    for (int i = 0; i < physical.count; ++i)
        if (physical.notes[(size_t) i] != note)
            physical.notes[(size_t) w++] = physical.notes[(size_t) i];
    physical.count = w;
}

void Sh812Processor::flushSequencer (juce::MidiBuffer& toEngine, juce::MidiBuffer& toOut)
{
    outEvents.clear();
    noteStream.flushAll (0.0, outEvents);
    for (const auto& o : outEvents)
    {
        const auto m = juce::MidiMessage::noteOff (1, o.note);
        toEngine.addEvent (m, 0);
        toOut.addEvent (m, 0);
    }
}

void Sh812Processor::runSequencer (int numSamples, juce::MidiBuffer& toEngine, juce::MidiBuffer& toOut)
{
    const double ppqPerSample = hostBpm / 60.0 / sampleRate;
    const bool latch = params.seqLatch->load() > 0.5f;
    double start = 0.0;
    bool run = false, continuous = false;

    if (hostPlaying && hostPpq.hasValue())
    {
        start = *hostPpq;
        // Hopp i transporten (loop, flytt av spelhuvudet) -> släpp klingande toner.
        // En liten skillnad är ett tempobyte mitt i blocket, inget hopp: då spelas glappet ikapp.
        const double jump = start - expectedNextPpq;
        if (! hostWasPlaying || jump > 0.1 || jump < -0.02)
            flushSequencer (toEngine, toOut);
        else
            continuous = true;
        freeRunning = false;
        run = true;
    }
    else
    {
        if (hostWasPlaying)
            flushSequencer (toEngine, toOut);

        // Ingen transport: kör på egen klocka så länge tangenter hålls ner.
        if (physical.count > 0)
        {
            if (! freeRunning)
            {
                freeRunning = true;
                freePpq = 0.0;
                flushSequencer (toEngine, toOut);
            }
            start = freePpq;
            run = true;
        }
        else if (freeRunning)
        {
            freeRunning = false;
        }
    }
    hostWasPlaying = hostPlaying && hostPpq.hasValue();

    if (! run)
    {
        // Låt redan startade toner få sitt slut även när klockan står.
        flushSequencer (toEngine, toOut);
        currentStep = -1;
        currentPpq = -1.0;
        return;
    }

    const double end = start + numSamples * ppqPerSample;
    // Generera kant i kant med förra blocket: värdens position kan avrunda en aning olika från block
    // till block, och ett slag precis på gränsen får varken spelas två gånger eller tappas.
    // Vid start och hopp: ett sampel tillbaka, för DAW:en kan rapportera en position en hårsmån efter slaget.
    const double genStart = continuous ? expectedNextPpq : freeRunning ? start : start - ppqPerSample;
    expectedNextPpq = continuous ? juce::jmax (end, genStart) : end;
    if (freeRunning)
        freePpq = end;

    auto settings = currentSeqSettings();
    // Provspelning utan transport: ingen låtform, annars är det tyst i flera takter (introt).
    if (freeRunning)
        settings.arrForm = ijoli::arr::off;
    const sh812::seq::Chord& chord = physical.count > 0 ? physical
                                   : ((latch && hostPlaying) ? latched : sh812::seq::Chord {});

    genEvents.clear();
    outEvents.clear();
    sh812::seq::generate (pattern, settings, chord, genStart, end, genEvents);
    for (const auto& e : genEvents)
    {
        noteStream.flushUntil (e.ppqOn, outEvents);
        noteStream.add (e, outEvents);
    }
    noteStream.flushUntil (end, outEvents);

    for (const auto& o : outEvents)
    {
        const int offset = juce::jlimit (0, numSamples - 1, (int) std::floor ((o.ppq - start) / ppqPerSample));
        const auto m = o.isOn ? juce::MidiMessage::noteOn (1, o.note, o.velocity) : juce::MidiMessage::noteOff (1, o.note);
        toEngine.addEvent (m, offset);
        toOut.addEvent (m, offset);
    }

    currentStep = (int64_t) std::floor (start / settings.stepPpq);
    currentPpq = start;
}

//==============================================================================
void Sh812Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const ijoli::license::Silence whenEnded { licence, buffer, midi };
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    bypassed = false;

    // Lägg till toner från GUI-klaviaturen.
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    // Transport och tempo från DAW:en.
    hostPlaying = false;
    hostPpq = {};
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ijoli::host::position (*ph))
        {
            hostPlaying = pos->getIsPlaying();
            hostPpq = pos->getPpqPosition();
            hostBpm = pos->getBpm().orFallback (hostBpm);
            if (auto loop = pos->getLoopPoints(); loop.hasValue() && loop->ppqEnd > loop->ppqStart)
            {
                hostLoopStart = loop->ppqStart;
                hostLoopEnd = loop->ppqEnd;
                hostHasLoop = true;
            }
            if (auto ts = pos->getTimeSignature())
            {
                hostTsNum = juce::jmax (1, ts->numerator);
                hostTsDen = juce::jmax (1, ts->denominator);
            }
        }
    }
    hostBpm = juce::jlimit (1.0, 999.0, hostBpm);
    hostBpmAtomic = hostBpm;

    const int seqMode = effectiveSeqMode();
    engineMidi.clear();
    seqOutMidi.clear();

    if (seqMode != lastSeqMode)
    {
        // Byte av läge: släpp allt så att inga toner hänger kvar.
        flushSequencer (engineMidi, seqOutMidi);
        engineMidi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        freeRunning = false;
        hostWasPlaying = false;
        lastSeqMode = seqMode;
    }

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            notePressed (m.getNoteNumber());
            if (seqMode == 0)
                engineMidi.addEvent (m, meta.samplePosition);
        }
        else if (m.isNoteOff())
        {
            noteReleased (m.getNoteNumber());
            if (seqMode == 0)
                engineMidi.addEvent (m, meta.samplePosition);
        }
        else
        {
            engineMidi.addEvent (m, meta.samplePosition);
            if (m.isAllNotesOff() || m.isAllSoundOff())   // panik: även arpen och sekvensen ska tystna
            {
                physical = {};
                if (m.isAllSoundOff()) latched = {};
                flushSequencer (engineMidi, seqOutMidi);
            }
        }
    }

    if (seqMode != 0)
        runSequencer (numSamples, engineMidi, seqOutMidi);
    else
    {
        currentStep = -1;
        currentPpq = -1.0;
    }

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (params.master->load(), -60.0f));
    const int chorusMode = (int) params.chorus->load();
    // Synkat delay: notvärdet i låtens tempo. Ryms det inte (mycket långsamma tempon) halveras det tills det gör det.
    float delayTime = params.delayTime->load();
    if (const int sync = (int) params.delaySync->load(); sync > 0)
    {
        delayTime = (float) (sh812::delaySyncPpq (sync) * 60.0 / hostBpm);
        while (delayTime > sh812::dsp::StereoDelay::maxSeconds)
            delayTime *= 0.5f;
    }
    engine.setTransport (hostBpm, hostPlaying && hostPpq.hasValue() ? *hostPpq : -1.0);
    const float delayFb = params.delayFb->load();
    const float delayMix = params.delayMix->load();
    const float reverbMix = params.reverbMix->load();

    for (int offset = 0; offset < numSamples; offset += workSize)
    {
        const int n = std::min (workSize, numSamples - offset);
        work.clear (0, n);
        float* l = work.getWritePointer (0);
        float* r = work.getWritePointer (1);

        engine.process (l, r, n, engineMidi, offset, params);
        chorus.process (l, r, n, chorusMode);
        delay.process (l, r, n, delayTime, delayFb, delayMix);
        reverb.process (l, r, n, reverbMix);

        for (int i = 0; i < n; ++i)
        {
            const float g = masterGain.getNextValue();
            l[i] = sh812::dsp::softClip (dcL.process (l[i]) * g);
            r[i] = sh812::dsp::softClip (dcR.process (r[i]) * g);
        }

        if (numChannels == 1)
        {
            auto* out = buffer.getWritePointer (0, offset);
            for (int i = 0; i < n; ++i)
                out[i] = 0.5f * (l[i] + r[i]);
        }
        else if (numChannels >= 2)
        {
            buffer.copyFrom (0, offset, work, 0, 0, n);
            buffer.copyFrom (1, offset, work, 1, 0, n);
            for (int ch = 2; ch < numChannels; ++ch)
                buffer.clear (ch, offset, n);
        }
    }

    activeVoices.store (engine.getActiveVoiceCount());

    // MIDI ut: sekvenserns toner (för DAW:ar som kan spela in MIDI från instrument).
    midi.clear();
    const bool midiOut = seqMode != 0 && params.seqMidiOut->load() > 0.5f;
    if (midiOut)
    {
        midi.swapWith (seqOutMidi);
        for (const auto meta : midi)
            if (const auto m = meta.getMessage(); m.isNoteOnOrOff())
                sentOut[(size_t) m.getNoteNumber()] = m.isNoteOn();
    }
    else if (lastMidiOut)
        releaseSentNotes (midi);   // stängdes av medan toner klingade: släpp dem, annars hänger de i det andra instrumentet
    lastMidiOut = midiOut;
}

void Sh812Processor::releaseSentNotes (juce::MidiBuffer& out)
{
    for (int n = 0; n < 128; ++n)
        if (std::exchange (sentOut[(size_t) n], false))
            out.addEvent (juce::MidiMessage::noteOff (1, n), 0);
}

// Förbikopplad i DAW:en: tyst utåt.
void Sh812Processor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Fortsätt lyssna i tysthet: hållna toner stämmer när synten slås på igen.
    const bool first = ! bypassed;
    processBlock (buffer, midi);
    bypassed = true;
    buffer.clear();
    midi.clear();
    if (first)
        releaseSentNotes (midi);
}

juce::AudioProcessorEditor* Sh812Processor::createEditor()
{
    return new Sh812Editor (*this);
}

//==============================================================================
int Sh812Processor::getNumPrograms()
{
    return (int) sh812::getFactoryPresets().size();
}

void Sh812Processor::setCurrentProgram (int index)
{
    const auto& presets = sh812::getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    currentProgram = index;
    sh812::applyPreset (apvts, presets[(size_t) index], pattern);
    bypassedByExport = false;
    modeBeforeExport = 2;
    polyBeforeExport = false;
    userPresetName = {};
    ++programChangeCounter;
}

const juce::String Sh812Processor::getProgramName (int index)
{
    const auto& presets = sh812::getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : juce::String();
}

void Sh812Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("version", SH812_VERSION, nullptr);
    state.setProperty ("userPreset", userPresetName, nullptr);
    state.setProperty ("sectionMap", sectionMap.load(), nullptr);
    state.setProperty ("exported", bypassedByExport.load(), nullptr);   // så att Re-enable finns kvar när projektet öppnas igen
    state.setProperty ("exportedMode", modeBeforeExport, nullptr);
    state.setProperty ("exportedPoly", polyBeforeExport, nullptr);
    const auto chord = getExportChord();   // tonen eller ackordet som MIDI-dragningen använder
    juce::StringArray chordNotes;
    for (int i = 0; i < chord.count; ++i)
        chordNotes.add (juce::String (chord.notes[(size_t) i]));
    state.setProperty ("exportedChord", chordNotes.joinIntoString (" "), nullptr);
    state.removeChild (state.getChildWithName ("Pattern"), nullptr);
    state.appendChild (pattern.toTree(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Sh812Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = ijoli::host::readState (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            userPresetName = tree.getProperty ("userPreset", juce::String()).toString();
            sectionMap = (bool) tree.getProperty ("sectionMap", false);
            bypassedByExport = (bool) tree.getProperty ("exported", false);
            modeBeforeExport = juce::jlimit (0, 2, (int) tree.getProperty ("exportedMode", 2));
            polyBeforeExport = (bool) tree.getProperty ("exportedPoly", false);
            const auto chordNotes = juce::StringArray::fromTokens (tree.getProperty ("exportedChord").toString(), false);
            const int count = juce::jmin (sh812::seq::maxHeld, chordNotes.size());
            for (int i = 0; i < count; ++i)
                exportNotes[(size_t) i] = juce::jlimit (0, 127, chordNotes[i].getIntValue());
            if (count > 0)
                exportCount = count;
            const auto patternTree = tree.getChildWithName ("Pattern");
            if (patternTree.isValid())
                pattern.fromTree (patternTree);
            else
                pattern.setDefault();
            tree.removeChild (patternTree, nullptr);
            apvts.replaceState (tree);
            ++programChangeCounter;
        }
    }
}

//==============================================================================
namespace
{
    juce::File& userPresetFolderOverride()
    {
        static juce::File folder;
        return folder;
    }
}

juce::File Sh812Processor::getUserPresetFolder()
{
    if (userPresetFolderOverride() != juce::File())
        return userPresetFolderOverride();
    const auto docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    return ijoli::brand::dataFolder (docs).getChildFile ("SH-812").getChildFile ("Presets");
}

void Sh812Processor::setUserPresetFolder (const juce::File& folder)
{
    userPresetFolderOverride() = folder;
}

juce::Array<juce::File> Sh812Processor::getUserPresetFiles()
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false,
                                                       "*" + userPresetExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
    });
    return files;
}

juce::File Sh812Processor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty())
        return {};

    auto folder = getUserPresetFolder();
    if (! folder.createDirectory())
        return {};

    // Samma format som projektets sparade läge, utan exportinställningar.
    juce::ValueTree preset ("SH812Preset");
    preset.setProperty ("name", rawName.trim(), nullptr);
    preset.setProperty ("version", SH812_VERSION, nullptr);
    for (auto* p : getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            juce::ValueTree param ("PARAM");
            param.setProperty ("id", rp->getParameterID(), nullptr);
            float value = rp->convertFrom0to1 (rp->getValue());
            if (bypassedByExport && effectiveSeqMode() == 0)   // avstängd bara för att klippet spelar: spara mönstret påslaget
            {
                if (rp->getParameterID() == sh812::pid::seqMode) value = (float) modeBeforeExport;
                if (rp->getParameterID() == sh812::pid::polyOn)  value = polyBeforeExport ? 1.0f : 0.0f;
            }
            param.setProperty ("value", value, nullptr);
            preset.appendChild (param, nullptr);
        }
    }
    preset.appendChild (pattern.toTree(), nullptr);

    auto file = folder.getChildFile (name + userPresetExtension);
    auto xml = preset.createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return {};

    userPresetName = rawName.trim();
    ++programChangeCounter;
    return file;
}

bool Sh812Processor::loadUserPreset (const juce::File& file)
{
    auto xml = ijoli::host::readXml (file);
    if (xml == nullptr || ! xml->hasTagName ("SH812Preset"))
        return false;

    const auto preset = juce::ValueTree::fromXml (*xml);
    for (auto* p : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr)
            continue;
        // Parametrar som saknas (äldre preset) får sitt standardvärde.
        const auto param = preset.getChildWithProperty ("id", rp->getParameterID());
        const float value = param.isValid() ? rp->convertTo0to1 ((float) param.getProperty ("value"))
                                            : rp->getDefaultValue();
        rp->setValueNotifyingHost (value);
    }

    const auto patternTree = preset.getChildWithName ("Pattern");
    if (patternTree.isValid())
        pattern.fromTree (patternTree);
    else
        pattern.setDefault();

    // Namnet kan ha tecken som inte går i filnamn. Är filen omdöpt eller kopierad gäller filens namn.
    const auto stored = preset.getProperty ("name").toString();
    userPresetName = juce::File::createLegalFileName (stored) == file.getFileNameWithoutExtension() ? stored : file.getFileNameWithoutExtension();
    bypassedByExport = false;
    modeBeforeExport = 2;
    polyBeforeExport = false;
    ++programChangeCounter;
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Sh812Processor();
}
