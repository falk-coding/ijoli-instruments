#include "Editor.h"

namespace blatim::ui
{
using namespace layout;
constexpr const PanelLayout& L = kLayout;

namespace
{
    float diameter (Kind k) { return k == Kind::Large ? L.knobLarge : (k == Kind::Stepped ? L.knobStepped : L.knobSmall); }
    const char* kindName (Kind k) { return k == Kind::Large ? "large" : (k == Kind::Stepped ? "stepped" : "small"); }
}

Panel::Panel (BlatimProcessor& p)
    : proc (p),
      keyboard (p.getEngine().material, p.getEngine().sounding, L.keyboardLow, L.keyboardHigh)
{
    panelImg = assets::image ("panel_bg.png");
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
    addAndMakeVisible (keyboard);
    setSize ((int) L.refW, (int) L.refH);
}

void Panel::resized()
{
    for (size_t i = 0; i < L.knobs.size(); ++i)
    {
        const auto& k = L.knobs[i];
        const float d = diameter (k.kind);
        sliders[i]->setBounds (juce::Rectangle<float> (k.cx - d * 0.5f, k.cy - d * 0.5f, d, d).toNearestInt());
    }
    for (size_t i = 0; i < L.toggles.size(); ++i)
        toggles[i]->setBounds (juce::Rectangle<float> (L.toggles[i].x, L.toggles[i].y, L.toggleSize, L.toggleSize).toNearestInt());
    keyboard.setBounds (juce::Rectangle<float> (L.keyboard.x, L.keyboard.y, L.keyboard.w, L.keyboard.h).toNearestInt());
}

void Panel::tick()
{
    if (keyboard.poll()) keyboard.repaint();
    bool any = false;
    for (const auto& f : proc.getEngine().material) any |= f.load (std::memory_order_relaxed);
    if (any != matLed) { matLed = any; repaint (juce::Rectangle<float> (L.midiLedX - 10, L.midiLedY - 10, 20, 20).toNearestInt()); }
}

void Panel::paintPlate (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    if (panelImg.isValid()) { g.drawImage (panelImg, r, juce::RectanglePlacement::stretchToFit); paintInsets (g); paintWear (g); return; }

    g.fillAll (theme::plate);
    // nedre däck för klaviaturen
    const float deckY = L.keyboard.y - 8.0f;
    g.setColour (theme::plateDark.darker (0.35f));
    g.fillRect (r.withTop (deckY));
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawLine (r.getX(), deckY, r.getRight(), deckY, 1.0f);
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
    if (wearImg.isValid()) g.drawImage (wearImg, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

void Panel::paintSilkscreen (juce::Graphics& g)
{
    g.setColour (theme::silk);
    g.setFont (theme::silkFont (30.0f));
    g.drawText ("blatim", juce::Rectangle<float> (L.logoX, L.logoY, 160, 34), juce::Justification::centredLeft, false);
    g.setColour (theme::silkDim);
    g.setFont (theme::silkFont (11.0f, false));
    g.drawText ("falk elektro  /  generativ ambient", juce::Rectangle<float> (L.logoX + 2, L.logoY + 34, 300, 14), juce::Justification::centredLeft, false);

    g.setColour (theme::silkDim);
    g.setFont (theme::silkFont (10.0f));
    g.drawText ("MIDI", juce::Rectangle<float> (L.midiLedX + 9, L.midiLedY - 7, 40, 14), juce::Justification::centredLeft, false);

    // sektioner: sliten tryckt ram med rubriken centrerad i överkanten (— DRONE —)
    for (const auto& s : L.sections)
    {
        const auto label = juce::String::fromUTF8 (s.label);
        const auto f = theme::silkFont (13.0f);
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

    // rattetiketter (mindre och dovare än rubrikerna)
    g.setFont (theme::silkFont (9.5f));
    for (const auto& k : L.knobs)
    {
        const float d = diameter (k.kind);
        g.setColour (k.kind == Kind::Large ? theme::silk : theme::silkLabel);
        if (k.kind == Kind::Large) g.setFont (theme::silkFont (11.0f)); else g.setFont (theme::silkFont (9.5f));
        g.drawText (juce::String::fromUTF8 (k.label), juce::Rectangle<float> (k.cx - 50, k.cy + d * 0.5f + L.labelGap - 6, 100, 13), juce::Justification::centred, false);
    }
    // knappetiketter som inverterat tryck (ljus ruta, mörk text)
    g.setFont (theme::silkFont (9.5f));
    for (const auto& t : L.toggles)
    {
        const auto label = juce::String::fromUTF8 (t.label);
        const float tw = juce::GlyphArrangement::getStringWidth (theme::silkFont (9.5f), label) + 8.0f;
        const auto box = juce::Rectangle<float> (t.x + L.toggleSize * 0.5f - tw * 0.5f, t.y + L.toggleSize + 3, tw, 12);
        g.setColour (theme::silkLabel);
        g.fillRect (box);
        g.setColour (theme::plate);
        g.drawText (label, box, juce::Justification::centred, false);
    }

    // lägen runt stegade vred
    g.setFont (theme::silkFont (8.5f, false));
    for (const auto& t : L.ticks)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (t.param));
        if (prm == nullptr) continue;
        const auto names = prm->choices;
        const float R = L.knobStepped * 0.5f + 11.0f;
        for (int i = 0; i < names.size(); ++i)
        {
            const float a = kRotStart + (kRotEnd - kRotStart) * (float) i / (float) juce::jmax (1, names.size() - 1);
            const auto p = juce::Point<float> (t.cx, t.cy).getPointOnCircumference (R, a);
            g.setColour (theme::silkDim);
            g.drawText (names[i].toUpperCase(), juce::Rectangle<float> (p.x - 22, p.y - 6, 44, 12), juce::Justification::centred, false);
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
    g.drawImage (silkCache, getLocalBounds().toFloat());
    LookAndFeel::drawLed (g, { L.midiLedX - 4.5f, L.midiLedY - 4.5f, 9, 9 }, matLed);
}

Editor::Editor (BlatimProcessor& p) : juce::AudioProcessorEditor (p), panel (p)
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
} // namespace blatim::ui
