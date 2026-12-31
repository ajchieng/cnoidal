// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the editor's building blocks: parameter controls, buttons, chips and panels.
#pragma once

#include "Plugin/PluginProcessor.h"
#include "Theme.h"

#include <cmath>
#include <optional>

namespace cnoidal
{

// How far a wheel turned, up positive. macOS hands a mouse wheel turned with Shift held on as a
// sideways scroll, so with Shift (fine steps) a sideways movement counts too: it used to do nothing.
inline float wheelTurn (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const bool sideways = e.mods.isShiftDown() && std::abs (wheel.deltaY) < 1.0e-4f;
    return (sideways ? wheel.deltaX : wheel.deltaY) * (wheel.isReversed ? -1.0f : 1.0f);
}

// The mouse, pen or finger dragging a control. Another one pressed on the control meanwhile is
// ignored, so that one drag stays one gesture for the host and one step for undo.
class Pointer
{
public:
    bool isOther (const juce::MouseEvent& e) const noexcept    { return source.has_value() && *source != e.source; }
    void hold (const juce::MouseEvent& e)                     { source = e.source; }
    void release() noexcept                                    { source.reset(); }

private:
    std::optional<juce::MouseInputSource> source;
};

// A right-click (or a Control-click on a Mac) asks for a menu, wherever it lands: on a drawing, a
// button or a tab it is never taken for a click there, and edits nothing. This hands it on to the
// part around (a block opens its Copy and Paste menu, as on its title) and says whether it was one;
// the caller then leaves it alone.
bool passOnMenuClick (juce::Component& on, const juce::MouseEvent&);

// =============================================================================================
// Shared by every part of the editor: a cached copy of the patch, the refresh timer, and the
// edits that widgets make to the modulation matrix.
// =============================================================================================
class UiContext : private juce::ChangeListener, private juce::Timer
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void patchChanged() {}
        virtual void tick() {}                  // about 30 times a second
    };

    explicit UiContext (CnoidalProcessor&);
    ~UiContext() override;

    CnoidalProcessor& proc;

    const Patch& patch() const noexcept                         { return cached; }
    const cno::EngineDisplay& display() const noexcept          { return proc.engine().display(); }
    const std::shared_ptr<const cno::Resources>& resources() const noexcept { return res; }
    float value (int paramId) const noexcept                    { return proc.value (paramId); }

    void addListener (Listener* l)                              { listeners.add (l); }
    void removeListener (Listener* l)                           { listeners.remove (l); }
    void refresh();                                             // re-read the patch and tell everyone

    // parameter gestures for controls that are not a single widget (display handles)
    void beginGesture (int paramId);
    void setParam (int paramId, float realValue);
    void endGesture (int paramId);

    // modulation
    bool connect (int source, int dest);                        // false if it already existed or there is no room
    void setAmount (int source, int dest, float amount);
    void setBipolar (int source, int dest, bool bipolar);
    void setVia (int source, int dest, int via);
    void disconnect (int source, int dest);
    void setMatrix (const cno::ModMatrix& m);

    // undo and redo, with a brief note saying what it was (the change may be on another page)
    void undo();
    void redo();

    int draggedSource = 0;                                      // a mod source chip is being dragged: targets light up
    std::function<void (const juce::String&)> showMessage;      // brief note at the bottom of the window
    std::function<void (int osc, bool startBlank)> openWavetableEditor;
    std::function<void (const juce::String& category)> openSaveDialog;   // with a category filled in, or empty for the sound's own

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    Patch cached;
    std::shared_ptr<const cno::Resources> res;
    juce::ListenerList<Listener> listeners;
    int ticks = 0, seenLearns = 0, seenLoadNotices = 0;
};

// How a parameter control is drawn. Every one is a label, a value and a line under them: a
// ticked hairline for a continuous value, a dashed line for a choice, a number or a switch.
enum class Look
{
    Line,           // label and value on one row, the line under them (the usual one)
    Stacked,        // label, then the value under it, then the line (narrow columns)
    Row,            // label left, value right, a plain rule underneath (lists of settings)
    Vertical,       // value on top, an upright fader, the label underneath (macros)
    Compact         // the value alone, for a title row (a filter's type)
};

// =============================================================================================
// A control bound to one parameter.
// =============================================================================================
class ParamControl : public juce::Component, public juce::TooltipClient, protected UiContext::Listener
{
public:
    ParamControl (UiContext&, int paramId, juce::String labelOverride = {});
    ~ParamControl() override;

    int   paramId() const noexcept      { return id; }
    float value() const noexcept        { return current; }                 // real value
    float norm() const noexcept         { return info.toNorm (current); }
    juce::String valueText() const      { return toJuce (info.format (current)); }
    juce::String getTooltip() override  { return describe(); }
    void paintOverChildren (juce::Graphics&) override;                      // the frame of a control that is learning

    void setValueNow (float realValue);                                     // one complete gesture
    void resetToDefault()               { setValueNow (info.def); }

    // For screen readers: the parameter's name, what kind of control this is, and its value as
    // the control shows it, which they can also set.
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    std::function<void()> onValueChange;

    Look look = Look::Line;
    void setLook (Look l)               { look = l; repaint(); }
    const juce::String& getLabel() const noexcept   { return label; }

protected:
    void beginEdit();
    void setNormDuringEdit (float norm01);
    void endEdit();
    void addBasicMenuItems (juce::PopupMenu&);                              // reset, enter value, MIDI learn, host menu
    void startTextEntry();
    virtual void valueChanged() {}
    virtual juce::AccessibilityRole accessibleRole() const      { return juce::AccessibilityRole::slider; }
    virtual juce::AccessibilityActions accessibleActions()      { return {}; }
    void tick() override;                                                   // subclasses that override it call this one too
    juce::String describe() const;                                          // the name, and the MIDI controller if it has one

    UiContext& ctx;
    const int id;
    const cno::ParamInfo& info;
    juce::RangedAudioParameter& param;
    juce::String label;
    float current = 0.0f;
    Pointer pointer;                                                        // what is dragging the control, if anything

private:
    struct AccessibleValue;
    void closeTextEntry();

    bool editing = false, closing = false, learning = false;
    std::unique_ptr<juce::TextEditor> entry;
    juce::ParameterAttachment attachment;
};

// ---------------------------------------------------------------------------------------------
// Hairline fader for continuous parameters. Accepts modulation sources dropped onto it: each
// route is a shaded band along the fader and a code tag after the label (drag a tag to change
// how far the route reaches, double-click it to remove the route).
class Fader : public ParamControl, public juce::DragAndDropTarget
{
public:
    Fader (UiContext&, int paramId, juce::String label = {});

    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::String getTooltip() override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

    bool showLabel = true;

    // the space a fader wants in each look
    static constexpr int kLineHeight = 31, kStackedHeight = 44, kRowHeight = 22;

private:
    struct Route { int source = 0, via = 0; float amount = 0.0f; bool bipolar = false; };

    void patchChanged() override;
    void tick() override;
    void showMenu();
    int  tagAt (juce::Point<float>) const;
    juce::Rectangle<float> tagBox (int index) const;
    juce::Rectangle<float> track() const;               // the line the value moves along
    float valueToPos (float norm) const;                // along the track, in pixels
    juce::Rectangle<float> labelArea() const;
    juce::Rectangle<float> valueArea() const;

    const bool bipolarParam;
    std::vector<Route> routes;
    float liveNorm = -1.0f, dragNorm = 0.0f, handleAmount = 0.0f;
    juce::Point<float> lastPos;
    int   hoverTag = -1, dragSource = 0, shownTags = 0;    // shownTags: drawn in the last paint (the rest did not fit)
    bool  hover = false, dragging = false, dropHover = false, dropHint = false;
};

// Number box for stepped parameters (octave, voices, root note): drag up and down.
class NumBox : public ParamControl
{
public:
    NumBox (UiContext&, int paramId, juce::String label = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override   { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override    { hover = false; repaint(); }

private:
    float startValue = 0.0f, wheelAccum = 0.0f;
    bool hover = false, dragging = false;
};

// Drop-down for choice parameters.
class ChoiceBox : public ParamControl
{
public:
    ChoiceBox (UiContext&, int paramId, juce::String label = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override   { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override    { hover = false; repaint(); }

    bool compact = false;               // no label underneath: the box fills the height

private:
    void showChoices();
    juce::AccessibilityRole accessibleRole() const override     { return juce::AccessibilityRole::comboBox; }
    juce::AccessibilityActions accessibleActions() override;

    float wheelAccum = 0.0f;
    bool hover = false;
};

// Switch. Line: label, On / Off and a dashed line, like the other controls. Pill: a code tag
// that is outlined in orange when on. Power: the dot that switches a section on and off.
class Toggle : public ParamControl
{
public:
    enum class Style { Line, Pill, Power };
    Toggle (UiContext&, int paramId, juce::String text = {}, Style style = Style::Pill);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override   { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override    { hover = false; repaint(); }
    bool isOn() const noexcept                           { return current > 0.5f; }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;     // a switch, on or off

private:
    void flip()                                          { setValueNow (isOn() ? 0.0f : 1.0f); }
    const Style style;
    bool hover = false;
};

// A row of mutually exclusive options.
class Segmented : public juce::Component
{
public:
    explicit Segmented (juce::StringArray options);
    ~Segmented() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override    { hoverIndex = -1; repaint(); }
    void setSelected (int index);
    int  getSelected() const noexcept                    { return selected; }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;     // a group of radio buttons

    std::function<void (int)> onSelect;
    std::function<void()> onMenu;       // a right-click (or Ctrl-click): this; without it, the menu of the part it is on.
                                        // Either way it does not choose the option under it.
    bool underline = false;             // tab look: text with an orange line under the selection
    bool packed = false;                // with underline: the options at their own width from the left, not spread out
    float gap = 12.0f;                  // between packed options
    float textHeight = 11.0f;

private:
    juce::Rectangle<float> optionArea (int index) const;
    int optionAt (juce::Point<float>) const;
    void choose (int index);

    // one per option, for a screen reader only: they take no clicks and draw nothing
    struct Option;
    std::vector<std::unique_ptr<Option>> optionParts;

    juce::StringArray options;
    int selected = 0, hoverIndex = -1;
};

// Segmented bound to a choice parameter.
class ChoiceTabs : public ParamControl
{
public:
    ChoiceTabs (UiContext&, int paramId, juce::StringArray shortNames);
    void resized() override                              { tabs.setBounds (getLocalBounds()); }
    Segmented tabs;

private:
    void valueChanged() override                         { tabs.setSelected (juce::roundToInt (current)); }
};

// Plain button with text or a drawn icon. A right-click does not press it (see passOnMenuClick).
class FlatButton : public juce::Button
{
public:
    explicit FlatButton (const juce::String& text = {});
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> drawIcon;
    std::function<void()> onMenu;       // a right-click (or Ctrl-click): this; without it, the menu of the part it is on
    juce::Justification justification = juce::Justification::centred;
    float textHeight = 10.0f;
    Weight weight = Weight::SemiBold;
    bool filled = true;                 // an outlined box; false: the text or icon alone
    bool primary = false;               // the main action: filled with ink
    bool lit = false;                   // outlined in orange (a panel it opens is open)

private:
    bool menuPress = false;             // held down by a right-click, which is not a press of the button
};

// A modulation source that can be dragged onto any knob. Also used as the tabs of the
// envelope and LFO panels.
class ModChip : public juce::Component, public juce::SettableTooltipClient
{
public:
    ModChip (UiContext&, int source, juce::String text = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override   { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override    { hover = false; repaint(); }

    static int sourceFromDescription (const juce::var& description);     // 0 if it is not a mod source
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    void setText (const juce::String& newText)           { if (text != newText) { text = newText; repaint(); } }
    const juce::String& getText() const noexcept         { return text; }
    float idealWidth() const;                             // of the pill look

    std::function<void()> onClick;
    bool selected = false, tabLook = false;
    bool plainLook = false;             // the text alone, in ink (a macro's name)
    const int source;

private:
    UiContext& ctx;
    juce::String text;
    bool hover = false, dragStarted = false;
    bool menuPress = false;             // a right-click: neither a click of the chip nor the start of a drag
};

// A block of controls under a title (with an optional power dot). No card: the chart separates
// blocks with hairline rules. A block that is switched off is drawn faded.
class Panel : public juce::Component
{
public:
    Panel (UiContext&, juce::String title, int powerParam = -1);

    bool ruleUnderTitle = false;            // a hairline under the title row
    bool ruleAtBottom = false;              // a hairline along the bottom edge
    juce::String number;                    // a section number in front of the title: "01"
    int titleTop = 0;                       // y of the title row (and the power dot)

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;      // right-click: copy or paste the module shown

    static constexpr int kTitleHeight = 24;
    bool isOn() const                       { return power == nullptr || power->isOn(); }
    juce::Rectangle<int> body() const       { return getLocalBounds().withTrimmedTop (titleTop + kTitleHeight); }
    int titleRight() const;                 // x where the title text ends

    // Column `index` of `count` equal columns across `row`, optionally spanning several.
    static juce::Rectangle<int> cell (juce::Rectangle<int> row, int index, int count, int span = 1);

    // The module this block shows, for Copy and Paste on its right-click menu; none by default.
    virtual bool shownModule (CnoidalProcessor::Module&, int& /*index*/) const     { return false; }

protected:
    UiContext& ctx;
    juce::String title;
    std::unique_ptr<Toggle> power;
};

// The right-click menu of a module: copy it to the clipboard, or paste the module copied there
// into it (an oscillator into an oscillator, an effect only into the same effect). moduleMenu
// makes it for what `clip` holds, without showing it.
void showModuleMenu (UiContext&, juce::Component& target, CnoidalProcessor::Module, int index);
juce::PopupMenu moduleMenu (UiContext&, juce::Component& target, CnoidalProcessor::Module, int index, const juce::String& clip);

} // namespace cnoidal
