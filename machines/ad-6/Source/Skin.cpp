#include "Skin.h"
#include "Parameters.h"
#include <BinaryData.h>

namespace ad6::ui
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
    static juce::Typeface::Ptr b = face (Ad6Assets::texgyreheroscnbold_otf, Ad6Assets::texgyreheroscnbold_otfSize);
    static juce::Typeface::Ptr r = face (Ad6Assets::texgyreheroscnregular_otf, Ad6Assets::texgyreheroscnregular_otfSize);
    return juce::Font (juce::FontOptions (bold ? b : r).withHeight (height));
}

juce::Font headFont (float height)
{
    static juce::Typeface::Ptr t = face (Ad6Assets::texgyreherosbold_otf, Ad6Assets::texgyreherosbold_otfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height)).withExtraKerningFactor (0.14f);
}

juce::Font brandFont (float height)
{
    static juce::Typeface::Ptr t = face (Ad6Assets::MichromaRegular_ttf, Ad6Assets::MichromaRegular_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height));
}

juce::Font monoFont (float height)
{
    static juce::Typeface::Ptr t = face (Ad6Assets::DejaVuSansMonoBold_ttf, Ad6Assets::DejaVuSansMonoBold_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (height));
}

juce::Image logoMark()
{
    static juce::Image img = juce::ImageCache::getFromMemory (Ad6Assets::logo_mark_png, Ad6Assets::logo_mark_pngSize);
    return img;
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

void drawStaticParts (juce::Graphics& g, juce::Component& root, juce::Component& parent, const juce::Component* skip)
{
    for (auto* c : parent.getChildren())
    {
        if (c == skip || ! c->isVisible())
            continue;
        const auto area = root.getLocalArea (&parent, c->getBounds()).toFloat();
        if (auto* s = dynamic_cast<juce::Slider*> (c); s != nullptr && s->isRotary())
        {
            const auto r = s->getRotaryParameters();
            ijoli::look::drawKnobBed (g, area, hammer, r.startAngleRadians, r.endAngleRadians, ijoli::look::skirtRadius);
        }
        else if (dynamic_cast<juce::ComboBox*> (c) != nullptr
                 || (dynamic_cast<juce::Label*> (c) != nullptr && dynamic_cast<juce::Slider*> (&parent) != nullptr))
            ijoli::look::drawGlassSpill (g, area.reduced (2.5f));
        else
            drawStaticParts (g, root, *c, skip);
        if (dynamic_cast<juce::Slider*> (c) != nullptr)
            drawStaticParts (g, root, *c, skip);   // sifferrutan
    }
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, colours::dispGlass);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::black);
    setColour (juce::ComboBox::textColourId, colours::dispOn);
    setColour (juce::ComboBox::arrowColourId, colours::dispOn);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::PopupMenu::textColourId, colours::keyText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::lampAmber);
    setColour (juce::PopupMenu::highlightedTextColourId, colours::blackPlastic);
    setColour (juce::PopupMenu::headerTextColourId, colours::lampAmber);
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::TextButton::buttonColourId, colours::blackPlastic);
    setColour (juce::TextButton::textColourOffId, colours::keyText);
    setColour (juce::TextButton::textColourOnId, colours::keyText);
    setColour (juce::Slider::textBoxBackgroundColourId, colours::dispGlass);
    setColour (juce::Slider::textBoxTextColourId, colours::dispOn);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::black);
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::BubbleComponent::outlineColourId, colours::keyText);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff2a2724));
    setColour (juce::TooltipWindow::textColourId, colours::keyText);
    setColour (juce::TooltipWindow::outlineColourId, colours::keyText);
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
    // Skalan och skuggan ligger i bakgrunden (drawStaticParts).
    const auto id = slider.getName();
    const bool capped = id.endsWith (pid::sLevel) || id == pid::master;
    ijoli::look::drawSkirtKnob (g, juce::Rectangle<int> (x, y, width, height).toFloat(), startAngle + pos * (endAngle - startAngle),
                               capped ? colours::knobCap : juce::Colour());
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox&)
{
    // Väljare = liten försänkt bärnstensdisplay.
    ijoli::look::drawGlass (g, juce::Rectangle<float> ((float) width, (float) height).reduced (2.5f), true);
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
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool pressed = down || (b.getClickingTogglesState() && b.getToggleState());
    ijoli::look::drawKey (g, r, hammer.key, pressed, highlighted);

    // Växlingsknappar har en LED till vänster. "active" = något pågår (t.ex. sekvensern spelar).
    if (b.getClickingTogglesState())
    {
        const bool lit = b.getToggleState() || (bool) b.getProperties().getWithDefault ("active", false);
        const bool small = b.getWidth() < 62;
        ijoli::look::drawLamp (g, { small ? 9.0f : 12.0f, r.getCentreY() + (pressed ? 0.6f : -0.8f) }, small ? 2.6f : 3.2f, lit ? 1.0f : 0.0f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    auto r = b.getLocalBounds().reduced (4, 0);
    const bool pressed = down || (b.getClickingTogglesState() && b.getToggleState());
    if (b.getClickingTogglesState())
        r.removeFromLeft (b.getWidth() < 62 ? 10 : 14);   // plats för LED:en
    const auto text = b.getButtonText();
    const bool sign = text == "+" || text == "-";
    g.setFont (sign ? panelFont (16.0f) : getTextButtonFont (b, b.getHeight()));
    g.setColour (colours::keyText.withAlpha (b.isEnabled() ? (pressed ? 1.0f : 0.85f) : 0.4f));
    g.drawFittedText (text == "-" ? juce::String::fromUTF8 ("\xe2\x88\x92") : text.toUpperCase(), r.translated (0, pressed ? 1 : sign ? -1 : 0), juce::Justification::centred, 1);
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
        ijoli::look::drawGlass (g, label.getLocalBounds().toFloat().reduced (2.0f), false);
        if (! label.isBeingEdited())
        {
            g.setFont (monoFont (12.0f));
            ijoli::look::drawAmberText (g, label.getText(), label.getLocalBounds().toFloat(), juce::Justification::centred, label.isEnabled() ? 1.0f : 0.4f);
        }
        return;
    }
    if (dynamic_cast<juce::ComboBox*> (label.getParentComponent()) != nullptr)
    {
        g.setFont (label.getFont());
        ijoli::look::drawAmberText (g, label.getText(), label.getLocalBounds().toFloat().withTrimmedLeft (label.getJustificationType().testFlags (juce::Justification::left) ? 3.0f : 0.0f), label.getJustificationType(), label.isEnabled() ? 1.0f : 0.5f);
        return;
    }
    LookAndFeel_V4::drawLabel (g, label);
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (juce::Colour (0xff2a2724));
    g.setColour (colours::keyText.withAlpha (0.5f));
    g.drawRect (0, 0, width, height, 1);
}

//==============================================================================
Control::Control (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& text,
                  juce::Colour colour, bool isChoice)
{
    label.setText (text.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (panelFont (11.0f).withExtraKerningFactor (0.06f));
    label.setColour (juce::Label::textColourId, colours::text);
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
        slider->setBounds (knobSize > 0 ? r.removeFromBottom (knobSize).withSizeKeepingCentre (knobSize, knobSize)
                                        : r.withSizeKeepingCentre (size, size));
    }
    else if (combo != nullptr)
    {
        combo->setBounds (r.withSizeKeepingCentre (std::min (r.getWidth() - 4, 104), 24));
    }
}

} // namespace ad6::ui
