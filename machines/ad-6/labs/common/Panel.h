#pragma once
// Panelen, byggd ur Product::modules. Samma ljus, rattar och displayer som resten av familjen (look/Hardware.h).
#include "Machine.h"
#include "../../Source/guide/GuidePanel.h"

namespace falk::lab
{
namespace font
{
    juce::Font label (float px, bool bold = true);
    juce::Font head (float px);
    juce::Font brand (float height);
    juce::Font mono (float px);
}
inline const juce::Colour glassColour { 0xff160f0a };
constexpr float rotStart = juce::MathConstants<float>::pi * 1.25f, rotEnd = juce::MathConstants<float>::pi * 2.75f;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
    juce::Font getSliderPopupFont (juce::Slider&) override { return font::label (12.0f, false); }
    juce::Font getPopupMenuFont() override { return font::label (14.0f, false); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
    static void key (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool down);
    static void lampKey (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool on);
    static void arrow (juce::Graphics&, juce::Point<float>, bool right, float size = 3.0f);
private:
    look::BrushedDiscs metal;
};

class PresetBar : public juce::Component, public Ticking
{
public:
    explicit PresetBar (Machine& m) : mc (m) { setTitle ("Preset"); }
    bool tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    Machine& mc;
    juce::String shown, message;
    juce::uint32 until = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    void step (int), menu(), save(), say (const juce::String&);
};

class Panel : public juce::Component, public juce::DragAndDropContainer
{
public:
    explicit Panel (Machine&);
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool tick (bool visible);
    void windowResized() { background.windowResized(); }
    int builds() const { return background.getBuildCount(); }
    falk::guide::Panel& getGuide() { return *guide; }
    void toggleGuide();

private:
    struct Placed { Item item; juce::Rectangle<float> area; bool onPlate; juce::Component* comp; };
    Machine& mc;
    look::BackgroundCache background;
    juce::Image logo;
    std::vector<Placed> placed;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<Ticking*> ticking;
    std::unique_ptr<falk::guide::Panel> guide;
    std::unique_ptr<falk::guide::LogoButton> logoButton;
    juce::String left, right;
    std::vector<float> last;
    int turned = -1;
    juce::uint32 turnedAt = 0;
    juce::Rectangle<float> display() const, presetArea() const;
    void build();
    void paintBackground (juce::Graphics&, float);
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Machine&);
    ~Editor() override;
    void paint (juce::Graphics& g) override { g.fillAll (product().lacquer.plate); }
    void resized() override;
    void refreshNow() { panel.tick (true); }
    int getBackgroundBuilds() const { return panel.builds(); }
    Panel& getPanel() { return panel; }
private:
    Look lnf;
    Panel panel;
    juce::TooltipWindow tips { this, 700 };
    look::Clock clock;
};
} // namespace falk::lab
