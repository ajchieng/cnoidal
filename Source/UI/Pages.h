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

// One effect of the rack: its dot on the route line, number, name and type, faders, picture.
// Drag the number or the name to move it up or down the rack; click it to pick its slot.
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

    void setPosition (int index)            { if (index != position) { position = index; repaint(); } }
    void setSelected (bool s)               { if (s != selected) { selected = s; repaint(); } }

    const int fx;
    std::function<void (int fx, int yInParent)> onDrag;
    std::function<void (int fx)> onSelect;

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
// it into the selected slot, a click on a lit one selects its slot.
class FxPool : public juce::Component, public juce::SettableTooltipClient
{
public:
    FxPool();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    void show (const cno::FxRack& rack, int selectedSlot);
    std::function<void (int fx)> onPick;

private:
    int effectAt (juce::Point<int>) const;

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
    void select (int slot);
    void pick (int fx);
    void removeSelected();
    void showSelected();                    // the picture and words of the selected slot
    int  rowsBottom() const noexcept { return kRowsTop + cno::kRackSlots * FxStrip::kHeight; }

    UiContext& ctx;
    ModBar modBar;
    juce::OwnedArray<FxStrip> strips;       // indexed by effect; only those in the rack are shown
    FxPool pool;
    FlatButton remove { "REMOVE" };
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
