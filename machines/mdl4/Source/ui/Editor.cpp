#include "Editor.h"
#include "PlateWork.h"
#include <BinaryData.h>
#include "../music/Theory.h"

namespace mdl4::ui
{
using namespace layout;
namespace look = ijoli::look;
constexpr const PanelLayout& L = kLayout;

namespace
{
    float diameter (Kind k) { return k == Kind::Large ? L.knobLarge : L.knobSmall; }
    const char* kindName (Kind k) { return k == Kind::Large ? "macro" : (k == Kind::Silver ? "silver" : "wing"); }
    juce::Rectangle<float> rect (const Rect& r) { return { r.x, r.y, r.w, r.h }; }
    bool onMacro (float x, float y) { const auto& m = L.sections[3]; return x > m.x && y > m.y; }
}

Panel::Panel (Mdl4Processor& p)
    : proc (p)
{
    setOpaque (true);
    logoImg = assets::image ("logo_mark.png");

    for (const auto& k : L.knobs)
    {
        auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        s->getProperties().set (kKindProp, kindName (k.kind));
        s->setRotaryParameters (kRotStart, kRotEnd, true);
        s->setPopupDisplayEnabled (true, false, this);
        s->setVelocityBasedMode (false);
        s->setMouseDragSensitivity (220);
        s->setDoubleClickReturnValue (true, 0.0); // ersätts av attachment-standardvärdet nedan
        addAndMakeVisible (*s);
        sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, k.param, *s));
        if (auto* prm = proc.apvts.getParameter (k.param))
            s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        sliders.push_back (std::move (s));
    }
    for (const auto& t : L.toggles)
    {
        auto b = std::make_unique<juce::ToggleButton>();
        b->setTitle (juce::String::fromUTF8 (t.label));
        addAndMakeVisible (*b);
        toggleAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, t.param, *b));
        toggles.push_back (std::move (b));
    }
    // ljudluckor
    fieldSlot = std::make_unique<SampleSlot> (proc, mdl4::SampleSlots::field, kSamples.loadW, kSamples.lcdH);
    pulseSlot = std::make_unique<SampleSlot> (proc, mdl4::SampleSlots::pulse, kSamples.loadW, kSamples.lcdH, "pulseSrc");
    addAndMakeVisible (*fieldSlot);
    addAndMakeVisible (*pulseSlot);

    // ACKORD-sidan ligger överst och visas med knappen i topplisten
    chordPage = std::make_unique<ChordPage> (proc);
    addChildComponent (*chordPage);
    pageBtn.setTitle ("CHORDS");
    pageBtn.setClickingTogglesState (true);
    pageBtn.onClick = [this] { guide->close(); showChords (pageBtn.getToggleState()); };
    addAndMakeVisible (pageBtn);
    presetBar = std::make_unique<PresetBar> (proc);
    addAndMakeVisible (*presetBar);

    // Hjälpsidan bakom loggan
    {
        auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
        ijoli::guide::Setup setup { "mdl4", MDL4_VERSION, text (Mdl4Assets::guide_txt, Mdl4Assets::guide_txtSize), text (Mdl4Assets::together_txt, Mdl4Assets::together_txtSize),
                                   text (Mdl4Assets::controls_txt, Mdl4Assets::controls_txtSize), [this] { return proc.getPresetName(); }, {} };
        setup.licence = &proc.licence;
        ijoli::guide::Style style { theme::plate, theme::silk, theme::silkDim, theme::silkDim, theme::dispGlass, theme::dispOn, theme::knobBody, theme::knobMark,
                                   [] (float h) { return theme::labelFont (h, false); }, [] (float h) { return theme::labelFont (h, true); }, theme::headFont, theme::monoFont };
        guide = std::make_unique<ijoli::guide::Panel> (proc, std::move (setup), std::move (style));
        logoBtn = std::make_unique<ijoli::guide::LogoButton> (theme::silk);
        guide->onClose = [this] { logoBtn->setOpen (false); pageChanged(); };
        guide->onUnlocked = [this] { pageChanged(); };
        logoBtn->onClick = [this]
        {
            if (guide->isVisible()) { guide->close(); return; }
            showChords (false);
            logoBtn->setOpen (true);
            guide->open();
            pageChanged();
        };
        addChildComponent (*guide);
        addAndMakeVisible (*logoBtn);
    }

    setSize ((int) L.refW, (int) L.refH);
    if (proc.licence.locked()) { logoBtn->onClick(); guide->showLicence (true); }
}

Panel::~Panel() = default;

bool Panel::pageOpen() const { return chordPage->isVisible() || guide->isVisible(); }
void Panel::pageChanged() { background.invalidate(); repaint(); }
void Panel::showChords (bool on)
{
    pageBtn.setToggleState (on, juce::dontSendNotification);
    chordPage->setVisible (on);
    chordPage->refresh();
    pageChanged();
}

void Panel::resized()
{
    fieldSlot->setBounds (rect (kSamples.fieldSlot).toNearestInt());
    pulseSlot->setBounds (rect (kSamples.pulseSlot).toNearestInt());
    pageBtn.setBounds (rect (kChord.pageButton).withTop (kChord.pageButton.y - kLampTop).toNearestInt());
    logoBtn->setBounds (rect (kHelpButton).toNearestInt());
    guide->setBounds (rect (kChord.page).toNearestInt());
    presetBar->setBounds (rect (kPresetBar).toNearestInt());
    chordPage->setBounds (rect (kChord.page).toNearestInt());
    for (size_t i = 0; i < L.knobs.size(); ++i)
    {
        const auto& k = L.knobs[i];
        const float d = diameter (k.kind);
        sliders[i]->setBounds (juce::Rectangle<float> (k.cx - d * 0.5f, k.cy - d * 0.5f, d, d).toNearestInt());
    }
    for (size_t i = 0; i < L.toggles.size(); ++i)
        toggles[i]->setBounds (juce::Rectangle<float> (L.toggles[i].x, L.toggles[i].y - kLampTop, L.toggleSize, L.toggleSize + kLampTop).toNearestInt());
}

// Ändras en parameter (ratt, knapp, automation eller MIDI-ratt) visar displayen namn och värde i 1,5 s.
bool Panel::paramReadout (juce::String& left, juce::String& right)
{
    const auto& ps = proc.getParameters();
    const auto now = juce::Time::getMillisecondCounter();
    const bool first = lastParamVals.size() != (size_t) ps.size();
    if (first) lastParamVals.assign ((size_t) ps.size(), 0.0f);
    for (int i = 0; i < ps.size(); ++i)
    {
        const float v = ps[i]->getValue();
        if (! first && std::abs (v - lastParamVals[(size_t) i]) > 1.0e-5f) { shownParam = i; shownAt = now; }
        lastParamVals[(size_t) i] = v;
    }
    if (shownParam >= 0 && now - shownAt > 1500) shownParam = -1;
    if (shownParam < 0) return false;
    auto* prm = ps[shownParam];
    left = prm->getName (24).toUpperCase();
    auto txt = prm->getCurrentValueAsText();
    if (auto* b = dynamic_cast<juce::AudioParameterBool*> (prm)) txt = b->get() ? "ON" : "OFF";
    right = txt.toUpperCase();
    return true;
}

namespace
{
    juce::String noteNames (const std::vector<int>& notes)
    {
        static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (notes.size() > 5) return juce::String ((int) notes.size()) + " NOTES";
        juce::StringArray s;
        for (int n : notes) s.add (juce::String (nm[n % 12]) + juce::String (n / 12 - 1));
        return s.joinIntoString (" ");
    }
}

bool Panel::tick (bool visible)
{
    if (! visible) return false;
    if (background.settled() || chordPage->settled()) repaint();
    bool changed = presetBar->refresh();
    changed = chordPage->refresh() || changed;
    changed = fieldSlot->refresh() || changed;
    changed = pulseSlot->refresh() || changed;

    int held = 0;
    std::vector<int> heldNotes;
    for (int n = 0; n < 128; ++n)
        if (proc.getEngine().material[(size_t) n].load (std::memory_order_relaxed)) { ++held; heldNotes.push_back (n); }
    const bool any = held > 0;
    if (any != matLed) { matLed = any; changed = true; repaint (juce::Rectangle<float> (34.0f, 34.0f).withCentre ({ L.midiLedX, L.midiLedY }).toNearestInt()); }

    // displaytext: parametern du vrider på – annars tonerna som spelas och ackordets namn
    juce::String left, right;
    if (! paramReadout (left, right))
    {
        const auto chordName = juce::String::fromUTF8 (theory::nameNotes (heldNotes).c_str());
        left = held == 0 ? juce::String ("PLAY A NOTE") : noteNames (heldNotes);
        right = held == 0 ? juce::String() : chordName;
    }
    if (left != dispLeft || right != dispRight)
    {
        dispLeft = left; dispRight = right;
        changed = true;
        repaint (rect (L.display).toNearestInt());
    }
    return changed || shownParam >= 0;
}

// Allt som står still. Ritas en gång per storlek; pixelScale = bildpunkter per panelenhet.
void Panel::paintBackground (juce::Graphics& g, float pixelScale)
{
    plate::panel (g, L.refW, L.refH, pixelScale);
    for (auto [x, y, a] : { std::array { 11.0f, 11.0f, 0.4f }, { 989.0f, 11.0f, 2.4f }, { 11.0f, 569.0f, 1.2f }, { 989.0f, 569.0f, 2.9f } })
        look::drawScrew (g, { x, y }, 5.2f, a, theme::darkScrews);
    paintModules (g, pixelScale);
    for (const auto& k : L.knobs)
    {
        const float d = diameter (k.kind);
        const float body = k.kind == Kind::Large ? look::macroRadius : (k.kind == Kind::Silver ? look::collarRadius : look::wingRadius);
        if (! onMacro (k.cx, k.cy)) plate::wearAround (g, { k.cx, k.cy }, d * 0.62f);
        look::drawKnobBed (g, juce::Rectangle<float> (d, d).withCentre ({ k.cx, k.cy }), onMacro (k.cx, k.cy) ? theme::macroPlate : theme::lacquer,
                           kRotStart, kRotEnd, body, k.kind == Kind::Large ? 21 : 11);
    }
    look::drawGlassSpill (g, rect (L.display));
    look::drawGlassSpill (g, rect (kPresetBar).reduced (3.0f));
    for (auto* s : { fieldSlot.get(), pulseSlot.get() })
        look::drawGlassSpill (g, s->glass() + s->getPosition().toFloat());
    paintPrint (g);      // sist: rattarnas skuggor får inte ligga över texten
}

// Modulernas fickor i plåten, och Macro som en egen, påskruvad plåt i en annan lack.
void Panel::paintModules (juce::Graphics& g, float pixelScale)
{
    const auto head = theme::em (theme::headFont (11.5f), 11.5f).withExtraKerningFactor (0.11f);
    for (const auto& s : L.sections)
    {
        const auto label = juce::String::fromUTF8 (s.label);
        const float x = s.x + 4.0f, w = s.w - 8.0f;
        if (s.frame == 3 && pageOpen()) continue;      // plattans skugga skulle sticka fram bakom sidan
        if (s.frame < 3)
        {
            plate::recess (g, { x, s.y - 7.0f, w, s.h + 6.0f }, s.frame > 1);
            look::drawEngraved (g, label, { x + 11.0f, s.y + 4.0f }, head, theme::plate, theme::silk);
            continue;
        }
        const juce::Rectangle<float> r (x, s.y - 4.0f, w, s.h + 4.0f);
        plate::bolted (g, r, pixelScale);
        look::drawScrew (g, r.getTopLeft().translated (9.0f, 10.0f), 3.6f, 1.0f, theme::darkScrews);
        look::drawScrew (g, r.getTopRight().translated (-9.0f, 10.0f), 3.6f, 2.7f, theme::darkScrews);
        look::drawScrew (g, r.getBottomLeft().translated (9.0f, -10.0f), 3.6f, 0.3f, theme::darkScrews);
        look::drawScrew (g, r.getBottomRight().translated (-9.0f, -10.0f), 3.6f, 1.9f, theme::darkScrews);
        look::drawEngraved (g, label, { x + 20.0f, s.y + 8.0f }, head, theme::macroPlate.plate, theme::macroPlate.ink);
    }
}

// Tryckt text: produktnamn, etiketter och lägen.
void Panel::paintPrint (juce::Graphics& g)
{
    if (logoImg.isValid())
    {
        const float h = 36.0f, w = h * (float) logoImg.getWidth() / (float) logoImg.getHeight();
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (logoImg, juce::Rectangle<float> (L.markX, L.markY - 2.0f, w, h), juce::RectanglePlacement::centred);
    }
    // produktnamn (Eurostile-stil) och undertitel – båda spärras till samma bredd, vänsterkanterna i liv
    {
        const juce::String name ("MDL4"), sub (proc.licence.tagline ("GENERATIVE AMBIENT"));
        auto nameFont = theme::brandFont (26.0f);
        auto subFont = theme::labelFont (10.0f, false).withExtraKerningFactor (0.0f);
        const float nameW0 = juce::GlyphArrangement::getStringWidth (nameFont, name);
        const float subW0 = juce::GlyphArrangement::getStringWidth (subFont, sub);
        const float target = juce::jmax (nameW0, subW0);
        nameFont = nameFont.withExtraKerningFactor ((target - nameW0) / (float) (name.length() - 1) / nameFont.getHeight());
        subFont = subFont.withExtraKerningFactor ((target - subW0) / (float) (sub.length() - 1) / subFont.getHeight());
        g.setColour (theme::silk);
        g.setFont (nameFont);
        g.drawText (name, juce::Rectangle<float> (L.logoX, L.logoY - 1, target + 40, 28), juce::Justification::centredLeft, false);
        g.setFont (subFont);
        g.drawText (sub, juce::Rectangle<float> (L.logoX, L.logoY + 27, target + 20, 12), juce::Justification::centredLeft, false);
    }
    const auto label = theme::em (theme::labelFont (10.5f), 10.5f), big = theme::em (theme::headFont (11.0f), 11.0f).withExtraKerningFactor (0.1f);
    g.setColour (theme::silk);
    g.setFont (theme::em (theme::labelFont (10.0f), 10.0f));
    g.drawText ("MIDI", juce::Rectangle<float> (L.midiLedX + 10, L.midiLedY - 7, 40, 14), juce::Justification::centredLeft, false);

    for (const auto& k : L.knobs)
    {
        g.setColour (onMacro (k.cx, k.cy) ? theme::macroPlate.ink : theme::silk);
        g.setFont (k.kind == Kind::Large ? big : label);
        g.drawText (juce::String::fromUTF8 (k.label), juce::Rectangle<float> (120.0f, 14.0f).withCentre ({ k.cx, k.cy + diameter (k.kind) * 0.5f + 10.0f }), juce::Justification::centred, false);
    }
    for (const auto& t : L.toggles)
        LookAndFeel::drawTag (g, juce::String::fromUTF8 (t.label), { t.x + L.toggleSize * 0.5f, t.y + 57.0f });
    LookAndFeel::drawTag (g, "CHORDS", { kChord.pageButton.x + kChord.pageButton.w * 0.5f, kChord.pageButton.y + 42.0f });

    // lägen runt stegade vred
    g.setFont (theme::em (theme::labelFont (9.0f, false), 9.0f));
    g.setColour (theme::silk);
    for (const auto& t : L.ticks)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (t.param));
        if (prm == nullptr) continue;
        const auto names = prm->choices;
        const float R = L.knobSmall * 0.5f + kTickGap;
        for (int i = 0; i < names.size(); ++i)
        {
            const float a = kRotStart + (kRotEnd - kRotStart) * (float) i / (float) juce::jmax (1, names.size() - 1);
            const auto p = juce::Point<float> (t.cx, t.cy).getPointOnCircumference (R, a);
            const float sx = std::sin (a);
            const auto txt = names[i].toUpperCase();
            // sidotexterna ställs utåt från skalstrecket (aldrig in mot vredet eller ner mot etiketten)
            if (sx < -0.3f)     g.drawText (txt, juce::Rectangle<float> (p.x - 60, p.y - 12, 60, 12), juce::Justification::centredRight, false);
            else if (sx > 0.3f) g.drawText (txt, juce::Rectangle<float> (p.x, p.y - 12, 60, 12), juce::Justification::centredLeft, false);
            else                g.drawText (txt, juce::Rectangle<float> (p.x - 30, p.y - 12, 60, 12), juce::Justification::centred, false);
        }
    }
}

void Panel::paint (juce::Graphics& g)
{
    background.draw (g, getWidth(), getHeight(), [this] (juce::Graphics& bg, float pixelScale) { paintBackground (bg, pixelScale); });
    look::drawLamp (g, { L.midiLedX, L.midiLedY }, 4.4f, matLed ? 1.0f : 0.0f);
    paintDisplay (g);
}

void Panel::paintDisplay (juce::Graphics& g)
{
    const auto r = rect (L.display);
    look::drawGlass (g, r, true);
    g.setFont (theme::em (theme::monoFont (14.0f), 13.0f));
    const auto text = r.reduced (12.0f, 0.0f);
    const float rightW = dispRight.isEmpty() ? 0.0f : juce::jmin (text.getWidth() * 0.5f, juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), dispRight) + 14.0f);
    look::drawAmberText (g, dispLeft, text.withTrimmedRight (rightW), juce::Justification::centredLeft);
    if (rightW > 0.0f) look::drawAmberText (g, dispRight, text.withLeft (text.getRight() - rightW), juce::Justification::centredRight);
}

Editor::Editor (Mdl4Processor& p) : juce::AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&lnf);
    panel.setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    setResizable (true, true);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) L.refW / (double) L.refH);
    setResizeLimits ((int) (L.refW * 0.7f), (int) (L.refH * 0.7f), (int) (L.refW * 1.8f), (int) (L.refH * 1.8f));
    setSize ((int) L.refW, (int) L.refH);
    refreshNow();
    clock = std::make_unique<look::Clock> (*this, [this] (bool visible) { return panel.tick (visible); });
}

Editor::~Editor()
{
    clock.reset();
    panel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void Editor::paint (juce::Graphics& g) { g.fillAll (theme::plateDark); }

void Editor::resized()
{
    const float s = (float) getWidth() / L.refW;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, (int) L.refW, (int) L.refH);
    panel.windowResized();
}
} // namespace mdl4::ui
