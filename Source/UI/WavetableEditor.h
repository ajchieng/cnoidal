// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the wavetable editor: draw the frames of a wavetable, shape them by their harmonics,
// add, remove and reorder frames, and hear the oscillator play the result while you work.
// It opens over the editor and leaves the on-screen keyboard free. Nothing in the sound changes
// until APPLY is pressed.
#pragma once

#include "Header.h"
#include "Plugin/TableDraft.h"

namespace cnoidal
{

class WavetableEditor : public Overlay, private UiContext::Listener
{
public:
    // startBlank: begin with a single sine instead of the oscillator's own table. `restored`: go on
    // with the work an editor left when its window closed (see TableEditorState).
    WavetableEditor (UiContext&, int osc, bool startBlank, std::unique_ptr<TableEditorState> restored = {});
    ~WavetableEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;      // a click beside the card does not close this one
    bool keyPressed (const juce::KeyPress&) override;
    void visibilityChanged() override;
    void parentHierarchyChanged() override;                 // (opened again with a new window, before it was on screen)
    void lookAndFeelChanged() override      { colourTextBox (nameBox, juce::Colours::transparentBlack, juce::Colours::transparentBlack); }

private:
    class WaveView;
    class BarView;
    class FrameStrip;
    class Builder;
    using Step = TableEditorState::Step;

    void patchChanged() override;
    void tick() override;

    // every change to the draft goes through one of these
    template <typename Fn> void change (Fn&& fn);           // a whole operation: one step back
    void beginStroke();                                     // the pen goes down ...
    void strokeChanged();                                   // ... and moves
    void selectFrame (int index);
    void stepBack();
    void stepForward();
    void remember (Step&& before);
    void refresh();
    void listenAgain();

    void apply();
    void saveFile();
    void cancel();
    void showMorphMenu();
    void finish()                                           { finished = true; close(); }
    void soundChangedUnderneath();
    bool isDirty() const                                    { return draft != original; }
    juce::String tableName() const;
    juce::String othersPlaying (const juce::String& name) const;

    UiContext& ctx;
    const int osc;
    juce::String tableAtOpen;                               // what the oscillator was playing when this opened
    TableDraft draft, original;
    int frame = 0;
    std::vector<Step> undoSteps, redoSteps;
    std::unique_ptr<Step> strokeStart;                      // the draft as it was when the pen went down, until the pen changes it

    bool previewDirty = true, confirmingDiscard = false, confirmingReplace = false, confirmingApply = false;
    bool finished = false;                                  // applied, thrown away, or had nothing to keep: closed for good
    juce::uint32 lastPreview = 0;
    std::unique_ptr<Builder> builder;

    std::unique_ptr<WaveView> wave;
    std::unique_ptr<BarView> bars;
    std::unique_ptr<FrameStrip> strip;
    juce::TextEditor nameBox;
    Segmented hear { { "THIS FRAME", "WHOLE TABLE" } };
    FlatButton undoButton, redoButton, closeButton;
    FlatButton shapeButtons[6], frameButtons[4];
    FlatButton duplicate { "DUPLICATE" }, remove { "DELETE" }, earlier, later, morph { "MORPH" };
    FlatButton saveButton { "SAVE AS FILE" }, cancelButton { "CANCEL" }, applyButton { "APPLY" };
};

} // namespace cnoidal
