#include "PluginEditor.h"
#include <BinaryData.h>

using namespace ad6;

namespace ad6::ui
{
namespace
{
    void markDirty (Ad6Processor& p)
    {
        p.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    }

    juce::String formatBar (double ppq, double barPpq)
    {
        const double b = ppq / barPpq + 1.0;
        return std::abs (b - std::round (b)) < 0.01 ? juce::String (juce::roundToInt (b)) : juce::String (b, 2);
    }

    void invalidateBackground (juce::Component& c)
    {
        if (auto* e = c.findParentComponentOfClass<Ad6Editor>()) e->invalidateBackground();
    }

    juce::String voiceTitle (int v)
    {
        return juce::String::fromUTF8 (voiceInfo[(size_t) v].titleUtf8);
    }
}

//==============================================================================
VoiceStrip::VoiceStrip (Ad6Processor& p, int v) : processor (p), voice (v)
{
    const auto& info = voiceInfo[(size_t) v];
    auto add = [this] (std::vector<std::unique_ptr<Control>>& list, const char* suffix, const juce::String& label, bool choice = false)
    {
        list.push_back (std::make_unique<Control> (processor.apvts, pid::id (voice, suffix), label, colours::accent2, choice));
        addAndMakeVisible (*list.back());
    };
    add (controls, pid::sTune, "Tune");
    add (controls, pid::sDecay, "Decay");
    add (controls, pid::sTone, info.toneLabel);
    add (controls, pid::sSnap, info.snapLabel);
    add (controls, pid::sDrive, "Drive");
    add (controls, pid::sLevel, "Level");
    add (controls, pid::sCutoff, "Cutoff");
    add (controls, pid::sReso, "Reso");
    add (controls, pid::sPan, "Pan");
    add (controls, pid::sOut, "Out", true);

    // Sample-sidan: Blend, S.Tune, S.Start, S.Decay + Level och Out (samma parametrar som på den analoga sidan).
    add (sampleControls, pid::sBlend, "Blend");
    add (sampleControls, pid::sSTune, "S.Tune");
    add (sampleControls, pid::sSStart, "S.Start");
    add (sampleControls, pid::sSDecay, "S.Decay");
    add (sharedControls, pid::sLevel, "Level");
    add (sharedControls, pid::sOut, "Out", true);

    for (auto* b : { &analogTab, &sampleTab })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1000 + v);
        addAndMakeVisible (*b);
    }
    analogTab.setTooltip ("The analog engine");
    sampleTab.setTooltip ("The sample layer: drop a WAV/AIFF/FLAC on the strip");
    analogTab.onClick = [this] { if (analogTab.getToggleState()) showSamplePage (false); };
    sampleTab.onClick = [this] { if (sampleTab.getToggleState()) showSamplePage (true); };
    showSamplePage (false);
}

float VoiceStrip::param (const char* suffix) const
{
    return processor.apvts.getRawParameterValue (pid::id (voice, suffix))->load();
}

void VoiceStrip::showSamplePage (bool sample)
{
    samplePage = sample;
    analogTab.setToggleState (! sample, juce::dontSendNotification);
    sampleTab.setToggleState (sample, juce::dontSendNotification);
    for (auto& c : controls) c->setVisible (! sample);
    for (auto& c : sampleControls) c->setVisible (sample);
    for (auto& c : sharedControls) c->setVisible (sample);
    setTooltip (sample
        ? juce::String ("Drop a WAV/AIFF/FLAC here or click the box. Right-click: load/remove. Blend 0 = analog only, 1 = sample only.")
        : juce::String ("Click the title to audition. Drop an audio file to add a sample layer."));
    resized();
    invalidateBackground (*this);   // andra rattar syns
}

void VoiceStrip::paint (juce::Graphics& g)
{
    // Fickan i plåten ligger i bakgrunden. Här: rubrik och lampor.
    const auto lamp = lampCentre();
    ijoli::look::drawLamp (g, lamp, 4.4f, flash);
    // Liten lampa till vänster om slaglampan: sample laddat (tänd = hörs, Blend > 0).
    if (shownSample != nullptr)
        ijoli::look::drawLamp (g, lamp.translated (-16.0f, 0.0f), 2.8f, lastBlend > 0.0f ? 1.0f : 0.0f);

    const juce::Rectangle<int> head (10, 10, getWidth() - (shownSample != nullptr ? 50 : 34), 20);
    if (g.clipRegionIntersects (head))
    {
        const auto title = voiceTitle (voice);
        float size = 12.0f;
        while (size > 8.0f && juce::GlyphArrangement::getStringWidth (headFont (size), title) > (float) head.getWidth())
            size -= 0.5f;
        g.setFont (headFont (size));
        g.setColour (colours::text);
        g.drawText (title, head, juce::Justification::centredLeft, false);
    }

    if (samplePage)
        drawSampleBox (g, sampleBox.toFloat());

    if (dragOver)
    {
        g.setColour (colours::lampAmber.withAlpha (0.12f));
        g.fillRect (getLocalBounds().reduced (2));
        g.setColour (colours::lampAmber.withAlpha (0.8f));
        g.drawRect (getLocalBounds().reduced (2), 2);
    }
}

void VoiceStrip::drawSampleBox (juce::Graphics& g, juce::Rectangle<float> box)
{
    const bool loaded = shownSample != nullptr;
    if (loaded) ijoli::look::drawGlass (g, box.reduced (2.5f), true);
    else        ijoli::look::drawRecess (g, box.reduced (1.0f), 4.0f, 0.14f, 0.4f);
    auto r = box.reduced (loaded ? 6.0f : 4.0f, loaded ? 5.0f : 3.0f);

    if (shownSample == nullptr)
    {
        juce::Path border;
        border.addRectangle (r.reduced (1.0f));
        const float dashes[] { 5.0f, 3.0f };
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, border, dashes, 2);
        g.setColour (colours::text.withAlpha (0.35f));
        g.fillPath (dashed);
        auto t = r.reduced (4.0f);
        g.setColour (colours::text.withAlpha (0.9f));
        g.setFont (panelFont (12.0f, false).withExtraKerningFactor (0.06f));
        g.drawFittedText ("DROP WAV,\nAIFF, FLAC", t.toNearestInt(), juce::Justification::centred, 2);
        return;
    }

    // Namn (och ×) överst.
    auto nameRow = r.removeFromTop (14.0f);
    g.setColour (colours::dispOn.withAlpha (0.8f));
    g.setFont (panelFont (14.0f, false));
    g.drawText (juce::String::fromUTF8 ("×"), removeBox.toFloat(), juce::Justification::centred);
    nameRow.removeFromRight (14.0f);
    g.setColour (colours::dispOn);
    g.setFont (panelFont (11.0f, false));
    g.drawText (shownSample->name, nameRow, juce::Justification::centredLeft, true);
    r.removeFromTop (2.0f);

    // Vågform (min/max per pixel), start och S.Decay-uttoning.
    const auto& d = shownSample->buffer.data;
    const int n = (int) d.size();
    const float mid = r.getCentreY(), half = r.getHeight() * 0.48f;
    const int w = juce::jmax (1, (int) r.getWidth());
    const float start = juce::jlimit (0.0f, 1.0f, lastStart);
    const float dec = juce::jlimit (0.0f, 1.0f, lastDecay);
    const float endFrac = dec >= 0.999f ? 1.0f : start + (1.0f - start) * dec * dec;
    g.setColour (colours::dispOn.withAlpha (0.2f));
    g.drawHorizontalLine ((int) mid, r.getX(), r.getRight());
    for (int x = 0; x < w; ++x)
    {
        const int a = (int) ((juce::int64) x * n / w), b = juce::jmax (a + 1, (int) ((juce::int64) (x + 1) * n / w));
        float lo = 0.0f, hi = 0.0f;
        for (int i = a; i < b && i < n; ++i)
        {
            lo = juce::jmin (lo, d[(size_t) i]);
            hi = juce::jmax (hi, d[(size_t) i]);
        }
        const float f = (float) x / (float) w;
        float alpha = (f < start || f > endFrac) ? 0.25f : 0.9f;
        if (f >= start && f <= endFrac && dec < 0.999f)
        {
            const float u = (f - start) / juce::jmax (1.0e-4f, endFrac - start);
            if (u > 0.6f) alpha = 0.25f + 0.65f * juce::square ((1.0f - u) / 0.4f);
        }
        g.setColour (colours::lampAmber.withAlpha (alpha));
        g.drawVerticalLine ((int) r.getX() + x, mid - hi * half, mid - lo * half + 1.0f);
    }
    g.setColour (colours::keyText.withAlpha (0.9f));
    const float sx = r.getX() + start * r.getWidth();
    g.drawLine (sx, r.getY(), sx, r.getBottom(), 1.2f);
}

void VoiceStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 4);
    r.removeFromTop (34);
    auto tabs = r.removeFromTop (20);
    analogTab.setBounds (tabs.removeFromLeft (tabs.getWidth() / 2).reduced (1, 0));
    sampleTab.setBounds (tabs.reduced (1, 0));
    r.removeFromTop (4);

    const int rowsN = 5;
    const int rowH = r.getHeight() / rowsN;
    const int w = r.getWidth() / 2;
    auto place = [&] (std::vector<std::unique_ptr<Control>>& list, int firstRow)
    {
        for (int i = 0; i < (int) list.size(); ++i)
            list[(size_t) i]->setBounds (r.getX() + (i % 2) * w, r.getY() + (firstRow + i / 2) * rowH, w, rowH);
    };
    place (controls, 0);
    // Sample-sidan: ruta för samplet (två rader), sample-rattarna, Level/Out.
    sampleBox = juce::Rectangle<int> (r.getX(), r.getY() + 2, r.getWidth(), 2 * rowH - 6);
    removeBox = juce::Rectangle<int> (sampleBox.getRight() - 18, sampleBox.getY() + 2, 16, 16);
    place (sampleControls, 2);
    place (sharedControls, 4);
}

void VoiceStrip::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showMenu();
        return;
    }
    if (e.y < 38)
    {
        processor.audition (voice);
        return;
    }
    if (samplePage && shownSample != nullptr && removeBox.expanded (2).contains (e.getPosition()))
        processor.clearSample (voice);
    else if (samplePage && sampleBox.contains (e.getPosition()))
        browse();
}

void VoiceStrip::showMenu()
{
    juce::PopupMenu m;
    m.addItem (1, juce::String::fromUTF8 ("Load sample\xe2\x80\xa6"));
    m.addItem (2, "Remove sample", shownSample != nullptr);
    m.addSeparator();
    m.addItem (3, "Show analog page", true, ! samplePage);
    m.addItem (4, "Show sample page", true, samplePage);
    juce::Component::SafePointer<VoiceStrip> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr) return;
        if (r == 1) safe->browse();
        if (r == 2) safe->processor.clearSample (safe->voice);
        if (r == 3) safe->showSamplePage (false);
        if (r == 4) safe->showSamplePage (true);
    });
}

void VoiceStrip::browse()
{
    chooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Choose sample \xe2\x80\x93 ") + voiceInfo[(size_t) voice].shortName,
                                                   juce::File(), supportedSampleWildcard());
    juce::Component::SafePointer<VoiceStrip> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe != nullptr && fc.getResult().existsAsFile())
                                  safe->loadFile (fc.getResult());
                          });
}

bool VoiceStrip::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isSupportedSampleFile (f))
            return true;
    return false;
}

void VoiceStrip::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (const auto& f : files)
        if (isSupportedSampleFile (f))
        {
            loadFile (juce::File (f));
            break;
        }
    repaint();
}

void VoiceStrip::loadFile (const juce::File& file)
{
    juce::String error;
    if (! processor.loadSample (voice, file, error))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "AD-6",
                                                file.getFileName() + ": " + error);
        return;
    }
    // Ett nytt sample ska höras direkt: Blend 0 -> 50 % (lager ovanpå det analoga).
    if (param (pid::sBlend) <= 0.0f)
        if (auto* prm = processor.apvts.getParameter (pid::id (voice, pid::sBlend)))
            prm->setValueNotifyingHost (0.5f);
    if (auto s = processor.getSample (voice); s != nullptr && s->truncated)
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "AD-6",
            "The sample was shortened to 10 seconds.");
    showSamplePage (true);
}

bool VoiceStrip::refresh()
{
    const float before = flash;
    if (const auto h = processor.getHitCounter (voice); h != lastHits)
    {
        lastHits = h;
        flash = 1.0f;
    }
    else if (flash > 0.0f)
        flash = flash < 0.04f ? 0.0f : flash * 0.74f;   // lampan svalnar
    const bool moving = ! juce::exactlyEqual (before, flash) || flash > 0.0f;
    if (moving)
        repaint (juce::Rectangle<float> (32.0f, 32.0f).withCentre (lampCentre()).getSmallestIntegerContainer());

    const int change = processor.sampleChangeCounter.load();
    const float st = param (pid::sSStart), dc = param (pid::sSDecay), bl = param (pid::sBlend);
    if (change != lastSampleChange)
    {
        lastSampleChange = change;
        shownSample = processor.getSample (voice);
        repaint();
    }
    if (! juce::exactlyEqual (st, lastStart) || ! juce::exactlyEqual (dc, lastDecay))
    {
        lastStart = st;
        lastDecay = dc;
        if (samplePage) repaint (sampleBox);
    }
    if ((bl > 0.0f) != (lastBlend > 0.0f) || lastBlend < 0.0f)
        repaint (getLocalBounds().removeFromTop (40));
    lastBlend = bl;
    return moving;
}

//==============================================================================
MidiDragSource::MidiDragSource (Ad6Processor& p, uint32_t m, Kind k) : processor (p), mask (m), kind (k)
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip (kind == Kind::clip   ? "Drag all sounds as one clip. Drop it on the AD-6 track. With MIDI first on, the sequencer rests while the clip plays."
              : kind == Kind::tracks ? "Drag all sounds as one track each. Drop them on an empty area, below your tracks. The sequencer then stops playing."
                                     : "Drag this sound to its own MIDI track. The sequencer then stops playing it.");
}

void MidiDragSource::paint (juce::Graphics& g)
{
    if (kind == Kind::voice)
    {
        // Knapp med pil: dra ljudet till ett eget spår.
        const auto k = getLocalBounds().toFloat().reduced (1.0f);
        ijoli::look::drawKey (g, k, hammer.key, dragging);
        const auto c = k.getCentre().translated (0.0f, dragging ? 0.6f : -1.0f);
        juce::Path arrow;
        arrow.startNewSubPath (c.x - 5.0f, c.y); arrow.lineTo (c.x + 4.5f, c.y);
        arrow.startNewSubPath (c.x + 1.0f, c.y - 3.2f); arrow.lineTo (c.x + 4.7f, c.y); arrow.lineTo (c.x + 1.0f, c.y + 3.2f);
        g.setColour (dragging ? colours::lampAmber : colours::keyText);
        g.strokePath (arrow, juce::PathStrokeType (1.3f));
        return;
    }

    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    ijoli::look::drawRecess (g, r, 4.0f, 0.16f, 0.5f);
    if (dragging)
    {
        g.setColour (colours::lampAmber.withAlpha (0.2f));
        g.fillRoundedRectangle (r, 4.0f);
    }
    juce::Path border;
    border.addRectangle (r.reduced (5.0f));
    const float dashes[] { 7.0f, 4.0f };
    juce::Path dashed;
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, border, dashes, 2);
    g.setColour (colours::text.withAlpha (0.45f));
    g.fillPath (dashed);

    const auto range = getRange ? getRange() : ExportRange {};
    const bool clip = kind == Kind::clip;
    auto t = r.reduced (8.0f, 6.0f);
    g.setColour (colours::text);
    g.setFont (panelFont (clip ? 15.0f : 12.0f).withExtraKerningFactor (clip ? 0.1f : 0.06f));
    g.drawText (juce::String::fromUTF8 ("\xe2\x87\xa2  ") + (clip ? "DRAG MIDI TO DAW" : "DRAG ONE TRACK PER SOUND"), t.removeFromTop (t.getHeight() * 0.52f), juce::Justification::centred);
    const bool resting = clip && processor.isResting();
    g.setColour (resting ? colours::lampAmber : colours::dimText);
    g.setFont (panelFont (11.5f, false));
    g.drawFittedText (resting ? juce::String ("MIDI on this track - the sequencer rests") : clip ? range.label : juce::String ("Drop on the empty area below your tracks"),
                      t.toNearestInt(), juce::Justification::centred, 1);
}

void MidiDragSource::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5 || ! getRange)
        return;
    dragging = true;
    repaint();

    const auto range = getRange();
    juce::String name = "AD-6";
    for (int v = 0; v < dsp::numVoices && mask != 0xFFFFFFFFu; ++v)
        if (mask == (1u << v))
            name << " " << voiceInfo[(size_t) v].shortName;
    if (kind == Kind::tracks)
        name << " (tracks)";
    name << " " << range.barsText << ".mid";

    const auto file = processor.writeMidiExport (range.from, range.to, mask, name, kind == Kind::clip);
    if (! file.existsAsFile())
    {
        dragging = false;
        repaint();
        return;
    }

    auto* proc = &processor;
    const auto m = mask;
    juce::Component::SafePointer<MidiDragSource> safe (this);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this, [proc, safe, m, oneClip = kind == Kind::clip]
    {
        // Släppt på vårt eget fönster = ångrat. Ett klipp till AD-6-spåret med MIDI First på: sekvensern vilar av sig själv när klippet spelar.
        const bool cancelled = safe != nullptr && safe->getTopLevelComponent()->getScreenBounds().contains (juce::Desktop::getMousePosition());
        if (! cancelled && ! (oneClip && proc->isMidiFirst()))
            proc->voicesExported (m);
        if (safe != nullptr)
        {
            safe->dragging = false;
            safe->repaint();
        }
    });
}

void MidiDragSource::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    repaint();
}

//==============================================================================
StepGrid::StepGrid (Ad6Processor& p) : processor (p)
{
    setRepaintsOnMouseActivity (false);
    lastPlay.fill (-1);
}

juce::Rectangle<float> StepGrid::cell (int v, int step) const
{
    const float w = (float) getWidth() / (float) seq::maxSteps;
    const float h = (float) rowHeight();
    return { (float) step * w, (float) v * h, w, h };
}

int StepGrid::stepAt (float x) const
{
    return juce::jlimit (0, seq::maxSteps - 1, (int) (x / ((float) getWidth() / (float) seq::maxSteps)));
}

juce::RangedAudioParameter* StepGrid::lockTarget (int v) const
{
    return processor.apvts.getParameter (pid::id (v, seq::lockSuffix (lockParam)));
}

float StepGrid::lockNorm (int v, int step) const
{
    auto* prm = lockTarget (v);
    const float x = processor.getPattern().lock[(size_t) lockParam][(size_t) v][(size_t) step].load();
    return seq::isLocked (x) ? prm->convertTo0to1 (x) : prm->getValue();
}

juce::String StepGrid::readout() const
{
    const auto& pat = processor.getPattern();
    const auto vi = (size_t) dragVoice, si = (size_t) dragStep;
    auto pct = [] (float x) { return juce::String (juce::roundToInt (x * 100.0f)) + " %"; };
    switch (mode)
    {
        case EditMode::probability: return pct (pat.probability[vi][si].load());
        case EditMode::ratchet:     return juce::String (pat.ratchet[vi][si].load()) + "x";
        case EditMode::nudge:       return pct (pat.nudge[vi][si].load());
        case EditMode::cond:        return seq::condName (pat.cond[vi][si].load());
        case EditMode::lock:        return lockTarget (dragVoice)->getText (lockNorm (dragVoice, dragStep), 16);
        case EditMode::velocity:
        default:                    return pct (pat.velocity[vi][si].load());
    }
}

namespace
{
    constexpr float padGlow = 21.0f, padGlowPlaying = 34.0f;

    juce::Rectangle<float> padIn (juce::Rectangle<float> cell) { return cell.reduced (1.0f, 0.0f).withTrimmedTop (1.2f).withTrimmedBottom (2.2f); }
}

void StepGrid::paintBed (juce::Graphics& g, juce::Rectangle<float> grid)
{
    const float w = grid.getWidth() / (float) seq::maxSteps, h = std::floor (grid.getHeight() / (float) dsp::numVoices);
    ijoli::look::drawRecess (g, grid.withHeight (h * (float) dsp::numVoices).expanded (3.0f), 4.0f, 0.74f, 0.5f);
    for (int v = 0; v < dsp::numVoices; ++v)
        for (int i = 0; i < seq::maxSteps; ++i)
            ijoli::look::drawPad (g, padIn ({ grid.getX() + (float) i * w, grid.getY() + (float) v * h, w, h }), ijoli::look::padColour (i));
}

std::array<int, dsp::numVoices> StepGrid::playSteps() const
{
    const auto s = processor.currentSettings();
    // Med kedja visas spelhuvudet bara när det visade mönstret är det som spelar.
    double ppq = processor.getCurrentPpq();
    if (const int playing = seq::slotAt (s, ppq); playing >= 0 && playing != processor.getSelectedSlot())
        ppq = -1.0;
    std::array<int, dsp::numVoices> out {};
    for (size_t v = 0; v < out.size(); ++v)
        out[v] = ppq >= 0.0 ? (int) ((int64_t) std::floor (ppq / s.stepPpq) % juce::jlimit (1, seq::maxSteps, s.length[v])) : -1;
    return out;
}

void StepGrid::paint (juce::Graphics& g)
{
    auto& pat = processor.getPattern();
    const auto s = processor.currentSettings();
    const auto play = playSteps();
    auto dirty = [&g] (juce::Rectangle<float> r) { return g.clipRegionIntersects (r.getSmallestIntegerContainer()); };

    // Skenet från tända steg faller på grannarna, så det ritas före alla slag.
    for (int v = 0; v < dsp::numVoices; ++v)
        for (int i = 0; i < juce::jlimit (1, seq::maxSteps, s.length[(size_t) v]); ++i)
            if (pat.on[(size_t) v][(size_t) i].load() && s.enabled[(size_t) v])
            {
                const bool now = i == play[(size_t) v];
                const float rad = now ? padGlowPlaying : padGlow;
                const auto c = cell (v, i).getCentre();
                if (dirty (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c)))
                    ijoli::look::blot (g, c, rad, ijoli::look::amberLight.withAlpha ((now ? 0.5f : 0.26f) * (0.35f + 0.65f * pat.velocity[(size_t) v][(size_t) i].load())));
            }

    for (int v = 0; v < dsp::numVoices; ++v)
    {
        const int len = juce::jlimit (1, seq::maxSteps, s.length[(size_t) v]);
        const bool enabled = s.enabled[(size_t) v];
        const auto lane = cell (v, 0).withWidth ((float) getWidth());
        if (! dirty (lane))
            continue;
        // Steg utanför längden är mörka, och hela raden är nedtonad när sekvensern inte spelar ljudet.
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (lane.withTrimmedLeft (cell (v, 0).getWidth() * (float) len));
        if (! enabled)
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (lane);
        }

        for (int i = 0; i < seq::maxSteps; ++i)
        {
            const auto vi = (size_t) v, si = (size_t) i;
            if (! dirty (cell (v, i)))
                continue;
            const auto r = padIn (cell (v, i));
            const bool inLane = i < len, now = inLane && i == play[vi];
            const float alpha = (inLane ? 1.0f : 0.25f) * (enabled ? 1.0f : 0.45f);
            if (pat.on[vi][si].load())
            {
                const float vel = pat.velocity[vi][si].load();
                const float prob = pat.probability[vi][si].load();
                const int rat = pat.ratchet[vi][si].load();
                const float nudge = pat.nudge[vi][si].load();
                const auto lit = now ? juce::Colour (0xffffb960) : juce::Colour (0xffe29140);
                // Nudge flyttar slaget synligt åt sidan.
                auto bar = r.reduced (1.4f, 0.0f).withTrimmedTop (1.0f).withTrimmedBottom (2.8f).translated (nudge * r.getWidth() * 0.6f, 0.0f);
                // Låg sannolikhet = blekare slag.
                const float probAlpha = 0.35f + 0.65f * prob;

                switch (mode)
                {
                    case EditMode::probability:
                    {
                        g.setColour (lit.withAlpha (0.18f * alpha));
                        g.fillRect (bar);
                        g.setColour (juce::Colour (0xff86b4d4).withAlpha (0.9f * alpha));
                        g.fillRect (bar.withTrimmedTop (bar.getHeight() * (1.0f - prob)));
                        break;
                    }
                    case EditMode::ratchet:
                    {
                        g.setColour (lit.withAlpha (0.25f * alpha * probAlpha));
                        g.fillRect (bar);
                        g.setColour (lit.withAlpha (0.95f * alpha));
                        const float w = bar.getWidth() / (float) rat;
                        for (int k = 0; k < rat; ++k)
                            g.fillRect (juce::Rectangle<float> (bar.getX() + (float) k * w + 0.5f, bar.getY(), w - 1.5f, bar.getHeight()));
                        break;
                    }
                    case EditMode::nudge:
                    {
                        g.setColour (lit.withAlpha (0.3f * alpha * probAlpha));
                        g.fillRect (r.reduced (1.4f, 0.0f).withTrimmedTop (1.0f).withTrimmedBottom (2.8f));
                        g.setColour (colours::keyText.withAlpha (0.95f * alpha));
                        const float x = r.getCentreX() + nudge * r.getWidth();
                        g.drawLine (x, r.getY() + 2.0f, x, r.getBottom() - 2.0f, 2.0f);
                        break;
                    }
                    case EditMode::cond:
                    {
                        const int c = pat.cond[vi][si].load();
                        g.setColour (lit.withAlpha ((c == seq::always ? 0.45f : 0.12f) * alpha));
                        g.fillRect (bar);
                        if (c != seq::always)
                        {
                            const juce::String t = c == seq::condFill ? "F" : c == seq::condNotFill ? "!F" : seq::condName (c);
                            g.setColour (colours::keyText.withAlpha (alpha));
                            g.setFont (panelFont (12.5f));
                            g.drawText (t, r, juce::Justification::centred, false);
                        }
                        break;
                    }
                    case EditMode::lock:
                    {
                        const bool set = seq::isLocked (pat.lock[(size_t) lockParam][vi][si].load());
                        g.setColour (lit.withAlpha (0.18f * alpha));
                        g.fillRect (bar);
                        const float y = bar.getBottom() - bar.getHeight() * lockNorm (v, i);
                        g.setColour (set ? colours::dispOn.withAlpha (0.95f * alpha) : colours::keyText.withAlpha (0.55f * alpha));
                        if (set) g.fillRect (bar.withTop (juce::jmin (y, bar.getBottom() - 1.5f)));
                        else     g.fillRect (bar.getX(), juce::jlimit (bar.getY(), bar.getBottom() - 1.5f, y), bar.getWidth(), 1.5f);
                        break;
                    }
                    case EditMode::velocity:
                    default:
                    {
                        // Hela tangenten glöder svagt, den ljusa delen visar anslaget.
                        g.setColour (lit.withAlpha (0.36f * alpha * probAlpha));
                        g.fillRoundedRectangle (bar, 1.5f);
                        const auto on = bar.withTrimmedTop (bar.getHeight() * (1.0f - vel));
                        auto q = juce::ColourGradient::vertical (ijoli::look::shade (lit, 0.3f).withAlpha (alpha * probAlpha), on.getY(),
                                                                 ijoli::look::shade (lit, -0.24f).withAlpha (alpha * probAlpha), bar.getBottom());
                        q.addColour (0.25, lit.withAlpha (alpha * probAlpha));
                        g.setGradientFill (q);
                        g.fillRoundedRectangle (on, 1.5f);
                        break;
                    }
                }

                // Små markeringar som syns i alla lägen: prick = probability < 100 %, streck = ratchet.
                if (prob < 0.995f && mode != EditMode::probability)
                {
                    g.setColour (juce::Colour (0xff86b4d4).withAlpha (alpha));
                    g.fillEllipse (r.getRight() - 5.5f, r.getY() + 2.0f, 3.5f, 3.5f);
                }
                // Nedtill: streck till vänster = villkor, till höger = parameterlås.
                if (pat.cond[vi][si].load() != seq::always && mode != EditMode::cond)
                {
                    g.setColour (colours::keyText.withAlpha (0.95f * alpha));
                    g.fillRect (r.getX() + 2.5f, r.getBottom() - 6.0f, 5.0f, 2.0f);
                }
                if (pat.locks (v, i).any() && mode != EditMode::lock)
                {
                    g.setColour (juce::Colour (0xff1c0f04).withAlpha (alpha));
                    g.fillRect (r.getRight() - 7.5f, r.getBottom() - 6.0f, 5.0f, 2.0f);
                }
                if (rat > 1 && mode != EditMode::ratchet)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.75f * alpha));
                    for (int k = 0; k < rat; ++k)
                        g.fillRect (r.getX() + 2.0f + (float) k * 3.0f, r.getY() + 2.0f, 2.0f, 2.0f);
                }
            }
            if (now)
            {
                g.setColour (juce::Colour (0xffffeecd).withAlpha (0.2f));
                g.fillRoundedRectangle (r, 2.0f);
            }
        }
    }

    // Värdet i klartext medan man drar.
    if (dragVoice >= 0 && valueDrag)
    {
        const auto c = cell (dragVoice, dragStep);
        auto box = juce::Rectangle<float> (64.0f, 18.0f).withCentre ({ c.getCentreX(), c.getY() - 11.0f });
        if (box.getY() < 0.0f) box.setY (c.getBottom() + 2.0f);
        box.setX (juce::jlimit (0.0f, (float) getWidth() - box.getWidth(), box.getX()));
        g.setColour (colours::dispGlass);
        g.fillRect (box);
        g.setColour (juce::Colours::black);
        g.drawRect (box, 1.0f);
        g.setColour (colours::dispOn);
        g.setFont (panelFont (12.0f, false));
        g.drawText (readout(), box, juce::Justification::centred, false);
    }
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    dragVoice = juce::jlimit (0, dsp::numVoices - 1, (int) (e.position.y / (float) rowHeight()));
    dragStep = lastPaintStep = stepAt (e.position.x);
    auto& pat = processor.getPattern();
    const auto vi = (size_t) dragVoice, si = (size_t) dragStep;
    wasOn = pat.on[vi][si].load();
    valueDrag = false;
    switch (mode)
    {
        case EditMode::probability: startValue = pat.probability[vi][si].load(); break;
        case EditMode::ratchet:     startValue = (float) pat.ratchet[vi][si].load(); break;
        case EditMode::nudge:       startValue = pat.nudge[vi][si].load(); break;
        case EditMode::cond:        startValue = (float) pat.cond[vi][si].load(); break;
        case EditMode::lock:        startValue = lockNorm (dragVoice, dragStep); break;
        case EditMode::velocity:
        default:                    startValue = pat.velocity[vi][si].load(); break;
    }
    if (! wasOn)
    {
        paintValue = true;
        // Dubbelklick: första klicket släckte slaget. Tänd det igen med sina värden kvar.
        if (e.getNumberOfClicks() < 2)
            pat.clearStep (dragVoice, dragStep);
        pat.on[vi][si] = true;
        markDirty (processor);
        repaint();
    }
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragVoice < 0)
        return;
    auto& pat = processor.getPattern();
    const auto vi = (size_t) dragVoice, si = (size_t) dragStep;
    const float dy = (float) e.getDistanceFromDragStartY(), dx = (float) e.getDistanceFromDragStartX();

    // Dra på ett befintligt slag = ändra värdet i valt läge. Dra åt sidan från ett tomt = måla fler slag.
    if (wasOn && (valueDrag || std::abs (dy) > 3.0f || std::abs (dx) > 3.0f))
    {
        valueDrag = true;
        switch (mode)
        {
            case EditMode::probability: pat.probability[vi][si] = juce::jlimit (0.0f, 1.0f, startValue - dy / 80.0f); break;
            case EditMode::ratchet:     pat.ratchet[vi][si] = juce::jlimit (1, seq::maxRatchet, juce::roundToInt (startValue - dy / 14.0f)); break;
            case EditMode::nudge:       pat.nudge[vi][si] = juce::jlimit (-0.5f, 0.5f, startValue + (std::abs (dx) > std::abs (dy) ? dx : -dy) / 80.0f); break;
            case EditMode::cond:        pat.cond[vi][si] = juce::jlimit (0, (int) seq::numConds - 1, juce::roundToInt (startValue - dy / 10.0f)); break;
            case EditMode::lock:        pat.lock[(size_t) lockParam][vi][si] = lockTarget (dragVoice)->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, startValue - dy / 120.0f)); break;
            case EditMode::velocity:
            default:                    pat.velocity[vi][si] = juce::jlimit (0.05f, 1.0f, startValue - dy / 80.0f); break;
        }
    }
    else if (! wasOn)
    {
        const int step = stepAt (e.position.x);
        if (step != lastPaintStep)
        {
            lastPaintStep = step;
            if (! pat.on[vi][(size_t) step].load())
                pat.clearStep (dragVoice, step);
            pat.on[vi][(size_t) step] = paintValue;
        }
    }
    markDirty (processor);
    repaint();
}

void StepGrid::mouseUp (const juce::MouseEvent& e)
{
    if (dragVoice >= 0 && wasOn && ! valueDrag && e.getDistanceFromDragStart() < 3 && e.getNumberOfClicks() < 2)
    {
        processor.getPattern().on[(size_t) dragVoice][(size_t) dragStep] = false;
        markDirty (processor);
    }
    dragVoice = -1;
    repaint();
}

void StepGrid::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Dubbelklick: tillbaka till standard för valt läge (och slaget finns kvar).
    const int v = juce::jlimit (0, dsp::numVoices - 1, (int) (e.position.y / (float) rowHeight()));
    const auto vi = (size_t) v, si = (size_t) stepAt (e.position.x);
    auto& pat = processor.getPattern();
    pat.on[vi][si] = true;
    switch (mode)
    {
        case EditMode::probability: pat.probability[vi][si] = 1.0f; break;
        case EditMode::ratchet:     pat.ratchet[vi][si] = 1; break;
        case EditMode::nudge:       pat.nudge[vi][si] = 0.0f; break;
        case EditMode::cond:        pat.cond[vi][si] = seq::always; break;
        case EditMode::lock:        pat.lock[(size_t) lockParam][vi][si] = seq::noLock; break;
        case EditMode::velocity:
        default:                    pat.velocity[vi][si] = 0.8f; break;
    }
    markDirty (processor);
    repaint();
}

bool StepGrid::refresh()
{
    const auto s = processor.currentSettings();
    unsigned hash = (unsigned) (processor.getSelectedSlot() * 7919 + s.chainLen);      // får slå runt
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        hash = hash * 31u + (unsigned) (s.length[(size_t) v] * 2 + (s.enabled[(size_t) v] ? 1 : 0));
        if (mode == EditMode::lock)   // olåsta steg visar rattens värde
            hash = hash * 31u + (unsigned) juce::roundToInt (lockTarget (v)->getValue() * 1000.0f);
    }
    const int prog = processor.programChangeCounter.load();
    const auto play = playSteps();
    if ((int) hash != lastHash || prog != lastProgram)
    {
        lastHash = (int) hash;
        lastProgram = prog;
        lastPlay = play;
        repaint();
        return true;
    }
    // Bara stegen som spelhuvudet lämnar och når. Ett tänt steg lyser även upp grannarna.
    bool moved = false;
    const auto& pat = processor.getPattern();
    for (int v = 0; v < dsp::numVoices; ++v)
        if (const auto vi = (size_t) v; play[vi] != lastPlay[vi])
        {
            moved = true;
            for (int step : { lastPlay[vi], play[vi] })
                if (step >= 0)
                {
                    const auto c = cell (v, step);
                    const bool glows = pat.on[vi][(size_t) step].load() && s.enabled[vi];
                    repaint ((glows ? juce::Rectangle<float> (padGlowPlaying * 2.0f, padGlowPlaying * 2.0f).withCentre (c.getCentre()) : c).getSmallestIntegerContainer());
                }
        }
    lastPlay = play;
    return moved || processor.getCurrentPpq() >= 0.0;
}

//==============================================================================
SeqPanel::SeqPanel (Ad6Processor& p)
    : processor (p), grid (p), dragAll (p, 0xFFFFFFFFu, MidiDragSource::Kind::clip), dragTracks (p, 0xFFFFFFFFu, MidiDragSource::Kind::tracks)
{
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        auto& r = rows[(size_t) v];
        r.seq.setButtonText (voiceInfo[(size_t) v].shortName);
        r.seq.setClickingTogglesState (true);
        r.seq.setTooltip ("The sequencer plays this sound (LED). Switched off after a MIDI drag - click to turn it back on.");
        addAndMakeVisible (r.seq);
        r.seqA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pid::id (v, pid::sSeq), r.seq);

        r.mute.setClickingTogglesState (true);
        r.mute.setTooltip ("Mute");
        addAndMakeVisible (r.mute);
        r.muteA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pid::id (v, pid::sMute), r.mute);

        r.len.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 26, 18);
        r.len.setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
        r.len.setTooltip (juce::String::fromUTF8 ("Steps for this sound, 1\xe2\x80\x93" "32 (polymeter)"));
        addAndMakeVisible (r.len);
        r.lenA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, pid::id (v, pid::sLen), r.len);

        r.drag = std::make_unique<MidiDragSource> (processor, 1u << v, MidiDragSource::Kind::voice);
        r.drag->getRange = [this] { return computeRange(); };
        addAndMakeVisible (*r.drag);
    }

    addAndMakeVisible (grid);
    dragAll.getRange = [this] { return computeRange(); };
    addAndMakeVisible (dragAll);
    dragTracks.getRange = [this] { return computeRange(); };
    addAndMakeVisible (dragTracks);

    midiFirst.setClickingTogglesState (true);
    midiFirst.setTooltip ("On: when a clip on this track plays the drums, the sequencer rests, so nothing sounds twice. Off: both play. Turn it off to finger drum on top of the pattern.");
    addAndMakeVisible (midiFirst);
    midiFirstA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pid::midiFirst, midiFirst);
    mapButton.setClickingTogglesState (true);
    mapButton.setTooltip ("For one track per sound with a song form: adds a track with one note where each part starts. It is a map, not music.");
    mapButton.onClick = [this] { processor.sectionMap = mapButton.getToggleState(); markDirty (processor); };
    addAndMakeVisible (mapButton);

    rangeMode.addItem ("Length: DAW locators", 1);
    rangeMode.addItem ("Length: from/to bar", 2);
    addAndMakeVisible (rangeMode);
    for (auto* s : { &fromBar, &toBar })
    {
        s->setRange (1.0, 999.0, 1.0);
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 40, 20);
        s->setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
        s->onValueChange = [this] { dragAll.repaint(); };
        addAndMakeVisible (*s);
    }
    rangeMode.onChange = [this] { dragAll.repaint(); };

    bindRange();

    for (auto* l : { &fromLabel, &toLabel })
    {
        l->setFont (panelFont (12.5f, false));
        l->setColour (juce::Label::textColourId, colours::text.withAlpha (0.9f));
        l->setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (*l);
    }
    fromLabel.setText ("From", juce::dontSendNotification);
    toLabel.setText ("To", juce::dontSendNotification);

    // Kit (färdiga ljud + mönster), grupperade per kategori.
    {
        rebuildKitList();
        kitBox.setTextWhenNothingSelected ("Kit");
        kitBox.setTooltip ("Kits: sounds + patterns. Save, delete and find your own at the bottom of the list. The output choices (Out) are kept.");
        kitBox.onChange = [this] { if (kitBox.getSelectedId() > 0) kitChosen (kitBox.getSelectedId()); };
        addAndMakeVisible (kitBox);
        prevKit.onClick = [this] { stepKit (-1); };
        nextKit.onClick = [this] { stepKit (1); };
        addAndMakeVisible (prevKit);
        addAndMakeVisible (nextKit);
    }

    // Redigeringsläge för rutnätet.
    {
        const char* names[] { "Velocity", "Prob", "Ratchet", "Nudge", "Cond", "Lock" };
        const char* tips[] {
            "Drag a hit up/down: velocity. Double-click = 80 %.",
            "Drag up/down: probability that the hit plays. Double-click = 100 %.",
            "Drag up/down: 1-4 quick hits in the step (ratchet). Double-click = 1.",
            "Drag sideways: slightly before/after the beat (nudge). Double-click = on the beat.",
            "Drag up/down: when the hit plays. 1:2 = first of every two rounds, FILL = last bar of the phrase, 1ST = its first bar. Double-click = always.",
            "Drag up/down: this step gets its own value for the knob chosen below. Double-click = follow the knob again." };
        for (int i = 0; i < 6; ++i)
        {
            auto& b = modeButtons[(size_t) i];
            b.setButtonText (names[i]);
            b.setTooltip (juce::String::fromUTF8 (tips[i]));
            b.setClickingTogglesState (true);
            b.setRadioGroupId (4711);
            b.onClick = [this, i] { grid.mode = (EditMode) i; resized(); invalidateBackground (*this); };
            addAndMakeVisible (b);
        }
        modeButtons[0].setToggleState (true, juce::dontSendNotification);

        const char* knobs[] { "Tune", "Decay", "Tone / Sweep", "Snap / Click / Noise", "Drive", "Cutoff", "Sample start" };
        for (int i = 0; i < seq::numLocks; ++i)
            lockBox.addItem ("Lock: " + juce::String (knobs[i]), i + 1);
        lockBox.setSelectedId (1, juce::dontSendNotification);
        lockBox.setTooltip ("The knob that the Lock mode edits per step");
        lockBox.onChange = [this] { grid.lockParam = juce::jmax (0, lockBox.getSelectedId() - 1); grid.repaint(); };
        addChildComponent (lockBox);
    }

    // Mönster A–D och kedja.
    {
        for (int i = 0; i < seq::numSlots; ++i)
        {
            auto& b = slotButtons[(size_t) i];
            b.setClickingTogglesState (true);
            b.setTooltip ("Show and edit pattern " + patternNames[i] + ". Without a chain this is also the pattern that plays.");
            b.onClick = [this, i]
            {
                if (auto* prm = processor.apvts.getParameter (pid::patSel))
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                refreshSlots();
                grid.repaint();
            };
            addAndMakeVisible (b);
        }
        chainButton.setTooltip ("Chain: play the patterns after each other, for example A A A B. Also: copy a pattern.");
        chainButton.onClick = [this] { showChainMenu(); };
        addAndMakeVisible (chainButton);
        refreshSlots();
    }

    // Groove och Låt (song): rattarna ovanför rutnätet.
    grooveControls.push_back (std::make_unique<Control> (processor.apvts, pid::rate, "Rate", colours::accent2, true));
    grooveControls.push_back (std::make_unique<Control> (processor.apvts, pid::swing, "Swing", colours::accent2, false));
    grooveControls.push_back (std::make_unique<Control> (processor.apvts, pid::humanize, "Humanize", colours::accent2, false));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::evolve, "Evolve", colours::accent2, false));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::fills, "Fills", colours::accent2, false));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::phrase, "Phrase", colours::accent2, true));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::arrForm, "Form", colours::accent2, true));
    for (auto* list : { &grooveControls, &songControls })
        for (auto& c : *list)
            addAndMakeVisible (*c);
    for (size_t i : { (size_t) 0, (size_t) 1 })
        songControls[i]->setKnobSize (34);   // ryms i fickan

    rerollButton.setTooltip ("Roll the dice: a new variation of probability and humanize");
    rerollButton.onClick = [this] { processor.reroll(); markDirty (processor); grid.repaint(); };
    addAndMakeVisible (rerollButton);

    allOn.setTooltip ("Let the sequencer play all sounds again");
    allOn.onClick = [this]
    {
        for (int v = 0; v < dsp::numVoices; ++v)
            if (auto* prm = processor.apvts.getParameter (pid::id (v, pid::sSeq)))
                prm->setValueNotifyingHost (1.0f);
    };
    clearButton.setTooltip ("Clear the pattern");
    clearButton.onClick = [this] { processor.getPattern().clear(); markDirty (processor); grid.repaint(); };
    addAndMakeVisible (allOn);
    addAndMakeVisible (clearButton);
}

//==============================================================================
// Kit: fabrikens per kategori, egna och åtgärder. ID = programnummer + 1, så listans ordning påverkar inte sparade projekt.
namespace { constexpr int userKitBase = 10000, saveKitId = 9001, deleteKitId = 9002, openFolderId = 9003; }

void SeqPanel::rebuildKitList()
{
    kitBox.clear (juce::dontSendNotification);
    kitOrder.clear();
    userKits = Ad6Processor::getUserKitFiles();
    if (! userKits.isEmpty())
    {
        kitBox.addSectionHeading ("My kits");
        for (int i = 0; i < userKits.size(); ++i)
        {
            kitBox.addItem (userKits[i].getFileNameWithoutExtension(), userKitBase + i);
            kitOrder.push_back (-(i + 1));
        }
    }
    const auto& kits = getKits();
    juce::StringArray cats;
    for (const auto& k : kits)
        cats.addIfNotAlreadyThere (k.category);
    for (const auto& c : cats)
    {
        kitBox.addSectionHeading (c);
        for (int i = 0; i < (int) kits.size(); ++i)
            if (kits[(size_t) i].category == c)
            {
                kitBox.addItem (kits[(size_t) i].name, i + 1);
                kitOrder.push_back (i);
            }
    }
    kitBox.addSeparator();
    kitBox.addItem ("Save kit...", saveKitId);
    kitBox.addItem ("Delete kit...", deleteKitId);
    kitBox.addItem ("Open kit folder", openFolderId);
}

int SeqPanel::currentUserKit() const
{
    const auto legal = juce::File::createLegalFileName (processor.getUserKitName());
    for (int i = 0; i < userKits.size() && legal.isNotEmpty(); ++i)
        if (userKits[i].getFileNameWithoutExtension() == legal)
            return i;
    return -1;
}

void SeqPanel::showCurrentKit()
{
    const int user = currentUserKit();
    kitBox.setItemEnabled (deleteKitId, user >= 0);
    if (user >= 0)
        kitBox.setSelectedId (userKitBase + user, juce::dontSendNotification);
    else if (processor.getUserKitName().isNotEmpty())
        kitBox.setText (processor.getUserKitName(), juce::dontSendNotification);   // filen finns inte på den här datorn
    else
        kitBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
}

void SeqPanel::kitChosen (int id)
{
    if (id == saveKitId)          saveKitDialog();
    else if (id == deleteKitId)   deleteKitDialog();
    else if (id == openFolderId)
    {
        const auto folder = Ad6Processor::getUserKitFolder();
        folder.createDirectory();
        folder.revealToUser();
    }
    else if (id >= userKitBase)
    {
        const auto file = userKits[id - userKitBase];
        if (! processor.loadUserKit (file))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "AD-6", "Could not load " + file.getFileName());
        else
            markDirty (processor);
    }
    else
        processor.setCurrentProgram (id - 1);
    showCurrentKit();
    refreshSlots();
    grid.repaint();
}

void SeqPanel::stepKit (int delta)
{
    const int n = (int) kitOrder.size();
    const int user = currentUserKit();
    const auto it = std::find (kitOrder.begin(), kitOrder.end(), user >= 0 ? -(user + 1) : processor.getCurrentProgram());
    const int pos = it == kitOrder.end() ? 0 : (int) (it - kitOrder.begin());
    const int entry = kitOrder[(size_t) ((pos + delta + n) % n)];
    kitChosen (entry >= 0 ? entry + 1 : userKitBase - entry - 1);
}

void SeqPanel::saveKitDialog()
{
    auto suggested = processor.getUserKitName();
    if (suggested.isEmpty())
        suggested = processor.getProgramName (processor.getCurrentProgram()) + " 2";
    auto* window = new juce::AlertWindow ("Save kit", "Sounds, patterns A-D, chain and samples.\nSaved in "
                                              + Ad6Processor::getUserKitFolder().getFullPathName(),
                                          juce::MessageBoxIconType::NoIcon, this);
    window->setLookAndFeel (&getLookAndFeel());
    window->addTextEditor ("name", suggested);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<SeqPanel> safe (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, window] (int result)
    {
        const auto name = window->getTextEditorContents ("name").trim();
        if (result != 1 || safe == nullptr || name.isEmpty())
            return;
        auto save = [safe, name]
        {
            if (safe == nullptr)
                return;
            if (safe->processor.saveUserKit (name) == juce::File())
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "AD-6",
                                                        "Could not save in " + Ad6Processor::getUserKitFolder().getFullPathName());
            safe->rebuildKitList();
            safe->showCurrentKit();
        };
        const auto target = Ad6Processor::getUserKitFolder().getChildFile (juce::File::createLegalFileName (name) + Ad6Processor::userKitExtension);
        if (! target.existsAsFile())
            return save();
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle ("Overwrite?").withMessage ("\"" + name + "\" already exists.")
                                          .withButton ("Overwrite").withButton ("Cancel"),
                                      [save] (int r) { if (r == 1) save(); });
    }), true);
}

void SeqPanel::deleteKitDialog()
{
    const int index = currentUserKit();
    if (index < 0)
        return;
    const auto file = userKits[index];
    juce::Component::SafePointer<SeqPanel> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                      .withTitle ("Move kit to trash?").withMessage ("\"" + file.getFileNameWithoutExtension() + "\"")
                                      .withButton ("Move to trash").withButton ("Cancel"),
                                  [safe, file] (int r)
    {
        if (r != 1 || safe == nullptr)
            return;
        file.moveToTrash();
        safe->processor.forgetUserKit();   // ljudet ligger kvar, men hör inte längre till en fil
        safe->rebuildKitList();
        safe->showCurrentKit();
    });
}

//==============================================================================
void SeqPanel::showChainMenu()
{
    auto& bank = processor.getBank();
    const auto now = bank.chainText();
    const int bars = bank.chainBars.load();
    static const char* const chains[] { "", "AB", "AAAB", "AABB", "AABA", "ABAC", "AAABAAAC", "ABCD", "AAAAAAAB" };
    juce::PopupMenu m, len, copy;
    bool listed = false;
    m.addSectionHeader ("Chain");
    for (int i = 0; i < (int) std::size (chains); ++i)
    {
        listed = listed || now == chains[i];
        m.addItem (1 + i, i == 0 ? juce::String ("Off (play the selected pattern)") : juce::String (chains[i]), true, now == chains[i]);
    }
    m.addItem (50, "Custom...", true, ! listed);
    static constexpr int lengths[] { 1, 2, 4, 8 };
    for (int b : lengths)
        len.addItem (100 + b, juce::String (b) + (b == 1 ? " bar" : " bars"), true, b == bars);
    m.addSubMenu ("Bars per pattern", len);
    m.addSeparator();
    const int shown = processor.getSelectedSlot();
    for (int i = 0; i < seq::numSlots; ++i)
        copy.addItem (200 + i, "to " + patternNames[i], i != shown);
    m.addSubMenu ("Copy pattern " + patternNames[shown], copy);

    juce::Component::SafePointer<SeqPanel> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (chainButton), [safe, shown] (int r)
    {
        if (safe == nullptr || r == 0)
            return;
        auto& b = safe->processor.getBank();
        if (r == 50)       return safe->editChainDialog();
        if (r >= 200)      b.slot[(size_t) (r - 200)].copyFrom (b.slot[(size_t) shown]);
        else if (r >= 100) b.chainBars = r - 100;
        else               b.setChain (chains[r - 1], b.chainBars.load());
        markDirty (safe->processor);
        safe->refreshSlots();
        safe->grid.repaint();
    });
}

void SeqPanel::editChainDialog()
{
    auto* window = new juce::AlertWindow ("Chain", "Up to 16 letters, A-D. Example: AABAACAD", juce::MessageBoxIconType::NoIcon, this);
    window->setLookAndFeel (&getLookAndFeel());
    window->addTextEditor ("chain", processor.getBank().chainText());
    window->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<SeqPanel> safe (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, window] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;
        auto& b = safe->processor.getBank();
        b.setChain (window->getTextEditorContents ("chain"), b.chainBars.load());
        markDirty (safe->processor);
        safe->refreshSlots();
    }), true);
}

void SeqPanel::refreshSlots()
{
    const auto s = processor.currentSettings();
    const double ppq = processor.getCurrentPpq();
    const int playing = ppq >= 0.0 ? seq::slotAt (s, ppq) : -1, shown = processor.getSelectedSlot();
    for (int i = 0; i < seq::numSlots; ++i)
    {
        auto& b = slotButtons[(size_t) i];
        b.setToggleState (i == shown, juce::dontSendNotification);
        // Med kedja: punkter runt bokstaven = det mönster som spelar just nu.
        const auto t = i == playing ? juce::String::fromUTF8 ("\xc2\xb7") + patternNames[i] + juce::String::fromUTF8 ("\xc2\xb7") : patternNames[i];
        if (b.getButtonText() != t)
            b.setButtonText (t);
    }
    auto text = processor.getBank().chainText();
    if (text.length() > 8)
        text = text.substring (0, 7) + juce::String::fromUTF8 ("\xe2\x80\xa6");
    text = text.isEmpty() ? juce::String ("Chain: off") : text + " x" + juce::String (s.chainBars);
    if (chainButton.getButtonText() != text)
        chainButton.setButtonText (text);
}

ExportRange SeqPanel::computeRange() const
{
    const auto host = processor.getHostInfo();
    const double barPpq = host.timeSigNum * 4.0 / host.timeSigDen;
    ExportRange r;
    juce::String prefix;
    if (rangeMode.getSelectedId() != 2 && host.hasLoop)
    {
        r.from = host.loopStart;
        r.to = host.loopEnd;
        prefix = "Locators: ";
    }
    else
    {
        const double a = fromBar.getValue();
        const double b = std::max (a + 1.0, toBar.getValue());
        r.from = (a - 1.0) * barPpq;
        r.to = (b - 1.0) * barPpq;
        if (rangeMode.getSelectedId() != 2)
            prefix = "No DAW locators - using From/To. ";
    }
    const auto a = formatBar (r.from, barPpq), b = formatBar (r.to, barPpq);
    r.barsText = "bars " + a + "-" + b;
    r.label = prefix + "Bar " + a + juce::String::fromUTF8 ("\xe2\x80\x93") + b;
    return r;
}

void SeqPanel::paintStatic (juce::Graphics& g)
{
    // Tryckt ram med rubriken i överkanten.
    {
        const auto r = juce::Rectangle<float> (5.0f, 11.0f, (float) getWidth() - 10.0f, (float) getHeight() - 16.0f);
        const auto f = headFont (12.0f);
        const float tw = juce::GlyphArrangement::getStringWidth (f, "SEQUENCER") + 16.0f;
        juce::Path frame;
        frame.addRoundedRectangle (r, 5.0f);
        {
            juce::Graphics::ScopedSaveState save (g);
            g.excludeClipRegion (juce::Rectangle<float> (tw, 8.0f).withCentre ({ r.getCentreX(), r.getY() }).toNearestInt());
            g.setColour (colours::hairline.withAlpha (0.55f));
            g.strokePath (frame, juce::PathStrokeType (1.0f));
        }
        g.setFont (f);
        g.setColour (colours::text);
        g.drawText ("SEQUENCER", juce::Rectangle<float> (tw, 18.0f).withCentre ({ r.getCentreX(), r.getY() }), juce::Justification::centred, false);
    }

    ijoli::look::drawRecess (g, songArea.toFloat().reduced (1.0f), 4.0f, 0.055f, 0.5f);
    g.setFont (headFont (12.0f));
    g.setColour (colours::text);
    g.drawText ("SONG", songArea.withWidth (100).withTrimmedLeft (11), juce::Justification::centredLeft, false);

    // Stegtråget och stegnumren.
    const auto gb = grid.getBounds().toFloat();
    StepGrid::paintBed (g, gb);
    g.setFont (panelFont (10.0f, false));
    g.setColour (colours::dimText);
    for (int i = 0; i < seq::maxSteps; i += 4)
        g.drawText (juce::String (i + 1), grid.cell (0, i).translated (gb.getX(), gb.getY() - 16.0f).withHeight (12.0f), juce::Justification::centred, false);
}

void SeqPanel::resized()
{
    auto r = getLocalBounds().reduced (10, 6);
    r.removeFromTop (22);

    auto right = r.removeFromRight (250);
    r.removeFromRight (10);

    // Rattrad: Rate, Swing, Humanize | LÅT: Evolve, Fills, Phrase.
    {
        auto row = r.removeFromTop (58);
        grooveControls[0]->setBounds (row.removeFromLeft (96));
        for (size_t i = 1; i < grooveControls.size(); ++i)
            grooveControls[i]->setBounds (row.removeFromLeft (70));
        row.removeFromLeft (20);
        songArea = row.removeFromLeft (100 + 70 * 2 + 96 + 110).reduced (0, 1);
        auto sa = songArea;
        sa.removeFromLeft (100);
        songControls[0]->setBounds (sa.removeFromLeft (70));
        songControls[1]->setBounds (sa.removeFromLeft (70));
        songControls[2]->setBounds (sa.removeFromLeft (96));
        songControls[3]->setBounds (sa);
    }
    r.removeFromTop (4);
    r.removeFromTop (14);   // stegnummer

    auto left = r.removeFromLeft (210);
    grid.setBounds (r);
    const int rowH = grid.rowHeight();
    for (int v = 0; v < dsp::numVoices; ++v)
    {
        auto line = juce::Rectangle<int> (left.getX(), r.getY() + v * rowH, left.getWidth(), rowH).reduced (0, 1);
        auto& row = rows[(size_t) v];
        line.removeFromRight (5);   // luft till stegtråget
        row.drag->setBounds (line.removeFromRight (23));
        line.removeFromRight (2);
        row.len.setBounds (line.removeFromRight (60));
        line.removeFromRight (3);
        row.mute.setBounds (line.removeFromRight (40));
        line.removeFromRight (3);
        row.seq.setBounds (line);
    }

    {
        auto row = right.removeFromTop (24);
        nextKit.setBounds (row.removeFromRight (26));
        row.removeFromRight (2);
        prevKit.setBounds (row.removeFromRight (26));
        row.removeFromRight (4);
        kitBox.setBounds (row);
    }
    right.removeFromTop (5);
    {
        auto row = right.removeFromTop (24);
        for (auto& b : slotButtons)
            b.setBounds (row.removeFromLeft (41).reduced (1, 0));
        chainButton.setBounds (row.withTrimmedLeft (4).reduced (1, 0));
    }
    right.removeFromTop (5);
    for (size_t first : { (size_t) 0, (size_t) 3 })
    {
        auto row = right.removeFromTop (24);
        const int w = row.getWidth() / 3;
        for (size_t i = first; i < first + 3; ++i)
            modeButtons[i].setBounds (row.removeFromLeft (w).reduced (1, 0));
        right.removeFromTop (2);
    }
    lockBox.setVisible (grid.mode == EditMode::lock);
    if (lockBox.isVisible())
    {
        right.removeFromTop (3);
        lockBox.setBounds (right.removeFromTop (24));
    }
    right.removeFromTop (5);
    rangeMode.setBounds (right.removeFromTop (24));
    right.removeFromTop (4);
    auto bars = right.removeFromTop (24);
    fromLabel.setBounds (bars.removeFromLeft (64));
    fromBar.setBounds (bars.removeFromLeft (84).reduced (2, 0));
    toLabel.setBounds (bars.removeFromLeft (46));
    toBar.setBounds (bars.reduced (2, 0));
    auto buttons = right.removeFromBottom (26);
    const int bw = buttons.getWidth() / 3;
    allOn.setBounds (buttons.removeFromLeft (bw).reduced (1, 0));
    rerollButton.setBounds (buttons.removeFromLeft (bw).reduced (1, 0));
    clearButton.setBounds (buttons.reduced (1, 0));
    right.removeFromBottom (5);
    right.removeFromTop (3);
    // I läget Lock tar rattvalet den här radens plats.
    midiFirst.setVisible (! lockBox.isVisible());
    mapButton.setVisible (! lockBox.isVisible());
    if (midiFirst.isVisible())
    {
        auto row = right.removeFromBottom (24);
        midiFirst.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (1, 0));
        mapButton.setBounds (row.reduced (1, 0));
        right.removeFromBottom (3);
    }
    dragTracks.setBounds (right.removeFromBottom (right.getHeight() * 9 / 20));
    dragAll.setBounds (right);
}

// Kopplar längdvalet till projektet. Görs om när ett sparat läge laddats: då är trädet ett nytt.
void SeqPanel::bindRange()
{
    auto& st = processor.apvts.state;
    if (! st.hasProperty ("exportRange")) st.setProperty ("exportRange", 1, nullptr);
    if (! st.hasProperty ("exportFrom"))  st.setProperty ("exportFrom", 1, nullptr);
    if (! st.hasProperty ("exportTo"))    st.setProperty ("exportTo", 5, nullptr);
    rangeMode.getSelectedIdAsValue().referTo (st.getPropertyAsValue ("exportRange", nullptr));
    fromBar.getValueObject().referTo (st.getPropertyAsValue ("exportFrom", nullptr));
    toBar.getValueObject().referTo (st.getPropertyAsValue ("exportTo", nullptr));
}

bool SeqPanel::refresh()
{
    const bool moving = grid.refresh();
    refreshSlots();
    if (const int prog = processor.programChangeCounter.load(); prog != lastProgram)
    {
        lastProgram = prog;
        bindRange();
        showCurrentKit();
    }
    const auto range = computeRange();
    mapButton.setToggleState (processor.sectionMap.load(), juce::dontSendNotification);
    if (const bool resting = processor.isResting(); range.label != lastLabel || resting != lastResting)
    {
        lastResting = resting;
        lastLabel = range.label;
        dragAll.repaint();
    }
    return moving;
}
} // namespace ad6::ui

//==============================================================================
Ad6Editor::Ad6Editor (Ad6Processor& p) : AudioProcessorEditor (&p), processor (p), seqPanel (p)
{
    using namespace ad6::ui;
    setLookAndFeel (&lnf);

    for (int v = 0; v < dsp::numVoices; ++v)
    {
        strips.push_back (std::make_unique<VoiceStrip> (p, v));
        content.addAndMakeVisible (*strips.back());
    }
    globals.push_back (std::make_unique<Control> (p.apvts, pid::master, "Volume", colours::accent2, false));
    for (auto& c : globals)
        content.addAndMakeVisible (*c);
    // Rumble: kicken in i en mörk efterklang, lågpass, mättning och ducking.
    rumbleControls.push_back (std::make_unique<Control> (p.apvts, pid::rumbleAmt, "Amount", colours::accent2, false));
    rumbleControls.push_back (std::make_unique<Control> (p.apvts, pid::rumbleDecay, "Decay", colours::accent2, false));
    rumbleControls.push_back (std::make_unique<Control> (p.apvts, pid::rumbleTone, "Tone", colours::accent2, false));
    rumbleControls.push_back (std::make_unique<Control> (p.apvts, pid::rumbleDrive, "Drive", colours::accent2, false));
    rumbleControls.push_back (std::make_unique<Control> (p.apvts, pid::rumbleDuck, "Duck", colours::accent2, false));
    for (auto& c : rumbleControls)
    {
        c->setKnobSize (34);   // ryms i fickan
        content.addAndMakeVisible (*c);
    }
    content.addAndMakeVisible (seqPanel);
    brandHotspot.setTooltip (juce::String::fromUTF8 ("ijoli instruments  \xc2\xb7  AD-6 ver.") + AD6_VERSION);
    content.addAndMakeVisible (brandHotspot);
    buildGuide();
    addAndMakeVisible (content);
    content.setInterceptsMouseClicks (false, true);

    // Panelerna skapades före setLookAndFeel: bygg om alla barn med vårt skin.
    sendLookAndFeelChange();

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    setResizeLimits (baseWidth / 2, baseHeight / 2, baseWidth * 2, baseHeight * 2);
    setSize (baseWidth, baseHeight);
    setOpaque (true);
    clock = std::make_unique<ijoli::look::Clock> (*this, [this] (bool visible) { return tick (visible); });
    if (processor.licence.locked()) { logoButton->onClick(); guide->showLicence (true); }
}

// Hjälpsidan bakom ijoli-loggan.
void Ad6Editor::buildGuide()
{
    using namespace ad6::ui;
    auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
    ijoli::guide::Setup setup { "AD-6", AD6_VERSION, text (Ad6Assets::guide_txt, Ad6Assets::guide_txtSize), text (Ad6Assets::together_txt, Ad6Assets::together_txtSize),
                               text (Ad6Assets::controls_txt, Ad6Assets::controls_txtSize), {}, {} };
    setup.licence = &processor.licence;
    setup.presetName = [this] { const auto u = processor.getUserKitName(); return u.isNotEmpty() ? u : processor.getProgramName (processor.getCurrentProgram()); };
    setup.extra = [this]
    {
        // Det valda mönstret: X = starkt slag, x = mellan, o = svagt, . = tyst.
        juce::String s ("PATTERN " + patternNames[processor.getSelectedSlot()] + " (X loud, x medium, o soft, . silent; one character per step)\n");
        const auto& pat = processor.getPattern();
        for (int v = 0; v < dsp::numVoices; ++v)
        {
            s << juce::String (voiceInfo[(size_t) v].shortName) << ": ";
            const int len = juce::jlimit (1, 32, (int) processor.apvts.getRawParameterValue (pid::id (v, pid::sLen))->load());
            for (int i = 0; i < len; ++i)
            {
                const float vel = pat.velocity[(size_t) v][(size_t) i].load();
                s << (! pat.on[(size_t) v][(size_t) i].load() ? "." : vel > 0.85f ? "X" : vel > 0.5f ? "x" : "o");
            }
            s << "\n";
        }
        return s;
    };
    ijoli::guide::Style style { colours::metal, colours::text, colours::dimText, colours::hairline, colours::dispGlass, colours::dispOn, colours::blackPlastic,
                               juce::Colour (0xffebe5d4), [] (float h) { return panelFont (h, false); }, [] (float h) { return panelFont (h, true); }, headFont, monoFont };
    guide = std::make_unique<ijoli::guide::Panel> (processor, std::move (setup), std::move (style));
    logoButton = std::make_unique<ijoli::guide::LogoButton> (colours::text);
    guide->onClose = [this] { logoButton->setOpen (false); };
    guide->onUnlocked = [this] { background.invalidate(); repaint(); };
    logoButton->onClick = [this]
    {
        if (guide->isVisible()) { guide->close(); return; }
        logoButton->setOpen (true);
        guide->open();
    };
    content.addChildComponent (*guide);
    content.addAndMakeVisible (*logoButton);
}

Ad6Editor::~Ad6Editor()
{
    setLookAndFeel (nullptr);
}

void Ad6Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0d0e0e));
    background.draw (g, getWidth(), getHeight(), [this] (juce::Graphics& bg, float pixelScale) { paintBackground (bg, pixelScale); });
}

// Allt som står still. Ritas en gång per storlek (BackgroundCache), aldrig under spelning.
void Ad6Editor::paintBackground (juce::Graphics& g, float pixelScale)
{
    using namespace ad6::ui;
    const float zoom = (float) getWidth() / (float) baseWidth, px = pixelScale * zoom;   // bildpunkter per panelenhet
    g.addTransform (content.getTransform());
    g.setColour (juce::Colour (0xff0d0e0e));
    g.fillRect (0, 0, baseWidth, baseHeight);
    if (plateTile.isNull() || ! juce::approximatelyEqual (plateTileScale, px))
    {
        plateTile = ijoli::look::makeTile (ijoli::look::Texture::hammer, px);
        plateTileScale = px;
    }

    auto unit = [&] (int y, int h)
    {
        const auto r = juce::Rectangle<int> (earW, y, innerW, h).toFloat();
        ijoli::look::drawPlate (g, r, hammer, plateTile, px);
        for (auto p : { r.getTopLeft().translated (8.0f, 9.0f), r.getTopRight().translated (-9.0f, 9.0f),
                        r.getBottomLeft().translated (8.0f, -9.0f), r.getBottomRight().translated (-9.0f, -9.0f) })
            ijoli::look::drawScrew (g, p, 4.4f, 0.4f + p.x * 0.01f + p.y * 0.013f);
    };
    unit (0, voicesH);
    unit (voicesH + unitGap, seqH);

    // Produktnamn uppe till vänster, ijoli-märket uppe till höger. Versionen svagt nere i hörnet.
    drawBrandHeader (g, juce::Rectangle<float> ((float) earW + 28.0f, 16.0f, 400.0f, 44.0f), "AD-6", processor.licence.tagline ("ANALOG DRUM MACHINE"));
    drawLogo (g, { (float) (earW + innerW) - 28.0f, 14.0f }, 36.0f);
    g.setFont (panelFont (9.0f, false));
    g.setColour (colours::dimText.withAlpha (0.5f));
    g.drawText ("ver." AD6_VERSION, juce::Rectangle<float> ((float) (earW + innerW) - 90.0f, (float) (voicesH + unitGap + seqH) - 16.0f, 60.0f, 12.0f),
                juce::Justification::centredRight);

    // RUMBLE: fräst ficka med rubriken till vänster. En ficka per ljud.
    ijoli::look::drawRecess (g, rumbleArea.toFloat().reduced (1.0f, 1.5f), 4.0f, 0.055f, 0.5f);
    g.setFont (headFont (12.0f));
    g.setColour (colours::text);
    g.drawText ("RUMBLE", rumbleArea.withWidth (96).withTrimmedLeft (11), juce::Justification::centredLeft, false);
    for (auto& s : strips)
        ijoli::look::drawRecess (g, s->getBounds().toFloat().reduced (2.5f, 0.0f).withTrimmedTop (4.0f).withTrimmedBottom (2.0f), 4.0f, 0.055f, 0.5f);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::translation (seqPanel.getPosition()));
        seqPanel.paintStatic (g);
    }
    drawStaticParts (g, content, content, guide.get());
}

void Ad6Editor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content.setBounds (0, 0, baseWidth, baseHeight);
    content.setTransform (juce::AffineTransform::scale (scale));

    brandHotspot.setBounds (earW + 24, 12, 260, 44);
    logoButton->setBounds (earW + innerW - 72, 11, 50, 42);
    background.windowResized();
    background.invalidate();
    guide->setBounds (earW + 12, 66, innerW - 24, baseHeight - 78);
    auto top = juce::Rectangle<int> (earW, 0, innerW, voicesH).reduced (12, 6);
    auto header = top.removeFromTop (56);
    header.removeFromLeft (300);
    header.removeFromRight (58);   // plats för ijoli-märket
    for (auto it = globals.rbegin(); it != globals.rend(); ++it)
        (*it)->setBounds (header.removeFromRight (70));
    header.removeFromRight (24);
    rumbleArea = header.removeFromRight (64 * (int) rumbleControls.size() + 96);
    {
        auto r = rumbleArea;
        r.removeFromLeft (96);   // rubrik
        for (auto& c : rumbleControls)
            c->setBounds (r.removeFromLeft (64));
    }

    const int w = top.getWidth() / dsp::numVoices;
    for (auto& s : strips)
        s->setBounds (top.removeFromLeft (w));

    seqPanel.setBounds (juce::Rectangle<int> (earW, voicesH + unitGap, innerW, seqH).reduced (12, 6));
}

bool Ad6Editor::tick (bool visible)
{
    processor.collectGarbage();
    if (! visible)
        return false;
    if (background.settled())
        repaint();
    bool moving = false;
    for (auto& s : strips)
        moving = s->refresh() || moving;
    return seqPanel.refresh() || moving;
}
