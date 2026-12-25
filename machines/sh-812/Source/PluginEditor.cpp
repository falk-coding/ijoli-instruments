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

void drawModule (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, float depth, float lit)
{
    ijoli::look::drawRecess (g, r, 5.0f, depth, lit);
    ijoli::look::drawEngraved (g, title, { r.getX() + 11.0f, r.getY() + 13.0f }, headFont (12.5f), colours::metal, colours::text);
}

void invalidateBackground (juce::Component& c)
{
    if (auto* e = c.findParentComponentOfClass<Sh812Editor>()) e->invalidateBackground();
}

void drawStaticParts (juce::Graphics& g, juce::Component& root, juce::Component& parent, const juce::Component* skip)
{
    for (auto* c : parent.getChildren())
    {
        if (c == skip || ! c->isVisible())
            continue;
        const auto area = root.getLocalArea (&parent, c->getBounds()).toFloat();
        if (auto* section = dynamic_cast<Section*> (c))
        {
            juce::Graphics::ScopedSaveState save (g);
            g.addTransform (juce::AffineTransform::translation (area.getPosition()));
            section->paintStatic (g);
        }
        if (auto* s = dynamic_cast<juce::Slider*> (c); s != nullptr && s->isRotary())
        {
            const auto p = s->getRotaryParameters();
            ijoli::look::drawKnobBed (g, area, powder, p.startAngleRadians, p.endAngleRadians, ijoli::look::collarRadius);
        }
        else if (dynamic_cast<juce::ComboBox*> (c) != nullptr || c->getProperties().contains ("glass")
                 || (dynamic_cast<juce::Label*> (c) != nullptr && dynamic_cast<juce::Slider*> (&parent) != nullptr))
            ijoli::look::drawGlassSpill (g, area.reduced (2.5f));
        else
            drawStaticParts (g, root, *c, skip);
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
    // Skalan och skuggan ligger i bakgrunden (drawStaticParts).
    const auto id = slider.getName();
    const bool silver = id == pid::cutoff || id == pid::resonance || id == pid::master;
    ijoli::look::drawCollarKnob (g, juce::Rectangle<int> (x, y, width, height).toFloat(), startAngle + pos * (endAngle - startAngle), metal, silver);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox&)
{
    // Väljare = liten försänkt bärnstensdisplay.
    ijoli::look::drawGlass (g, juce::Rectangle<float> ((float) width, (float) height).reduced (2.5f), true);
    if (width >= 62)   // smala väljare: ingen pil, så att texten får plats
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
    const bool narrow = box.getWidth() < 62;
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
    ijoli::look::drawKey (g, r, powder.key, pressed, highlighted);

    // Växlingsknappar har en LED till vänster. "active" = något pågår (t.ex. sekvensern spelar).
    if (b.getClickingTogglesState())
    {
        const bool lit = b.getToggleState() || (bool) b.getProperties().getWithDefault ("active", false);
        const bool small = b.getWidth() < 62;
        ijoli::look::drawLamp (g, { small ? 9.0f : 12.0f, r.getCentreY() + (pressed ? 0.6f : -0.8f) }, small ? 2.6f : 3.2f, lit ? 1.0f : 0.0f,
                              b.isColourSpecified (juce::TextButton::buttonOnColourId) ? b.findColour (juce::TextButton::buttonOnColourId) : ijoli::look::amberLight);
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
    const bool number = dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr;
    if (number || label.getProperties().contains ("glass"))
    {
        ijoli::look::drawGlass (g, label.getLocalBounds().toFloat().reduced (2.0f), ! number);
        if (! label.isBeingEdited())
        {
            g.setFont (number ? monoFont (12.0f) : label.getFont());
            ijoli::look::drawAmberText (g, label.getText(), label.getLocalBounds().toFloat().reduced (number ? 0.0f : 8.0f, 0.0f),
                                       number ? juce::Justification::centred : juce::Justification::centredLeft, label.isEnabled() ? 1.0f : 0.4f);
        }
        return;
    }
    if (dynamic_cast<juce::ComboBox*> (label.getParentComponent()) != nullptr)
    {
        const bool left = label.getJustificationType().testFlags (juce::Justification::left);
        g.setFont (label.getFont());
        ijoli::look::drawAmberText (g, label.getText(), label.getLocalBounds().toFloat().withTrimmedLeft (left ? 3.0f : 0.0f), label.getJustificationType(),
                                   label.isEnabled() ? 1.0f : 0.5f);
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
        const int size = std::min ({ r.getWidth(), r.getHeight(), knobLimit });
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
    if (note.isEmpty())
        return;
    g.setFont (panelFont (9.5f).withExtraKerningFactor (0.06f));
    g.setColour (colours::dispOn);
    g.drawText (note, getLocalBounds().withTrimmedRight (13).withTrimmedTop (10).withHeight (12), juce::Justification::centredRight, false);
}

void Section::paintStatic (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (4.0f, 3.0f).withTrimmedBottom (1.0f);
    drawModule (g, r, title, depth, depth > 0.1f ? 0.2f : 0.14f);

    // Paren skiljs åt av en tunn, graverad skåra.
    if (pairs)
        for (size_t i = 2; i < controls.size(); i += 2)
        {
            const float x = 0.5f * (float) (controls[i - 1]->getRight() + controls[i]->getX());
            g.setColour (juce::Colours::black.withAlpha (0.38f));
            g.fillRect (x - 1.0f, r.getY() + 32.0f, 1.0f, r.getHeight() - 42.0f);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.fillRect (x, r.getY() + 32.0f, 1.0f, r.getHeight() - 42.0f);
        }
}

void Section::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (22);
    if (controls.empty())
        return;

    constexpr int pairGap = 12;
    const int n = (int) controls.size(), w = (r.getWidth() - (pairs ? (n / 2 - 1) * pairGap : 0)) / n;
    for (int i = 0; i < n; ++i)
    {
        if (pairs && i > 0 && i % 2 == 0)
            r.removeFromLeft (pairGap);
        controls[(size_t) i]->setBounds (r.removeFromLeft (w));
    }
}

void Section::setKnobLimit (int size)
{
    for (auto& c : controls)
        c->knobLimit = size;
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
    setOpaque (true);
    setLookAndFeel (&lnf);
    auto& s = p.apvts;

    osc1.add (s, pid::osc1Wave, "Wave", true);
    osc1.add (s, pid::osc1Octave, "Octave");
    osc1.add (s, pid::osc1PW, "PW");

    osc2.add (s, pid::osc2Wave, "Wave", true);
    osc2.add (s, pid::osc2Semi, "Semi");
    osc2.add (s, pid::osc2Fine, "Fine");
    osc2.add (s, pid::osc2PW, "PW");

    osc3.add (s, pid::osc3Wave, "Wave", true);
    osc3.add (s, pid::osc3Semi, "Semi");
    osc3.add (s, pid::osc3Fine, "Fine");
    osc3.add (s, pid::osc3PW, "PW");

    // Undertonerna i en egen modul: ett par (delning + nivå) per oscillator.
    subs.add (s, pid::osc1SubDiv, "Sub 1 Div");
    subs.add (s, pid::mixSubh1, "Sub 1");
    subs.add (s, pid::osc2SubDiv, "Sub 2 Div");
    subs.add (s, pid::mixSubh2, "Sub 2");
    subs.add (s, pid::osc3SubDiv, "Sub 3 Div");
    subs.add (s, pid::mixSubh3, "Sub 3");
    subs.setPairs();
    for (auto* c : { &osc1, &osc2, &osc3, &subs })
        c->setKnobLimit (52);

    mixer.add (s, pid::mixOsc1, "Osc 1");
    mixer.add (s, pid::mixOsc2, "Osc 2");
    mixer.add (s, pid::mixOsc3, "Osc 3");
    mixer.add (s, pid::mixSub, "Sub Oct");
    mixer.add (s, pid::mixNoise, "Noise");

    filter.setDepth (0.17f);   // filtret är maskinens hjärta och ligger djupare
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

    for (auto* c : std::initializer_list<juce::Component*> { &osc1, &osc2, &osc3, &subs, &mixer, &filter, &filterEnv, &ampEnv,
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
    brandHotspot.setTooltip (juce::String::fromUTF8 ("ijoli instruments  \xc2\xb7  SH-812 ver.") + SH812_VERSION);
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
    clock = std::make_unique<ijoli::look::Clock> (*this, [this] (bool visible) { return tick (visible); });
    if (processor.licence.locked()) { logoButton->onClick(); guide->showLicence (true); }
}

// Hjälpsidan bakom ijoli-loggan.
void Sh812Editor::buildGuide()
{
    using namespace sh812::ui;
    auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
    ijoli::guide::Setup setup { "SH-812", SH812_VERSION, text (Sh812Assets::guide_txt, Sh812Assets::guide_txtSize), text (Sh812Assets::together_txt, Sh812Assets::together_txtSize),
                               text (Sh812Assets::controls_txt, Sh812Assets::controls_txtSize), {}, {} };
    setup.licence = &processor.licence;
    setup.presetName = [this] { const auto u = processor.getUserPresetName(); return u.isNotEmpty() ? u : processor.getProgramName (processor.getCurrentProgram()); };
    setup.extra = [this]
    {
        // Stegsekvensen: halvtoner från den hållna tangenten, . = tyst.
        juce::String s ("STEP PATTERN (semitones from the held key, . = silent, ! = accent)\n");
        const auto& pat = processor.getPattern();
        const int len = processor.currentSeqSettings().length;
        for (int i = 0; i < len; ++i)
            s << (pat.on[(size_t) i].load() ? juce::String (pat.pitch[(size_t) i].load()) + (pat.accent[(size_t) i].load() ? "!" : "") : juce::String (".")) << " ";
        return s + "\n";
    };
    ijoli::guide::Style style { colours::metal, colours::text, colours::dimText, colours::hairline, colours::dispGlass, colours::dispOn, colours::blackPlastic,
                               juce::Colour (0xffebe5d4), [] (float h) { return panelFont (h, false); }, [] (float h) { return panelFont (h, true); }, headFont, monoFont };
    guide = std::make_unique<ijoli::guide::Panel> (processor, std::move (setup), std::move (style));
    logoButton = std::make_unique<ijoli::guide::LogoButton> (colours::text);
    guide->onClose = [this] { logoButton->setOpen (false); };
    guide->onUnlocked = [this] { background.invalidate(); repaint(); };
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

void Sh812Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e0d0c));   // bakom enheterna
    background.draw (g, getWidth(), getHeight(), [this] (juce::Graphics& bg, float pixelScale) { paintBackground (bg, pixelScale); });
}

// Allt som står still. Ritas en gång per storlek (BackgroundCache), aldrig under spelning.
void Sh812Editor::paintBackground (juce::Graphics& g, float pixelScale)
{
    using namespace sh812::ui;
    const float zoom = (float) getWidth() / (float) baseWidth, px = pixelScale * zoom;   // bildpunkter per panelenhet
    g.addTransform (content.getTransform());
    g.setColour (juce::Colour (0xff0e0d0c));
    g.fillRect (0, 0, baseWidth, currentBaseHeight());
    if (plateTile.isNull() || ! juce::approximatelyEqual (plateTileScale, px))
    {
        plateTile = ijoli::look::makeTile (ijoli::look::Texture::powder, px);
        plateTileScale = px;
    }

    // En enhet: plåt med lack, fasad kant och skruvar i hörnen.
    auto drawUnit = [&] (int y, int h)
    {
        const auto r = juce::Rectangle<int> (earW, y, innerW, h).toFloat();
        ijoli::look::drawPlate (g, r, powder, plateTile, px);
        for (auto p : { r.getTopLeft().translated (8.0f, 9.0f), r.getTopRight().translated (-9.0f, 9.0f),
                        r.getBottomLeft().translated (8.0f, -9.0f), r.getBottomRight().translated (-9.0f, -9.0f) })
            ijoli::look::drawScrew (g, p, 4.4f, 0.4f + p.x * 0.01f + p.y * 0.013f);
    };

    int y = 0;
    drawUnit (y, synthH);
    y += synthH;
    if (showMod)  { y += unitGap; drawUnit (y, modH);  y += modH; }
    if (showSeq)  { y += unitGap; drawUnit (y, seqH);  y += seqH; }
    if (showKeys) { y += unitGap; drawUnit (y, keysH); y += keysH; }

    // Produktnamn uppe till vänster, ijoli-märket uppe till höger. Versionen svagt nere i hörnet.
    drawBrandHeader (g, juce::Rectangle<float> ((float) earW + 28.0f, 16.0f, 400.0f, 44.0f), "SH-812", processor.licence.tagline ("POLYPHONIC SYNTHESIZER"));
    drawLogo (g, { (float) (earW + innerW) - 28.0f, 14.0f }, 36.0f);
    g.setFont (panelFont (9.0f, false));
    g.setColour (colours::dimText.withAlpha (0.5f));
    g.drawText ("ver." SH812_VERSION, juce::Rectangle<float> ((float) (earW + innerW) - 90.0f, 47.0f + (float) synthH - 63.0f, 66.0f, 12.0f),
                juce::Justification::centredRight);

    if (showSeq)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::translation (seqPanel.getPosition()));
        seqPanel.paintStatic (g);
    }
    if (showKeys)
        ijoli::look::drawRecess (g, keyboard.getBounds().toFloat().expanded (2.0f), 3.0f, 0.7f, 0.2f);
    drawStaticParts (g, content, content, guide.get());
}

void Sh812Editor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content.setTransform (juce::AffineTransform::scale (scale));

    // --- Synthenheten
    auto r = juce::Rectangle<int> (earW, 0, innerW, synthH).reduced (12, 8);

    brandHotspot.setBounds (earW + 24, 12, 260, 44);
    logoButton->setBounds (earW + innerW - 72, 11, 50, 42);
    guide->setBounds (earW + 12, 66, innerW - 24, currentBaseHeight() - 78);
    auto header = r.removeFromTop (50);
    header.removeFromLeft (190);
    header.removeFromRight (58);   // plats för ijoli-märket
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

    // Varje rad delas efter antal kontroller, i signalens ordning: toner, mixer och filter, kurvor, utgång.
    auto place = [&r, rowH] (std::initializer_list<std::pair<sh812::ui::Section*, int>> sections)
    {
        auto row = r.removeFromTop (rowH);
        int left = 0;
        for (auto& x : sections)
            left += x.second;
        for (auto& x : sections)
        {
            x.first->setBounds (row.removeFromLeft (row.getWidth() * x.second / left));
            left -= x.second;
        }
    };
    place ({ { &osc1, 13 }, { &osc2, 16 }, { &osc3, 16 }, { &subs, 25 } });
    place ({ { &mixer, 5 }, { &filter, 9 } });
    place ({ { &filterEnv, 4 }, { &ampEnv, 5 }, { &lfo, 6 } });
    place ({ { &voice, 15 }, { &fx, 13 }, { &output, 4 } });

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
        keyboard.setBounds (juce::Rectangle<int> (earW, y, innerW, keysH).reduced (22, 9));
    }

    background.windowResized();
    background.invalidate();
}

bool Sh812Editor::tick (bool visible)
{
    if (! visible)
        return false;
    if (background.settled())
        repaint();
    bool moving = false;
    const int counter = processor.programChangeCounter.load();
    if (counter != lastProgramCounter)
    {
        lastProgramCounter = counter;
        refreshPresetBox();
        seqPanel.bindState();
        moving = true;
    }

    if (showSeq)
        moving = seqPanel.refresh();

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
        moving = true;
        output.setHeaderNote ("VOICES " + juce::String (v) + "/"
                              + juce::String (sh812::dsp::SynthEngine::maxVoices));
    }
    return moving;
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
