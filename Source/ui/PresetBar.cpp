#include "PresetBar.h"

namespace ls40::ui
{
juce::Rectangle<float> PresetBar::arrow (bool right) const
{
    auto r = getLocalBounds().toFloat();
    return right ? r.removeFromRight (20.0f) : r.removeFromLeft (20.0f);
}

void PresetBar::say (const juce::String& s) { message = s; messageUntil = juce::Time::getMillisecondCounter() + 2500; repaint(); }

void PresetBar::refresh()
{
    if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > messageUntil) { message = {}; repaint(); }
    const auto n = proc.getPresetName();
    if (n != shown) { shown = n; repaint(); }
}

void PresetBar::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.expanded (3.0f), 3.0f);
    g.setColour (theme::dispGlass);
    g.fillRect (r);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (r.withHeight (3.0f));
    g.setColour (theme::dispOn);
    g.setFont (theme::monoFont (13.0f));
    g.drawText (juce::String::fromUTF8 ("\xe2\x97\x82"), arrow (false), juce::Justification::centred, false);
    g.drawText (juce::String::fromUTF8 ("\xe2\x96\xb8"), arrow (true), juce::Justification::centred, false);
    // kategorin syns i listan – displayen visar bara namnet
    auto text = message.isNotEmpty() ? message : (shown.contains (" - ") ? shown.fromFirstOccurrenceOf (" - ", false, false) : shown);
    if (text.isEmpty()) text = "PRESETS";
    g.setFont (theme::monoFont (11.0f));
    g.drawFittedText (text.toUpperCase(), getLocalBounds().reduced (21, 0), juce::Justification::centred, 1, 0.75f);
}

void PresetBar::mouseDown (const juce::MouseEvent& e)
{
    if (arrow (false).contains (e.position)) step (-1);
    else if (arrow (true).contains (e.position)) step (1);
    else openMenu();
}

void PresetBar::step (int dir)
{
    const auto users = proc.userPresets();
    const int factory = presets::count(), total = factory + users.size();
    int at = proc.getCurrentProgram();
    if (proc.isUserPreset())
        for (int i = 0; i < users.size(); ++i) if (users[i].getFileNameWithoutExtension() == proc.getPresetName()) at = factory + i;
    at = (at + dir + total) % total;
    if (at < factory) proc.setCurrentProgram (at);
    else if (! proc.loadUserPreset (users[at - factory])) say ("COULD NOT LOAD");
    proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    refresh();
}

void PresetBar::openMenu()
{
    constexpr int saveId = 9001, folderId = 9002, userId = 10000, deleteId = 20000;
    const auto users = proc.userPresets();
    const bool user = proc.isUserPreset();

    // fabrik: en undermeny per kategori (texten före " - "), i bankens ordning
    juce::StringArray cats;
    std::vector<juce::PopupMenu> subs;
    std::vector<bool> ticked;
    for (int i = 0; i < presets::count(); ++i)
    {
        const auto n = presets::name (i);
        const auto cat = n.upToFirstOccurrenceOf (" - ", false, false);
        int c = cats.indexOf (cat);
        if (c < 0) { c = cats.size(); cats.add (cat); subs.emplace_back(); ticked.push_back (false); }
        const bool on = ! user && proc.getPresetName() == n;
        subs[(size_t) c].addItem (1 + i, n.fromFirstOccurrenceOf (" - ", false, false), true, on);
        if (on) ticked[(size_t) c] = true;
    }
    juce::PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    for (int c = 0; c < cats.size(); ++c) m.addSubMenu (cats[c], subs[(size_t) c], true, nullptr, ticked[(size_t) c]);
    m.addSeparator();
    juce::PopupMenu own, del;
    for (int i = 0; i < users.size(); ++i)
    {
        const auto n = users[i].getFileNameWithoutExtension();
        own.addItem (userId + i, n, true, user && proc.getPresetName() == n);
        del.addItem (deleteId + i, n);
    }
    m.addSubMenu ("My presets", own, ! users.isEmpty(), nullptr, user);
    m.addItem (saveId, "Save preset...");
    m.addSubMenu ("Move to trash", del, ! users.isEmpty());
    m.addItem (folderId, "Open preset folder");

    juce::Component::SafePointer<PresetBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, users] (int id)
    {
        if (safe == nullptr || id == 0) return;
        auto& p = safe->proc;
        if (id == saveId) { safe->saveDialog(); return; }
        if (id == folderId) { Ls40Processor::presetFolder().createDirectory(); Ls40Processor::presetFolder().revealToUser(); return; }
        if (id >= deleteId) { safe->say (users[id - deleteId].moveToTrash() ? "MOVED TO TRASH" : "COULD NOT DELETE"); return; }
        if (id >= userId) { if (! p.loadUserPreset (users[id - userId])) safe->say ("COULD NOT LOAD"); }
        else p.setCurrentProgram (id - 1);
        p.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
        safe->refresh();
    });
}

void PresetBar::saveDialog()
{
    const auto dir = Ls40Processor::presetFolder();
    dir.createDirectory();
    const auto start = proc.isUserPreset() ? proc.getPresetName() : juce::String ("My sound");
    chooser = std::make_unique<juce::FileChooser> ("Save preset", dir.getChildFile (start + Ls40Processor::presetExtension), juce::String ("*") + Ls40Processor::presetExtension);
    juce::Component::SafePointer<PresetBar> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe == nullptr || f == juce::File()) return;
                              safe->say (safe->proc.saveUserPreset (f.withFileExtension (Ls40Processor::presetExtension)) ? "SAVED" : "COULD NOT SAVE");
                          });
}
} // namespace ls40::ui
