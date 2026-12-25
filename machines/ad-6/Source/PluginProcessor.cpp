#include "PluginProcessor.h"
#include "host/HostTime.h"
#include "host/SafeState.h"
#include "brand/Brand.h"
#include "PluginEditor.h"

using namespace ad6;

juce::AudioProcessor::BusesProperties Ad6Processor::makeBuses()
{
    {
        // Main (stereo mix) + en stereoutgång per ljud. Ett ljud går till sin egen utgång när "Out" = Own
        // och värden har aktiverat utgången; annars till Main.
        auto b = juce::AudioProcessor::BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
        for (const auto& info : voiceInfo)
            b = b.withOutput (info.shortName, juce::AudioChannelSet::stereo(), true);
        return b;
    }
}

Ad6Processor::Ad6Processor()
    : AudioProcessor (makeBuses()),
      // Tillståndets typnamn "AD6" får aldrig ändras (sparade projekt).
      apvts (*this, nullptr, "AD6", createParameterLayout())
{
    params.bind (apvts);
    events.reserve (512);
    hits.reserve (512);
    lookup.reserve (64);
}

Ad6Processor::~Ad6Processor()
{
    for (auto& l : liveSamples)
        l.store (nullptr);
}

void Ad6Processor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    uint32_t seed = 0x51A66u;
    for (int v = 0; v < dsp::numVoices; ++v)
        voices[(size_t) v].prepare ((dsp::VoiceType) v, (float) sr, seed += 0x9E3779B9u);
    rumble.prepare ((float) sr);
    masterGain.reset (sr, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (params.master->load(), -60.0f));
    reset();
}

void Ad6Processor::reset()
{
    for (auto& v : voices)
        v.reset();
    rumble.reset();
    activeLocks.fill ({});
    hostWasPlaying = false;
    currentPpq = -1.0;
}

bool Ad6Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
    {
        const auto& set = layouts.outputBuses.getReference (i);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo())
            return false;
    }
    return layouts.inputBuses.isEmpty();
}

seq::Settings Ad6Processor::currentSettings() const
{
    seq::Settings s;
    s.stepPpq = rateToPpq ((int) params.rate->load());
    s.swing = params.swing->load();
    s.humanize = params.humanize->load();
    s.evolve = params.evolve->load();
    s.fills = params.fills->load();
    s.phraseBars = phraseBars ((int) params.phrase->load());
    s.barPpq = hostTsNum.load() * 4.0 / juce::jmax (1, hostTsDen.load());
    // Låtform: live räknas den från DAW:ns markörer (utan markörer: från takt 1, utan slut).
    s.arrForm = (int) params.arrForm->load();
    s.arrStart = hostHasLoop.load() ? hostLoopStart.load() : 0.0;
    s.arrEnd = hostHasLoop.load() ? hostLoopEnd.load() : 0.0;
    for (size_t i = 0; i < bank.slot.size(); ++i)
        s.slots[i] = &bank.slot[i];
    s.chainLen = bank.chainLen.load();
    s.chainBars = bank.chainBars.load();
    for (size_t i = 0; i < s.chain.size(); ++i)
        s.chain[i] = bank.chain[i].load();
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        s.length[(size_t) v] = (int) params.voice[(size_t) v].len->load();
        s.enabled[(size_t) v] = params.voice[(size_t) v].seq->load() > 0.5f;
    }
    return s;
}

Ad6Processor::HostInfo Ad6Processor::getHostInfo() const
{
    HostInfo h;
    h.hasLoop = hostHasLoop.load();
    h.loopStart = hostLoopStart.load();
    h.loopEnd = hostLoopEnd.load();
    h.timeSigNum = hostTsNum.load();
    h.timeSigDen = hostTsDen.load();
    h.bpm = hostBpm.load();
    return h;
}

void Ad6Processor::audition (int voice, float velocity)
{
    if (juce::isPositiveAndBelow (voice, dsp::numVoices))
        pendingAudition[(size_t) voice] = velocity;
}

// MIDI utifrån: när ljudet dragits till DAW:en (sekvensern avstängd för det) följer mönstrets parameterlås ändå med,
// så att klippet låter som sekvensern gjorde. Slaget paras ihop med närmaste steg i mönstret.
seq::LockSet Ad6Processor::locksForMidi (int v, double ppq)
{
    auto s = currentSettings();
    if (s.enabled[(size_t) v] && ! isResting())
        return {};
    s.enabled.fill (true);
    s.arrForm = 0;
    s.fills = s.evolve = 0.0f;
    lookup.clear();
    seq::generate (getPattern(), s, ppq - 0.04, ppq + 0.04, 1u << v, lookup);
    const seq::Hit* best = nullptr;
    for (const auto& h : lookup)
        if (best == nullptr || std::abs (h.ppq - ppq) < std::abs (best->ppq - ppq))
            best = &h;
    return best != nullptr ? best->locks : seq::LockSet {};
}

void Ad6Processor::triggerVoice (int v, float velocity, const seq::LockSet& locks)
{
    if (params.voice[(size_t) v].mute->load() > 0.5f)
        return;
    activeLocks[(size_t) v] = locks;
    auto vp = params.voiceParams (v);
    locks.apply (vp);
    voices[(size_t) v].trigger (velocity, vp);
    if (v == dsp::closedHat)
        voices[(size_t) dsp::openHat].choke();   // stängd hihat stryper den öppna
    if (v == dsp::kick)
        rumble.kick (voices[(size_t) v].hitLevel(), 15.0 / hostBpm.load(), (int) params.rate->load() == 2 ? params.swing->load() : 0.0f);
    hitCounter[(size_t) v].fetch_add (1);
}

juce::File Ad6Processor::writeMidiExport (double fromPpq, double toPpq, uint32_t voiceMask, const juce::String& fileName, bool oneTrack) const
{
    const auto host = getHostInfo();
    auto settings = currentSettings();
    // Låtformen sträcks över det dragna området. Dras bara en bit av låten mellan DAW:ens markörer följer den låtens form, som i uppspelningen.
    if (settings.arrEnd <= settings.arrStart || fromPpq < settings.arrStart - 1.0e-6 || toPpq > settings.arrEnd + 1.0e-6)
    {
        settings.arrStart = fromPpq;
        settings.arrEnd = toPpq;
    }
    const auto midi = seq::renderMidiFile (bank.slot[(size_t) getSelectedSlot()], settings, fromPpq, toPpq, voiceMask,
                                           host.bpm, host.timeSigNum, host.timeSigDen, oneTrack, sectionMap.load());
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("AD-6");
    dir.createDirectory();
    auto file = dir.getChildFile (juce::File::createLegalFileName (fileName));
    file.deleteFile();
    juce::FileOutputStream out (file);
    if (! out.openedOk() || ! midi.writeTo (out, 1))
        return {};
    out.flush();
    return file;
}

void Ad6Processor::setCurrentProgram (int index)
{
    const auto& kits = getKits();
    if (! juce::isPositiveAndBelow (index, (int) kits.size()))
        return;
    currentProgram = index;
    applyKit (apvts, kits[(size_t) index], bank);
    userKitName = {};
    ++programChangeCounter;
}

const juce::String Ad6Processor::getProgramName (int index)
{
    const auto& kits = getKits();
    return juce::isPositiveAndBelow (index, (int) kits.size()) ? kits[(size_t) index].name : juce::String();
}

void Ad6Processor::reroll()
{
    const auto seed = (uint32_t) juce::Random::getSystemRandom().nextInt (0x7FFFFFFF) | 1u;
    for (auto& p : bank.slot)
        p.seed = seed;
    ++programChangeCounter;
}

void Ad6Processor::voicesExported (uint32_t voiceMask)
{
    for (int v = 0; v < dsp::numVoices; ++v)
        if ((voiceMask & (1u << v)) != 0)
            if (auto* p = apvts.getParameter (pid::id (v, pid::sSeq)))
                p->setValueNotifyingHost (0.0f);
}

//==============================================================================
void Ad6Processor::installSample (int v, SamplePtr data)
{
    if (! juce::isPositiveAndBelow (v, dsp::numVoices))
        return;
    {
        const juce::ScopedLock sl (sampleLock);
        auto old = std::move (samples[(size_t) v]);
        samples[(size_t) v] = std::move (data);
        liveSamples[(size_t) v].store (samples[(size_t) v] != nullptr ? &samples[(size_t) v]->buffer : nullptr,
                                      std::memory_order_release);
        // Det gamla kan fortfarande läsas av ett pågående block – frigörs först när två block till är klara.
        if (old != nullptr)
            retired.push_back ({ std::move (old), blocksDone.load() });
    }
    ++sampleChangeCounter;
    collectGarbage();
}

void Ad6Processor::collectGarbage()
{
    const juce::ScopedLock sl (sampleLock);
    const auto done = blocksDone.load();
    retired.erase (std::remove_if (retired.begin(), retired.end(), [done] (const Retired& r) { return done >= r.stamp + 2; }),
                   retired.end());
}

bool Ad6Processor::loadSample (int v, const juce::File& file, juce::String& error)
{
    auto s = loadSampleFile (file, error);
    if (s == nullptr)
        return false;
    installSample (v, std::move (s));
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return true;
}

void Ad6Processor::clearSample (int v)
{
    installSample (v, nullptr);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

SamplePtr Ad6Processor::getSample (int v) const
{
    const juce::ScopedLock sl (sampleLock);
    return juce::isPositiveAndBelow (v, dsp::numVoices) ? samples[(size_t) v] : nullptr;
}

//==============================================================================
void Ad6Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const ijoli::license::Silence whenEnded { licence, buffer, midi };
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    events.clear();

    // Transport från DAW:en.
    bool playing = false, recording = false;
    juce::Optional<double> ppq;
    double bpm = hostBpm.load();
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ijoli::host::position (*ph))
        {
            playing = pos->getIsPlaying();
            recording = pos->getIsRecording();
            ppq = pos->getPpqPosition();
            bpm = pos->getBpm().orFallback (bpm);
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
    bpm = juce::jlimit (1.0, 999.0, bpm);
    hostBpm = bpm;

    // MIDI First: spelar klippet ett ljud som sekvensern också spelar vilar hela sekvensern från den takten och framåt,
    // så att det inte låter dubbelt. Före klippet spelar den som vanligt, varje gång. Ljud som är avstängda i sekvensern
    // (enskilt dragna) krockar inte. Under inspelning börjar vilan inte: då är det tangenter (AU berättar inte om inspelning).
    // Släpper när en uppspelning gått förbi klippets plats utan noter. Kollas även vid start: alla DAW:ar kör inte block i stopp.
    const auto settings = currentSettings();
    if (! playing || ! hostWasPlaying)
    {
        if (passedClip && ! clipHeard) resting = false;
        passedClip = clipHeard = false;
    }
    if (playing && ppq.hasValue() && params.midiFirst->load() > 0.5f)
    {
        for (const auto meta : midi)
            if (const auto m = meta.getMessage(); m.isNoteOn())
                for (int v = 0; v < dsp::numVoices; ++v)
                    if (voiceInfo[(size_t) v].midiNote == m.getNoteNumber() && params.voice[(size_t) v].seq->load() > 0.5f
                        && (resting.load() || ! recording))
                    {
                        const double at = *ppq + meta.samplePosition * bpm / 60.0 / sampleRate;
                        const double bar = std::floor (at / settings.barPpq + 1.0e-6) * settings.barPpq;
                        restFrom = resting.load() ? juce::jmin (restFrom, bar) : bar;
                        resting = clipHeard = true;
                    }
        if (resting.load() && *ppq >= restFrom) passedClip = true;
    }

    // Sekvensern.
    if (playing && ppq.hasValue())
    {
        const double ppqPerSample = bpm / 60.0 / sampleRate;
        const double start = *ppq;
        const double end = start + numSamples * ppqPerSample;
        const bool continuous = hostWasPlaying && std::abs (start - expectedNextPpq) < 1.0e-3;
        // Kant i kant med förra blocket: ett slag precis på gränsen spelas varken dubbelt eller tappas.
        // Vid start och hopp: ett sampel tillbaka, för DAW:en kan rapportera en position en hårsmån efter slaget.
        const double genStart = continuous ? expectedNextPpq : start - ppqPerSample;
        expectedNextPpq = end;

        hits.clear();
        seq::generate (getPattern(), settings, genStart, end, 0xFFFFFFFFu, hits);
        if (isResting())   // slagen som hör till takterna före klippet är kvar, även de som ligger mellan stegen
            hits.erase (std::remove_if (hits.begin(), hits.end(), [this] (const seq::Hit& h)
                                        { return (h.grid > -1.0e17 ? h.grid : h.ppq) >= restFrom - 1.0e-6; }), hits.end());
        for (const auto& h : hits)
            events.push_back ({ juce::jlimit (0, numSamples - 1, (int) std::floor ((h.ppq - start) / ppqPerSample)),
                                h.voice, h.velocity, h.locks });
        currentPpq = start;
    }
    else
    {
        currentPpq = -1.0;
    }
    hostWasPlaying = playing;

    // MIDI in: GM-trumnoterna spelar ljuden.
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isControllerOfType (1)) { modWheel = (float) m.getControllerValue() / 127.0f; continue; }
        if (! m.isNoteOn())
            continue;
        for (int v = 0; v < dsp::numVoices; ++v)
            if (voiceInfo[(size_t) v].midiNote == m.getNoteNumber())
                events.push_back ({ meta.samplePosition, v, m.getFloatVelocity(),
                                    playing && ppq.hasValue() ? locksForMidi (v, *ppq + meta.samplePosition * bpm / 60.0 / sampleRate)
                                                              : seq::LockSet {} });
    }
    midi.clear();

    // Klick i GUI:t.
    for (int v = 0; v < dsp::numVoices; ++v)
        if (const float a = pendingAudition[(size_t) v].exchange (0.0f); a > 0.0f)
            events.push_back ({ 0, v, a, {} });

    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.sample < b.sample; });

    // Parametrar en gång per block.
    std::array<dsp::VoiceParams, dsp::numVoices> vp;
    std::array<float*, dsp::numVoices * 2> dest {};
    float* mainL = buffer.getWritePointer (0);
    float* mainR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : mainL;
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        vp[(size_t) v] = params.voiceParams (v);
        voices[(size_t) v].setSample (liveSamples[(size_t) v].load (std::memory_order_acquire));
        activeLocks[(size_t) v].apply (vp[(size_t) v]);   // låsta värden ligger kvar tills ljudet slår igen
        voices[(size_t) v].setup (vp[(size_t) v]);

        // Egen utgång om ljudet ställts på "Own" och värden har den aktiv, annars Main.
        float* l = mainL;
        float* r = mainR;
        if (params.voice[(size_t) v].out->load() > 0.5f)
        {
            auto bus = getBusBuffer (buffer, false, v + 1);
            if (bus.getNumChannels() >= 2)
            {
                l = bus.getWritePointer (0);
                r = bus.getWritePointer (1);
            }
        }
        dest[(size_t) (2 * v)] = l;
        dest[(size_t) (2 * v + 1)] = r;
    }

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (params.master->load(), -60.0f));

    dsp::RumbleParams rp;
    // Modulationshjulet drar upp rumble från ratten mot max (hjulet nere = exakt rattens värde).
    modWheelSmoothed += (modWheel - modWheelSmoothed) * 0.35f;
    if (modWheelSmoothed < 1.0e-4f && modWheel == 0.0f) modWheelSmoothed = 0.0f;
    {
        const float base = params.rumbleAmt->load();
        rp.amount = base + (1.0f - base) * modWheelSmoothed;
    }
    rp.decay = params.rumbleDecay->load();
    rp.tone = params.rumbleTone->load();
    rp.drive = params.rumbleDrive->load();
    rp.duck = params.rumbleDuck->load();

    std::array<float, dsp::numVoices> panL {}, panR {};
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        const float a = (vp[(size_t) v].pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        panL[(size_t) v] = std::cos (a) * 1.41421356f;
        panR[(size_t) v] = std::sin (a) * 1.41421356f;
    }

    size_t next = 0;
    for (int i = 0; i < numSamples; ++i)
    {
        while (next < events.size() && events[next].sample <= i)
        {
            triggerVoice (events[next].voice, events[next].velocity, events[next].locks);
            ++next;
        }
        const float g = masterGain.getNextValue();
        float kickDry = 0.0f;
        for (int v = 0; v < dsp::numVoices; ++v)
        {
            auto& voice = voices[(size_t) v];
            if (! voice.isActive())
                continue;
            const float raw = voice.process();
            if (v == dsp::kick)
                kickDry = raw;
            const float x = raw * g;
            dest[(size_t) (2 * v)][i] += x * panL[(size_t) v];
            dest[(size_t) (2 * v + 1)][i] += x * panR[(size_t) v];
        }
        // Mullret följer kickens utgång (Main eller kickens egen).
        const auto& k = voices[(size_t) dsp::kick];
        const auto r = rumble.process (kickDry, rp, k.isActive(), k.oscPhase(), k.oscHz());
        dest[0][i] += r.l * g;
        dest[1][i] += r.r * g;
    }

    // Mjuk begränsning så att inget klipper hårt.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            d[i] = std::tanh (d[i]) * 0.98f;   // aldrig över 0,98
    }
    blocksDone.fetch_add (1, std::memory_order_release);
}

juce::AudioProcessorEditor* Ad6Processor::createEditor()
{
    return new Ad6Editor (*this);
}

juce::ValueTree Ad6Processor::samplesToTree() const
{
    juce::ValueTree st ("Samples");
    const juce::ScopedLock sl (sampleLock);
    for (int v = 0; v < dsp::numVoices; ++v)
        if (samples[(size_t) v] != nullptr)
            st.appendChild (sampleToTree (*samples[(size_t) v], v), nullptr);
    return st;
}

void Ad6Processor::samplesFromTree (const juce::ValueTree& st)
{
    std::array<SamplePtr, dsp::numVoices> loaded {};
    for (const auto& c : st)
    {
        const int v = c.getProperty ("voice", -1);
        if (juce::isPositiveAndBelow (v, dsp::numVoices))
            loaded[(size_t) v] = sampleFromTree (c);
    }
    for (int v = 0; v < dsp::numVoices; ++v)
        if (loaded[(size_t) v] != getSample (v))
            installSample (v, loaded[(size_t) v]);
}

//==============================================================================
// Egna kit
namespace
{
    juce::File& userKitFolderOverride()
    {
        static juce::File folder;
        return folder;
    }

    // Hör till användarens mixer och pågående arbete, inte till kitet.
    bool keptOutsideKit (const juce::String& id) { return id.endsWith (pid::sOut) || id.endsWith (pid::sSeq) || id == pid::midiFirst; }
}

juce::File Ad6Processor::getUserKitFolder()
{
    if (userKitFolderOverride() != juce::File())
        return userKitFolderOverride();
    return ijoli::brand::dataFolder (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory))
               .getChildFile ("AD-6").getChildFile ("Kits");
}

void Ad6Processor::setUserKitFolder (const juce::File& folder) { userKitFolderOverride() = folder; }

juce::Array<juce::File> Ad6Processor::getUserKitFiles()
{
    auto files = getUserKitFolder().findChildFiles (juce::File::findFiles, false, "*" + userKitExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
    });
    return files;
}

juce::File Ad6Processor::saveUserKit (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    const auto folder = getUserKitFolder();
    if (name.isEmpty() || ! folder.createDirectory())
        return {};
    juce::ValueTree kit ("AD6Kit");
    kit.setProperty ("name", rawName.trim(), nullptr);
    kit.setProperty ("version", AD6_VERSION, nullptr);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p); rp != nullptr && ! keptOutsideKit (rp->getParameterID()))
        {
            juce::ValueTree t ("PARAM");
            t.setProperty ("id", rp->getParameterID(), nullptr);
            t.setProperty ("value", rp->convertFrom0to1 (rp->getValue()), nullptr);
            kit.appendChild (t, nullptr);
        }
    kit.appendChild (bank.slot[0].toTree(), nullptr);
    kit.appendChild (bank.toTree(), nullptr);
    kit.appendChild (samplesToTree(), nullptr);

    const auto file = folder.getChildFile (name + userKitExtension);
    const auto xml = kit.createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return {};
    userKitName = rawName.trim();
    ++programChangeCounter;
    return file;
}

bool Ad6Processor::loadUserKit (const juce::File& file)
{
    const auto xml = ijoli::host::readXml (file);
    if (xml == nullptr || ! xml->hasTagName ("AD6Kit"))
        return false;
    const auto kit = juce::ValueTree::fromXml (*xml);
    for (auto* p : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr || rp->getParameterID().endsWith (pid::sOut) || rp->getParameterID() == pid::midiFirst)
            continue;
        const auto t = kit.getChildWithProperty ("id", rp->getParameterID());   // saknas (äldre kit) = standardvärde
        rp->setValueNotifyingHost (t.isValid() ? rp->convertTo0to1 ((float) t.getProperty ("value")) : rp->getDefaultValue());
    }
    bank.slot[0].fromTree (kit.getChildWithName ("Pattern"));
    bank.fromTree (kit.getChildWithName ("Bank"));
    samplesFromTree (kit.getChildWithName ("Samples"));
    userKitName = kit.getProperty ("name", file.getFileNameWithoutExtension()).toString();
    ++programChangeCounter;
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return true;
}

void Ad6Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version", AD6_VERSION, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.removeChild (state.getChildWithName ("Pattern"), nullptr);
    state.appendChild (bank.slot[0].toTree(), nullptr);
    state.removeChild (state.getChildWithName ("Bank"), nullptr);
    state.appendChild (bank.toTree(), nullptr);
    state.setProperty ("userKit", userKitName, nullptr);
    state.setProperty ("sectionMap", sectionMap.load(), nullptr);
    // Sample-lagren: sökväg + inbäddad ljuddata (projektet fungerar på en annan dator).
    state.removeChild (state.getChildWithName ("Samples"), nullptr);
    state.appendChild (samplesToTree(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Ad6Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = ijoli::host::readState (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            const auto pt = tree.getChildWithName ("Pattern");
            if (pt.isValid())
                bank.slot[0].fromTree (pt);
            tree.removeChild (pt, nullptr);
            const auto bt = tree.getChildWithName ("Bank");
            bank.fromTree (bt);
            tree.removeChild (bt, nullptr);
            userKitName = tree.getProperty ("userKit", "").toString();
            sectionMap = (bool) tree.getProperty ("sectionMap", false);
            resting = false;   // sparas inte: klippet hörs direkt igen, och ett kopierat instrument utan klipp ska spela
            // Projekt från före v1.3: MIDI First av, så att de låter precis som när de sparades.
            if (! tree.getChildWithProperty ("id", pid::midiFirst).isValid())
            {
                juce::ValueTree t ("PARAM");
                t.setProperty ("id", pid::midiFirst, nullptr);
                t.setProperty ("value", 0.0f, nullptr);
                tree.appendChild (t, nullptr);
            }
            // Samples: saknas noden (äldre projekt) = inga samples.
            const auto st = tree.getChildWithName ("Samples");
            samplesFromTree (st);
            tree.removeChild (st, nullptr);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
            ++programChangeCounter;
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Ad6Processor();
}
