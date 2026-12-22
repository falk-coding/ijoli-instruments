#include "ChordPage.h"
#include "../plugin/MidiExport.h"
#include "Layout.h"

namespace mdl4::ui
{
using namespace layout;
constexpr const ChordLayout& C = kChord;

namespace
{
    const juce::Identifier kKeyProp ("chordKey"), kModeProp ("chordMode"), kProgProp ("chordProg"), kBarsProp ("chordBars"), kOwnProp ("userProg");
    constexpr int kLengths[] { 0, 64, 96, 128, 160, 192, 224, 256 };   // takter, 0 = DAW:ens markörer
    juce::String U (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
    bool isBlackKey (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
}

ChordPage::ChordPage (Mdl4Processor& p, juce::Image panelImage) : proc (p), panelImg (std::move (panelImage))
{
    setOpaque (true);
}

int ChordPage::key() const  { return juce::jlimit (0, 11, (int) proc.apvts.state.getProperty (kKeyProp, 9)); }
int ChordPage::mode() const { return juce::jlimit (0, theory::kModes - 1, (int) proc.apvts.state.getProperty (kModeProp, 0)); }
void ChordPage::setKey (int k)  { proc.apvts.state.setProperty (kKeyProp, (k % 12 + 12) % 12, nullptr); repaint(); }
void ChordPage::setMode (int m) { proc.apvts.state.setProperty (kModeProp, (m % theory::kModes + theory::kModes) % theory::kModes, nullptr); repaint(); }

juce::Rectangle<float> ChordPage::local (float x, float y, float w, float h) const
{
    return { x - C.page.x, y - C.page.y, w, h };
}
juce::Rectangle<float> ChordPage::chordTile (int i) const { return local (C.chordX + (float) i * (C.chordW + C.chordGap), C.chordY, C.chordW, C.chordH); }
juce::Rectangle<float> ChordPage::progTile (int i) const  { return local (C.progX + (float) (i % 5) * (C.progW + C.progGap), C.progY + (float) (i / 5) * (C.progH + C.progGap), C.progW, C.progH); }

int ChordPage::hitTile (juce::Point<float> p) const
{
    for (int i = 0; i < 7; ++i) if (chordTile (i).contains (p)) return i;
    for (int i = 0; i < kProgTiles; ++i) if (progTile (i).contains (p)) return kProg + i;
    if (local (C.songTile.x, C.songTile.y, C.songTile.w, C.songTile.h).contains (p)) return kSong;
    return -1;
}

// ------------------------------------------------------------------ låtens inställningar (sparas i projektet)
int ChordPage::prog() const { return juce::jlimit (0, kProgTiles - 1, (int) proc.apvts.state.getProperty (kProgProp, 0)); }
void ChordPage::setProg (int i) { proc.apvts.state.setProperty (kProgProp, i, nullptr); }

std::vector<int> ChordPage::own() const
{
    std::vector<int> v;
    for (const auto& t : juce::StringArray::fromTokens (proc.apvts.state.getProperty (kOwnProp).toString(), ",", ""))
        if (v.size() < 8 && t.isNotEmpty()) v.push_back (juce::jlimit (0, 6, t.getIntValue()));
    return v;
}
void ChordPage::setOwn (const std::vector<int>& v)
{
    juce::StringArray t;
    for (int d : v) t.add (juce::String (d));
    proc.apvts.state.setProperty (kOwnProp, t.joinIntoString (","), nullptr);
    repaint();
}
std::vector<int> ChordPage::degrees (int i) const
{
    if (i == kOwn - kProg) return own();
    return theory::progression (key(), mode(), i).degrees;
}

int ChordPage::barsPerChord() const { return juce::jlimit (1, 8, (int) proc.apvts.state.getProperty (kBarsProp, 2)); }
void ChordPage::stepBars (int dir)
{
    const int b = barsPerChord();
    proc.apvts.state.setProperty (kBarsProp, dir > 0 ? (b >= 8 ? 1 : b * 2) : (b <= 1 ? 8 : b / 2), nullptr);
    repaint();
}
int ChordPage::form() const { return juce::roundToInt (proc.apvts.getRawParameterValue (params::id::arrForm)->load()); }
void ChordPage::stepForm (int dir)
{
    auto* p = proc.apvts.getParameter (params::id::arrForm);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) ((form() + dir + falk::arr::numForms) % falk::arr::numForms)));
    p->endChangeGesture();
    repaint();
}
void ChordPage::stepLength (int dir)
{
    const int n = (int) std::size (kLengths);
    int i = 0;
    for (int k = 0; k < n; ++k) if (kLengths[k] <= proc.getSongBars()) i = k;
    proc.setSongBars (kLengths[(i + dir + n) % n]);
    repaint();
}

void ChordPage::refresh()
{
    if (! isVisible()) return;
    const auto r = proc.songRange();
    const double at = proc.playPosition();
    const int head = at >= r.start && at < r.end ? (int) ((at - r.start) / (r.end - r.start) * C.map.w) : -1;
    const auto now = juce::String (r.start) + "/" + juce::String (r.end) + "/" + juce::String (r.bpm) + "/" + juce::String (form()) + "/" + juce::String (head);
    if (now != seen) { seen = now; repaint (local (C.formSel.x, C.formSel.y - 20, 780, 120).toNearestInt()); }
}

juce::MidiFile ChordPage::makeFile (int tile, juce::String& name) const
{
    const auto keyName = juce::String (theory::noteName (key())) + " " + juce::String (theory::modeName (mode())).toLowerCase();
    if (tile < kProg)
    {
        const auto c = theory::diatonic (key(), mode(), tile);
        name = U (c.name);
        return midi::chordFile (name, { c.notes }, 4);
    }
    if (tile < kSong)
    {
        const auto deg = degrees (tile - kProg);
        std::vector<std::vector<int>> chords;
        for (int d : deg) chords.push_back (theory::diatonic (key(), mode(), d).notes);
        name = keyName + " " + U (theory::progression (key(), mode(), deg).label).removeCharacters (" ");
        return midi::chordFile (name, chords, barsPerChord());
    }
    const auto r = proc.songRange();
    midi::Song s;
    s.key = key(); s.mode = mode();
    s.degrees = degrees (prog());
    if (s.degrees.empty()) s.degrees = { 0 };
    s.barsPerChord = barsPerChord(); s.form = form();
    s.start = r.start; s.end = r.end; s.barPpq = r.barPpq; s.bpm = r.bpm; s.sigNum = r.sigNum; s.sigDen = r.sigDen;
// <pulse>
    auto v = [this] (const char* pid) { return proc.apvts.getRawParameterValue (pid)->load(); };
    s.pulse.seed = juce::roundToInt (v (params::id::seed)); s.pulse.steps = juce::roundToInt (v (params::id::steps));
    s.pulse.hits = juce::roundToInt (v (params::id::hits)); s.pulse.rot = juce::roundToInt (v (params::id::rot));
    s.pulse.dens = v (params::id::dens); s.pulse.motion = v (params::id::rorelse); s.pulse.strict = v (params::id::oktav) > 0.5f;
// </pulse>
    name = "song " + keyName + (s.form > 0 ? " " + juce::String (proc.apvts.getParameter (params::id::arrForm)->getCurrentValueAsText()).toLowerCase() : juce::String());
    return midi::songFile (s);
}

juce::Rectangle<float> ChordPage::clearArea() const
{
    const auto r = progTile (kOwn - kProg);
    return { r.getRight() - 20.0f, r.getBottom() - 20.0f, 18.0f, 18.0f };
}

void ChordPage::mouseDown (const juce::MouseEvent& e)
{
    dragStarted = false;
    const auto p = e.position;
    auto inSel = [&] (const Rect& r) { return local (r.x, r.y, r.w, r.h).contains (p); };
    auto dir = [&] (const Rect& r) { return p.x < local (r.x, 0, r.w, 0).getCentreX() ? -1 : 1; };
    if (inSel (C.keySel))  { setKey (key() + dir (C.keySel)); return; }
    if (inSel (C.modeSel)) { setMode (mode() + dir (C.modeSel)); return; }
    if (inSel (C.formSel)) { stepForm (dir (C.formSel)); return; }
    if (inSel (C.lenSel))  { stepLength (dir (C.lenSel)); return; }
    if (inSel (C.barsSel)) { stepBars (dir (C.barsSel)); return; }
    if (inSel (C.saveButton)) { save(); return; }
    if (! own().empty() && clearArea().contains (p)) { setOwn ({}); return; }
    const int t = hitTile (p);
    if (t < 0) return;
    selected = t;
    if (t >= kProg && t < kSong) setProg (t - kProg);
    repaint();
}

// dubbelklick på ett ackord lägger det sist i den egna följden
void ChordPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int t = hitTile (e.position);
    if (t < 0 || t >= kProg) return;
    auto v = own();
    if (v.size() >= 8) return;
    v.push_back (t);
    setProg (kOwn - kProg);
    setOwn (v);
}

void ChordPage::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 6) return;
    const int t = hitTile (e.mouseDownPosition);
    if (t < 0 || (t == kOwn && own().empty())) return;
    dragStarted = true;
    juce::String name;
    const auto mf = makeFile (t, name);
    const auto file = midi::writeTemp (mf, name);
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

void ChordPage::save()
{
    if (selected == kOwn && own().empty()) return;
    juce::String name;
    const auto mf = makeFile (selected, name);
    chooser = std::make_unique<juce::FileChooser> ("Save MIDI", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                       .getChildFile (juce::File::createLegalFileName ("mdl4 " + name) + ".mid"), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [mf] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f != juce::File()) midi::write (mf, f.withFileExtension ("mid"));
                          });
}

void ChordPage::paintInset (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawLine (r.getX() + 3, r.getY() + 0.5f, r.getRight() - 3, r.getY() + 0.5f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawLine (r.getX() + 3, r.getBottom() - 0.5f, r.getRight() - 3, r.getBottom() - 0.5f, 1.0f);
}

void ChordPage::paintSelector (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, const juce::String& value) const
{
    // liten bärnstensdisplay med pilar, etikett ovanför
    g.setColour (theme::silkLabel);
    g.setFont (theme::labelFont (10.0f));
    g.drawText (label, r.withHeight (12).translated (0, -14), juce::Justification::centredLeft, false);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.expanded (2.5f), 3.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (r);
    g.setColour (theme::dispOn);
    g.setFont (theme::monoFont (14.0f));
    g.drawText (juce::String::fromUTF8 ("\xe2\x97\x82"), r.withWidth (22), juce::Justification::centred, false);
    g.drawText (juce::String::fromUTF8 ("\xe2\x96\xb8"), r.withTrimmedLeft (r.getWidth() - 22), juce::Justification::centred, false);
    g.drawText (value, r.reduced (22, 0), juce::Justification::centred, false);
}

void ChordPage::paintMiniKeys (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<int>& notes) const
{
    const int lo = 36, hi = 83;   // C2–B5
    int whites = 0;
    for (int n = lo; n <= hi; ++n) if (! isBlackKey (n)) ++whites;
    const float ww = r.getWidth() / (float) whites;
    auto has = [&] (int n) { return std::find (notes.begin(), notes.end(), n) != notes.end(); };
    int wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlackKey (n)) continue;
        auto k = juce::Rectangle<float> (r.getX() + (float) wi * ww, r.getY(), ww, r.getHeight()).reduced (0.25f, 0);
        g.setColour (has (n) ? theme::dispOn : theme::knobMark.withAlpha (0.85f));
        g.fillRect (k);
        ++wi;
    }
    wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlackKey (n)) { ++wi; continue; }
        const float bw = ww * 0.62f;
        g.setColour (has (n) ? theme::dispOn.darker (0.3f) : theme::knobBody);
        g.fillRect (r.getX() + (float) wi * ww - bw * 0.5f, r.getY(), bw, r.getHeight() * 0.6f);
    }
}

void ChordPage::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    if (panelImg.isValid())
    {
        const float sx = (float) panelImg.getWidth() / kLayout.refW, sy = (float) panelImg.getHeight() / kLayout.refH;
        g.drawImage (panelImg, 0, 0, getWidth(), getHeight(),
                     juce::roundToInt (C.page.x * sx), juce::roundToInt (C.page.y * sy),
                     juce::roundToInt (C.page.w * sx), juce::roundToInt (C.page.h * sy));
    }
    else g.fillAll (theme::plate);

    // ram som de andra sektionerna (dubbel = huvudsida)
    g.setColour (theme::silkDim.withAlpha (0.9f));
    g.drawRoundedRectangle (area.reduced (4.0f, 8.0f).withTrimmedBottom (2.0f), 5.0f, 1.4f);
    g.setColour (theme::silkDim.withAlpha (0.35f));
    g.drawRoundedRectangle (area.reduced (8.0f, 12.0f).withTrimmedBottom (2.0f), 3.0f, 0.8f);

    const bool flats = theory::usesFlats (key(), mode());
    static const char* sharp[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flat[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    paintSelector (g, local (C.keySel.x, C.keySel.y, C.keySel.w, C.keySel.h), "KEY", (flats ? flat : sharp)[key()]);
    paintSelector (g, local (C.modeSel.x, C.modeSel.y, C.modeSel.w, C.modeSel.h), juce::String ("MODE"), theory::modeName (mode()));

    g.setColour (theme::silkDim);
    g.setFont (theme::labelFont (10.0f, false));
    g.drawText (juce::String::fromUTF8 ("DRAG A TILE TO THE SEQUENCER  \xc2\xb7  DOUBLE-CLICK A CHORD TO BUILD YOUR OWN PROGRESSION"),
                local (C.hint.x, C.hint.y, C.hint.w, C.hint.h), juce::Justification::centredRight, false);

    auto header = [&] (float y, const char* text)
    {
        const auto f = theme::headFont (12.0f);
        const auto t = juce::String::fromUTF8 (text);
        const float tw = juce::GlyphArrangement::getStringWidth (f, t) + 16.0f;
        const auto ly = y - C.page.y;
        g.setColour (theme::silkDim.withAlpha (0.6f));
        g.drawLine (local (C.chordX, 0, 0, 0).getX() + tw, ly, area.getRight() - 24.0f, ly, 1.0f);
        g.setFont (f);
        g.setColour (theme::silk);
        g.drawText (t, juce::Rectangle<float> (local (C.chordX, 0, 0, 0).getX(), ly - 9, tw, 18), juce::Justification::centredLeft, false);
    };
    header (C.chordHeaderY, "CHORDS  (4 BARS)");
    header (C.progHeaderY, "PROGRESSIONS");
    header (C.songHeaderY, "SONG");

    for (int i = 0; i < 7; ++i)
    {
        const auto r = chordTile (i);
        const auto c = theory::diatonic (key(), mode(), i);
        paintInset (g, r);
                g.setColour (theme::silk);
        g.setFont (theme::headFont (15.0f));
        g.drawText (U (c.roman), r.withHeight (26).translated (0, 6), juce::Justification::centred, false);
        g.setFont (theme::labelFont (13.0f));
        g.setColour (theme::silkLabel);
        g.drawText (U (c.name), r.withHeight (18).translated (0, 34), juce::Justification::centred, false);
        paintMiniKeys (g, r.reduced (8, 0).withTop (r.getY() + 62).withHeight (22), c.notes);
        juce::StringArray names;
        for (int n : c.notes) names.add (juce::String ((flats ? flat : sharp)[n % 12]) + juce::String (n / 12 - 1));
        g.setColour (theme::silkDim);
        g.setFont (theme::labelFont (9.0f, false));
        g.drawFittedText (names.joinIntoString (" "), r.withTop (r.getY() + 88).reduced (6, 0).withHeight (22).toNearestInt(), juce::Justification::centred, 2);
    }

    auto outline = [&] (juce::Rectangle<float> r, bool on)     // det som sparas med SAVE .MID
    {
        if (! on) return;
        g.setColour (theme::ledOn);
        g.drawRoundedRectangle (r.reduced (0.7f), 3.0f, 1.4f);
    };
    for (int i = 0; i < 7; ++i) outline (chordTile (i), selected == i);
    for (int i = 0; i < kProgTiles; ++i)
    {
        const auto r = progTile (i);
        const bool isOwn = i == kOwn - kProg;
        const auto deg = degrees (i);
        const auto pr = theory::progression (key(), mode(), deg);
        paintInset (g, r);
        LookAndFeel::drawLed (g, { r.getRight() - 12, r.getY() + 5, 6, 6 }, prog() == i);     // följden som låten använder
        outline (r, selected == kProg + i);
        const auto text = r.reduced (8, 0);
        if (isOwn && deg.empty())
        {
            g.setColour (theme::silk);
            g.setFont (theme::headFont (11.5f));
            g.drawText ("YOUR OWN", text.withHeight (20).translated (0, 6), juce::Justification::centred, false);
            g.setColour (theme::silkDim);
            g.setFont (theme::labelFont (9.5f, false));
            g.drawText ("DOUBLE-CLICK CHORDS TO ADD", text.withHeight (14).translated (0, 27), juce::Justification::centred, false);
            continue;
        }
        g.setColour (theme::silk);
        g.setFont (theme::headFont (deg.size() > 6 ? 9.0f : 12.0f));
        g.drawText (deg.size() > 6 ? U (pr.label).replace (" - ", " ") : U (pr.label), text.withTrimmedRight (6).withHeight (20).translated (0, 6), juce::Justification::centred, false);
        juce::StringArray names;
        for (int d : deg) names.add (U (theory::diatonic (key(), mode(), d).name));
        g.setColour (theme::silkLabel);
        g.setFont (theme::labelFont (10.0f));
        g.drawFittedText (names.joinIntoString (deg.size() > 4 ? " " : juce::String::fromUTF8 (" \xc2\xb7 ")), text.withTrimmedRight (isOwn ? 12.0f : 0.0f).withHeight (16).translated (0, 27).toNearestInt(),
                          juce::Justification::centred, 1, 0.55f);
        if (isOwn)
        {
            g.setFont (theme::labelFont (13.0f));
            g.drawText (juce::String::fromUTF8 ("\xc3\x97"), clearArea(), juce::Justification::centred, false);
        }
    }
    paintSong (g);

    // SPARA .MID – tryckknapp med inverterad etikett
    const auto sb = local (C.saveButton.x, C.saveButton.y, C.saveButton.w, C.saveButton.h);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (sb, 2.0f);
    g.setColour (theme::knobBody.brighter (0.08f));
    g.fillRoundedRectangle (sb.reduced (1.5f), 1.5f);
    const auto lab = sb.reduced (10, 9);
    g.setColour (theme::silkLabel);
    g.fillRect (lab);
    g.setColour (theme::plate);
    g.setFont (theme::labelFont (10.0f));
    g.drawText ("SAVE .MID", lab, juce::Justification::centred, false);
}

// SONG: låtform, längd och takter per ackord, en karta över delarna och en ruta att dra hela låten från
void ChordPage::paintSong (juce::Graphics& g)
{
    using namespace falk;
    const auto r = proc.songRange();
    const int f = form(), bars = juce::roundToInt ((r.end - r.start) / r.barPpq);
    paintSelector (g, local (C.formSel.x, C.formSel.y, C.formSel.w, C.formSel.h), "SONG FORM", proc.apvts.getParameter (params::id::arrForm)->getCurrentValueAsText().toUpperCase());
    paintSelector (g, local (C.lenSel.x, C.lenSel.y, C.lenSel.w, C.lenSel.h), "LENGTH", proc.getSongBars() > 0 ? juce::String (proc.getSongBars()) + " BARS" : juce::String ("LOCATORS"));
    paintSelector (g, local (C.barsSel.x, C.barsSel.y, C.barsSel.w, C.barsSel.h), "BARS / CHORD", juce::String (barsPerChord()));

    // kartan: en stapel per takt, höjden visar energin
    const auto m = local (C.map.x, C.map.y, C.map.w, C.map.h);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (m.expanded (2.5f), 3.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (m);
    const double len = r.end - r.start;
    auto x = [&] (double ppq) { return m.getX() + (float) ((ppq - r.start) / len) * m.getWidth(); };
    if (f <= arr::off)
    {
        g.setColour (theme::dispOn.withAlpha (0.35f));
        g.fillRect (m.reduced (0, 0).withTop (m.getY() + 24).withTrimmedBottom (3).reduced (2, 0));
        g.setColour (theme::dispOn);
        g.setFont (theme::monoFont (11.0f));
        g.drawText ("NO FORM - ALL LAYERS ALL THE WAY", m.withHeight (22), juce::Justification::centred, false);
    }
    else
    {
        for (double t = r.start; t < r.end - 1.0e-6; t += r.barPpq)
        {
            const auto s = arr::sectionAt (f, t, r.start, r.end, r.barPpq);
            const auto p = (float) s.progress;
            float h = 1.0f;
            switch (s.part)
            {
                case arr::Part::intro:     h = 0.15f + 0.2f * p; break;
                case arr::Part::build:     h = 0.35f + 0.5f * p; break;
                case arr::Part::breakdown: h = 0.4f - 0.15f * p; break;
                case arr::Part::buildup:   h = 0.3f + 0.6f * p; break;
                case arr::Part::outro:     h = 0.8f - 0.7f * p; break;
                default: break;
            }
            const float full = m.getHeight() - 24.0f;
            g.setColour (theme::dispOn.withAlpha (s.part == arr::Part::main ? 0.75f : 0.4f));
            g.fillRect (x (t), m.getBottom() - 3.0f - full * h, juce::jmax (1.0f, x (t + r.barPpq) - x (t) - 0.5f), full * h);
        }
        const auto marks = arr::markers (f, r.start, r.end, r.barPpq);
        g.setFont (theme::monoFont (9.0f));
        for (size_t i = 0; i < marks.size(); ++i)
        {
            const float x0 = x (marks[i].first), x1 = i + 1 < marks.size() ? x (marks[i + 1].first) : m.getRight();
            g.setColour (theme::dispOn.withAlpha (0.5f));
            if (i > 0) g.fillRect (x0, m.getY() + 3.0f, 1.0f, 14.0f);
            g.setColour (theme::dispOn);
            const auto name = juce::String (marks[i].second).toUpperCase();
            const auto fnt = theme::monoFont (9.0f);
            // får namnet inte plats visas första bokstaven
            const bool fits = juce::GlyphArrangement::getStringWidth (fnt, name) + 6.0f <= x1 - x0;
            if (x1 - x0 > 10.0f) g.drawText (fits ? name : name.substring (0, 1), juce::Rectangle<float> (x0 + 4.0f, m.getY() + 3.0f, x1 - x0 - 4.0f, 14.0f), juce::Justification::centredLeft, false);
        }
    }
    if (const double at = proc.playPosition(); at >= r.start && at < r.end)
    {
        g.setColour (theme::knobMark);
        g.fillRect (x (at), m.getY() + 1.0f, 1.5f, m.getHeight() - 2.0f);
    }

    // dragrutan
    const auto t = local (C.songTile.x, C.songTile.y, C.songTile.w, C.songTile.h);
    paintInset (g, t);
    if (selected == kSong) { g.setColour (theme::ledOn); g.drawRoundedRectangle (t.reduced (0.7f), 3.0f, 1.4f); }
    g.setColour (theme::silk);
    g.setFont (theme::headFont (14.0f));
    g.drawText ("DRAG THE WHOLE SONG", t.withHeight (22).translated (0, 10), juce::Justification::centred, false);
    g.setColour (theme::silkLabel);
    g.setFont (theme::labelFont (11.0f));
    const double secs = len * 60.0 / juce::jmax (1.0, r.bpm);
    g.drawText (juce::String (bars) + " BARS  =  " + juce::String ((int) secs / 60) + ":" + juce::String ((int) secs % 60).paddedLeft ('0', 2) + "  AT " + juce::String (r.bpm, r.bpm == std::floor (r.bpm) ? 0 : 1) + " BPM",
                t.withHeight (16).translated (0, 36), juce::Justification::centred, false);
    g.setColour (theme::silkDim);
    g.setFont (theme::labelFont (10.0f, false));
    juce::String tracks ("CHORDS, BASS");
// <pulse>
    tracks << ", PULSE";
// </pulse>
    if (f > arr::off) tracks << ", SECTIONS";
    g.drawText ("TRACKS: " + tracks, t.withHeight (14).translated (0, 58), juce::Justification::centred, false);
    g.drawText (proc.getSongBars() > 0 ? juce::String ("STARTS AT BAR 1") : (r.fromLocators ? juce::String ("BETWEEN YOUR DAW LOCATORS") : juce::String ("NO LOCATORS FOUND - USING 128 BARS")),
                t.withHeight (14).translated (0, 76), juce::Justification::centred, false);
}
} // namespace mdl4::ui
