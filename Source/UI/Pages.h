// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the EFFECTS and ROUTING pages.
#pragma once

#include "SynthPanels.h"

namespace cnoidal
{

// A small picture of what an effect is doing, drawn from its settings.
class FxViz : public juce::Component, private UiContext::Listener
{
public:
    FxViz (UiContext&, int fx);
    ~FxViz() override;
    void paint (juce::Graphics&) override;

private:
    void tick() override;
    float live (int paramId) const;                      // modulated value where there is modulation
    void computeWave();

    void paintDistortion (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintHyper (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintSweep (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintDelay (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintReverb (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintEq (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintCompressor (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintMultiband (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintStereo (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintTremolo (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintRotary (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintTape (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintLofi (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintTransient (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintShifter (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintPitch (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintVowel (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintGrains (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintStutter (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintResonator (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void paintSpectral (juce::Graphics&, juce::Rectangle<float>, juce::Colour);

    UiContext& ctx;
    const int fx;
    int firstParam = 0, lastParam = 0;
    std::vector<float> shown;
    float meter = 0.0f;
    std::unique_ptr<cno::DistortionFx> shaper;
    std::vector<float> wave;
};

// A part of a hand-drawn control that the keyboard and a screen reader can reach. It takes the
// keyboard focus (shown as an orange frame around it) and is a button to a screen reader; it draws
// nothing else and takes no clicks, which the control around it draws and handles. Return or Space
// presses it, as a screen reader's press does; the other keys go to onKey.
class FocusItem : public juce::Component
{
public:
    FocusItem();
    void paint (juce::Graphics&) override;
    void focusGained (FocusChangeType) override     { repaint(); }
    void focusLost (FocusChangeType) override       { repaint(); }
    bool keyPressed (const juce::KeyPress&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    void stateChanged();                            // what title() or help() say has changed

    std::function<void()> onPress;
    std::function<bool (const juce::KeyPress&)> onKey;  // true if the key was used
    std::function<void()> onMenu;                   // a screen reader's "show menu" (set it before the item is shown)
    std::function<juce::String()> title, help;      // what a screen reader reads, as things are now
};

// One effect of the rack: its dot on the route line, number, name and type, faders, picture.
// Drag the number or the name to move it up or down the rack; click it to pick its slot. From the
// keyboard its number and name are one item (see FocusItem): Return selects the slot, Up and Down
// go to the slot above or below, Alt-Up and Alt-Down move the effect, Delete takes it out.
class FxStrip : public juce::Component
{
public:
    FxStrip (UiContext&, int fx);

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::unique_ptr<juce::ComponentTraverser> createKeyboardFocusTraverser() override;    // a click passes the slot's item by

    void setPosition (int index)            { if (index != position) { position = index; repaint(); handle.stateChanged(); } }
    void setSelected (bool s)               { if (s != selected) { selected = s; repaint(); handle.stateChanged(); } }
    void focusHandle()                      { handle.grabKeyboardFocus(); }
    bool handleHasFocus() const             { return handle.hasKeyboardFocus (false); }

    const int fx;
    std::function<void (int fx, int yInParent)> onDrag;
    std::function<void (int fx)> onSelect;
    std::function<void (int fx, int delta)> onMove;     // up (-1) or down (+1) the rack, from the keyboard
    std::function<void (int fx)> onRemove;
    std::function<void (int fx, int delta)> onStep;     // the keyboard goes to the slot above (-1) or below (+1)

    static constexpr int kHeight = 53, kDotX = 33, kFaderLeft = 238, kFaderWidth = 97, kFaderStep = 109;

private:
    struct Slot { std::unique_ptr<juce::Component> comp; int column; };

    template <typename T, typename... Args>
    T& add (int column, Args&&... args)
    {
        auto c = std::make_unique<T> (ctx, std::forward<Args> (args)...);
        T& ref = *c;
        addAndMakeVisible (ref);
        slots.push_back ({ std::move (c), column });
        return ref;
    }

    bool inGrip (juce::Point<int>) const;   // the number and the name: where a drag moves the effect
    void updateSyncControls();             // a synced time shows its division, a free one its time

    UiContext& ctx;
    FocusItem handle;                       // the number and the name, for the keyboard and a screen reader
    Toggle power;
    std::vector<Slot> slots;
    std::unique_ptr<ChoiceBox> type;        // under the name, for an effect that has kinds
    juce::String subtitle;                  // otherwise a word about it, or nothing
    std::unique_ptr<Toggle> under;          // or a switch there (Grains' freeze)
    std::unique_ptr<juce::Component> viz;
    Toggle* sync = nullptr;
    Fader* syncTime = nullptr;
    ChoiceBox* syncDivision = nullptr;
    int position = 0;
    bool dragging = false, moved = false, selected = false;
};

// Every effect there is, by kind. The ones in the rack are lit; a click on one of the others puts
// it into the selected slot, a click on a lit one selects its slot. From the keyboard each effect is
// an item of its own (see FocusItem): Return does what a click does, the arrows move about the pool.
class FxPool : public juce::Component, public juce::SettableTooltipClient
{
public:
    FxPool();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::unique_ptr<juce::ComponentTraverser> createKeyboardFocusTraverser() override;    // a click passes the items by

    void show (const cno::FxRack& rack, int selectedSlot);
    std::function<void (int fx)> onPick;
    FocusItem& item (int fx)                { return *items[(size_t) fx]; }

private:
    int effectAt (juce::Point<int>) const;
    juce::String pickWords (int fx) const;          // what picking it would do
    void step (int fx, int dx, int dy);             // the keyboard to the next effect that way

    std::vector<std::unique_ptr<FocusItem>> items;  // by effect
    juce::Rectangle<int> chip[cno::Fx::Count];
    juce::Rectangle<int> kindArea[cno::FxKind::Count];
    cno::FxRack rack;
    int slot = 0, hover = -1;
};

class FxPage : public juce::Component, private UiContext::Listener
{
public:
    explicit FxPage (UiContext&);
    ~FxPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr int kRowsTop = 28;

private:
    void patchChanged() override;
    void layout (bool animate);
    void dragStrip (int fx, int y);
    void moveEffect (int fx, int target);   // to that slot, the others closing up behind it
    void moveSelected (int delta);
    void select (int slot, bool say = true);    // say: a screen reader is told
    void pick (int fx);
    void removeSelected();
    void showRack (const cno::FxRack&);     // one this page made: at once, before the patch it reads catches up
    void showSelected();                    // the picture and words of the selected slot
    void focusSlot (int slot);              // the keyboard to that slot's item (the open slot's past the last effect)
    void tell (const juce::String& what);   // a screen reader says what a press of a key or a button did
    int  rowsBottom() const noexcept { return kRowsTop + cno::kRackSlots * FxStrip::kHeight; }

    UiContext& ctx;
    ModBar modBar;
    juce::OwnedArray<FxStrip> strips;       // indexed by effect; only those in the rack are shown
    FocusItem addItem;                      // the first open slot ("+ ADD EFFECT"), for the keyboard and a screen reader
    FxPool pool;
    FlatButton remove { "REMOVE" };
    FlatButton moveUp, moveDown;            // the selected effect one slot earlier or later
    std::unique_ptr<juce::Component> bigViz;
    int bigVizFx = -1;
    cno::FxRack rack;
    int selected = 0;                       // the slot the panel is about (at most rack.count: the first empty one)
};

// ---------------------------------------------------------------------------------------------
class MatrixPage : public juce::Component, private UiContext::Listener, private juce::AsyncUpdater
{
public:
    explicit MatrixPage (UiContext&);
    ~MatrixPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void visibilityChanged() override;

    // the columns: 01 Map and 02 Routes on the left, 03 Global, 04 Log, 05 Handling on the right
    static constexpr int kLeftX = 24, kLeftW = 780, kRightX = 852, kRightW = 404;
    static constexpr int kRoutesTop = 290, kRowsTop = 341;

private:
    class Row;
    class AmountBar;
    class RouteMap;

    void patchChanged() override;
    void handleAsyncUpdate() override;
    void rebuild();
    void addRoute();
    void commitInfo (bool finished);        // finished: the box was left (Return, another click, the page hidden)
    void select (int route);                // -1: none

    UiContext& ctx;
    std::unique_ptr<RouteMap> map;
    GridPanel global;
    FlatButton addButton;
    juce::Viewport viewport;
    juce::Component rowHolder;
    juce::OwnedArray<Row> rows;
    juce::TextEditor author, notes;
    juce::String shownAuthor, shownNotes;   // the patch's author and notes as the boxes last showed or saved them
    bool typed = false;                     // the boxes hold typing that is not saved yet
    bool authorTyped = false;               // Author was typed in since it was last left
    juce::String patchName, patchCategory, presetNumber;
    int selected = -1;
};

} // namespace cnoidal
