#pragma once
// LS-40:s egen plåt: krackelerad, gulnad emalj och den skitiga, svarta Master-plåten. Ritas bara i bakgrunden (en gång per storlek).
#include "Theme.h"
#include "Layout.h"

namespace ls40::ui::plate
{
namespace look = ijoli::look;

inline juce::Colour tint (int r, int g, int b, float a) { return juce::Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b).withAlpha (a); }

// Oval fläck: som look::blot men ihoptryckt i höjdled.
inline void stain (juce::Graphics& g, float x, float y, float radius, juce::Colour c, float squash = 1.0f)
{
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (1.0f, squash).translated (x, y));
    look::blot (g, {}, radius, c);
}

// Tunna sprickor i emaljen, tätast mot kanterna. En mask med sprickornas styrka i skärmens egen upplösning.
inline juce::Image crackleMask (int W, int H, float s)
{
    juce::Image img (juce::Image::ARGB, W, H, true);
    juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
    juce::Random rnd (19);
    const float cs = 24.0f * s;
    const int nx = (int) std::ceil ((float) W / cs) + 4, ny = (int) std::ceil ((float) H / cs) + 4;
    std::vector<juce::Point<float>> pt ((size_t) (nx * ny));
    for (auto& p : pt) p = { rnd.nextFloat(), rnd.nextFloat() };
    const look::Lattice where (7, 31), wa (60, 32), wb (60, 33);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            const float fx = (float) x / (float) W, fy = (float) y / (float) H, fw = (float) y / (float) W;
            const float edge = (float) std::min (std::min (x, W - x), std::min (y, H - y)) / (130.0f * s);
            const float k = juce::jlimit (0.0f, 1.0f, (where (fx, fy * 0.6f) - 0.42f) * 2.6f) * 0.42f + juce::jlimit (0.0f, 1.0f, 1.0f - edge) * 0.8f;
            if (k < 0.04f) continue;
            const float u = (float) x / cs + wa (fx, fw) * 0.5f, v = (float) y / cs + wb (fx, fw) * 0.5f;
            const int a = (int) u, b = (int) v;
            float f1 = 81.0f, f2 = 81.0f;      // avstånd i kvadrat
            for (int j = -1; j < 2; ++j)
                for (int i = -1; i < 2; ++i)
                {
                    const auto& p = pt[(size_t) ((b + j + 1) * nx + a + i + 1)];
                    const float dx = (float) (a + i) + p.x - u, dy = (float) (b + j) + p.y - v, d = dx * dx + dy * dy;
                    if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) f2 = d;
                }
            const float line = 1.0f - (std::sqrt (f2) - std::sqrt (f1)) * cs / (1.25f * s);
            if (line > 0.0f) data.setPixelColour (x, y, juce::Colours::white.withAlpha (line * std::min (k, 1.0f)));
        }
    return img;
}

inline void panel (juce::Graphics& g, float w, float h, float pixelScale)
{
    look::drawPlate (g, { 0.0f, 0.0f, w, h }, theme::lacquer, look::makeTile (look::Texture::enamel, pixelScale), pixelScale);
    // solblekt mitt, gulnat mot kanterna
    stain (g, 430, 250, 430, tint (255, 246, 214, 0.2f), 0.62f);
    stain (g, 0, 580, 300, tint (120, 64, 12, 0.24f));
    stain (g, 1000, 0, 260, tint (120, 64, 12, 0.2f));
    stain (g, 215, 340, 150, tint (110, 62, 16, 0.1f), 0.5f);
    stain (g, 600, 575, 240, tint (110, 62, 16, 0.14f), 0.4f);

    static juce::Image cracks;                 // samma bild till panelen och CHORDS-sidan
    const int W = juce::roundToInt (w * pixelScale), H = juce::roundToInt (h * pixelScale);
    if (cracks.getWidth() != W || cracks.getHeight() != H) cracks = crackleMask (W, H, pixelScale);
    const auto at = juce::AffineTransform::scale (w / (float) W, h / (float) H);
    g.setColour (tint (255, 226, 170, 0.2f));  // ljus kant nedanför varje spricka
    g.drawImageTransformed (cracks, at.translated (0.7f, 0.7f), true);
    g.setColour (tint (74, 44, 16, 0.36f));
    g.drawImageTransformed (cracks, at, true);
}

// Ficka med smuts som samlats i hörnen.
inline void recess (juce::Graphics& g, juce::Rectangle<float> r, bool deep)
{
    look::drawRecess (g, r, 7.0f, deep ? 0.17f : 0.085f, 0.75f);
    juce::Graphics::ScopedSaveState save (g);
    juce::Path p;
    p.addRoundedRectangle (r, 7.0f);
    g.reduceClipRegion (p);
    stain (g, r.getX(), r.getY(), 46, tint (82, 46, 12, 0.26f));
    stain (g, r.getRight(), r.getY(), 46, tint (82, 46, 12, 0.22f));
    stain (g, r.getX(), r.getBottom(), 60, tint (82, 46, 12, 0.22f));
    stain (g, r.getRight(), r.getBottom(), 60, tint (82, 46, 12, 0.24f));
}

// Emaljen är nött ljusare där fingrarna rör runt rattarna.
inline void wearAround (juce::Graphics& g, juce::Point<float> c, float radius) { stain (g, c.x, c.y, radius, tint (255, 247, 220, 0.34f)); }

// Svart plåt med damm, fett, rinningar och kanter nötta till metall.
inline void bolted (juce::Graphics& g, juce::Rectangle<float> r, float pixelScale)
{
    look::drawPlateShadow (g, r, 4.0f, tint (50, 26, 4, 0.75f));
    juce::Graphics::ScopedSaveState save (g);
    juce::Path shape;
    shape.addRoundedRectangle (r, 4.0f);
    g.reduceClipRegion (shape);
    look::drawPlate (g, r, theme::macroPlate, look::makeTile (look::Texture::powder, pixelScale), pixelScale);
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    juce::Random q (23);
    auto n = [&q] { return q.nextFloat(); };
    for (int i = 0; i < 420; ++i)
    {
        g.setColour ((q.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.055f));
        g.fillRect (x, y + n() * h, w, 0.5f);
    }
    auto dust = [] (float a) { return tint (176, 150, 104, a); };
    auto grease = [] (float a) { return tint (112, 72, 30, a); };
    stain (g, x + w * 0.5f, y + h + 6, w * 0.75f, dust (0.3f), 0.42f);
    stain (g, x + 4, y + h * 0.62f, 54, grease (0.3f), 1.7f);
    stain (g, x + w - 2, y + h * 0.3f, 48, dust (0.17f), 2.1f);
    stain (g, x + w * 0.52f, y + h * 0.6f, 80, dust (0.13f), 0.3f);
    stain (g, x + w * 0.3f, y + 18, 70, dust (0.12f), 0.4f);

    for (const auto& k : layout::kLayout.knobs)        // damm i ring runt varje ratt
    {
        if (! r.contains (k.cx, k.cy)) continue;
        const float R = (k.kind == layout::Kind::Large ? layout::kLayout.knobLarge : layout::kLayout.knobSmall) * 0.5f;
        for (int a = 0; a < 26; ++a)
        {
            const float t = n() * juce::MathConstants<float>::twoPi, rad = R * (0.84f + n() * 0.26f);
            juce::Path arc;
            arc.addCentredArc (k.cx, k.cy, rad, rad, 0.0f, t, t + 0.3f + n() * 0.9f, true);
            g.setColour (dust (0.02f + n() * 0.07f));
            g.strokePath (arc, juce::PathStrokeType (R * 0.2f));
        }
    }
    for (int i = 0; i < 9; ++i)                        // rinningar
    {
        const float X = x + 12 + n() * (w - 24), Z = y + h * (0.1f + n() * 0.6f), len = 30 + n() * 90;
        g.setGradientFill (juce::ColourGradient::vertical (grease (0.1f + n() * 0.14f), Z, grease (0.0f), Z + len));
        g.fillRect (X, Z, 1.0f + n() * 2.6f, len);
    }
    for (int i = 0; i < 620; ++i)                      // korn, mest längs kanterna och nedåt
    {
        const float e = n() * n(), X = n() < 0.5f ? x + e * w : x + w - e * w, Z = y + std::sqrt (n()) * h;
        g.setColour (n() < 0.7f ? dust (0.1f + n() * 0.3f) : grease (0.1f + n() * 0.3f));
        const float rad = 0.25f + n() * n() * 1.1f;
        g.fillEllipse (X - rad, Z - rad, rad * 2, rad * 2);
    }
    for (int i = 0; i < 20; ++i)                       // repor
    {
        const float X = x + n() * w, Z = y + n() * h, len = 6 + n() * 24, a = n() - 0.5f;
        g.setColour (tint (205, 190, 160, 0.05f + n() * 0.11f));
        g.drawLine (X, Z, X + std::cos (a) * len, Z + std::sin (a) * len, 0.5f);
    }
    for (int i = 0; i < 150; ++i)                      // kanterna nötta till bar metall
    {
        const bool side = n() < 0.68f, first = q.nextBool();
        const float len = 1 + n() * n() * 13, d = n() * n() * 2.4f;
        g.setColour (tint (168, 158, 138, 0.25f + n() * 0.45f));
        if (side) g.fillRect (first ? x : x + w - d, y + n() * h, d, len);
        else      g.fillRect (x + n() * w, first ? y : y + h - d, len, d);
    }
    g.setColour (tint (172, 162, 142, 0.5f));
    for (auto c : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() })
        for (int i = 0; i < 16; ++i)
        {
            const auto p = c.getPointOnCircumference (n() * 6.0f, n() * juce::MathConstants<float>::twoPi);
            const float rad = n() * 1.7f;
            g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
        }
}
} // namespace ls40::ui::plate
