// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the bar across the top of the window, and the panels that open over the editor:
// the preset browser, the save dialog and the about box.
#pragma once

#include "Displays.h"
#include "Plugin/PresetManager.h"

#include <set>

namespace cnoidal
{

class Header : public juce::Component, private UiContext::Listener
{
public:
    explicit Header (UiContext&);
    ~Header() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void setTab (int index)                 { tabs.setSelected (index); }
    void setBrowserOpen (bool open)         { browserOpen = open; repaint(); }

    std::function<void (int)> onTab;
    std::function<void()> onBrowse, onSave, onAbout;
    std::function<void (float)> onScale;    // the user picked a window size
    std::function<void (bool)> onNightChart;

private:
    void patchChanged() override;
    void tick() override;
    void showMenu();
    void importPreset();
    void exportPreset();
    void updateHistoryButtons();
    void updateCompareButtons();
    void showCompareMenu();

    UiContext& ctx;
   #if CNOIDAL_ASSIST
    Segmented tabs { { "VOICE", "EFFECTS", "ROUTING", "ASK" } };
   #else
    Segmented tabs { { "VOICE", "EFFECTS", "ROUTING" } };
   #endif
    FlatButton previous, next, name, save { "SAVE" }, menu, undo, redo;
    FlatButton sideA { "A" }, sideB { "B" };    // A/B compare: a click switches to one, a right-click offers to copy one to the other
    Fader master;
    juce::Rectangle<int> presetBox;
    juce::String presetName, presetNumber, presetCategory;
    bool modified = false, browserOpen = false;
    int voices = -1, cpu = -1, historySeen = -1, compareSeen = -1;
    std::unique_ptr<juce::FileChooser> chooser;
};

// One cycle of oscillator A's wave at the position the sound sets, as `points` values scaled to a
// peak of 1. Empty when oscillator A plays a sample or grains.
std::vector<float> oscShape (const Patch& patch, const float* values, int points);

// The same, from a sound's preset data (as PresetManager::load gives it): for the browser's
// pictures. Of a table that travels with the sound only the frame drawn is unpacked, and no
// wavetable is built.
std::vector<float> presetShape (const juce::var& data, int points);

// Whether a sound answers a search: every word, in any order, is somewhere in its name, category,
// pack, tags, notes or author ("warm pad" finds "Pad Warm").
bool presetMatches (const PresetInfo& preset, const juce::StringArray& words);

// ---------------------------------------------------------------------------------------------
// Base for the panels that open over the editor: fades what is behind, closes on Escape or on a
// click outside the card.
class Overlay : public juce::Component
{
public:
    Overlay();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    std::function<void()> onClose;
    void close()                            { if (onClose) onClose(); }

protected:
    void paintCard (juce::Graphics&, const juce::String& number, const juce::String& title) const;
    juce::Rectangle<int> card;              // set in resized()
    float scrim = 0.7f;
};

// The preset browser covers the page and leaves the Play row free, so a sound can be tried as
// soon as it is clicked: 01 Index (categories), 02 the numbered list, 03 Entry (the sound that is
// loaded).
class PresetBrowser : public Overlay, private UiContext::Listener
{
public:
    explicit PresetBrowser (UiContext&);
    ~PresetBrowser() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override      { colourTextBox (search, col::ink, col::buoy); }

    std::function<void()> onSave;
    int shownPreset (int row) const         { return shownPresets[row]; }      // the preset a row of the list stands for (-1: none)

    // A wave, as oscShape() gives it, drawn across `area`.
    static void drawShape (juce::Graphics&, const std::vector<float>&, juce::Rectangle<float>, juce::Colour, float thickness);

    // The page columns
    static constexpr int kIndexX = 24, kIndexW = 190, kListX = 262, kListW = 600, kEntryX = 910, kEntryW = 346;

private:
    struct List;

    void patchChanged() override;
    void refresh();                         // read the preset folder again
    void rebuild();                         // the categories and the list, from the preset list as it is
    void applyFilter();
    void syncSelection();
    void updateButtons();
    juce::String number (int presetIndex) const;           // "N\u00ba 021", "U 003"

    // The wave of each sound's first oscillator, worked out in the background when the list
    // first shows it, and kept for every instance of the plug-in. Empty for a sample or granular
    // source.
    const std::vector<float>* shapeFor (int presetIndex);
    static juce::String shapeKey (const PresetInfo&);

    // The index's rows: "All", the categories, then (under a heading) the factory packs.
    enum class Row { all, category, heading, pack };
    Row rowKind (int row) const             { return juce::isPositiveAndBelow (row, kinds.size()) ? (Row) kinds[row] : Row::all; }

    UiContext& ctx;
    juce::StringArray categories;           // the index's rows, as shown: [0] is "All"
    juce::Array<int> kinds;                 // each row's Row
    juce::Array<int> counts;
    juce::Array<int> ordinals;              // by preset index: its number among the factory or the user sounds
    juce::Array<int> shownPresets;          // indices into the preset list
    int shownRevision = -1;                 // of the preset list they index
    int category = 0;
    bool confirmingDelete = false;
    bool saidMore = false;                  // that the folder holds more of the user's sounds than the list takes
    std::unique_ptr<List> categoryList, presetList;
    juce::TextEditor search;
    FlatButton closeButton, saveButton { "SAVE AS..." }, deleteButton { "DELETE" }, revealButton { "SHOW FILE" };

    std::set<juce::String> shapesPending;   // asked for by this browser and not back yet
    std::vector<float> loadedShape;
    juce::String loadedShapeFor;
    juce::ThreadPool shapePool { 1, juce::Thread::osDefaultStackSize, juce::Thread::Priority::low };
};

class SaveDialog : public Overlay
{
public:
    explicit SaveDialog (UiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override
    {
        for (auto* box : { &nameBox, &categoryBox, &authorBox })
            colourTextBox (*box, col::rule (0.4f), col::ink);
    }

    // The category the dialog opens with next time, in place of the sound's own.
    void suggestCategory (const juce::String& category)    { suggested = category; }
    const juce::String& noteShown() const noexcept          { return note; }       // the line under the boxes (for the tools)

private:
    void commit();
    void updateNote();

    UiContext& ctx;
    juce::TextEditor nameBox, categoryBox, authorBox;
    FlatButton categories, cancel { "CANCEL" }, ok { "SAVE" };
    juce::String note, prefilledAuthor, suggested;
    juce::File replaceShown;                // the preset the line says SAVE replaces, or none
    bool noteIsError = false;
};

class AboutBox : public Overlay
{
public:
    AboutBox();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override       { close(); }      // as it says: a click anywhere, the card too
};

// A line of text that appears briefly at the bottom of the window.
class Toast : public juce::Component, private juce::Timer
{
public:
    Toast();
    void show (const juce::String& message);
    const juce::String& message() const noexcept            { return text; }       // the one shown last (for the tools)
    void paint (juce::Graphics&) override;
    void parentSizeChanged() override                       { place(); }    // (shown before the window had its size)

private:
    void place();
    void timerCallback() override;
    juce::String text;
    static constexpr int kMaxLines = 4, kLineHeight = 17;
    int lines = 1;
};

} // namespace cnoidal
