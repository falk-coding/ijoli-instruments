#include "FieldMap.h"

namespace ls40::ui
{
namespace
{
    constexpr float kSpread = 0.75f * juce::MathConstants<float>::pi;   // PAN ±1 = ±135° från rakt upp
    constexpr float kNear = 0.15f;                                       // innersta ringen = avstånd 0
}

FieldMap::FieldMap (Ls40Processor& p) : proc (p)
{
    lastEvents = proc.getEngine().eventCount.load();
}

float FieldMap::raw (int layer, const char* what) const
{
    if (auto* v = proc.apvts.getRawParameterValue (params::layerId (layer, what))) return v->load();
    return 0.0f;
}

void FieldMap::setParam (int layer, const char* what, float value)
{
    if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (params::layerId (layer, what))))
        rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

juce::Point<float> FieldMap::dotPos (int layer) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float R = scaleRadius();
    const float a = raw (layer, "pan") * kSpread;
    const float r = (kNear + (1.0f - kNear) * raw (layer, "dist")) * R;
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

float FieldMap::level (int i) const
{
    return raw (i, "on") > 0.5f ? juce::jlimit (0.0f, 1.0f, proc.getEngine().meter[(size_t) i].load (std::memory_order_relaxed) * 6.0f) : 0.0f;
}

bool FieldMap::tick()
{
    const int ec = proc.getEngine().eventCount.load (std::memory_order_relaxed);
    if (ec != lastEvents)
    {
        lastEvents = ec;
        flashes.push_back ({ proc.getEngine().eventPan.load (std::memory_order_relaxed), juce::Time::getMillisecondCounterHiRes() });
    }
    bool changed = ! flashes.empty();
    now = juce::Time::getMillisecondCounterHiRes();
    flashes.erase (std::remove_if (flashes.begin(), flashes.end(), [this] (const Flash& f) { return now - f.born > 3000.0; }), flashes.end());
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const auto p = dotPos (i);
        const Dot d { juce::roundToInt (p.x * 4.0f), juce::roundToInt (p.y * 4.0f), juce::roundToInt (level (i) * 24.0f) };
        if (! (d == shown[i])) { shown[i] = d; changed = true; }
    }
    if (changed) repaint();
    return changed;
}

// Mässingsring, välvt mörkt glas och skala.
void FieldMap::paintStatic (juce::Graphics& g)
{
    namespace look = ijoli::look;
    const auto c = getLocalBounds().toFloat().getCentre();
    const float r = glassRadius(), R = scaleRadius();
    auto disc = [&] (float rad) { return juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c); };
    look::blot (g, c.translated (2.0f, 4.0f), r + 13.0f, juce::Colour (0xff3c1e04).withAlpha (0.7f), 0.84f);
    brass.draw (g, c, r + 5.5f, juce::Colour (0xfff0dfae), juce::Colour (0xff8a6d36));
    g.setColour (look::black (0.5f));
    g.drawEllipse (disc (r + 5.5f), 1.0f);
    juce::ColourGradient q (juce::Colour (0xff2b1d11), c.x - r * 0.23f, c.y - r * 0.3f, juce::Colour (0xff050302), c.x + r * 0.77f, c.y - r * 0.3f, true);
    q.addColour (0.7, juce::Colour (0xff170e07));
    g.setGradientFill (q);
    g.fillEllipse (disc (r));
    look::blot (g, c, r * 0.95f, juce::Colour (0xffff8c2c).withAlpha (0.1f));
    g.setColour (look::black (0.65f));
    g.drawEllipse (disc (r - 0.5f), 2.0f);

    g.setColour (look::amberText.withAlpha (0.32f));
    for (int k = 1; k <= 4; ++k) g.drawEllipse (disc ((kNear + (1.0f - kNear) * (float) k / 4.0f) * R), 0.8f);
    const float dash[] = { 2.0f, 4.0f };
    g.drawDashedLine ({ c.x, c.y - R, c.x, c.y + R }, dash, 2, 0.8f);
    g.drawDashedLine ({ c.x - R, c.y, c.x + R, c.y }, dash, 2, 0.8f);
    g.setColour (look::amberText.withAlpha (0.75f));
    g.setFont (theme::em (theme::labelFont (8.5f), 8.5f));
    g.drawText ("NEAR", juce::Rectangle<float> (40, 10).withCentre ({ c.x, c.y - R * 0.27f }), juce::Justification::centred, false);
    g.drawText ("FAR", juce::Rectangle<float> (40, 10).withCentre ({ c.x, c.y - R * 0.9f }), juce::Justification::centred, false);
    g.setColour (look::amberText);
    g.fillRect (c.x - 2.0f, c.y - 2.0f, 4.0f, 4.0f);                 // lyssnaren
}

void FieldMap::paint (juce::Graphics& g)
{
    namespace look = ijoli::look;
    const auto c = getLocalBounds().toFloat().getCentre();
    const float r = glassRadius(), R = scaleRadius();
    juce::Path glass;
    glass.addEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.reduceClipRegion (glass);

    // händelser långt bort
    for (const auto& f : flashes)
    {
        const float t = (float) ((now - f.born) / 3000.0), a = f.pan * kSpread;
        const auto p = c.getPointOnCircumference (R * 0.97f, a);
        for (int k = 0; k < 3; ++k)
        {
            const float rr = 3.0f + 30.0f * t - 6.0f * (float) k;
            if (rr < 1.0f) continue;
            g.setColour (juce::Colour (0xffffaa50).withAlpha ((1.0f - t) * 0.7f * (1.0f - 0.3f * (float) k)));
            g.drawEllipse (p.x - rr, p.y - rr, rr * 2, rr * 2, 1.2f);
        }
    }

    // lagren lyser efter hur starkt de låter
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const auto& d = shown[i];          // samma värden som klockan såg, så att varje del av kartan ritas lika
        const auto p = juce::Point<float> ((float) d.x, (float) d.y) * 0.25f;
        const float lit = (float) juce::jmax (0, d.lit) / 24.0f;
        if (lit > 0.02f) look::blot (g, p, 20.0f, juce::Colour (0xffff963c).withAlpha (0.55f * lit));
        g.setColour (juce::Colour (0xff5c3418).interpolatedWith (juce::Colour (0xffffac58), lit));
        g.fillEllipse (juce::Rectangle<float> (14.4f, 14.4f).withCentre (p));
        g.setColour (juce::Colour (lit > 0.35f ? 0xff1a0e05 : 0xfff1d9b0));
        g.setFont (theme::em (theme::labelFont (10.0f), 10.0f));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (15.0f, 15.0f).withCentre (p.translated (0.3f, 0.3f)), juce::Justification::centred, false);
    }

    // glasets reflex, uppe till vänster
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::rotation (-0.45f).translated (c.x - r * 0.21f, c.y - r * 0.44f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffff0d7).withAlpha (0.13f), -10.0f, -r * 0.4f, juce::Colour (0xfffff0d7).withAlpha (0.0f), 6.0f, r * 0.36f, false));
    g.fillEllipse (juce::Rectangle<float> (r * 1.26f, r * 0.79f).withCentre ({}));
}

void FieldMap::mouseDown (const juce::MouseEvent& e)
{
    dragging = -1;
    float best = 14.0f;
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const float d = dotPos (i).getDistanceFrom (e.position);
        if (d < best) { best = d; dragging = i; }
    }
    if (dragging >= 0)
        for (auto* w : { "dist", "pan" })
            if (auto* rp = proc.apvts.getParameter (params::layerId (dragging, w))) rp->beginChangeGesture();
}

void FieldMap::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto c = getLocalBounds().toFloat().getCentre();
    const float R = scaleRadius();
    const float dx = e.position.x - c.x, dy = e.position.y - c.y;
    setParam (dragging, "pan", juce::jlimit (-1.0f, 1.0f, std::atan2 (dx, -dy) / kSpread));
    setParam (dragging, "dist", juce::jlimit (0.0f, 1.0f, (std::sqrt (dx * dx + dy * dy) / R - kNear) / (1.0f - kNear)));
    tick();
}

void FieldMap::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        for (auto* w : { "dist", "pan" })
            if (auto* rp = proc.apvts.getParameter (params::layerId (dragging, w))) rp->endChangeGesture();
    dragging = -1;
}
} // namespace ls40::ui
