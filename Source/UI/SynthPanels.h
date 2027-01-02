// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the VOICE page: 01 Sources, 02 Shape, 03 Out, 04 Motion, and the Play row.
#pragma once

#include "Displays.h"

namespace cnoidal
{

// A panel whose controls sit on a grid: equal slots, or columns of their own widths.
class GridPanel : public Panel
{
public:
    GridPanel (UiContext&, juce::String title, int powerParam = -1);

    void setGrid (int left, int top, int slotWidth, int slotHeight, int rowStep = 0, int columnGap = 0);
    void setColumns (std::vector<int> widths, int gap);
    void resized() override;

    // tag: -1 for controls that are always there, otherwise a bit mask of the modes they belong to.
    template <typename T, typename... Args>
    T& add (int tag, int row, int column, int span, Args&&... args)
    {
        auto c = std::make_unique<T> (ctx, std::forward<Args> (args)...);
        T& ref = *c;
        addAndMakeVisible (ref);
        items.push_back ({ std::move (c), tag, row, column, span });
        return ref;
    }

    Fader&     fader (int row, int column, int param, const char* label = "", int tag = -1)       { return add<Fader> (tag, row, column, 1, param, juce::String (label)); }
    NumBox&    num (int row, int column, int param, const char* label = "", int tag = -1)         { return add<NumBox> (tag, row, column, 1, param, juce::String (label)); }
    ChoiceBox& choice (int row, int column, int span, int param, const char* label = "", int tag = -1) { return add<ChoiceBox> (tag, row, column, span, param, juce::String (label)); }
    Toggle&    toggle (int row, int column, int param, const char* text = "", int tag = -1)       { return add<Toggle> (tag, row, column, 1, param, juce::String (text), Toggle::Style::Line); }

    void showModes (int mask);              // shows the tagged controls whose mask includes any of these bits
    void setLookAll (Look);                 // every parameter control on the grid

protected:
    juce::Rectangle<int> slot (int row, int column, int span) const;

    struct Item { std::unique_ptr<juce::Component> comp; int tag, row, column, span; };
    std::vector<Item> items;
    std::vector<int> columnWidths;
    int gridX = 0, gridY = kTitleHeight, slotW = 50, slotH = 50, rowH = 50, columnGap = 0;
};

// ---------------------------------------------------------------------------------------------
// One oscillator row of 01 Sources. Normal: the source, its drawing and six faders. Open: every
// control of the oscillator. Folded: one line (while another row is open).
class OscPanel : public Panel, private UiContext::Listener
{
public:
    enum class Fold { Normal, Open, Folded };

    OscPanel (UiContext&, int osc);
    ~OscPanel() override;

    void setFold (Fold);
    Fold getFold() const noexcept           { return fold; }
    std::function<void()> onMore;           // the chevron or the letter was clicked

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    bool shownModule (CnoidalProcessor::Module& kind, int& index) const override  { kind = CnoidalProcessor::Module::Osc; index = osc; return true; }

    static constexpr int kNormalHeight = 98, kOpenHeight = 238, kFoldedHeight = 28;
    static constexpr int kLeftWidth = 166, kRightX = 186;      // the source column, and where the controls start

private:
    struct Item
    {
        std::unique_ptr<ParamControl> comp;
        int tag;                            // -1, or the modes (bit mask) it belongs to
        int normalRow, normalColumn;        // -1: not in the normal row
        int openRow, openColumn;
    };

    template <typename T>
    T& add (int tag, int normalRow, int normalColumn, int openRow, int openColumn, int param, juce::String label = {});

    void patchChanged() override;
    void tick() override;
    juce::String framesText() const;
    void typeChanged();
    void updateVisibility();
    int  mode() const;                      // 0 wavetable, 1 sample, 2 granular
    void showSourceMenu();
    void stepSource (int delta);
    void chooseFile (bool wavetable);
    void loadTable (const juce::String& reference);
    void loadSample (const juce::String& reference);
    void importTableFile (const juce::File&);
    void report (const juce::String& error);
    bool isWavetable() const;
    juce::Rectangle<int> letterArea() const;

    const int osc;
    Fold fold = Fold::Normal;
    std::vector<Item> items;
    Fader* level = nullptr;
    ChoiceTabs type;
    FlatButton previous, next, source, edit { "EDIT" }, more;
    OscDisplay display;
    juce::String sourceName, frameText;
    bool sourceMissing = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

// A filter of 02 Shape: title and type (with morph and pan), the response, six faders.
class FilterPanel : public GridPanel
{
public:
    FilterPanel (UiContext&, int filter);
    ~FilterPanel() override;
    void resized() override;

    bool shownModule (CnoidalProcessor::Module& kind, int& index) const override  { kind = CnoidalProcessor::Module::Filter; index = filter; return true; }

private:
    void typeChanged();

    const int filter;
    ChoiceBox type;
    FilterDisplay display;
    Fader* morph = nullptr;
    Fader* pan = nullptr;
};

class EnvPanel : public Panel
{
public:
    explicit EnvPanel (UiContext&);
    void resized() override;
    void paint (juce::Graphics&) override;
    void select (int index);
    bool shownModule (CnoidalProcessor::Module& kind, int& index) const override  { kind = CnoidalProcessor::Module::Env; index = selected; return true; }

private:
    juce::OwnedArray<ModChip> tabs;
    juce::OwnedArray<Fader> faders;         // kNumEnvs x 6
    EnvDisplay display;
    int selected = 0;
};

class LfoPanel : public Panel, private UiContext::Listener
{
public:
    explicit LfoPanel (UiContext&);
    ~LfoPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int index);
    bool shownModule (CnoidalProcessor::Module& kind, int& index) const override
    {
        kind = seqSelected() ? CnoidalProcessor::Module::Seq : CnoidalProcessor::Module::Lfo;
        index = seqSelected() ? selected - cno::kNumLfos : selected;
        return true;
    }

private:
    struct Set
    {
        std::unique_ptr<ChoiceBox> type, division, mode;
        std::unique_ptr<Toggle> sync;
        std::unique_ptr<Fader> rate, phase, delay, fade, smooth;
    };
    struct SeqSet
    {
        std::unique_ptr<ChoiceBox> division, mode, dir;
        std::unique_ptr<Toggle> sync;
        std::unique_ptr<Fader> steps, rate, glide, swing, start;
        std::vector<ParamControl*> all() const;
    };

    // tabs 0..3 are the LFOs, kNumLfos.. the step sequencers
    bool seqSelected() const noexcept       { return selected >= cno::kNumLfos; }
    int selectedSource() const noexcept     { return seqSelected() ? cno::ModSrc::Seq1 + selected - cno::kNumLfos : cno::ModSrc::Lfo1 + selected; }

    void patchChanged() override;
    void updateVisibility();
    void showShapeMenu();
    void showPatternMenu();
    juce::String drives() const;            // what the selected LFO or sequencer modulates

    juce::OwnedArray<ModChip> tabs;
    Set sets[cno::kNumLfos];
    SeqSet seqSets[cno::kNumSeqs];
    LfoEditor editor;
    StepEditor stepEditor;
    FlatButton shapes { "SHAPES" };
    juce::String drivesText;
    int selected = 0;
};

class MacroPanel : public Panel, private UiContext::Listener
{
public:
    explicit MacroPanel (UiContext&);
    ~MacroPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showMacro (int macro);             // turns to the page of four that holds it

    static constexpr int kPerPage = 4;

private:
    void patchChanged() override;
    void beginRename (int macro);
    void endRename (bool keep);
    void showPage (int index);

    juce::OwnedArray<Fader> faders;
    juce::OwnedArray<ModChip> chips;
    Segmented pages { { juce::String::fromUTF8 ("1\xe2\x80\x93" "4"), juce::String::fromUTF8 ("5\xe2\x80\x93" "8") } };
    int page = 0;
    std::unique_ptr<juce::TextEditor> editor;
    int renaming = -1;
    bool closing = false;
};

// A section heading ("04 MOTION"), a hint, and every modulation source as a code that can be
// dragged onto a value, along the right.
class ModBar : public juce::Component
{
public:
    explicit ModBar (UiContext&, juce::String number = "04", juce::String title = "Motion",
                     juce::String hint = "Drag a code onto any value");
    void paint (juce::Graphics&) override;
    void resized() override;

    // What a click on a chip does, for the sources that has shows something for (the others can
    // only be dragged, and a screen reader is not told they can be pressed).
    void onSourceClicked (std::function<bool (int source)> has, std::function<void (int source)> click);

private:
    juce::OwnedArray<ModChip> chips;
    juce::String number, title, hint;
};

// ---------------------------------------------------------------------------------------------
class SynthPage : public juce::Component
{
public:
    explicit SynthPage (UiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;

    // the columns of the page, for the headings and the rules between them
    static constexpr int kSourcesX = 24, kSourcesW = 540, kShapeX = 612, kShapeW = 380, kOutX = 1040, kOutW = 216;
    static constexpr int kUpperHeight = 400;

private:
    void openOsc (int index);               // -1 closes the open row

    UiContext& ctx;
    std::unique_ptr<OscPanel> oscs[cno::kNumOscs];
    std::unique_ptr<GridPanel> sub, noise, amp, arp;
    std::unique_ptr<FilterPanel> filters[cno::kNumFilters];
    Scope scope;
    Meter meter;
    ModBar modBar;
    EnvPanel envs;
    LfoPanel lfos;
    MacroPanel macros;
};

// The on-screen keyboard, with the keys that are held drawn in orange.
class ChartKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit ChartKeyboard (juce::MidiKeyboardState&);
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour fill) override;
};

// TEMPO in the standalone app, where no song sets it: drag up or down (with Shift, in tenths),
// turn the wheel, or double-click (or Alt-click) to type a number.
class TempoBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TempoBox (UiContext&);
    ~TempoBox() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    void set (float bpm);                   // kept within the processor's range
    juce::String text() const;              // "120" or "92.5"
    std::function<void()> onChange;

private:
    void startTextEntry();
    void closeTextEntry();

    UiContext& ctx;
    float dragStart = 0.0f;
    std::unique_ptr<juce::TextEditor> entry;
    bool closing = false;
    bool menuPress = false;                 // the press was a right-click: not the start of a drag
};

// The Play row along the bottom of the window: voice settings and the keyboard.
class KeyboardStrip : public juce::Component, private UiContext::Listener
{
public:
    explicit KeyboardStrip (UiContext&);
    ~KeyboardStrip() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void setNumber (int n)                  { number = n; repaint(); }
    void shiftOctave (int delta);           // moves the keys shown by whole octaves, within the MIDI range

private:
    void showOctave();
    void showTempo();
    void patchChanged() override;           // (the tuning is shown with the sound)
    void showTuning();
    void showTuningMenu();
    void chooseTuningFile (bool keyMap);

    UiContext& ctx;
    GridPanel voice;
    ChartKeyboard keyboard;
    FlatButton octaveDown, octaveUp;
    juce::Rectangle<float> octaveLabel, octaveValue;
    FlatButton tempoDown, tempoUp;          // (only in the standalone app)
    TempoBox tempo;
    juce::Rectangle<float> tempoLabel;
    FlatButton tuning { "TUNING" };         // the scale and keyboard mapping: lit when not the usual ones
    std::unique_ptr<juce::FileChooser> chooser;
    int number = 5;
};

} // namespace cnoidal
