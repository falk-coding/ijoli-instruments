#pragma once
// Hjälpsidan (öppnas med ijoli-loggan uppe till höger) – GEMENSAM för AD-6, SH-812, mdl4 och LS-40. Filen är identisk i alla fyra repona: ändra alla samtidigt.
//
// Helt offline: texterna byggs in från guide/guide.txt (maskinen), guide/together.txt (alla fyra ihop, identisk i alla repon)
// och guide/controls.txt (en rad per ratt). COPY FOR AI lägger frågan, inställningarna och guiden i urklipp –
// inget skickas någonstans. Färger och typsnitt kommer från maskinens eget skin (Style).
//
// Format guide.txt/together.txt:  "= GRUPP", "# Rubrik", "tags: sökord", sedan text. "- " punkt, "1. " steg,
//                                 **reglage**, {fabrikspreset} (testas mot presetlistan).
// Format controls.txt:            parameter-id|ETIKETT|SEKTION|förklaring.  * i id:t = valfria tecken.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>
#include "license/License.h"

namespace ijoli::guide
{
struct Topic   { juce::String group, title, tags, body; };
struct Control { juce::String pattern, label, section, text; };

struct Style
{
    juce::Colour page, text, dim, line;          // sidan (plåt och tryck)
    juce::Colour glass, glassText;               // sökruta och lista (svart display, bärnsten)
    juce::Colour key, keyText;                   // knappar
    std::function<juce::Font (float)> body, label, head, mono;
};

struct Setup
{
    juce::String product, version, guideText, togetherText, controlsText;
    std::function<juce::String()> presetName;    // valt ljud
    std::function<juce::String()> extra;         // t.ex. mönstret som text (får saknas)
    ijoli::license::Gate* licence = nullptr;      // betans slutdatum och licensen
};

//==============================================================================
class Book
{
public:
    explicit Book (const Setup& s) : setup (s)
    {
        parse (s.guideText);
        parse (s.togetherText);
        for (const auto& line : juce::StringArray::fromLines (s.controlsText))
        {
            const auto f = juce::StringArray::fromTokens (line, "|", "");
            if (f.size() == 4 && ! line.startsWith ("//"))
                controls.push_back ({ f[0].trim(), f[1].trim(), f[2].trim(), f[3].trim() });
        }
        // En sida per sektion med alla rattar.
        juce::StringArray sections;
        for (const auto& c : controls) sections.addIfNotAlreadyThere (c.section);
        for (const auto& name : sections)
        {
            Topic t { "EVERY CONTROL", name, {}, {} };
            for (const auto& c : controls)
                if (c.section == name) t.body << "- **" << c.label << "** " << c.text << "\n";
            topics.push_back (t);
        }
    }

    const Control* find (const juce::String& paramId) const
    {
        for (const auto& c : controls) if (c.pattern == paramId) return &c;
        for (const auto& c : controls) if (c.pattern.containsAnyOf ("*?") && paramId.matchesWildcard (c.pattern, false)) return &c;
        return nullptr;
    }

    // Bästa träffarna först. Frågor i hela meningar fungerar: småord räknas inte.
    std::vector<Topic> search (const juce::String& query) const
    {
        const auto q = words (query, true);
        std::vector<std::pair<double, Topic>> hits;
        if (q.isEmpty()) return {};
        auto add = [&] (const Topic& t, double weight)
        {
            const auto title = words (t.title, false), tags = words (t.tags, false), body = words (t.body, false);
            double score = 0; int matched = 0;
            for (const auto& w : q)
            {
                const double s = std::max ({ 6.0 * match (title, w), 5.0 * match (tags, w), 1.0 * match (body, w) });
                score += s;
                matched += s > 0 ? 1 : 0;
            }
            if (matched > 0) hits.push_back ({ weight * score * matched / q.size(), t });
        };
        for (const auto& t : topics) if (t.group != "EVERY CONTROL") add (t, 1.0);
        for (const auto& c : controls) add ({ c.section, c.label, c.section, c.text }, 0.8);
        std::stable_sort (hits.begin(), hits.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
        std::vector<Topic> out;
        for (const auto& h : hits)
            if (h.first >= hits.front().first * 0.2 && out.size() < 14) out.push_back (h.second);
        return out;
    }

    // Texten som COPY FOR AI lägger i urklipp.
    juce::String prompt (const juce::String& question, juce::AudioProcessor& proc) const
    {
        juce::String s;
        s << "You are helping me get the most out of a music plugin. Answer in the same language as my question.\n"
             "Be short and practical: name the exact section and control, and the value to set.\n"
             "Only use controls and functions that are described in the guide below. If the plugin cannot do it, say so.\n\n"
          << "MY QUESTION: " << (question.trim().isNotEmpty() ? question.trim()
                                 : juce::String ("Look at my current settings. Give me three concrete things to try to get more out of this sound.")) << "\n\n"
          << "PLUGIN: " << setup.product << " ver." << setup.version << " by ijoli instruments\n";
        if (setup.presetName) s << "SELECTED SOUND: " << setup.presetName() << " (may have been edited)\n";
        s << "\n===== CURRENT SETTINGS =====\n";
        for (auto* p : proc.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
                s << r->getName (64) << ": " << valueText (*r) << "\n";
        if (setup.extra) s << "\n" << setup.extra();
        s << "\n===== GUIDE =====\n";
        for (const auto& t : topics)
            s << "\n[" << t.group << "] " << t.title << "\n" << plain (t.body).trimEnd() << "\n";
        return s;
    }

    static juce::String valueText (const juce::RangedAudioParameter& p)
    {
        if (auto* b = dynamic_cast<const juce::AudioParameterBool*> (&p)) return b->get() ? "On" : "Off";
        const auto v = p.getCurrentValueAsText(), unit = p.getLabel();
        return unit.isNotEmpty() && ! v.endsWith (unit) ? v + " " + unit : v;
    }

    static juce::String plain (const juce::String& s) { return s.removeCharacters ("*{}"); }

    std::vector<Topic> topics;
    std::vector<Control> controls;

private:
    Setup setup;

    void parse (const juce::String& text)
    {
        juce::String group;
        for (const auto& line : juce::StringArray::fromLines (text))
        {
            if (line.startsWith ("= "))           group = line.substring (2).trim();
            else if (line.startsWith ("# "))      topics.push_back ({ group, line.substring (2).trim(), {}, {} });
            else if (topics.empty())              continue;
            else if (line.startsWith ("tags:"))   topics.back().tags = line.substring (5).trim();
            else if (topics.back().body.isNotEmpty() || line.trim().isNotEmpty()) topics.back().body << line << "\n";
        }
        for (auto& t : topics) t.body = t.body.trimEnd();
    }

    static juce::StringArray words (const juce::String& s, bool isQuery)
    {
        static const juce::StringArray stop { "a", "an", "the", "i", "my", "me", "it", "is", "are", "do", "does", "how", "what", "why", "can",
            "to", "of", "in", "on", "and", "or", "for", "with", "get", "make", "want", "you", "this", "that", "from", "when", "more",
            "hur", "jag", "vad", "kan", "en", "ett", "den", "det", "att", "och", "med", "min", "mitt", "till", "gör", "får", "är", "som", "mer", "om", "av", "i" };
        juce::StringArray w;
        juce::String cur;
        const auto low = s.toLowerCase();
        auto flush = [&] { if (cur.isNotEmpty() && ! (isQuery && stop.contains (cur))) w.addIfNotAlreadyThere (cur); cur.clear(); };
        for (auto p = low.getCharPointer(); ! p.isEmpty(); ++p)
        {
            if (juce::CharacterFunctions::isLetterOrDigit (*p) || *p == '#') cur += juce::String::charToString (*p);
            else flush();
        }
        flush();
        return w;
    }

    static double match (const juce::StringArray& list, const juce::String& w)
    {
        double best = 0;
        for (const auto& x : list)
        {
            if (x == w) return 1.0;
            if (w.length() >= 3 && x.startsWith (w)) best = std::max (best, 0.8);
            else if (x.length() >= 4 && w.startsWith (x)) best = std::max (best, 0.7);
        }
        return best;
    }
};

//==============================================================================
class Panel : public juce::Component, private juce::Timer
{
public:
    Panel (juce::AudioProcessor& p, Setup s, Style st) : proc (p), book (s), style (std::move (st)), product (s.product), version (s.version), gate (s.licence)
    {
        setOpaque (true);
        setWantsKeyboardFocus (true);
        search.setMultiLine (false);
        search.setFont (style.mono (14.0f));
        search.setIndents (10, 7);
        search.setColour (juce::TextEditor::backgroundColourId, style.glass);
        search.setColour (juce::TextEditor::textColourId, style.glassText);
        search.setColour (juce::TextEditor::outlineColourId, juce::Colours::black.withAlpha (0.6f));
        search.setColour (juce::TextEditor::focusedOutlineColourId, style.glassText.withAlpha (0.5f));
        search.setColour (juce::TextEditor::highlightColourId, style.glassText.withAlpha (0.3f));
        search.setColour (juce::TextEditor::highlightedTextColourId, style.glassText);
        search.setColour (juce::CaretComponent::caretColourId, style.glassText);
        search.setTextToShowWhenEmpty ("Ask a question or search ...", style.glassText.withAlpha (0.5f));
        search.onTextChange = [this] { rebuild(); };
        search.onEscapeKey = [this] { if (search.isEmpty()) close(); else { search.clear(); rebuild(); } };
        addAndMakeVisible (search);
        for (auto* v : { &listView, &pageView })
        {
            v->setScrollBarsShown (true, false);
            v->setScrollBarThickness (9);
            v->getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, (v == &listView ? style.glassText : style.dim).withAlpha (0.45f));
            v->getVerticalScrollBar().setColour (juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
            addAndMakeVisible (*v);
        }
        listView.setViewedComponent (&list, false);
        pageView.setViewedComponent (&page, false);
        copyKey.text = "COPY FOR AI";
        copyKey.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (book.prompt (search.getText(), proc)); copiedAt = juce::Time::getMillisecondCounter(); repaint(); };
        closeKey.text = "CLOSE";
        closeKey.onClick = [this] { close(); };
        addAndMakeVisible (copyKey);
        addAndMakeVisible (closeKey);
        licenceKey.text = "LICENSE";
        licenceKey.onClick = [this] { showLicence (! licencePage.isVisible()); };
        if (gate != nullptr) { addAndMakeVisible (licenceKey); wasOpen = gate->isLicensed(); }
        addChildComponent (licencePage);
        for (auto* prm : proc.getParameters()) seen.push_back (prm->getValue());
        rebuild();
        startTimerHz (8);
    }

    std::function<void()> onClose;
    std::function<void()> onUnlocked;            // panelen ritar om raden under namnet
    void showLicence (bool on)
    {
        if (gate == nullptr) return;
        const bool was = gate->isLicensed();
        licencePage.message = gate->isAsking() ? "Activating this computer ..." : "";
        gate->poll (licencePage.message);
        if (gate->refresh() && ! was && onUnlocked) onUnlocked();
        licencePage.setVisible (on);
        if (on) licencePage.toFront (false);
        repaint();
    }
    bool wasOpen = false;
    bool licenceVisible() const { return licencePage.isVisible(); }
    // Det PASTE gör (och testerna): läser in en licens och frågar servern, eller läser in svaret från sidan.
    bool enterLicence (const juce::String& text)
    {
        const bool was = gate->isLicensed();
        licencePage.message = gate->enter (text);
        licencePage.resized(); licencePage.repaint();
        if (gate->isLicensed() && ! was && onUnlocked) onUnlocked();
        return gate->isLicensed();
    }
    void activateLicence() { licencePage.message = gate->activate(); licencePage.resized(); licencePage.repaint(); }
    // Har servern svarat? Sidan frågar själv medan den är öppen.
    bool pollLicence()
    {
        if (! gate->poll (licencePage.message)) return false;
        licencePage.resized(); licencePage.repaint();
        if (gate->isLicensed() && onUnlocked) onUnlocked();
        return true;
    }
    juce::String licenceMessage() const { return licencePage.message; }
    const Book& getBook() const noexcept { return book; }
    void setQuestion (const juce::String& q) { search.setText (q, true); rebuild(); }
    int numResults() const { return (int) shown.size(); }
    juce::String currentTitle() const { return current.title; }

    // Öppna: har du nyss vridit på en ratt börjar sidan med den.
    void open()
    {
        setVisible (true);
        toFront (false);
        poll();
        const bool recent = turned != nullptr && juce::Time::getMillisecondCounter() - turnedAt < 30000;
        if (search.isEmpty()) { if (recent) showKnob(); else if (current.title.isEmpty() || knobShown) select (1); }
    }
    void close() { licencePage.setVisible (false); setVisible (false); if (onClose) onClose(); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16, 14);
        auto top = r.removeFromTop (32);
        closeKey.setBounds (top.removeFromRight (84).reduced (0, 2));
        titleArea = top;
        r.removeFromTop (8);
        auto bottom = r.removeFromBottom (32);
        r.removeFromBottom (10);
        copyKey.setBounds (bottom.removeFromLeft (130));
        if (gate != nullptr) { licenceKey.setBounds (bottom.removeFromRight (96)); bottom.removeFromRight (12); }
        hintArea = bottom.withTrimmedLeft (14);
        auto left = r.removeFromLeft (290);
        search.setBounds (left.removeFromTop (32));
        search.applyFontToAllText (style.mono (14.0f));
        left.removeFromTop (6);
        listArea = left;
        listView.setBounds (left.reduced (2, 4));
        r.removeFromLeft (18);
        pageArea = r;
        pageView.setBounds (r.reduced (4, 8));
        licencePage.setBounds (getLocalBounds().reduced (16, 14).withTrimmedTop (40).withTrimmedBottom (42));
        layoutList();
        layoutPage();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (style.page);
        g.setColour (style.line.withAlpha (0.6f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 5.0f, 1.0f);
        g.setFont (style.head (15.0f));
        g.setColour (style.text);
        g.drawText (product + "  GUIDE", titleArea, juce::Justification::centredLeft, false);
        g.setFont (style.label (13.0f));
        g.setColour (style.dim);
        g.drawText ("ver." + version, titleArea.withTrimmedRight (14), juce::Justification::centredRight, false);
        g.setColour (style.glass);
        g.fillRect (listArea);
        g.setColour (style.line.withAlpha (0.35f));
        g.drawRoundedRectangle (pageArea.toFloat().reduced (0.5f), 4.0f, 1.0f);
        const bool copied = copiedAt != 0 && juce::Time::getMillisecondCounter() - copiedAt < 6000;
        g.setFont (style.label (13.0f));
        g.setColour (copied ? style.text : style.dim);
        g.drawFittedText (copied ? "COPIED. NOW PASTE IT INTO ANY AI CHAT."
                                 : "Copies your question, all current settings and this guide. Paste it into any AI chat. Nothing is sent from here.",
                          hintArea, juce::Justification::centredLeft, 2);
    }

    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
    // Klick på sidan får inte gå igenom till rattarna under.
    void mouseDown (const juce::MouseEvent&) override {}
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}

    // Anropas av timern (och testerna): vilken ratt vreds senast?
    void poll()
    {
        if (gate != nullptr)
        {
            gate->keepChecked();   // en gång i månaden: gäller licensen fortfarande?
            if (const bool open = gate->isLicensed(); open != wasOpen)   // upplåst i en annan maskin medan panelen är framme
            {
                wasOpen = open;
                licencePage.message.clear(); licencePage.resized(); licencePage.repaint();
                if (onUnlocked) onUnlocked();
            }
        }
        const auto& ps = proc.getParameters();
        int changed = 0, which = -1;
        for (int i = 0; i < juce::jmin (ps.size(), (int) seen.size()); ++i)
        {
            const float v = ps[i]->getValue();
            if (std::abs (v - seen[(size_t) i]) > 1.0e-5f) { ++changed; which = i; seen[(size_t) i] = v; }
        }
        if (changed != 1) return;    // flera på en gång = ett nytt ljud laddades
        turned = dynamic_cast<juce::RangedAudioParameter*> (ps[which]);
        turnedAt = juce::Time::getMillisecondCounter();
        if (isVisible() && knobShown) showKnob();
    }

private:
    struct Key : juce::Component
    {
        explicit Key (Panel& p) : owner (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            const bool down = isMouseButtonDown();
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (r.translated (0, 1.0f), 3.0f);
            g.setColour (down ? owner.style.key.darker (0.4f) : (isMouseOver() ? owner.style.key.brighter (0.12f) : owner.style.key));
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (down ? 0.03f : 0.12f));
            g.drawLine (r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 1.0f);
            g.setColour (owner.style.keyText);
            g.setFont (owner.style.label (13.5f));
            g.drawText (text, getLocalBounds(), juce::Justification::centred, false);
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseDown (const juce::MouseEvent&) override { repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
        Panel& owner;
        juce::String text;
        std::function<void()> onClick;
    };

    // Betan och licensen. PASTE läser urklipp, så att det fungerar även när DAW:en behåller tangentbordet.
    struct LicencePage : juce::Component, private juce::Timer
    {
        explicit LicencePage (Panel& p) : owner (p), paste (p), activate (p), request (p)
        {
            setOpaque (true);
            paste.onClick = [this] { owner.enterLicence (juce::SystemClipboard::getTextFromClipboard()); };
            activate.text = "ACTIVATE";
            activate.onClick = [this] { if (! owner.gate->isAsking()) owner.activateLicence(); };
            request.text = "COPY REQUEST";
            request.onClick = [this]
            {
                juce::SystemClipboard::copyTextToClipboard (owner.gate->request());
                message = "Copied. Paste it at instruments.ijoli.se/license on a computer or phone with internet. Copy the answer back here and press PASTE.";
                repaint();
            };
            for (auto* k : { &paste, &activate, &request }) addChildComponent (*k);
        }
        void visibilityChanged() override { resized(); ticks = 0; if (isVisible()) startTimer (200); else stopTimer(); }
        // Svar från servern, eller upplåst i en annan av maskinerna? Då följer den här med.
        void timerCallback() override
        {
            if (owner.gate->isAsking()) { owner.pollLicence(); return; }
            if (++ticks % 10 != 0 || owner.gate->isLicensed()) return;
            const bool waiting = owner.gate->isWaiting(), open = owner.gate->refresh();
            if (! open && waiting == owner.gate->isWaiting()) return;
            message.clear(); resized(); repaint();
            if (open && owner.onUnlocked) owner.onUnlocked();
        }
        void resized() override
        {
            const bool open = owner.gate == nullptr || owner.gate->isLicensed(), waiting = ! open && owner.gate->isWaiting();
            paste.text = waiting ? "PASTE" : "PASTE LICENSE";
            paste.setVisible (! open); activate.setVisible (waiting); request.setVisible (waiting);
            juce::Rectangle<int> row (24, juce::jmin (getHeight() - 90, 176), juce::jmax (0, getWidth() - 48), 34);
            if (waiting) { activate.setBounds (row.removeFromLeft (120)); row.removeFromLeft (10); request.setBounds (row.removeFromLeft (150)); row.removeFromLeft (10); }
            paste.setBounds (row.removeFromLeft (waiting ? 90 : 150));
        }
        void paint (juce::Graphics& g) override
        {
            const auto& st = owner.style;
            const auto& gate = *owner.gate;
            g.fillAll (st.page);
            g.setColour (st.line.withAlpha (0.35f));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f, 1.0f);
            auto r = getLocalBounds().reduced (24, 20).withWidth (juce::jmin (getWidth() - 48, 640));
            g.setColour (st.text);
            g.setFont (st.head (20.0f));
            const juce::String end (ijoli::license::lastDayLong), what = owner.product;
            const juce::String after = what + (owner.proc.acceptsMidi() ? " is silent" : " lets the sound through untouched");
            g.drawText (gate.isLicensed() ? "LICENSED" : gate.isWaiting() ? "ONE STEP LEFT" : gate.betaEnded() ? "THE BETA HAS ENDED" : "FREE BETA", r.removeFromTop (30), juce::Justification::centredLeft, false);
            r.removeFromTop (6);
            juce::String s;
            if (gate.isLicensed())      s = "Licensed to " + gate.owner() + ". Thank you!\n\nThis computer: " + gate.shortCode() + ". See and change your computers at instruments.ijoli.se/license.";
            else if (gate.isWaiting())  s = "License for " + gate.owner() + ".\n\nThis computer (" + gate.shortCode() + ") has to be activated once, over the internet. After that it works offline. A license is for three computers.";
            else
            {
                s = gate.betaEnded() ? "The beta worked until " + end + ". Your projects and settings are safe, but " + after + " until you enter a license."
                                     : "This beta works until " + end + ". After that your projects still open with every setting in place, but " + after + " until you enter a license.";
                s << "\n\nHave a license? Copy it and press PASTE LICENSE. One license can open several machines, on up to three computers.";
            }
            g.setFont (st.body (16.0f));
            g.drawFittedText (s, r.removeFromTop (116), juce::Justification::topLeft, 6, 1.0f);
            g.setFont (st.label (14.0f));
            g.drawFittedText (message.isNotEmpty() ? message : juce::String (gate.isLicensed() ? "" : "Licenses: instruments.ijoli.se"),
                              24, paste.isVisible() ? paste.getBottom() + 10 : 160, r.getWidth(), 54, juce::Justification::topLeft, 3, 1.0f);
        }
        void mouseDown (const juce::MouseEvent&) override {}
        Panel& owner;
        Key paste, activate, request;
        juce::String message;
        int ticks = 0;
    };

    // Vänster: ämnen (eller sökträffar) i den svarta displayen.
    struct List : juce::Component
    {
        explicit List (Panel& p) : owner (p) {}
        void paint (juce::Graphics& g) override
        {
            for (const auto& row : rows)
            {
                const juce::Rectangle<int> r (0, row.y, getWidth(), row.h);
                if (row.index < 0)
                {
                    g.setFont (owner.style.label (12.0f));
                    g.setColour (owner.style.glassText.withAlpha (0.55f));
                    g.drawText (row.text, r.withTrimmedLeft (8).withTrimmedBottom (3), juce::Justification::bottomLeft, false);
                    continue;
                }
                if (row.index == owner.selected)
                {
                    g.setColour (owner.style.glassText.withAlpha (0.22f));
                    g.fillRect (r);
                }
                g.setColour (owner.style.glassText);
                g.setFont (owner.style.body (15.5f));
                auto t = r.withTrimmedLeft (16).withTrimmedRight (6);
                if (row.note.isNotEmpty())
                {
                    g.setColour (owner.style.glassText.withAlpha (0.55f));
                    g.setFont (owner.style.label (11.0f));
                    g.drawText (row.note, t.removeFromRight (100), juce::Justification::centredRight, true);
                    g.setColour (owner.style.glassText);
                    g.setFont (owner.style.body (15.5f));
                }
                g.drawText (row.text, t, juce::Justification::centredLeft, true);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (const auto& row : rows)
                if (row.index >= 0 && e.y >= row.y && e.y < row.y + row.h) { owner.select (row.index); return; }
        }
        struct Row { juce::String text, note; int index, y, h; };
        std::vector<Row> rows;
        Panel& owner;
    };

    // Höger: texten.
    struct Page : juce::Component
    {
        explicit Page (Panel& p) : owner (p) {}
        void paint (juce::Graphics& g) override
        {
            for (const auto& b : blocks)
            {
                if (b.marker.isNotEmpty())
                {
                    g.setFont (owner.style.label (16.0f));
                    g.setColour (owner.style.text);
                    if (b.marker == "-") g.fillEllipse (b.x - 17.0f, b.y + 7.5f, 4.5f, 4.5f);
                    else g.drawText (b.marker, juce::Rectangle<float> (b.x - 22.0f, b.y - 1.5f, 20.0f, 20.0f), juce::Justification::centredLeft, false);
                }
                b.layout.draw (g, { b.x, b.y, b.layout.getWidth(), b.layout.getHeight() + 2.0f });
            }
        }
        struct Block { juce::TextLayout layout; juce::String marker; float x, y; };
        std::vector<Block> blocks;
        Panel& owner;
    };

    juce::AudioProcessor& proc;
    Book book;
    Style style;
    juce::String product, version;
    ijoli::license::Gate* gate;
    juce::TextEditor search;
    List list { *this };
    Page page { *this };
    juce::Viewport listView, pageView;
    Key copyKey { *this }, closeKey { *this }, licenceKey { *this };
    LicencePage licencePage { *this };
    juce::Rectangle<int> titleArea, hintArea, listArea, pageArea;
    std::vector<Topic> shown;      // det som listan visar (plats 0 = senaste ratten när sökrutan är tom)
    Topic current;
    int selected = -1;
    bool knobShown = false;
    std::vector<float> seen;
    juce::RangedAudioParameter* turned = nullptr;
    juce::uint32 turnedAt = 0, copiedAt = 0;

    void timerCallback() override
    {
        poll();
        if (copiedAt != 0 && juce::Time::getMillisecondCounter() - copiedAt > 6000) { copiedAt = 0; repaint(); }
    }

    void rebuild()
    {
        const auto q = search.getText().trim();
        shown.clear();
        if (q.isEmpty())
        {
            shown.push_back ({ "START HERE", "The knob you just turned", {}, {} });
            shown.insert (shown.end(), book.topics.begin(), book.topics.end());
        }
        else
        {
            shown = book.search (q);
            if (shown.empty())
                shown.push_back ({ "NO MATCH", "Nothing found", {}, "Try a single word, for example **drag**, **bass** or **preset**.\n\nOr press **COPY FOR AI** and paste it into any AI chat. It gets your question, your settings and the whole guide." });
        }
        selected = -1;
        layoutList();
        listView.setViewPosition (0, 0);
        select (q.isEmpty() ? 1 : 0);
    }

    void layoutList()
    {
        list.rows.clear();
        int y = 2;
        juce::String group;
        const bool searching = search.getText().trim().isNotEmpty();
        for (int i = 0; i < (int) shown.size(); ++i)
        {
            const auto& t = shown[(size_t) i];
            if (! searching && t.group != group)
            {
                group = t.group;
                list.rows.push_back ({ group, {}, -1, y, 25 });
                y += 25;
            }
            list.rows.push_back ({ t.title, searching ? t.group : juce::String(), i, y, 23 });
            y += 23;
        }
        list.setSize (juce::jmax (10, listView.getWidth() - 10), y + 6);
        list.repaint();
    }

    void showKnob() { selected = 0; select (0); }

    void select (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) shown.size())) return;
        selected = i;
        current = shown[(size_t) i];
        knobShown = i == 0 && search.getText().trim().isEmpty();
        if (knobShown)
        {
            if (turned == nullptr)
                current.body = "Turn any knob on the panel, then click the ijoli logo. This page explains it and shows its value.";
            else
            {
                current.title = turned->getName (64);
                const auto* c = book.find (turned->getParameterID());
                current.body = juce::String ("Now: **") + Book::valueText (*turned) + "**\n\n";
                if (c != nullptr) current.body << c->text << "\n\nYou find it in **" << c->section << "**.";
            }
        }
        layoutPage();
        pageView.setViewPosition (0, 0);
        list.repaint();
    }

    juce::AttributedString rich (const juce::String& line, float size) const
    {
        juce::AttributedString a;
        a.setLineSpacing (3.0f);
        a.setWordWrap (juce::AttributedString::byWord);
        juce::String run;
        bool bold = false;
        auto flush = [&] { if (run.isNotEmpty()) a.append (run, bold ? style.label (size) : style.body (size), style.text); run.clear(); };
        for (int i = 0; i < line.length(); ++i)
        {
            const auto c = line[i];
            if (c == '*' && line[i + 1] == '*') { flush(); bold = ! bold; ++i; }
            else if (c == '{' || c == '}')      { flush(); bold = c == '{'; }
            else run += juce::String::charToString (c);
        }
        flush();
        return a;
    }

    void layoutPage()
    {
        page.blocks.clear();
        const float w = (float) juce::jmax (120, pageView.getWidth() - 40);
        float y = 8.0f;
        auto add = [&] (const juce::AttributedString& a, const juce::String& marker, float indent, float gap)
        {
            Page::Block b;
            b.layout.createLayout (a, juce::jmin (w - indent, 720.0f));
            b.marker = marker; b.x = 14.0f + indent; b.y = y;
            y += b.layout.getHeight() + gap;
            page.blocks.push_back (std::move (b));
        };
        juce::AttributedString h;
        h.append (current.title, style.label (24.0f), style.text);
        add (h, {}, 0.0f, 12.0f);
        for (const auto& line : juce::StringArray::fromLines (current.body))
        {
            const auto t = line.trim();
            const auto num = t.upToFirstOccurrenceOf (". ", false, false);
            if (t.isEmpty())                 y += 6.0f;
            else if (t.startsWith ("- "))    add (rich (t.substring (2), 16.5f), "-", 22.0f, 6.0f);
            else if (num.isNotEmpty() && num.length() <= 2 && num.containsOnly ("0123456789") && t != num)
                                             add (rich (t.fromFirstOccurrenceOf (". ", false, false), 16.5f), num + ".", 22.0f, 6.0f);
            else                             add (rich (t, 16.5f), {}, 0.0f, 6.0f);
        }
        page.setSize (juce::jmax (100, pageView.getWidth() - 10), (int) y + 12);
        page.repaint();
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Panel)
};

//==============================================================================
// ijoli-loggan uppe till höger ÄR hjälpknappen i alla fyra. Loggan ritas av panelen; den här ligger ovanpå,
// trycker HELP under den och ritar en tunn ram när man pekar på den eller guiden är öppen.
class LogoButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit LogoButton (juce::Colour c) : colour (c)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("Help: tips, every knob explained, and how the four machines work together");
    }
    std::function<void()> onClick;
    void setOpen (bool o) { open = o; repaint(); }
    void paint (juce::Graphics& g) override
    {
        // Loggan själv ritas av panelen. Här syns bara en tunn ram när man pekar på den eller när hjälpen är öppen.
        if (! isMouseOver() && ! open) return;
        g.setColour (colour);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 3.0f, 1.2f);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }

private:
    juce::Colour colour;
    bool open = false;
};

//==============================================================================
// Gemensam kontroll för testerna: tomt resultat = allt stämmer.
inline juce::StringArray verify (Panel& panel, juce::AudioProcessor& proc)
{
    juce::StringArray bad;
    const auto& book = panel.getBook();
    juce::StringArray programs, titles;
    for (int i = 0; i < proc.getNumPrograms(); ++i) programs.add (proc.getProgramName (i));
    for (auto* p : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (book.find (r->getParameterID()) == nullptr) bad.add ("saknar text: " + r->getParameterID());
    for (const auto& c : book.controls)
    {
        bool used = false;
        for (auto* p : proc.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) used = used || book.find (r->getParameterID()) == &c;
        if (! used) bad.add ("ratten finns inte: " + c.pattern);
    }
    int together = 0;
    for (const auto& t : book.topics)
    {
        if (titles.contains (t.title + t.group)) bad.add ("dubbel rubrik: " + t.title);
        titles.add (t.title + t.group);
        if (t.body.isEmpty() || t.group.isEmpty()) bad.add ("tom sida: " + t.title);
        together += t.group == "ALL FOUR TOGETHER" ? 1 : 0;
        for (auto s = t.body; s.containsChar ('{'); s = s.fromFirstOccurrenceOf ("}", false, false))
        {
            const auto name = s.fromFirstOccurrenceOf ("{", false, false).upToFirstOccurrenceOf ("}", false, false);
            if (! programs.contains (name)) bad.add ("ljudet finns inte: " + name + " (" + t.title + ")");
        }
        // Varje sida ska gå att hitta på sin egen rubrik.
        if (t.group != "EVERY CONTROL")
        {
            bool found = false;
            for (const auto& h : book.search (t.title)) found = found || h.title == t.title;
            if (! found) bad.add ("hittas inte: " + t.title);
        }
    }
    if (together < 4) bad.add ("sidorna om alla fyra saknas");
    // Vanliga frågor (engelska och svenska) ska leda till en sida, inte bara till en ratt.
    for (const char* q : { "how do I make it darker?", "I hear no sound", "export midi to my daw", "how do the machines work together", "arrange a whole song",
                           "hur gör jag det mörkare", "det hörs inget ljud", "hur exporterar jag midi", "hur funkar maskinerna ihop", "kom igång" })
    {
        const auto hits = book.search (juce::String::fromUTF8 (q));
        bool page = false;
        for (const auto& t : book.topics) page = page || (! hits.empty() && t.group != "EVERY CONTROL" && t.title == hits.front().title && t.body == hits.front().body);
        if (! page) bad.add ("ingen bra sida för: " + juce::String::fromUTF8 (q));
    }
    if (! book.search ("zzqqxx").empty()) bad.add ("nonsens ger träffar");
    const auto prompt = book.prompt ("Why is it so quiet?", proc);
    if (! prompt.contains ("MY QUESTION: Why is it so quiet?") || prompt.length() > 60000) bad.add ("COPY FOR AI: fel text, " + juce::String (prompt.length()) + " tecken");
    for (auto* p : proc.getParameters())
        if (! prompt.contains (p->getName (64) + ": ")) bad.add ("COPY FOR AI saknar " + p->getName (64));
    // Ratten man nyss vred på.
    panel.poll();
    auto* last = proc.getParameters().getLast();
    last->setValueNotifyingHost (last->getValue() > 0.5f ? 0.0f : 1.0f);
    panel.open();
    if (panel.currentTitle() != last->getName (64)) bad.add ("senaste ratten visas inte: " + panel.currentTitle());
    return bad;
}
} // namespace ijoli::guide
