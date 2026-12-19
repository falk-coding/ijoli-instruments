#include "ChordPage.h"
#include "../plugin/MidiExport.h"
#include "Layout.h"

namespace modell4::ui
{
using namespace layout;
constexpr const ChordLayout& C = kChord;

namespace
{
    const juce::Identifier kKeyProp ("chordKey"), kModeProp ("chordMode");
    juce::String U (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
    bool isBlackKey (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
}

ChordPage::ChordPage (Modell4Processor& p, juce::Image panelImage) : proc (p), panelImg (std::move (panelImage))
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
juce::Rectangle<float> ChordPage::progTile (int i) const  { return local (C.progX + (float) i * (C.progW + C.progGap), C.progY, C.progW, C.progH); }

int ChordPage::hitTile (juce::Point<float> p) const
{
    for (int i = 0; i < 7; ++i) if (chordTile (i).contains (p)) return i;
    for (int i = 0; i < 4; ++i) if (progTile (i).contains (p)) return 7 + i;
    return -1;
}

std::vector<std::vector<int>> ChordPage::tileChords (int tile, int& barsEach, juce::String& name) const
{
    std::vector<std::vector<int>> out;
    if (tile < 7)
    {
        const auto c = theory::diatonic (key(), mode(), tile);
        out.push_back (c.notes);
        barsEach = 4;
        name = U (c.name);
    }
    else
    {
        const auto pr = theory::progression (key(), mode(), tile - 7);
        for (int d : pr.degrees) out.push_back (theory::diatonic (key(), mode(), d).notes);
        barsEach = 2;
        name = juce::String (theory::noteName (key())) + " " + juce::String (theory::modeName (mode())).toLowerCase() + " " + U (pr.label).removeCharacters (" ");
    }
    return out;
}

void ChordPage::mouseDown (const juce::MouseEvent& e)
{
    dragStarted = false;
    const auto p = e.position;
    auto inSel = [&] (const Rect& r) { return local (r.x, r.y, r.w, r.h).contains (p); };
    if (inSel (C.keySel))  { setKey (key() + (p.x < local (C.keySel.x, 0, C.keySel.w, 0).getCentreX() ? -1 : 1)); return; }
    if (inSel (C.modeSel)) { setMode (mode() + (p.x < local (C.modeSel.x, 0, C.modeSel.w, 0).getCentreX() ? -1 : 1)); return; }
    if (inSel (C.saveButton)) { save(); return; }
    const int t = hitTile (p);
    if (t >= 0) { selected = t; repaint(); }
}

void ChordPage::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 6) return;
    const int t = hitTile (e.mouseDownPosition);
    if (t < 0) return;
    dragStarted = true;
    int bars = 4; juce::String name;
    const auto chords = tileChords (t, bars, name);
    const auto file = midi::writeChordsToTemp (name, chords, bars);
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

void ChordPage::save()
{
    int bars = 4; juce::String name;
    const auto chords = tileChords (selected, bars, name);
    chooser = std::make_unique<juce::FileChooser> ("Spara MIDI", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                       .getChildFile (juce::File::createLegalFileName ("modell4 " + name) + ".mid"), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [chords, bars] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f != juce::File()) midi::writeChords (f.withFileExtension ("mid"), chords, bars);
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
        g.setColour (has (n) ? theme::dispOn : theme::silkLabel.withAlpha (0.85f));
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
    paintSelector (g, local (C.keySel.x, C.keySel.y, C.keySel.w, C.keySel.h), "TONART", (flats ? flat : sharp)[key()]);
    paintSelector (g, local (C.modeSel.x, C.modeSel.y, C.modeSel.w, C.modeSel.h), juce::String::fromUTF8 ("LÄGE"), theory::modeName (mode()));

    g.setColour (theme::silkDim);
    g.setFont (theme::labelFont (10.0f, false));
    g.drawText (juce::String::fromUTF8 ("DRA EN RUTA TILL SEQUENCERN  \xc2\xb7  VARJE TON SKRIVS UT  \xc2\xb7  ELLER MARKERA OCH SPARA .MID"),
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
    header (C.chordHeaderY, "ACKORD  (4 TAKTER)");
    header (C.progHeaderY, "PROGRESSIONER  (2 TAKTER PER ACKORD)");

    for (int i = 0; i < 7; ++i)
    {
        const auto r = chordTile (i);
        const auto c = theory::diatonic (key(), mode(), i);
        paintInset (g, r);
        LookAndFeel::drawLed (g, { r.getRight() - 13, r.getY() + 6, 7, 7 }, selected == i);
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

    for (int i = 0; i < 4; ++i)
    {
        const auto r = progTile (i);
        const auto pr = theory::progression (key(), mode(), i);
        paintInset (g, r);
        LookAndFeel::drawLed (g, { r.getRight() - 13, r.getY() + 6, 7, 7 }, selected == 7 + i);
        g.setColour (theme::silk);
        g.setFont (theme::headFont (14.0f));
        g.drawText (U (pr.label), r.withHeight (26).translated (0, 8), juce::Justification::centred, false);
        juce::StringArray names;
        for (int d : pr.degrees) names.add (U (theory::diatonic (key(), mode(), d).name));
        g.setColour (theme::silkLabel);
        g.setFont (theme::labelFont (11.5f));
        g.drawText (names.joinIntoString (juce::String::fromUTF8 ("  \xc2\xb7  ")), r.withHeight (18).translated (0, 38), juce::Justification::centred, false);
        g.setColour (theme::silkDim);
        g.setFont (theme::labelFont (9.0f, false));
        g.drawText ("8 TAKTER", r.withHeight (14).translated (0, 60), juce::Justification::centred, false);
    }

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
    g.drawText ("SPARA .MID", lab, juce::Justification::centred, false);
}
} // namespace modell4::ui
