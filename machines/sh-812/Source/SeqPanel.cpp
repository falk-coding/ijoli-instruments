#include "SeqPanel.h"

namespace sh812::ui
{
namespace
{
    constexpr float rowWeights[] { 1.0f, 0.8f, 0.8f, 1.5f, 1.0f, 1.0f };
    const char* rowNames[] { "Step", "Accent", "Tie", "Pitch", "Prob", "Gate" };

    void markDirty (Sh812Processor& p)
    {
        p.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    }

    juce::String formatBar (double ppq, double barPpq)
    {
        const double b = ppq / barPpq + 1.0;
        return std::abs (b - std::round (b)) < 0.01 ? juce::String (juce::roundToInt (b)) : juce::String (b, 2);
    }
}

//==============================================================================
StepGrid::StepGrid (Sh812Processor& p) : processor (p)
{
    setRepaintsOnMouseActivity (false);
    lastColumns.fill (-1);
}

int StepGrid::laneLength (int row) const
{
    const auto s = processor.currentSeqSettings();
    if (row == rowAccent) return s.accentLength;
    if (row == rowGate) return s.gateLength;
    return s.length;
}

bool StepGrid::needsPages() const
{
    const auto s = processor.currentSeqSettings();
    return std::max ({ s.length, s.accentLength, s.gateLength }) > seq::baseSteps;
}

int StepGrid::playingPage() const
{
    const auto step = processor.getCurrentStep();
    const auto s = processor.currentSeqSettings();
    return step >= 0 ? (int) (seq::cycleStep (step, s) % s.length) / seq::baseSteps : -1;
}

// step = kolumnen på sidan (0-31).
juce::Rectangle<float> StepGrid::cell (int row, int step) const
{
    float total = 0.0f;
    for (auto w : rowWeights) total += w;

    const float h = (float) getHeight();
    float y = 0.0f;
    for (int r = 0; r < row; ++r)
        y += h * rowWeights[r] / total;

    const float colW = (float) (getWidth() - labelWidth) / (float) seq::baseSteps;
    return { (float) labelWidth + (float) step * colW, y, colW, h * rowWeights[row] / total };
}

int StepGrid::stepAt (float x) const
{
    const float colW = (float) (getWidth() - labelWidth) / (float) seq::baseSteps;
    if (x < (float) labelWidth)
        return -1;
    return page * seq::baseSteps + juce::jlimit (0, seq::baseSteps - 1, (int) ((x - (float) labelWidth) / colW));
}

int StepGrid::rowAt (float y) const
{
    for (int r = 0; r < numRows; ++r)
        if (cell (r, 0).contains (cell (r, 0).getX() + 1.0f, y))
            return r;
    return numRows - 1;
}

namespace
{
    constexpr float stepGlow = 19.0f, stepGlowPlaying = 28.0f;
    juce::Rectangle<float> padIn (juce::Rectangle<float> cell) { return cell.reduced (1.0f, 0.0f).withTrimmedTop (1.0f).withTrimmedBottom (1.4f); }

    // Tänd bärnstenstangent.
    void drawLitPad (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour lit, float alpha)
    {
        const auto top = r.reduced (0.6f, 0.0f).withTrimmedTop (0.5f).withTrimmedBottom (2.5f);
        auto q = juce::ColourGradient::vertical (ijoli::look::shade (lit, 0.3f).withAlpha (alpha), top.getY(), ijoli::look::shade (lit, -0.24f).withAlpha (alpha), top.getBottom());
        q.addColour (0.25, lit.withAlpha (alpha));
        g.setGradientFill (q);
        g.fillRoundedRectangle (top, 1.8f);
    }
}

void StepGrid::paintBed (juce::Graphics& g) const
{
    const auto last = cell (numRows - 1, 0);
    ijoli::look::drawRecess (g, juce::Rectangle<float>::leftTopRightBottom ((float) labelWidth, 0.0f, (float) getWidth(), last.getBottom()).expanded (3.0f, 2.0f), 4.0f, 0.74f, 0.2f);
    g.setFont (panelFont (12.0f).withExtraKerningFactor (0.08f));
    for (int row = 0; row < numRows; ++row)
    {
        const auto first = cell (row, 0);
        g.setColour (colours::text);
        g.drawText (juce::String (rowNames[row]).toUpperCase(), juce::Rectangle<float> (0.0f, first.getY(), (float) labelWidth - 9.0f, first.getHeight()), juce::Justification::centredRight);
        for (int col = 0; col < seq::baseSteps; ++col)
        {
            const auto r = padIn (cell (row, col));
            if (row <= rowTie)
            {
                ijoli::look::drawPad (g, r, ijoli::look::padColour (col));
                continue;
            }
            // Värderaderna är smala skenor att dra i: försänkta, var fjärde steg lite ljusare.
            g.setColour (ijoli::look::padColour (col).withMultipliedBrightness (0.62f));
            g.fillRoundedRectangle (r, 1.5f);
            g.setGradientFill (juce::ColourGradient::vertical (ijoli::look::black (0.5f), r.getY(), ijoli::look::black (0.0f), r.getY() + 5.0f));
            g.fillRect (r.withHeight (5.0f));
        }
    }
}

std::array<int, StepGrid::numRows> StepGrid::playColumns() const
{
    std::array<int, numRows> out;
    out.fill (-1);
    if (const auto raw = processor.getCurrentStep(); raw >= 0)
    {
        const auto step = seq::cycleStep (raw, processor.currentSeqSettings());
        for (int row = 0; row < numRows; ++row)
            if (const int i = (int) (step % laneLength (row)); i / seq::baseSteps == page)
                out[(size_t) row] = i % seq::baseSteps;
    }
    return out;
}

void StepGrid::paint (juce::Graphics& g)
{
    auto& pat = processor.getPattern();
    const auto play = playColumns();
    const auto dirty = [&g] (juce::Rectangle<float> r) { return g.clipRegionIntersects (r.getSmallestIntegerContainer()); };

    // Skenet från tända steg faller på grannarna, så det ritas först.
    for (int row : { (int) rowOn, (int) rowAccent })
        for (int col = 0; col < seq::baseSteps; ++col)
        {
            const int i = page * seq::baseSteps + col;
            if (i >= laneLength (row) || ! (row == rowOn ? pat.on : pat.accent)[(size_t) i].load())
                continue;
            const bool now = col == play[(size_t) row];
            const float rad = now ? stepGlowPlaying : stepGlow;
            const auto c = cell (row, col).getCentre();
            if (dirty (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c)))
                ijoli::look::blot (g, c, rad, ijoli::look::amberLight.withAlpha (now ? 0.45f : 0.2f));
        }

    for (int row = 0; row < numRows; ++row)
    {
        const int visible = juce::jlimit (0, seq::baseSteps, laneLength (row) - page * seq::baseSteps);
        if (visible < seq::baseSteps)   // steg utanför längden är mörka
        {
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRect (cell (row, visible).withRight ((float) getWidth()));
        }

        for (int col = 0; col < seq::baseSteps; ++col)
        {
            if (! dirty (cell (row, col)))
                continue;
            const auto idx = (size_t) (page * seq::baseSteps + col);
            const auto r = padIn (cell (row, col));
            const float alpha = col < visible ? 1.0f : 0.28f;
            const bool now = col == play[(size_t) row];
            const auto lit = now ? juce::Colour (0xffffb960) : juce::Colour (0xffe29140);

            switch (row)
            {
                case rowOn:
                    if (pat.on[idx].load()) drawLitPad (g, r, lit, alpha);
                    break;
                case rowAccent:
                    if (pat.accent[idx].load()) drawLitPad (g, r, lit, alpha);
                    break;
                case rowTie:
                    if (pat.tie[idx].load())
                    {
                        g.setColour (colours::text.withAlpha (0.9f * alpha));
                        g.fillRect (r.withHeight (3.0f).withCentre (r.getCentre()).expanded (1.0f, 0.0f));
                    }
                    break;
                case rowPitch:
                {
                    const int p = pat.pitch[idx].load();
                    const float mid = r.getCentreY(), y2 = mid - (r.getHeight() * 0.5f - 2.0f) * (float) p / 24.0f;
                    g.setColour (colours::dimText.withAlpha (0.3f));
                    g.fillRect (r.getX() + 2.0f, mid - 0.5f, r.getWidth() - 4.0f, 1.0f);
                    if (p != 0)
                    {
                        g.setColour (colours::text.withAlpha (0.5f * alpha));
                        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (r.getX() + 3.0f, std::min (mid, y2), r.getRight() - 3.0f, std::max (mid, y2)));
                        g.setColour (ijoli::look::shade (ijoli::look::amberText, 0.25f).withAlpha (alpha));
                        g.setFont (panelFont (11.5f));
                        g.drawText ((p > 0 ? "+" : "") + juce::String (p), r, juce::Justification::centred);
                    }
                    break;
                }
                case rowProb:
                case rowGate:
                {
                    const float v = row == rowProb ? pat.prob[idx].load() : pat.gate[idx].load();
                    g.setColour ((row == rowProb ? colours::text : colours::lampAmber).withAlpha ((row == rowProb ? 0.5f : 0.7f) * alpha));
                    g.fillRect (r.reduced (2.5f, 2.0f).withTrimmedTop ((r.getHeight() - 4.0f) * (1.0f - v)));
                    break;
                }
                default:
                    break;
            }

            if (now)
            {
                g.setColour (juce::Colour (0xffffeecd).withAlpha (0.24f));
                g.fillRoundedRectangle (r, 2.0f);
            }
        }
    }
}

void StepGrid::applyAt (const juce::MouseEvent& e, bool isDown)
{
    auto& pat = processor.getPattern();
    const auto pos = e.position;
    const int step = stepAt (pos.x);
    if (step < 0)
        return;
    const auto idx = (size_t) step;

    if (isDown)
    {
        dragRow = rowAt (pos.y);
        dragStep = step;
        startPitch = pat.pitch[idx].load();
        if (dragRow == rowOn) paintValue = ! pat.on[idx].load();
        if (dragRow == rowAccent) paintValue = ! pat.accent[idx].load();
        if (dragRow == rowTie) paintValue = ! pat.tie[idx].load();
    }

    auto valueFromY = [&] (float min)
    {
        const auto r = cell (dragRow, 0);
        return juce::jlimit (min, 1.0f, 1.0f - (pos.y - r.getY()) / r.getHeight());
    };

    switch (dragRow)
    {
        case rowOn:     pat.on[idx] = paintValue; break;
        case rowAccent: pat.accent[idx] = paintValue; break;
        case rowTie:    pat.tie[idx] = paintValue; break;
        case rowPitch:
        {
            const int dy = juce::roundToInt ((float) e.getDistanceFromDragStartY() / 5.0f);
            pat.pitch[(size_t) dragStep] = juce::jlimit (-24, 24, startPitch - dy);
            break;
        }
        case rowProb:   pat.prob[idx] = std::round (valueFromY (0.0f) * 100.0f) / 100.0f; break;
        case rowGate:   pat.gate[idx] = std::round (valueFromY (0.05f) * 100.0f) / 100.0f; break;
        default: break;
    }

    markDirty (processor);
    repaint();
}

void StepGrid::mouseDown (const juce::MouseEvent& e) { applyAt (e, true); }
void StepGrid::mouseDrag (const juce::MouseEvent& e) { applyAt (e, false); }

void StepGrid::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int step = stepAt (e.position.x);
    if (step < 0)
        return;
    auto& pat = processor.getPattern();
    const auto idx = (size_t) step;
    switch (rowAt (e.position.y))
    {
        case rowPitch: pat.pitch[idx] = 0; break;
        case rowProb:  pat.prob[idx] = 1.0f; break;
        case rowGate:  pat.gate[idx] = 0.5f; break;
        default: return;
    }
    markDirty (processor);
    repaint();
}

bool StepGrid::updatePlayhead()
{
    const auto now = playColumns();
    if (now == lastColumns)
        return processor.getCurrentStep() >= 0;
    for (int row = 0; row < numRows; ++row)
        if (const auto i = (size_t) row; now[i] != lastColumns[i])
            for (int col : { lastColumns[i], now[i] })
                if (col >= 0)
                {
                    const auto c = cell (row, col);
                    repaint ((row <= rowAccent ? juce::Rectangle<float> (stepGlowPlaying * 2.0f, stepGlowPlaying * 2.0f).withCentre (c.getCentre()) : c).getSmallestIntegerContainer());
                }
    lastColumns = now;
    return true;
}

//==============================================================================
StepsControl::StepsControl (juce::AudioProcessorValueTreeState& apvts, const char* baseId, const char* extraId, const juce::String& text)
    : base (*apvts.getParameter (baseId)), extra (*apvts.getParameter (extraId))
{
    label.setText (text.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (panelFont (11.0f).withExtraKerningFactor (0.06f));
    label.setColour (juce::Label::textColourId, colours::text);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    slider.setName (baseId);
    slider.setColour (juce::Slider::rotarySliderFillColourId, colours::accent2);
    slider.setRange (1.0, (double) seq::maxSteps, 1.0);
    slider.setDoubleClickReturnValue (true, 16.0);
    slider.setPopupDisplayEnabled (true, true, nullptr, 1500);
    slider.setMouseDragSensitivity (260);
    slider.setTooltip (base.getName (64) + ", 1 to 64 (double-click = default)");
    addAndMakeVisible (slider);

    baseAttachment = std::make_unique<juce::ParameterAttachment> (base, [this] (float) { read(); });
    extraAttachment = std::make_unique<juce::ParameterAttachment> (extra, [this] (float) { read(); });
    slider.onDragStart = [this] { dragging = true; baseAttachment->beginGesture(); extraAttachment->beginGesture(); };
    slider.onDragEnd = [this] { baseAttachment->endGesture(); extraAttachment->endGesture(); dragging = false; };
    slider.onValueChange = [this] { write ((int) slider.getValue()); };
    read();
}

void StepsControl::read()
{
    if (! writing)
        slider.setValue (base.convertFrom0to1 (base.getValue()) + extra.convertFrom0to1 (extra.getValue()), juce::dontSendNotification);
}

void StepsControl::write (int steps)
{
    const juce::ScopedValueSetter<bool> guard (writing, true);
    const auto b = (float) std::min (steps, seq::baseSteps), x = (float) std::max (0, steps - seq::baseSteps);
    if (dragging)
    {
        baseAttachment->setValueAsPartOfGesture (b);
        extraAttachment->setValueAsPartOfGesture (x);
    }
    else
    {
        baseAttachment->setValueAsCompleteGesture (b);
        extraAttachment->setValueAsCompleteGesture (x);
    }
}

void StepsControl::setSteps (int steps) { slider.setValue (steps, juce::sendNotificationSync); }

void StepsControl::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromBottom (17));
    const int size = std::min (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (size, size));
}

//==============================================================================
DragBox::DragBox (Sh812Processor& p) : processor (p)
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip ("Drag to a MIDI track in your DAW. The sequencer is then switched off to avoid doubled notes.");
}

void DragBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    ijoli::look::drawRecess (g, r, 4.0f, 0.2f, 0.2f);
    if (dragging)
    {
        g.setColour (colours::lampAmber.withAlpha (0.2f));
        g.fillRoundedRectangle (r, 4.0f);
    }

    juce::Path border;
    border.addRectangle (r.reduced (5.0f));
    const float dashes[] { 7.0f, 4.0f };
    juce::Path dashed;
    juce::PathStrokeType (1.3f).createDashedStroke (dashed, border, dashes, 2);
    g.setColour (colours::text.withAlpha (0.45f));
    g.fillPath (dashed);

    const auto range = getRange ? getRange() : Range {};
    auto text = r.reduced (12.0f);
    g.setColour (colours::text);
    g.setFont (panelFont (18.0f).withExtraKerningFactor (0.1f));
    g.drawText (juce::String::fromUTF8 ("\xe2\x87\xa2  DRAG MIDI TO DAW"), text.removeFromTop (text.getHeight() * 0.42f),
                juce::Justification::centredBottom);
    text.removeFromTop (6.0f);
    g.setColour (colours::dimText);
    g.setFont (panelFont (13.0f, false));
    g.drawFittedText (range.label, text.toNearestInt().withTrimmedTop (4), juce::Justification::centredTop, 2);
}

void DragBox::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ! getRange)
        return;

    dragging = true;
    repaint();

    const auto range = getRange();
    const auto file = processor.writeMidiExport (range.from, range.to, range.fileName);
    if (! file.existsAsFile())
    {
        dragging = false;
        return;
    }

    auto* proc = &processor;
    juce::Component::SafePointer<DragBox> safe (this);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this, [proc, safe]
    {
        // Släppt på vårt eget fönster = ångrat.
        if (safe != nullptr && ! safe->getTopLevelComponent()->getScreenBounds().contains (juce::Desktop::getMousePosition()))
            proc->sequencerExported();
        if (safe != nullptr)
        {
            safe->dragging = false;
            safe->repaint();
        }
    });
}

void DragBox::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    repaint();
}

//==============================================================================
SeqPanel::SeqPanel (Sh812Processor& p) : processor (p), grid (p), poly (p), dragBox (p)
{
    auto add = [this] (const char* id, const char* label, bool isChoice)
    {
        controls.push_back (std::make_unique<Control> (processor.apvts, id, label, colours::accent2, isChoice));
        addAndMakeVisible (*controls.back());
        controlOrder.push_back (controls.back().get());
    };
    auto addSteps = [this] (const char* id, const char* extraId, const char* label)
    {
        stepControls.push_back (std::make_unique<StepsControl> (processor.apvts, id, extraId, label));
        addAndMakeVisible (*stepControls.back());
        controlOrder.push_back (stepControls.back().get());
    };

    add (pid::seqMode, "Mode", true);
    add (pid::seqRate, "Rate", true);
    add (pid::seqSwing, "Swing", false);
    add (pid::seqGate, "Gate", false);
    add (pid::arpOrder, "Arp", true);
    add (pid::arpOctaves, "Octaves", false);
    addSteps (pid::seqLength, pid::seqLengthX, "Steps");
    addSteps (pid::seqAccLen, pid::seqAccLenX, "Acc steps");
    addSteps (pid::seqGateLen, pid::seqGateLenX, "Gate steps");
    add (pid::seqLatch, "Latch", true);
    add (pid::seqMidiOut, "MIDI out", true);
    add (pid::polyOn, "Polyrhythm", true);
    add (pid::polyBars, "Cycle bars", false);

    addAndMakeVisible (grid);
    addChildComponent (poly);

    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::songEvolve, "Evolve", colours::accent2, false));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::songFills, "Fills", colours::accent2, false));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::songPhrase, "Phrase", colours::accent2, true));
    songControls.push_back (std::make_unique<Control> (processor.apvts, pid::arrForm, "Form", colours::accent2, true));
    for (auto& c : songControls)
        addAndMakeVisible (*c);
    chordControls.push_back (std::make_unique<Control> (processor.apvts, pid::chordProg, "Progression", colours::accent2, true));
    chordControls.push_back (std::make_unique<Control> (processor.apvts, pid::chordMode, "Scale", colours::accent2, true));
    chordControls.push_back (std::make_unique<Control> (processor.apvts, pid::chordBars, "Change", colours::accent2, true));
    for (auto& c : chordControls)
        addAndMakeVisible (*c);

    // Snabbval för Polyrytm (ersätter Euclid-raden när läget är på).
    struct Ratio { const char* text; juce::String tip; std::function<void()> apply; };
    const std::vector<Ratio> ratios {
        { "4:3", "4 against 3", [this] { poly.applySetup ({ { true, 0, 4, 16, 0 }, { true, 0, 3, 16, 7 } }); } },
        { "3:2", "3 against 2", [this] { poly.applySetup ({ { true, 0, 3, 16, 0 }, { true, 0, 2, 16, 12 } }); } },
        { "5:4", "5 against 4", [this] { poly.applySetup ({ { true, 0, 4, 16, 0 }, { true, 0, 5, 16, 7 } }); } },
        { "7:4", "7 against 4", [this] { poly.applySetup ({ { true, 0, 4, 16, -12 }, { true, 0, 7, 16, 0 } }); } },
        { "Div", juce::String::fromUTF8 ("Clock dividers \xc3\xb7" "2 \xc3\xb7" "3 \xc3\xb7" "5 \xc3\xb7" "7 of Rate"),
          [this] { poly.applySetup ({ { true, 1, 2, 16, 0 }, { true, 1, 3, 16, 7 }, { true, 1, 5, 16, -12 }, { true, 1, 7, 16, 12 } }); } },
        { "Init", "Reset all lanes", [this] { poly.resetAll(); } },
    };
    for (const auto& r : ratios)
    {
        auto b = std::make_unique<juce::TextButton> (r.text);
        b->setTooltip (r.tip);
        b->onClick = r.apply;
        addChildComponent (*b);
        ratioButtons.push_back (std::move (b));
    }

    dragBox.getRange = [this] { return computeRange(); };
    addAndMakeVisible (dragBox);

    rangeMode.addItem ("Length: DAW locators", 1);
    rangeMode.addItem ("Length: from/to bar", 2);
    addAndMakeVisible (rangeMode);

    for (auto* s : { &fromBar, &toBar })
    {
        s->setRange (1.0, 999.0, 1.0);
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 22);
        s->setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
        s->onValueChange = [this] { dragBox.repaint(); };
        addAndMakeVisible (*s);
    }
    rangeMode.onChange = [this] { dragBox.repaint(); };

    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (panelFont (13.0f));
        l.setColour (juce::Label::textColourId, colours::text.withAlpha (0.85f));
        l.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (l);
    };
    setupLabel (fromLabel, "From");
    setupLabel (toLabel, "To");
    setupLabel (hitsLabel, "Hits");
    setupLabel (rotateLabel, "Rot");

    setupLabel (meetLabel, "MEET EVERY");
    meetLabel.setFont (panelFont (12.0f).withExtraKerningFactor (0.08f));
    const juce::String meetTip ("The pattern starts over from step 1 this often, counted from bar 1. Set the same number in every SH-812, and different pattern lengths always meet again.");
    meetLabel.setTooltip (meetTip);
    meetBars.setTooltip (meetTip);
    meetBars.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 66, 22);
    meetBars.setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
    meetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, pid::meetBars, meetBars);
    addAndMakeVisible (meetBars);
    meetInfo.setFont (monoFont (11.5f));
    meetInfo.getProperties().set ("glass", true);
    addAndMakeVisible (meetInfo);
    meetFix.setTooltip ("Changes Steps to the nearest length that comes out even");
    meetFix.onClick = [this]
    {
        if (meetSuggestion <= 0)
            return;
        // Accenter och gate följer med om de hade samma längd som mönstret.
        const auto s = processor.currentSeqSettings();
        const int target = meetSuggestion;
        if (s.accentLength == s.length) stepControls[1]->setSteps (target);
        if (s.gateLength == s.length)   stepControls[2]->setSteps (target);
        stepControls[0]->setSteps (target);
        refreshMeet();
    };
    addChildComponent (meetFix);
    for (auto* b : { &pageA, &pageB })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (812);
        b->setTooltip ("Show steps 1-32 or 33-64. The dot shows where the pattern is playing.");
        b->onClick = [this, b] { grid.setPage (b == &pageB ? 1 : 0); refreshMeet(); };
        addChildComponent (*b);
    }

    bypassLabel.setText ("Sequencer off - the clip is in your DAW", juce::dontSendNotification);
    bypassLabel.setFont (panelFont (14.0f));
    bypassLabel.setColour (juce::Label::textColourId, colours::lampRed);
    addChildComponent (bypassLabel);
    reenableButton.onClick = [this] { processor.reenableSequencer(); };
    addChildComponent (reenableButton);

    mapButton.setClickingTogglesState (true);
    mapButton.setTooltip ("Adds a second track to a dragged song: one note where each part starts. It is a map, not music - drop the song on an empty area.");
    mapButton.onClick = [this] { processor.sectionMap = mapButton.getToggleState(); markDirty (processor); };
    addAndMakeVisible (mapButton);

    euclidHits.setRange (0.0, (double) seq::maxSteps, 1.0);
    euclidHits.setValue (5.0, juce::dontSendNotification);
    euclidRotate.setRange (0.0, (double) seq::maxSteps - 1.0, 1.0);
    for (auto* s : { &euclidHits, &euclidRotate })
    {
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 30, 22);
        s->setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
        addAndMakeVisible (*s);
    }

    euclidButton.setTooltip ("Spreads Hits evenly over Steps (Euclidean rhythm)");
    euclidButton.onClick = [this]
    {
        const auto s = processor.currentSeqSettings();
        processor.getPattern().applyEuclid ((int) euclidHits.getValue(), s.length, (int) euclidRotate.getValue());
        markDirty (processor);
        grid.repaint();
    };
    initButton.setTooltip ("Reset the pattern");
    initButton.onClick = [this]
    {
        processor.getPattern().resetSteps();
        markDirty (processor);
        grid.repaint();
    };
    addAndMakeVisible (euclidButton);
    addAndMakeVisible (initButton);

    bindState();
}

void SeqPanel::bindState()
{
    auto& st = processor.apvts.state;
    if (! st.hasProperty ("exportRange")) st.setProperty ("exportRange", 1, nullptr);
    if (! st.hasProperty ("exportFrom"))  st.setProperty ("exportFrom", 1, nullptr);
    if (! st.hasProperty ("exportTo"))    st.setProperty ("exportTo", 17, nullptr);

    updatePolyVisibility();
    refreshMeet();
    poly.repaint();
    rangeMode.getSelectedIdAsValue().referTo (st.getPropertyAsValue ("exportRange", nullptr));
    fromBar.getValueObject().referTo (st.getPropertyAsValue ("exportFrom", nullptr));
    toBar.getValueObject().referTo (st.getPropertyAsValue ("exportTo", nullptr));
    grid.repaint();
    dragBox.repaint();
}

DragBox::Range SeqPanel::computeRange() const
{
    const auto host = processor.getHostInfo();
    const double barPpq = host.timeSigNum * 4.0 / host.timeSigDen;
    DragBox::Range r;
    juce::String prefix;

    if (rangeMode.getSelectedId() != 2 && host.hasLoop)
    {
        r.from = host.loopStart;
        r.to = host.loopEnd;
        r.fromLocators = true;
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
    const double bars = (r.to - r.from) / barPpq;
    const auto barsText = std::abs (bars - std::round (bars)) < 0.01 ? juce::String (juce::roundToInt (bars)) : juce::String (bars, 2);
    r.label = prefix + "Bar " + a + juce::String::fromUTF8 ("\xe2\x80\x93") + b + juce::String::fromUTF8 ("  \xc2\xb7  ") + barsText + " bars";
    r.fileName = "SH-812 Bars " + a + "-" + b + ".mid";
    return r;
}

void SeqPanel::paintStatic (juce::Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat().reduced (4.0f, 3.0f), polyVisible ? "POLYRHYTHM" : "STEP SEQUENCER / ARP");
    for (const auto& [area, title] : { std::pair { songArea, "SONG" }, std::pair { chordArea, "CHORDS" } })
    {
        const auto a = area.toFloat().reduced (1.0f);
        ijoli::look::drawRecess (g, a, 4.0f, 0.12f, 0.16f);
        ijoli::look::drawEngraved (g, title, { a.getX() + 8.0f, a.getY() + 13.0f }, headFont (11.0f), colours::metal, colours::text);
    }
    if (! polyVisible)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::translation (grid.getPosition()));
        grid.paintBed (g);
    }
}

void SeqPanel::resized()
{
    auto r = getLocalBounds().reduced (10, 6);
    r.removeFromTop (22);

    auto right = r.removeFromRight (340);
    r.removeFromRight (10);

    auto controlRow = r.removeFromTop (66);
    const int w = controlRow.getWidth() / (int) controlOrder.size();
    for (auto* c : controlOrder)
        c->setBounds (controlRow.removeFromLeft (w));
    r.removeFromTop (4);
    poly.setBounds (r);
    auto meetRow = r.removeFromBottom (26).withTrimmedTop (3);
    meetLabel.setBounds (meetRow.removeFromLeft (78));
    meetBars.setBounds (meetRow.removeFromLeft (118).reduced (2, 0));
    meetRow.removeFromLeft (4);
    pageB.setBounds (meetRow.removeFromRight (56));
    meetRow.removeFromRight (3);
    pageA.setBounds (meetRow.removeFromRight (56));
    meetRow.removeFromRight (4);
    meetFix.setBounds (meetRow.removeFromRight (66));
    meetRow.removeFromRight (4);
    meetInfo.setBounds (meetRow);
    grid.setBounds (r);

    // LÅT (Song) överst i högerkolumnen.
    songArea = right.removeFromTop (60);
    {
        auto sa = songArea.reduced (0, 1);
        sa.removeFromLeft (54);
        sa.removeFromRight (6);    // luft till fickans kant
        songControls[0]->setBounds (sa.removeFromLeft (52));
        songControls[1]->setBounds (sa.removeFromLeft (52));
        songControls[2]->setBounds (sa.removeFromLeft (82));
        songControls[3]->setBounds (sa);
    }
    right.removeFromTop (4);
    chordArea = right.removeFromTop (54);
    {
        auto ca = chordArea.reduced (0, 2);
        ca.removeFromLeft (66);
        ca.removeFromRight (6);
        chordControls[0]->setBounds (ca.removeFromLeft (108));
        chordControls[1]->setBounds (ca.removeFromLeft (84));
        chordControls[2]->setBounds (ca);
    }
    right.removeFromTop (6);
    rangeMode.setBounds (right.removeFromTop (26));
    right.removeFromTop (4);
    auto barsRow = right.removeFromTop (26);
    fromLabel.setBounds (barsRow.removeFromLeft (70));
    fromBar.setBounds (barsRow.removeFromLeft (100).reduced (2, 0));
    toLabel.setBounds (barsRow.removeFromLeft (64));
    toBar.setBounds (barsRow.removeFromLeft (100).reduced (2, 0));

    auto euclidRow = right.removeFromBottom (26);
    {
        auto rr = euclidRow;
        const int bw = (rr.getWidth() - 4 * ((int) ratioButtons.size() - 1)) / (int) ratioButtons.size();
        for (auto& b : ratioButtons)
        {
            b->setBounds (rr.removeFromLeft (bw));
            rr.removeFromLeft (4);
        }
    }
    hitsLabel.setBounds (euclidRow.removeFromLeft (36));
    euclidHits.setBounds (euclidRow.removeFromLeft (80).reduced (2, 0));
    rotateLabel.setBounds (euclidRow.removeFromLeft (36));
    euclidRotate.setBounds (euclidRow.removeFromLeft (80).reduced (2, 0));
    euclidRow.removeFromLeft (4);
    euclidButton.setBounds (euclidRow.removeFromLeft (56));
    euclidRow.removeFromLeft (4);
    initButton.setBounds (euclidRow);
    right.removeFromBottom (4);

    auto bypassRow = right.removeFromBottom (26);
    mapButton.setBounds (bypassRow.withWidth (130));   // samma rad: byts mot meddelandet när klippet ligger i DAW:en
    reenableButton.setBounds (bypassRow.removeFromRight (130));
    bypassLabel.setBounds (bypassRow);
    right.removeFromBottom (4);
    right.removeFromTop (6);
    dragBox.setBounds (right);
}

void SeqPanel::updatePolyVisibility()
{
    const bool on = processor.apvts.getRawParameterValue (pid::polyOn)->load() > 0.5f;
    if (on == polyVisible && (poly.isVisible() == on))
        return;
    polyVisible = on;
    grid.setVisible (! on);
    poly.setVisible (on);
    for (juce::Component* c : { (juce::Component*) &euclidHits, (juce::Component*) &euclidRotate, (juce::Component*) &hitsLabel,
                                (juce::Component*) &rotateLabel, (juce::Component*) &euclidButton, (juce::Component*) &initButton,
                                (juce::Component*) &meetLabel, (juce::Component*) &meetBars, (juce::Component*) &meetInfo })
        c->setVisible (! on);
    for (auto& b : ratioButtons)
        b->setVisible (on);
    invalidateBackground (*this);   // andra fickor och displayer syns
}

// Texten i Meet-raden: när mötet kommer, och om mönstret går jämnt upp.
void SeqPanel::refreshMeet()
{
    const auto s = processor.currentSeqSettings();
    const bool grids = ! polyVisible;
    const bool pages = grids && grid.needsPages();
    if (! pages)
        grid.setPage (0);
    const int playing = grid.playingPage();
    const juce::String dot = juce::String::fromUTF8 (" \xe2\x80\xa2");
    pageA.setButtonText (playing == 0 ? "1-32" + dot : juce::String ("1-32"));
    pageB.setButtonText (playing == 1 ? "33-64" + dot : juce::String ("33-64"));
    pageA.setToggleState (grid.getPage() == 0, juce::dontSendNotification);
    pageB.setToggleState (grid.getPage() == 1, juce::dontSendNotification);
    pageA.setVisible (pages);
    pageB.setVisible (pages);

    const auto fit = seq::meetFit (s);
    juce::String text;
    int suggestion = 0;
    const juce::String steps (s.length);
    if (s.mode != seq::Mode::seq && s.mode != seq::Mode::arp)
        text = "Sequencer is off";
    else if (s.meetPpq <= 0.0)
    {
        const int bars = seq::barsUntilDownbeat (s);
        text = steps + " steps: back on the bar line " + (bars == 1 ? juce::String ("every bar")
                                                          : bars > 1 ? "every " + juce::String (bars) + " bars" : juce::String ("very rarely"));
    }
    else
    {
        const int meet = juce::roundToInt (s.meetPpq / s.barPpq);
        const double at = std::max (0.0, processor.getCurrentPpq());
        text = "Next meet: bar " + juce::String ((juce::int64) (std::floor (at / s.meetPpq + 1.0e-9) + 1.0) * meet + 1) + ". ";
        if (! fit.grid)
            text << "This Rate misses the bar line";
        else if (fit.length)
            text << steps << " steps come out even";
        else
        {
            text << steps << " steps are cut short there";
            suggestion = fit.suggestion;
        }
    }
    if (meetInfo.getText() != text)
        meetInfo.setText (text, juce::dontSendNotification);
    if (suggestion != meetSuggestion)
    {
        meetSuggestion = suggestion;
        meetFix.setButtonText ("USE " + juce::String (suggestion));
    }
    meetFix.setVisible (grids && suggestion > 0);
}

bool SeqPanel::refresh()
{
    updatePolyVisibility();
    refreshMeet();
    const bool moving = polyVisible ? poly.refresh() : grid.updatePlayhead();

    const auto s = processor.currentSeqSettings();
    const int laneHash = s.length * 10000 + s.accentLength * 100 + s.gateLength;
    if (laneHash != lastLaneHash)
    {
        lastLaneHash = laneHash;
        grid.repaint();
    }

    const auto range = computeRange();
    if (range.label != lastInfo)
    {
        lastInfo = range.label;
        dragBox.repaint();
    }

    mapButton.setToggleState (processor.sectionMap.load(), juce::dontSendNotification);
    const bool showBypass = processor.isBypassedByExport()
                            && processor.currentSeqSettings().mode == seq::Mode::off;
    if (showBypass != lastBypassVisible)
    {
        lastBypassVisible = showBypass;
        bypassLabel.setVisible (showBypass);
        reenableButton.setVisible (showBypass);
        mapButton.setVisible (! showBypass);
    }
    return moving;
}
} // namespace sh812::ui
