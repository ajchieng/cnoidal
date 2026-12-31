// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the editor's displays: what the oscillators, filters, envelopes and LFOs are doing.
#pragma once

#include "Widgets.h"

namespace cnoidal
{

// The chart's drawing marks, for anything that draws a graph.
namespace chart
{
    void dotted (juce::Graphics&, float x0, float x1, float y, juce::Colour);         // a dotted hairline across ...
    void dottedDown (juce::Graphics&, float x, float y0, float y1, juce::Colour);     // ... or down
    void hatch (juce::Graphics&, const juce::Path& area, juce::Colour);               // 45 degree hatching inside an area
    void handle (juce::Graphics&, juce::Point<float>, float size, bool active);       // a small square outlined in orange
}

// The oscillator's source: the wavetable at its current position (warp included), or the
// sample with its start point, loop and play position. Audio files can be dropped onto it.
class OscDisplay : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient,
                   private UiContext::Listener
{
public:
    OscDisplay (UiContext&, int osc);
    ~OscDisplay() override;

    void paint (juce::Graphics&) override;
    void resized() override                                         { overviewFor = nullptr; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override  { fileOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override              { fileOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    struct State
    {
        float v[12] {};
        bool operator== (const State& o) const noexcept { for (int i = 0; i < 12; ++i) if (! juce::exactlyEqual (v[i], o.v[i])) return false; return true; }
    };

    void patchChanged() override;
    void tick() override;
    State readState() const;
    float p (int offset) const               { return ctx.value (cno::oscParam (osc, offset)); }
    float live (int offset) const;           // modulated value where there is modulation
    juce::Rectangle<float> plot() const      { return getLocalBounds().toFloat().reduced (0.0f, 3.0f); }
    void endDrag();                          // ends the gesture of a drag, if one is going on
    void buildOverview (const cno::SamplePtr&);
    void paintWavetable (juce::Graphics&, const State&);
    void paintSample (juce::Graphics&, const State&, bool granular);

    UiContext& ctx;
    const int osc;
    State shown;
    cno::WavetablePtr table;
    cno::SamplePtr sample;
    juce::String missing;
    cno::SamplePtr overviewFor;              // the sample lo and hi were worked out from: kept, so that no later
                                             // sample made in the same place in memory is taken for it
    std::vector<float> lo, hi;
    int dragHandle = -1;                     // 0 start / position, 1 loop start, 2 loop end
    float dragStart = 0.0f;
    Pointer pointer;
    bool fileOver = false;
};

// ---------------------------------------------------------------------------------------------
struct FilterIds { int on, type, cutoff, res, drive, morph; };

// Magnitude response. Drag: left-right for cutoff, up-down for resonance.
class FilterDisplay : public juce::Component, private UiContext::Listener
{
public:
    FilterDisplay (UiContext&, FilterIds);
    ~FilterDisplay() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void tick() override;
    cno::MultiFilter::Settings settings() const;
    float live (int id) const;
    void endDrag();

    UiContext& ctx;
    const FilterIds ids;
    cno::MultiFilter::Settings shown;
    bool shownOn = true, dragging = false;
    float startCutoffNorm = 0.0f, startRes = 0.0f;
    Pointer pointer;
};

// ---------------------------------------------------------------------------------------------
// Envelope shape with handles: drag the corners for the times and the sustain level, the
// small handles between them for the curves.
class EnvDisplay : public juce::Component, private UiContext::Listener
{
public:
    explicit EnvDisplay (UiContext&);
    ~EnvDisplay() override;

    void setEnvelope (int index);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override    { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    struct Geo { float x0, xDelay, xAttack, xHold, xDecay, xSustain, xRelease, top, bottom, width, sustain, ac, dc, rc; };
    enum Handle { None = -1, Attack, Decay, Release, AttackCurve, DecayCurve, ReleaseCurve };

    void tick() override;
    Geo geo() const;
    float pv (int offset) const              { return ctx.value (cno::envParam (env, offset)); }
    float pn (int offset) const              { return cno::paramInfo (cno::envParam (env, offset)).toNorm (pv (offset)); }
    juce::Point<float> handlePos (const Geo&, int handle) const;
    int handleAt (juce::Point<float>) const;
    void endDrag();

    UiContext& ctx;
    int env = 0, hover = -1, drag = -1;
    float shownValues[cno::EnvP::Count] {}, liveX = -1.0f, liveY = 0.0f;
    float startA = 0.0f, startB = 0.0f;
    juce::Point<float> downAt;
    Pointer pointer;
};

// ---------------------------------------------------------------------------------------------
// Draw-your-own LFO shape. Drag points; drag a line to bend it; double-click to add or remove
// a point; hold shift to snap to the grid.
class LfoEditor : public juce::Component, public juce::SettableTooltipClient, private UiContext::Listener
{
public:
    explicit LfoEditor (UiContext&);
    ~LfoEditor() override;

    void setLfo (int index);
    void setShape (const cno::LfoShape&);                // replace the whole shape (presets)
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override    { hoverPoint = hoverSegment = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    juce::String spoken() const;                         // the shape in words, for a screen reader

private:
    void patchChanged() override;
    void tick() override;
    juce::Rectangle<float> plot() const      { return getLocalBounds().toFloat().reduced (3.0f, 4.0f).withTrimmedBottom (-2.0f); }
    juce::Point<float> toScreen (float x, float y) const;
    int pointAt (juce::Point<float>) const;
    int segmentAt (juce::Point<float>) const;
    void commit();

    UiContext& ctx;
    int lfo = 0;
    cno::LfoShape shape;
    int hoverPoint = -1, hoverSegment = -1, dragPoint = -1, dragSegment = -1;
    float startCurve = 0.0f, livePhase = -1.0f;
    int shownType = 0;
    juce::Point<float> downAt;
};

// ---------------------------------------------------------------------------------------------
// The steps of a step sequencer as bars from a centre line. Drag across the bars to draw; shift
// for fine steps; double-click a bar to set it to zero. VALUE / CHANCE (top right) switches what
// the bars set. The marks under the bars switch a step's slide on and off.
class StepEditor : public juce::Component, public juce::SettableTooltipClient, private UiContext::Listener
{
public:
    explicit StepEditor (UiContext&);
    ~StepEditor() override;

    void setSeq (int index);
    void setPattern (const cno::SeqPattern&);            // replace the whole pattern (the PATTERNS menu)
    const cno::SeqPattern& pattern() const noexcept      { return pat; }
    int seqIndex() const noexcept                        { return seq; }
    bool isEditingChance() const noexcept                { return chanceMode; }
    void setEditingChance (bool chance)                  { chanceMode = chance; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override    { hoverStep = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    juce::String spoken() const;                         // the steps in words, for a screen reader

private:
    enum class Drag { None, Bars, Slides };

    void patchChanged() override;
    void tick() override;
    juce::Rectangle<float> barArea() const;
    juce::Rectangle<float> slideRow() const;
    juce::Rectangle<float> switchBox (bool chance) const;
    float stepWidth() const                  { return barArea().getWidth() / (float) cno::kMaxSeqSteps; }
    int stepAt (float x) const;
    int numSteps() const;
    float levelAt (float y, bool fine) const;
    void setLevel (int step, float level);
    void commit();

    UiContext& ctx;
    int seq = 0;
    cno::SeqPattern pat;
    cno::SeqPattern sent;                    // the pattern last given to the sound
    bool chanceMode = false;
    Drag drag = Drag::None;
    Pointer pointer;
    bool slideState = false;
    int hoverStep = -1, lastStep = -1, liveStep = -1, shownSteps = 16;
    float lastLevel = 0.0f;
};

// ---------------------------------------------------------------------------------------------
// Output waveform, triggered on a rising zero crossing so it stands still.
class Scope : public juce::Component, private UiContext::Listener
{
public:
    explicit Scope (UiContext&);
    ~Scope() override;
    void paint (juce::Graphics&) override;

private:
    void tick() override;
    UiContext& ctx;
    std::vector<float> points;
    float shownPeak = 0.0f;
    bool silent = true;
};

// Stereo peak meter with a gain-reduction mark for the limiter.
class Meter : public juce::Component, private UiContext::Listener
{
public:
    explicit Meter (UiContext&);
    ~Meter() override;
    void paint (juce::Graphics&) override;

private:
    void tick() override;
    UiContext& ctx;
    float level[2] {}, hold[2] {}, reduction = 0.0f;
    int holdTicks[2] {};
};

} // namespace cnoidal
