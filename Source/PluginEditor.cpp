#include "PluginEditor.h"
#include <BinaryData.h>

namespace sh812::ui
{
//==============================================================================
namespace
{
    juce::Typeface::Ptr face (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
}

juce::Font panelFont (float height, bool bold)
{
    static juce::Typeface::Ptr b = face (Sh812Assets::texgyreheroscnbold_otf, Sh812Assets::texgyreheroscnbold_otfSize);
    static juce::Typeface::Ptr r = face (Sh812Assets::texgyreheroscnregular_otf, Sh812Assets::texgyreheroscnregular_otfSize);
    return juce::Font (juce::FontOptions (bold ? b : r).withHeight (height));
}

juce::Font headFont (float height)
{
    static juce::Typeface::Ptr t = face (Sh812Assets::texgyreherosbold_otf, Sh812Assets::texgyreherosbold_otfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height)).withExtraKerningFactor (0.14f);
}

juce::Font brandFont (float height)
{
    static juce::Typeface::Ptr t = face (Sh812Assets::MichromaRegular_ttf, Sh812Assets::MichromaRegular_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height));
}

juce::Font monoFont (float height)
{
    static juce::Typeface::Ptr t = face (Sh812Assets::DejaVuSansMonoBold_ttf, Sh812Assets::DejaVuSansMonoBold_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height));
}

juce::Image logoMark()
{
    static juce::Image img = juce::ImageCache::getFromMemory (Sh812Assets::logo_mark_png, Sh812Assets::logo_mark_pngSize);
    return img;
}

void drawEngravedBox (juce::Graphics& g, juce::Rectangle<float> r, float alpha)
{
    // Försänkt fält: mörk överkant, ljus underkant.
    g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
    g.drawLine (r.getX(), r.getY(), r.getRight(), r.getY(), 1.2f);
    g.drawLine (r.getX(), r.getY(), r.getX(), r.getBottom(), 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f * alpha));
    g.drawLine (r.getX() + 1.0f, r.getBottom(), r.getRight(), r.getBottom(), 1.0f);
    g.drawLine (r.getRight(), r.getY() + 1.0f, r.getRight(), r.getBottom(), 1.0f);
}

void drawScrew (juce::Graphics& g, juce::Point<float> c, float radius, float slotAngle)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (c.x - radius - 0.5f, c.y - radius + 0.5f, radius * 2.0f + 1.0f, radius * 2.0f + 1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa9a498), c.x - radius, c.y - radius,
                                             juce::Colour (0xff57534b), c.x + radius, c.y + radius, false));
    g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff3a3732));
    for (float a : { slotAngle, slotAngle + juce::MathConstants<float>::halfPi })
    {
        juce::Path slot;
        slot.addRectangle (-radius * 0.7f, -0.65f, radius * 1.4f, 1.3f);
        g.fillPath (slot, juce::AffineTransform::rotation (a).translated (c.x, c.y));
    }
}

void drawLamp (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour lit, juce::Colour off, bool on, float alpha)
{
    const float d = std::min (r.getWidth(), r.getHeight());
    const auto e = r.withSizeKeepingCentre (d, d);
    g.setColour (juce::Colours::black.withAlpha (0.7f * alpha));
    g.fillEllipse (e.expanded (1.5f));
    g.setColour ((on ? lit : off).withAlpha (alpha));
    g.fillEllipse (e);
    if (on)
    {
        g.setColour (lit.brighter (0.2f).withAlpha (alpha));
        g.fillEllipse (e.reduced (d * 0.15f));
        g.setColour (juce::Colour (0xfffcd696).withAlpha (alpha));
        g.fillEllipse (e.getX() + d * 0.24f, e.getY() + d * 0.18f, d * 0.31f, d * 0.3f);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (0.09f * alpha));
        g.fillEllipse (e.getX() + d * 0.26f, e.getY() + d * 0.2f, d * 0.24f, d * 0.22f);
    }
}

void drawSectionFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const juce::String& note)
{
    // Tryckt ram med rubriken centrerad i överkanten (som mdl4).
    const auto f = headFont (12.0f);
    const float tw = juce::GlyphArrangement::getStringWidth (f, title) + 16.0f;
    const float x0 = r.getX() + 2.0f, x1 = r.getRight() - 2.0f, y0 = r.getY() + 8.0f, y1 = r.getBottom() - 2.0f, rr = 5.0f;
    const float cx = r.getCentreX();
    juce::Path frame;
    frame.startNewSubPath (cx + tw * 0.5f, y0);
    frame.lineTo (x1 - rr, y0); frame.quadraticTo (x1, y0, x1, y0 + rr);
    frame.lineTo (x1, y1 - rr); frame.quadraticTo (x1, y1, x1 - rr, y1);
    frame.lineTo (x0 + rr, y1); frame.quadraticTo (x0, y1, x0, y1 - rr);
    frame.lineTo (x0, y0 + rr); frame.quadraticTo (x0, y0, x0 + rr, y0);
    frame.lineTo (cx - tw * 0.5f, y0);
    g.setColour (colours::hairline.withAlpha (0.6f));
    g.strokePath (frame, juce::PathStrokeType (1.0f));
    g.setFont (f);
    g.setColour (colours::text);
    g.drawText (title, juce::Rectangle<float> (cx - tw * 0.5f, y0 - 9.0f, tw, 18.0f), juce::Justification::centred, false);

    if (note.isNotEmpty())
    {
        // Notering (t.ex. röster i bruk) innanför ramen, uppe till höger under linjen.
        const auto nf = panelFont (9.5f).withExtraKerningFactor (0.06f);
        const float nw = juce::GlyphArrangement::getStringWidth (nf, note) + 4.0f;
        g.setFont (nf);
        g.setColour (colours::dispOn);
        g.drawText (note, juce::Rectangle<float> (x1 - 8.0f - nw, y0 + 4.0f, nw, 11.0f), juce::Justification::centredRight, false);
    }
}

float drawBrandHeader (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& product, const juce::String& subtitle)
{
    // Produktnamnet i Michroma; undertiteln spärras till samma bredd, vänsterkanterna i liv.
    auto nameFont = brandFont (26.0f);
    auto subFont = panelFont (10.0f, false);
    const float nameW0 = juce::GlyphArrangement::getStringWidth (nameFont, product);
    const float subW0 = juce::GlyphArrangement::getStringWidth (subFont, subtitle);
    const float target = std::max (nameW0, subW0);
    nameFont = nameFont.withExtraKerningFactor ((target - nameW0) / (float) std::max (1, product.length() - 1) / nameFont.getHeight());
    subFont = subFont.withExtraKerningFactor ((target - subW0) / (float) std::max (1, subtitle.length() - 1) / subFont.getHeight());
    g.setColour (colours::text);
    g.setFont (nameFont);
    g.drawText (product, juce::Rectangle<float> (area.getX(), area.getY() - 1.0f, target + 40.0f, 28.0f), juce::Justification::centredLeft, false);
    g.setColour (colours::dimText);
    g.setFont (subFont);
    g.drawText (subtitle, juce::Rectangle<float> (area.getX(), area.getY() + 27.0f, target + 20.0f, 12.0f), juce::Justification::centredLeft, false);
    return target;
}

void drawLogo (juce::Graphics& g, juce::Point<float> topRight, float h)
{
    const auto img = logoMark();
    if (! img.isValid())
        return;
    const float w = h * (float) img.getWidth() / (float) img.getHeight();
    g.setOpacity (1.0f);
    g.drawImage (img, juce::Rectangle<float> (topRight.x - w, topRight.y, w, h), juce::RectanglePlacement::centred);
}

namespace
{
    float hashf (int x, int y)
    {
        uint32_t hsh = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u;
        hsh = (hsh ^ (hsh >> 13)) * 1274126177u;
        return (float) ((hsh ^ (hsh >> 16)) & 0xffff) / 65535.0f;
    }
    float valueNoise (float x, float y)
    {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y);
        const float fx = x - (float) xi, fy = y - (float) yi;
        const float sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
        const float a = hashf (xi, yi), b = hashf (xi + 1, yi), c = hashf (xi, yi + 1), d = hashf (xi + 1, yi + 1);
        return juce::jmap (sy, juce::jmap (sx, a, b), juce::jmap (sx, c, d));
    }
}

juce::Image makePanelTexture (int w, int h)
{
    // Grånad, matt lackerad plåt: fläckig ton i flera skalor, fint korn, mörkare åldrade kanter.
    juce::Image img (juce::Image::RGB, w, h, false);
    juce::Random rnd (812812);
    {
        juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
        const auto base = colours::metal;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float m = valueNoise ((float) x / 7.0f, (float) y / 7.0f) * 0.4f + valueNoise ((float) x / 26.0f, (float) y / 26.0f) * 0.35f
                              + valueNoise ((float) x / 90.0f + 40.0f, (float) y / 90.0f) * 0.25f;
                const float edge = std::min ({ (float) x, (float) (w - 1 - x), (float) y, (float) (h - 1 - y) });
                const float vig = edge < 40.0f ? (40.0f - edge) / 40.0f : 0.0f;
                const float n = (m - 0.5f) * 16.0f + (rnd.nextFloat() - 0.5f) * 5.0f - vig * vig * 14.0f;
                data.setPixelColour (x, y, juce::Colour::fromRGB ((juce::uint8) juce::jlimit (0, 255, (int) (base.getRed() + n)),
                                                                  (juce::uint8) juce::jlimit (0, 255, (int) (base.getGreen() + n * 0.98f)),
                                                                  (juce::uint8) juce::jlimit (0, 255, (int) (base.getBlue() + n * 0.94f))));
            }
    }
    juce::Graphics g (img);
    // smuts i hörn och nötta ljusare fläckar
    for (int i = 0; i < 26; ++i)
    {
        const float x = rnd.nextFloat() * (float) w, y = rnd.nextFloat() * (float) h, r = 20.0f + rnd.nextFloat() * 90.0f;
        const bool dark = rnd.nextFloat() < 0.6f;
        g.setGradientFill (juce::ColourGradient ((dark ? juce::Colour (0xff1e1b17) : juce::Colour (0xffb8b2a4)).withAlpha (0.10f), x, y,
                                                 juce::Colours::transparentBlack, x + r, y, true));
        g.fillEllipse (x - r, y - r * 0.7f, r * 2.0f, r * 1.4f);
    }
    // tunna repor
    for (int i = 0; i < 160; ++i)
    {
        const float x1 = rnd.nextFloat() * (float) w, y1 = rnd.nextFloat() * (float) h;
        const float len = 6.0f + rnd.nextFloat() * 50.0f, a = (rnd.nextFloat() - 0.5f) * 0.8f;
        g.setColour (juce::Colour (0xffe8e2d2).withAlpha (0.03f + rnd.nextFloat() * 0.05f));
        g.drawLine (x1, y1, x1 + std::cos (a) * len, y1 + std::sin (a) * len, 0.7f);
    }
    return img;
}

juce::Image makeGrimeOverlay (int w, int h)
{
    // Fint korn för ojämnt tryck (ritas svagt över allt).
    juce::Image img (juce::Image::ARGB, w, h, true);
    juce::Random rnd (4242);
    juce::Image::BitmapData data (img, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float r = rnd.nextFloat();
            if (r < 0.06f)      data.setPixelColour (x, y, juce::Colour (0, 0, 0).withAlpha ((juce::uint8) (20 + rnd.nextInt (40))));
            else if (r > 0.99f) data.setPixelColour (x, y, juce::Colour (240, 235, 220).withAlpha ((juce::uint8) (10 + rnd.nextInt (20))));
        }
    return img;
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, colours::dispGlass);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::black);
    setColour (juce::ComboBox::textColourId, colours::dispOn);
    setColour (juce::ComboBox::arrowColourId, colours::dispOn);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::PopupMenu::textColourId, colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::lampAmber);
    setColour (juce::PopupMenu::highlightedTextColourId, colours::blackPlastic);
    setColour (juce::PopupMenu::headerTextColourId, colours::lampAmber);
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::TextButton::buttonColourId, colours::blackPlastic);
    setColour (juce::TextButton::textColourOffId, colours::text);
    setColour (juce::TextButton::textColourOnId, colours::text);
    setColour (juce::Slider::textBoxBackgroundColourId, colours::dispGlass);
    setColour (juce::Slider::textBoxTextColourId, colours::dispOn);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::black);
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::BubbleComponent::outlineColourId, colours::dimText);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::TooltipWindow::textColourId, colours::text);
    setColour (juce::TooltipWindow::outlineColourId, colours::dimText);
    setColour (juce::AlertWindow::backgroundColourId, colours::metal);
    setColour (juce::AlertWindow::textColourId, colours::text);
    setColour (juce::TextEditor::backgroundColourId, colours::dispGlass);
    setColour (juce::TextEditor::textColourId, colours::dispOn);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::black);
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    return panelFont (f.getHeight(), f.isBold()).getTypefacePtr();
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                    float startAngle, float endAngle, juce::Slider& slider)
{
    // Svart visarratt som mdl4: tryckta skalstreck, rund bas med upphöjd vinge och vit visarlinje.
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float R = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float a = startAngle + pos * (endAngle - startAngle);

    const bool bipolar = slider.getMinimum() < 0.0 && juce::approximatelyEqual (slider.getMinimum(), -slider.getMaximum());
    g.setColour (colours::dimText.withAlpha (0.85f));
    for (int i = 0; i <= 10; ++i)
    {
        const float m = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
        const bool major = i == 0 || i == 10 || (bipolar && i == 5);
        const auto p0 = c.getPointOnCircumference (R * (major ? 0.84f : 0.88f), m), p1 = c.getPointOnCircumference (R * 0.99f, m);
        g.drawLine ({ p0, p1 }, major ? 1.4f : 1.0f);
    }

    const auto baseCol = colours::knobBody, finCol = juce::Colour (0xff38332d);
    const float rb = R * 0.68f, wall = R * 0.09f, fwall = R * 0.08f;
    juce::Path base;
    base.addEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), juce::roundToInt (R * 0.16f), { 0, juce::roundToInt (R * 0.12f) }).drawForPath (g, base);
    g.setColour (baseCol.darker (1.2f));
    g.fillEllipse (c.x - rb, c.y - rb + wall, rb * 2, rb * 2);
    g.fillRect (c.x - rb, c.y, rb * 2, wall);
    g.setGradientFill (juce::ColourGradient (baseCol.brighter (0.15f), c.x - rb * 0.4f, c.y - rb * 0.6f, baseCol.darker (0.25f), c.x + rb * 0.5f, c.y + rb, true));
    g.fillPath (base);
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, rb - 0.8f, rb - 0.8f, 0.0f, -2.1f, -0.3f, true);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (rim, juce::PathStrokeType (1.0f));

    const float L0 = rb * 0.96f, L1 = rb * 0.82f, wf = rb * 0.12f, wb = rb * 0.27f;
    juce::Path fin;
    fin.startNewSubPath (-wf, -L0); fin.lineTo (wf, -L0); fin.lineTo (wb, L1 * 0.7f);
    fin.lineTo (wb * 0.75f, L1); fin.lineTo (-wb * 0.75f, L1); fin.lineTo (-wb, L1 * 0.7f); fin.closeSubPath();
    const auto xf = juce::AffineTransform::rotation (a).translated (c);
    g.setColour (finCol.darker (1.0f));
    for (float dy = 1.0f; dy <= fwall; dy += 1.0f) g.fillPath (fin, xf.translated (0, dy));
    g.setColour (finCol);
    g.fillPath (fin, xf);
    const auto p0 = c.getPointOnCircumference (rb * 0.15f, a), p1 = c.getPointOnCircumference (L0 * 0.98f, a);
    g.setColour (juce::Colour (0xffe6dfcc));
    g.drawLine ({ p0, p1 }, std::max (1.4f, R * 0.09f));
    g.drawLine (p1.x, p1.y, p1.x, p1.y + fwall, std::max (1.4f, R * 0.07f));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox&)
{
    // Väljare = liten försänkt bärnstensdisplay.
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.expanded (1.5f), 2.5f);
    g.setColour (colours::dispGlass);
    g.fillRect (r);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (r.withHeight (2.0f));
    if (width >= 56)   // smala väljare: ingen pil, så att texten får plats
    {
        juce::Path arrow;
        const float ax = (float) width - 10.0f, ay = (float) height * 0.5f;
        arrow.addTriangle (ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (colours::dispOn.withAlpha (0.8f));
        g.fillPath (arrow);
    }
}

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    const bool narrow = box.getWidth() < 56;
    label.setBounds (narrow ? 2 : 5, 1, box.getWidth() - (narrow ? 4 : 19), box.getHeight() - 2);
    label.setJustificationType (narrow ? juce::Justification::centred : juce::Justification::centredLeft);
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, colours::dispOn);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return monoFont (std::min (box.getWidth() < 56 ? 10.5f : 12.0f, (float) box.getHeight() * 0.5f));
}

juce::Font LookAndFeel::getPopupMenuFont()
{
    return panelFont (15.0f, false);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return panelFont (std::min (12.5f, (float) buttonHeight * 0.5f)).withExtraKerningFactor (0.06f);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    // Tryckknapp som mdl4: hål i plåten, svart knapp. Uppe = ljusare yta med ljus överkant; nedtryckt = försänkt.
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool pressed = down || (b.getClickingTogglesState() && b.getToggleState());
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillRoundedRectangle (r, 2.0f);
    if (pressed)
    {
        const auto face = r.reduced (2.5f).withTrimmedTop (1.0f);
        g.setColour (colours::blackPlastic.darker (0.2f));
        g.fillRoundedRectangle (face, 1.5f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (face.withHeight (2.0f));
    }
    else
    {
        const auto face = r.reduced (1.3f).withTrimmedBottom (1.8f);
        g.setColour (colours::blackPlastic.darker (0.4f));
        g.fillRoundedRectangle (face.translated (0.0f, 1.4f), 1.5f);
        g.setColour (juce::Colour (0xff38332d).brighter (highlighted ? 0.25f : 0.12f));
        g.fillRoundedRectangle (face, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillRect (face.reduced (2.0f, 0.0f).withHeight (1.0f).translated (0.0f, 1.0f));
    }

    // Växlingsknappar har en LED till vänster. "active" = något pågår (t.ex. sekvensern spelar).
    if (b.getClickingTogglesState())
    {
        const bool lit = b.getToggleState() || (bool) b.getProperties().getWithDefault ("active", false);
        const float d = std::min (8.0f, r.getHeight() - 10.0f);
        drawLamp (g, juce::Rectangle<float> (r.getX() + 8.0f, r.getCentreY() - d * 0.5f + (pressed ? 0.5f : 0.0f), d, d),
                  colours::lampRed, colours::lampRedOff, lit);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    auto r = b.getLocalBounds().reduced (4, 0);
    const bool pressed = down || (b.getClickingTogglesState() && b.getToggleState());
    if (b.getClickingTogglesState())
        r.removeFromLeft (14);   // plats för LED:en
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (colours::text.withAlpha (b.isEnabled() ? (pressed ? 1.0f : 0.85f) : 0.4f));
    g.drawFittedText (b.getButtonText().toUpperCase(), r.translated (0, pressed ? 1 : 0), juce::Justification::centred, 1);
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    // Sifferrutor (Pulses, From/To …): liten bärnstensdisplay.
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setColour (juce::Label::backgroundColourId, colours::dispGlass);
    l->setColour (juce::Label::textColourId, colours::dispOn);
    l->setColour (juce::Label::outlineColourId, juce::Colours::black);
    l->setColour (juce::TextEditor::backgroundColourId, colours::dispGlass);
    l->setColour (juce::TextEditor::textColourId, colours::dispOn);
    l->setColour (juce::TextEditor::highlightColourId, colours::lampAmber.withAlpha (0.4f));
    l->setFont (monoFont (12.0f));
    return l;
}

void LookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
    {
        const auto r = label.getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.expanded (1.0f), 2.0f);
        g.setColour (colours::dispGlass);
        g.fillRect (r);
        if (! label.isBeingEdited())
        {
            g.setColour (colours::dispOn.withAlpha (label.isEnabled() ? 1.0f : 0.4f));
            g.setFont (monoFont (12.0f));
            g.drawFittedText (label.getText(), label.getLocalBounds().reduced (2, 0), juce::Justification::centred, 1);
        }
        return;
    }
    LookAndFeel_V4::drawLabel (g, label);
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (juce::Colour (0xff2a2724));
    g.setColour (colours::dimText.withAlpha (0.5f));
    g.drawRect (0, 0, width, height, 1);
}

//==============================================================================
Control::Control (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& text,
                  juce::Colour colour, bool isChoice)
{
    label.setText (text.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (panelFont (11.0f).withExtraKerningFactor (0.06f));
    label.setColour (juce::Label::textColourId, colours::dimText);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    auto* param = apvts.getParameter (paramId);
    jassert (param != nullptr);

    if (isChoice)
    {
        combo = std::make_unique<juce::ComboBox>();
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            combo->addItemList (choice->choices, 1);
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
            combo->addItemList ({ "Off", "On" }, 1);
        comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramId, *combo);
        combo->setTooltip (param->getName (64));
        addAndMakeVisible (*combo);
    }
    else
    {
        slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        slider->setName (paramId);
        slider->setColour (juce::Slider::rotarySliderFillColourId, colour);
        slider->setPopupDisplayEnabled (true, true, nullptr, 1500);
        slider->setMouseDragSensitivity (220);
        sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, *slider);
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            slider->setDoubleClickReturnValue (true, ranged->convertFrom0to1 (ranged->getDefaultValue()));
        slider->setTooltip (param->getName (64) + " (double-click = default)");
        addAndMakeVisible (*slider);
    }
}

void Control::resized()
{
    auto r = getLocalBounds();
    auto labelArea = r.removeFromBottom (17);
    label.setBounds (labelArea);

    if (slider != nullptr)
    {
        const int size = std::min (r.getWidth(), r.getHeight());
        slider->setBounds (r.withSizeKeepingCentre (size, size));
    }
    else if (combo != nullptr)
    {
        combo->setBounds (r.withSizeKeepingCentre (std::min (r.getWidth() - 4, 104), 24));
    }
}

//==============================================================================
Section::Section (const char* t, juce::Colour c) : title (juce::String::fromUTF8 (t)), colour (c) {}

void Section::add (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& label,
                   bool isChoice)
{
    controls.push_back (std::make_unique<Control> (apvts, paramId, label, colour, isChoice));
    addAndMakeVisible (*controls.back());
}

void Section::paint (juce::Graphics& g)
{
    drawSectionFrame (g, getLocalBounds().toFloat().reduced (3.0f), title, note);

    // Grupp (undertonen): tunn ram runt rattarna och en liten rubrik i ramens överkant.
    if (groupFirst >= 0 && groupFirst < (int) controls.size())
    {
        auto box = controls[(size_t) groupFirst]->getBounds().getUnion (controls.back()->getBounds()).toFloat()
                       .expanded (2.0f, 0.0f).withTrimmedTop (-3.0f).withTrimmedBottom (-1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (colours::hairline.withAlpha (0.4f));
        g.drawRoundedRectangle (box, 3.0f, 0.8f);

        const auto f = panelFont (9.0f).withExtraKerningFactor (0.08f);
        const float tw = juce::GlyphArrangement::getStringWidth (f, groupCaption) + 8.0f;
        auto cap = juce::Rectangle<float> (box.getCentreX() - tw * 0.5f, box.getY() - 5.0f, tw, 10.0f);
        g.setColour (colours::metal);
        g.fillRect (cap);
        g.setFont (f);
        g.setColour (colours::dimText);
        g.drawText (groupCaption, cap, juce::Justification::centred);
    }
}

void Section::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (22);
    if (groupFirst >= 0)
        r.removeFromTop (9);   // plats för gruppens rubrik under sektionsrubriken
    if (controls.empty())
        return;

    const int w = r.getWidth() / (int) controls.size();
    for (auto& c : controls)
        c->setBounds (r.removeFromLeft (w));
}
} // namespace sh812::ui

//==============================================================================
Sh812Editor::Sh812Editor (Sh812Processor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      seqPanel (p)
{
    using namespace sh812;
    setLookAndFeel (&lnf);
    auto& s = p.apvts;

    osc1.add (s, pid::osc1Wave, "Wave", true);
    osc1.add (s, pid::osc1Octave, "Octave");
    osc1.add (s, pid::osc1PW, "PW");
    osc1.add (s, pid::osc1SubDiv, "Sub 1 Div");
    osc1.add (s, pid::mixSubh1, "Sub 1");
    osc1.setGroup (3, "SUBHARMONIC 1");

    osc2.add (s, pid::osc2Wave, "Wave", true);
    osc2.add (s, pid::osc2Semi, "Semi");
    osc2.add (s, pid::osc2Fine, "Fine");
    osc2.add (s, pid::osc2PW, "PW");
    osc2.add (s, pid::osc2SubDiv, "Sub 2 Div");
    osc2.add (s, pid::mixSubh2, "Sub 2");
    osc2.setGroup (4, "SUBHARMONIC 2");

    osc3.add (s, pid::osc3Wave, "Wave", true);
    osc3.add (s, pid::osc3Semi, "Semi");
    osc3.add (s, pid::osc3Fine, "Fine");
    osc3.add (s, pid::osc3PW, "PW");
    osc3.add (s, pid::osc3SubDiv, "Sub 3 Div");
    osc3.add (s, pid::mixSubh3, "Sub 3");
    osc3.setGroup (4, "SUBHARMONIC 3");

    mixer.add (s, pid::mixOsc1, "Osc 1");
    mixer.add (s, pid::mixOsc2, "Osc 2");
    mixer.add (s, pid::mixOsc3, "Osc 3");
    mixer.add (s, pid::mixSub, "Sub Oct");
    mixer.add (s, pid::mixNoise, "Noise");

    filter.add (s, pid::filterType, "Type", true);
    filter.add (s, pid::cutoff, "Cutoff");
    filter.add (s, pid::resonance, "Reso");
    filter.add (s, pid::drive, "Drive");
    filter.add (s, pid::filterEnv, "Env");
    filter.add (s, pid::keyTrack, "Key");
    filter.add (s, pid::filterVel, "Velocity");
    filter.add (s, pid::feedback, "Feedback");
    filter.add (s, pid::warmth, "Warmth");

    filterEnv.add (s, pid::fAttack, "Attack");
    filterEnv.add (s, pid::fDecay, "Decay");
    filterEnv.add (s, pid::fSustain, "Sustain");
    filterEnv.add (s, pid::fRelease, "Release");

    ampEnv.add (s, pid::aAttack, "Attack");
    ampEnv.add (s, pid::aDecay, "Decay");
    ampEnv.add (s, pid::aSustain, "Sustain");
    ampEnv.add (s, pid::aRelease, "Release");
    ampEnv.add (s, pid::ampVel, "Velocity");

    lfo.add (s, pid::lfoWave, "Wave", true);
    lfo.add (s, pid::lfoRate, "Rate");
    lfo.add (s, pid::lfoFade, "Fade In");
    lfo.add (s, pid::lfoPitch, "Pitch");
    lfo.add (s, pid::lfoFilter, "Filter");
    lfo.add (s, pid::lfoPW, "PW");

    voice.add (s, pid::voiceMode, "Mode", true);
    voice.add (s, pid::glide, "Glide");
    voice.add (s, pid::bendRange, "Bend");
    voice.add (s, pid::drift, "Drift");
    voice.add (s, pid::spread, "Spread");
    voice.add (s, pid::unison, "Unison");
    voice.add (s, pid::uniDetune, "Detune");

    fx.add (s, pid::chorus, "Chorus", true);
    fx.add (s, pid::delaySync, "Sync", true);
    fx.add (s, pid::delayTime, "Time");
    fx.add (s, pid::delayFb, "Feedback");
    fx.add (s, pid::delayMix, "Delay");
    fx.add (s, pid::reverbMix, "Reverb");

    output.add (s, pid::master, "Volume");

    lfo2.add (s, pid::lfo2Wave, "Wave", true);
    lfo2.add (s, pid::lfo2Rate, "Rate");
    lfo2.add (s, pid::lfo2Sync, "Sync", true);
    {
        auto sections = modSections();
        for (int m = 0; m < numModSlots; ++m)
        {
            auto& section = *sections[(size_t) m + 1];
            section.add (s, pid::modSrcIds[m], "Source", true);
            section.add (s, pid::modDstIds[m], "Destination", true);
            section.add (s, pid::modAmtIds[m], "Amount");
        }
        for (auto* c : sections)
            content.addChildComponent (c);
    }

    for (auto* c : std::initializer_list<juce::Component*> { &osc1, &osc2, &osc3, &mixer, &filter, &filterEnv, &ampEnv,
                                                             &lfo, &voice, &fx, &output })
        content.addAndMakeVisible (c);

    rebuildPresetList();
    presetBox.setTextWhenNothingSelected ("PRESET");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= userIdBase)
            selectEntry (-(id - userIdBase + 1));
        else if (id > 0)
            selectEntry (id - 1);
    };
    content.addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    content.addAndMakeVisible (prevButton);
    content.addAndMakeVisible (nextButton);

    saveButton.setTooltip (juce::String ("Save the current settings as a user preset: ")
                           + Sh812Processor::getUserPresetFolder().getFullPathName());
    saveButton.onClick = [this] { savePresetDialog(); };
    deleteButton.setTooltip ("Delete the selected user preset");
    deleteButton.onClick = [this] { deletePresetDialog(); };
    content.addAndMakeVisible (saveButton);
    content.addAndMakeVisible (deleteButton);


    keyboard.setAvailableRange (24, 108);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (22.0f);
    // Elfenbensvita tangenter, svarta halvtoner.
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffd8d0bc));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff141412));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, sh812::ui::colours::lampRed.withAlpha (0.55f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, sh812::ui::colours::lampAmber.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff6e6655));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, juce::Colour (0xff5d5647));
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, sh812::ui::colours::metal);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, sh812::ui::colours::text);
    keyboard.setWantsKeyboardFocus (false);
    content.addAndMakeVisible (keyboard);
    content.addAndMakeVisible (seqPanel);
    brandHotspot.setTooltip (juce::String::fromUTF8 ("Falk Instruments  \xc2\xb7  SH-812 v") + SH812_VERSION);
    content.addAndMakeVisible (brandHotspot);
    buildGuide();
    // Panelerna skapades före setLookAndFeel: låt alla barn (t.ex. sifferrutor) byggas om med vårt skin.
    sendLookAndFeelChange();

    addAndMakeVisible (content);
    // Utfällda delar sparas i projektet (inte som parametrar).
    showSeq = (bool) processor.apvts.state.getProperty ("uiShowSeq", false);
    showKeys = (bool) processor.apvts.state.getProperty ("uiShowKeys", false);
    showMod = (bool) processor.apvts.state.getProperty ("uiShowMod", false);
    for (auto* t : { &modToggle, &seqToggle, &keysToggle })
    {
        t->setClickingTogglesState (true);
        content.addAndMakeVisible (*t);
    }
    seqToggle.setToggleState (showSeq, juce::dontSendNotification);
    keysToggle.setToggleState (showKeys, juce::dontSendNotification);
    modToggle.setToggleState (showMod, juce::dontSendNotification);
    modToggle.setTooltip ("Show/hide LFO 2 and the modulation matrix. The LED lights when a slot is in use.");
    seqToggle.setTooltip ("Show/hide the step sequencer. The LED lights while it plays.");
    keysToggle.setTooltip ("Show/hide the keyboard");
    seqToggle.onClick = [this] { setPanelsVisible (seqToggle.getToggleState(), showKeys, showMod); };
    keysToggle.onClick = [this] { setPanelsVisible (showSeq, keysToggle.getToggleState(), showMod); };
    modToggle.onClick = [this] { setPanelsVisible (showSeq, showKeys, modToggle.getToggleState()); };

    setResizable (true, true);
    applyPanelSize (1.0f);

    refreshPresetBox();
    startTimerHz (30);
}

// Hjälpsidan bakom Falk-loggan.
void Sh812Editor::buildGuide()
{
    using namespace sh812::ui;
    auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
    falk::guide::Setup setup { "SH-812", SH812_VERSION, text (Sh812Assets::guide_txt, Sh812Assets::guide_txtSize), text (Sh812Assets::together_txt, Sh812Assets::together_txtSize),
                               text (Sh812Assets::controls_txt, Sh812Assets::controls_txtSize), {}, {} };
    setup.presetName = [this] { const auto u = processor.getUserPresetName(); return u.isNotEmpty() ? u : processor.getProgramName (processor.getCurrentProgram()); };
    setup.extra = [this]
    {
        // Stegsekvensen: halvtoner från den hållna tangenten, . = tyst.
        juce::String s ("STEP PATTERN (semitones from the held key, . = silent, ! = accent)\n");
        const auto& pat = processor.getPattern();
        const int len = juce::jlimit (1, 32, (int) processor.apvts.getRawParameterValue (sh812::pid::seqLength)->load());
        for (int i = 0; i < len; ++i)
            s << (pat.on[(size_t) i].load() ? juce::String (pat.pitch[(size_t) i].load()) + (pat.accent[(size_t) i].load() ? "!" : "") : juce::String (".")) << " ";
        return s + "\n";
    };
    falk::guide::Style style { colours::metal, colours::text, colours::dimText, colours::hairline, colours::dispGlass, colours::dispOn, colours::blackPlastic,
                               juce::Colour (0xffebe5d4), [] (float h) { return panelFont (h, false); }, [] (float h) { return panelFont (h, true); }, headFont, monoFont };
    guide = std::make_unique<falk::guide::Panel> (processor, std::move (setup), std::move (style));
    logoButton = std::make_unique<falk::guide::LogoButton> (colours::text, [] (float h) { return panelFont (h, true); });
    guide->onClose = [this] { logoButton->setOpen (false); };
    logoButton->onClick = [this]
    {
        if (guide->isVisible()) { guide->close(); return; }
        logoButton->setOpen (true);
        guide->open();
    };
    content.addChildComponent (*guide);
    content.addAndMakeVisible (*logoButton);
}

Sh812Editor::~Sh812Editor()
{
    setLookAndFeel (nullptr);
}

int Sh812Editor::currentBaseHeight() const
{
    return synthH + (showMod ? unitGap + modH : 0) + (showSeq ? unitGap + seqH : 0) + (showKeys ? unitGap + keysH : 0);
}

void Sh812Editor::setPanelsVisible (bool sequencer, bool keys, bool modulation)
{
    showMod = modulation;
    processor.apvts.state.setProperty ("uiShowMod", showMod, nullptr);
    modToggle.setToggleState (showMod, juce::dontSendNotification);
    showSeq = sequencer;
    showKeys = keys;
    processor.apvts.state.setProperty ("uiShowSeq", showSeq, nullptr);
    processor.apvts.state.setProperty ("uiShowKeys", showKeys, nullptr);
    seqToggle.setToggleState (showSeq, juce::dontSendNotification);
    keysToggle.setToggleState (showKeys, juce::dontSendNotification);
    applyPanelSize (getWidth() > 0 ? (float) getWidth() / (float) baseWidth : 1.0f);
}

void Sh812Editor::applyPanelSize (float scale)
{
    const int h = currentBaseHeight();
    for (auto* c : modSections())
        c->setVisible (showMod);
    seqPanel.setVisible (showSeq);
    keyboard.setVisible (showKeys);
    content.setSize (baseWidth, h);

    // Nya gränser och proportioner för den nya höjden innan storleken ändras.
    setResizeLimits (baseWidth * 6 / 10, h * 6 / 10, baseWidth * 2, h * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) h);
    setSize (juce::roundToInt ((float) baseWidth * scale), juce::roundToInt ((float) h * scale));
    resized();
    repaint();
}

void Sh812Editor::paintOverChildren (juce::Graphics& g)
{
    using namespace sh812::ui;
    g.addTransform (content.getTransform());
    if (grimeOverlay.isNull())
        grimeOverlay = makeGrimeOverlay (baseWidth, baseHeight);
    // Fint korn över allt (ojämnt tryck), mycket svagt.
    const int h = currentBaseHeight();
    g.setOpacity (0.35f);
    g.drawImage (grimeOverlay, 0, 0, baseWidth, h, 0, 0, baseWidth, h);
    g.setOpacity (1.0f);
}

void Sh812Editor::paint (juce::Graphics& g)
{
    using namespace sh812::ui;
    g.fillAll (juce::Colour (0xff1b1a18));   // bakom enheterna

    g.addTransform (content.getTransform());
    if (panelTexture.isNull())
        panelTexture = makePanelTexture (innerW, baseHeight);

    // En enhet: plåt med textur, fasad kant och skruvar i hörnen.
    auto drawUnit = [&] (int y, int h)
    {
        g.drawImage (panelTexture, earW, y, innerW, h, 0, y, innerW, h);
        const auto r = juce::Rectangle<float> ((float) earW, (float) y, (float) innerW, (float) h);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawLine (r.getX() + 1.0f, r.getY() + 1.0f, r.getRight() - 1.0f, r.getY() + 1.0f, 1.5f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRect (r, 1.0f);
        for (auto p : { juce::Point<float> (r.getX() + 11.0f, r.getY() + 11.0f), { r.getRight() - 11.0f, r.getY() + 11.0f },
                        { r.getX() + 11.0f, r.getBottom() - 11.0f }, { r.getRight() - 11.0f, r.getBottom() - 11.0f } })
            drawScrew (g, p, 5.0f, 0.4f + p.x * 0.01f + p.y * 0.013f);
    };

    int y = 0;
    drawUnit (y, synthH);
    y += synthH;
    if (showMod)  { y += unitGap; drawUnit (y, modH);  y += modH; }
    if (showSeq)  { y += unitGap; drawUnit (y, seqH);  y += seqH; }
    if (showKeys) { y += unitGap; drawUnit (y, keysH); y += keysH; }

    // Produktnamn uppe till vänster, Falk-monogrammet uppe till höger. Versionen svagt nere i hörnet.
    drawBrandHeader (g, juce::Rectangle<float> ((float) earW + 28.0f, 16.0f, 400.0f, 44.0f), "SH-812", "POLYPHONIC SYNTHESIZER");
    drawLogo (g, { (float) (earW + innerW) - 28.0f, 14.0f }, 36.0f);
    g.setFont (panelFont (9.0f, false));
    g.setColour (colours::dimText.withAlpha (0.5f));
    g.drawText ("v" SH812_VERSION, juce::Rectangle<float> ((float) (earW + innerW) - 90.0f, (float) synthH - 16.0f, 60.0f, 12.0f),
                juce::Justification::centredRight);
}

void Sh812Editor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content.setTransform (juce::AffineTransform::scale (scale));

    // --- Synthenheten
    auto r = juce::Rectangle<int> (earW, 0, innerW, synthH).reduced (12, 8);

    brandHotspot.setBounds (earW + 24, 12, 260, 44);
    logoButton->setBounds (earW + innerW - 66, 11, 44, 51);
    guide->setBounds (earW + 12, 66, innerW - 24, currentBaseHeight() - 78);
    auto header = r.removeFromTop (50);
    header.removeFromLeft (190);
    header.removeFromRight (58);   // plats för Falk-monogrammet
    nextButton.setBounds (header.removeFromRight (34).reduced (0, 8));
    header.removeFromRight (4);
    presetBox.setBounds (header.removeFromRight (206).reduced (0, 8));
    header.removeFromRight (4);
    prevButton.setBounds (header.removeFromRight (34).reduced (0, 8));
    header.removeFromRight (8);
    deleteButton.setBounds (header.removeFromRight (96).reduced (0, 8));
    header.removeFromRight (4);
    saveButton.setBounds (header.removeFromRight (84).reduced (0, 8));
    header.removeFromRight (8);
    keysToggle.setBounds (header.removeFromRight (94).reduced (0, 8));
    header.removeFromRight (4);
    seqToggle.setBounds (header.removeFromRight (94).reduced (0, 8));
    header.removeFromRight (4);
    modToggle.setBounds (header.removeFromRight (94).reduced (0, 8));

    const int rowH = r.getHeight() / 4;
    const int unit = r.getWidth() / 16;   // 16 kolumner totalt per rad

    auto row1 = r.removeFromTop (rowH);
    {
        // Bredd efter antal rattar: OSC 1 (5), OSC 2 (6), OSC 3 (6), Nivåer (5).
        const int w = row1.getWidth();
        osc1.setBounds (row1.removeFromLeft (w * 5 / 22));
        osc2.setBounds (row1.removeFromLeft (w * 6 / 22));
        osc3.setBounds (row1.removeFromLeft (w * 6 / 22));
        mixer.setBounds (row1);
    }

    auto row2 = r.removeFromTop (rowH);
    filter.setBounds (row2.removeFromLeft (unit * 11));
    filterEnv.setBounds (row2);

    auto row3 = r.removeFromTop (rowH);
    ampEnv.setBounds (row3.removeFromLeft (unit * 7));
    lfo.setBounds (row3);

    auto row4 = r;
    voice.setBounds (row4.removeFromLeft (unit * 15 / 2));
    fx.setBounds (row4.removeFromLeft (unit * 13 / 2));
    output.setBounds (row4);

    // --- Sekvenser- och klaviaturenheterna under
    int y = synthH;
    if (showMod)
    {
        y += unitGap;
        auto m = juce::Rectangle<int> (earW, y, innerW, modH).reduced (12, 5);
        const int w = m.getWidth() / 5;
        for (auto* c : modSections())
            c->setBounds (m.removeFromLeft (w));
        y += modH;
    }
    if (showSeq)
    {
        y += unitGap;
        seqPanel.setBounds (juce::Rectangle<int> (earW, y, innerW, seqH).reduced (12, 6));
        y += seqH;
    }
    if (showKeys)
    {
        y += unitGap;
        keyboard.setBounds (juce::Rectangle<int> (earW, y, innerW, keysH).reduced (14, 8));
    }
}

void Sh812Editor::timerCallback()
{
    const int counter = processor.programChangeCounter.load();
    if (counter != lastProgramCounter)
    {
        lastProgramCounter = counter;
        refreshPresetBox();
        seqPanel.bindState();
    }

    if (showSeq)
        seqPanel.refresh();

    // Lampan på Sekv.-knappen lyser gult när sekvensern spelar men är infälld.
    const bool seqActive = ! showSeq && processor.getCurrentStep() >= 0;
    if ((bool) seqToggle.getProperties().getWithDefault ("active", false) != seqActive)
    {
        seqToggle.getProperties().set ("active", seqActive);
        seqToggle.repaint();
    }

    // Samma sak för MOD: lyser när matrisen gör något fast enheten är infälld.
    bool modActive = false;
    for (int m = 0; m < sh812::numModSlots && ! showMod; ++m)
        modActive = modActive || (processor.apvts.getRawParameterValue (sh812::pid::modSrcIds[m])->load() > 0.5f
                                  && processor.apvts.getRawParameterValue (sh812::pid::modDstIds[m])->load() > 0.5f
                                  && std::abs (processor.apvts.getRawParameterValue (sh812::pid::modAmtIds[m])->load()) > 0.001f);
    if ((bool) modToggle.getProperties().getWithDefault ("active", false) != modActive)
    {
        modToggle.getProperties().set ("active", modActive);
        modToggle.repaint();
    }

    const int v = processor.getActiveVoiceCount();
    if (v != lastVoices)
    {
        lastVoices = v;
        output.setHeaderNote ("VOICES " + juce::String (v) + "/"
                              + juce::String (sh812::dsp::SynthEngine::maxVoices));
    }
}

void Sh812Editor::rebuildPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    presetOrder.clear();

    // Egna presets överst.
    userFiles = Sh812Processor::getUserPresetFiles();
    if (! userFiles.isEmpty())
    {
        presetBox.addSectionHeading ("User");
        for (int i = 0; i < userFiles.size(); ++i)
        {
            presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), userIdBase + i);
            presetOrder.push_back (-(i + 1));
        }
    }

    // Fabrikspresets grupperade per kategori (i den ordning kategorin först förekommer).
    // ID = programnummer + 1, så ordningen i listan påverkar inte sparade projekt.
    const auto& presets = sh812::getFactoryPresets();
    juce::StringArray categories;
    for (const auto& pr : presets)
        categories.addIfNotAlreadyThere (pr.category);
    for (const auto& category : categories)
    {
        presetBox.addSectionHeading (category);
        for (size_t i = 0; i < presets.size(); ++i)
            if (presets[i].category == category)
            {
                presetBox.addItem (presets[i].name, (int) i + 1);
                presetOrder.push_back ((int) i);
            }
    }
}

int Sh812Editor::currentUserIndex() const
{
    const auto name = processor.getUserPresetName();
    if (name.isEmpty())
        return -1;
    const auto legal = juce::File::createLegalFileName (name);
    for (int i = 0; i < userFiles.size(); ++i)
        if (userFiles[i].getFileNameWithoutExtension() == legal)
            return i;
    return -1;
}

void Sh812Editor::selectEntry (int entry)
{
    if (entry >= 0)
    {
        if (entry != processor.getCurrentProgram() || processor.getUserPresetName().isNotEmpty())
            processor.setCurrentProgram (entry);
    }
    else
    {
        const int index = -entry - 1;
        if (juce::isPositiveAndBelow (index, userFiles.size()))
            processor.loadUserPreset (userFiles[index]);
    }
    refreshPresetBox();
}

void Sh812Editor::refreshPresetBox()
{
    const int userIndex = currentUserIndex();
    if (userIndex >= 0)
        presetBox.setSelectedId (userIdBase + userIndex, juce::dontSendNotification);
    else if (processor.getUserPresetName().isNotEmpty())
        presetBox.setText (processor.getUserPresetName(), juce::dontSendNotification);   // filen finns inte längre
    else
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);

    deleteButton.setEnabled (userIndex >= 0);
}

void Sh812Editor::stepPreset (int delta)
{
    // Bläddra i samma ordning som listan visar (egna först, sedan per kategori).
    const int n = (int) presetOrder.size();
    if (n == 0)
        return;
    const int userIndex = currentUserIndex();
    const int current = userIndex >= 0 ? -(userIndex + 1) : processor.getCurrentProgram();
    const auto it = std::find (presetOrder.begin(), presetOrder.end(), current);
    const int pos = it == presetOrder.end() ? 0 : (int) (it - presetOrder.begin());
    selectEntry (presetOrder[(size_t) ((pos + delta + n) % n)]);
}

void Sh812Editor::savePresetDialog()
{
    const auto folder = Sh812Processor::getUserPresetFolder();
    auto suggested = processor.getUserPresetName();
    if (suggested.isEmpty())
        suggested = processor.getProgramName (processor.getCurrentProgram()) + " 2";

    auto* window = new juce::AlertWindow ("Save preset",
                                          "Name. Saved in:\n" + folder.getFullPathName(),
                                          juce::MessageBoxIconType::NoIcon, this);
    window->setLookAndFeel (&lnf);
    window->addTextEditor ("name", suggested);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<Sh812Editor> safe (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, window] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        const auto name = window->getTextEditorContents ("name").trim();
        if (name.isEmpty())
            return;

        auto doSave = [safe, name]
        {
            if (safe == nullptr)
                return;
            const auto file = safe->processor.saveUserPreset (name);
            if (file == juce::File())
            {
                juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                                  .withIconType (juce::MessageBoxIconType::WarningIcon)
                                                  .withTitle ("Could not save")
                                                  .withMessage (Sh812Processor::getUserPresetFolder().getFullPathName())
                                                  .withButton ("OK"), nullptr);
                return;
            }
            safe->rebuildPresetList();
            safe->refreshPresetBox();
        };

        const auto target = Sh812Processor::getUserPresetFolder()
                                .getChildFile (juce::File::createLegalFileName (name) + Sh812Processor::userPresetExtension);
        if (target.existsAsFile())
        {
            juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                              .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                              .withTitle ("Overwrite?")
                                              .withMessage ("\"" + name + "\" already exists.")
                                              .withButton ("Overwrite")
                                              .withButton ("Cancel"),
                                          [doSave] (int r) { if (r == 1) doSave(); });
        }
        else
        {
            doSave();
        }
    }), true);
}

void Sh812Editor::deletePresetDialog()
{
    const int index = currentUserIndex();
    if (index < 0)
        return;

    const auto file = userFiles[index];
    juce::Component::SafePointer<Sh812Editor> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                      .withTitle ("Delete preset?")
                                      .withMessage ("\"" + file.getFileNameWithoutExtension() + "\"")
                                      .withButton ("Delete")
                                      .withButton ("Cancel"),
                                  [safe, file] (int r)
    {
        if (r != 1 || safe == nullptr)
            return;
        file.moveToTrash();
        // Ljudet ligger kvar oförändrat, men är inte längre kopplat till en fil.
        safe->processor.forgetUserPreset();
        safe->rebuildPresetList();
        safe->refreshPresetBox();
    });
}
