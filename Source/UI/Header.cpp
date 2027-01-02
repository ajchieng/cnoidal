// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Header.h"

#include "Plugin/Controllers.h"
#include "Plugin/Library.h"
#include "Plugin/SafeFile.h"
#include "Plugin/SafeJson.h"
#include "Plugin/Settings.h"

#include <set>

namespace cnoidal
{

namespace
{
    juce::String tildePath (const juce::File& f)
    {
        const juce::String home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        const juce::String path = f.getFullPathName();
        return path.startsWith (home) ? "~" + path.substring (home.length()) : path;
    }

    // Whether a link in the presets folder leads to a preset: the one kind of link that
    // PresetManager::save writes through (it refuses any other, a link to nothing included). The
    // Save dialog says beforehand what SAVE will do, so this has to be that rule.
    bool leadsToPreset (const juce::File& link)
    {
        juce::var there;
        return parseJsonFile (link, there, kMaxPresetBytes).wasOk() && there.isObject()
            && (there.hasProperty ("cnoidal") || there.hasProperty ("soliton"));
    }

    void styleBox (juce::TextEditor& box, float fontHeight = 13.0f)
    {
        box.setFont (uiFont (fontHeight));
        box.setIndents (8, 6);
        box.setSelectAllWhenFocused (true);
    }

    juce::String oscSummary (UiContext& ctx, int osc)
    {
        using namespace cno;
        const int type = juce::roundToInt (ctx.value (oscParam (osc, OscP::Type)));
        const auto& src = ctx.patch().osc[osc];
        const juce::String reference = type == OscType::Wavetable ? src.table : src.sample;
        juce::String name = reference.fromFirstOccurrenceOf (":", false, false);
        if (reference.startsWith ("file:") || reference.startsWith ("sample:"))
            name = name.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false).upToLastOccurrenceOf (".", false, true);
        static const char* const kinds[] = { "Wavetable", "Sample", "Granular" };
        return juce::String (kinds[juce::jlimit (0, 2, type)]) + juce::String::fromUTF8 ("  \xc2\xb7  ") + name;
    }
}

// =============================================================================================
Header::Header (UiContext& c)
    : ctx (c), master (c, cno::pid::MasterVolume, "MASTER")
{
    tabs.underline = true;
    tabs.packed = true;
    tabs.gap = 20.0f;
    tabs.onSelect = [this] (int i) { if (onTab) onTab (i); };
    tabs.setComponentID ("pageTabs");
    tabs.setTitle ("Page");
    addAndMakeVisible (tabs);

    for (auto* b : { &previous, &next, &name, &menu, &undo, &redo })
        b->filled = false;
    undo.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::undo (g, a.withSizeKeepingCentre (16.0f, 14.0f), colour, false); };
    redo.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::undo (g, a.withSizeKeepingCentre (16.0f, 14.0f), colour, true); };
    undo.onClick = [this] { ctx.undo(); };
    redo.onClick = [this] { ctx.redo(); };
    undo.setComponentID ("undo");               // (the ids are for the tools: these two have no text to find them by)
    redo.setComponentID ("redo");
    previous.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 12.0f), 0, colour, 1.5f); };
    next.drawIcon     = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 12.0f), 1, colour, 1.5f); };
    menu.drawIcon     = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::dots (g, a.withSizeKeepingCentre (16.0f, 16.0f), colour); };
    previous.setTooltip ("Previous preset");
    next.setTooltip ("Next preset");
    menu.setTooltip ("More");
    // names for screen readers, for the buttons that show an icon rather than a word
    previous.setTitle ("Previous preset");
    next.setTitle ("Next preset");
    menu.setTitle ("More");
    name.setTitle ("Browse presets");
    undo.setTitle ("Undo");
    redo.setTitle ("Redo");
    save.setTooltip ("Save this sound as a preset");
    name.setTooltip ("Browse presets");

    // the preset box: "Nº 021  Wobble Bass ............ BASS"
    name.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
    {
        auto r = a.reduced (10.0f, 0.0f);
        if (presetNumber.isNotEmpty())
        {
            const float w = juce::GlyphArrangement::getStringWidth (monoFont (10.0f), presetNumber) + 2.0f;
            drawValue (g, presetNumber, r.removeFromLeft (w), col::slate, juce::Justification::centredLeft, 10.0f);
            r.removeFromLeft (10.0f);
        }
        if (presetCategory.isNotEmpty())
        {
            const float w = juce::jmin (r.getWidth() * 0.4f, juce::GlyphArrangement::getStringWidth (uiFont (10.0f, Weight::Medium, 0.09f), presetCategory.toUpperCase()) + 2.0f);
            drawLabel (g, presetCategory, r.removeFromRight (w), col::slate, juce::Justification::centredRight);
            r.removeFromRight (10.0f);
        }
        const auto f = uiFont (16.0f, Weight::SemiBold);
        const float nameWidth = juce::jmin (r.getWidth() - (modified ? 10.0f : 0.0f), juce::GlyphArrangement::getStringWidth (f, presetName) + 1.0f);
        g.setColour (col::ink);
        g.setFont (f);
        g.drawText (presetName, r.withWidth (nameWidth), juce::Justification::centredLeft, true);
        if (modified)
        {
            g.setColour (col::buoy);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ r.getX() + nameWidth + 7.0f, r.getCentreY() - 3.0f }));
        }
    };

    const auto step = [this] (int direction)
    {
        juce::Component::SafePointer<Header> self (this);
        ctx.proc.stepPresetSoon (direction, [self] (const juce::String& error)
        {
            if (self != nullptr && error.isNotEmpty() && self->ctx.showMessage)
                self->ctx.showMessage (error);              // (the next press goes on past it)
        });
    };
    previous.onClick = [step] { step (-1); };
    next.onClick = [step] { step (1); };
    name.onClick = [this] { if (onBrowse) onBrowse(); };
    save.onClick = [this] { if (onSave) onSave(); };
    menu.onClick = [this] { showMenu(); };

    // A / B: two sounds to compare
    for (auto* side : { &sideA, &sideB })
    {
        side->textHeight = 11.0f;
        side->onMenu = [this] { showCompareMenu(); };
    }
    sideA.setComponentID ("compareA");
    sideB.setComponentID ("compareB");
    sideA.onClick = [this] { if (ctx.proc.compareSlot() != 0 && ! ctx.proc.switchCompare() && ctx.showMessage) ctx.showMessage ("Sound A could not be put back"); };
    sideB.onClick = [this] { if (ctx.proc.compareSlot() != 1 && ! ctx.proc.switchCompare() && ctx.showMessage) ctx.showMessage ("Sound B could not be put back"); };

    for (auto* b : { &previous, &next, &name, &save, &menu, &undo, &redo })
        addAndMakeVisible (*b);
    addAndMakeVisible (sideA);
    addAndMakeVisible (sideB);
    addAndMakeVisible (master);

    ctx.addListener (this);
    patchChanged();
    updateHistoryButtons();
}

void Header::updateCompareButtons()
{
    const int slot = ctx.proc.compareSlot();
    const bool other = ctx.proc.hasOtherSound();
    compareSeen = slot;
    sideA.primary = slot == 0;
    sideB.primary = slot == 1;
    const juce::String otherName = ctx.proc.otherSoundName();
    for (int s = 0; s < 2; ++s)
    {
        auto& b = s == 0 ? sideA : sideB;
        const juce::String letter = CnoidalProcessor::compareName (s);
        if (s == slot)
            b.setTooltip ("Sound " + letter + ", playing. Right-click to copy it to the other side.");
        else if (other)
            b.setTooltip ("Switch to sound " + letter + ": " + otherName);
        else
            b.setTooltip ("Switch to sound " + letter + ", a copy of this one to change and compare");
        b.setTitle ("Sound " + letter + (s == slot ? ", playing" : ""));
        b.setToggleState (s == slot, juce::dontSendNotification);
        b.repaint();
    }
}

void Header::showCompareMenu()
{
    const int slot = ctx.proc.compareSlot();
    juce::PopupMenu m;
    juce::Component::SafePointer<Header> self (this);
    m.addItem ("Copy " + CnoidalProcessor::compareName (slot) + " to " + CnoidalProcessor::compareName (1 - slot),
               [self] { if (self != nullptr) self->ctx.proc.copyToOtherSide(); });
    m.addItem ("Switch to " + CnoidalProcessor::compareName (1 - slot), [self] { if (self != nullptr) self->ctx.proc.switchCompare(); });
    m.showMenuAsync (menuOptions (slot == 0 ? &sideA : &sideB));
}

Header::~Header()
{
    ctx.removeListener (this);
}

void Header::resized()
{
    tabs.setBounds (208, 18, 250, 25);

    presetBox = { 476, 14, 340, 36 };
    previous.setBounds (presetBox.getX() + 1, presetBox.getY() + 1, 32, 34);
    next.setBounds (presetBox.getRight() - 33, presetBox.getY() + 1, 32, 34);
    name.setBounds (presetBox.getX() + 33, presetBox.getY() + 1, presetBox.getWidth() - 66, 34);

    save.setBounds (832, 19, 50, 26);
    sideA.setBounds (890, 19, 24, 26);
    sideB.setBounds (913, 19, 24, 26);
    undo.setBounds (946, 18, 28, 28);
    redo.setBounds (974, 18, 28, 28);
    menu.setBounds (1004, 18, 28, 28);
    master.setBounds (getWidth() - 24 - 110, 18, 110, Fader::kLineHeight);
}

void Header::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (col::ink);
    g.fillRect (b.withTop (b.getBottom() - 1.5f));

    icon::logo (g, juce::Rectangle<float> (24.0f, 22.0f, 56.0f, 20.0f), col::ink, 2.0f);
    g.setColour (col::ink);
    g.setFont (monoFont (20.0f, Weight::SemiBold, -0.01f));
    g.drawText (juce::String (CNOIDAL_PRODUCT_NAME).toLowerCase(), juce::Rectangle<float> (90.0f, 0.0f, 110.0f, b.getHeight()), juce::Justification::centredLeft, false);

    // the preset box
    const auto box = presetBox.toFloat();
    const bool open = browserOpen;
    g.setColour (open ? col::buoy : col::ink);
    g.drawRect (box, open ? 1.5f : 1.0f);
    g.setColour (col::rule (0.2f));
    g.fillRect ((float) name.getX(), box.getY() + 1.0f, 1.0f, box.getHeight() - 2.0f);
    g.fillRect ((float) name.getRight() - 1.0f, box.getY() + 1.0f, 1.0f, box.getHeight() - 2.0f);

    // what the engine is doing
    const float x = (float) master.getX() - 90.0f;
    const auto line = [&] (const char* label, const juce::String& value, float y)
    {
        drawLabel (g, label, juce::Rectangle<float> (x, y, 42.0f, 14.0f), col::slate);
        drawValue (g, value, juce::Rectangle<float> (x + 42.0f, y, 40.0f, 14.0f), col::ink, juce::Justification::centredLeft);
    };
    line ("Voices", juce::String (juce::jmax (0, voices)), 15.0f);
    line ("CPU", juce::String (juce::jmax (0, cpu)) + " %", 34.0f);
}

void Header::patchChanged()
{
    presetName = ctx.patch().name;
    presetCategory = ctx.patch().category;
    modified = ctx.proc.isModified();

    // Nº: the place in the factory list, or "U 003" among the user's own
    presetNumber = {};
    const int index = ctx.proc.currentPresetIndex();
    const auto& list = ctx.proc.presets.presets();
    if (juce::isPositiveAndBelow (index, list.size()))
    {
        int n = 0;
        for (int i = 0; i <= index; ++i)
            if (list.getReference (i).factory == list.getReference (index).factory)
                ++n;
        presetNumber = (list.getReference (index).factory ? juce::String::fromUTF8 ("N\xc2\xba ") : juce::String ("U "))
                     + juce::String (n).paddedLeft ('0', 3);
        presetCategory = list.getReference (index).category;
    }
    name.repaint();
    updateCompareButtons();
}

void Header::tick()
{
    const int v = ctx.display().activeVoices.load (std::memory_order_relaxed);
    const int load = juce::roundToInt (ctx.proc.cpuLoad.load (std::memory_order_relaxed) * 100.0f);
    if (v != voices || load != cpu)
    {
        voices = v;
        cpu = load;
        repaint (master.getX() - 92, 0, 92, getHeight());
    }

    const bool m = ctx.proc.isModified();
    if (m != modified)
    {
        modified = m;
        name.repaint();
    }

    if (ctx.proc.historyVersion() != historySeen)
    {
        updateHistoryButtons();
        updateCompareButtons();
    }
    else if (ctx.proc.compareSlot() != compareSeen)
        updateCompareButtons();
}

void Header::updateHistoryButtons()
{
    historySeen = ctx.proc.historyVersion();
    const juce::String back = ctx.proc.undoName(), forward = ctx.proc.redoName();
    undo.setEnabled (back.isNotEmpty());
    redo.setEnabled (forward.isNotEmpty());
    undo.setTooltip (back.isNotEmpty() ? "Undo: " + back : juce::String ("Nothing to undo"));
    redo.setTooltip (forward.isNotEmpty() ? "Redo: " + forward : juce::String ("Nothing to redo"));
    undo.repaint();
    redo.repaint();
}

void Header::showMenu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<Header> self (this);

    m.addItem ("New sound", [self] { if (self != nullptr) self->ctx.proc.initPatch(); });
    m.addItem ("Save preset...", [self] { if (self != nullptr && self->onSave) self->onSave(); });
    {
        const int slot = ctx.proc.compareSlot();
        m.addItem ("Copy " + CnoidalProcessor::compareName (slot) + " to " + CnoidalProcessor::compareName (1 - slot),
                   [self] { if (self != nullptr) self->ctx.proc.copyToOtherSide(); });
    }
    m.addSeparator();
    {
        const juce::String back = ctx.proc.undoName(), forward = ctx.proc.redoName();
        m.addItem (back.isNotEmpty() ? "Undo " + back : juce::String ("Undo"), back.isNotEmpty(), false, [self] { if (self != nullptr) self->ctx.undo(); });
        m.addItem (forward.isNotEmpty() ? "Redo " + forward : juce::String ("Redo"), forward.isNotEmpty(), false, [self] { if (self != nullptr) self->ctx.redo(); });
    }
    m.addSeparator();
    m.addItem ("Import preset...", [self] { if (self != nullptr) self->importPreset(); });
    m.addItem ("Export preset...", [self] { if (self != nullptr) self->exportPreset(); });
    m.addItem ("Open preset folder", []
    {
        const auto folder = Library::presetDir();
        if (folder.createDirectory().wasOk())
            folder.revealToUser();
    });
    m.addSeparator();

    juce::PopupMenu sizes;
    const float current = ctx.proc.uiScale.load();
    for (float scale : { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f, 2.0f })
        sizes.addItem (juce::String (juce::roundToInt (scale * 100.0f)) + "%", true, std::abs (scale - current) < 0.03f,
                       [self, scale] { if (self != nullptr && self->onScale) self->onScale (scale); });
    m.addSubMenu ("Window size", sizes);
    m.addItem ("Night chart", true, isNightPalette(), [self] { if (self != nullptr && self->onNightChart) self->onNightChart (! isNightPalette()); });

    // what has been taught with "Learn MIDI controller"
    {
        auto& map = ControllerMap::shared();
        juce::PopupMenu controllers;
        const int learning = ctx.proc.learningParam();
        if (learning >= 0)
        {
            controllers.addItem ("Stop learning (" + toJuce (cno::paramInfo (learning).name) + ")", [self] { if (self != nullptr) self->ctx.proc.learnController (-1); });
            controllers.addSeparator();
        }
        int assigned = 0;
        for (int number = 0; number < 128; ++number)
        {
            const int param = map.paramFor (number);
            if (! juce::isPositiveAndBelow (param, cno::kNumParams))
                continue;
            ++assigned;
            juce::PopupMenu one;
            one.addItem ("Forget", [param] { ControllerMap::shared().forget (param); });
            controllers.addSubMenu ("Controller " + juce::String (number) + " moves " + toJuce (cno::paramInfo (param).name), one);
        }
        if (assigned == 0)
            controllers.addItem ("None yet: right-click a control and choose Learn MIDI controller", false, false, [] {});
        else
        {
            controllers.addSeparator();
            controllers.addItem ("Forget all", [self]
            {
                ControllerMap::shared().forgetAll();
                if (self != nullptr && self->ctx.showMessage)
                    self->ctx.showMessage ("All MIDI controller assignments were removed");
            });
        }
        m.addSubMenu ("MIDI controllers", controllers);
    }
    m.addItem ("Stop all notes", [self] { if (self != nullptr) self->ctx.proc.panic(); });
    m.addSeparator();
    m.addItem ("User manual", [self]
    {
        const juce::File page = settings::manualPage();
        if (! (page.existsAsFile() && page.startAsProcess()) && self != nullptr && self->ctx.showMessage)
            self->ctx.showMessage ("Could not open the manual");
    });
    m.addItem ("Licences", [self]
    {
        const juce::File page = settings::licencesPage();
        if (! (page.existsAsFile() && page.startAsProcess()) && self != nullptr && self->ctx.showMessage)
            self->ctx.showMessage ("Could not open the licences");
    });
    m.addItem ("About " + juce::String (CNOIDAL_PRODUCT_NAME), [self] { if (self != nullptr && self->onAbout) self->onAbout(); });

    m.showMenuAsync (menuOptions (&menu));
}

void Header::importPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Import a preset", juce::File::getSpecialLocation (juce::File::userHomeDirectory),
                                                   "*" + PresetManager::fileExtension() + ";*" + PresetManager::oldFileExtension());
    juce::Component::SafePointer<Header> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [self] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (self == nullptr || ! file.existsAsFile())
                                  return;
                              const auto error = self->ctx.proc.loadPresetFile (file);
                              if (error.isNotEmpty() && self->ctx.showMessage)
                                  self->ctx.showMessage (error);
                          });
}

void Header::exportPreset()
{
    const auto suggestion = juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                .getChildFile (PresetManager::legalName (ctx.patch().name) + PresetManager::fileExtension());
    chooser = std::make_unique<juce::FileChooser> ("Export this sound", suggestion, "*" + PresetManager::fileExtension());
    juce::Component::SafePointer<Header> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [self] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (self == nullptr || file == juce::File())
                                  return;
                              file = file.withFileExtension (PresetManager::fileExtension());
                              const bool ok = replaceFileSafely (file, juce::JSON::toString (self->ctx.proc.stateToVar (false), false));
                              if (self->ctx.showMessage)
                                  self->ctx.showMessage (ok ? "Exported " + file.getFileName() : "Could not write " + file.getFullPathName());
                          });
}

// =============================================================================================
Overlay::Overlay()
{
    setWantsKeyboardFocus (true);
}

void Overlay::paint (juce::Graphics& g)
{
    g.fillAll (col::paper.withAlpha (scrim));
}

void Overlay::mouseDown (const juce::MouseEvent& e)
{
    if (! card.contains (e.getPosition()))
        close();
}

bool Overlay::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }
    return false;
}

// A sheet of chart paper with an ink frame and a hard shadow, titled like a section.
void Overlay::paintCard (juce::Graphics& g, const juce::String& number, const juce::String& title) const
{
    const auto c = card.toFloat();
    g.setColour (col::ink.withAlpha (0.14f));
    g.fillRect (c.translated (6.0f, 6.0f));
    g.setColour (col::paper);
    g.fillRect (c);
    g.setColour (col::ink);
    g.drawRect (c, 1.5f);
    if (title.isNotEmpty())
    {
        drawHeading (g, number, title, juce::Rectangle<float> (c.getX() + 24.0f, c.getY() + 12.0f, c.getWidth() - 48.0f, 24.0f));
        g.setColour (col::rule (0.2f));
        g.fillRect (c.getX() + 24.0f, c.getY() + 39.0f, c.getWidth() - 48.0f, 1.0f);
    }
}

// =============================================================================================
struct PresetBrowser::List : public juce::ListBox, public juce::ListBoxModel
{
    // The list is its own model, and the model half of this object does not exist yet while the
    // ListBox half is being built: handing `this` to the ListBox constructor made it read the
    // model's memory before anything had been put there. So the model is set once both exist, and
    // taken away again before either goes.
    List() : juce::ListBox ({}, nullptr)
    {
        setModel (this);
        setRowHeight (30);
        setOutlineThickness (0);
        getViewport()->setScrollBarThickness (8);       // as it has always been drawn (it took JUCE's own width, being made before it is
                                                        // in the window): fixed, so that a change of palette does not widen it
        setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    }

    ~List() override            { setModel (nullptr); }

    int getNumRows() override   { return count ? count() : 0; }

    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (paintRow && row >= 0 && row < getNumRows())
            paintRow (row, g, width, height, selected);
    }

    // JUCE's list selects a row on a press of any button. A right-click (or Ctrl-click) is not
    // taken for a choice here: it loaded the sound under it, and on the sound already loaded it
    // loaded it again, throwing away what had been changed. The row lit before stays lit.
    void selectedRowsChanged (int row) override
    {
        if (quiet || row < 0)
            return;
        if (pressedForMenu())
        {
            quiet = true;
            if (settled >= 0) selectRow (settled, true); else deselectAllRows();
            quiet = false;
            return;
        }
        settled = row;
        changedAtClick = juce::Desktop::getInstance().getMouseButtonClickCounter();
        if (onSelect) onSelect (row);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent& e) override
    {
        // Clicking the row that is already selected loads it again: one that this click did not
        // choose. (Which click chose it is kept, not just that something did: a row chosen by an
        // arrow key counted as chosen by the next click, and the first click on it did nothing.)
        const bool changedByThisClick = changedAtClick == juce::Desktop::getInstance().getMouseButtonClickCounter();
        if (! changedByThisClick && ! e.mods.isPopupMenu() && onSelect)
            onSelect (row);
        changedAtClick = -1;
    }

    juce::String getNameForRow (int row) override
    {
        return nameOf && row >= 0 && row < getNumRows() ? nameOf (row) : juce::ListBoxModel::getNameForRow (row);
    }

    void listBoxItemDoubleClicked (int row, const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onDoubleClick) onDoubleClick (row); }
    void returnKeyPressed (int row) override                                    { if (onDoubleClick) onDoubleClick (row); }

    void selectQuietly (int row)
    {
        quiet = true;
        settled = row;
        if (row >= 0) selectRow (row); else deselectAllRows();
        quiet = false;
    }

    // whether the row is being selected by a press of the right button (or with Ctrl, on a Mac)
    static bool pressedForMenu()
    {
        for (const auto& source : juce::Desktop::getInstance().getMouseSources())
            if (source.isDragging() && source.getCurrentModifiers().isPopupMenu())
                return true;
        return false;
    }

    std::function<int()> count;
    std::function<juce::String (int)> nameOf;          // what a screen reader says for a row
    std::function<void (int, juce::Graphics&, int, int, bool)> paintRow;
    std::function<void (int)> onSelect, onDoubleClick;
    bool quiet = false;
    int changedAtClick = -1;                            // the press of the mouse (by the desktop's count of them) during which the row last changed
    int settled = -1;                                   // the row chosen last (not by a right-click)
};

namespace
{
    constexpr int kShapePoints = 96;

    // by PresetBrowser::shapeKey; used on the message thread only
    std::map<juce::String, std::vector<float>>& shapeCache()
    {
        static std::map<juce::String, std::vector<float>> cache;
        return cache;
    }

    // The frame of `numFrames` that oscillator A's position puts it on.
    int frameAt (const float* values, int numFrames)
    {
        using namespace cno;
        const auto& info = paramInfo (oscParam (0, OscP::Pos));
        const float pos = juce::jlimit (0.0f, 1.0f, (values[oscParam (0, OscP::Pos)] - info.min) / juce::jmax (1.0e-6f, info.max - info.min));
        return juce::roundToInt (pos * (float) (numFrames - 1));
    }

    // `points` values across one frame, scaled to a peak of 1.
    std::vector<float> traced (const float* frame, int points)
    {
        std::vector<float> shape ((size_t) points);
        float peak = 1.0e-6f;
        for (int i = 0; i < points; ++i)
        {
            shape[(size_t) i] = frame[(size_t) (i * cno::Wavetable::kFrameSize / points)];
            peak = juce::jmax (peak, std::abs (shape[(size_t) i]));
        }
        for (auto& v : shape)
            v /= peak;
        return shape;
    }
}

std::vector<float> oscShape (const Patch& patch, const float* values, int points)
{
    using namespace cno;
    if (juce::roundToInt (values[oscParam (0, OscP::Type)]) != OscType::Wavetable)
        return {};

    const juce::String reference = patch.osc[0].table, name = reference.fromFirstOccurrenceOf (":", false, false);

    // A factory table's frame is made alone from its definition: building the whole table for
    // the picture took far longer, and held the library's lock (which loading a sound needs) the
    // while. A user's table is already in the patch.
    std::vector<float> made;
    const float* frame = nullptr;
    if (reference.startsWith ("factory:"))
    {
        const int index = findFactoryTable (name.toStdString());
        made.resize ((size_t) Wavetable::kFrameSize);
        if (index < 0 || ! renderFactoryFrame (index, frameAt (values, juce::jmin (factoryTableInfo (index).frames, Wavetable::kMaxFrames)), made.data()))
            return {};
        frame = made.data();
    }
    else if (auto it = patch.userTables.find (name); it != patch.userTables.end() && it->second != nullptr && it->second->numFrames() >= 1)
        frame = it->second->sourceFrame (frameAt (values, it->second->numFrames()));
    if (frame == nullptr)
        return {};
    return traced (frame, points);
}

std::vector<float> presetShape (const juce::var& data, int points)
{
    using namespace cno;
    // Read as a sound is, but for the tables that travel with it: fromVar unpacks and builds each
    // one an oscillator plays (most of a second for a sound with three large ones, and the browser
    // asks for every user sound it lists), where the picture needs one frame of one of them.
    auto* root = data.getDynamicObject();
    if (root == nullptr)
        return {};
    juce::DynamicObject::Ptr withoutTables (new juce::DynamicObject (*root));     // (its strings are shared, not copied)
    withoutTables->removeProperty ("tables");

    Patch patch;
    std::vector<float> values ((size_t) kNumParams);
    juce::String error;
    if (! Patch::fromVar (juce::var (withoutTables.get()), patch, values.data(), error))
        return {};
    const juce::String reference = patch.osc[0].table;
    if (! reference.startsWith ("user:") || juce::roundToInt (values[(size_t) oscParam (0, OscP::Type)]) != OscType::Wavetable)
        return oscShape (patch, values.data(), points);         // (a factory table's frame is made alone)

    std::vector<float> frame ((size_t) Wavetable::kFrameSize);
    if (! Patch::tableFrame (data, reference.fromFirstOccurrenceOf (":", false, false), [&] (int numFrames) { return frameAt (values.data(), numFrames); },
                             frame.data()))
        return {};
    return traced (frame.data(), points);
}

namespace
{
    // "LFO 1 on position and cutoff": the source that drives the most
    juce::String routeSummary (UiContext& ctx)
    {
        const auto& m = ctx.patch().matrix;
        if (m.count == 0)
            return "None";

        int best = 0, bestCount = 0;
        for (int s = 1; s < cno::ModSrc::Count; ++s)
        {
            int n = 0;
            for (int i = 0; i < m.count; ++i)
                if (m.c[i].source == s && juce::isPositiveAndBelow ((int) m.c[i].dest, cno::kNumParams)) ++n;
            if (n > bestCount) { best = s; bestCount = n; }
        }
        if (best == 0)
            return juce::String (m.count);

        juce::StringArray targets;
        for (int i = 0; i < m.count; ++i)
            if (m.c[i].source == best && juce::isPositiveAndBelow ((int) m.c[i].dest, cno::kNumParams))
            {
                const auto& info = cno::paramInfo (m.c[i].dest);
                juce::String name = toJuce (info.name);
                const juce::String group = toJuce (info.group);
                if (name.startsWith (group + " ")) name = name.substring (group.length() + 1);
                targets.addIfNotAlreadyThere (name.toLowerCase());
            }
        juce::String list = targets[0];
        for (int i = 1; i < targets.size(); ++i)
            list += (i == targets.size() - 1 ? " and " : ", ") + targets[i];

        const juce::String who = best >= cno::ModSrc::Macro1 && best < cno::ModSrc::Macro1 + cno::kNumMacros ? ctx.patch().macroName[best - cno::ModSrc::Macro1]
                                                                                          : juce::String (cno::modSourceName (best));
        return juce::String (m.count) + juce::String::fromUTF8 (" \xc2\xb7 ") + who + " on " + list;
    }
}

juce::String PresetBrowser::shapeKey (const PresetInfo& p)
{
    // a user preset saved again (or changed outside) is drawn again; one that is not is not read again
    return p.factory ? "f:" + p.category + "/" + p.name
                     : "u:" + p.category + "/" + p.name + "@" + juce::String (p.modified.toMilliseconds());
}

const std::vector<float>* PresetBrowser::shapeFor (int presetIndex)
{
    const auto& all = ctx.proc.presets.presets();
    if (! juce::isPositiveAndBelow (presetIndex, all.size()))
        return nullptr;

    // a factory sound's picture comes with the bank's index
    if (const auto& listed = all.getReference (presetIndex); listed.factory)
        return listed.shape.empty() ? nullptr : &listed.shape;

    const PresetInfo info = all.getReference (presetIndex);
    const juce::String key = shapeKey (info);
    if (auto it = shapeCache().find (key); it != shapeCache().end())
        return &it->second;
    if (! shapesPending.insert (key).second)
        return nullptr;
    getProperties().set ("shapesPending", (int) shapesPending.size());     // (for the tools)

    juce::Component::SafePointer<PresetBrowser> self (this);
    const PresetManager* manager = &ctx.proc.presets;
    shapePool.addJob ([self, manager, info, key]
    {
        juce::String error;
        const juce::var data = manager->load (info, error);
        auto shape = error.isEmpty() ? presetShape (data, kShapePoints) : std::vector<float>();

        juce::MessageManager::callAsync ([self, key, result = std::move (shape)]() mutable
        {
            if (self == nullptr) return;
            shapeCache()[key] = std::move (result);
            self->shapesPending.erase (key);
            self->getProperties().set ("shapesPending", (int) self->shapesPending.size());
            self->presetList->repaint();
        });
    });
    return nullptr;
}

void PresetBrowser::drawShape (juce::Graphics& g, const std::vector<float>& shape, juce::Rectangle<float> area, juce::Colour colour, float thickness)
{
    if (shape.size() < 2)
        return;
    juce::Path p;
    for (size_t i = 0; i < shape.size(); ++i)
    {
        const float x = area.getX() + area.getWidth() * (float) i / (float) (shape.size() - 1);
        const float y = area.getCentreY() - shape[i] * area.getHeight() * 0.5f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::String PresetBrowser::number (int presetIndex) const
{
    const auto& all = ctx.proc.presets.presets();
    if (! juce::isPositiveAndBelow (presetIndex, all.size()))
        return {};
    const bool factory = all.getReference (presetIndex).factory;
    int n = ordinals[presetIndex];
    if (ordinals.size() != all.size())                 // (not built yet for this list)
    {
        n = 0;
        for (int i = 0; i <= presetIndex; ++i)
            if (all.getReference (i).factory == factory)
                ++n;
    }
    return (factory ? juce::String::fromUTF8 ("N\xc2\xba ") : juce::String ("U ")) + juce::String (n).paddedLeft ('0', 3);
}

PresetBrowser::PresetBrowser (UiContext& c) : ctx (c)
{
    setComponentID ("presetBrowser");
    categoryList = std::make_unique<List>();
    presetList = std::make_unique<List>();
    categoryList->setComponentID ("presetCategories");
    presetList->setComponentID ("presetList");

    categoryList->count = [this] { return categories.size(); };
    categoryList->nameOf = [this] (int row) { return categories[row] + ", " + juce::String (counts[row]) + (counts[row] == 1 ? " sound" : " sounds"); };
    categoryList->setTitle ("Categories");
    categoryList->paintRow = [this] (int row, juce::Graphics& g, int w, int h, bool selected)
    {
        const juce::Rectangle<float> r (0.0f, 1.0f, (float) w, (float) h - 2.0f);
        if (rowKind (row) == Row::heading)
        {
            g.setColour (col::rule (0.2f));
            g.fillRect (0.0f, r.getBottom() - 1.0f, r.getWidth(), 1.0f);
            drawLabel (g, categories[row], r.withTrimmedLeft (4.0f).withTrimmedBottom (3.0f), col::slate, juce::Justification::bottomLeft);
            return;
        }
        if (selected)
        {
            g.setColour (col::ink.withAlpha (0.06f));
            g.fillRect (r);
            g.setColour (col::buoy);
            g.fillRect (5.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
        }
        g.setColour (col::ink);
        g.setFont (uiFont (13.0f, selected ? Weight::SemiBold : Weight::Medium));
        g.drawText (categories[row], r.withTrimmedLeft (18.0f).withTrimmedRight (40.0f), juce::Justification::centredLeft, true);
        drawValue (g, juce::String (counts[row]), r.withTrimmedRight (8.0f), col::slate, juce::Justification::centredRight, 10.0f);
    };
    categoryList->onSelect = [this] (int row)
    {
        if (rowKind (row) == Row::heading)             // a heading is not a place to go
        {
            categoryList->selectQuietly (category);
            return;
        }
        category = row;
        applyFilter();
    };

    presetList->count = [this] { return shownPresets.size(); };
    presetList->nameOf = [this] (int row)
    {
        const auto& all = ctx.proc.presets.presets();
        const int index = shownPresets[row];
        if (! juce::isPositiveAndBelow (index, all.size()))
            return juce::String();
        const auto& p = all.getReference (index);
        return p.name + ", " + p.category + (p.factory ? juce::String() : juce::String (", user sound")) + ", " + number (index);
    };
    presetList->setTitle ("Sounds");
    presetList->paintRow = [this] (int row, juce::Graphics& g, int w, int h, bool selected)
    {
        const auto& all = ctx.proc.presets.presets();
        const int index = shownPresets[row];
        if (! juce::isPositiveAndBelow (index, all.size()))
            return;
        const auto& p = all.getReference (index);
        const juce::Rectangle<float> r (0.0f, 0.0f, (float) w, (float) h);

        if (selected)
        {
            g.setColour (col::ink);
            g.fillRect (r);
        }
        else
        {
            g.setColour (col::rule (0.2f));
            g.fillRect (0.0f, r.getBottom() - 1.0f, r.getWidth(), 1.0f);
        }
        const juce::Colour main = selected ? col::paper : col::ink, faint = selected ? col::paper.withAlpha (0.75f) : col::slate;

        // The name. A user sound's stops a little short of its USER tag (which is at the right of
        // tagBox): 300 wide as a factory sound's is, a long one was drawn through the tag, and
        // neither could be read. A user's sound may have a name of 64 letters.
        const float shapeX = 493.0f;
        const auto tagBox = r.withX (shapeX - 130.0f - 116.0f).withWidth (110.0f);
        const float nameRight = p.factory ? 365.0f
                                          : tagBox.getRight() - fixedTextWidth (false, 9.0f, Weight::Medium, 0.09f, "USER") - 10.0f;
        drawValue (g, number (index), r.withX (9.0f).withWidth (60.0f), faint, juce::Justification::centredLeft, 10.0f);
        g.setColour (main);
        g.setFont (uiFont (13.0f, Weight::Medium));
        g.drawText (p.name, r.withX (65.0f).withRight (nameRight), juce::Justification::centredLeft, true);

        // the category, where the list holds more than one
        if (rowKind (category) != Row::category || search.getText().trim().isNotEmpty())
            drawLabel (g, p.category, r.withX (shapeX - 130.0f).withWidth (110.0f), faint, juce::Justification::centredRight, 9.0f);
        if (! p.factory)
            drawLabel (g, "User", tagBox, selected ? col::paper : col::buoyText, juce::Justification::centredRight, 9.0f);     // (drawn in capitals, at 9: as measured above)

        if (const auto* shape = shapeFor (index))
            drawShape (g, *shape, juce::Rectangle<float> (shapeX, r.getCentreY() - 8.0f, 96.0f, 16.0f), main, 1.2f);
    };
    presetList->onSelect = [this] (int row)
    {
        if (! juce::isPositiveAndBelow (row, shownPresets.size()))
            return;
        juce::Component::SafePointer<PresetBrowser> self (this);
        ctx.proc.loadPresetSoon (shownPresets[row], [self] (const juce::String& error)
        {
            if (self == nullptr || error.isEmpty())
                return;
            if (self->ctx.showMessage)
                self->ctx.showMessage (error);
            self->syncSelection();          // back to the sound that is still loaded
        });
    };
    presetList->onDoubleClick = [this] (int) { close(); };

    addAndMakeVisible (*categoryList);
    addAndMakeVisible (*presetList);

    styleBox (search);
    search.setTitle ("Search sounds");                  // (what a screen reader says: without one, only "edit text")
    search.setIndents (34, 7);
    colourTextBox (search, col::ink, col::buoy);
    search.onTextChange = [this] { applyFilter(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) close(); else search.setText ({}, true); };
    search.onReturnKey = [this] { presetList->grabKeyboardFocus(); };
    addAndMakeVisible (search);

    closeButton.filled = false;
    closeButton.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
    {
        const auto colour = closeButton.isOver() ? col::buoyText : col::ink;
        icon::cross (g, a.removeFromRight (12.0f).withSizeKeepingCentre (9.0f, 9.0f), colour, 1.5f);
        g.setColour (colour);
        g.setFont (uiFont (11.0f, Weight::SemiBold, 0.14f));
        g.drawText ("CLOSE", a.withTrimmedRight (5.0f), juce::Justification::centredRight, false);
    };
    closeButton.setTooltip ("Close the browser (Esc)");
    closeButton.setTitle ("Close");
    closeButton.onClick = [this] { close(); };
    saveButton.onClick = [this] { if (onSave) onSave(); };
    revealButton.onClick = [this]
    {
        const int i = ctx.proc.currentPresetIndex();
        const auto& all = ctx.proc.presets.presets();
        if (juce::isPositiveAndBelow (i, all.size()) && ! all.getReference (i).factory)
            all.getReference (i).file.revealToUser();
    };
    deleteButton.onClick = [this]
    {
        const int i = ctx.proc.currentPresetIndex();
        const auto& all = ctx.proc.presets.presets();
        if (! juce::isPositiveAndBelow (i, all.size()) || all.getReference (i).factory)
            return;

        if (! confirmingDelete)
        {
            confirmingDelete = true;
            deleteButton.setButtonText ("REALLY DELETE?");
            deleteButton.lit = true;
            deleteButton.repaint();
            return;
        }

        const PresetInfo doomed = all.getReference (i);
        const bool ok = ctx.proc.presets.remove (doomed);
        if (ctx.showMessage)
            ctx.showMessage (ok ? "Moved \"" + doomed.name + "\" to the Trash" : "Could not delete \"" + doomed.name + "\"");
        refresh();
    };

    for (auto* b : { &closeButton, &saveButton, &deleteButton, &revealButton })
    {
        b->textHeight = 10.0f;
        b->weight = Weight::SemiBold;
        addAndMakeVisible (*b);
    }

    ctx.addListener (this);
}

PresetBrowser::~PresetBrowser()
{
    shapePool.removeAllJobs (true, 4000);
    ctx.removeListener (this);
}

void PresetBrowser::visibilityChanged()
{
    if (isVisible())
    {
        refresh();
        presetList->grabKeyboardFocus();

        // A folder with more of the user's own sounds than the list takes: the rest were left out
        // without a word. Said once, and again only after the folder has been within the limit.
        const bool more = ctx.proc.presets.leavesSoundsOut();
        if (more && ! saidMore && ctx.showMessage)
            ctx.showMessage ("The presets folder holds more than " + juce::String (PresetManager::kMaxUserPresets) + " of your own sounds: the browser lists "
                             + juce::String (PresetManager::kMaxUserPresets) + " of them and leaves the rest out.");
        saidMore = more;
    }
}

void PresetBrowser::resized()
{
    card = getLocalBounds();
    const int h = getHeight();
    categoryList->setBounds (kIndexX, 36, kIndexW, h - 44);
    search.setBounds (kListX, 38, kListW, 32);
    presetList->setBounds (kListX, 101, kListW, h - 109);
    closeButton.setBounds (kEntryX + kEntryW - 80, 4, 80, 24);

    const int by = h - 40;
    saveButton.setBounds (kEntryX, by, 76, 26);
    deleteButton.setBounds (kEntryX + 84, by, 64, 26);
    revealButton.setBounds (kEntryX + 156, by, 82, 26);
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (col::paper);
    const float h = (float) getHeight();

    // the column rules
    g.setColour (col::ink);
    g.fillRect ((float) (kIndexX + kIndexW + 24), 0.0f, 1.0f, h);
    g.fillRect ((float) (kListX + kListW + 24), 0.0f, 1.0f, h);

    const auto heading = [&g] (const juce::String& n, const juce::String& title, int x, int w)
    {
        drawHeading (g, n, title, juce::Rectangle<float> ((float) x, 4.0f, (float) w, 24.0f));
        g.setColour (col::rule (0.2f));
        g.fillRect ((float) x, 27.0f, (float) w, 1.0f);
    };
    const auto headingEnd = [] (const juce::String& n, const juce::String& title, int x)
    {
        return (float) x + juce::GlyphArrangement::getStringWidth (monoFont (10.0f), n) + 10.0f
             + juce::GlyphArrangement::getStringWidth (uiFont (11.0f, Weight::SemiBold, 0.14f), title.toUpperCase());
    };

    // 01 Index
    heading ("01", "Index", kIndexX, kIndexW);

    // 02 the list
    const juce::String title = rowKind (category) == Row::category || rowKind (category) == Row::pack ? categories[category] : juce::String ("All sounds");
    heading ("02", title, kListX, kListW);
    drawValue (g, juce::String (shownPresets.size()) + (shownPresets.size() == 1 ? " entry" : " entries"),
               juce::Rectangle<float> (headingEnd ("02", title, kListX) + 14.0f, 4.0f, 120.0f, 24.0f), col::slate, juce::Justification::centredLeft, 10.0f);
    drawLabel (g, juce::String::fromUTF8 ("Click to hear \xc2\xb7 double-click to load"),
               juce::Rectangle<float> ((float) kListX, 4.0f, (float) kListW, 24.0f), col::slate, juce::Justification::centredRight);

    // the magnifier in the search box
    {
        const auto box = search.getBounds().toFloat();
        const juce::Point<float> centre (box.getX() + 17.0f, box.getCentreY() - 1.0f);
        g.setColour (col::ink);
        g.drawEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f, 1.4f);
        g.drawLine (centre.x + 3.6f, centre.y + 3.6f, centre.x + 7.5f, centre.y + 7.5f, 1.4f);
        if (search.isEmpty())
        {
            g.setColour (col::slate);
            g.setFont (uiFont (13.0f));
            g.drawText ("Search " + juce::String (ctx.proc.presets.presets().size()) + " sounds", box.withTrimmedLeft (34.0f),
                        juce::Justification::centredLeft, false);
        }
    }

    drawLabel (g, juce::String::fromUTF8 ("N\xc2\xba"), juce::Rectangle<float> ((float) kListX + 9.0f, 84.0f, 60.0f, 14.0f), col::slate);
    drawLabel (g, "Name", juce::Rectangle<float> ((float) kListX + 65.0f, 84.0f, 200.0f, 14.0f), col::slate);
    drawLabel (g, "Shape", juce::Rectangle<float> ((float) kListX + 493.0f, 84.0f, 100.0f, 14.0f), col::slate);
    g.setColour (col::rule (0.2f));
    g.fillRect ((float) kListX, 100.0f, (float) kListW, 1.0f);

    if (shownPresets.isEmpty())
        drawLabel (g, "No sounds match", presetList->getBounds().toFloat().withHeight (80.0f), col::slate, juce::Justification::centred);

    // 03 Entry: the sound that is loaded
    heading ("03", "Entry", kEntryX, kEntryW);
    const auto& patch = ctx.patch();
    const float x = (float) kEntryX, w = (float) kEntryW;
    const int current = ctx.proc.currentPresetIndex();
    const auto& all = ctx.proc.presets.presets();
    const bool known = juce::isPositiveAndBelow (current, all.size());

    juce::String line = known ? number (current) + juce::String::fromUTF8 (" \xc2\xb7 ") : juce::String();
    line += patch.category + juce::String::fromUTF8 (" \xc2\xb7 ") + (known && ! all.getReference (current).factory ? "User" : (known ? "Factory" : "Not saved"));
    drawValue (g, line, juce::Rectangle<float> (x, 38.0f, w, 16.0f), col::slate, juce::Justification::centredLeft, 10.0f);

    const auto nameFont = uiFont (30.0f, Weight::SemiBold);
    g.setColour (col::ink);
    g.setFont (nameFont);
    g.drawFittedText (patch.name, juce::Rectangle<float> (x, 56.0f, w - 16.0f, 40.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    if (ctx.proc.isModified())
    {
        const float nameW = juce::jmin (w - 16.0f, juce::GlyphArrangement::getStringWidth (nameFont, patch.name));
        g.setColour (col::buoy);
        g.fillEllipse (x + nameW + 6.0f, 66.0f, 7.0f, 7.0f);
    }

    // osc A's wave
    {
        const juce::String key = patch.osc[0].table + "@" + juce::String (ctx.value (cno::oscParam (0, cno::OscP::Pos)))
                               + "#" + juce::String (ctx.value (cno::oscParam (0, cno::OscP::Type)));
        if (key != loadedShapeFor)
        {
            std::vector<float> values ((size_t) cno::kNumParams);
            for (int i = 0; i < cno::kNumParams; ++i) values[(size_t) i] = ctx.value (i);
            loadedShape = oscShape (patch, values.data(), 256);
            loadedShapeFor = key;
        }
        const juce::Rectangle<float> plot (x, 106.0f, w, 76.0f);
        if (loadedShape.empty())
            drawLabel (g, oscSummary (ctx, 0), plot, col::slate, juce::Justification::centred);
        else
            drawShape (g, loadedShape, plot.reduced (0.0f, 3.0f), col::ink, 1.6f);
        g.setColour (col::rule (0.33f));
        g.fillRect (x, plot.getBottom() + 2.0f, w, 1.0f);
    }

    // Nothing of the sound is written below here: the three buttons come next. (Only the notes
    // stopped here. A sound with a lot in it, eight long macro names say, ran on down over the
    // buttons and off the page.) What does not fit ends in an ellipsis, or is left out.
    const float notesBottom = (float) saveButton.getY() - 14.0f;
    float y = 202.0f;
    const float valueX = x + 92.0f, valueW = w - 92.0f;
    const auto row = [&] (const juce::String& label, const juce::StringArray& lines, juce::Colour colour)
    {
        if (y + 18.0f > notesBottom)
            return;
        drawLabel (g, label, juce::Rectangle<float> (x, y + 2.0f, 90.0f, 14.0f), col::slate);
        g.setColour (colour);
        g.setFont (uiFont (13.0f, Weight::Medium));
        for (const auto& text : lines)
        {
            const int room = (int) ((notesBottom - y) / 18.0f);        // the lines there is still room for
            if (room < 1)
                break;
            juce::GlyphArrangement wrapped;
            wrapped.addJustifiedText (uiFont (13.0f, Weight::Medium), text, valueX, y + 13.0f, valueW, juce::Justification::left);
            const int numLines = juce::jmin (room, juce::jmax (1, (int) std::ceil ((wrapped.getBoundingBox (0, -1, true).getHeight() - 1.0f) / 18.0f)));
            g.drawFittedText (text, juce::Rectangle<float> (valueX, y, valueW, 18.0f * (float) numLines).toNearestInt(),
                              juce::Justification::topLeft, numLines, 1.0f);
            y += 18.0f * (float) numLines;
        }
        y += 14.0f;
    };

    juce::StringArray sources;
    for (int o = 0; o < cno::kNumOscs; ++o)
        if (ctx.value (cno::oscParam (o, cno::OscP::On)) > 0.5f)
            sources.add ("Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + o)) + juce::String::fromUTF8 (" \xc2\xb7 ")
                         + oscSummary (ctx, o).replace (juce::String::fromUTF8 ("  \xc2\xb7  "), juce::String::fromUTF8 (" \xc2\xb7 ")));
    if (ctx.value (cno::pid::SubOn) > 0.5f)   sources.add ("Sub");
    if (ctx.value (cno::pid::NoiseOn) > 0.5f) sources.add ("Noise");
    if (sources.isEmpty()) sources.add ("None");
    row ("Sources", sources, col::ink);

    juce::StringArray effects;
    for (int i = 0; i < patch.fxRack.count; ++i)
    {
        const int fx = patch.fxRack.slot[i];
        if (ctx.value (cno::fxOnParam (fx)) > 0.5f)
            effects.add (cno::fxName (fx));
    }
    row ("Effects", { effects.isEmpty() ? juce::String ("None") : effects.joinIntoString (juce::String::fromUTF8 (" \xc2\xb7 ")) }, col::ink);
    row ("Routes", { routeSummary (ctx) }, col::ink);

    juce::StringArray macros;
    for (int m = 0; m < cno::kNumMacros; ++m)              // the ones that were given a name of their own
        if (patch.macroName[m].isNotEmpty() && ! patch.macroName[m].equalsIgnoreCase ("Macro " + juce::String (m + 1)))
            macros.add (patch.macroName[m]);
    if (macros.isEmpty()) macros.add ("None named");
    row ("Macros", { macros.joinIntoString (juce::String::fromUTF8 (" \xc2\xb7 ")) }, col::ink);

    if (y + 18.0f < notesBottom)
    {
        drawLabel (g, "Notes", juce::Rectangle<float> (x, y + 2.0f, 90.0f, 14.0f), col::slate);
        g.setColour (patch.notes.isNotEmpty() ? col::ink : col::slate);
        g.setFont (uiFont (13.0f, Weight::Medium));
        g.drawFittedText (patch.notes.isNotEmpty() ? patch.notes : juce::String ("None yet"),
                          juce::Rectangle<float> (valueX, y, valueW, notesBottom - y).toNearestInt(), juce::Justification::topLeft,
                          juce::jmax (1, (int) ((notesBottom - y) / 18.0f)), 1.0f);
    }
}

void PresetBrowser::patchChanged()
{
    if (! isVisible())
        return;
    if (ctx.proc.presets.revision() != shownRevision)
        rebuild();                          // a sound was saved or deleted: the rows index a list that is gone
    else
        syncSelection();
    updateButtons();
    repaint();
}

void PresetBrowser::refresh()
{
    ctx.proc.presets.rescanIfChanged();
    rebuild();
}

void PresetBrowser::rebuild()
{
    const auto& all = ctx.proc.presets.presets();
    shownRevision = ctx.proc.presets.revision();

    // the shapes of user presets that are gone, or have been saved again since, are let go
    std::set<juce::String> listed;
    for (const auto& p : all)
        if (! p.factory)
            listed.insert (shapeKey (p));
    for (auto it = shapeCache().begin(); it != shapeCache().end();)
        it = it->first.startsWith ("u:") && listed.count (it->first) == 0 ? shapeCache().erase (it) : std::next (it);

    const juce::String previous = juce::isPositiveAndBelow (category, categories.size()) ? categories[category] : juce::String();
    const Row previousKind = rowKind (category);
    categories.clear();
    kinds.clear();
    counts.clear();
    const auto addRow = [this] (const juce::String& text, Row kind, int count)
    {
        categories.add (text);
        kinds.add ((int) kind);
        counts.add (count);
    };

    std::map<juce::String, int> inCategory, inPack;
    int factoryNumber = 0, userNumber = 0;
    ordinals.clearQuick();
    for (const auto& p : all)
    {
        ++inCategory[p.category];
        if (p.pack.isNotEmpty()) ++inPack[p.pack];
        ordinals.add (p.factory ? ++factoryNumber : ++userNumber);
    }

    addRow ("All", Row::all, all.size());
    for (const auto& name : ctx.proc.presets.categories())
        addRow (name, Row::category, inCategory[name]);
    if (const auto packs = ctx.proc.presets.packs(); ! packs.isEmpty())
    {
        addRow ("Packs", Row::heading, 0);
        for (const auto& name : packs)
            addRow (name, Row::pack, inPack[name]);
    }

    category = 0;
    for (int row = 0; row < categories.size(); ++row)
        if (categories[row] == previous && rowKind (row) == previousKind)
            category = row;

    categoryList->updateContent();
    categoryList->selectQuietly (category);
    applyFilter();
    updateButtons();
}

bool presetMatches (const PresetInfo& p, const juce::StringArray& words)
{
    for (const auto& w : words)
    {
        bool found = p.name.containsIgnoreCase (w) || p.category.containsIgnoreCase (w) || p.pack.containsIgnoreCase (w)
                  || p.author.containsIgnoreCase (w) || p.notes.containsIgnoreCase (w);
        for (int t = 0; ! found && t < p.tags.size(); ++t)
            found = p.tags[t].containsIgnoreCase (w);
        if (! found)
            return false;
    }
    return true;
}

void PresetBrowser::applyFilter()
{
    const auto& all = ctx.proc.presets.presets();
    const Row kind = rowKind (category);
    const juce::String wanted = kind == Row::category || kind == Row::pack ? categories[category] : juce::String();
    juce::StringArray words;
    words.addTokens (search.getText(), " \t,", {});
    words.trim();
    words.removeEmptyStrings();

    shownPresets.clearQuick();
    for (int i = 0; i < all.size(); ++i)
    {
        const auto& p = all.getReference (i);
        if (wanted.isNotEmpty() && (kind == Row::pack ? p.pack : p.category) != wanted)
            continue;
        if (! presetMatches (p, words))
            continue;
        shownPresets.add (i);
    }

    presetList->updateContent();
    presetList->repaint();
    syncSelection();
    repaint();

    for (int i : shownPresets)              // have the shapes ready before the list is scrolled to them
        shapeFor (i);
}

void PresetBrowser::syncSelection()
{
    // While a preset asked for is still loading, its row stays selected: arrow keys pressed faster
    // than the presets load used to be pulled back to each one as it arrived, and went backwards.
    const int loading = ctx.proc.presetBeingLoaded();
    const int row = shownPresets.indexOf (loading >= 0 ? loading : ctx.proc.currentPresetIndex());
    presetList->selectQuietly (row);
    if (row >= 0)
        presetList->scrollToEnsureRowIsOnscreen (row);
}

void PresetBrowser::updateButtons()
{
    const int i = ctx.proc.currentPresetIndex();
    const auto& all = ctx.proc.presets.presets();
    const bool user = juce::isPositiveAndBelow (i, all.size()) && ! all.getReference (i).factory;
    confirmingDelete = false;
    deleteButton.setButtonText ("DELETE");
    deleteButton.lit = false;
    deleteButton.setEnabled (user);
    revealButton.setEnabled (user);
    deleteButton.repaint();
}

// =============================================================================================
SaveDialog::SaveDialog (UiContext& c) : ctx (c)
{
    for (auto* box : { &nameBox, &categoryBox, &authorBox })
    {
        styleBox (*box);
        box->setInputRestrictions (64);
        box->onReturnKey = [this] { commit(); };
        box->onEscapeKey = [this] { close(); };
        box->onTextChange = [this] { updateNote(); };
        addAndMakeVisible (*box);
    }
    nameBox.setTextToShowWhenEmpty ("Name", col::slate);
    categoryBox.setTextToShowWhenEmpty ("User", col::slate);
    authorBox.setTextToShowWhenEmpty ("Your name", col::slate);
    nameBox.setTitle ("Name");                          // (for a screen reader: the words beside the boxes are only painted)
    categoryBox.setTitle ("Category");
    authorBox.setTitle ("Author");
    lookAndFeelChanged();

    categories.filled = false;
    categories.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), 3, colour, 1.4f); };
    categories.setTooltip ("Pick a category");
    categories.setTitle ("Pick a category");
    categories.onClick = [this]
    {
        juce::StringArray names { "Bass", "Lead", "Pad", "Pluck", "Keys", "Strings", "Brass", "Bells", "Arp", "Sequence", "Texture", "FX", "Vocal", "Drums", "User" };
        for (const auto& existing : ctx.proc.presets.categories())
            names.addIfNotAlreadyThere (existing, true);
        // a folder of the user's own is offered as it is spelled ("bass", not "Bass" as well)
        for (const auto& p : ctx.proc.presets.presets())
            if (! p.factory)
                if (const int same = names.indexOf (p.category, true); same >= 0)
                    names.set (same, p.category);
        names.removeString ("Templates", true);

        juce::PopupMenu m;
        juce::Component::SafePointer<SaveDialog> self (this);
        for (const auto& n : names)
            m.addItem (n, true, n == categoryBox.getText(), [self, n] { if (self != nullptr) { self->categoryBox.setText (n, true); self->updateNote(); } });
        m.showMenuAsync (menuOptions (&categories));
    };
    addAndMakeVisible (categories);

    ok.primary = true;
    for (auto* b : { &cancel, &ok })
    {
        b->textHeight = 10.0f;
        b->weight = Weight::SemiBold;
        addAndMakeVisible (*b);
    }
    cancel.onClick = [this] { close(); };
    ok.onClick = [this] { commit(); };
}

void SaveDialog::visibilityChanged()
{
    if (! isVisible())
        return;
    const auto& patch = ctx.patch();
    nameBox.setText (patch.name == "Init" ? juce::String() : patch.name, false);
    categoryBox.setText (suggested.isNotEmpty() ? suggested : (patch.category == "Templates" ? juce::String ("User") : patch.category), false);
    suggested.clear();
    // a sound that has no author yet gets the name typed here last time
    prefilledAuthor = patch.author.isNotEmpty() ? patch.author : settings::author();
    authorBox.setText (prefilledAuthor, false);
    noteIsError = false;
    updateNote();
    nameBox.grabKeyboardFocus();
}

void SaveDialog::resized()
{
    card = juce::Rectangle<int> (480, 300).withCentre ({ getWidth() / 2, getHeight() / 2 - 40 });
    const int x = card.getX() + 120, w = card.getWidth() - 144;
    nameBox.setBounds (x, card.getY() + 58, w, 30);
    categoryBox.setBounds (x, card.getY() + 98, w - 34, 30);
    categories.setBounds (x + w - 30, card.getY() + 98, 30, 30);
    authorBox.setBounds (x, card.getY() + 138, w, 30);
    ok.setBounds (card.getRight() - 24 - 90, card.getBottom() - 48, 90, 28);
    cancel.setBounds (card.getRight() - 24 - 90 - 98, card.getBottom() - 48, 90, 28);
}

void SaveDialog::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    paintCard (g, {}, "Save to the library");

    const auto label = [&] (const char* text, const juce::TextEditor& box)
    {
        drawLabel (g, text, juce::Rectangle<float> ((float) card.getX() + 24.0f, (float) box.getY(), 90.0f, (float) box.getHeight()), col::slate);
    };
    label ("NAME", nameBox);
    label ("CATEGORY", categoryBox);
    label ("AUTHOR", authorBox);

    g.setColour (noteIsError ? col::buoyText : col::slate);
    g.setFont (uiFont (12.0f, noteIsError ? Weight::Medium : Weight::Regular));
    g.drawFittedText (note, card.getX() + 24, card.getY() + 184, card.getWidth() - 48, 46, juce::Justification::topLeft, 3, 0.9f);
}

void SaveDialog::updateNote()
{
    // Where SAVE writes, worked out as the save itself works it out (and checked again then).
    const auto where = PresetManager::destination (nameBox.getText(), categoryBox.getText());
    const juce::File file = where.file;
    replaceShown = where.exists ? file : juce::File();

    noteIsError = false;
    bool saves = true;
    if (where.name.isEmpty())
        note = "Presets are saved in " + tildePath (Library::presetDir());
    else if (where.error.isNotEmpty())
    {
        note = where.error;
        noteIsError = true;
        saves = false;
    }
    else if (file.isSymbolicLink())
    {
        // A name that is a link. The sound is saved through one that leads to a preset, and not
        // saved at all over any other. (Of a link to nothing this said "Will be saved as", and of
        // one to some other file "Saving will replace it": SAVE then refused both.)
        saves = leadsToPreset (file);
        note = saves ? "A link to a preset with this name is already there. Saving will replace the preset it leads to."
                     : "A link with this name is already there, and it does not lead to a Cnoidal preset: the sound cannot be saved under this name.";
        noteIsError = ! saves;
    }
    else if (file.existsAsFile())
        note = "A preset with this name is already there. Saving will replace it.";
    else
        note = "Will be saved as " + tildePath (file);
    // a sound in another tuning keeps it (docs/design-preset-tuning.md)
    const juce::String scale = ctx.proc.scaleName(), map = ctx.proc.keyMapName();
    if (saves && (scale.isNotEmpty() || map.isNotEmpty()))
        note << " It is saved with its tuning: " << (scale.isNotEmpty() ? scale : juce::String ("12 equal steps"))
             << (map.isNotEmpty() ? ", mapped by " + map : juce::String()) << ".";
    repaint();
}

void SaveDialog::commit()
{
    // Only the preset the line under the boxes said would be replaced is replaced: one that has
    // come since (saved from another window, copied into the folder) is not, and the line then
    // says it is there, so that SAVE again replaces it knowingly.
    const juce::File agreed = replaceShown;
    const juce::String error = ctx.proc.saveUserPreset (nameBox.getText(), categoryBox.getText(), authorBox.getText(), &agreed);
    if (error.isNotEmpty())
    {
        updateNote();
        note = error;
        noteIsError = true;
        repaint();
        return;
    }
    const juce::String typed = authorBox.getText().trim();
    if (typed.isNotEmpty() && typed != prefilledAuthor)
        settings::setAuthor (typed);
    if (ctx.showMessage)
        ctx.showMessage ("Saved \"" + ctx.proc.currentPatchName() + "\"");
    close();
}

// =============================================================================================
AboutBox::AboutBox()
{
    setComponentID ("about");
}

void AboutBox::resized()
{
    card = juce::Rectangle<int> (500, 370).withCentre ({ getWidth() / 2, getHeight() / 2 - 30 });
}

void AboutBox::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    paintCard (g, {}, {});

    auto c = card.toFloat().reduced (28.0f, 26.0f);
    auto top = c.removeFromTop (28.0f);
    icon::logo (g, top.removeFromLeft (64.0f).withSizeKeepingCentre (64.0f, 22.0f), col::ink, 2.0f);
    top.removeFromLeft (12.0f);
    g.setColour (col::ink);
    g.setFont (monoFont (24.0f, Weight::SemiBold));
    g.drawText ("cnoidal", top, juce::Justification::centredLeft, false);
    c.removeFromTop (12.0f);
    drawValue (g, juce::String::fromUTF8 ("Version " CNOIDAL_VERSION_STRING "  \xc2\xb7  " CNOIDAL_COMPANY_NAME), c.removeFromTop (18.0f), col::slate,
               juce::Justification::centredLeft, 10.0f);
    c.removeFromTop (10.0f);
    g.setColour (col::rule (0.2f));
    g.fillRect (c.removeFromTop (1.0f));
    c.removeFromTop (14.0f);

    // (the effects counted from their list: this said eleven long after there were more)
    const juce::String lines[] = {
        "Wavetable, sample and granular synthesizer.",
        "Three oscillators, two filters, four envelopes, four drawable LFOs,",
        "drag-and-drop modulation and a rack of " + juce::String (cno::Fx::Count) + " effects.",
        "",
        "Built with JUCE. Typefaces: IBM Plex Sans Condensed and IBM Plex Mono,",
        "used under the SIL Open Font License. CLAP support through clap-juce-extensions.",
        "Their licences are under Licences in the menu at the top.",
        "",
        CNOIDAL_PRODUCT_NAME " is free software under the GNU Affero General Public License,",
        "version 3, and comes with no warranty. Its source code is at",
        CNOIDAL_SOURCE_URL };
    g.setFont (uiFont (13.0f));
    for (const auto& line : lines)
    {
        g.setColour (col::ink);
        g.drawText (line, c.removeFromTop (19.0f), juce::Justification::centredLeft, true);
    }

    drawLabel (g, "Click anywhere to close", card.toFloat().removeFromBottom (36.0f).reduced (28.0f, 0.0f), col::slate);
}

// =============================================================================================
Toast::Toast()
{
    setInterceptsMouseClicks (false, false);
}

void Toast::show (const juce::String& message)
{
    auto* parent = getParentComponent();
    if (parent == nullptr || message.isEmpty())
        return;

    juce::Desktop::getInstance().getAnimator().cancelAnimation (this, false);
    text = message;
    place();
    setAlpha (1.0f);
    setVisible (true);
    toFront (false);
    repaint();
    // long enough to read: 2.8 s, and about 60 ms for each letter past the first 40, up to 12 s
    startTimer (juce::jlimit (2800, 12000, 2800 + 60 * (message.length() - 40)));
    // and read out by a screen reader, since it is shown nowhere else
    juce::AccessibilityHandler::postAnnouncement (message, juce::AccessibilityHandler::AnnouncementPriority::medium);
}

// Centred near the bottom of the window, as wide as its text, and on up to four lines when the
// text is wider than the window allows. Placed again when the window gets its size: a message
// shown while the window is being put together is not lost at no size.
void Toast::place()
{
    auto* parent = getParentComponent();
    if (parent == nullptr || text.isEmpty())
        return;
    const float textWidth = juce::GlyphArrangement::getStringWidth (uiFont (13.0f, Weight::Medium), text);
    const int w = juce::jmax (0, juce::jmin (parent->getWidth() - 80, juce::roundToInt (textWidth) + 50));
    const float room = juce::jmax (1.0f, (float) w - 44.0f);
    lines = textWidth <= room ? 1
                              : juce::jlimit (2, kMaxLines, (int) std::ceil (textWidth * 1.08f / room));   // (a little over, for the breaks between words)
    const int h = 36 + (lines - 1) * kLineHeight;
    setBounds ((parent->getWidth() - w) / 2, parent->getHeight() - 96 - h, w, h);
}

void Toast::timerCallback()
{
    stopTimer();
    juce::Desktop::getInstance().getAnimator().fadeOut (this, 400);
}

void Toast::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (col::paper);
    g.fillRect (b);
    g.setColour (col::ink);
    g.drawRect (b, 1.5f);
    g.setColour (col::buoy);
    g.fillRect (b.getX() + 14.0f, b.getY() + 15.0f, 6.0f, 6.0f);
    g.setColour (col::ink);
    g.setFont (uiFont (13.0f, Weight::Medium));
    g.drawFittedText (text, b.withTrimmedLeft (30.0f).withTrimmedRight (14.0f).reduced (0.0f, 9.0f).toNearestInt(),
                      juce::Justification::centredLeft, lines, 1.0f);
}

} // namespace cnoidal
