// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SynthPanels.h"

#include "Plugin/Library.h"
#include "Engine/Scala.h"

namespace cnoidal
{

namespace
{
    enum : int { kWave = 1, kSample = 2, kGrain = 4 };

    constexpr const char* kAudioExtensions = "wav;aif;aiff;flac;ogg;mp3";

    // "factory:Saw" -> "Saw", "sample:Pads/Pad C3.wav" (or an old "file:/Users/me/Pad C3.wav") -> "Pad C3"
    juce::String referenceName (const juce::String& reference)
    {
        if (reference.startsWith ("file:") || reference.startsWith ("sample:"))
        {
            const juce::String name = reference.fromFirstOccurrenceOf (":", false, false).fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
            return name.upToLastOccurrenceOf (".", false, false).isNotEmpty() ? name.upToLastOccurrenceOf (".", false, false) : name;
        }
        return reference.fromFirstOccurrenceOf (":", false, false);
    }

    void addSubMenu (juce::PopupMenu& menu, const juce::String& name, const juce::PopupMenu& sub, bool ticked)
    {
        juce::PopupMenu::Item item (name);
        item.subMenu = std::make_unique<juce::PopupMenu> (sub);
        item.isTicked = ticked;
        menu.addItem (std::move (item));
    }

    juce::File& lastBrowsedFolder()
    {
        static juce::File folder = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
        return folder;
    }

    // A chip that can also be renamed. (Not by a double right-click, which is no click of the chip either.)
    struct MacroChip : ModChip
    {
        using ModChip::ModChip;
        std::function<void()> onDoubleClick;
        void mouseDoubleClick (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onDoubleClick) onDoubleClick(); }
    };

    cno::LfoShape stairs (int count, bool up)
    {
        float levels[16];
        count = juce::jlimit (2, 16, count);
        for (int i = 0; i < count; ++i)
            levels[i] = (float) (up ? i : count - 1 - i) / (float) (count - 1);
        return cno::LfoShape::steps (count, levels);
    }

    cno::LfoShape randomSteps (int count)
    {
        float levels[16];
        count = juce::jlimit (2, 16, count);
        auto& random = juce::Random::getSystemRandom();
        for (int i = 0; i < count; ++i)
            levels[i] = std::round (random.nextFloat() * 8.0f) / 8.0f;
        return cno::LfoShape::steps (count, levels);
    }

    cno::LfoShape gate (int count)
    {
        // short notes with a quick fade, for rhythmic chopping
        cno::LfoShape s;
        count = juce::jlimit (1, 8, count);
        for (int i = 0; i < count; ++i)
        {
            const float a = (float) i / (float) count, w = 1.0f / (float) count;
            s.add (a, 1.0f);
            s.add (a + w * 0.55f, 1.0f, -0.3f);
            s.add (a + w * 0.75f, 0.0f);
            if (i == count - 1) s.add (1.0f, 0.0f);
        }
        return s;
    }

    // ---- step sequencer patterns. Each fills all 32 steps, repeating, so STEPS can be changed
    // afterwards; chances and slides are kept unless the pattern says otherwise.
    template <typename Fn>
    cno::SeqPattern fillSteps (cno::SeqPattern p, Fn&& valueOfStep)
    {
        for (int i = 0; i < cno::kMaxSeqSteps; ++i) p.value[i] = juce::jlimit (-1.0f, 1.0f, valueOfStep (i));
        return p;
    }

    float sixteenth (int i) noexcept { return (float) (i % 16) / 15.0f; }

    cno::LfoShape pump()
    {
        // the side-chain shape: ducked on the beat, back up before the next one
        cno::LfoShape s;
        s.add (0.0f, 0.0f, -0.42f);
        s.add (0.62f, 1.0f);
        s.add (1.0f, 1.0f);
        return s;
    }
}

// =============================================================================================
GridPanel::GridPanel (UiContext& c, juce::String panelTitle, int powerParam)
    : Panel (c, std::move (panelTitle), powerParam)
{
}

void GridPanel::setGrid (int left, int top, int slotWidth, int slotHeight, int rowStep, int gap)
{
    gridX = left;
    gridY = top;
    slotW = slotWidth;
    slotH = slotHeight;
    rowH = rowStep > 0 ? rowStep : slotHeight;
    columnGap = gap;
    resized();
}

void GridPanel::setColumns (std::vector<int> widths, int gap)
{
    columnWidths = std::move (widths);
    columnGap = gap;
    resized();
}

juce::Rectangle<int> GridPanel::slot (int row, int column, int span) const
{
    int x = gridX, w = 0;
    if (columnWidths.empty())
    {
        x += column * (slotW + columnGap);
        w = span * slotW + (span - 1) * columnGap;
    }
    else
    {
        const int n = (int) columnWidths.size();
        for (int i = 0; i < column && i < n; ++i)
            x += columnWidths[(size_t) i] + columnGap;
        for (int i = column; i < column + span && i < n; ++i)
            w += columnWidths[(size_t) i] + (i > column ? columnGap : 0);
    }
    return { x, gridY + row * rowH, w, slotH };
}

void GridPanel::resized()
{
    Panel::resized();
    for (auto& item : items)
        if (item.row >= 0)                  // a negative row: placed by the owner
            item.comp->setBounds (slot (item.row, item.column, item.span));
}

void GridPanel::showModes (int mask)
{
    for (auto& item : items)
        item.comp->setVisible (item.tag < 0 || (item.tag & mask) != 0);
}

void GridPanel::setLookAll (Look l)
{
    for (auto& item : items)
        if (auto* pc = dynamic_cast<ParamControl*> (item.comp.get()))
            pc->setLook (l);
}

// =============================================================================================
template <typename T>
T& OscPanel::add (int tag, int normalRow, int normalColumn, int openRow, int openColumn, int param, juce::String label)
{
    std::unique_ptr<T> c;
    if constexpr (std::is_same_v<T, Toggle>)
        c = std::make_unique<T> (ctx, param, std::move (label), Toggle::Style::Line);
    else
        c = std::make_unique<T> (ctx, param, std::move (label));
    T& ref = *c;
    addChildComponent (ref);
    items.push_back ({ std::move (c), tag, normalRow, normalColumn, openRow, openColumn });
    return ref;
}

OscPanel::OscPanel (UiContext& c, int oscIndex)
    : Panel (c, {}, cno::oscParam (oscIndex, cno::OscP::On)),
      osc (oscIndex),
      type (c, cno::oscParam (oscIndex, cno::OscP::Type), { "WAVE", "SAMPLE", "GRAIN" }),
      display (c, oscIndex)
{
    using namespace cno;
    const auto id = [this] (int p) { return oscParam (osc, p); };
    constexpr int all = -1, ws = kWave | kSample;

    // normal row: 3 x 2 (row, column); open row: 3 x 8
    add<NumBox> (all, -1, -1, 0, 0, id (OscP::Octave));
    add<NumBox> (all, -1, -1, 0, 1, id (OscP::Semi));
    add<Fader>  (all, -1, -1, 0, 2, id (OscP::Fine));
    add<Fader>  (all,  0,  0, 1, 0, id (OscP::Coarse));
    add<Toggle> (all, -1, -1, 1, 1, id (OscP::KeyTrack), "KEY TRACK");
    add<NumBox> (kSample | kGrain, -1, -1, 1, 2, id (OscP::SmpRoot));
    level = &add<Fader> (all, 0, 1, 2, 0, id (OscP::Level));
    add<Fader>  (all,  0,  2, 2, 1, id (OscP::Pan));
    add<Fader>  (all, -1, -1, 2, 2, id (OscP::FilterBal), "F1/F2");

    // wavetable
    add<Fader>     (kWave,  1,  0, 3, 0, id (OscP::Pos));
    add<ChoiceBox> (kWave, -1, -1, 3, 1, id (OscP::WarpMode));
    add<Fader>     (kWave, -1, -1, 3, 2, id (OscP::Warp), "AMOUNT");
    add<Fader>     (kWave, -1, -1, 4, 0, id (OscP::Phase));
    add<Fader>     (kWave, -1, -1, 4, 1, id (OscP::PhaseRand), "RND PHASE");

    // sample
    add<Fader>     (kSample,  1,  0, 3, 0, id (OscP::Pos), "START");
    add<ChoiceBox> (kSample, -1, -1, 3, 1, id (OscP::SmpLoop));
    add<Toggle>    (kSample, -1, -1, 3, 2, id (OscP::SmpReverse));
    add<Fader>     (kSample, -1, -1, 4, 0, id (OscP::SmpLoopStart), "L START");
    add<Fader>     (kSample, -1, -1, 4, 1, id (OscP::SmpLoopEnd), "L END");
    add<Fader>     (kSample, -1, -1, 4, 2, id (OscP::SmpXfade));

    // granular
    add<Fader> (kGrain,  1,  0, 3, 0, id (OscP::Pos));
    add<Fader> (kGrain, -1, -1, 3, 1, id (OscP::GrnSize));
    add<Fader> (kGrain, -1, -1, 3, 2, id (OscP::GrnDensity));
    add<Fader> (kGrain, -1, -1, 4, 0, id (OscP::GrnSpray));
    add<Fader> (kGrain, -1, -1, 4, 1, id (OscP::GrnPitchRand));
    add<Fader> (kGrain, -1, -1, 4, 2, id (OscP::GrnSpeed));
    add<Fader> (kGrain, -1, -1, 5, 0, id (OscP::GrnShape));
    add<Fader> (kGrain,  1,  2, 5, 1, id (OscP::GrnWidth));
    add<Fader> (kGrain, -1, -1, 5, 2, id (OscP::GrnReverse));

    // unison and cross modulation
    add<Fader>     (ws,  -1, -1, 5, 0, id (OscP::UniBlend));
    add<Fader>     (ws,   1,  2, 5, 1, id (OscP::UniWidth));
    add<NumBox>    (all,  1,  1, 6, 0, id (OscP::UniVoices));
    add<Fader>     (all, -1, -1, 6, 1, id (OscP::UniDetune));
    add<Toggle>    (all, -1, -1, 6, 2, id (OscP::Direct), "DIRECT");
    add<Fader>     (all, -1, -1, 7, 0, id (OscP::Xmod));
    add<ChoiceBox> (all, -1, -1, 7, 1, id (OscP::XmodMode), "MODE");
    add<ChoiceBox> (all, -1, -1, 7, 2, id (OscP::XmodSrc));

    type.tabs.underline = true;
    type.tabs.packed = true;
    type.tabs.textHeight = 10.0f;
    addAndMakeVisible (type);
    addAndMakeVisible (display);
    type.onValueChange = [this] { typeChanged(); };

    for (auto* b : { &previous, &next, &more })
    {
        b->filled = false;
        addChildComponent (*b);
    }
    more.setVisible (true);
    more.setComponentID ("oscMore" + juce::String::charToString ((juce::juce_wchar) ('A' + osc)));     // for the tools
    previous.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), 0, colour); };
    next.drawIcon     = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), 1, colour); };
    more.drawIcon     = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour)
    {
        icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), fold == Fold::Open ? 2 : 3, colour);
    };
    previous.setTooltip (isWavetable() ? "Previous wavetable" : "Previous sample");
    next.setTooltip (isWavetable() ? "Next wavetable" : "Next sample");
    previous.setTitle (previous.getTooltip());
    next.setTitle (next.getTooltip());
    previous.onClick = [this] { stepSource (-1); };
    next.onClick = [this] { stepSource (1); };
    more.onClick = [this] { if (onMore) onMore(); };

    source.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
    {
        drawValue (g, sourceName, a, sourceMissing ? col::buoyText : (source.isOver() ? col::buoyText : col::ink), juce::Justification::centredLeft);
    };
    source.filled = false;
    source.onClick = [this] { showSourceMenu(); };
    addAndMakeVisible (source);

    edit.setTooltip ("Draw and reshape this wavetable");
    edit.onClick = [this] { if (ctx.openWavetableEditor) ctx.openWavetableEditor (osc, false); };
    addChildComponent (edit);

    ruleAtBottom = true;
    ctx.addListener (this);
    typeChanged();
}

OscPanel::~OscPanel()
{
    ctx.removeListener (this);
}

bool OscPanel::isWavetable() const
{
    return juce::roundToInt (type.value()) == cno::OscType::Wavetable;
}

int OscPanel::mode() const
{
    return juce::jlimit (0, 2, juce::roundToInt (type.value()));
}

void OscPanel::setFold (Fold f)
{
    if (f == fold)
        return;
    fold = f;
    updateVisibility();
    resized();
    more.repaint();
    repaint();
}

void OscPanel::updateVisibility()
{
    const int mask = 1 << mode();
    for (auto& item : items)
    {
        const bool inMode = item.tag < 0 || (item.tag & mask) != 0;
        bool shown = false;
        if (fold == Fold::Open)        shown = item.openRow >= 0;
        else if (fold == Fold::Normal) shown = item.normalRow >= 0;
        else                           shown = item.comp.get() == level;
        item.comp->setVisible (inMode && shown);
    }
    level->setLook (fold == Fold::Folded ? Look::Row : Look::Line);

    const bool folded = fold == Fold::Folded, open = fold == Fold::Open;
    type.setVisible (! folded);
    display.setVisible (! folded);
    previous.setVisible (open);
    next.setVisible (open);
    edit.setVisible (open && isWavetable());
    more.setTooltip (open ? "Show fewer controls" : "Show all the controls of Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + osc)));
    more.setTitle (open ? "Fewer controls" : "More controls");
}

juce::Rectangle<int> OscPanel::letterArea() const
{
    return fold == Fold::Folded ? juce::Rectangle<int> (14, 0, 16, kFoldedHeight) : juce::Rectangle<int> (14, 10, 16, 22);
}

void OscPanel::resized()
{
    Panel::resized();

    if (fold == Fold::Folded)
    {
        power->setBounds (-2, (kFoldedHeight - 16) / 2, 16, 16);
        source.setBounds (34, 3, 110, 22);
        more.setBounds (kLeftWidth - 16, 6, 16, 16);
        level->setBounds (kRightX, 3, 180, 22);
        return;
    }

    power->setBounds (-2, 13, 16, 16);
    const int frameWidth = frameText.isEmpty() ? 0 : juce::roundToInt (juce::GlyphArrangement::getStringWidth (monoFont (10.0f), frameText)) + 8;
    source.setBounds (34, 10, juce::jmax (20, kLeftWidth - frameWidth - 34), 22);
    type.setBounds (0, 34, kLeftWidth - 20, 18);
    more.setBounds (kLeftWidth - 16, 35, 16, 16);

    const bool open = fold == Fold::Open;
    display.setBounds (0, 56, kLeftWidth, open ? 104 : 36);
    previous.setBounds (-5, 168, 22, 22);
    next.setBounds (17, 168, 22, 22);
    edit.setBounds (kLeftWidth - 50, 169, 50, 20);

    // the controls, right of the drawing: three columns
    const int gap = 16, cellW = (getWidth() - kRightX - gap * 2) / 3;
    for (auto& item : items)
    {
        const int row = open ? item.openRow : item.normalRow;
        const int column = open ? item.openColumn : item.normalColumn;
        if (row < 0)
            continue;
        const int y = open ? 6 + row * 28 : 15 + row * 37;
        item.comp->setBounds (kRightX + column * (cellW + gap), y, cellW, Fader::kLineHeight);
    }
}

void OscPanel::paint (juce::Graphics& g)
{
    Panel::paint (g);
    const juce::String letter = juce::String::charToString ((juce::juce_wchar) ('A' + osc));
    const auto la = letterArea().toFloat();
    g.setColour (col::ink);
    g.setFont (monoFont (fold == Fold::Folded ? 14.0f : 20.0f, Weight::SemiBold));
    g.drawText (letter, la, juce::Justification::centredLeft, false);

    if (fold != Fold::Folded && frameText.isNotEmpty())
        drawValue (g, frameText, juce::Rectangle<float> ((float) kLeftWidth - 72.0f, 10.0f, 72.0f, 22.0f), col::slate, juce::Justification::centredRight, 10.0f);
}

void OscPanel::mouseUp (const juce::MouseEvent& e)
{
    if (letterArea().contains (e.getPosition()) && e.mouseWasClicked() && ! e.mods.isPopupMenu() && onMore)
        onMore();
}

void OscPanel::typeChanged()
{
    updateVisibility();
    patchChanged();
    previous.setTooltip (isWavetable() ? "Previous wavetable" : "Previous sample");
    next.setTooltip (isWavetable() ? "Next wavetable" : "Next sample");
    previous.setTitle (previous.getTooltip());
    next.setTitle (next.getTooltip());
}

// which frame of the table is playing: "14 / 64"
juce::String OscPanel::framesText() const
{
    if (! isWavetable())
        return {};
    const auto& res = ctx.resources();
    if (res == nullptr || res->table[osc] == nullptr)
        return {};
    const int n = res->table[osc]->numFrames();
    const float pos = ctx.value (cno::oscParam (osc, cno::OscP::Pos));
    return juce::String (juce::roundToInt (pos * (float) (n - 1)) + 1) + " / " + juce::String (n);
}

void OscPanel::tick()
{
    if (framesText() != frameText)
        patchChanged();
}

void OscPanel::patchChanged()
{
    const auto& src = ctx.patch().osc[osc];
    const bool wavetable = isWavetable();
    const juce::String name = referenceName (wavetable ? src.table : src.sample);
    const bool gone = ! wavetable && ctx.proc.missingSample (osc).isNotEmpty();

    const juce::String frames = framesText();

    if (name != sourceName || gone != sourceMissing || frames != frameText)
    {
        const bool resize = frames.length() != frameText.length();
        sourceName = name;
        sourceMissing = gone;
        frameText = frames;
        if (resize)
            resized();
        source.repaint();
        repaint (kLeftWidth - 74, 10, 74, 22);
    }
    source.setTooltip (gone ? "This sample is not in your samples folder: " + name + ". Click to find it."
                            : (wavetable ? "Choose a wavetable" : "Choose a sample"));
    source.setTitle ((wavetable ? "Wavetable: " : "Sample: ") + (name.isNotEmpty() ? name : juce::String ("none")));
}

void OscPanel::report (const juce::String& error)
{
    if (error.isNotEmpty() && ctx.showMessage)
        ctx.showMessage (error);
}

void OscPanel::loadTable (const juce::String& reference)    { report (ctx.proc.setOscTable (osc, reference)); }
void OscPanel::loadSample (const juce::String& reference)   { report (ctx.proc.setOscSample (osc, reference, true)); }

void OscPanel::importTableFile (const juce::File& file)
{
    // checked and read, and a copy kept in the user's wavetable folder so that it is in the menu
    // next time, on a thread of its own: a file of gigabytes, or a pipe with an audio file's name,
    // cannot stop the window (or the host)
    juce::Component::SafePointer<OscPanel> self (this);
    ctx.proc.importWavetableSoon (osc, file, [self] (const juce::String& error) { if (self != nullptr) self->report (error); });
}

void OscPanel::stepSource (int delta)
{
    const auto& src = ctx.patch().osc[osc];
    if (isWavetable())
    {
        const int n = cno::numFactoryTables();
        int i = src.table.startsWith ("factory:") ? cno::findFactoryTable (src.table.substring (8).toStdString()) : -1;
        i = i < 0 ? (delta > 0 ? 0 : n - 1) : (i + delta + n) % n;
        loadTable ("factory:" + juce::String (cno::factoryTableInfo (i).name));
    }
    else
    {
        const int n = cno::numFactorySamples();
        int i = src.sample.startsWith ("factory:") ? cno::findFactorySample (src.sample.substring (8).toStdString()) : -1;
        i = i < 0 ? (delta > 0 ? 0 : n - 1) : (i + delta + n) % n;
        loadSample ("factory:" + juce::String (cno::factorySampleInfo (i).name));
    }
}

void OscPanel::showSourceMenu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<OscPanel> self (this);
    const auto src = ctx.patch().osc[osc];
    const bool wavetable = isWavetable();

    // the built-in library, by category
    juce::StringArray categories;
    const int count = wavetable ? cno::numFactoryTables() : cno::numFactorySamples();
    const auto entryName = [wavetable] (int i) { return juce::String (wavetable ? cno::factoryTableInfo (i).name : cno::factorySampleInfo (i).name); };
    const auto entryCategory = [wavetable] (int i) { return juce::String (wavetable ? cno::factoryTableInfo (i).category : cno::factorySampleInfo (i).category); };
    for (int i = 0; i < count; ++i)
        categories.addIfNotAlreadyThere (entryCategory (i));

    const juce::String current = wavetable ? src.table : src.sample;
    for (const auto& category : categories)
    {
        juce::PopupMenu sub;
        bool holdsCurrent = false;
        for (int i = 0; i < count; ++i)
        {
            if (entryCategory (i) != category)
                continue;
            const juce::String reference = "factory:" + entryName (i);
            const bool ticked = reference == current;
            holdsCurrent = holdsCurrent || ticked;
            sub.addItem (entryName (i), true, ticked, [self, reference, wavetable]
            {
                if (self == nullptr) return;
                if (wavetable) self->loadTable (reference); else self->loadSample (reference);
            });
        }
        addSubMenu (m, category, sub, holdsCurrent);
    }

    // the user's own
    juce::PopupMenu user;
    bool userHoldsCurrent = false;
    if (wavetable)
    {
        for (const auto& entry : ctx.patch().userTables)
        {
            const juce::String reference = "user:" + entry.first;
            const bool ticked = reference == current;
            userHoldsCurrent = userHoldsCurrent || ticked;
            user.addItem (entry.first, true, ticked, [self, reference] { if (self != nullptr) self->loadTable (reference); });
        }
    }

    // (a folder of thousands of files, or one on a slow volume, is read only so far: every entry
    // counts, folders and other files too, which the limit used to pass over; a link back to a
    // folder already being read is not followed)
    juce::Array<juce::File> files;
    {
        const juce::File folder = wavetable ? Library::wavetableDir() : Library::sampleDir();
        int looked = 0;
        if (folder.isDirectory())
            for (const auto& entry : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findFilesAndDirectories,
                                                                    juce::File::FollowSymlinks::noCycles))
            {
                if (++looked > 4000 || files.size() >= 2000)
                    break;
                if (! entry.isDirectory() && entry.getFile().hasFileExtension (kAudioExtensions))
                    files.add (entry.getFile());
            }
    }
    files.sort();
    int listed = 0;
    for (const auto& file : files)
    {
        if (++listed > 300)
            break;
        if (wavetable)
        {
            if (ctx.patch().userTables.count (file.getFileNameWithoutExtension()) > 0)
                continue;
            user.addItem (file.getFileNameWithoutExtension(), [self, file] { if (self != nullptr) self->importTableFile (file); });
        }
        else
        {
            const bool ticked = current == Library::sampleReference (file) || current == "file:" + file.getFullPathName();
            userHoldsCurrent = userHoldsCurrent || ticked;
            user.addItem (file.getFileNameWithoutExtension(), true, ticked,
                          [self, file] { if (self != nullptr) self->report (self->ctx.proc.importSample (self->osc, file)); });
        }
    }
    if (user.getNumItems() == 0)
        user.addItem (wavetable ? "No wavetables of your own yet" : "No samples of your own yet", false, false, [] {});

    m.addSeparator();
    addSubMenu (m, "User", user, userHoldsCurrent);
    m.addSeparator();
    if (wavetable)
    {
        m.addItem ("Edit this wavetable...", [self] { if (self != nullptr && self->ctx.openWavetableEditor) self->ctx.openWavetableEditor (self->osc, false); });
        m.addItem ("Draw a new wavetable...", [self] { if (self != nullptr && self->ctx.openWavetableEditor) self->ctx.openWavetableEditor (self->osc, true); });
    }
    // a sample that was not found (moved, or from a sound made elsewhere): found again here, and kept in the samples folder
    if (! wavetable && ctx.proc.missingSample (osc).isNotEmpty())
        m.addItem ("Find " + ctx.proc.missingSample (osc) + "...", [self] { if (self != nullptr) self->chooseFile (false); });
    m.addItem (wavetable ? "Import wavetable..." : "Load sample...", [self, wavetable] { if (self != nullptr) self->chooseFile (wavetable); });
    m.addItem (wavetable ? "Open wavetable folder" : "Open sample folder", [wavetable]
    {
        const auto folder = wavetable ? Library::wavetableDir() : Library::sampleDir();
        if (folder.createDirectory().wasOk())
            folder.revealToUser();
    });

    m.showMenuAsync (menuOptions (&source).withMinimumWidth (source.getWidth()));
}

void OscPanel::chooseFile (bool wavetable)
{
    chooser = std::make_unique<juce::FileChooser> (wavetable ? "Import a wavetable" : "Load a sample", lastBrowsedFolder(),
                                                   Library::instance().audioFileWildcard());
    juce::Component::SafePointer<OscPanel> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [self, wavetable] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (self == nullptr || ! file.existsAsFile())
                                  return;
                              lastBrowsedFolder() = file.getParentDirectory();
                              if (wavetable) self->importTableFile (file);
                              else           self->report (self->ctx.proc.importSample (self->osc, file));
                          });
}

// =============================================================================================
FilterPanel::FilterPanel (UiContext& c, int f)
    : GridPanel (c, "FILTER " + juce::String (f + 1), cno::filterParam (f, cno::FltP::On)),
      filter (f),
      type (c, cno::filterParam (f, cno::FltP::Type)),
      display (c, FilterIds { cno::filterParam (f, cno::FltP::On), cno::filterParam (f, cno::FltP::Type), cno::filterParam (f, cno::FltP::Cutoff),
                              cno::filterParam (f, cno::FltP::Res), cno::filterParam (f, cno::FltP::Drive), cno::filterParam (f, cno::FltP::Morph) })
{
    using namespace cno;
    titleTop = 8;
    gridY = 110;
    slotH = Fader::kLineHeight;
    rowH = 37;
    columnGap = 16;
    fader (0, 0, filterParam (f, FltP::Cutoff));
    fader (0, 1, filterParam (f, FltP::Res));
    fader (0, 2, filterParam (f, FltP::Drive));
    fader (1, 0, filterParam (f, FltP::KeyTrack));
    fader (1, 1, filterParam (f, FltP::Mix));
    fader (1, 2, filterParam (f, FltP::Level));

    // on the title row, placed by resized()
    morph = &add<Fader> (-1, -1, 0, 1, filterParam (f, FltP::Morph), juce::String());
    pan = &add<Fader> (-1, -1, 0, 1, filterParam (f, FltP::Pan), juce::String());
    morph->setLook (Look::Row);
    pan->setLook (Look::Row);

    type.compact = true;
    type.onValueChange = [this] { typeChanged(); };
    addAndMakeVisible (type);
    addAndMakeVisible (display);
    ruleAtBottom = f == 0;
    typeChanged();
}

FilterPanel::~FilterPanel() = default;

void FilterPanel::resized()
{
    slotW = (getWidth() - columnGap * 2) / 3;
    GridPanel::resized();
    const int typeWidth = juce::roundToInt (juce::GlyphArrangement::getStringWidth (monoFont (11.0f), type.valueText())) + 16;
    type.setBounds (titleRight(), titleTop + 3, typeWidth, 20);
    const int rowW = 100, right = getWidth();
    pan->setBounds (right - rowW, titleTop + 1, rowW, Fader::kRowHeight);
    morph->setBounds (right - rowW * 2 - columnGap, titleTop + 1, rowW, Fader::kRowHeight);
    display.setBounds (0, 36, getWidth(), 64);
}

void FilterPanel::typeChanged()
{
    // the morph control only does something for some of the types
    if (morph != nullptr)
        morph->setAlpha (cno::MultiFilter::usesMorph (juce::roundToInt (type.value())) ? 1.0f : 0.35f);
    resized();                              // the type's width
}

// =============================================================================================
namespace
{
    // tabs at their own width from the left, 14 apart; returns where they end
    int layOutTabs (juce::OwnedArray<ModChip>& tabs)
    {
        const auto f = uiFont (11.0f, Weight::SemiBold, 0.12f);
        int x = 0;
        for (auto* t : tabs)
        {
            const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (f, t->getText().toUpperCase())) + 2;
            t->setBounds (x, 0, w, 18);
            x += w + 14;
        }
        return x - 14;
    }

    void layOutRow (std::initializer_list<juce::Component*> comps, int width, int y, int height, int gap)
    {
        const int n = (int) comps.size();
        const float w = (float) (width - gap * (n - 1)) / (float) n;
        int i = 0;
        for (auto* c : comps)
        {
            const int x0 = juce::roundToInt ((w + (float) gap) * (float) i);
            c->setBounds (x0, y, juce::roundToInt (w), height);
            ++i;
        }
    }
}

EnvPanel::EnvPanel (UiContext& c) : Panel (c, {}), display (c)
{
    using namespace cno;
    static const int stages[6] = { EnvP::Delay, EnvP::Attack, EnvP::Hold, EnvP::Decay, EnvP::Sustain, EnvP::Release };

    for (int e = 0; e < kNumEnvs; ++e)
    {
        auto* chip = tabs.add (new ModChip (c, ModSrc::Env1 + e));
        chip->tabLook = true;
        chip->setTooltip ("Click to edit envelope " + juce::String (e + 1) + ". Drag onto any value to modulate it.");
        chip->onClick = [this, e] { select (e); };
        addAndMakeVisible (chip);

        for (int stage : stages)
        {
            auto* k = faders.add (new Fader (c, envParam (e, stage)));
            k->setLook (Look::Stacked);
            addChildComponent (k);
        }
    }

    addAndMakeVisible (display);
    select (0);
}

void EnvPanel::select (int index)
{
    selected = juce::jlimit (0, cno::kNumEnvs - 1, index);
    for (int e = 0; e < tabs.size(); ++e)
    {
        tabs[e]->selected = e == selected;
        tabs[e]->repaint();
    }
    for (int i = 0; i < faders.size(); ++i)
        faders[i]->setVisible (i / 6 == selected);
    display.setEnvelope (selected);
    repaint();
}

void EnvPanel::paint (juce::Graphics& g)
{
    drawLabel (g, selected == 0 ? "Amp envelope" : "Mod envelope", juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 18.0f),
               col::slate, juce::Justification::centredRight);
}

void EnvPanel::resized()
{
    Panel::resized();
    layOutTabs (tabs);
    display.setBounds (0, 24, getWidth(), 84);
    for (int e = 0; e < cno::kNumEnvs; ++e)
    {
        auto** f = faders.begin() + e * 6;
        layOutRow ({ f[0], f[1], f[2], f[3], f[4], f[5] }, getWidth(), 116, 46, 8);
    }
}

// =============================================================================================
std::vector<ParamControl*> LfoPanel::SeqSet::all() const
{
    return { steps.get(), sync.get(), rate.get(), division.get(), mode.get(), dir.get(), glide.get(), swing.get(), start.get() };
}

LfoPanel::LfoPanel (UiContext& c) : Panel (c, {}), editor (c), stepEditor (c)
{
    using namespace cno;
    for (int l = 0; l < kNumLfos; ++l)
    {
        auto* chip = tabs.add (new ModChip (c, ModSrc::Lfo1 + l));
        chip->setComponentID ("lfoTab" + juce::String (l + 1));
        chip->tabLook = true;
        chip->setTooltip ("Click to edit LFO " + juce::String (l + 1) + ". Drag onto any value to modulate it.");
        chip->onClick = [this, l] { select (l); };
        addAndMakeVisible (chip);

        auto& s = sets[l];
        s.type     = std::make_unique<ChoiceBox> (c, lfoParam (l, LfoP::Type));
        s.sync     = std::make_unique<Toggle> (c, lfoParam (l, LfoP::Sync), juce::String(), Toggle::Style::Line);
        s.rate     = std::make_unique<Fader> (c, lfoParam (l, LfoP::Rate));
        s.division = std::make_unique<ChoiceBox> (c, lfoParam (l, LfoP::Div));
        s.mode     = std::make_unique<ChoiceBox> (c, lfoParam (l, LfoP::Mode));
        s.phase    = std::make_unique<Fader> (c, lfoParam (l, LfoP::Phase));
        s.delay    = std::make_unique<Fader> (c, lfoParam (l, LfoP::Delay));
        s.fade     = std::make_unique<Fader> (c, lfoParam (l, LfoP::Fade));
        s.smooth   = std::make_unique<Fader> (c, lfoParam (l, LfoP::Smooth));

        for (ParamControl* comp : { (ParamControl*) s.type.get(), (ParamControl*) s.sync.get(), (ParamControl*) s.rate.get(),
                                    (ParamControl*) s.division.get(), (ParamControl*) s.mode.get(), (ParamControl*) s.phase.get(),
                                    (ParamControl*) s.delay.get(), (ParamControl*) s.fade.get(), (ParamControl*) s.smooth.get() })
        {
            comp->setLook (Look::Stacked);
            addChildComponent (comp);
        }

        s.sync->onValueChange = [this] { updateVisibility(); };
        s.type->onValueChange = [this] { updateVisibility(); };
    }

    for (int q = 0; q < kNumSeqs; ++q)
    {
        const int index = kNumLfos + q;
        auto* chip = tabs.add (new ModChip (c, ModSrc::Seq1 + q));
        chip->setComponentID ("seqTab" + juce::String (q + 1));
        chip->tabLook = true;
        chip->setTooltip ("Click to edit step sequencer " + juce::String (q + 1) + ". Drag onto any value to modulate it.");
        chip->onClick = [this, index] { select (index); };
        addAndMakeVisible (chip);

        auto& s = seqSets[q];
        s.steps    = std::make_unique<Fader> (c, seqParam (q, SeqP::Steps));
        s.sync     = std::make_unique<Toggle> (c, seqParam (q, SeqP::Sync), juce::String(), Toggle::Style::Line);
        s.rate     = std::make_unique<Fader> (c, seqParam (q, SeqP::Rate));
        s.division = std::make_unique<ChoiceBox> (c, seqParam (q, SeqP::Div));
        s.mode     = std::make_unique<ChoiceBox> (c, seqParam (q, SeqP::Mode));
        s.dir      = std::make_unique<ChoiceBox> (c, seqParam (q, SeqP::Dir));
        s.glide    = std::make_unique<Fader> (c, seqParam (q, SeqP::Glide));
        s.swing    = std::make_unique<Fader> (c, seqParam (q, SeqP::Swing));
        s.start    = std::make_unique<Fader> (c, seqParam (q, SeqP::Start));
        for (auto* comp : s.all())
        {
            comp->setLook (Look::Stacked);
            addChildComponent (comp);
        }
        s.sync->onValueChange = [this] { updateVisibility(); };
    }

    shapes.textHeight = 9.0f;
    shapes.setTooltip ("Replace the shape with a ready-made one");
    shapes.onClick = [this] { showShapeMenu(); };
    addAndMakeVisible (shapes);
    addAndMakeVisible (editor);
    addChildComponent (stepEditor);
    ctx.addListener (this);
    select (0);
}

LfoPanel::~LfoPanel()
{
    ctx.removeListener (this);
}

void LfoPanel::select (int index)
{
    selected = juce::jlimit (0, cno::kNumLfos + cno::kNumSeqs - 1, index);
    for (int l = 0; l < tabs.size(); ++l)
    {
        tabs[l]->selected = l == selected;
        tabs[l]->repaint();
    }
    if (seqSelected()) stepEditor.setSeq (selected - cno::kNumLfos);
    else               editor.setLfo (selected);
    editor.setVisible (! seqSelected());
    stepEditor.setVisible (seqSelected());
    shapes.setButtonText (seqSelected() ? "PATTERNS" : "SHAPES");
    shapes.setTooltip (seqSelected() ? "Replace the steps with a ready-made pattern" : "Replace the shape with a ready-made one");
    resized();
    updateVisibility();
    patchChanged();
}

juce::String LfoPanel::drives() const
{
    const auto& m = ctx.patch().matrix;
    const int source = selectedSource();
    juce::StringArray names;
    int more = 0;
    for (int i = 0; i < m.count; ++i)
    {
        if (m.c[i].source != source || ! juce::isPositiveAndBelow ((int) m.c[i].dest, cno::kNumParams))
            continue;
        const juce::String name = toJuce (cno::paramInfo (m.c[i].dest).label);
        if (names.contains (name))
            continue;
        if (names.size() < 3) names.add (name);
        else                  ++more;
    }
    if (names.isEmpty())
        return "Drag onto a value to use it";
    return "Drives " + names.joinIntoString (", ") + (more > 0 ? " +" + juce::String (more) : juce::String());
}

void LfoPanel::patchChanged()
{
    const juce::String d = drives();
    if (d != drivesText)
    {
        drivesText = d;
        repaint (0, 0, getWidth(), 18);
    }
}

void LfoPanel::paint (juce::Graphics& g)
{
    const float left = (float) shapes.getRight() + 12.0f;
    drawLabel (g, drivesText, juce::Rectangle<float> (left, 0.0f, (float) getWidth() - left, 18.0f), col::slate, juce::Justification::centredRight);
}

void LfoPanel::updateVisibility()
{
    for (int l = 0; l < cno::kNumLfos; ++l)
    {
        auto& s = sets[l];
        if (s.smooth == nullptr)
            continue;                       // still being built
        const bool shown = l == selected;
        const bool synced = s.sync->isOn();
        s.type->setVisible (shown);
        s.sync->setVisible (shown);
        s.mode->setVisible (shown);
        s.phase->setVisible (shown);
        s.delay->setVisible (shown);
        s.fade->setVisible (shown);
        s.smooth->setVisible (shown);
        s.rate->setVisible (shown && ! synced);
        s.division->setVisible (shown && synced);
    }

    for (int q = 0; q < cno::kNumSeqs; ++q)
    {
        auto& s = seqSets[q];
        if (s.start == nullptr)
            continue;
        const bool shown = selected == cno::kNumLfos + q;
        for (auto* comp : s.all())
            comp->setVisible (shown);
        s.rate->setVisible (shown && ! s.sync->isOn());
        s.division->setVisible (shown && s.sync->isOn());
    }

    if (seqSelected())
        shapes.setEnabled (true);
    else if (sets[selected].type != nullptr)
        shapes.setEnabled (juce::roundToInt (sets[selected].type->value()) == cno::LfoType::Shape);
}

void LfoPanel::resized()
{
    Panel::resized();
    int tabsEnd = layOutTabs (tabs);
    for (int i = cno::kNumLfos; i < tabs.size(); ++i)          // a gap between the LFOs and the sequencers
        tabs[i]->setTopLeftPosition (tabs[i]->getX() + 10, 0);
    tabsEnd += 10;
    shapes.setBounds (tabsEnd + 16, 0, seqSelected() ? 66 : 56, 17);
    editor.setBounds (0, 24, getWidth(), 84);
    stepEditor.setBounds (0, 24, getWidth(), 84);
    for (auto& s : seqSets)
    {
        if (s.start == nullptr) continue;
        layOutRow ({ s.steps.get(), s.sync.get(), s.rate.get(), s.mode.get(), s.dir.get(), s.glide.get(), s.swing.get(), s.start.get() },
                   getWidth(), 116, 46, 8);
        s.division->setBounds (s.rate->getBounds());
    }

    for (auto& s : sets)
    {
        layOutRow ({ s.type.get(), s.sync.get(), s.rate.get(), s.mode.get(), s.phase.get(), s.delay.get(), s.fade.get(), s.smooth.get() },
                   getWidth(), 116, 46, 8);
        s.division->setBounds (s.rate->getBounds());
    }
}

void LfoPanel::showPatternMenu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<LfoPanel> self (this);
    const cno::SeqPattern now = stepEditor.pattern();
    const auto add = [&m, self] (const char* name, const cno::SeqPattern& pattern)
    {
        m.addItem (name, [self, pattern] { if (self != nullptr) self->stepEditor.setPattern (pattern); });
    };
    auto& random = juce::Random::getSystemRandom();

    m.addSectionHeader ("Shapes");
    add ("Ramp up", fillSteps (now, [] (int i) { return -1.0f + 2.0f * sixteenth (i); }));
    add ("Ramp down", fillSteps (now, [] (int i) { return 1.0f - 2.0f * sixteenth (i); }));
    add ("Triangle", fillSteps (now, [] (int i) { const int k = i % 16; return -1.0f + 2.0f * (float) (k < 8 ? k : 16 - k) / 8.0f; }));
    add ("Alternate", fillSteps (now, [] (int i) { return i % 2 == 0 ? 1.0f : -1.0f; }));
    add ("Stairs, 4", fillSteps (now, [] (int i) { return -1.0f + 2.0f * (float) ((i / 4) % 4) / 3.0f; }));
    m.addSectionHeader ("Rhythm");
    add ("Gate, 8ths", fillSteps (now, [] (int i) { return i % 2 == 0 ? 1.0f : 0.0f; }));
    add ("Trance gate", fillSteps (now, [] (int i) { static const int on[16] = { 1,1,0,1, 1,0,1,1, 1,1,0,1, 0,1,1,0 }; return on[i % 16] ? 1.0f : 0.0f; }));
    add ("Off-beat", fillSteps (now, [] (int i) { return i % 4 == 2 ? 1.0f : 0.0f; }));
    m.addSectionHeader ("Random");
    add ("Random values", fillSteps (now, [&random] (int) { return std::round ((random.nextFloat() * 2.0f - 1.0f) * 8.0f) / 8.0f; }));
    {
        cno::SeqPattern p = fillSteps (now, [&random] (int) { return random.nextFloat() * 2.0f - 1.0f; });
        for (auto& slide : p.slide) slide = true;
        add ("Random, gliding", p);
    }
    {
        cno::SeqPattern p = now;
        for (auto& chance : p.chance) chance = std::round ((0.25f + 0.75f * random.nextFloat()) * 4.0f) / 4.0f;
        add ("Random chances", p);
    }
    m.addSeparator();
    {
        cno::SeqPattern p = now;
        for (auto& chance : p.chance) chance = 1.0f;
        for (auto& slide : p.slide) slide = false;
        add ("All steps fire, no slides", p);
    }
    add ("Clear", cno::SeqPattern::blank());

    m.showMenuAsync (menuOptions (&shapes));
}

void LfoPanel::showShapeMenu()
{
    if (seqSelected())
    {
        showPatternMenu();
        return;
    }
    juce::PopupMenu m;
    juce::Component::SafePointer<LfoPanel> self (this);
    const auto add = [&m, self] (const char* name, const cno::LfoShape& shape)
    {
        m.addItem (name, [self, shape] { if (self != nullptr) self->editor.setShape (shape); });
    };

    m.addSectionHeader ("Waves");
    add ("Sine", cno::LfoShape::sine());
    add ("Triangle", cno::LfoShape::triangle());
    add ("Ramp up", cno::LfoShape::sawUp());
    add ("Ramp down", cno::LfoShape::sawDown());
    add ("Square", cno::LfoShape::square());
    m.addSectionHeader ("Curves");
    add ("Decay", cno::LfoShape::pulseDecay());
    add ("Swell", cno::LfoShape::attackSwell());
    add ("Pump", pump());
    m.addSectionHeader ("Steps");
    add ("Stairs up, 4", stairs (4, true));
    add ("Stairs up, 8", stairs (8, true));
    add ("Stairs down, 8", stairs (8, false));
    add ("Random, 8", randomSteps (8));
    add ("Random, 16", randomSteps (16));
    add ("Gate, 4", gate (4));
    add ("Gate, 8", gate (8));

    m.showMenuAsync (menuOptions (&shapes));
}

// =============================================================================================
MacroPanel::MacroPanel (UiContext& c) : Panel (c, "MACROS")
{
    titleTop = -3;
    for (int i = 0; i < cno::kNumMacros; ++i)
    {
        auto* k = faders.add (new Fader (c, cno::pid::Macro1 + i));
        k->setLook (Look::Vertical);
        k->showLabel = false;
        addAndMakeVisible (k);

        auto* chip = new MacroChip (c, cno::ModSrc::Macro1 + i, c.patch().macroName[i].toUpperCase());
        chip->plainLook = true;
        chip->setTooltip ("Drag onto any value to control it with this macro. Double-click to rename.");
        chip->onDoubleClick = [this, i] { beginRename (i); };
        chips.add (chip);
        addAndMakeVisible (chip);
    }

    // four at a time, as the envelopes and LFOs are shown one at a time
    pages.underline = true;
    pages.packed = true;
    pages.textHeight = 10.0f;
    pages.setComponentID ("macroPages");
    pages.setTitle ("Macros shown");
    pages.onSelect = [this] (int index) { showPage (index); };
    addAndMakeVisible (pages);
    showPage (0);
    ctx.addListener (this);
}

void MacroPanel::showPage (int index)
{
    page = juce::jlimit (0, (faders.size() - 1) / kPerPage, index);
    pages.setSelected (page);
    for (int i = 0; i < faders.size(); ++i)
    {
        const bool shown = i / kPerPage == page;
        faders[i]->setVisible (shown);
        chips[i]->setVisible (shown);
    }
    if (editor != nullptr && renaming / kPerPage != page)
        endRename (true);
    resized();
    repaint();
}

void MacroPanel::showMacro (int macro)
{
    if (juce::isPositiveAndBelow (macro, faders.size()))
        showPage (macro / kPerPage);
}

MacroPanel::~MacroPanel()
{
    ctx.removeListener (this);
    closing = true;
    editor.reset();
}

void MacroPanel::patchChanged()
{
    for (int i = 0; i < chips.size(); ++i)
        chips[i]->setText (ctx.patch().macroName[i].toUpperCase());
}

void MacroPanel::paint (juce::Graphics& g)
{
    Panel::paint (g);
    for (int i = 0; i < chips.size(); ++i)
    {
        if (! chips[i]->isVisible())
            continue;
        const auto chip = chips[i]->getBounds().toFloat();
        drawValue (g, modCode (cno::ModSrc::Macro1 + i), juce::Rectangle<float> (chip.getX(), chip.getBottom() + 1.0f, chip.getWidth(), 13.0f),
                   col::slate, juce::Justification::centred, 10.0f);
    }
}

void MacroPanel::resized()
{
    Panel::resized();
    const int gap = 8, n = kPerPage;
    const float w = (float) (getWidth() - gap * (n - 1)) / (float) n;
    for (int i = 0; i < faders.size(); ++i)
    {
        const int x = juce::roundToInt ((w + (float) gap) * (float) (i % n)), cw = juce::roundToInt (w);
        faders[i]->setBounds (x, 24, cw, 106);
        chips[i]->setBounds (x - gap / 2, 132, cw + gap, 15);
    }
    pages.setBounds (getWidth() - 70, titleTop, 70, kTitleHeight);
}

void MacroPanel::beginRename (int macro)
{
    if (editor != nullptr || ! juce::isPositiveAndBelow (macro, chips.size()))
        return;

    renaming = macro;
    closing = false;
    editor = std::make_unique<juce::TextEditor>();
    editor->setTitle ("Macro " + juce::String (macro + 1) + " name");
    editor->setFont (uiFont (11.0f));
    editor->setJustification (juce::Justification::centred);
    editor->setIndents (2, 2);
    editor->setInputRestrictions (24);
    editor->setText (ctx.patch().macroName[macro], false);
    editor->setSelectAllWhenFocused (true);
    editor->setBounds (chips[macro]->getBounds().expanded (2, 2));
    addAndMakeVisible (*editor);
    editor->grabKeyboardFocus();
    editor->onReturnKey = [this] { endRename (true); };
    editor->onEscapeKey = [this] { endRename (false); };
    editor->onFocusLost = [this] { endRename (true); };
}

void MacroPanel::endRename (bool keep)
{
    if (closing || editor == nullptr)
        return;

    closing = true;
    const juce::String text = editor->getText().trim();
    const int macro = renaming;
    editor->setVisible (false);
    if (keep && macro >= 0 && text.isNotEmpty())
        ctx.proc.setMacroName (macro, text);

    juce::Component::SafePointer<MacroPanel> self (this);
    juce::MessageManager::callAsync ([self]
    {
        if (self != nullptr)
        {
            self->editor.reset();
            self->closing = false;
            self->renaming = -1;
        }
    });
}

// =============================================================================================
ModBar::ModBar (UiContext& c, juce::String sectionNumber, juce::String sectionTitle, juce::String hintText)
    : number (std::move (sectionNumber)), title (std::move (sectionTitle)), hint (std::move (hintText))
{
    int numSources = 0;
    const int* sources = cno::modSourceMenuOrder (numSources);
    for (int k = 0; k < numSources; ++k)
    {
        const int s = sources[k];
        addAndMakeVisible (chips.add (new ModChip (c, s)));
    }
}

void ModBar::onSourceClicked (std::function<bool (int)> has, std::function<void (int)> click)
{
    for (auto* chip : chips)
    {
        const int s = chip->source;
        chip->onClick = has (s) ? std::function<void()> ([click, s] { click (s); }) : std::function<void()>();
        chip->invalidateAccessibilityHandler();         // (a button now, or still only a name)
    }
}

void ModBar::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawHeading (g, number, title, b);
    const float headingEnd = juce::GlyphArrangement::getStringWidth (monoFont (10.0f), number) + 10.0f
                           + juce::GlyphArrangement::getStringWidth (uiFont (11.0f, Weight::SemiBold, 0.14f), title.toUpperCase());
    const float chipsLeft = chips.isEmpty() ? b.getRight() : (float) chips.getFirst()->getX();
    drawLabel (g, hint, b.withLeft (headingEnd + 18.0f).withRight (chipsLeft - 12.0f), col::slate);
}

void ModBar::resized()
{
    int x = getWidth();
    for (int i = chips.size(); --i >= 0;)
    {
        const int w = juce::roundToInt (chips[i]->idealWidth());
        x -= w;
        chips[i]->setBounds (x, 0, w, getHeight());
        x -= 5;
    }
}

// =============================================================================================
SynthPage::SynthPage (UiContext& c) : ctx (c), scope (c), meter (c), modBar (c), envs (c), lfos (c), macros (c)
{
    using namespace cno;

    for (int o = 0; o < kNumOscs; ++o)
    {
        oscs[o] = std::make_unique<OscPanel> (c, o);
        oscs[o]->onMore = [this, o] { openOsc (oscs[o]->getFold() == OscPanel::Fold::Open ? -1 : o); };
        addAndMakeVisible (*oscs[o]);
    }
    for (int f = 0; f < kNumFilters; ++f)
    {
        filters[f] = std::make_unique<FilterPanel> (c, f);
        addAndMakeVisible (*filters[f]);
    }

    // sub and noise: one line each under the oscillators, the type under the title
    sub = std::make_unique<GridPanel> (c, "SUB", pid::SubOn);
    sub->setGrid (0, 4, 0, Fader::kLineHeight);
    sub->setColumns ({ 80, 70, 92, 78, 92, 68 }, 12);
    sub->add<ChoiceBox> (-1, -1, 0, 1, pid::SubShape, juce::String()).compact = true;
    sub->num (0, 1, pid::SubOctave);
    sub->fader (0, 2, pid::SubLevel);
    sub->fader (0, 3, pid::SubPan);
    sub->fader (0, 4, pid::SubFilterBal, "F1/F2");
    sub->add<Toggle> (-1, 0, 5, 1, pid::SubDirect, juce::String ("DIRECT"), Toggle::Style::Pill);

    noise = std::make_unique<GridPanel> (c, "NOISE", pid::NoiseOn);
    noise->setGrid (0, 4, 0, Fader::kLineHeight);
    noise->setColumns ({ 76, 72, 60, 76, 70, 76, 56 }, 9);
    noise->add<ChoiceBox> (-1, -1, 0, 1, pid::NoiseType, juce::String()).compact = true;
    noise->fader (0, 1, pid::NoiseLevel);
    noise->fader (0, 2, pid::NoisePan);
    noise->fader (0, 3, pid::NoiseColor);
    noise->fader (0, 4, pid::NoiseWidth);
    noise->fader (0, 5, pid::NoiseFilterBal, "F1/F2");
    noise->add<Toggle> (-1, 0, 6, 1, pid::NoiseDirect, juce::String ("DIRECT"), Toggle::Style::Pill);

    amp = std::make_unique<GridPanel> (c, juce::String());
    amp->setGrid (0, 0, kOutW, Fader::kLineHeight, 37);
    amp->fader (0, 0, pid::AmpLevel);
    amp->fader (1, 0, pid::VoicePan);
    amp->fader (2, 0, pid::VelSens);
    amp->fader (3, 0, pid::FilterRouting, "PAR / SER");

    arp = std::make_unique<GridPanel> (c, "ARP", pid::ArpOn);
    arp->titleTop = -3;
    arp->setGrid (0, 24, 174, Fader::kRowHeight, 23);
    arp->choice (0, 0, 1, pid::ArpMode);
    arp->choice (1, 0, 1, pid::ArpRate);
    arp->num (2, 0, pid::ArpOctaves);
    arp->fader (3, 0, pid::ArpGate);
    arp->fader (4, 0, pid::ArpSwing);
    arp->toggle (5, 0, pid::ArpHold);
    arp->setLookAll (Look::Row);

    for (auto* p : { sub.get(), noise.get(), amp.get(), arp.get() })
        addAndMakeVisible (p);

    addAndMakeVisible (scope);
    addAndMakeVisible (meter);
    addAndMakeVisible (modBar);
    addAndMakeVisible (envs);
    addAndMakeVisible (lfos);
    addAndMakeVisible (macros);

    // a click on an envelope, LFO, sequencer or macro shows it in its panel; the other sources have none
    modBar.onSourceClicked ([] (int source)
                            {
                                return (source >= ModSrc::Env1 && source <= ModSrc::Env4) || (source >= ModSrc::Lfo1 && source <= ModSrc::Lfo4)
                                    || (source >= ModSrc::Seq1 && source <= ModSrc::Seq2)
                                    || (source >= ModSrc::Macro1 && source < ModSrc::Macro1 + kNumMacros);
                            },
                            [this] (int source)
                            {
                                if (source >= ModSrc::Env1 && source <= ModSrc::Env4) envs.select (source - ModSrc::Env1);
                                if (source >= ModSrc::Lfo1 && source <= ModSrc::Lfo4) lfos.select (source - ModSrc::Lfo1);
                                if (source >= ModSrc::Seq1 && source <= ModSrc::Seq2) lfos.select (kNumLfos + source - ModSrc::Seq1);
                                if (source >= ModSrc::Macro1 && source < ModSrc::Macro1 + kNumMacros) macros.showMacro (source - ModSrc::Macro1);
                            });

    openOsc (ctx.proc.uiOpenOsc.load());
}

void SynthPage::openOsc (int index)
{
    index = juce::jlimit (-1, cno::kNumOscs - 1, index);
    ctx.proc.uiOpenOsc.store (index);
    for (int o = 0; o < cno::kNumOscs; ++o)
        oscs[o]->setFold (index < 0 ? OscPanel::Fold::Normal : (o == index ? OscPanel::Fold::Open : OscPanel::Fold::Folded));
    resized();
}

void SynthPage::paint (juce::Graphics& g)
{
    // section headings with a hairline under them
    const auto heading = [&g] (const char* number, const char* title, int x, int w)
    {
        drawHeading (g, number, title, juce::Rectangle<float> ((float) x, 4.0f, (float) w, 24.0f));
        g.setColour (col::rule (0.2f));
        g.fillRect ((float) x, 27.0f, (float) w, 1.0f);
    };
    heading ("01", "Sources", kSourcesX, kSourcesW);
    heading ("02", "Shape", kShapeX, kShapeW);
    heading ("03", "Out", kOutX, kOutW);

    // the rules between the columns, and above 04 Motion
    g.setColour (col::ink);
    g.fillRect ((float) (kShapeX - 24), 0.0f, 1.0f, (float) kUpperHeight);
    g.fillRect ((float) (kOutX - 24), 0.0f, 1.0f, (float) kUpperHeight);
    g.fillRect (0.0f, (float) kUpperHeight, (float) getWidth(), 1.5f);
}

void SynthPage::resized()
{
    using Fold = OscPanel::Fold;
    int y = 28;
    for (auto& o : oscs)
    {
        const Fold f = o->getFold();
        const int h = f == Fold::Open ? OscPanel::kOpenHeight : (f == Fold::Folded ? OscPanel::kFoldedHeight : OscPanel::kNormalHeight);
        o->setBounds (kSourcesX, y, kSourcesW, h);
        y += h;
    }

    sub->setBounds (kSourcesX, y, kSourcesW, 39);
    noise->setBounds (kSourcesX, y + 39, kSourcesW, 39);
    for (auto* p : { sub.get(), noise.get() })
        for (auto* child : p->getChildren())
            if (auto* box = dynamic_cast<ChoiceBox*> (child); box != nullptr && box->compact)
                box->setBounds (20, 21, 60, 17);

    filters[0]->setBounds (kShapeX, 28, kShapeW, 186);
    filters[1]->setBounds (kShapeX, 214, kShapeW, 186);

    amp->setBounds (kOutX, 38, kOutW, 142);
    scope.setBounds (kOutX, 204, kOutW, 86);
    meter.setBounds (kOutX, 298, kOutW, 12);

    const int top = kUpperHeight + 12;
    modBar.setBounds (24, top, 1232, 20);
    envs.setBounds (24, top + 32, 360, 164);
    lfos.setBounds (408, top + 32, 430, 164);
    macros.setBounds (862, top + 32, 196, 164);
    arp->setBounds (1082, top + 32, 174, 164);
}

// =============================================================================================
ChartKeyboard::ChartKeyboard (juce::MidiKeyboardState& state)
    : juce::MidiKeyboardComponent (state, juce::MidiKeyboardComponent::horizontalKeyboard)
{
}

void ChartKeyboard::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool isDown, bool isOver,
                                   juce::Colour, juce::Colour)
{
    const bool night = isNightPalette();
    g.setColour (isDown ? col::buoy : (night ? juce::Colour (0xff22344a) : col::paper));     // night: lighter navy naturals
    g.fillRect (area);
    if (isOver && ! isDown)
    {
        g.setColour (col::buoy.withAlpha (0.12f));
        g.fillRect (area);
    }
    g.setColour (col::rule (0.33f));
    g.fillRect (area.getRight() - 1.0f, area.getY(), 1.0f, area.getHeight());

    const juce::String text = getWhiteNoteText (note);
    if (text.isNotEmpty())
        drawValue (g, text, area.withTrimmedBottom (5.0f).removeFromBottom (10.0f), isDown ? col::paper : col::slate,
                   juce::Justification::centred, 8.0f);
}

void ChartKeyboard::drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour)
{
    // on the night chart the sharps stay darker than the naturals, as on a piano
    const juce::Colour key = isNightPalette() ? col::paper.darker (0.6f) : col::ink;
    g.setColour (isDown ? col::buoy : (isOver ? key.interpolatedWith (col::buoy, 0.3f) : key));
    g.fillRect (area);
    g.setColour (isNightPalette() ? col::paper : col::ink);
    g.drawRect (area, 1.0f);
}

// =============================================================================================
TempoBox::TempoBox (UiContext& c) : ctx (c)
{
    setComponentID ("tempo");                           // for the tools
    setTitle ("Tempo");
    setTooltip ("Tempo for the synced LFOs, sequencers, arpeggiator and delay. Drag, or double-click to type.");
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

TempoBox::~TempoBox()
{
    closing = true;
    entry.reset();
}

juce::String TempoBox::text() const
{
    const float bpm = ctx.proc.ownTempo.load();
    return juce::exactlyEqual (bpm, std::round (bpm)) ? juce::String (juce::roundToInt (bpm)) : juce::String (bpm, 1);
}

void TempoBox::set (float bpm)
{
    const float before = ctx.proc.ownTempo.load();
    ctx.proc.setOwnTempo (bpm);
    if (juce::exactlyEqual (before, ctx.proc.ownTempo.load()))
        return;
    repaint();
    if (auto* h = getAccessibilityHandler())
        h->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
    if (onChange)
        onChange();
}

void TempoBox::paint (juce::Graphics& g)
{
    drawValue (g, text(), getLocalBounds().toFloat(), col::ink, juce::Justification::centred);
}

// A right-click, or a Control-click on a Mac, asks for a menu, and TEMPO has none to offer: it is
// not a press of the box. Dragged, it changed the tempo; twice, it opened the box to type one in.
void TempoBox::mouseDown (const juce::MouseEvent& e)
{
    menuPress = e.mods.isPopupMenu();
    if (menuPress)
        return;
    dragStart = ctx.proc.ownTempo.load();
    if (e.mods.isAltDown())                             // as on every fader
        startTextEntry();
}

void TempoBox::mouseDrag (const juce::MouseEvent& e)
{
    if (menuPress)
        return;
    const float perPixel = e.mods.isShiftDown() ? 0.1f : 0.5f;     // up is faster
    const float moved = (float) -e.getDistanceFromDragStartY() * perPixel;
    set (e.mods.isShiftDown() ? dragStart + moved : dragStart + std::round (moved));
}

void TempoBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        startTextEntry();
}

void TempoBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (! juce::exactlyEqual (w.deltaY, 0.0f))
        set (std::round (ctx.proc.ownTempo.load()) + (w.deltaY > 0.0f ? 1.0f : -1.0f));
}

void TempoBox::startTextEntry()
{
    auto* root = uiRoot (this);
    if (root == nullptr || entry != nullptr)
        return;

    closing = false;
    entry = std::make_unique<juce::TextEditor>();
    entry->setTitle ("Tempo");                          // (for a screen reader, as every text box has one)
    entry->setFont (monoFont (12.0f));
    entry->setJustification (juce::Justification::centred);
    entry->setIndents (2, 2);
    entry->setInputRestrictions (6, "0123456789.,");
    entry->setText (text(), false);
    entry->setSelectAllWhenFocused (true);
    const auto place = root->getLocalArea (this, getLocalBounds());
    entry->setBounds (juce::Rectangle<int> (juce::jmax (60, place.getWidth()), 22).withCentre (place.getCentre())
                          .constrainedWithin (root->getLocalBounds()));
    root->addAndMakeVisible (*entry);
    entry->grabKeyboardFocus();

    entry->onReturnKey = [this]
    {
        const juce::String typed = entry->getText().trim().replaceCharacter (',', '.');
        const double bpm = typed.getDoubleValue();
        if (! typed.containsOnly ("0123456789.") || typed.isEmpty() || bpm < CnoidalProcessor::kMinTempo || bpm > CnoidalProcessor::kMaxTempo)
        {
            if (ctx.showMessage)
                ctx.showMessage ("The tempo goes from " + juce::String (juce::roundToInt (CnoidalProcessor::kMinTempo)) + " to "
                                 + juce::String (juce::roundToInt (CnoidalProcessor::kMaxTempo)) + " beats a minute");
            entry->selectAll();
            return;
        }
        set ((float) bpm);
        closeTextEntry();
    };
    entry->onEscapeKey = [this] { closeTextEntry(); };
    entry->onFocusLost = [this] { closeTextEntry(); };
}

void TempoBox::closeTextEntry()
{
    if (closing || entry == nullptr)
        return;
    closing = true;
    entry->setVisible (false);
    juce::Component::SafePointer<TempoBox> self (this);
    juce::MessageManager::callAsync ([self]
    {
        if (self != nullptr)
        {
            self->entry.reset();
            self->closing = false;
        }
    });
}

std::unique_ptr<juce::AccessibilityHandler> TempoBox::createAccessibilityHandler()
{
    struct Value final : public juce::AccessibilityValueInterface
    {
        explicit Value (TempoBox& b) : box (b) {}
        bool isReadOnly() const override                        { return false; }
        double getCurrentValue() const override                 { return box.ctx.proc.ownTempo.load(); }
        juce::String getCurrentValueAsString() const override   { return box.text() + " BPM"; }
        void setValue (double v) override                       { box.set ((float) v); }
        void setValueAsString (const juce::String& t) override  { box.set ((float) t.getDoubleValue()); }
        AccessibleValueRange getRange() const override
        {
            return AccessibleValueRange ({ CnoidalProcessor::kMinTempo, CnoidalProcessor::kMaxTempo }, 1.0);
        }
        TempoBox& box;
    };
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider, juce::AccessibilityActions(),
                                                         juce::AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) });
}

// =============================================================================================
KeyboardStrip::KeyboardStrip (UiContext& c)
    : ctx (c),
      voice (c, {}),
      keyboard (c.proc.keyboardState),
      tempo (c)
{
    using namespace cno;
    voice.setGrid (0, 0, 132, Fader::kLineHeight, 42, 18);
    voice.choice (0, 0, 1, pid::VoiceMode);
    voice.num (0, 1, pid::PolyVoices);
    voice.fader (0, 2, pid::GlideTime);
    voice.toggle (1, 0, pid::GlideLegato);
    voice.num (1, 1, pid::BendDown, "BEND -");
    voice.num (1, 2, pid::BendUp, "BEND +");
    addAndMakeVisible (voice);

    keyboard.setOctaveForMiddleC (3);
    keyboard.clearKeyMappings();
    keyboard.setScrollButtonsVisible (false);
    keyboard.setVelocity (0.8f, true);
    keyboard.setWantsKeyboardFocus (false);
    keyboard.setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    // OCTAVE < 0 >: slides the four octaves shown, so the keys can play the whole MIDI range
    octaveDown.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), 0, colour); };
    octaveUp.drawIcon   = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (9.0f, 9.0f), 1, colour); };
    octaveDown.setComponentID ("octaveDown");           // for the tools
    octaveUp.setComponentID ("octaveUp");
    octaveDown.onClick = [this] { shiftOctave (-1); };
    octaveUp.onClick   = [this] { shiftOctave (1); };
    for (auto* b : { &octaveDown, &octaveUp })
        addAndMakeVisible (*b);
    showOctave();

    // TEMPO < 120 >: only where no host sets it
    if (ctx.proc.showsOwnTempo())
    {
        tempoDown.drawIcon = octaveDown.drawIcon;
        tempoUp.drawIcon = octaveUp.drawIcon;
        tempoDown.setComponentID ("tempoDown");
        tempoUp.setComponentID ("tempoUp");
        tempoDown.setTitle ("Tempo down");
        tempoUp.setTitle ("Tempo up");
        tempoDown.setTooltip ("One beat a minute slower");
        tempoUp.setTooltip ("One beat a minute faster");
        tempoDown.onClick = [this] { tempo.set (std::ceil (ctx.proc.ownTempo.load()) - 1.0f); };
        tempoUp.onClick   = [this] { tempo.set (std::floor (ctx.proc.ownTempo.load()) + 1.0f); };
        tempo.onChange = [this] { showTempo(); };
        for (juce::Component* t : { (juce::Component*) &tempoDown, (juce::Component*) &tempo, (juce::Component*) &tempoUp })
            addAndMakeVisible (t);
        showTempo();
    }

    // TUNING: a scale and keyboard mapping, built in or from Scala files
    tuning.setComponentID ("tuning");
    tuning.onClick = [this] { showTuningMenu(); };
    addAndMakeVisible (tuning);
    showTuning();
    ctx.addListener (this);
}

void KeyboardStrip::patchChanged()
{
    showTuning();
}

void KeyboardStrip::showTuning()
{
    const juce::String scale = ctx.proc.scaleName(), map = ctx.proc.keyMapName();
    const bool usual = scale.isEmpty() && map.isEmpty(), kept = CnoidalProcessor::keepsTuning();
    const juce::String now = (scale.isEmpty() ? juce::String ("12 equal steps") : scale) + (map.isEmpty() ? juce::String() : ", mapped by " + map);
    if (tuning.lit != ! usual || (tuning.drawIcon != nullptr) != kept)
    {
        tuning.lit = ! usual;
        // a small padlock after the word while the tuning is kept when a preset loads
        tuning.drawIcon = ! kept ? std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)>()
                                 : [] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c)
        {
            g.setColour (c);
            g.setFont (uiFont (10.0f, Weight::SemiBold, 0.1f));
            g.drawText ("TUNING", b.withTrimmedRight (11.0f).reduced (4.0f, 0.0f), juce::Justification::centred, true);
            const juce::Rectangle<float> body (b.getRight() - 12.0f, b.getCentreY() - 1.0f, 6.0f, 5.0f);
            g.fillRoundedRectangle (body, 1.0f);
            juce::Path shackle;
            shackle.addCentredArc (body.getCentreX(), body.getY(), 2.0f, 2.5f, 0.0f, -juce::MathConstants<float>::halfPi,
                                   juce::MathConstants<float>::halfPi, true);
            g.strokePath (shackle, juce::PathStrokeType (1.0f));
        };
        tuning.repaint();
    }
    tuning.setTooltip ("Tuning: " + now + (kept ? ", kept when a preset loads" : juce::String())
                       + ". Click to choose a scale or load a Scala file.");
    tuning.setTitle ("Tuning: " + now + (kept ? ", kept" : juce::String()));
}

void KeyboardStrip::showTuningMenu()
{
    const juce::String scale = ctx.proc.scaleName(), map = ctx.proc.keyMapName();
    juce::Component::SafePointer<KeyboardStrip> self (this);
    const auto use = [self] (const juce::String& error)
    {
        if (self == nullptr) return;
        self->showTuning();
        if (error.isNotEmpty() && self->ctx.showMessage)
            self->ctx.showMessage (error);
    };

    juce::PopupMenu m;
    const bool kept = CnoidalProcessor::keepsTuning();
    m.addItem ("Keep my tuning when a preset loads", true, kept, [self, kept]
    {
        CnoidalProcessor::setKeepsTuning (! kept);
        if (self != nullptr) self->showTuning();
    });
    m.addSectionHeader ("Scale");
    m.addItem ("12 equal steps (as usual)", true, scale.isEmpty(), [self, use] { if (self != nullptr) { self->ctx.proc.resetScale(); use ({}); } });
    bool builtIn = false;
    for (const auto& s : cno::builtInScales())
    {
        const juce::String name (s.name), text (s.scl);
        builtIn = builtIn || name == scale;
        m.addItem (name, true, name == scale, [self, use, name, text] { if (self != nullptr) use (self->ctx.proc.setScale (text, name)); });
    }
    if (scale.isNotEmpty() && ! builtIn)
        m.addItem (scale, false, true, [] {});
    m.addItem ("Load a Scala scale (.scl)...", [self] { if (self != nullptr) self->chooseTuningFile (false); });
    m.addSectionHeader ("Keyboard mapping");
    m.addItem ("Middle C plays the first note", true, map.isEmpty(), [self, use] { if (self != nullptr) { self->ctx.proc.resetKeyMap(); use ({}); } });
    if (map.isNotEmpty())
        m.addItem (map, false, true, [] {});
    m.addItem ("Load a keyboard mapping (.kbm)...", [self] { if (self != nullptr) self->chooseTuningFile (true); });
    m.showMenuAsync (menuOptions (&tuning));
}

void KeyboardStrip::chooseTuningFile (bool keyMap)
{
    chooser = std::make_unique<juce::FileChooser> (keyMap ? "Load a Scala keyboard mapping" : "Load a Scala scale",
                                                   juce::File::getSpecialLocation (juce::File::userHomeDirectory), keyMap ? "*.kbm" : "*.scl");
    juce::Component::SafePointer<KeyboardStrip> self (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [self] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (self == nullptr || ! file.existsAsFile())
                                  return;
                              const juce::String error = self->ctx.proc.loadTuningFile (file);
                              self->showTuning();
                              if (self->ctx.showMessage)
                                  self->ctx.showMessage (error.isNotEmpty() ? error : "Tuning: " + file.getFileNameWithoutExtension());
                          });
}

void KeyboardStrip::showTempo()
{
    const float bpm = ctx.proc.ownTempo.load();
    tempoDown.setEnabled (bpm > CnoidalProcessor::kMinTempo);
    tempoUp.setEnabled (bpm < CnoidalProcessor::kMaxTempo);
    repaint();
}

void KeyboardStrip::shiftOctave (int delta)
{
    const int limit = CnoidalProcessor::kKeyboardOctaveLimit;
    const int octave = juce::jlimit (-limit, limit, ctx.proc.uiKeyboardOctave.load() + delta);
    if (octave == ctx.proc.uiKeyboardOctave.load())
        return;
    ctx.proc.uiKeyboardOctave.store (octave);
    showOctave();
}

void KeyboardStrip::showOctave()
{
    const int limit = CnoidalProcessor::kKeyboardOctaveLimit;
    const int octave = juce::jlimit (-limit, limit, ctx.proc.uiKeyboardOctave.load());
    const int lowest = 36 + 12 * octave;                // C1 at 0
    keyboard.setAvailableRange (lowest, lowest + 48);
    keyboard.setLowestVisibleKey (lowest);              // (setAvailableRange keeps the old first key when it is still in range)

    const auto name = [] (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 3); };
    const juce::String range = name (lowest) + " to " + name (lowest + 48);
    octaveDown.setEnabled (octave > -limit);
    octaveUp.setEnabled (octave < limit);
    octaveDown.setTooltip ("Keyboard an octave lower (now " + range + ")");
    octaveUp.setTooltip ("Keyboard an octave higher (now " + range + ")");
    octaveDown.setTitle ("Keyboard octave down");
    octaveUp.setTitle ("Keyboard octave up");
    repaint();
}

// A key still held with the mouse when the window closes is let go: the keyboard itself does not,
// and the note went on sounding with nothing left to release it.
KeyboardStrip::~KeyboardStrip()
{
    ctx.removeListener (this);
    ctx.proc.releaseClickedKeys();
}

void KeyboardStrip::paint (juce::Graphics& g)
{
    g.setColour (col::ink);
    g.fillRect (0.0f, 0.0f, (float) getWidth(), 1.5f);
    drawHeading (g, juce::String (number).paddedLeft ('0', 2), "Play", juce::Rectangle<float> (24.0f, 8.0f, 300.0f, 24.0f));

    const int octave = ctx.proc.uiKeyboardOctave.load();
    drawLabel (g, "OCTAVE", octaveLabel, col::slate, juce::Justification::centredRight);
    if (tempo.isVisible())
        drawLabel (g, "TEMPO", tempoLabel, col::slate, juce::Justification::centredRight);
    drawValue (g, octave > 0 ? "+" + juce::String (octave) : juce::String (octave), octaveValue, col::ink, juce::Justification::centred);
}

void KeyboardStrip::paintOverChildren (juce::Graphics& g)
{
    g.setColour (col::ink);
    g.drawRect (keyboard.getBounds().toFloat().expanded (0.75f), 1.5f);
}

void KeyboardStrip::resized()
{
    voice.setBounds (24, 42, 432, 92);
    octaveUp.setBounds (434, 9, 22, 22);                // on the heading's line, over the right of the voice settings
    octaveValue = { 404.0f, 9.0f, 30.0f, 22.0f };
    octaveDown.setBounds (382, 9, 22, 22);
    octaveLabel = { 300.0f, 9.0f, 78.0f, 22.0f };
    tempoUp.setBounds (270, 9, 22, 22);                 // TEMPO < 120 > before it, in the standalone app
    tempo.setBounds (226, 9, 44, 22);
    tempoDown.setBounds (204, 9, 22, 22);
    tempoLabel = { 130.0f, 9.0f, 70.0f, 22.0f };
    tuning.setBounds (90, 9, 60, 22);                   // after the heading (and before TEMPO's label, which is set right)
    const juce::Rectangle<int> keys (480, 12, getWidth() - 480 - 24, getHeight() - 12 - 14);
    keyboard.setBounds (keys);
    keyboard.setKeyWidth ((float) keys.getWidth() / 29.0f);         // 29 white keys, C to C four octaves up
    keyboard.setBlackNoteWidthProportion (0.58f);
    keyboard.setBlackNoteLengthProportion (0.6f);
}

} // namespace cnoidal
