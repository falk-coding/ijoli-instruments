#include "SynthEngine.h"

namespace sh812::dsp
{
namespace
{
    // Panoreringsposition per röst (sprids över stereofältet med "Spread").
    constexpr float voicePans[SynthEngine::maxVoices] { -0.8f, 0.8f, -0.4f, 0.4f, -1.0f, 1.0f, -0.2f, 0.2f };
    constexpr int controlChunk = 64;

    float lfoShape (int wave, float ph, float sampleHold) noexcept
    {
        switch (wave)
        {
            case 0:  return std::sin (twoPi * ph);
            case 1:  return 1.0f - 4.0f * std::abs (ph - 0.5f);
            case 2:  return 2.0f * ph - 1.0f;
            case 3:  return ph < 0.5f ? 1.0f : -1.0f;
            default: return sampleHold;
        }
    }

    float cycleRandom (int64_t cycle) noexcept      // -1..1, samma varv ger alltid samma värde
    {
        auto x = (uint64_t) cycle * 0x9E3779B97F4A7C15ull + 0x5348ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return (float) ((double) ((x ^ (x >> 31)) >> 11) * 0x1.0p-52 - 1.0);
    }
}

//==============================================================================
void Voice::prepare (float sr, uint32_t seed)
{
    sampleRate = sr;
    rng.seed (seed);
    modRng.seed (seed ^ 0xA5A5F00Du);
    reset();
}

void Voice::reset()
{
    ampEnv.reset();
    filterEnv.reset();
    ladder.reset();
    polivoks.reset();
    feedbackState = 0.0f;
    held = false;
    driftValue1 = driftValue2 = driftValue3 = 0.0f;
    driftTarget1 = driftTarget2 = driftTarget3 = driftCutoff = 0.0f;
}

void Voice::start (int newNote, float newVelocity, float startPitch, bool retrigger, bool glideFromPrevious)
{
    if (! isActive())
    {
        // Fritt löpande oscillatorer med slumpad fas, som en analog synth.
        for (size_t u = 0; u < osc1.size(); ++u)
        {
            osc1[u].phase = rng.unipolar();
            osc2[u].phase = rng.unipolar();
            osc3[u].phase = rng.unipolar();
        }
        sub.phase = osc1[0].phase * 0.5f;
        subh1.phase = rng.unipolar();
        subh2.phase = rng.unipolar();
        subh3.phase = rng.unipolar();
        ladder.reset();
        polivoks.reset();
        feedbackState = 0.0f;
        driftCutoff = rng.bipolar();
        touchValue = touchTarget;
        wheelValue = -1.0f;      // hoppar till hjulets läge vid första samplet
    }

    randomValue = modRng.bipolar();
    note = newNote;
    velocity = newVelocity;
    targetPitch = (float) newNote;
    pitch = (glideFromPrevious && startPitch >= 0.0f) ? startPitch : targetPitch;
    held = true;

    if (retrigger)
    {
        ampEnv.noteOn();
        filterEnv.noteOn();
        lfoFade = 0.0f;
    }
}

void Voice::glideTo (int newNote)
{
    note = newNote;
    targetPitch = (float) newNote;
    held = true;
}

void Voice::release()
{
    held = false;
    ampEnv.noteOff();
    filterEnv.noteOff();
}

void Voice::kill()
{
    reset();
}

void Voice::render (float* left2x, float* right2x, int numSamples, const BlockParams& bp,
                    const float* lfo, const float* cutoffHz, float pitchBendSemis, float modWheel,
                    const ModMatrix& matrix, const float* lfo2)
{
    if (! isActive())
        return;

    const float fs2 = sampleRate * 2.0f;
    const float glideCoef = bp.glideSeconds > 0.002f ? std::exp (-3.0f / (bp.glideSeconds * sampleRate)) : 0.0f;
    const float fadeInc = bp.lfoFadeSeconds > 0.002f ? 1.0f / (bp.lfoFadeSeconds * sampleRate) : 1.0f;
    const float driftCents = bp.drift * 0.12f;      // upp till ±12 cent
    const float driftSmooth = 1.0f - std::exp (-1.0f / (0.25f * sampleRate));
    const float vibratoDepth = bp.lfoPitch + modWheel * 0.5f;
    const float ampScale = 1.0f - bp.ampVel + bp.ampVel * velocity;
    const float preGain = 1.0f + bp.drive * 4.0f;
    const float postGain = 1.0f / (1.0f + bp.drive * 1.8f);
    const float cutoffLimit = std::min (fs2 * 0.45f, 24000.0f);
    const float piOverFs2 = juce::MathConstants<float>::pi / fs2;

    const int stacks = std::clamp (bp.unison, 1, 4);
    const float stackNorm = 1.0f / std::sqrt ((float) stacks);
    const float fbGain = bp.feedback * 1.6f;
    const bool useWarmth = bp.warmth > 0.001f;
    const float warmGain = 1.0f + bp.warmth * 3.0f;
    const float warmBias = 0.25f * bp.warmth;
    const float warmBiasOut = softClip (warmBias);
    const float warmNorm = 1.0f / (1.0f + bp.warmth * 1.2f);

    const float p = std::clamp (pan * bp.spread, -1.0f, 1.0f);
    const float angle = (p + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    float gainL = std::cos (angle) * 1.41421356f;
    float gainR = std::sin (angle) * 1.41421356f;

    // Matrisen: källor och mål som små tabeller. Med alla platser på Off körs exakt samma kod som före v2.1.
    const bool useMatrix = matrix.count > 0;
    float src[(size_t) ModSource::count] {};
    float dst[(size_t) ModDest::count] {};
    float resonance = bp.resonance, resonanceK = bp.resonanceK, fbNow = fbGain, noiseLevel = bp.mixNoise;
    bool modulatesPan = false;
    const float modSmooth = 1.0f - std::exp (-1.0f / (0.01f * sampleRate));
    if (useMatrix)
    {
        if (wheelValue < 0.0f)
            wheelValue = modWheel;
        src[(size_t) ModSource::velocity] = velocity;
        src[(size_t) ModSource::key] = std::clamp ((float) (note - 60) / 24.0f, -1.0f, 1.0f);
        src[(size_t) ModSource::random] = randomValue;
        for (int m = 0; m < matrix.count; ++m)
            modulatesPan = modulatesPan || matrix.slots[(size_t) m].dst == (int) ModDest::pan;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        // Långsam drift: nya mål några gånger per sekund.
        if (--driftCounter <= 0)
        {
            driftCounter = (int) (sampleRate * (0.15f + 0.2f * rng.unipolar()));
            driftTarget1 = rng.bipolar();
            driftTarget2 = rng.bipolar();
            driftTarget3 = rng.bipolar();
        }
        driftValue1 += (driftTarget1 - driftValue1) * driftSmooth;
        driftValue2 += (driftTarget2 - driftValue2) * driftSmooth;
        driftValue3 += (driftTarget3 - driftValue3) * driftSmooth;

        pitch = targetPitch + (pitch - targetPitch) * glideCoef;
        lfoFade = std::min (1.0f, lfoFade + fadeInc);

        const float l = lfo[i] * lfoFade;
        const float fe = filterEnv.process();
        const float ae = ampEnv.process();

        if (useMatrix)
        {
            touchValue += (touchTarget - touchValue) * modSmooth;
            wheelValue += (modWheel - wheelValue) * modSmooth;
            src[(size_t) ModSource::lfo1] = l;
            src[(size_t) ModSource::lfo2] = lfo2[i];
            src[(size_t) ModSource::filterEnv] = fe;
            src[(size_t) ModSource::wheel] = wheelValue;
            src[(size_t) ModSource::touch] = touchValue;
            std::fill (std::begin (dst), std::end (dst), 0.0f);
            for (int m = 0; m < matrix.count; ++m)
                dst[(size_t) matrix.slots[(size_t) m].dst] += src[(size_t) matrix.slots[(size_t) m].src] * matrix.slots[(size_t) m].amount;

            resonance = std::clamp (bp.resonance + dst[(size_t) ModDest::reso], 0.0f, 1.0f);
            resonanceK = 4.15f * resonance;
            fbNow = 1.6f * std::clamp (bp.feedback + dst[(size_t) ModDest::feedback], 0.0f, 1.0f);
            noiseLevel = std::clamp (bp.mixNoise + dst[(size_t) ModDest::noise], 0.0f, 1.0f);
            if (modulatesPan)
            {
                const float a = (std::clamp (p + dst[(size_t) ModDest::pan], -1.0f, 1.0f) + 1.0f)
                              * juce::MathConstants<float>::pi * 0.25f;
                gainL = std::cos (a) * 1.41421356f;
                gainR = std::sin (a) * 1.41421356f;
            }
        }

        const float base = dst[(size_t) ModDest::pitch] + pitch + pitchBendSemis + l * vibratoDepth;

        const float n1 = base + bp.osc1Octave * 12.0f + driftValue1 * driftCents;
        const float n2 = base + bp.osc2Semi + bp.osc2Fine * 0.01f + driftValue2 * driftCents + dst[(size_t) ModDest::osc2];
        const float n3 = base + bp.osc3Semi + bp.osc3Fine * 0.01f + driftValue3 * driftCents + dst[(size_t) ModDest::osc3];

        const float dt1 = std::min (midiToHz (n1) / fs2, 0.45f);
        const float dt2 = std::min (midiToHz (n2) / fs2, 0.45f);
        const float dt3 = (bp.mix3 > 0.0f || bp.mixSubh3 > 0.0f) ? std::min (midiToHz (n3) / fs2, 0.45f) : 0.0f;

        const float pwMod = l * bp.lfoPW * 0.45f + dst[(size_t) ModDest::pw];
        const float pw1 = std::clamp (bp.osc1PW + pwMod, 0.05f, 0.95f);
        const float pw2 = std::clamp (bp.osc2PW + pwMod, 0.05f, 0.95f);
        const float pw3 = std::clamp (bp.osc3PW + pwMod, 0.05f, 0.95f);

        const float octaves = bp.envAmount * 7.0f * fe
                            + bp.keyTrack * (pitch - 60.0f) * (1.0f / 12.0f)
                            + bp.filterVel * (velocity - 1.0f) * 3.0f
                            + l * bp.lfoFilter * 3.0f
                            + dst[(size_t) ModDest::cutoff]
                            + driftCutoff * bp.drift * 0.1f;

        const float fc = std::clamp (cutoffHz[i] * std::exp2 (octaves), 15.0f, cutoffLimit);
        const float g = std::tan (fc * piOverFs2);
        const float gain = ae * ampScale * std::clamp (1.0f + dst[(size_t) ModDest::volume], 0.0f, 2.0f);

        // Två delsampel i 2x-takt: oscillatorer, filter, feedback och mättning.
        for (int sub2 = 0; sub2 < 2; ++sub2)
        {
            float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
            for (int u = 0; u < stacks; ++u)
            {
                const float r = bp.uniRatios[(size_t) u];
                s1 += osc1[(size_t) u].process (bp.osc1Wave, std::min (dt1 * r, 0.45f), pw1);
                // Osc 2 får stackarna i omvänd ordning -> mindre fasning mellan oscillatorerna.
                s2 += osc2[(size_t) u].process (bp.osc2Wave, std::min (dt2 * bp.uniRatios[(size_t) (stacks - 1 - u)], 0.45f), pw2);
                if (bp.mix3 > 0.0f)
                    s3 += osc3[(size_t) u].process (bp.osc3Wave, std::min (dt3 * r, 0.45f), pw3);
            }
            s1 *= stackNorm;
            s2 *= stackNorm;
            s3 *= stackNorm;

            const float subOsc = sub.process (Oscillator::square, dt1 * 0.5f, 0.5f);
            const float noise = rng.bipolar();

            // Undertoner: delad frekvens, följer oscillatorns tonhöjd, drift och glid exakt.
            float subh = 0.0f;
            if (bp.mixSubh1 > 0.0f)
                subh += subh1.process (bp.osc1Wave, dt1 / (float) bp.subDiv1, pw1) * bp.mixSubh1;
            if (bp.mixSubh2 > 0.0f)
                subh += subh2.process (bp.osc2Wave, dt2 / (float) bp.subDiv2, pw2) * bp.mixSubh2;
            if (bp.mixSubh3 > 0.0f)
                subh += subh3.process (bp.osc3Wave, dt3 / (float) bp.subDiv3, pw3) * bp.mixSubh3;

            const float mixed = (s1 * bp.mix1 + s2 * bp.mix2 + s3 * bp.mix3 + subOsc * bp.mixSub + subh
                                 + noise * noiseLevel * 0.7f) * 0.5f;

            // Moog-loopen: filterutgången tillbaka in i filtret.
            const float x = mixed * preGain + feedbackState * fbNow;

            float y = bp.filterType == 0 ? ladder.process (x, g, resonanceK)
                                         : polivoks.process (x, g, resonance, bp.filterType == 2);
            y *= postGain;

            if (useWarmth)
                y = (softClip (y * warmGain + warmBias) - warmBiasOut) * warmNorm;

            feedbackState = y;

            const float out = y * gain;
            left2x[2 * i + sub2] += out * gainL;
            right2x[2 * i + sub2] += out * gainR;
        }

        if (! ampEnv.isActive())
        {
            filterEnv.reset();
            held = false;
            break;
        }
    }
}

//==============================================================================
void SynthEngine::prepare (double sr, int)
{
    sampleRate = (float) sr;
    uint32_t seed = 0x1234567u;
    for (auto& v : voices)
        v.prepare (sampleRate, seed += 0x9E3779B9u);

    lfoRng.seed (0xC0FFEEu);
    decimatorL.reset();
    decimatorR.reset();
    cutoffSmoothed.reset (sr, 0.02);
    freshCutoff = true;   // första blocket: hoppa direkt till rattens läge
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices)
        v.reset();
    decimatorL.reset();
    decimatorR.reset();

    stackSize = 0;
    sustainPedal = false;
    sustained.fill (false);
    keyDown.fill (false);
    pitchBend = 0.0f;
    modWheel = 0.0f;
    lfoPhase = 0.0f;
    lfo2Phase = 0.0f;
    lfo2Cycle = 0;
    channelTouch = 0.0f;
    polyTouch.fill (0.0f);
    updateTouch();
    lastPitch = -1.0f;
}

int SynthEngine::getActiveVoiceCount() const noexcept
{
    int n = 0;
    for (auto& v : voices)
        n += v.isActive() ? 1 : 0;
    return n;
}

void SynthEngine::updateBlockParams (const ParamPointers& p)
{
    bp.osc1Wave = (int) p.osc1Wave->load();
    bp.osc1Octave = p.osc1Octave->load();
    bp.osc1PW = p.osc1PW->load();
    bp.osc2Wave = (int) p.osc2Wave->load();
    bp.osc2Semi = p.osc2Semi->load();
    bp.osc2Fine = p.osc2Fine->load();
    bp.osc2PW = p.osc2PW->load();
    bp.osc3PW = p.osc3PW->load();
    bp.mix1 = p.mixOsc1->load();
    bp.mix2 = p.mixOsc2->load();
    bp.mixSub = p.mixSub->load();
    bp.mixNoise = p.mixNoise->load();
    bp.subDiv1 = juce::jlimit (1, 16, (int) p.osc1SubDiv->load());
    bp.subDiv2 = juce::jlimit (1, 16, (int) p.osc2SubDiv->load());
    bp.mixSubh1 = p.mixSubh1->load();
    bp.mixSubh2 = p.mixSubh2->load();
    bp.subDiv3 = juce::jlimit (1, 16, (int) p.osc3SubDiv->load());
    bp.mixSubh3 = p.mixSubh3->load();

    // Resonans 0..1 -> k 0..4.15 (självsvänger längst upp).
    bp.resonanceK = 4.15f * p.resonance->load();
    bp.resonance = p.resonance->load();

    bp.osc3Wave = (int) p.osc3Wave->load();
    bp.osc3Semi = p.osc3Semi->load();
    bp.osc3Fine = p.osc3Fine->load();
    bp.mix3 = p.mixOsc3->load();
    bp.filterType = juce::jlimit (0, 2, (int) p.filterType->load());
    bp.feedback = p.feedback->load();
    bp.warmth = p.warmth->load();
    bp.unison = juce::jlimit (1, 4, (int) p.unison->load());
    {
        // Unison: stackarna sprids symmetriskt, upp till ±25 cent.
        const float cents = p.uniDetune->load() * 25.0f;
        for (int u = 0; u < 4; ++u)
        {
            const float pos = bp.unison > 1 ? ((float) u / (float) (bp.unison - 1)) * 2.0f - 1.0f : 0.0f;
            bp.uniRatios[(size_t) u] = std::exp2 (pos * cents / 1200.0f);
        }
    }
    bp.drive = p.drive->load();
    bp.envAmount = p.filterEnv->load();
    bp.keyTrack = p.keyTrack->load();
    bp.filterVel = p.filterVel->load();

    bp.lfoPitch = p.lfoPitch->load();
    bp.lfoFilter = p.lfoFilter->load();
    bp.lfoPW = p.lfoPW->load();
    bp.lfoFadeSeconds = p.lfoFade->load();
    bp.ampVel = p.ampVel->load();
    bp.drift = p.drift->load();
    bp.spread = p.spread->load();
    bp.glideSeconds = p.glide->load();
    bp.bendRange = p.bendRange->load();

    lfoWave = (int) p.lfoWave->load();
    lfoRate = p.lfoRate->load();
    lfo2Wave = (int) p.lfo2Wave->load();
    lfo2Rate = p.lfo2Rate->load();
    lfo2Sync = (int) p.lfo2Sync->load();
    if (lfo2Sync > 0)
        lfo2Rate = (float) (hostBpm / 60.0 / lfoSyncPpq (lfo2Sync));

    // Matrisen: bara platser som faktiskt gör något, med mängden omräknad till målets enhet.
    matrix.count = 0;
    for (const auto& m : p.mod)
    {
        const int source = juce::jlimit (0, (int) ModSource::count - 1, (int) m.src->load());
        const int dest = juce::jlimit (0, (int) ModDest::count - 1, (int) m.dst->load());
        const float amount = m.amt->load();
        if (source == 0 || dest == 0 || std::abs (amount) < 0.001f)
            continue;
        float scaled = amount;
        switch ((ModDest) dest)
        {
            case ModDest::pitch: case ModDest::osc2: case ModDest::osc3:
                scaled = amount * std::abs (amount) * 24.0f; break;      // fint vibrato nära mitten, två oktaver längst ut
            case ModDest::cutoff: scaled = amount * 5.0f; break;         // oktaver
            case ModDest::pw:     scaled = amount * 0.45f; break;
            default: break;
        }
        matrix.slots[(size_t) matrix.count++] = { source, dest, scaled };
    }

    if (std::exchange (freshCutoff, false))
        cutoffSmoothed.setCurrentAndTargetValue (p.cutoff->load());
    cutoffSmoothed.setTargetValue (p.cutoff->load());

    const auto newMode = (Mode) juce::jlimit (0, 2, (int) p.voiceMode->load());
    if (newMode != mode)
    {
        allNotesOff (false);
        mode = newMode;
    }

    for (auto& v : voices)
    {
        v.ampEnv.setParameters (sampleRate, p.aAttack->load(), p.aDecay->load(), p.aSustain->load(), p.aRelease->load());
        v.filterEnv.setParameters (sampleRate, p.fAttack->load(), p.fDecay->load(), p.fSustain->load(), p.fRelease->load());
    }
}

void SynthEngine::process (float* left, float* right, int numSamples, const juce::MidiBuffer& midi,
                           int midiOffset, const ParamPointers& params)
{
    updateBlockParams (params);

    // Synkad LFO 2 låses till låtens position en gång per block när transporten rullar.
    if (hostPpq >= 0.0 && lfo2Sync > 0)
    {
        const double turns = hostPpq / lfoSyncPpq (lfo2Sync);
        lfo2Cycle = (int64_t) std::floor (turns);
        lfo2Phase = juce::jlimit (0.0f, 0.999999f, (float) (turns - std::floor (turns)));
    }
    hostPpq = -1.0;

    int pos = 0;
    const int end = midiOffset + numSamples;

    for (auto it = midi.findNextSamplePosition (midiOffset); it != midi.cend(); ++it)
    {
        const auto meta = *it;
        if (meta.samplePosition >= end)
            break;

        const int eventPos = juce::jlimit (0, numSamples, meta.samplePosition - midiOffset);
        if (eventPos > pos)
        {
            renderSegment (left, right, pos, eventPos - pos);
            pos = eventPos;
        }
        handleMidi (meta.getMessage());
    }

    if (pos < numSamples)
        renderSegment (left, right, pos, numSamples - pos);
}

void SynthEngine::renderSegment (float* left, float* right, int start, int numSamples)
{
    float lfo[controlChunk];
    float lfo2[controlChunk];
    float cutoff[controlChunk];
    const float bendSemis = pitchBend * bp.bendRange;

    while (numSamples > 0)
    {
        const int n = std::min (numSamples, controlChunk);
        const float inc = lfoRate / sampleRate;
        const float inc2 = std::min (0.5f, lfo2Rate / sampleRate);

        for (int i = 0; i < n; ++i)
        {
            lfo[i] = lfoShape (lfoWave, lfoPhase, lfoSH);

            lfoPhase += inc;
            if (lfoPhase >= 1.0f)
            {
                lfoPhase -= 1.0f;
                lfoSH = lfoRng.bipolar();
            }

            lfo2[i] = lfoShape (lfo2Wave, lfo2Phase, cycleRandom (lfo2Cycle));
            lfo2Phase += inc2;
            if (lfo2Phase >= 1.0f)
            {
                lfo2Phase -= 1.0f;
                ++lfo2Cycle;
            }

            cutoff[i] = cutoffSmoothed.getNextValue();
        }

        // Rösterna renderas i 2x-takt och decimeras sedan (mindre aliasing, varmare drive/filter).
        float l2[controlChunk * 2], r2[controlChunk * 2], dl[controlChunk], dr[controlChunk];
        std::fill (l2, l2 + 2 * n, 0.0f);
        std::fill (r2, r2 + 2 * n, 0.0f);
        for (auto& v : voices)
            v.render (l2, r2, n, bp, lfo, cutoff, bendSemis, modWheel, matrix, lfo2);
        decimatorL.process (l2, dl, n);
        decimatorR.process (r2, dr, n);
        for (int i = 0; i < n; ++i)
        {
            left[start + i] += dl[i];
            right[start + i] += dr[i];
        }

        start += n;
        numSamples -= n;
    }
}

//==============================================================================
void SynthEngine::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        pitchBend = juce::jlimit (-1.0f, 1.0f, (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isControllerOfType (1))
        modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isChannelPressure())
    {
        channelTouch = (float) m.getChannelPressureValue() / 127.0f;
        updateTouch();
    }
    else if (m.isAftertouch())
    {
        polyTouch[(size_t) m.getNoteNumber()] = (float) m.getAfterTouchValue() / 127.0f;
        updateTouch();
    }
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        for (int n = 0; n < 128; ++n)
        {
            if (sustained[(size_t) n])
            {
                sustained[(size_t) n] = false;
                if (! keyDown[(size_t) n])
                    releaseNote (n);
            }
        }
    }
    else if (m.isAllNotesOff())
        allNotesOff (false);
    else if (m.isAllSoundOff())
        allNotesOff (true);
    else if (m.isResetAllControllers())
    {
        pitchBend = 0.0f;
        modWheel = 0.0f;
        channelTouch = 0.0f;
        polyTouch.fill (0.0f);
        updateTouch();
    }
}

void SynthEngine::updateTouch()
{
    for (auto& v : voices)
        v.setTouch (std::max (channelTouch, polyTouch[(size_t) juce::jlimit (0, 127, v.getNote())]));
}

Voice* SynthEngine::findVoiceFor (int note)
{
    // 1. Samma ton spelas redan -> återanvänd.
    for (auto& v : voices)
        if (v.isActive() && v.getNote() == note)
            return &v;

    // 2. Ledig röst (den som varit tyst längst).
    Voice* best = nullptr;
    for (auto& v : voices)
        if (! v.isActive() && (best == nullptr || v.getAge() < best->getAge()))
            best = &v;
    if (best != nullptr)
        return best;

    // 3. Släppt röst med lägst nivå.
    for (auto& v : voices)
        if (! v.isHeld() && (best == nullptr || v.getLevel() < best->getLevel()))
            best = &v;
    if (best != nullptr)
        return best;

    // 4. Äldsta nedtryckta rösten.
    for (auto& v : voices)
        if (best == nullptr || v.getAge() < best->getAge())
            best = &v;
    return best;
}

void SynthEngine::noteOn (int note, float velocity)
{
    keyDown[(size_t) note] = true;
    sustained[(size_t) note] = false;
    polyTouch[(size_t) note] = 0.0f;
    const bool glideOn = bp.glideSeconds > 0.002f;

    if (mode == Mode::poly)
    {
        auto* v = findVoiceFor (note);
        const auto index = (size_t) (v - voices.data());
        v->setPan (voicePans[index]);
        v->setTouch (channelTouch);
        v->start (note, velocity, lastPitch, true, glideOn);
        v->setAge (++voiceCounter);
        lastPitch = (float) note;
        return;
    }

    // Mono / Legato: en röst och en tonstack (senast nedtryckta har prioritet).
    removeFromStack (note);
    if (stackSize < (int) noteStack.size())
    {
        noteStack[(size_t) stackSize] = note;
        noteVelocity[(size_t) stackSize] = velocity;
        ++stackSize;
    }

    auto& v = voices[0];
    v.setPan (0.0f);
    v.setTouch (channelTouch);
    const bool otherNotesHeld = stackSize > 1 || (v.isActive() && v.isHeld());

    if (mode == Mode::legato && otherNotesHeld && v.isActive())
        v.glideTo (note);
    else
        v.start (note, velocity, v.isActive() ? v.getCurrentPitch() : lastPitch, true, glideOn && (v.isActive() || lastPitch >= 0.0f));

    v.setAge (++voiceCounter);
    lastPitch = (float) note;
}

void SynthEngine::noteOff (int note)
{
    keyDown[(size_t) note] = false;

    if (sustainPedal)
    {
        sustained[(size_t) note] = true;
        // I monoläge ska tonen ändå lämna stacken så att äldre toner kan ta över.
        if (mode != Mode::poly)
            removeFromStack (note);
        return;
    }

    releaseNote (note);
}

void SynthEngine::releaseNote (int note)
{
    if (mode == Mode::poly)
    {
        for (auto& v : voices)
            if (v.isActive() && v.isHeld() && v.getNote() == note)
                v.release();
        return;
    }

    removeFromStack (note);
    auto& v = voices[0];

    if (v.getNote() != note)
        return;

    if (stackSize > 0)
    {
        // Gå tillbaka till föregående nedtryckta ton utan att trigga om.
        const int previous = noteStack[(size_t) (stackSize - 1)];
        v.glideTo (previous);
        lastPitch = (float) previous;
    }
    else
    {
        v.release();
    }
}

void SynthEngine::removeFromStack (int note)
{
    int w = 0;
    for (int r = 0; r < stackSize; ++r)
    {
        if (noteStack[(size_t) r] != note)
        {
            noteStack[(size_t) w] = noteStack[(size_t) r];
            noteVelocity[(size_t) w] = noteVelocity[(size_t) r];
            ++w;
        }
    }
    stackSize = w;
}

void SynthEngine::allNotesOff (bool hard)
{
    for (auto& v : voices)
    {
        if (hard)
            v.kill();
        else
            v.release();
    }

    stackSize = 0;
    sustained.fill (false);
    keyDown.fill (false);
}
} // namespace sh812::dsp
