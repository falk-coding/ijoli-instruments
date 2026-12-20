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
    const float R = (float) juce::jmin (getWidth(), getHeight()) * 0.5f * 0.9f;
    const float a = raw (layer, "pan") * kSpread;
    const float r = (kNear + (1.0f - kNear) * raw (layer, "dist")) * R;
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

void FieldMap::tick()
{
    const int ec = proc.getEngine().eventCount.load (std::memory_order_relaxed);
    if (ec != lastEvents)
    {
        lastEvents = ec;
        flashes.push_back ({ proc.getEngine().eventPan.load (std::memory_order_relaxed), juce::Time::getMillisecondCounterHiRes() });
    }
    const double now = juce::Time::getMillisecondCounterHiRes();
    flashes.erase (std::remove_if (flashes.begin(), flashes.end(), [now] (const Flash& f) { return now - f.born > 3000.0; }), flashes.end());
    repaint();
}

void FieldMap::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f * 0.9f;

    // försänkt rund yta
    g.setColour (juce::Colours::black.withAlpha (0.08f));
    g.fillEllipse (b.reduced (1.0f));
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.drawEllipse (b.reduced (1.0f), 1.2f);

    // tryckta ringar och kors
    g.setColour (theme::silkDim.withAlpha (0.7f));
    for (int k = 1; k <= 4; ++k)
    {
        const float r = (kNear + (1.0f - kNear) * (float) k / 4.0f) * R;
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.9f);
    }
    const float dash[] = { 2.0f, 4.0f };
    g.drawDashedLine ({ c.x, c.y - R, c.x, c.y + R }, dash, 2, 0.8f);
    g.drawDashedLine ({ c.x - R, c.y, c.x + R, c.y }, dash, 2, 0.8f);
    g.setColour (theme::silkDim);
    g.setFont (theme::labelFont (8.5f));
    g.drawText ("NEAR", juce::Rectangle<float> (c.x - 20, c.y - kNear * R - 13, 40, 10), juce::Justification::centred, false);
    g.drawText ("FAR", juce::Rectangle<float> (c.x - 20, c.y - R + 3, 40, 10), juce::Justification::centred, false);
    g.setColour (theme::silk);
    g.fillRect (c.x - 2.0f, c.y - 2.0f, 4.0f, 4.0f);                 // lyssnaren

    // händelser långt bort
    const double now = juce::Time::getMillisecondCounterHiRes();
    for (const auto& f : flashes)
    {
        const float t = (float) ((now - f.born) / 3000.0);
        const float a = f.pan * kSpread, r = R * 0.97f, rr = 4.0f + 14.0f * t;
        g.setColour (theme::ledOn.withAlpha (0.7f * (1.0f - t)));
        g.drawEllipse (c.x + r * std::sin (a) - rr, c.y - r * std::cos (a) - rr, rr * 2, rr * 2, 1.0f);
    }

    // lagren
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        const auto p = dotPos (i);
        const bool on = raw (i, "on") > 0.5f;
        const float lit = on ? juce::jlimit (0.0f, 1.0f, proc.getEngine().meter[(size_t) i].load (std::memory_order_relaxed) * 6.0f) : 0.0f;
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (p.x - 8.0f, p.y - 6.5f, 16.0f, 16.0f);
        g.setColour (theme::ledOff.interpolatedWith (theme::ledOn, lit));
        g.fillEllipse (p.x - 7.5f, p.y - 7.5f, 15.0f, 15.0f);
        g.setColour (lit > 0.45f ? theme::silk : theme::plate);
        g.setFont (theme::labelFont (10.0f));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (p.x - 7.5f, p.y - 7.0f, 15.0f, 15.0f), juce::Justification::centred, false);
    }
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
    const float R = (float) juce::jmin (getWidth(), getHeight()) * 0.5f * 0.9f;
    const float dx = e.position.x - c.x, dy = e.position.y - c.y;
    setParam (dragging, "pan", juce::jlimit (-1.0f, 1.0f, std::atan2 (dx, -dy) / kSpread));
    setParam (dragging, "dist", juce::jlimit (0.0f, 1.0f, (std::sqrt (dx * dx + dy * dy) / R - kNear) / (1.0f - kNear)));
    repaint();
}

void FieldMap::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        for (auto* w : { "dist", "pan" })
            if (auto* rp = proc.apvts.getParameter (params::layerId (dragging, w))) rp->endChangeGesture();
    dragging = -1;
}
} // namespace ls40::ui
