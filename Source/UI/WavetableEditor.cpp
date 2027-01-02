// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "WavetableEditor.h"

#include "Plugin/Library.h"

namespace cnoidal
{

namespace
{
    constexpr int kN = TableDraft::kFrameSize;
    constexpr int kBars = TableDraft::kNumBars;
    constexpr int kDrawSteps = 32;                          // the grid that Shift draws on
    constexpr int kMaxSteps = 60, kMaxStepFrames = 4096;    // how far back the editor's own undo goes
    constexpr juce::uint32 kPreviewEveryMs = 60;            // how often, at most, the oscillator is given the drawing to play
    const juce::Identifier kListeningIsCurrent ("listeningIsCurrent");

    // The bars run from -60 dB at the bottom to +3 dB at the top (the fundamental of a square
    // wave at full level is a little over 0 dB). The bottom itself means "none at all".
    constexpr float kBarFloorDb = -60.0f, kBarTopDb = 3.0f;

    float barHeight (float level) noexcept
    {
        if (level <= 1.0e-4f)
            return 0.0f;
        const float db = 20.0f * std::log10 (level);
        return juce::jlimit (0.0f, 1.0f, (db - kBarFloorDb) / (kBarTopDb - kBarFloorDb));
    }

    float barLevel (float height) noexcept
    {
        if (height <= 0.02f)
            return 0.0f;
        return std::pow (10.0f, (kBarFloorDb + juce::jlimit (0.0f, 1.0f, height) * (kBarTopDb - kBarFloorDb)) / 20.0f);
    }

    juce::Path strokeOf (const juce::Path& p, float thickness)
    {
        juce::Path out;
        juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (out, p);
        return out;
    }

    void styleButton (FlatButton& b)
    {
        b.textHeight = 10.0f;
        b.weight = Weight::SemiBold;
    }
}

// =============================================================================================
// The frame that is being edited, as a line that can be drawn on.
class WavetableEditor::WaveView : public juce::Component
{
public:
    explicit WaveView (WavetableEditor& e) : owner (e)
    {
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
    }

    juce::Rectangle<float> plot() const   { return getLocalBounds().toFloat().reduced (1.0f, 18.0f); }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const auto pl = plot();
        const float mid = pl.getCentreY(), amp = pl.getHeight() * 0.5f;

        for (int i = 1; i < 8; ++i)
            chart::dottedDown (g, std::round (pl.getX() + pl.getWidth() * (float) i / 8.0f), b.getY() + 2.0f, b.getBottom() - 2.0f, col::rule (0.3f));
        for (float level : { -0.5f, 0.5f })
            chart::dotted (g, b.getX() + 2.0f, b.getRight() - 2.0f, std::round (mid - level * amp), col::rule (0.3f));
        g.setColour (col::rule (0.4f));
        g.fillRect (b.getX(), std::round (mid), b.getWidth(), 1.0f);

        // the wave's line and the area under it: worked out again only when the wave or the size
        // has changed, not each time the pen moves
        const float* x = owner.draft.frame (owner.frame);
        if (drawnBounds != getLocalBounds() || drawnWave.size() != (size_t) kN || ! std::equal (x, x + kN, drawnWave.begin()))
        {
            drawnBounds = getLocalBounds();
            drawnWave.assign (x, x + kN);
            juce::Path line;
            for (int n = 0; n <= kN; ++n)                   // one sample past the end: the cycle closing on itself
            {
                const float px = pl.getX() + pl.getWidth() * (float) n / (float) kN;
                const float py = mid - juce::jlimit (-1.0f, 1.0f, x[n % kN]) * amp;
                if (n == 0) line.startNewSubPath (px, py); else line.lineTo (px, py);
            }
            drawnUnder = line;
            drawnUnder.lineTo (pl.getRight(), b.getBottom());
            drawnUnder.lineTo (pl.getX(), b.getBottom());
            drawnUnder.closeSubPath();
            drawnLine = strokeOf (line, 1.6f);
        }
        chart::hatch (g, drawnUnder, col::rule (0.13f));
        g.setColour (col::ink);
        g.fillPath (drawnLine);

        // the pen: where the mouse is, or the crest of the wave
        const int at = penAt();
        const float cx = pl.getX() + pl.getWidth() * (float) at / (float) kN, cy = mid - juce::jlimit (-1.0f, 1.0f, x[at]) * amp;
        g.setColour (col::buoy);
        for (float y = cy + 6.0f; y < b.getBottom() - 1.0f; y += 6.0f)
            g.fillRect (std::round (cx), y, 1.0f, 3.0f);
        g.setColour (col::paper);
        g.fillEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f);
        g.setColour (col::buoy);
        g.drawEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.6f);

        g.setColour (col::slate);
        g.setFont (monoFont (8.0f));
        g.drawText ("+1", juce::Rectangle<float> (b.getX() + 6.0f, b.getY() + 4.0f, 30.0f, 12.0f), juce::Justification::centredLeft, false);
        g.drawText ("0", juce::Rectangle<float> (b.getX() + 6.0f, mid - 14.0f, 30.0f, 12.0f), juce::Justification::centredLeft, false);
        g.drawText (juce::String::fromUTF8 ("\xe2\x88\x92" "1"), juce::Rectangle<float> (b.getX() + 6.0f, b.getBottom() - 15.0f, 30.0f, 12.0f), juce::Justification::centredLeft, false);
        g.drawText (juce::String::fromUTF8 ("360\xc2\xb0"), juce::Rectangle<float> (b.getRight() - 46.0f, b.getBottom() - 15.0f, 36.0f, 12.0f), juce::Justification::centredRight, false);

        g.setColour (col::rule (0.4f));
        g.drawRect (b, 1.0f);
    }

    void mouseMove (const juce::MouseEvent& e) override   { movePen (e.position.x); }
    void mouseExit (const juce::MouseEvent&) override     { movePen (-1.0f); }

    // A right-click (or Ctrl-click) draws nothing: it drew like the left button.
    void mouseDown (const juce::MouseEvent& e) override
    {
        drawing = ! e.mods.isPopupMenu();
        if (! drawing)
            return;
        owner.beginStroke();
        last = toWave (e.position);
        const float half = 0.5f / juce::jmax (1.0f, plot().getWidth());
        stroke ({ last.x - half, last.y }, { last.x + half, last.y }, e.mods.isShiftDown());
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! drawing)
        {
            movePen (e.position.x);
            return;
        }
        hoverX = e.position.x;
        const auto now = toWave (e.position);
        stroke (last, now, e.mods.isShiftDown());
        last = now;
    }

    void mouseUp (const juce::MouseEvent&) override      { drawing = false; }

private:
    // The pen marks one point of the wave: where the mouse is, or else the crest.
    int penAt() const
    {
        const auto pl = plot();
        if (hoverX >= 0.0f)
            return juce::jlimit (0, kN - 1, juce::roundToInt ((hoverX - pl.getX()) / pl.getWidth() * (float) kN));
        const float* x = owner.draft.frame (owner.frame);
        int at = 0;
        for (int n = 1; n < kN; ++n)
            if (x[n] > x[at]) at = n;
        return at;
    }

    // what the pen covers, at that point: its ring and the dashes below it
    juce::Rectangle<int> penArea (int at) const
    {
        const auto pl = plot();
        const float* x = owner.draft.frame (owner.frame);
        const float cx = pl.getX() + pl.getWidth() * (float) at / (float) kN;
        const float cy = pl.getCentreY() - juce::jlimit (-1.0f, 1.0f, x[at]) * pl.getHeight() * 0.5f;
        return juce::Rectangle<float> (cx - 7.0f, cy - 7.0f, 14.0f, (float) getHeight() - (cy - 7.0f)).getSmallestIntegerContainer();
    }

    // A move of the mouse redraws where the pen was and where it is now, not the whole wave.
    void movePen (float x)
    {
        const int before = penAt();
        hoverX = x;
        const int after = penAt();
        if (after != before)
        {
            repaint (penArea (before));
            repaint (penArea (after));
        }
    }

    juce::Point<float> toWave (juce::Point<float> p) const
    {
        const auto pl = plot();
        return { juce::jlimit (0.0f, 1.0f, (p.x - pl.getX()) / pl.getWidth()),
                 juce::jlimit (-1.0f, 1.0f, (pl.getCentreY() - p.y) / (pl.getHeight() * 0.5f)) };
    }

    void stroke (juce::Point<float> a, juce::Point<float> b, bool steps)
    {
        if (steps)
        {
            // every step the pen passed over, at the height it had there
            const float span = std::abs (b.x - a.x);
            const int count = 1 + (int) std::ceil (span * (float) kDrawSteps * 2.0f);
            for (int i = 0; i <= count; ++i)
            {
                const float t = (float) i / (float) count;
                const float y = std::round ((a.y + (b.y - a.y) * t) * 8.0f) / 8.0f;
                owner.draft.drawStep (owner.frame, a.x + (b.x - a.x) * t, y, kDrawSteps);
            }
        }
        else
            owner.draft.draw (owner.frame, a.x, a.y, b.x, b.y);
        owner.strokeChanged();
    }

    WavetableEditor& owner;
    juce::Point<float> last;
    float hoverX = -1.0f;
    bool drawing = false;                               // pressed with the left button
    juce::Rectangle<int> drawnBounds;                   // the line and the area under it, as last worked out
    std::vector<float> drawnWave;
    juce::Path drawnLine, drawnUnder;
};

// =============================================================================================
// The first 64 harmonics of that frame as bars that can be dragged.
class WavetableEditor::BarView : public juce::Component
{
public:
    explicit BarView (WavetableEditor& e) : owner (e) {}

    juce::Rectangle<float> plot() const   { return getLocalBounds().toFloat().withTrimmedTop (6.0f).withTrimmedBottom (18.0f).reduced (5.0f, 0.0f); }

    // Each harmonic is a sounding: a stem as tall as its level, with a ring on top.
    void paint (juce::Graphics& g) override
    {
        const auto pl = plot();
        const float slot = pl.getWidth() / (float) kBars;

        g.setColour (col::rule (0.4f));
        g.fillRect (0.0f, pl.getBottom(), (float) getWidth(), 1.0f);

        float levels[kBars];
        owner.draft.harmonics (owner.frame, levels);
        for (int i = 0; i < kBars; ++i)
        {
            const float h = juce::jmax (4.0f, barHeight (levels[i]) * pl.getHeight());
            const float x = std::round (pl.getX() + slot * ((float) i + 0.5f));
            const auto colour = i == hover ? col::buoy : col::ink;
            g.setColour (colour);
            g.fillRect (x - 0.6f, pl.getBottom() - h, 1.2f, h);
            g.setColour (col::paper);
            g.fillEllipse (x - 3.5f, pl.getBottom() - h - 3.5f, 7.0f, 7.0f);
            g.setColour (colour);
            g.drawEllipse (x - 3.5f, pl.getBottom() - h - 3.5f, 7.0f, 7.0f, 1.3f);
        }

        for (int number : { 1, 16, 32, 48, 64 })
        {
            const float x = pl.getX() + slot * ((float) number - 0.5f);
            const auto just = number == 1 ? juce::Justification::centredLeft : (number == 64 ? juce::Justification::centredRight : juce::Justification::centred);
            const float left = number == 1 ? 0.0f : (number == 64 ? (float) getWidth() - 40.0f : x - 20.0f);
            drawValue (g, juce::String (number), juce::Rectangle<float> (left, pl.getBottom() + 4.0f, 40.0f, 12.0f), col::slate, just, 9.0f);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override     { setHover (barAt (e.position.x)); }
    void mouseExit (const juce::MouseEvent&) override       { setHover (-1); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        drawing = ! e.mods.isPopupMenu();                   // (as on the wave: a right-click sets nothing)
        if (! drawing)
            return;
        owner.beginStroke();
        lastBar = barAt (e.position.x);
        lastHeight = heightAt (e.position.y);
        set (lastBar, lastBar, lastHeight, lastHeight);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int bar = barAt (e.position.x);
        if (! drawing)
        {
            setHover (bar);
            return;
        }
        const float height = heightAt (e.position.y);
        set (lastBar, bar, lastHeight, height);
        lastBar = bar;
        lastHeight = height;
        setHover (bar);
    }

    void mouseUp (const juce::MouseEvent&) override         { drawing = false; }

private:
    int barAt (float x) const
    {
        const auto pl = plot();
        return juce::jlimit (0, kBars - 1, (int) std::floor ((x - pl.getX()) / pl.getWidth() * (float) kBars));
    }

    float heightAt (float y) const
    {
        const auto pl = plot();
        return juce::jlimit (0.0f, 1.0f, (pl.getBottom() - y) / pl.getHeight());
    }

    // every bar between the last position of the mouse and this one, so that a quick sweep misses none
    void set (int fromBar, int toBar, float fromHeight, float toHeight)
    {
        const int step = toBar >= fromBar ? 1 : -1, count = std::abs (toBar - fromBar);
        for (int i = 0; i <= count; ++i)
        {
            const float t = count > 0 ? (float) i / (float) count : 1.0f;
            owner.draft.setHarmonic (owner.frame, fromBar + i * step + 1, barLevel (fromHeight + (toHeight - fromHeight) * t));
        }
        owner.strokeChanged();
    }

    void setHover (int bar)
    {
        if (bar != hover)
        {
            hover = bar;
            repaint();
        }
    }

    WavetableEditor& owner;
    int hover = -1, lastBar = 0;
    float lastHeight = 0.0f;
    bool drawing = false;
};

// =============================================================================================
// Every frame of the table, small, in a row. Click one to edit it.
class WavetableEditor::FrameStrip : public juce::Component
{
public:
    explicit FrameStrip (WavetableEditor& e) : owner (e) {}

    static constexpr int kThumb = 32, kGap = 6, kThumbHeight = 27;

    void paint (juce::Graphics& g) override
    {
        const int count = owner.draft.numFrames();
        for (int f = juce::jmax (0, scroll / (kThumb + kGap)); f < count; ++f)
        {
            const auto r = thumb (f).toFloat();
            if (r.getRight() > (float) getWidth())
                break;                                      // whole frames only: the rest are a scroll away

            const bool selected = f == owner.frame;
            const auto box = r.withHeight ((float) kThumbHeight);
            const auto pl = box.reduced (3.0f, 5.0f);
            const float* x = owner.draft.frame (f);
            juce::Path line;
            const int points = 40;
            for (int i = 0; i <= points; ++i)
            {
                const float px = pl.getX() + pl.getWidth() * (float) i / (float) points;
                const float py = pl.getCentreY() - juce::jlimit (-1.0f, 1.0f, x[(i * kN / points) % kN]) * pl.getHeight() * 0.5f;
                if (i == 0) line.startNewSubPath (px, py); else line.lineTo (px, py);
            }
            g.setColour (col::ink);
            g.fillPath (strokeOf (line, 1.0f));

            g.setColour (selected ? col::buoy : col::rule (0.4f));
            g.drawRect (box, selected ? 1.5f : 1.0f);
            drawValue (g, juce::String (f + 1), r.withTop (box.getBottom() + 2.0f).withHeight (14.0f), selected ? col::buoyText : col::slate,
                       juce::Justification::centred, 9.0f, selected ? Weight::SemiBold : Weight::Medium);
        }
    }

    // the frames that can be seen without scrolling
    juce::Range<int> visibleFrames() const
    {
        const int first = scroll / (kThumb + kGap);
        const int last = juce::jmin (owner.draft.numFrames(), (scroll + getWidth() + kGap) / (kThumb + kGap));
        return { first, juce::jmax (first, last) };
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int f = (e.x + scroll) / (kThumb + kGap);
        if (juce::isPositiveAndBelow (f, owner.draft.numFrames()) && thumb (f).contains (e.getPosition()))
            owner.selectFrame (f);
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        const float delta = std::abs (wheel.deltaX) > std::abs (wheel.deltaY) ? wheel.deltaX : wheel.deltaY;
        setScroll (scroll - juce::roundToInt (delta * 300.0f));
    }

    void resized() override   { setScroll (scroll); }

    // keeps the frame in view (after a selection, or when frames were added or taken away)
    void show (int f)
    {
        repaint();
        if (getWidth() <= 0)
            return;                                         // not laid out yet
        const int left = f * (kThumb + kGap);
        int wanted = scroll;
        if (left < scroll)                              wanted = left;
        else if (left + kThumb > scroll + getWidth())   wanted = left + kThumb - getWidth();
        setScroll (wanted);
    }

private:
    juce::Rectangle<int> thumb (int f) const   { return { f * (kThumb + kGap) - scroll, 0, kThumb, getHeight() }; }

    void setScroll (int wanted)
    {
        const int most = juce::jmax (0, owner.draft.numFrames() * (kThumb + kGap) - kGap - getWidth());
        wanted = juce::jlimit (0, most, wanted);
        if (wanted != scroll)
        {
            scroll = wanted;
            repaint();
            owner.repaint();                                // the line that says which frames are in view
        }
    }

    WavetableEditor& owner;
    int scroll = 0;
};

// =============================================================================================
// Builds the table that is being listened to, away from the message thread: a big table takes a
// moment to build, and the drawing should not stutter while it does. One at a time; the editor
// asks again when this one is done.
class WavetableEditor::Builder : private juce::Thread
{
public:
    Builder() : juce::Thread ("Cnoidal wavetable preview") {}
    ~Builder() override   { stopThread (10000); }

    bool busy() const
    {
        const juce::ScopedLock sl (lock);
        return waiting != nullptr || working;
    }

    // onlyFrame < 0: the whole table
    void post (const TableDraft& table, int onlyFrame, const juce::String& name)
    {
        {
            const juce::ScopedLock sl (lock);
            waiting = std::make_unique<Request> (Request { table, onlyFrame, name });
        }
        if (! isThreadRunning())
            startThread();
        notify();
    }

    // true (once) when a table has been finished since the last call
    bool take (cno::WavetablePtr& out)
    {
        const juce::ScopedLock sl (lock);
        if (built == nullptr)
            return false;
        out = std::move (built);
        built = nullptr;
        return true;
    }

private:
    struct Request { TableDraft draft; int onlyFrame = -1; juce::String name; };

    void run() override
    {
        while (! threadShouldExit())
        {
            std::unique_ptr<Request> request;
            {
                const juce::ScopedLock sl (lock);
                request = std::move (waiting);
                working = request != nullptr;
            }
            if (request == nullptr)
            {
                wait (-1);
                continue;
            }

            cno::WavetablePtr table = request->onlyFrame >= 0 ? request->draft.buildFrame (request->onlyFrame, request->name)
                                                               : request->draft.build (request->name);
            const juce::ScopedLock sl (lock);
            built = std::move (table);
            working = false;
        }
    }

    juce::CriticalSection lock;
    std::unique_ptr<Request> waiting;
    cno::WavetablePtr built;
    bool working = false;
};

// =============================================================================================
WavetableEditor::WavetableEditor (UiContext& c, int oscIndex, bool startBlank, std::unique_ptr<TableEditorState> restored)
    : ctx (c), osc (juce::jlimit (0, cno::kNumOscs - 1, restored != nullptr ? restored->osc : oscIndex))
{
    scrim = 1.0f;
    tableAtOpen = ctx.patch().osc[osc].table;
    builder = std::make_unique<Builder>();
    addMouseListener (this, true);              // a click anywhere but in the name box takes the keyboard back from it

    // what to start from, and what to call it
    juce::String name;
    const auto resources = ctx.resources();
    const cno::WavetablePtr current = resources != nullptr ? resources->table[osc] : nullptr;
    if (startBlank || current == nullptr)
    {
        name = "My Wavetable";
        for (int n = 2; ctx.patch().userTables.count (name) > 0 && n < 100; ++n)
            name = "My Wavetable " + juce::String (n);
    }
    else
    {
        draft = TableDraft (*current);
        const juce::String shown = tableAtOpen.fromFirstOccurrenceOf (":", false, false);
        if (tableAtOpen.startsWith ("user:"))
            name = shown;
        else
        {
            // a name no table of this sound has yet, so that APPLY adds a table and replaces none
            const juce::String base = shown.substring (0, 36).trim() + " (edited)";
            name = base;
            for (int n = 2; ctx.patch().userTables.count (name) > 0 && n < 100; ++n)
                name = base + " " + juce::String (n);
        }

        // open on the frame the oscillator is set to
        const float position = ctx.value (cno::oscParam (osc, cno::OscP::Pos));
        frame = juce::jlimit (0, draft.numFrames() - 1, juce::roundToInt (position * (float) (draft.numFrames() - 1)));
    }
    original = draft;

    // or go on where an editor in a window that has since closed left off
    if (restored != nullptr)
    {
        tableAtOpen = restored->tableAtOpen;
        draft = std::move (restored->draft);
        original = std::move (restored->original);
        frame = juce::jlimit (0, draft.numFrames() - 1, restored->frame);
        undoSteps = std::move (restored->undo);
        redoSteps = std::move (restored->redo);
        name = restored->name;
        hear.setSelected (restored->hear);
    }

    wave = std::make_unique<WaveView> (*this);
    bars = std::make_unique<BarView> (*this);
    strip = std::make_unique<FrameStrip> (*this);
    addAndMakeVisible (*wave);
    addAndMakeVisible (*bars);
    addAndMakeVisible (*strip);

    // names for the tools to find the parts by
    getProperties().set (kListeningIsCurrent, false);
    setComponentID ("wavetableEditor");
    wave->setComponentID ("wavetableWave");
    bars->setComponentID ("wavetableBars");
    strip->setComponentID ("wavetableFrames");
    nameBox.setComponentID ("wavetableName");
    nameBox.setTitle ("Wavetable name");                // (for a screen reader)
    hear.setComponentID ("wavetableHear");
    hear.setTitle ("Hear");
    undoButton.setComponentID ("wavetableUndo");
    redoButton.setComponentID ("wavetableRedo");
    closeButton.setComponentID ("wavetableClose");

    nameBox.setFont (uiFont (15.0f, Weight::Medium));
    nameBox.setIndents (0, 5);
    nameBox.setSelectAllWhenFocused (true);
    nameBox.setInputRestrictions (48);
    nameBox.setText (name.substring (0, 48), false);
    nameBox.setTextToShowWhenEmpty ("Name", col::slate);
    lookAndFeelChanged();
    nameBox.onReturnKey = [this] { grabKeyboardFocus(); };
    nameBox.onEscapeKey = [this] { grabKeyboardFocus(); };
    nameBox.onTextChange = [this]
    {
        confirmingReplace = confirmingApply = false;
        saveButton.setButtonText ("SAVE AS FILE");
        saveButton.lit = false;
        saveButton.repaint();
        applyButton.setButtonText ("APPLY");
        applyButton.repaint();
    };
    addAndMakeVisible (nameBox);

    hear.onSelect = [this] (int) { listenAgain(); };
    addAndMakeVisible (hear);

    for (auto* b : { &undoButton, &redoButton, &closeButton, &earlier, &later })
        b->filled = false;
    undoButton.drawIcon  = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::undo (g, a.withSizeKeepingCentre (17.0f, 17.0f), colour, false); };
    redoButton.drawIcon  = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::undo (g, a.withSizeKeepingCentre (17.0f, 17.0f), colour, true); };
    closeButton.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
    {
        const auto colour = closeButton.isOver() ? col::buoyText : col::ink;
        icon::cross (g, a.removeFromRight (12.0f).withSizeKeepingCentre (9.0f, 9.0f), colour, 1.5f);
        g.setColour (colour);
        g.setFont (uiFont (11.0f, Weight::SemiBold, 0.14f));
        g.drawText ("CLOSE", a.withTrimmedRight (5.0f), juce::Justification::centredRight, false);
    };
    earlier.drawIcon     = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 10.0f), 0, colour, 1.6f); };
    later.drawIcon       = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 10.0f), 1, colour, 1.6f); };
    earlier.filled = later.filled = true;
    undoButton.setTooltip ("Undo the last change to the wavetable");
    redoButton.setTooltip ("Redo");
    closeButton.setTooltip ("Close without applying");
    earlier.setTooltip ("Move this frame earlier in the table");
    later.setTooltip ("Move this frame later in the table");
    undoButton.setTitle ("Undo");
    redoButton.setTitle ("Redo");
    closeButton.setTitle ("Close");
    earlier.setTitle ("Move frame earlier");
    later.setTitle ("Move frame later");
    undoButton.onClick = [this] { stepBack(); };
    redoButton.onClick = [this] { stepForward(); };
    closeButton.onClick = [this] { cancel(); };

    static const char* const shapeNames[6] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "PULSE", "CLEAR" };
    static const cno::wave::Shape shapes[6] = { cno::wave::Shape::Sine, cno::wave::Shape::Triangle, cno::wave::Shape::Saw,
                                                cno::wave::Shape::Square, cno::wave::Shape::Pulse, cno::wave::Shape::Silence };
    for (int i = 0; i < 6; ++i)
    {
        shapeButtons[i].setButtonText (shapeNames[i]);
        shapeButtons[i].onClick = [this, i] { change ([this, i] { draft.setShape (frame, shapes[i]); }); };
        styleButton (shapeButtons[i]);
        addAndMakeVisible (shapeButtons[i]);
    }
    shapeButtons[5].setTooltip ("Empty this frame");

    static const char* const frameNames[4] = { "NORMALIZE", "SMOOTH", "INVERT", "REVERSE" };
    static const char* const frameTips[4] = { "Bring this frame to full level and centre it", "Take some of the edge off this frame",
                                              "Turn this frame upside down", "Play this frame backwards" };
    for (int i = 0; i < 4; ++i)
    {
        frameButtons[i].setButtonText (frameNames[i]);
        frameButtons[i].setTooltip (frameTips[i]);
        frameButtons[i].onClick = [this, i]
        {
            change ([this, i]
            {
                if (i == 0)       draft.normalise (frame);
                else if (i == 1)  draft.smooth (frame);
                else if (i == 2)  draft.invert (frame);
                else              draft.reverse (frame);
            });
        };
        styleButton (frameButtons[i]);
        addAndMakeVisible (frameButtons[i]);
    }

    duplicate.setTooltip ("Add a copy of this frame after it");
    remove.setTooltip ("Take this frame out of the table");
    morph.setTooltip ("Spread the frames over more (or fewer) frames, filling in between them");
    duplicate.onClick = [this]
    {
        if (draft.numFrames() >= TableDraft::kMaxFrames)
        {
            if (ctx.showMessage) ctx.showMessage ("A wavetable has at most " + juce::String (TableDraft::kMaxFrames) + " frames");
            return;
        }
        change ([this] { if (draft.duplicateFrame (frame)) ++frame; });
    };
    remove.onClick  = [this] { change ([this] { if (draft.removeFrame (frame)) frame = juce::jmin (frame, draft.numFrames() - 1); }); };
    earlier.onClick = [this] { if (frame > 0) change ([this] { if (draft.moveFrame (frame, frame - 1)) --frame; }); };
    later.onClick   = [this] { if (frame < draft.numFrames() - 1) change ([this] { if (draft.moveFrame (frame, frame + 1)) ++frame; }); };
    morph.onClick   = [this] { showMorphMenu(); };

    saveButton.setTooltip ("Write this wavetable to your wavetable folder, for use in other sounds");
    applyButton.setTooltip ("Give this wavetable to the oscillator");
    saveButton.onClick = [this] { saveFile(); };
    cancelButton.onClick = [this] { cancel(); };
    applyButton.onClick = [this] { apply(); };
    applyButton.primary = true;

    for (auto* b : { &duplicate, &remove, &morph, &saveButton, &cancelButton, &applyButton })
        styleButton (*b);
    for (auto* b : { &undoButton, &redoButton, &closeButton, &duplicate, &remove, &earlier, &later, &morph, &saveButton, &cancelButton, &applyButton })
        addAndMakeVisible (*b);

    ctx.addListener (this);
    refresh();
    if (restored != nullptr && ctx.patch().osc[osc].table != tableAtOpen)
        soundChangedUnderneath();               // (a preset was loaded while the window was closed)
}

WavetableEditor::~WavetableEditor()
{
    ctx.removeListener (this);
    builder.reset();                            // (waits for a table that is being built)
    ctx.proc.previewTable (osc, {});            // the oscillator goes back to its own table (the new one, if it was applied)

    // Taken down with the window, with a drawing that was neither applied nor thrown away: the
    // processor keeps it, and the next window opens the editor on it again.
    if (! finished && isDirty())
    {
        auto keep = std::make_unique<TableEditorState>();
        keep->osc = osc;
        keep->frame = frame;
        keep->hear = hear.getSelected();
        keep->tableAtOpen = tableAtOpen;
        keep->name = nameBox.getText();
        keep->draft = std::move (draft);
        keep->original = std::move (original);
        keep->undo = std::move (undoSteps);
        keep->redo = std::move (redoSteps);
        ctx.proc.keepTableEditor (std::move (keep));
    }
}

// (Only once it is on the screen: addAndMakeVisible makes it visible before it has a parent, and
// the window may not be up yet. parentHierarchyChanged takes the keyboard then.)
void WavetableEditor::visibilityChanged()
{
    if (isShowing() && ! hasKeyboardFocus (true))
        grabKeyboardFocus();
}

// An editor opened again on a kept drawing is made with the window, before the window is on the
// screen, so it cannot take the keyboard then: it does once the window is there.
void WavetableEditor::parentHierarchyChanged()
{
    if (isShowing() && ! hasKeyboardFocus (true))
        grabKeyboardFocus();
}

juce::String WavetableEditor::tableName() const
{
    const juce::String typed = nameBox.getText().trim();
    return typed.isEmpty() ? juce::String ("My Wavetable") : typed;
}

// ---------------------------------------------------------------------------------------------
void WavetableEditor::resized()
{
    card = getLocalBounds();
    const int x = 24, w = getWidth() - 48, right = getWidth() - 24;

    // 01: the title row, then the tools
    nameBox.setBounds (293, 6, 220, 28);
    hear.setBounds (590, 7, 178, 26);
    closeButton.setBounds (right - 72, 8, 72, 24);
    redoButton.setBounds (right - 114, 6, 30, 28);
    undoButton.setBounds (right - 156, 6, 30, 28);

    static const int shapeWidths[6] = { 47, 74, 44, 64, 55, 55 };
    int bx = 69;
    for (int i = 0; i < 6; ++i)
    {
        shapeButtons[i].setBounds (bx, 53, shapeWidths[i], 26);
        bx += shapeWidths[i] + 6;
    }
    static const int frameWidths[4] = { 82, 64, 61, 69 };
    bx = 519;
    for (int i = 0; i < 4; ++i)
    {
        frameButtons[i].setBounds (bx, 53, frameWidths[i], 26);
        bx += frameWidths[i] + 6;
    }

    wave->setBounds (x, 91, w, 235);

    // 02 Harmonics
    bars->setBounds (x, 362, w, 92);

    // 03 Frames
    duplicate.setBounds (179, 460, 79, 26);
    remove.setBounds (264, 460, 60, 26);
    earlier.setBounds (331, 460, 26, 26);
    later.setBounds (363, 460, 26, 26);
    morph.setBounds (395, 460, 58, 26);
    strip->setBounds (x, 494, w, 44);

    applyButton.setBounds (right - 64, 577, 64, 26);           // (wide enough for REPLACE?)
    cancelButton.setBounds (right - 64 - 8 - 61, 577, 61, 26);
    saveButton.setBounds (right - 64 - 8 - 61 - 8 - 92, 577, 92, 26);
    strip->show (frame);
}

void WavetableEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::paper);
    const float x = 24.0f, w = (float) getWidth() - 48.0f;

    const auto headingEnd = [] (const juce::String& n, const juce::String& title)
    {
        return 24.0f + juce::GlyphArrangement::getStringWidth (monoFont (10.0f), n) + 10.0f
             + juce::GlyphArrangement::getStringWidth (uiFont (11.0f, Weight::SemiBold, 0.14f), title.toUpperCase());
    };

    // 01 the editor itself
    drawHeading (g, "01", "Wavetable editor", juce::Rectangle<float> (x, 8.0f, 240.0f, 24.0f));
    drawValue (g, "Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + osc)),
               juce::Rectangle<float> (headingEnd ("01", "Wavetable editor") + 14.0f, 8.0f, 60.0f, 24.0f), col::slate, juce::Justification::centredLeft, 10.0f);
    drawLabel (g, "Name", juce::Rectangle<float> (251.0f, 8.0f, 40.0f, 24.0f), col::slate);
    g.setColour (nameBox.hasKeyboardFocus (true) ? col::ink : col::rule (0.4f));
    g.fillRect ((float) nameBox.getX(), (float) nameBox.getBottom(), (float) nameBox.getWidth(), 1.0f);
    drawLabel (g, "Hear", juce::Rectangle<float> (549.0f, 8.0f, 40.0f, 24.0f), col::slate);
    g.setColour (col::rule (0.2f));
    g.fillRect (x, 40.0f, w, 1.0f);

    drawLabel (g, "Shape", juce::Rectangle<float> (x, 53.0f, 44.0f, 26.0f), col::slate);
    drawLabel (g, "Frame", juce::Rectangle<float> (473.0f, 53.0f, 44.0f, 26.0f), col::slate);

    // 02 Harmonics
    drawHeading (g, "02", "Harmonics", juce::Rectangle<float> (x, 335.0f, 300.0f, 24.0f));
    drawLabel (g, "Drag a sounding to set that harmonic", juce::Rectangle<float> (x, 335.0f, w, 24.0f), col::slate, juce::Justification::centredRight);

    // 03 Frames
    drawHeading (g, "03", "Frames", juce::Rectangle<float> (x, 461.0f, 140.0f, 24.0f));
    drawValue (g, juce::String (frame + 1) + " of " + juce::String (draft.numFrames()),
               juce::Rectangle<float> (headingEnd ("03", "Frames") + 14.0f, 461.0f, 80.0f, 24.0f), col::slate, juce::Justification::centredLeft, 10.0f);
    const auto inView = strip->visibleFrames();
    juce::String framesLine = "Frames " + juce::String (inView.getStart() + 1) + juce::String::fromUTF8 ("\xe2\x80\x93") + juce::String (inView.getEnd());
    if (inView.getEnd() < draft.numFrames())
        framesLine += juce::String::fromUTF8 (" \xc2\xb7 scroll for ") + juce::String (inView.getEnd() + 1) + juce::String::fromUTF8 ("\xe2\x80\x93") + juce::String (draft.numFrames());
    else if (inView.getStart() > 0)
        framesLine += juce::String::fromUTF8 (" \xc2\xb7 scroll back for 1\xe2\x80\x93") + juce::String (inView.getStart());
    drawLabel (g, framesLine, juce::Rectangle<float> (x, 461.0f, w, 24.0f), col::slate, juce::Justification::centredRight);

    drawLabel (g, juce::String::fromUTF8 ("Draw with the mouse \xc2\xb7 hold Shift to draw in steps \xc2\xb7 play the keyboard to listen"),
               juce::Rectangle<float> (x, 577.0f, 640.0f, 26.0f), col::slate);
}

// Every press inside the editor comes past here (it listens to its own children). A click beside
// the card does not close this one: closing by accident would throw the drawing away.
void WavetableEditor::mouseDown (const juce::MouseEvent& e)
{
    // Command-Z belongs to the name while the name is being typed, and to the drawing after that
    if (e.eventComponent != &nameBox && ! nameBox.isParentOf (e.eventComponent))
        grabKeyboardFocus();
}

bool WavetableEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        cancel();
        return true;
    }
    if (key == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0))
    {
        stepBack();
        return true;
    }
    if (key == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)
         || key == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0))
    {
        stepForward();
        return true;
    }
    if (key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey)
    {
        selectFrame (frame + (key == juce::KeyPress::leftKey ? -1 : 1));
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
void WavetableEditor::remember (Step&& before)
{
    undoSteps.push_back (std::move (before));
    redoSteps.clear();

    int frames = 0;
    for (const auto& s : undoSteps) frames += s.draft.numFrames();
    while (undoSteps.size() > 1 && ((int) undoSteps.size() > kMaxSteps || frames > kMaxStepFrames))
    {
        frames -= undoSteps.front().draft.numFrames();
        undoSteps.erase (undoSteps.begin());
    }
}

// One that changes nothing leaves no step, and takes nothing away from what can be redone.
template <typename Fn>
void WavetableEditor::change (Fn&& fn)
{
    strokeStart.reset();
    Step before { draft, frame };
    fn();
    if (! (before.draft == draft && before.frame == frame))
        remember (std::move (before));
    refresh();
}

void WavetableEditor::beginStroke()
{
    strokeStart = std::make_unique<Step> (Step { draft, frame });
}

void WavetableEditor::strokeChanged()
{
    if (strokeStart != nullptr && ! (strokeStart->draft == draft))
    {
        remember (std::move (*strokeStart));        // the whole stroke is one step
        strokeStart.reset();
    }
    listenAgain();
    if (confirmingDiscard)
    {
        confirmingDiscard = false;
        cancelButton.setButtonText ("CANCEL");
        cancelButton.lit = false;
        cancelButton.repaint();
    }
    wave->repaint();
    bars->repaint();
    strip->repaint();
    undoButton.setEnabled (! undoSteps.empty());
    redoButton.setEnabled (! redoSteps.empty());
}

void WavetableEditor::selectFrame (int index)
{
    index = juce::jlimit (0, draft.numFrames() - 1, index);
    if (index == frame)
        return;
    frame = index;
    refresh();
}

void WavetableEditor::stepBack()
{
    strokeStart.reset();
    if (undoSteps.empty())
        return;
    redoSteps.push_back ({ draft, frame });
    draft = std::move (undoSteps.back().draft);
    frame = undoSteps.back().frame;
    undoSteps.pop_back();
    refresh();
}

void WavetableEditor::stepForward()
{
    strokeStart.reset();
    if (redoSteps.empty())
        return;
    undoSteps.push_back ({ draft, frame });
    draft = std::move (redoSteps.back().draft);
    frame = redoSteps.back().frame;
    redoSteps.pop_back();
    refresh();
}

// Everything on screen that depends on the draft or on the selected frame.
void WavetableEditor::refresh()
{
    frame = juce::jlimit (0, draft.numFrames() - 1, frame);
    listenAgain();

    confirmingDiscard = confirmingReplace = confirmingApply = false;
    cancelButton.setButtonText ("CANCEL");
    cancelButton.lit = false;
    saveButton.setButtonText ("SAVE AS FILE");
    saveButton.lit = false;
    applyButton.setButtonText ("APPLY");

    undoButton.setEnabled (! undoSteps.empty());
    redoButton.setEnabled (! redoSteps.empty());
    remove.setEnabled (draft.numFrames() > 1);
    earlier.setEnabled (frame > 0);
    later.setEnabled (frame < draft.numFrames() - 1);
    duplicate.setEnabled (draft.numFrames() < TableDraft::kMaxFrames);

    strip->show (frame);
    repaint();
}

// ---------------------------------------------------------------------------------------------
// The oscillator plays the drawing: built in the background, a little while after each change.
void WavetableEditor::tick()
{
    if (! isVisible())
        return;                                 // applied or cancelled, and about to go

    cno::WavetablePtr table;
    if (builder->take (table))
    {
        ctx.proc.previewTable (osc, std::move (table));
        if (! previewDirty && ! builder->busy())
            getProperties().set (kListeningIsCurrent, true);
    }

    const juce::uint32 now = juce::Time::getMillisecondCounter();
    if (previewDirty && ! builder->busy() && now - lastPreview >= kPreviewEveryMs)
    {
        builder->post (draft, hear.getSelected() == 0 ? frame : -1, tableName());
        lastPreview = now;
        previewDirty = false;
    }
}

void WavetableEditor::patchChanged()
{
    // The sound was changed from somewhere else: a preset, an undo, a file dropped on the window,
    // an ASK answer. An editor with nothing drawn in it shows a table the oscillator no longer
    // plays, and goes. A drawing is kept, and APPLY gives it to the oscillator of the new sound.
    if (ctx.patch().osc[osc].table != tableAtOpen)
    {
        if (! isDirty())
        {
            finish();
            return;
        }
        soundChangedUnderneath();
    }
    listenAgain();                              // (a sound that was loaded underneath stops the listening: start it again)
}

void WavetableEditor::soundChangedUnderneath()
{
    tableAtOpen = ctx.patch().osc[osc].table;
    if (ctx.showMessage)
        ctx.showMessage ("The sound changed. Your drawing is kept: APPLY gives it to Osc "
                         + juce::String::charToString ((juce::juce_wchar) ('A' + osc)) + ", CANCEL throws it away");
}

// The drawing has changed, or what should be heard of it: the oscillator is given it again at the
// next tick. The property is for the tools, which wait for what is heard to catch up.
void WavetableEditor::listenAgain()
{
    previewDirty = true;
    getProperties().set (kListeningIsCurrent, false);
}

// The other oscillators that play a table of this sound by this name: APPLY changes what they play too.
juce::String WavetableEditor::othersPlaying (const juce::String& name) const
{
    const juce::String reference = "user:" + name.trim().substring (0, 48).trim();
    juce::StringArray others;
    for (int o = 0; o < cno::kNumOscs; ++o)
        if (o != osc && ctx.patch().osc[o].table == reference)
            others.add ("Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + o)));
    return others.joinIntoString (" and ");
}

void WavetableEditor::apply()
{
    const juce::String name = tableName();
    const juce::String others = othersPlaying (name);
    if (others.isNotEmpty() && ! confirmingApply)
    {
        confirmingApply = true;
        applyButton.setButtonText ("REPLACE?");
        applyButton.repaint();
        if (ctx.showMessage)
            ctx.showMessage (others + " also plays \"" + name + "\": APPLY again to change it there too, or give this one another name");
        return;
    }
    confirmingApply = false;
    const juce::String error = ctx.proc.applyUserTable (osc, name, draft.build (name));
    if (error.isNotEmpty())
    {
        if (ctx.showMessage) ctx.showMessage (error);
        return;
    }
    tableAtOpen = ctx.proc.patch().osc[osc].table;          // the change it has just made is not a reason to close it again
    if (ctx.showMessage)
        ctx.showMessage ("Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + osc)) + " now plays \"" + name + "\"");
    finish();
}

void WavetableEditor::saveFile()
{
    const juce::String legal = juce::File::createLegalFileName (tableName()).trim();
    if (legal.isEmpty())
    {
        if (ctx.showMessage) ctx.showMessage ("Give the wavetable a name first");
        return;
    }

    const juce::File file = Library::wavetableDir().getChildFile (legal + ".wav");
    if (file.existsAsFile() && ! confirmingReplace)
    {
        confirmingReplace = true;
        saveButton.setButtonText ("REPLACE FILE?");
        saveButton.lit = true;
        saveButton.repaint();
        return;
    }

    const juce::String error = draft.writeWav (file);
    confirmingReplace = false;
    saveButton.setButtonText ("SAVE AS FILE");
    saveButton.lit = false;
    saveButton.repaint();
    if (ctx.showMessage)
        ctx.showMessage (error.isNotEmpty() ? error : "Saved " + file.getFileName() + " in your wavetable folder");
}

void WavetableEditor::cancel()
{
    if (isDirty() && ! confirmingDiscard)
    {
        confirmingDiscard = true;
        cancelButton.setButtonText ("DISCARD?");
        cancelButton.lit = true;
        cancelButton.repaint();
        return;
    }
    finish();
}

void WavetableEditor::showMorphMenu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<WavetableEditor> self (this);
    const int now = draft.numFrames();

    for (const bool spectral : { false, true })
    {
        m.addSectionHeader (spectral ? "Blend the harmonics" : "Crossfade");
        for (int count : { 8, 16, 32, 64, 128, 256 })
            m.addItem (juce::String (count) + " frames", count != now, false, [self, count, spectral]
            {
                if (self != nullptr)
                    self->change ([&] { const int was = self->draft.numFrames(); if (self->draft.morph (count, spectral)) self->frame = self->frame * (count - 1) / juce::jmax (1, was - 1); });
            });
    }
    m.showMenuAsync (menuOptions (&morph));
}

} // namespace cnoidal
