#include "Editor.h"
#include <BinaryData.h>
#include "../music/Theory.h"

namespace mdl4::ui
{
using namespace layout;
constexpr const PanelLayout& L = kLayout;

namespace
{
    float diameter (Kind k) { return k == Kind::Large ? L.knobLarge : (k == Kind::Stepped ? L.knobStepped : L.knobSmall); }
    const char* kindName (Kind k) { return k == Kind::Large ? "large" : (k == Kind::Stepped ? "stepped" : "small"); }
}

Panel::Panel (Mdl4Processor& p)
    : proc (p)
{
    panelImg = assets::image ("panel_bg.png");
    logoImg = assets::image ("logo_mark.png");
    wearImg = assets::image ("wear_overlay.png");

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
    chordPage = std::make_unique<ChordPage> (proc, panelImg);
    addChildComponent (*chordPage);
    pageBtn.setTitle ("CHORDS");
    pageBtn.setClickingTogglesState (true);
    pageBtn.onClick = [this] { guide->close(); chordPage->setVisible (pageBtn.getToggleState()); };
    addAndMakeVisible (pageBtn);
    presetBar = std::make_unique<PresetBar> (proc);
    addAndMakeVisible (*presetBar);

    // Hjälpsidan bakom loggan
    {
        auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
        falk::guide::Setup setup { "mdl4", MDL4_VERSION, text (Mdl4Assets::guide_txt, Mdl4Assets::guide_txtSize), text (Mdl4Assets::together_txt, Mdl4Assets::together_txtSize),
                                   text (Mdl4Assets::controls_txt, Mdl4Assets::controls_txtSize), [this] { return proc.getPresetName(); }, {} };
        falk::guide::Style style { theme::plate, theme::silk, theme::silkDim, theme::silkDim, theme::dispGlass, theme::dispOn, theme::knobBody, theme::knobMark,
                                   [] (float h) { return theme::labelFont (h, false); }, [] (float h) { return theme::labelFont (h, true); }, theme::headFont, theme::monoFont };
        guide = std::make_unique<falk::guide::Panel> (proc, std::move (setup), std::move (style));
        logoBtn = std::make_unique<falk::guide::LogoButton> (theme::silk, [] (float h) { return theme::labelFont (h, true); });
        guide->onClose = [this] { logoBtn->setOpen (false); };
        logoBtn->onClick = [this]
        {
            if (guide->isVisible()) { guide->close(); return; }
            pageBtn.setToggleState (false, juce::dontSendNotification);
            chordPage->setVisible (false);
            logoBtn->setOpen (true);
            guide->open();
        };
        addChildComponent (*guide);
        addAndMakeVisible (*logoBtn);
    }

    setSize ((int) L.refW, (int) L.refH);
}

void Panel::resized()
{
    fieldSlot->setBounds (juce::Rectangle<float> (kSamples.fieldSlot.x, kSamples.fieldSlot.y, kSamples.fieldSlot.w, kSamples.fieldSlot.h).toNearestInt());
    pulseSlot->setBounds (juce::Rectangle<float> (kSamples.pulseSlot.x, kSamples.pulseSlot.y, kSamples.pulseSlot.w, kSamples.pulseSlot.h).toNearestInt());
    pageBtn.setBounds (juce::Rectangle<float> (kChord.pageButton.x, kChord.pageButton.y, kChord.pageButton.w, kChord.pageButton.h).toNearestInt());
    logoBtn->setBounds (juce::Rectangle<float> (kHelpButton.x, kHelpButton.y, kHelpButton.w, kHelpButton.h).toNearestInt());
    guide->setBounds (juce::Rectangle<float> (kChord.page.x, kChord.page.y, kChord.page.w, kChord.page.h).toNearestInt());
    presetBar->setBounds (juce::Rectangle<float> (kPresetBar.x, kPresetBar.y, kPresetBar.w, kPresetBar.h).toNearestInt());
    chordPage->setBounds (juce::Rectangle<float> (kChord.page.x, kChord.page.y, kChord.page.w, kChord.page.h).toNearestInt());
    for (size_t i = 0; i < L.knobs.size(); ++i)
    {
        const auto& k = L.knobs[i];
        const float d = diameter (k.kind);
        sliders[i]->setBounds (juce::Rectangle<float> (k.cx - d * 0.5f, k.cy - d * 0.5f, d, d).toNearestInt());
    }
    for (size_t i = 0; i < L.toggles.size(); ++i)
        toggles[i]->setBounds (juce::Rectangle<float> (L.toggles[i].x, L.toggles[i].y, L.toggleSize, L.toggleSize).toNearestInt());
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
    if (shownParam < 0 || now - shownAt > 1500) return false;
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

void Panel::tick()
{
    presetBar->refresh();
    chordPage->refresh();
    fieldSlot->refresh();
    pulseSlot->refresh();

    int held = 0;
    std::vector<int> heldNotes;
    for (int n = 0; n < 128; ++n)
        if (proc.getEngine().material[(size_t) n].load (std::memory_order_relaxed)) { ++held; heldNotes.push_back (n); }
    const bool any = held > 0;
    if (any != matLed) { matLed = any; repaint (juce::Rectangle<float> (L.midiLedX - 10, L.midiLedY - 10, 20, 20).toNearestInt()); }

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
        repaint (juce::Rectangle<float> (L.display.x, L.display.y, L.display.w, L.display.h).toNearestInt());
    }
}

void Panel::paintPlate (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    if (panelImg.isValid()) { g.drawImage (panelImg, r, juce::RectanglePlacement::stretchToFit); paintInsets (g); paintWear (g); return; }

    g.fillAll (theme::plate);
    // fasad kant och skruvar
    g.setColour (theme::plateEdge);
    g.drawRect (r.reduced (1.0f), 2.0f);
    g.setColour (theme::plateDark);
    g.drawRect (r, 1.0f);
    for (auto p : { juce::Point<float> (10, 10), { r.getRight() - 10, 10 }, { 10, r.getBottom() - 10 }, { r.getRight() - 10, r.getBottom() - 10 } })
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (p.x - 5.5f, p.y - 4.5f, 11, 11);
        g.setGradientFill (juce::ColourGradient (theme::screw.brighter (0.3f), p.x - 4, p.y - 4, theme::screw.darker (0.4f), p.x + 4, p.y + 4, false));
        g.fillEllipse (p.x - 5, p.y - 5, 10, 10);
        g.setColour (theme::plateDark);
        g.drawLine (p.x - 3.5f, p.y, p.x + 3.5f, p.y, 1.3f);
        g.drawLine (p.x, p.y - 3.5f, p.x, p.y + 3.5f, 1.3f);
    }
    paintInsets (g);
    paintWear (g);
}

void Panel::paintInsets (juce::Graphics& g)
{
    for (const auto& s : L.sections)
    {
        if (s.frame < 2) continue;
        const auto r = juce::Rectangle<float> (s.x + 4, s.y, s.w - 8, s.h);
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (juce::Colours::black.withAlpha (0.25f));       // infälld: mörk överkant ...
        g.drawLine (r.getX() + 5, r.getY() + 1, r.getRight() - 5, r.getY() + 1, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.05f));       // ... ljus underkant
        g.drawLine (r.getX() + 5, r.getBottom() - 1, r.getRight() - 5, r.getBottom() - 1, 1.0f);
    }
}

void Panel::paintWear (juce::Graphics& g)
{
    g.setOpacity (1.0f);
    if (wearImg.isValid()) g.drawImage (wearImg, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

void Panel::paintSilkscreen (juce::Graphics& g)
{
    // logomärke: falk-monogrammet (assets/logo_mark.png), annars en enkel sol som reserv
    if (logoImg.isValid())
    {
        const float h = 36.0f, w = h * (float) logoImg.getWidth() / (float) logoImg.getHeight();
        g.setOpacity (1.0f);
        g.drawImage (logoImg, juce::Rectangle<float> (L.markX, L.markY, w, h), juce::RectanglePlacement::centred);
    }
    else
    {
        const float s = 36.0f, x = L.markX, y = L.markY, cx = x + s * 0.5f, base = y + s * 0.62f;
        juce::Path sun;
        sun.addPieSegment (x, y + s * 0.12f, s, s, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, 0.0f);
        float bandTop = y;
        g.setColour (theme::silk);
        for (int i = 2; i >= -1; --i)
        {
            const float gapTop = i >= 0 ? base - (float) i * s * 0.12f - s * 0.05f : base;
            juce::Path band;
            band.addRectangle (x - 1, bandTop, s + 2, gapTop - bandTop);
            g.saveState();
            g.reduceClipRegion (band);
            g.fillPath (sun);
            g.restoreState();
            if (i >= 0) bandTop = gapTop + s * 0.045f + (float) i * 0.4f;
        }
        g.fillRect (x, base + 2.0f, s, 2.0f);                                    // horisont
        g.fillRect (cx - s * 0.3f, base + 6.0f, s * 0.6f, 1.5f);                // spegling
        g.fillRect (cx - s * 0.15f, base + 9.5f, s * 0.3f, 1.5f);
    }
    // produktnamn (Eurostile-stil) och undertitel – båda spärras till samma bredd, vänsterkanterna i liv
    {
        const juce::String name ("MDL4"), sub ("GENERATIVE AMBIENT");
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
        g.setColour (theme::silkDim);
        g.setFont (subFont);
        g.drawText (sub, juce::Rectangle<float> (L.logoX, L.logoY + 27, target + 20, 12), juce::Justification::centredLeft, false);
    }

    g.setColour (theme::silkDim);
    g.setFont (theme::labelFont (10.0f));
    g.drawText ("MIDI", juce::Rectangle<float> (L.midiLedX + 9, L.midiLedY - 7, 40, 14), juce::Justification::centredLeft, false);

    // sektioner: sliten tryckt ram med rubriken centrerad i överkanten (— DRONE —)
    for (const auto& s : L.sections)
    {
        const auto label = juce::String::fromUTF8 (s.label);
        const auto f = theme::headFont (12.0f);
        const float tw = juce::GlyphArrangement::getStringWidth (f, label) + 16.0f;
        const float cx = s.x + s.w * 0.5f, x0 = s.x + 4, x1 = s.x + s.w - 4, y0 = s.y, y1 = s.y + s.h, r = 5.0f;
        juce::Path frame;
        frame.startNewSubPath (cx + tw * 0.5f, y0);
        frame.lineTo (x1 - r, y0); frame.quadraticTo (x1, y0, x1, y0 + r);
        frame.lineTo (x1, y1 - r); frame.quadraticTo (x1, y1, x1 - r, y1);
        frame.lineTo (x0 + r, y1); frame.quadraticTo (x0, y1, x0, y1 - r);
        frame.lineTo (x0, y0 + r); frame.quadraticTo (x0, y0, x0 + r, y0);
        frame.lineTo (cx - tw * 0.5f, y0);
        g.setColour (theme::silkDim.withAlpha (s.frame >= 2 ? 0.9f : 0.6f));
        g.strokePath (frame, juce::PathStrokeType (s.frame >= 2 ? 1.4f : 1.0f));
        if (s.frame >= 2)
        {
            // andra, inre linje som på gamla frontplattor
            g.setColour (theme::silkDim.withAlpha (0.35f));
            g.drawRoundedRectangle (juce::Rectangle<float> (x0 + 4, y0 + 4, (x1 - x0) - 8, (y1 - y0) - 8), 3.0f, 0.8f);
        }
        g.setFont (f);
        g.setColour (theme::silk);
        g.drawText (label, juce::Rectangle<float> (cx - tw * 0.5f, y0 - 9, tw, 18), juce::Justification::centred, false);
    }

    // kopplingar sektion → ljudlucka: ramens sidor fortsätter ner till luckans ram
    g.setColour (theme::silkDim.withAlpha (0.6f));
    for (const auto& lk : kLinks)
        for (const float x : { lk.x, lk.x + lk.w })
            g.drawLine (x, lk.y - 2.0f, x, lk.y + lk.h + 2.0f, 1.0f);

    // rattetiketter (mindre och dovare än rubrikerna)
    g.setFont (theme::labelFont (10.5f));
    for (const auto& k : L.knobs)
    {
        const float d = diameter (k.kind);
        g.setColour (k.kind == Kind::Large ? theme::silk : theme::silkLabel);
        if (k.kind == Kind::Large) g.setFont (theme::headFont (11.0f)); else g.setFont (theme::labelFont (10.5f));
        g.drawText (juce::String::fromUTF8 (k.label), juce::Rectangle<float> (k.cx - 50, k.cy + d * 0.5f + L.labelGap - 6, 100, 13), juce::Justification::centred, false);
    }
    // knappetiketter som inverterat tryck (ljus ruta, mörk text)
    g.setFont (theme::labelFont (10.0f));
    for (const auto& t : L.toggles)
    {
        const auto label = juce::String::fromUTF8 (t.label);
        const float tw = juce::GlyphArrangement::getStringWidth (theme::labelFont (10.0f), label) + 8.0f;
        const auto box = juce::Rectangle<float> (t.x + L.toggleSize * 0.5f - tw * 0.5f, t.y + L.toggleSize + 3, tw, 12);
        g.setColour (theme::silkLabel);
        g.fillRect (box);
        g.setColour (theme::plate);
        g.drawText (label, box, juce::Justification::centred, false);
    }

    // ACKORD-knappens etikett
    {
        const auto label = juce::String ("CHORDS");
        const float tw = juce::GlyphArrangement::getStringWidth (theme::labelFont (10.0f), label) + 8.0f;
        const auto& b = kChord.pageButton;
        const auto box = juce::Rectangle<float> (b.x + b.w * 0.5f - tw * 0.5f, b.y + b.h + 2, tw, 12);
        g.setColour (theme::silkLabel);
        g.fillRect (box);
        g.setColour (theme::plate);
        g.setFont (theme::labelFont (10.0f));
        g.drawText (label, box, juce::Justification::centred, false);
    }

    // lägen runt stegade vred
    g.setFont (theme::labelFont (9.0f, false));
    for (const auto& t : L.ticks)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (t.param));
        if (prm == nullptr) continue;
        const auto names = prm->choices;
        const float R = L.knobStepped * 0.5f + kTickGap;
        g.setColour (theme::silkDim);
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

namespace
{
    // Deterministiskt brus för ojämnt tryck.
    float hash (int x, int y)
    {
        uint32_t h = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    }
    float valueNoise (float x, float y)
    {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y);
        const float fx = x - (float) xi, fy = y - (float) yi;
        const float sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
        const float a = hash (xi, yi), b = hash (xi + 1, yi), c = hash (xi, yi + 1), d = hash (xi + 1, yi + 1);
        return juce::jmap (sy, juce::jmap (sx, a, b), juce::jmap (sx, c, d));
    }
}

void Panel::buildSilk()
{
    constexpr int k = 2; // ritas i dubbel upplösning
    silkCache = juce::Image (juce::Image::ARGB, (int) L.refW * k, (int) L.refH * k, true);
    {
        juce::Graphics sg (silkCache);
        sg.addTransform (juce::AffineTransform::scale ((float) k));
        paintSilkscreen (sg);
    }
    // ojämnt tryck: fint korn + några slitna fläckar
    juce::Image::BitmapData bd (silkCache, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < bd.height; ++y)
        for (int x = 0; x < bd.width; ++x)
        {
            const auto c = bd.getPixelColour (x, y);
            if (c.getAlpha() == 0) continue;
            float f = 0.78f + 0.22f * hash (x, y);
            const float wear = valueNoise ((float) x / 60.0f, (float) y / 60.0f);
            if (wear > 0.72f) f *= juce::jmap (wear, 0.72f, 1.0f, 1.0f, 0.55f);
            bd.setPixelColour (x, y, c.withMultipliedAlpha (f));
        }
}

void Panel::paint (juce::Graphics& g)
{
    paintPlate (g);
    if (! silkCache.isValid()) buildSilk();
    g.setOpacity (1.0f);   // drawImage ritar med senaste färgens alfa – trycket ska alltid vara fullt
    g.drawImage (silkCache, getLocalBounds().toFloat());
    LookAndFeel::drawLed (g, { L.midiLedX - 4.5f, L.midiLedY - 4.5f, 9, 9 }, matLed);
    paintDisplay (g);
}

void Panel::paintDisplay (juce::Graphics& g)
{
    // försänkt fönster: mörk ram, ljus underkant, mörkt glas med svag bärnstenston
    const auto r = juce::Rectangle<float> (L.display.x, L.display.y, L.display.w, L.display.h);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.expanded (3.0f), 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawLine (r.getX() - 2, r.getBottom() + 3, r.getRight() + 2, r.getBottom() + 3, 1.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (r);
    g.setColour (juce::Colours::black.withAlpha (0.45f));                    // inre skugga uppe
    g.fillRect (r.withHeight (3.0f));
    // ren, jämn glasyta – inga släckta segment bakom texten. Fälten i fasta kolumner.
    g.setFont (theme::monoFont (14.0f));
    g.setColour (theme::dispOn);
    const auto fields = juce::StringArray::fromTokens (dispLeft, "|", "");
    for (int i = 0; i < juce::jmin (fields.size(), (int) kDisplayCols.size()); ++i)
    {
        const float x0 = r.getX() + kDisplayCols[(size_t) i];
        const float x1 = fields.size() == 1 ? r.getRight() - 110.0f
                       : (size_t) i + 1 < kDisplayCols.size() ? r.getX() + kDisplayCols[(size_t) i + 1] - 6.0f : r.getRight() - 70.0f;
        g.drawText (fields[i], juce::Rectangle<float> (x0, r.getY(), x1 - x0, r.getHeight()), juce::Justification::centredLeft, true);
    }
    g.drawText (dispRight, r.reduced (10.0f, 0.0f), juce::Justification::centredRight, false);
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
    startTimerHz (25);
}

Editor::~Editor()
{
    stopTimer();
    panel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void Editor::paint (juce::Graphics& g) { g.fillAll (theme::plateDark); }

void Editor::resized()
{
    const float s = (float) getWidth() / L.refW;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, (int) L.refW, (int) L.refH);
}
} // namespace mdl4::ui
