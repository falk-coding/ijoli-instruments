#include "Panel.h"
#include <BinaryData.h>

namespace falk::lab
{
namespace
{
    juce::Font face (const char* data, int size, float kern)
    {
        return juce::Font (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (data, (size_t) size))).withExtraKerningFactor (kern);
    }
    const Product& P() { return product(); }
    float bodyRadius() { return P().knob == Knob::wing ? look::wingRadius : P().knob == Knob::skirt ? look::skirtRadius : look::collarRadius; }
    void amber (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Justification j, float px = 11.0f, float alpha = 1.0f)
    {
        auto f = font::mono (px);
        const float w = juce::GlyphArrangement::getStringWidth (f, s);
        if (w > r.getWidth()) f = f.withHorizontalScale (juce::jmax (0.66f, r.getWidth() / w));
        g.setFont (f);
        look::drawAmberText (g, s, r, j, alpha);
    }
}

juce::Font font::label (float px, bool bold)
{
    static auto b = face (LabAssets::texgyreheroscnbold_otf, LabAssets::texgyreheroscnbold_otfSize, 0.06f);
    static auto r = face (LabAssets::texgyreheroscnregular_otf, LabAssets::texgyreheroscnregular_otfSize, 0.06f);
    return (bold ? b : r).withPointHeight (px);
}
juce::Font font::head (float px) { static auto f = face (LabAssets::texgyreherosbold_otf, LabAssets::texgyreherosbold_otfSize, 0.11f); return f.withPointHeight (px); }
juce::Font font::brand (float h) { static auto f = face (LabAssets::MichromaRegular_ttf, LabAssets::MichromaRegular_ttfSize, 0.0f); return f.withHeight (h); }
juce::Font font::mono (float px) { static auto f = face (LabAssets::DejaVuSansMonoBold_ttf, LabAssets::DejaVuSansMonoBold_ttfSize, 0.0f); return f.withPointHeight (px); }

//==============================================================================
Look::Look()
{
    const auto on = look::amberText;
    for (auto [id, c] : { std::pair { (int) juce::BubbleComponent::backgroundColourId, glassColour }, { (int) juce::BubbleComponent::outlineColourId, on.withAlpha (0.5f) },
                          { (int) juce::TooltipWindow::backgroundColourId, glassColour }, { (int) juce::TooltipWindow::outlineColourId, on.withAlpha (0.5f) }, { (int) juce::TooltipWindow::textColourId, on },
                          { (int) juce::PopupMenu::backgroundColourId, glassColour }, { (int) juce::PopupMenu::textColourId, on }, { (int) juce::PopupMenu::headerTextColourId, on },
                          { (int) juce::PopupMenu::highlightedBackgroundColourId, on }, { (int) juce::PopupMenu::highlightedTextColourId, glassColour }, { (int) juce::Slider::textBoxTextColourId, on } })
        setColour (id, c);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float a = rotStart + (rotEnd - rotStart) * pos;
    const auto kind = s.getProperties()["kind"].toString();
    if (kind == "big")                    look::drawMacroKnob (g, r, a, metal, P().macro);
    else if (kind == "silver")            look::drawCollarKnob (g, r, a, metal, true);
    else if (P().knob == Knob::wing)      look::drawWingKnob (g, r, a, P().wingBody, P().wingFin);
    else if (P().knob == Knob::skirt)     look::drawSkirtKnob (g, r, a);
    else                                  look::drawCollarKnob (g, r, a, metal, false);
}
void Look::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& b)
{
    g.setColour (glassColour); g.fillRect (b);
    g.setColour (look::amberText.withAlpha (0.5f)); g.drawRect (b, 1.0f);
}
void Look::key (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, bool down)
{
    look::drawKey (g, r, P().lacquer.key, down);
    g.setColour (P().lacquer.keyInk);
    g.setFont (font::label (10.0f));
    g.drawText (s, r.translated (0.0f, down ? 0.6f : -0.6f), juce::Justification::centred, false);
}
void Look::lampKey (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, bool on)
{
    look::drawKey (g, r, P().lacquer.key, on);
    g.setColour (P().lacquer.keyInk.withAlpha (on ? 1.0f : 0.8f));
    g.setFont (font::label (10.0f));
    g.drawText (s, r.withTrimmedLeft (17.0f).translated (0.0f, on ? 0.6f : -0.6f), juce::Justification::centred, false);
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.getSmallestIntegerContainer());
    look::drawLamp (g, { r.getX() + 11.0f, r.getCentreY() + (on ? 0.6f : 0.0f) }, 3.2f, on ? 1.0f : 0.0f);
}
void Look::arrow (juce::Graphics& g, juce::Point<float> c, bool right, float size)
{
    const float d = right ? size : -size;
    juce::Path p;
    p.addTriangle (c.x + d, c.y, c.x - d * 0.75f, c.y - size, c.x - d * 0.75f, c.y + size);
    g.setColour (look::amberText);
    g.fillPath (p);
}

//==============================================================================
namespace
{
// Val: litet glas med bärnstenstext. Klick i kanterna stegar, klick i mitten öppnar listan.
class Selector : public juce::Component, public Ticking, public juce::SettableTooltipClient
{
public:
    Selector (Machine& m, const char* id) : mc (m), index (P().indexOf (id)), prm (*dynamic_cast<juce::AudioParameterChoice*> (m.apvts.getParameter (id))) { setTitle (prm.getName (40)); }
    bool tick() override { const int v = (int) mc.value (index); if (v == shown) return false; shown = v; repaint(); return true; }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (3.0f);
        look::drawGlass (g, r, false);
        const bool wide = r.getWidth() > 58.0f;
        if (wide) { Look::arrow (g, { r.getX() + 7.0f, r.getCentreY() }, false); Look::arrow (g, { r.getRight() - 7.0f, r.getCentreY() }, true); }
        amber (g, prm.choices[(int) mc.value (index)].toUpperCase(), r.reduced (wide ? 14.0f : 3.0f, 0.0f), juce::Justification::centred, 10.5f);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = prm.choices.size(), v = (int) mc.value (index);
        if (getWidth() > 64 && e.x < 17) { set ((v + n - 1) % n); return; }
        if (getWidth() > 64 && e.x > getWidth() - 17) { set ((v + 1) % n); return; }
        juce::PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        for (int i = 0; i < n; ++i) m.addItem (i + 1, prm.choices[i], true, i == v);
        juce::Component::SafePointer<Selector> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) safe->set (r - 1); });
    }
private:
    Machine& mc; int index; juce::AudioParameterChoice& prm; int shown = -1;
    void set (int v) { prm.beginChangeGesture(); prm.setValueNotifyingHost (prm.convertTo0to1 ((float) v)); prm.endChangeGesture(); tick(); }
};

class LampKey : public juce::Component, public Ticking, public juce::SettableTooltipClient
{
public:
    LampKey (Machine& m, const char* id) : mc (m), index (P().indexOf (id)), prm (*m.apvts.getParameter (id)) { setTitle (prm.getName (40)); }
    bool tick() override { const int v = mc.value (index) > 0.5f ? 1 : 0; if (v == shown) return false; shown = v; repaint(); return true; }
    void paint (juce::Graphics& g) override { Look::lampKey (g, getLocalBounds().toFloat(), P().params[(size_t) index].label, mc.value (index) > 0.5f); }
    void mouseDown (const juce::MouseEvent&) override
    {
        prm.beginChangeGesture(); prm.setValueNotifyingHost (mc.value (index) > 0.5f ? 0.0f : 1.0f); prm.endChangeGesture(); tick();
    }
private:
    Machine& mc; int index; juce::RangedAudioParameter& prm; int shown = -1;
};

// Mönsterrad eller lampmätare.
class StripView : public juce::Component, public Ticking
{
public:
    StripView (Machine& m, const Strip& s) : mc (m), st (s) { setInterceptsMouseClicks (false, false); }
    bool tick() override
    {
        std::array<int, 5> now { st.steps >= 0 ? (int) mc.getEngine().view[(size_t) st.viewIndex].load() : juce::roundToInt (mc.getEngine().view[(size_t) st.viewIndex].load() * (float) lamps * 6.0f),
                                 get (st.steps), get (st.hits), get (st.rotate), st.enabled >= 0 ? get (st.enabled) : 1 };
        if (now == shown) return false;
        shown = now; repaint(); return true;
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        if (st.steps < 0)
        {
            const float w = r.getWidth() / (float) lamps, v = (float) juce::jmax (0, shown[0]) / 6.0f;
            for (int i = 0; i < lamps; ++i) look::drawLamp (g, { r.getX() + w * ((float) i + 0.5f), r.getCentreY() }, 3.2f, juce::jlimit (0.0f, 1.0f, v - (float) i));
            return;
        }
        g.setColour (juce::Colour (0xff0d0b0a));
        g.fillRoundedRectangle (r, 3.0f);
        const int n = juce::jmax (1, shown[1]);
        const float w = (r.getWidth() - 4.0f) / (float) n;
        const bool on = shown[4] > 0;
        for (int i = 0; i < n; ++i)
        {
            const auto p = juce::Rectangle<float> (r.getX() + 2.0f + w * (float) i, r.getY() + 2.5f, w, r.getHeight() - 5.0f).reduced (1.2f, 0.0f);
            const int s = (((i + shown[3]) % n) + n) % n;
            const bool hit = shown[2] > 0 && (s * shown[2]) % n < shown[2], here = i == shown[0];
            look::drawPad (g, p, look::padColour (i));
            if (hit || here)
            {
                const auto c = look::amberLight.withAlpha (! on ? 0.18f : here && hit ? 1.0f : here ? 0.22f : 0.5f);
                g.setGradientFill (juce::ColourGradient::vertical (look::shade (c, 0.25f), p.getY(), look::shade (c, -0.2f), p.getBottom()));
                g.fillRoundedRectangle (p.reduced (0.8f).withTrimmedBottom (2.0f), 1.8f);
            }
        }
    }
private:
    static constexpr int lamps = 12;
    Machine& mc; Strip st; std::array<int, 5> shown { -9, 0, 0, 0, 0 };
    int get (int i) const { return i >= 0 ? juce::roundToInt (mc.value (i)) : 0; }
};

// Dra ut mönstret som MIDI-klipp.
class DragTile : public juce::Component, public Ticking, public juce::SettableTooltipClient
{
public:
    explicit DragTile (Machine& m) : mc (m) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTooltip ("Drag to a track in your DAW"); }
    bool tick() override
    {
        const auto r = mc.dragRange();
        const auto s = juce::String (juce::roundToInt ((r.end - r.start) / r.t.barPpq)) + " BARS" + (r.fromLoop ? " (DAW LOOP)" : "");
        if (s == text) return false;
        text = s; repaint(); return true;
    }
    void paintStatic (juce::Graphics& g) override { look::drawRecess (g, getLocalBounds().toFloat().reduced (1.0f), 3.0f, 0.2f, P().lacquer.plate.getBrightness() > 0.6f ? 0.6f : 0.12f); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (8.0f, 5.0f);
        const auto ink = getProperties()["plate"] ? P().bolted.ink : P().lacquer.ink;
        g.setColour (ink); g.setFont (font::head (11.0f));
        g.drawText ("DRAG MIDI TO DAW", r.removeFromTop (r.getHeight() * 0.52f), juce::Justification::centred, false);
        g.setColour (ink.withAlpha (0.75f)); g.setFont (font::label (10.0f, false));
        g.drawText (text, r, juce::Justification::centred, false);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (busy || e.getDistanceFromDragStart() < 6) return;
        const auto r = mc.dragRange();
        const auto v = mc.snapshot();
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (juce::String (P().name) + " pattern.mid");
        f.deleteFile();
        juce::FileOutputStream out (f);
        if (! out.openedOk() || ! mc.getEngine().exportMidi (v.data(), r.start, r.end, r.t).writeTo (out, 1)) return;
        out.flush();
        busy = true;
        juce::Component::SafePointer<DragTile> safe (this);
        auto& machine = mc;
        const bool ok = juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [safe, &machine]
        {
            if (safe == nullptr) return;
            safe->busy = false;
            if (safe->getTopLevelComponent()->getScreenBounds().contains (juce::Desktop::getMousePosition())) return;     // släppt på eget fönster = ångrat
            if (auto* p = machine.apvts.getParameter ("play")) p->setValueNotifyingHost (0.0f);     // annars spelas allt dubbelt
        });
        if (! ok) busy = false;
    }
private:
    Machine& mc; juce::String text; bool busy = false;
};
} // namespace

//==============================================================================
void PresetBar::say (const juce::String& s) { message = s; until = juce::Time::getMillisecondCounter() + 2500; repaint(); }
bool PresetBar::tick()
{
    bool changed = false;
    if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) { message = {}; changed = true; }
    if (const auto n = mc.getPresetName(); n != shown) { shown = n; changed = true; }
    if (changed) repaint();
    return changed;
}
void PresetBar::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (3.0f);
    look::drawGlass (g, r, true);
    Look::arrow (g, { r.getX() + 8.0f, r.getCentreY() }, false);
    Look::arrow (g, { r.getRight() - 8.0f, r.getCentreY() }, true);
    auto t = message.isNotEmpty() ? message : shown.contains (" - ") ? shown.fromFirstOccurrenceOf (" - ", false, false) : shown;
    amber (g, (t.isEmpty() ? juce::String ("PRESETS") : t).toUpperCase(), r.reduced (17.0f, 0.0f), juce::Justification::centred);
}
void PresetBar::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 22) step (-1); else if (e.x > getWidth() - 22) step (1); else menu();
}
void PresetBar::step (int d)
{
    const auto users = mc.userPresets();
    const int f = mc.getNumPrograms(), total = f + users.size();
    int at = mc.getCurrentProgram();
    if (mc.isUserPreset()) for (int i = 0; i < users.size(); ++i) if (users[i].getFileNameWithoutExtension() == mc.getPresetName()) at = f + i;
    at = (at + d + total) % total;
    if (at < f) mc.setCurrentProgram (at); else if (! mc.loadUserPreset (users[at - f])) say ("COULD NOT LOAD");
    mc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    tick();
}
void PresetBar::menu()
{
    constexpr int saveId = 9001, folderId = 9002, userId = 10000, deleteId = 20000;
    const auto users = mc.userPresets();
    const bool user = mc.isUserPreset();
    juce::StringArray cats; std::vector<juce::PopupMenu> subs; std::vector<bool> tick2;
    for (int i = 0; i < mc.getNumPrograms(); ++i)
    {
        const auto n = mc.getProgramName (i), cat = n.upToFirstOccurrenceOf (" - ", false, false);
        int c = cats.indexOf (cat);
        if (c < 0) { c = cats.size(); cats.add (cat); subs.emplace_back(); tick2.push_back (false); }
        const bool on = ! user && mc.getPresetName() == n;
        subs[(size_t) c].addItem (1 + i, n.fromFirstOccurrenceOf (" - ", false, false), true, on);
        if (on) tick2[(size_t) c] = true;
    }
    juce::PopupMenu m, own, del;
    m.setLookAndFeel (&getLookAndFeel());
    for (int c = 0; c < cats.size(); ++c) m.addSubMenu (cats[c], subs[(size_t) c], true, nullptr, tick2[(size_t) c]);
    m.addSeparator();
    for (int i = 0; i < users.size(); ++i) { const auto n = users[i].getFileNameWithoutExtension(); own.addItem (userId + i, n, true, user && mc.getPresetName() == n); del.addItem (deleteId + i, n); }
    m.addSubMenu ("My presets", own, ! users.isEmpty(), nullptr, user);
    m.addItem (saveId, "Save preset...");
    m.addSubMenu ("Move to trash", del, ! users.isEmpty());
    m.addItem (folderId, "Open preset folder");
    juce::Component::SafePointer<PresetBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, users] (int id)
    {
        if (safe == nullptr || id == 0) return;
        auto& p = safe->mc;
        if (id == saveId) { safe->save(); return; }
        if (id == folderId) { Machine::presetFolder().createDirectory(); Machine::presetFolder().revealToUser(); return; }
        if (id >= deleteId) { safe->say (users[id - deleteId].moveToTrash() ? "MOVED TO TRASH" : "COULD NOT DELETE"); return; }
        if (id >= userId) { if (! p.loadUserPreset (users[id - userId])) safe->say ("COULD NOT LOAD"); } else p.setCurrentProgram (id - 1);
        p.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
        safe->tick();
    });
}
void PresetBar::save()
{
    const auto dir = Machine::presetFolder();
    dir.createDirectory();
    const juce::String ext (P().extension);
    chooser = std::make_unique<juce::FileChooser> ("Save preset", dir.getChildFile ((mc.isUserPreset() ? mc.getPresetName() : juce::String ("My sound")) + ext), "*" + ext);
    juce::Component::SafePointer<PresetBar> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe, ext] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (safe != nullptr && f != juce::File()) safe->say (safe->mc.saveUserPreset (f.withFileExtension (ext)) ? "SAVED" : "COULD NOT SAVE");
    });
}

//==============================================================================
juce::Rectangle<float> Panel::display() const { return { 330.0f, 18.0f, P().width - 330.0f - 292.0f, 34.0f }; }
juce::Rectangle<float> Panel::presetArea() const { return { P().width - 272.0f, 15.0f, 184.0f, 40.0f }; }

Panel::Panel (Machine& m) : mc (m)
{
    setOpaque (true);
    logo = juce::ImageCache::getFromMemory (LabAssets::logo_mark_png, LabAssets::logo_mark_pngSize);
    build();
    auto bar = std::make_unique<PresetBar> (mc);
    ticking.push_back (bar.get());
    bar->setBounds (presetArea().toNearestInt());
    addAndMakeVisible (*bar);
    owned.push_back (std::move (bar));

    auto text = [] (const char* d, int n) { return juce::String::fromUTF8 (d, n); };
    falk::guide::Setup setup { P().name, P().version, text (LabAssets::guide_txt, LabAssets::guide_txtSize), text (LabAssets::together_txt, LabAssets::together_txtSize),
                               text (LabAssets::controls_txt, LabAssets::controls_txtSize), [this] { return mc.getPresetName(); }, {} };
    setup.licence = &mc.licence;
    const auto& mat = P().lacquer;
    falk::guide::Style style { mat.plate, mat.ink, mat.ink.withAlpha (0.8f), mat.ink.withAlpha (0.7f), glassColour, look::amberText, mat.key, mat.keyInk,
                               [] (float h) { return font::label (h * 0.8f, false); }, [] (float h) { return font::label (h * 0.8f, true); }, [] (float h) { return font::head (h * 0.8f); }, [] (float h) { return font::mono (h * 0.8f); } };
    guide = std::make_unique<falk::guide::Panel> (mc, std::move (setup), std::move (style));
    guide->setBounds (20, 66, (int) P().width - 40, (int) P().height - 78);
    logoButton = std::make_unique<falk::guide::LogoButton> (mat.ink);
    logoButton->setTooltip ("Help: tips, recipes and every knob explained");
    logoButton->setBounds ((int) P().width - 79, 11, 50, 46);
    guide->onClose = [this] { logoButton->setOpen (false); background.invalidate(); repaint(); };
    guide->onUnlocked = [this] { background.invalidate(); repaint(); };
    logoButton->onClick = [this] { toggleGuide(); };
    addChildComponent (*guide);
    addAndMakeVisible (*logoButton);
    setSize ((int) P().width, (int) P().height);
    tick (true);
    if (mc.licence.locked()) { toggleGuide(); guide->showLicence (true); }
}
Panel::~Panel() = default;

void Panel::toggleGuide()
{
    if (guide->isVisible()) { guide->close(); return; }
    logoButton->setOpen (true);
    guide->open();
    background.invalidate(); repaint();
}

void Panel::build()
{
    for (const auto& mod : P().modules)
    {
        const bool plate = mod.frame == 3;
        auto in = mod.area.reduced (plate ? 9.0f : 6.0f, 0.0f).withTrimmedTop (juce::String (mod.title).isEmpty() ? 6.0f : plate ? 24.0f : 21.0f).withTrimmedBottom (6.0f);
        std::vector<float> h;
        float sum = 0; int flexible = 0;
        for (const auto& row : mod.rows)
        {
            float x = 0; bool flex = false; int lamps = 0;
            for (const auto& i : row)
            {
                x = juce::jmax (x, i.kind == Kind::big ? 136.0f : i.kind == Kind::knob || i.kind == Kind::silver ? 81.0f : i.kind == Kind::strip ? 28.0f : i.kind == Kind::lamp ? 28.0f : 41.0f);
                flex = flex || (i.kind == Kind::custom && (row.size() == 1 || mod.rows.size() == 1));
                lamps += i.kind == Kind::lamp ? 1 : 0;
            }
            if (lamps > 1) x = juce::jmax (x, 41.0f);                     // samma höjd som en rad med val
            h.push_back (x); sum += x; flexible += flex ? 1 : 0;
        }
        const float spare = juce::jmax (0.0f, in.getHeight() - sum), gap = flexible > 0 ? 0.0f : spare / (float) (mod.rows.size() + 1);
        float y = in.getY() + gap;
        for (size_t k = 0; k < mod.rows.size(); ++k)
        {
            float H = h[k], total = 0;
            bool flex = false, tall = H > 60.0f;
            for (const auto& i : mod.rows[k]) { total += i.weight; flex = flex || (i.kind == Kind::custom && (mod.rows[k].size() == 1 || mod.rows.size() == 1)); }
            if (flex) H += spare / (float) flexible;
            float x = in.getX();
            for (const auto& i : mod.rows[k])
            {
                const float w = in.getWidth() * i.weight / total;
                const juce::Rectangle<float> cell (x, y, w, H);
                x += w;
                Placed p { i, {}, plate, nullptr };
                std::unique_ptr<juce::Component> c;
                auto keep = [&] (auto made) { ticking.push_back (made.get()); c = std::move (made); };
                switch (i.kind)
                {
                    case Kind::knob: case Kind::silver: case Kind::big:
                    {
                        const float d = i.kind == Kind::big ? 112.0f : 64.0f;
                        p.area = juce::Rectangle<float> (d, d).withCentre ({ cell.getCentreX(), y + (tall && H > 100.0f && i.kind != Kind::big ? H * 0.5f - 9.0f : d * 0.5f) });
                        auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
                        s->getProperties().set ("kind", i.kind == Kind::big ? "big" : i.kind == Kind::silver ? "silver" : "knob");
                        s->setRotaryParameters (rotStart, rotEnd, true);
                        s->setPopupDisplayEnabled (true, false, this);
                        s->setMouseDragSensitivity (220);
                        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (mc.apvts, i.id, *s));
                        auto* prm = mc.apvts.getParameter (i.id);
                        s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
                        c = std::move (s);
                        break;
                    }
                    case Kind::choice:
                        p.area = juce::Rectangle<float> (juce::jmin (w - 4.0f, 190.0f), 28.0f).withCentre ({ cell.getCentreX(), tall ? y + 32.0f : cell.getCentreY() - 6.5f });
                        keep (std::make_unique<Selector> (mc, i.id));
                        break;
                    case Kind::lamp:
                        p.area = juce::Rectangle<float> (juce::jmin (w - 6.0f, 96.0f), 24.0f).withCentre ({ cell.getCentreX(), tall ? y + 32.0f : cell.getCentreY() - (H > 35.0f && ! flex ? 6.5f : 0.0f) });
                        keep (std::make_unique<LampKey> (mc, i.id));
                        break;
                    case Kind::strip:
                        for (const auto& s : P().strips) if (juce::StringRef (s.id) == juce::StringRef (i.id)) keep (std::make_unique<StripView> (mc, s));
                        p.area = juce::Rectangle<float> (w - 6.0f, 24.0f).withCentre ({ cell.getCentreX(), tall ? y + 32.0f : cell.getCentreY() - (H > 35.0f ? 6.5f : 0.0f) });
                        break;
                    case Kind::custom:
                        p.area = cell.reduced (3.0f, 1.0f);
                        if (juce::StringRef (i.id) == juce::StringRef ("drag")) keep (std::make_unique<DragTile> (mc));
                        else
                        {
                            c = P().makeCustom (mc, i.id);
                            if (auto* t = dynamic_cast<Ticking*> (c.get())) ticking.push_back (t);
                        }
                        break;
                }
                c->getProperties().set ("plate", plate);
                c->setBounds (p.area.toNearestInt());
                p.area = c->getBounds().toFloat();
                p.comp = c.get();
                addAndMakeVisible (*c);
                owned.push_back (std::move (c));
                placed.push_back (p);
            }
            y += H + gap;
        }
    }
}

void Panel::resized() {}
void Panel::paint (juce::Graphics& g)
{
    background.draw (g, getWidth(), getHeight(), [this] (juce::Graphics& ig, float s) { paintBackground (ig, s); });
    const auto d = display();
    if (! g.getClipBounds().toFloat().intersects (d.expanded (4.0f))) return;
    look::drawGlass (g, d, true);
    auto in = d.reduced (14.0f, 0.0f);
    if (right.isNotEmpty())
        amber (g, right, in.removeFromRight (juce::jmin (in.getWidth() * 0.46f, juce::GlyphArrangement::getStringWidth (font::mono (12.5f), right) + 12.0f)), juce::Justification::centredRight, 12.5f);
    amber (g, left, in, juce::Justification::centredLeft, 12.5f);
}

bool Panel::tick (bool visible)
{
    if (! visible) return false;
    if (background.settled()) repaint();
    bool changed = false;
    for (auto* t : ticking) changed = t->tick() || changed;

    const auto& ps = mc.getParameters();
    const auto now = juce::Time::getMillisecondCounter();
    const bool first = last.size() != (size_t) ps.size();
    if (first) last.assign ((size_t) ps.size(), 0.0f);
    int count = 0, which = -1;
    for (int i = 0; i < ps.size(); ++i)
    {
        const float v = ps[i]->getValue();
        if (! first && std::abs (v - last[(size_t) i]) > 1.0e-5f) { which = i; ++count; }
        last[(size_t) i] = v;
    }
    if (count > 0 && count < 6) { turned = which; turnedAt = now; }        // många på en gång = presetbyte
    if (turned >= 0 && now - turnedAt > 1500) turned = -1;
    juce::String l, r;
    if (turned >= 0) { l = ps[turned]->getName (28).toUpperCase(); r = ps[turned]->getCurrentValueAsText().toUpperCase(); }
    else { l = mc.getEngine().readout(); r = mc.getEngine().readoutRight(); }
    if (l != left || r != right) { left = l; right = r; changed = true; repaint (display().expanded (3.0f).getSmallestIntegerContainer()); }
    return changed || turned >= 0;
}

void Panel::paintBackground (juce::Graphics& g, float scale)
{
    const auto& p = P();
    const float W = p.width, H = p.height;
    look::drawPlate (g, { 0.0f, 0.0f, W, H }, p.lacquer, look::makeTile (p.texture, scale), scale);
    for (auto [x, y, a] : { std::array { 11.0f, 11.0f, 0.4f }, { W - 11.0f, 11.0f, 2.4f }, { 11.0f, H - 11.0f, 1.2f }, { W - 11.0f, H - 11.0f, 2.9f } })
        look::drawScrew (g, { x, y }, 5.2f, a, p.darkScrews);
    const bool open = guide != nullptr && guide->isVisible();
    if (! open)
    {
        for (const auto& m : p.modules)
        {
            const auto r = m.area;
            if (m.frame < 3)
            {
                look::drawRecess (g, r, 5.0f, m.frame > 1 ? 0.2f : 0.1f, 0.13f);
                look::drawEngraved (g, m.title, { r.getX() + 11.0f, r.getY() + 11.0f }, font::head (11.5f), p.lacquer.plate, p.lacquer.ink);
                continue;
            }
            look::drawPlateShadow (g, r, 4.0f, look::black (0.65f));
            {
                juce::Graphics::ScopedSaveState save (g);
                juce::Path shape;
                shape.addRoundedRectangle (r, 4.0f);
                g.reduceClipRegion (shape);
                look::drawPlate (g, r, p.bolted, look::makeTile (p.boltedTexture, scale), scale);
                if (p.brushed)
                {
                    juce::Random rnd (9);
                    for (int i = 0; i < juce::roundToInt (r.getHeight() * 1.1f); ++i)
                    {
                        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.055f));
                        g.fillRect (r.getX(), r.getY() + rnd.nextFloat() * r.getHeight(), r.getWidth(), 0.6f);
                    }
                }
            }
            look::drawScrew (g, r.getTopLeft().translated (9.0f, 10.0f), 3.6f, 1.0f, p.darkScrews);
            look::drawScrew (g, r.getTopRight().translated (-9.0f, 10.0f), 3.6f, 2.7f, p.darkScrews);
            look::drawScrew (g, r.getBottomLeft().translated (9.0f, -10.0f), 3.6f, 0.3f, p.darkScrews);
            look::drawScrew (g, r.getBottomRight().translated (-9.0f, -10.0f), 3.6f, 1.9f, p.darkScrews);
            look::drawEngraved (g, m.title, { r.getX() + 20.0f, r.getY() + 11.0f }, font::head (11.5f), p.bolted.plate, p.bolted.ink);
        }
        for (const auto& i : placed)
        {
            const auto k = i.item.kind;
            if (k == Kind::knob || k == Kind::silver || k == Kind::big)
                look::drawKnobBed (g, i.area, i.onPlate ? p.bolted : p.lacquer, rotStart, rotEnd,
                                   k == Kind::big ? look::macroRadius : k == Kind::silver ? look::collarRadius : bodyRadius(), k == Kind::big ? 21 : 11);
            else if (k == Kind::choice) look::drawGlassSpill (g, i.area.reduced (3.0f));
            if (auto* t = dynamic_cast<Ticking*> (i.comp))
            {
                juce::Graphics::ScopedSaveState save (g);
                g.addTransform (juce::AffineTransform::translation (i.area.getPosition()));
                t->paintStatic (g);
            }
        }
    }
    look::drawGlassSpill (g, display());
    look::drawGlassSpill (g, presetArea().reduced (3.0f));

    // tryck, sist: skuggor får inte ligga över texten
    if (! open)
        for (const auto& i : placed)
        {
            if (i.item.kind == Kind::lamp || i.item.kind == Kind::strip || i.item.kind == Kind::custom) continue;
            const bool big = i.item.kind == Kind::big;
            g.setColour ((i.onPlate ? p.bolted : p.lacquer).ink);
            g.setFont (big ? font::head (11.0f) : font::label (10.5f));
            const float y = i.item.kind == Kind::choice ? i.area.getBottom() + 6.5f : i.area.getBottom() + (big ? 9.0f : 8.0f);
            g.drawText (p.params[(size_t) p.indexOf (i.item.id)].label, juce::Rectangle<float> (130.0f, 14.0f).withCentre ({ i.area.getCentreX(), y }), juce::Justification::centred, false);
        }
    if (logo.isValid())
    {
        g.setColour (p.lacquer.ink);
        const float h = 36.0f, s = h / (float) logo.getHeight();
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (logo, juce::AffineTransform::scale (s).translated (W - 54.0f - (float) logo.getWidth() * s * 0.5f, 16.0f), true);
    }
    const juce::String name (p.name), sub (mc.licence.tagline (p.subtitle));
    auto nf = font::brand (26.0f), sf = font::label (8.0f, false).withExtraKerningFactor (0.0f);
    const float nw = juce::GlyphArrangement::getStringWidth (nf, name), sw = juce::GlyphArrangement::getStringWidth (sf, sub), target = juce::jmax (nw, sw);
    nf = nf.withExtraKerningFactor ((target - nw) / (float) juce::jmax (1, name.length() - 1) / nf.getHeight());
    sf = sf.withExtraKerningFactor ((target - sw) / (float) juce::jmax (1, sub.length() - 1) / sf.getHeight());
    g.setColour (p.lacquer.ink);
    g.setFont (nf); g.drawText (name, juce::Rectangle<float> (28.0f, 16.0f, target + 40.0f, 28.0f), juce::Justification::centredLeft, false);
    g.setFont (sf); g.drawText (sub, juce::Rectangle<float> (28.0f, 44.0f, target + 20.0f, 12.0f), juce::Justification::centredLeft, false);
}

//==============================================================================
Editor::Editor (Machine& m) : AudioProcessorEditor (&m), panel (m), clock (*this, [this] (bool v) { return panel.tick (v); })
{
    setOpaque (true);
    setLookAndFeel (&lnf);
    panel.setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) P().width / P().height);
    setResizeLimits ((int) (P().width * 0.7f), (int) (P().height * 0.7f), (int) (P().width * 1.8f), (int) (P().height * 1.8f));
    setSize ((int) P().width, (int) P().height);
}
Editor::~Editor() { panel.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void Editor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / P().width));
    panel.setBounds (0, 0, (int) P().width, (int) P().height);
    panel.windowResized();
}
} // namespace falk::lab
