#pragma once

// ijoli instruments: gemensam grund för utseendet (material, ljus, rattar, bakgrundscache och klocka).
// IDENTISK i alla syntar som använder den – ändra alltid alla kopior samtidigt. Inget här känner till en viss synt:
// färger och material kommer från Material, layouten från respektive editor.
//
// Regler: ett enda ljus uppifrån vänster som står still (även när en ratt vrids). Glöd bara på det som lyser på
// riktigt: lampor, displayer och tända steg. Allt som inte rör sig ritas en gång i BackgroundCache.

#include <juce_gui_basics/juce_gui_basics.h>

namespace ijoli::look
{
struct Material
{
    juce::Colour plate, ink, key, keyInk;
    float sheen = 0.13f, fall = 0.17f, vignette = 0.2f, edge = 0.42f, knobShadow = 0.5f;
    juce::Colour vignetteColour = juce::Colours::black;
};

inline const juce::Colour amberText { 0xffe79a3e }, amberLight { 0xffff9634 };

// k > 0 = ljusare, k < 0 = mörkare.
inline juce::Colour shade (juce::Colour c, float k)
{
    auto f = [k] (juce::uint8 v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (k < 0.0f ? (float) v * (1.0f + k) : (float) v + (255.0f - (float) v) * k)); };
    return juce::Colour (f (c.getRed()), f (c.getGreen()), f (c.getBlue()), c.getAlpha());
}
inline juce::Colour black (float a) { return juce::Colours::black.withAlpha (a); }
inline juce::Colour white (float a) { return juce::Colours::white.withAlpha (a); }

//==============================================================================
// Lackens struktur: en höjdkarta ljussatt uppifrån vänster, som en sömlös ruta (512 px) för en viss skala.
enum class Texture { hammer, powder, wrinkle, enamel };

// Mjukt sömlöst brus på ett n x n-gitter, u och v i 0..1.
class Lattice
{
public:
    Lattice (int size, int seed) : n (size), a ((size_t) (size * size)) { juce::Random r (seed); for (auto& v : a) v = r.nextFloat(); }
    float operator() (float u, float v) const
    {
        u *= (float) n; v *= (float) n;
        const int xi = (int) std::floor (u), yi = (int) std::floor (v);
        float fx = u - (float) xi, fy = v - (float) yi;
        fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
        const int x = ((xi % n) + n) % n, y = ((yi % n) + n) % n, x1 = (x + 1) % n, y1 = (y + 1) % n;
        auto at = [this] (int px, int py) { return a[(size_t) (py * n + px)]; };
        return juce::jmap (fy, juce::jmap (fx, at (x, y), at (x1, y)), juce::jmap (fx, at (x, y1), at (x1, y1)));
    }
private:
    int n;
    std::vector<float> a;
};

inline juce::Image makeTile (Texture kind, float scale)
{
    constexpr int N = 512;
    juce::Random rnd (77);
    std::vector<float> height ((size_t) (N * N));
    auto per = [scale] (float px) { return juce::jmax (2, juce::roundToInt ((float) N / (px * scale))); };
    auto fill = [&height] (auto&& f) { for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) height[(size_t) (y * N + x)] = f ((float) x / (float) N, (float) y / (float) N); };
    float relief = 0.27f, grain = 0.024f, strength = 0.62f;

    if (kind == Texture::hammer)
    {
        const int n = per (4.6f);
        std::vector<float> px ((size_t) (n * n)), py (px.size()), pr (px.size());
        for (size_t i = 0; i < px.size(); ++i) { px[i] = rnd.nextFloat(); py[i] = rnd.nextFloat(); pr[i] = 0.75f + rnd.nextFloat() * 0.5f; }
        fill ([&] (float x, float y)
        {
            const float u = x * (float) n, v = y * (float) n;
            const int cx = (int) u, cy = (int) v;
            float f1 = 9.0f, f2 = 9.0f;
            for (int j = -1; j < 2; ++j)
                for (int i = -1; i < 2; ++i)
                {
                    const auto k = (size_t) (((cy + j + n) % n) * n + (cx + i + n) % n);
                    const float dx = (float) (cx + i) + px[k] - u, dy = (float) (cy + j) + py[k] - v;
                    const float d = std::sqrt (dx * dx + dy * dy) / pr[k];
                    if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) f2 = d;
                }
            const float e = juce::jlimit (0.0f, 1.0f, (f2 - f1) * 2.2f);
            return e * e * (3.0f - 2.0f * e) * (1.0f - f1 * 0.35f);
        });
    }
    else if (kind == Texture::wrinkle)
    {
        relief = 0.5f; grain = 0.04f; strength = 0.6f;
        const Lattice a (per (3.1f), 1), b (per (5.2f), 2), w1 (per (9.0f), 3), w2 (per (9.0f), 4);
        const float k = 5.0f * scale / (float) N;
        fill ([&] (float x, float y)
        {
            const float u = x + (w1 (x, y) - 0.5f) * k, v = y + (w2 (x, y) - 0.5f) * k;
            return (2.0f - std::abs (a (u, v) * 2.0f - 1.0f) - std::abs (b (u, v) * 2.0f - 1.0f)) * 0.6f;
        });
    }
    else
    {
        const bool enamel = kind == Texture::enamel;
        relief = enamel ? 0.3f : 0.34f; grain = enamel ? 0.068f : 0.06f; strength = enamel ? 0.55f : 0.6f;
        const Lattice a (per (enamel ? 9.0f : 2.0f), enamel ? 5 : 7), b (per (enamel ? 3.0f : 1.1f), enamel ? 6 : 8);
        fill ([&] (float x, float y) { return a (x, y) * (enamel ? 0.9f : 0.7f) + b (x, y) * (enamel ? 0.75f : 0.35f); });
    }

    juce::Image img (juce::Image::ARGB, N, N, true);
    juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
    auto at = [&] (int x, int y) { return height[(size_t) (((y + N) % N) * N + (x + N) % N)]; };
    const float amp = relief * scale * 0.8f;
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x)
        {
            const float l = juce::jlimit (-0.45f, 0.45f, (at (x + 1, y + 1) - at (x - 1, y - 1)) * amp * 0.5f + (rnd.nextFloat() - 0.5f) * grain);
            data.setPixelColour (x, y, (l > 0.0f ? juce::Colours::white : juce::Colours::black).withAlpha (std::abs (l) * strength));
        }
    return img;
}

//==============================================================================
// Mjuk rund fläck (ljus eller skugga).
inline void blot (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour colour, float solid = 0.0f)
{
    juce::ColourGradient q (colour, c.x, c.y, colour.withAlpha (0.0f), c.x + radius, c.y, true);
    if (solid > 0.0f) q.addColour (solid, colour);
    q.addColour (solid + (1.0 - solid) * 0.55, colour.withMultipliedAlpha (0.5f));
    g.setGradientFill (q);
    g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c));
}

// Plåt med lack, ett ljus över hela ytan och fasad kant. pixelScale = bildpunkter per enhet i g.
inline void drawPlate (juce::Graphics& g, juce::Rectangle<float> r, const Material& m, const juce::Image& tile, float pixelScale)
{
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.getSmallestIntegerContainer());
    g.setColour (m.plate);
    g.fillRect (r);
    juce::ColourGradient light (white (m.sheen), r.getX(), r.getY(), black (m.fall), r.getX() + r.getWidth() * 0.35f, r.getBottom(), false);
    light.addColour (0.44, white (0.0f));
    light.addColour (0.46, black (0.0f));
    g.setGradientFill (light);
    g.fillRect (r);
    {
        // Strukturen ritas en bildpunkt för en bildpunkt, annars blir den suddig.
        juce::Graphics::ScopedSaveState tex (g);
        g.addTransform (juce::AffineTransform::scale (1.0f / pixelScale));
        g.setTiledImageFill (tile, 0, 0, 1.0f);
        g.fillRect (r * pixelScale);
    }
    const float rad = std::hypot (r.getWidth(), r.getHeight()) * 0.56f;
    const auto vc = m.vignetteColour;
    juce::ColourGradient vig (vc.withAlpha (0.0f), r.getCentreX(), r.getCentreY(), vc.withAlpha (m.vignette), r.getCentreX() + rad, r.getCentreY(), true);
    vig.addColour (juce::jlimit (0.0, 0.9, (double) (std::min (r.getWidth(), r.getHeight()) * 0.45f / rad)), vc.withAlpha (0.0f));
    g.setGradientFill (vig);
    g.fillRect (r);
    g.setColour (white (m.edge));            g.fillRect (r.withHeight (1.4f));
    g.setColour (white (m.edge * 0.6f));     g.fillRect (r.withWidth (1.4f));
    g.setColour (black (0.55f));             g.fillRect (r.withTop (r.getBottom() - 2.0f));
    g.setColour (black (0.45f));             g.fillRect (r.withLeft (r.getRight() - 2.0f));
}

// Fräst ficka: mörkare botten, skugga från över- och vänsterkanten, ljus i under- och högerkanten.
inline void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float corner, float depth, float lit)
{
    juce::Path p;
    p.addRoundedRectangle (r, corner);
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (p);
        g.setColour (black (depth));
        g.fillRect (r);
        g.setGradientFill (juce::ColourGradient::vertical (black (0.34f), r.getY(), black (0.0f), r.getY() + 9.0f));
        g.fillRect (r.withHeight (9.0f));
        g.setGradientFill (juce::ColourGradient::horizontal (black (0.22f), r.getX(), black (0.0f), r.getX() + 6.0f));
        g.fillRect (r.withWidth (6.0f));
    }
    g.setColour (black (0.4f));
    g.strokePath (p, juce::PathStrokeType (1.0f));
    const auto o = r.translated (0.9f, 0.9f);
    juce::Path edge;
    edge.startNewSubPath (o.getX() + corner, o.getBottom());
    edge.lineTo (o.getRight() - corner, o.getBottom());
    edge.quadraticTo (o.getRight(), o.getBottom(), o.getRight(), o.getBottom() - corner);
    edge.lineTo (o.getRight(), o.getY() + corner);
    g.setColour (white (lit));
    g.strokePath (edge, juce::PathStrokeType (1.0f));
}

// dark = svärtad skruv (för mörka plåtar).
inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float R, float angle, bool dark = false)
{
    auto disc = [&] (float rad) { return juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c); };
    g.setColour (black (0.42f));
    g.fillEllipse (disc (R * 1.42f));
    juce::Path lip;
    lip.addCentredArc (c.x, c.y, R * 1.45f, R * 1.45f, 0.0f, 1.67f, 3.47f, true);
    g.setColour (white (0.2f));
    g.strokePath (lip, juce::PathStrokeType (0.9f));
    juce::ColourGradient q (juce::Colour (dark ? 0xff7d786f : 0xffd6d3cb), c.x - R, c.y - R, juce::Colour (dark ? 0xff2a2723 : 0xff5d5a54), c.x + R, c.y + R, false);
    q.addColour (0.5, juce::Colour (dark ? 0xff4a463f : 0xff96928a));
    g.setGradientFill (q);
    g.fillEllipse (disc (R));
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::rotation (angle).translated (c));
    g.setColour (juce::Colour (0xff0c0a08).withAlpha (0.9f));
    g.fillRect (-R * 0.8f, -0.85f, R * 1.6f, 1.7f);
    g.setColour (white (0.22f));
    g.fillRect (-R * 0.78f, 0.85f, R * 1.56f, 0.5f);
}

//==============================================================================
// Ljus som displayen sprider på plåten. Ritas i bakgrunden, eftersom det hamnar utanför displayens egen yta.
inline void drawGlassSpill (juce::Graphics& g, juce::Rectangle<float> r)
{
    for (int i = 6; i > 0; --i)
    {
        g.setColour (juce::Colour (0xffff9230).withAlpha (0.024f));
        g.fillRoundedRectangle (r.expanded ((float) i * 1.25f).translated (0.0f, 0.8f), 2.0f + (float) i);
    }
}

// Försänkt display. r = glaset; infattningen går 2,5 utanför. reflection = snett ljus över glaset.
inline void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, bool reflection)
{
    g.setColour (black (0.6f));
    g.fillRoundedRectangle (r.expanded (2.5f), 3.5f);
    g.setColour (white (0.17f));
    g.fillRect (r.getX(), r.getBottom() + 1.7f, r.getWidth(), 0.8f);
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff0b0704), r.getY(), juce::Colour (0xff1c130c), r.getBottom()));
    g.fillRoundedRectangle (r, 2.0f);
    g.setGradientFill (juce::ColourGradient::vertical (black (0.8f), r.getY(), black (0.0f), r.getY() + 5.0f));
    g.fillRect (r.withHeight (std::min (5.0f, r.getHeight())));
    const auto back = juce::Colour (0xffff8a28);
    g.setGradientFill (juce::ColourGradient (back.withAlpha (0.13f), r.getCentreX(), r.getY() + r.getHeight() * 0.6f,
                                             back.withAlpha (0.02f), r.getCentreX() + r.getWidth() * 0.6f, r.getY() + r.getHeight() * 0.6f, true));
    g.fillRect (r);
    if (reflection)
    {
        juce::Path p;
        const float x1 = r.getX() + r.getWidth() * 0.62f;
        p.startNewSubPath (r.getTopLeft());
        p.lineTo (x1, r.getY());
        p.lineTo (std::max (r.getX(), x1 - r.getHeight() * 1.1f), r.getBottom());
        p.lineTo (r.getBottomLeft());
        p.closeSubPath();
        g.setColour (juce::Colour (0xfffff0dc).withAlpha (0.055f));
        g.fillPath (p);
    }
}

// Bärnstenstext med svag ljusgård. Typsnittet sätts före.
inline void drawAmberText (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Justification j, float alpha = 1.0f)
{
    g.setColour (juce::Colour (0xffff8c28).withAlpha (0.11f * alpha));
    for (auto o : { juce::Point<float> (1.1f, 0.0f), { -1.1f, 0.0f }, { 0.0f, 1.1f }, { 0.0f, -1.1f }, { 1.6f, 1.6f }, { -1.6f, 1.6f }, { 1.6f, -1.6f }, { -1.6f, -1.6f } })
        g.drawText (s, r + o, j, true);
    g.setColour (amberText.withMultipliedAlpha (alpha));
    g.drawText (s, r, j, true);
}

constexpr float lampGlowRadius = 3.4f;   // ljusgårdens radie i lampradier – så stor yta måste målas om

// Lampa: v = 0 släckt .. 1 fullt tänd.
inline void drawLamp (juce::Graphics& g, juce::Point<float> c, float R, float v, juce::Colour colour = amberLight)
{
    auto disc = [&] (float rad) { return juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c); };
    g.setColour (black (0.72f));
    g.fillEllipse (disc (R + 1.7f));
    juce::Path lip;
    lip.addCentredArc (c.x, c.y, R + 1.8f, R + 1.8f, 0.0f, 1.77f, 3.47f, true);
    g.setColour (white (0.2f));
    g.strokePath (lip, juce::PathStrokeType (0.8f));
    if (v > 0.02f)
        blot (g, c, R * lampGlowRadius, colour.withAlpha (0.5f * v), 0.18f);
    const auto off = juce::Colour (0xff2c1e16);
    auto lit = [&] (float k) { return off.interpolatedWith (shade (colour, k - 1.0f), v); };
    juce::ColourGradient q (v > 0.4f ? shade (colour, 0.42f + 0.16f * v) : lit (1.0f), c.x, c.y + R * 0.25f,
                            lit (0.62f), c.x + R, c.y + R * 0.25f, true);
    q.addColour (0.55, lit (1.0f));
    g.setGradientFill (q);
    g.fillEllipse (disc (R));
    g.setColour (white (0.24f + 0.4f * v));
    g.fillEllipse (juce::Rectangle<float> (R * 0.64f, R * 0.42f).withCentre ({ c.x - R * 0.28f, c.y - R * 0.42f }));
}

// Tryckknapp: hål i plåten, sida och topp. Nedtryckt = sjunker in.
inline void drawKey (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour k, bool down, bool highlighted = false)
{
    g.setColour (black (0.78f));
    g.fillRoundedRectangle (r, 2.5f);
    g.setColour (white (0.2f));
    g.fillRect (r.getX() + 2.5f, r.getBottom() - 0.6f, r.getWidth() - 5.0f, 0.8f);
    if (highlighted) k = shade (k, 0.08f);
    const float t = down ? 2.2f : 1.0f, b = down ? 1.0f : 3.2f;
    if (! down)
    {
        g.setColour (shade (k, -0.55f));
        g.fillRoundedRectangle (r.reduced (1.4f, 0.0f).withTrimmedTop (2.0f).withTrimmedBottom (1.2f), 2.0f);
    }
    const auto top = r.reduced (1.6f, 0.0f).withTrimmedTop (t).withTrimmedBottom (b);
    auto q = down ? juce::ColourGradient::vertical (shade (k, -0.62f), top.getY(), shade (k, -0.34f), top.getBottom())
                  : juce::ColourGradient::vertical (shade (k, 0.2f), top.getY(), shade (k, -0.16f), top.getBottom());
    q.addColour (down ? 0.3 : 0.18, shade (k, down ? -0.42f : 0.06f));
    g.setGradientFill (q);
    g.fillRoundedRectangle (top, 1.8f);
    if (! down)
    {
        g.setColour (white (0.28f));
        g.fillRect (top.getX() + 1.4f, top.getY() + 0.3f, top.getWidth() - 2.8f, 0.9f);
    }
}

//==============================================================================
// Släckt steg i ett tråg: svart gummitangent.
inline void drawPad (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour base)
{
    g.setColour (juce::Colour (0xff0b0a09));
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (shade (base, -0.5f));
    g.fillRoundedRectangle (r.reduced (0.6f, 0.0f).withTrimmedTop (1.4f).withTrimmedBottom (0.4f), 1.8f);
    const auto top = r.reduced (0.6f, 0.0f).withTrimmedTop (0.5f).withTrimmedBottom (2.5f);
    auto q = juce::ColourGradient::vertical (shade (base, 0.16f), top.getY(), shade (base, -0.22f), top.getBottom());
    q.addColour (0.2, base);
    g.setGradientFill (q);
    g.fillRoundedRectangle (top, 1.8f);
    g.setColour (white (0.2f));
    g.fillRect (r.getX() + 2.0f, r.getY() + 0.8f, r.getWidth() - 4.0f, 0.8f);
}
inline juce::Colour padColour (int step) { return juce::Colour ((step / 4) % 2 != 0 ? 0xff4b4640 : 0xff38332e); }

// Graverad rubrik: mörk överkant och ljus underkant, som om bokstäverna är frästa. left = vänsterkanten, mitt i höjdled.
inline void drawEngraved (juce::Graphics& g, const juce::String& s, juce::Point<float> left, const juce::Font& font, juce::Colour plate, juce::Colour ink)
{
    const bool light = plate.getRed() > 150;
    const float h = font.getHeight() * 1.6f;
    const auto r = juce::Rectangle<float> (left.x, left.y - h * 0.5f, 400.0f, h);
    g.setFont (font);
    g.setColour (black (light ? 0.5f : 0.85f));
    g.drawText (s, r.translated (-0.5f, -0.8f), juce::Justification::centredLeft, false);
    g.setColour (white (light ? 0.75f : 0.2f));
    g.drawText (s, r.translated (0.5f, 0.95f), juce::Justification::centredLeft, false);
    g.setColour (ink);
    g.drawText (s, r, juce::Justification::centredLeft, false);
}

// Mjuk skugga under en påskruvad platta.
inline void drawPlateShadow (juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour colour, float blur = 7.0f)
{
    constexpr int layers = 9;
    for (int i = 0; i < layers; ++i)
    {
        g.setColour (colour.withMultipliedAlpha (0.2f));
        g.fillRoundedRectangle (r.translated (blur * 0.42f, blur * 0.7f).expanded (blur * (1.0f - 2.0f * (float) i / (float) (layers - 1)) * 0.8f), corner + 2.0f);
    }
}

//==============================================================================
// Rattar. Det som står still (skala, skugga) ritas i bakgrunden, kroppen i rattens egen paint.
inline void drawKnobBed (juce::Graphics& g, juce::Rectangle<float> r, const Material& m, float startAngle, float endAngle, float bodyRadius, int ticks = 11)
{
    const auto c = r.getCentre();
    const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (ticks - 1);
        const bool major = i == 0 || i == ticks - 1 || i == (ticks - 1) / 2;
        g.setColour (m.ink.withAlpha (major ? 0.95f : 0.6f));
        g.drawLine ({ c.getPointOnCircumference (R * (major ? 0.83f : 0.88f), a), c.getPointOnCircumference (R * 0.985f, a) }, major ? 1.4f : 0.9f);
    }
    const float b = R * bodyRadius;
    blot (g, c.translated (b * 0.2f, b * 0.34f), b * 1.36f, black (m.knobShadow), 0.5f);
    blot (g, c.translated (0.3f, 1.4f), b + 2.4f, black (0.6f), 0.82f);
}

namespace detail
{
    inline void fillDome (juce::Graphics& g, const juce::Path& p, juce::Point<float> c, float r, juce::Colour col, float k)
    {
        juce::ColourGradient q (shade (col, 0.24f * k), c.x - r * 0.38f, c.y - r * 0.5f, shade (col, -0.45f), c.x + r * 0.75f, c.y + r * 0.95f, true);
        q.addColour (0.5, col);
        g.setGradientFill (q);
        g.fillPath (p);
    }
    inline juce::Path disc (juce::Point<float> c, float r) { juce::Path p; p.addEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c)); return p; }
    template <typename Radius>
    juce::Path outline (juce::Point<float> c, int n, Radius&& radius)
    {
        juce::Path p;
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) n;
            const auto pt = c.getPointOnCircumference (radius (a), a);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        p.closeSubPath();
        return p;
    }
    inline void rim (juce::Graphics& g, juce::Point<float> c, float r, float alpha)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, r - 0.6f, r - 0.6f, 0.0f, -1.5f, 0.38f, true);
        g.setColour (white (alpha));
        g.strokePath (p, juce::PathStrokeType (1.0f));
    }
    inline juce::Path fluted (juce::Point<float> c, float r, float depth, int flutes, float angle)
    {
        return outline (c, flutes * 8, [=] (float a) { return r * (1.0f + depth * std::cos ((float) flutes * (a - angle))); });
    }
}

constexpr float skirtRadius = 0.76f;

// Bakelitratt med kjol, räfflat grepp och ingraverad visare. cap = genomskinlig ger svart topp, annars toppens färg.
inline void drawSkirtKnob (juce::Graphics& g, juce::Rectangle<float> r, float angle, juce::Colour cap = {})
{
    using namespace detail;
    const auto c = r.getCentre();
    const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f, rs = R * skirtRadius, rb = R * 0.54f, rt = rb * 0.8f;
    const juce::Colour body { 0xff211e1b }, line { 0xfff1ead8 };
    const bool capped = ! cap.isTransparent();
    fillDome (g, disc (c, rs), c, rs, body, 0.7f);
    rim (g, c, rs, 0.3f);

    const auto grip = fluted (c, rb, 0.055f, 18, angle);
    g.setColour (black (0.55f));
    g.fillPath (grip, juce::AffineTransform::translation (1.0f, R * 0.1f));
    g.setColour (shade (body, -0.5f));
    g.fillPath (grip, juce::AffineTransform::translation (0.0f, R * 0.05f));
    fillDome (g, grip, c, rb, capped ? cap : shade (body, 0.07f), 1.0f);
    const auto top = disc (c, rt);
    fillDome (g, top, c.translated (rt * 0.1f, rt * 0.14f), rt * 1.15f, capped ? shade (cap, -0.06f) : shade (body, 0.02f), 0.6f);
    g.setColour (white (0.1f));
    g.strokePath (top, juce::PathStrokeType (0.8f));

    const float w = std::max (1.8f, R * 0.1f);
    g.setColour (capped ? juce::Colour (0xff191715) : line);
    g.drawLine ({ c.getPointOnCircumference (rb * 0.18f, angle), c.getPointOnCircumference (rb * 0.98f, angle) }, w);
    g.setColour (line);
    g.drawLine ({ c.getPointOnCircumference (rb * 1.1f, angle), c.getPointOnCircumference (rs * 0.97f, angle) }, w);
}

// Svarvad metall. Glansen följer lampan, inte ratten, så varje storlek ritas en gång och återanvänds.
class BrushedDiscs
{
public:
    void draw (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour hi, juce::Colour lo)
    {
        const float scale = juce::jlimit (0.5f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const int px = juce::jmax (4, juce::roundToInt (r * 2.0f * scale));
        const Disc* found = nullptr;
        for (const auto& d : discs)
            if (d.px == px && d.hi == hi && d.lo == lo) { found = &d; break; }
        if (found == nullptr)
        {
            if (discs.size() >= 24) discs.clear();   // storleken ändras medan fönstret dras
            discs.push_back ({ px, hi, lo, make (px, scale, hi, lo) });
            found = &discs.back();
        }
        g.setOpacity (1.0f);
        g.drawImage (found->image, juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    }

private:
    struct Disc { int px; juce::Colour hi, lo; juce::Image image; };
    std::vector<Disc> discs;

    static juce::Image make (int px, float scale, juce::Colour hi, juce::Colour lo)
    {
        const auto dim = shade (lo, -0.12f);
        const std::pair<float, juce::Colour> stops[] { { 0.0f, lo }, { 0.09f, hi }, { 0.2f, lo }, { 0.34f, dim }, { 0.5f, lo }, { 0.6f, hi }, { 0.72f, lo }, { 0.86f, dim }, { 1.0f, lo } };
        juce::Image img (juce::Image::ARGB, px, px, true);
        juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
        const float mid = (float) px * 0.5f;
        for (int y = 0; y < px; ++y)
            for (int x = 0; x < px; ++x)
            {
                const float dx = (float) x + 0.5f - mid, dy = (float) y + 0.5f - mid, d = std::hypot (dx, dy);
                const float cover = juce::jlimit (0.0f, 1.0f, mid - d + 0.5f);
                if (cover <= 0.0f) continue;
                float t = (std::atan2 (dy, dx) + 0.4f) / juce::MathConstants<float>::twoPi;
                t -= std::floor (t);
                size_t i = 1;
                while (i < std::size (stops) - 1 && stops[i].first < t) ++i;
                auto c = stops[i - 1].second.interpolatedWith (stops[i].second, (t - stops[i - 1].first) / (stops[i].first - stops[i - 1].first));
                const int ring = (int) (d / scale / 0.55f);
                if (ring % 2 == 0) c = shade (c, ((ring * 7919) % 5) < 2 ? 0.07f : -0.07f);   // svarvspår
                data.setPixelColour (x, y, c.withAlpha (cover));
            }
        return img;
    }
};

constexpr float collarRadius = 0.75f, wingRadius = 0.7f, macroRadius = 0.8f;

// Hög svart cylinder i satinerad aluminiumkrage. silver = metalltopp (de viktigaste rattarna).
inline void drawCollarKnob (juce::Graphics& g, juce::Rectangle<float> r, float angle, BrushedDiscs& metal, bool silver)
{
    using namespace detail;
    const auto c = r.getCentre();
    const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f, rs = R * collarRadius, rb = R * 0.61f, rt = rb * 0.8f;
    const juce::Colour line { 0xfff3ecda };
    metal.draw (g, c, rs, juce::Colour (0xffb9b4a9), juce::Colour (0xff77736b));
    g.setColour (black (0.55f));
    g.strokePath (disc (c, rs), juce::PathStrokeType (1.0f));
    rim (g, c, rs, 0.5f);
    const auto grip = fluted (c, rb, 0.035f, 28, angle);
    g.setColour (black (0.6f));
    g.fillPath (grip, juce::AffineTransform::translation (1.2f, R * 0.09f));
    fillDome (g, grip, c, rb, juce::Colour (0xff262320), 1.0f);
    if (silver)
    {
        metal.draw (g, c, rt, juce::Colour (0xffd8d3c8), juce::Colour (0xff97928a));
        g.setColour (black (0.7f));
        g.strokePath (disc (c, rt), juce::PathStrokeType (1.0f));
    }
    else
        fillDome (g, disc (c, rt), c.translated (rt * 0.15f, rt * 0.2f), rt * 1.2f, juce::Colour (0xff2b2724), 0.8f);
    const float w = std::max (1.9f, R * 0.105f);
    g.setColour (silver ? juce::Colour (0xff14110f) : line);
    g.drawLine ({ c.getPointOnCircumference (silver ? rt * 0.35f : rb * 0.2f, angle), c.getPointOnCircumference (silver ? rt : rb, angle) }, w);
    if (silver)
    {
        g.setColour (line);
        g.drawLine ({ c.getPointOnCircumference (rt * 1.03f, angle), c.getPointOnCircumference (rb, angle) }, w);
    }
}

// Vingvred: rund bas med hög, slipad ås.
inline void drawWingKnob (juce::Graphics& g, juce::Rectangle<float> r, float angle, juce::Colour body, juce::Colour fin)
{
    using namespace detail;
    const auto c = r.getCentre();
    const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f, rb = R * wingRadius;
    fillDome (g, disc (c, rb), c, rb, body, 1.0f);
    rim (g, c, rb, 0.34f);
    g.setColour (black (0.4f));
    g.strokePath (disc (c, rb * 0.86f), juce::PathStrokeType (1.0f));
    juce::Path p;
    const float w = rb * 0.13f, W = rb * 0.29f, L = rb * 0.97f, l = rb * 0.84f;
    p.startNewSubPath (-w, -L); p.lineTo (w, -L); p.lineTo (W, l * 0.66f);
    p.quadraticTo (W * 0.9f, l, 0.0f, l); p.quadraticTo (-W * 0.9f, l, -W, l * 0.66f); p.closeSubPath();
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (c));
    for (int k = 5; k > 0; --k)
    {
        g.setColour (k == 5 ? black (0.5f) : juce::Colour (0xff0d0b0a));
        g.fillPath (p, juce::AffineTransform::translation ((float) k * 0.35f, (float) k * R * 0.024f));
    }
    const juce::Point<float> light (-0.588f * rb * 0.5f, -0.808f * rb * 0.5f);   // ljuset står still när vredet vrids
    juce::ColourGradient q (shade (fin, 0.24f), c + light, shade (fin, -0.42f), c - light, false);
    q.addColour (0.5, fin);
    g.setGradientFill (q);
    g.fillPath (p);
    g.setColour (white (0.12f));
    g.strokePath (p, juce::PathStrokeType (0.7f));
    g.setColour (juce::Colour (0xfff0e8d4));
    g.drawLine ({ c.getPointOnCircumference (rb * 0.1f, angle), c.getPointOnCircumference (rb * 0.95f, angle) }, std::max (1.9f, R * 0.085f));
}

struct MacroColours { juce::Colour skirt { 0xff1a1715 }, grip { 0xff2b2622 }, hi { 0xffece8df }, lo { 0xffa39e94 }; };

// Stor ratt: räfflad bakelit med svarvad aluminiumtopp.
inline void drawMacroKnob (juce::Graphics& g, juce::Rectangle<float> r, float angle, BrushedDiscs& metal, const MacroColours& col)
{
    using namespace detail;
    const auto c = r.getCentre();
    const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f, rf = R * macroRadius, rb = R * 0.7f, rc = R * 0.52f;
    fillDome (g, disc (c, rf), c, rf, col.skirt, 0.7f);
    rim (g, c, rf, 0.3f);
    const auto grip = outline (c, 240, [=] (float a) { return rb * (1.0f - 0.1f * std::pow (std::abs (std::cos (6.0f * (a - angle))), 7.0f)); });
    g.setColour (black (0.6f));
    g.fillPath (grip, juce::AffineTransform::translation (2.0f, R * 0.1f));
    g.setColour (juce::Colour (0xff0c0a09));
    for (int k = 5; k > 0; --k)
        g.fillPath (grip, juce::AffineTransform::translation (0.0f, (float) k * 1.1f));
    fillDome (g, grip, c, rb, col.grip, 1.0f);
    g.setColour (white (0.09f));
    g.strokePath (grip, juce::PathStrokeType (0.8f));
    g.setColour (black (0.7f));
    g.fillPath (disc (c, rc + 1.5f));
    metal.draw (g, c, rc, col.hi, col.lo);
    rim (g, c, rc, 0.75f);
    g.setColour (juce::Colour (0xff1c1916));
    g.drawLine ({ c.getPointOnCircumference (rc * 0.55f, angle), c.getPointOnCircumference (rc * 0.97f, angle) }, 2.4f);
    g.setColour (juce::Colour (0xfff3ecda));
    g.drawLine ({ c.getPointOnCircumference (rc * 1.07f, angle), c.getPointOnCircumference (rf * 0.97f, angle) }, 3.0f);
}

//==============================================================================
// Allt som står still ritas en gång till en bild i skärmens egen upplösning och kopieras sedan bara ut.
// Byggs om när storleken eller skalan ändras, eller efter invalidate(). Medan fönstret dras skalas den gamla bilden.
class BackgroundCache
{
public:
    // Ritar i enheter 0..w, 0..h. pixelScale = bildpunkter per enhet (för strukturer som ska vara skarpa).
    using Painter = std::function<void (juce::Graphics&, float pixelScale)>;

    void invalidate() noexcept { dirty = true; }
    void windowResized()       { if (image.isValid()) lastResize = juce::Time::getMillisecondCounter(); resizing = image.isValid(); }
    int getBuildCount() const noexcept { return builds; }

    // Anropas av klockan: true = måla om fönstret, bilden ska byggas i rätt storlek.
    bool settled()
    {
        if (! resizing || juce::Time::getMillisecondCounter() - lastResize < 150) return false;
        resizing = false;
        return true;
    }

    void draw (juce::Graphics& g, int w, int h, const Painter& paint)
    {
        const float scale = juce::jlimit (0.25f, maxPixels / (float) std::max (w, h), g.getInternalContext().getPhysicalPixelScaleFactor());
        const int pw = juce::jmax (1, juce::roundToInt ((float) w * scale)), ph = juce::jmax (1, juce::roundToInt ((float) h * scale));
        const bool wrongSize = image.getWidth() != pw || image.getHeight() != ph;
        // Sträck bara bilden medan fönstret dras. Har formen ändrats (en del fälldes ut) stämmer inte layouten längre.
        const bool sameShape = image.isValid() && std::abs ((float) image.getWidth() * (float) h - (float) image.getHeight() * (float) w) < (float) image.getWidth() * (float) h * 0.01f;
        if (! sameShape || ((dirty || wrongSize) && ! resizing))
        {
            resizing = false;
            image = juce::Image (juce::Image::RGB, pw, ph, true);
            juce::Graphics ig (image);
            ig.addTransform (juce::AffineTransform::scale ((float) pw / (float) w, (float) ph / (float) h));
            paint (ig, (float) pw / (float) w);
            dirty = false;
            ++builds;
        }
        g.setOpacity (1.0f);
        g.drawImageTransformed (image, juce::AffineTransform::scale ((float) w / (float) image.getWidth(), (float) h / (float) image.getHeight()));
    }

private:
    static constexpr float maxPixels = 3600.0f;   // tak för minnet (ca 35 MB) när ett stort fönster visas på en högupplöst skärm
    juce::Image image;
    bool dirty = true, resizing = false;
    juce::uint32 lastResize = 0;
    int builds = 0;
};

//==============================================================================
// Klockan för allt som rör sig: 30 Hz när något händer, 15 Hz efter tre lugna sekunder, 2 Hz när fönstret inte syns.
class Clock : private juce::Timer
{
public:
    // tick (visible) svarar true om något ändrades.
    Clock (juce::Component& c, std::function<bool (bool visible)> t) : comp (c), tick (std::move (t)) { startTimerHz (fast); }
    ~Clock() override { stopTimer(); }

    static constexpr int fast = 30, calm = 15, hidden = 2;
    static int rateFor (bool visible, int quietMs) { return ! visible ? hidden : quietMs < 3000 ? fast : calm; }

private:
    void timerCallback() override
    {
        const bool visible = comp.isShowing();
        quietMs = tick (visible) ? 0 : std::min (quietMs + getTimerInterval(), 1000000);
        const int interval = 1000 / rateFor (visible, quietMs);
        if (interval != getTimerInterval()) startTimer (interval);
    }
    juce::Component& comp;
    std::function<bool (bool)> tick;
    int quietMs = 0;
};
} // namespace ijoli::look
