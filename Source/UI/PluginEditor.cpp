// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "PluginEditor.h"
#include "Plugin/Settings.h"

namespace cnoidal
{

// Everything in the window. Laid out at kEditorWidth x kEditorHeight; the editor scales it.
class CnoidalEditor::Content : public juce::Component,
                               public juce::DragAndDropContainer,
                               public juce::FileDragAndDropTarget
{
public:
    static constexpr int kHeaderHeight = 64, kPlayTop = 684;    // the header, the page, the Play row

    Content (CnoidalProcessor& p, CnoidalEditor& e)
        : ctx (p), editor (e), header (ctx), synth (ctx), fx (ctx), matrix (ctx),
         #if CNOIDAL_ASSIST
          ask (ctx),
         #endif
          keys (ctx), browser (ctx), saveDialog (ctx)
    {
        setComponentID ("cnoidalRoot");
        setOpaque (true);

        // A click on anything that does not take typing (a fader, a toggle, empty space) gives the
        // keyboard to the page around it, or to the window: keys meant for the host (space to play)
        // reach it, and an open value box closes. Without this JUCE hands the keyboard to the first
        // text box near the click, the Author box on ROUTING.
        setWantsKeyboardFocus (true);
        for (juce::Component* page : { (juce::Component*) &synth, (juce::Component*) &fx, (juce::Component*) &matrix })
            page->setWantsKeyboardFocus (true);
       #if CNOIDAL_ASSIST
        ask.setWantsKeyboardFocus (true);
       #endif

        addAndMakeVisible (header);
        addAndMakeVisible (synth);
        addChildComponent (fx);
        addChildComponent (matrix);
       #if CNOIDAL_ASSIST
        addChildComponent (ask);
       #endif
        addAndMakeVisible (keys);
        addChildComponent (browser);
        addChildComponent (saveDialog);
        addChildComponent (about);
        addChildComponent (toast);

        ctx.showMessage = [this] (const juce::String& message) { toast.show (message); };
        ctx.openWavetableEditor = [this] (int osc, bool startBlank) { showWavetableEditor (osc, startBlank); };
        ctx.openSaveDialog = [this] (const juce::String& category) { showSaveDialog (true, category); };

        // one press of the mouse, anywhere in the window, is one step for undo
        addMouseListener (this, true);

        header.onTab = [this] (int i) { showTab (i); };
        header.onBrowse = [this] { showBrowser (! browser.isVisible()); };
        header.onSave = [this] { showSaveDialog (true); };
        header.onAbout = [this] { about.setVisible (true); about.toFront (true); about.grabKeyboardFocus(); };
        header.onScale = [this] (float scale)
        {
            editor.setSize (juce::roundToInt ((float) kEditorWidth * scale), juce::roundToInt ((float) kEditorHeight * scale));
            settings::setWindowScale (scale);           // a size picked from the menu is how new windows open from now on
        };
        header.onNightChart = [] (bool night)
        {
            // every window repaints: after the menu has gone
            juce::MessageManager::callAsync ([night] { CnoidalEditor::setNightChart (night); });
        };

        browser.onClose = [this] { showBrowser (false); };
        browser.onSave = [this] { showSaveDialog (true); };
        saveDialog.onClose = [this] { showSaveDialog (false); };
        about.onClose = [this] { about.setVisible (false); };

        setSize (kEditorWidth, kEditorHeight);
        showTab (juce::jlimit (0, CnoidalProcessor::kNumPages - 1, p.uiTab.load()));
        if (const juce::String notice = p.stateNotice(); notice.isNotEmpty())
            toast.show (notice);                        // (once the window has its size, so that it shows)

        // a drawing that was not applied when the last window closed is there again
        if (auto kept = p.takeKeptTableEditor())
        {
            const int osc = kept->osc;                  // (read first: C++ may hand `kept` over before reading the other arguments)
            showWavetableEditor (osc, false, std::move (kept));
        }
    }

    ~Content() override
    {
        if (pressed)                                    // closed with the button down: undo stops holding the step open
            ctx.proc.holdUndoGroup (false);
        if (keySource != nullptr)
            keySource->removeKeyListener (&keys_);
    }

    void mouseDown (const juce::MouseEvent&) override   { pressed = true; ctx.proc.holdUndoGroup (true); }
    void mouseUp (const juce::MouseEvent&) override     { pressed = false; ctx.proc.holdUndoGroup (false); }

    // As its own application there is no host to do the undoing, so the usual keys work on the
    // whole window. In a host they are the host's.
    void parentHierarchyChanged() override
    {
        if (ctx.proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone)
            return;
        auto* top = getTopLevelComponent();
        if (top == this || top == keySource.getComponent())
            return;
        if (keySource != nullptr)
            keySource->removeKeyListener (&keys_);
        keySource = top;
        if (top != nullptr)
            top->addKeyListener (&keys_);
    }

    // keys that get as far as the window while the wavetable editor is open are meant for it
    // (the on-screen keyboard takes the focus when it is clicked)
    bool keyPressed (const juce::KeyPress& key) override
    {
        return tableEditor != nullptr && tableEditor->isVisible() && tableEditor->keyPressed (key);
    }

    bool handleKey (const juce::KeyPress& key)
    {
        if (tableEditor != nullptr && tableEditor->isVisible())
            return tableEditor->keyPressed (key);

        if (key == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0))
        {
            ctx.undo();
            return true;
        }
        if (key == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)
             || key == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0))
        {
            ctx.redo();
            return true;
        }
        if (key == juce::KeyPress::escapeKey && ctx.proc.learningParam() >= 0)
        {
            ctx.proc.learnController (-1);
            return true;
        }
        return false;
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg);
    }

    void resized() override
    {
        const int w = getWidth(), h = getHeight();
        header.setBounds (0, 0, w, kHeaderHeight);
        const juce::Rectangle<int> page (0, kHeaderHeight, w, kPlayTop - kHeaderHeight);
        synth.setBounds (page);
        fx.setBounds (page);
        matrix.setBounds (page);
       #if CNOIDAL_ASSIST
        ask.setBounds (page);
       #endif
        keys.setBounds (0, kPlayTop, w, h - kPlayTop);
        browser.setBounds (0, kHeaderHeight, w, kPlayTop - kHeaderHeight);     // the Play row stays free, to try sounds out
        saveDialog.setBounds (getLocalBounds());
        about.setBounds (getLocalBounds());
        if (tableEditor != nullptr)
            tableEditor->setBounds (0, kHeaderHeight, w, kPlayTop - kHeaderHeight);     // the keyboard stays free, to try the wavetable out
    }

    void showTab (int index)
    {
        index = juce::jlimit (0, CnoidalProcessor::kNumPages - 1, index);
        synth.setVisible (index == 0);
        fx.setVisible (index == 1);
        matrix.setVisible (index == 2);
       #if CNOIDAL_ASSIST
        ask.setVisible (index == 3);
       #endif
        header.setTab (index);
        ctx.proc.uiTab.store (index);
        if (browser.isVisible())
            showBrowser (false);
        numberPlayRow();
    }

    void showBrowser (bool open)
    {
        browser.setVisible (open);
        header.setBrowserOpen (open);
        if (open)
        {
            browser.toFront (true);
            toast.toFront (false);                      // (a message the browser shows as it opens stays in front of it)
        }
        numberPlayRow();
    }

    // the Play row is the section after the page's own
    void numberPlayRow()
    {
        const int tab = synth.isVisible() ? 0 : (fx.isVisible() ? 1 : (matrix.isVisible() ? 2 : 3));
        const bool overlay = browser.isVisible() || (tableEditor != nullptr && tableEditor->isVisible());
        keys.setNumber (overlay ? 4 : (tab == 0 ? 5 : (tab == 1 ? 2 : (tab == 2 ? 6 : 5))));
    }

    void showSaveDialog (bool open, const juce::String& category = {})
    {
        if (open)
            saveDialog.suggestCategory (category);
        saveDialog.setVisible (open);
        if (open)
            saveDialog.toFront (false);
        else if (browser.isVisible())
            browser.toFront (true);
    }

    void showWavetableEditor (int osc, bool startBlank, std::unique_ptr<TableEditorState> restored = {})
    {
        if (browser.isVisible())
            showBrowser (false);
        closeWavetableEditor();

        tableEditor = std::make_unique<WavetableEditor> (ctx, osc, startBlank, std::move (restored));
        tableEditor->onClose = [this] { closeWavetableEditor(); };
        tableEditor->setBounds (0, kHeaderHeight, getWidth(), kPlayTop - kHeaderHeight);
        addAndMakeVisible (*tableEditor);
        toast.toFront (false);
        if (tableEditor->isShowing())                       // (else it takes the keyboard once the window is up)
            tableEditor->grabKeyboardFocus();
        numberPlayRow();
    }

    // The editor asks to be closed from inside one of its own buttons, so it is put aside and
    // deleted a moment later.
    void closeWavetableEditor()
    {
        if (tableEditor == nullptr)
            return;
        tableEditor->setVisible (false);
        closedEditors.push_back (std::move (tableEditor));
        numberPlayRow();
        juce::Component::SafePointer<Content> self (this);
        juce::MessageManager::callAsync ([self] { if (self != nullptr) self->closedEditors.clear(); });
    }

    // a modulation source was dropped (or let go of): stop highlighting the places it could go
    void dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&) override
    {
        ctx.draggedSource = 0;
    }

    // presets can be dropped anywhere on the window
    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        return files.size() == 1 && PresetManager::isPresetFile (files[0]);
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        if (files.isEmpty())
            return;
        const auto error = ctx.proc.loadPresetFile (juce::File (files[0]));
        if (error.isNotEmpty())
            toast.show (error);
    }

private:
    UiContext ctx;
    CnoidalEditor& editor;
    Header header;
    SynthPage synth;
    FxPage fx;
    MatrixPage matrix;
   #if CNOIDAL_ASSIST
    AskPage ask;
   #endif
    KeyboardStrip keys;
    PresetBrowser browser;
    SaveDialog saveDialog;
    AboutBox about;
    Toast toast;
    std::unique_ptr<WavetableEditor> tableEditor;
    std::vector<std::unique_ptr<WavetableEditor>> closedEditors;
    bool pressed = false;                               // the mouse button is down somewhere in the window

    struct Keys : public juce::KeyListener
    {
        explicit Keys (Content& c) : owner (c) {}
        bool keyPressed (const juce::KeyPress& key, juce::Component*) override   { return owner.handleKey (key); }
        Content& owner;
    };
    Keys keys_ { *this };
    juce::Component::SafePointer<juce::Component> keySource;
};

// =============================================================================================
namespace
{
    juce::Array<CnoidalEditor*>& openEditors()     // message thread only
    {
        static juce::Array<CnoidalEditor*> editors;
        return editors;
    }
}

CnoidalEditor::CnoidalEditor (CnoidalProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p)
{
    // The size the window was last left at. It is read before anything below resizes the window
    // (setting the resize limits does), because resized() writes the size back to the processor:
    // read afterwards, it was always the smallest size, and the saved one was lost.
    float scale = p.uiScale.load();
    scale = std::isfinite (scale) ? juce::jlimit (0.7f, 2.0f, scale) : 1.0f;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        // ... and no larger than the screen can show
        const auto screen = display->userBounds;
        const float fits = juce::jmin ((float) screen.getWidth() / (float) kEditorWidth, (float) screen.getHeight() / (float) kEditorHeight);
        scale = juce::jmax (0.7f, juce::jmin (scale, fits));
    }

    // The palette is shared by every window in the process; a new one follows the saved choice (it
    // may have been changed in another program), and the windows already open follow it too.
    if (settings::nightChart() != isNightPalette())
    {
        applyPalette (settings::nightChart());
        for (auto* e : openEditors())
            e->paletteChanged();
    }
    look.paletteChanged();
    openEditors().add (this);
    setLookAndFeel (&look);
    content = std::make_unique<Content> (p, *this);
    addAndMakeVisible (*content);
    tooltips = std::make_unique<juce::TooltipWindow> (content.get(), 700);

    setWantsKeyboardFocus (false);
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (kEditorWidth * 0.7f), juce::roundToInt (kEditorHeight * 0.7f), kEditorWidth * 2, kEditorHeight * 2);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) kEditorWidth / (double) kEditorHeight);

    setSize (juce::roundToInt ((float) kEditorWidth * scale), juce::roundToInt ((float) kEditorHeight * scale));
    built = true;                   // from here on a new size is the user's (or the host's) doing, and is remembered
}

CnoidalEditor::~CnoidalEditor()
{
    openEditors().removeFirstMatchingValue (this);
    tooltips.reset();
    content.reset();
    setLookAndFeel (nullptr);
}

void CnoidalEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
}

void CnoidalEditor::resized()
{
    if (content == nullptr)
        return;
    const float scale = juce::jmax (0.1f, (float) getWidth() / (float) kEditorWidth);
    content->setTransform (juce::AffineTransform::scale (scale));
    content->setBounds (0, 0, kEditorWidth, kEditorHeight);
    if (built)
        proc.uiScale.store (scale);
}

// Every window is repainted where it is: an open wavetable drawing, a half-typed name, a search
// or a MIDI learn under way stay as they were (they used to be lost with a rebuilt window).
void CnoidalEditor::setNightChart (bool night)
{
    settings::setNightChart (night);
    if (night == isNightPalette())
        return;
    applyPalette (night);
    for (auto* e : openEditors())
        e->paletteChanged();
}

void CnoidalEditor::paletteChanged()
{
    look.paletteChanged();
    sendLookAndFeelChange();        // each part that keeps colours of its own sets them again (lookAndFeelChanged)
    repaint();
}

void CnoidalEditor::showTab (int index)         { content->showTab (index); }
void CnoidalEditor::showBrowser (bool open)     { content->showBrowser (open); }
void CnoidalEditor::showSaveDialog (bool open, const juce::String& category)   { content->showSaveDialog (open, category); }
void CnoidalEditor::showWavetableEditor (int osc, bool startBlank)   { content->showWavetableEditor (osc, startBlank); }

juce::AudioProcessorEditor* createCnoidalEditor (CnoidalProcessor& p)
{
    return new CnoidalEditor (p);
}

} // namespace cnoidal
