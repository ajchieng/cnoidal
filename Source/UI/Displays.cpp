// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Displays.h"

namespace cnoidal
{
using namespace chart;

namespace
{
    float quantise (float v, float steps) noexcept   { return std::round (v * steps) / steps; }

    // The chart draws its graphs straight on the paper: no box behind them.
    void fillDisplay (juce::Graphics&, juce::Rectangle<float>) {}
}

namespace chart
{
    // a dotted hairline, across or down
    void dotted (juce::Graphics& g, float x0, float x1, float y, juce::Colour c)
    {
        g.setColour (c);
        for (float x = x0; x < x1; x += 4.0f)
            g.fillRect (x, y, 1.0f, 1.0f);
    }

    void dottedDown (juce::Graphics& g, float x, float y0, float y1, juce::Colour c)
    {
        g.setColour (c);
        for (float y = y0; y < y1; y += 4.0f)
            g.fillRect (x, y, 1.0f, 1.0f);
    }

    // the area under a curve, hatched at 45 degrees as on a chart
    void hatch (juce::Graphics& g, const juce::Path& area, juce::Colour c)
    {
        const auto r = area.getBounds();
        g.saveState();
        g.reduceClipRegion (area);
        g.setColour (c);
        for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 5.0f)
            g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 1.0f);
        g.restoreState();
    }

    // a handle: a small square, paper inside, outlined in orange
    void handle (juce::Graphics& g, juce::Point<float> p, float size, bool active)
    {
        const auto r = juce::Rectangle<float> (size, size).withCentre (p);
        g.setColour (active ? col::buoy : col::paper);
        g.fillRect (r);
        g.setColour (col::buoy);
        g.drawRect (r, 1.5f);
    }

}

// =============================================================================================
OscDisplay::OscDisplay (UiContext& c, int oscIndex) : ctx (c), osc (oscIndex)
{
    ctx.addListener (this);
    patchChanged();
    shown = readState();
    setTooltip ("Drag to move through the sound. Drop an audio file here to load it. Double-click a wavetable to edit it.");
}

OscDisplay::~OscDisplay()
{
    endDrag();                      // the window closed in the middle of a drag
    ctx.removeListener (this);
}

float OscDisplay::live (int offset) const
{
    const int id = cno::oscParam (osc, offset);
    const float n = ctx.display().modNorm[id].load (std::memory_order_relaxed);
    return n >= 0.0f ? cno::paramInfo (id).toValue (n) : ctx.value (id);
}

OscDisplay::State OscDisplay::readState() const
{
    using namespace cno;
    State s;
    s.v[0] = p (OscP::On);
    s.v[1] = p (OscP::Type);
    s.v[2] = quantise (live (OscP::Pos), 600.0f);
    s.v[3] = p (OscP::WarpMode);
    s.v[4] = quantise (live (OscP::Warp), 400.0f);
    s.v[5] = p (OscP::SmpLoop);
    s.v[6] = quantise (live (OscP::SmpLoopStart), 600.0f);
    s.v[7] = quantise (live (OscP::SmpLoopEnd), 600.0f);
    s.v[8] = p (OscP::SmpReverse);
    s.v[9] = quantise (live (OscP::GrnSpray), 200.0f);
    const bool sounding = ctx.display().activeVoices.load (std::memory_order_relaxed) > 0 && s.v[0] > 0.5f;
    s.v[10] = sounding ? quantise (ctx.display().oscPos[osc].load (std::memory_order_relaxed), 600.0f) : -1.0f;
    s.v[11] = quantise (p (OscP::Pos), 600.0f);
    return s;
}

void OscDisplay::patchChanged()
{
    const auto& res = ctx.resources();
    table = res != nullptr ? res->table[osc] : nullptr;
    sample = res != nullptr ? res->sample[osc] : nullptr;
    missing = ctx.proc.missingSample (osc);
    // the overview of a sample the oscillator no longer plays is let go (it kept the sample in
    // memory for as long as the window was open, when the oscillator went on to a wavetable)
    if (overviewFor != nullptr && overviewFor != sample)
    {
        overviewFor = nullptr;
        lo.clear();
        hi.clear();
    }
    repaint();
}

void OscDisplay::tick()
{
    const State s = readState();
    if (! (s == shown))
    {
        shown = s;
        repaint();
    }
}

void OscDisplay::buildOverview (const cno::SamplePtr& from)
{
    overviewFor = from;
    const cno::SampleData& smp = *from;
    const int columns = juce::jmax (8, (int) plot().getWidth());
    lo.assign ((size_t) columns, 0.0f);
    hi.assign ((size_t) columns, 0.0f);

    const int mip = juce::jmin (smp.numMips - 1, 3);
    const int frames = (smp.numFrames + (1 << mip) - 1) >> mip;
    if (frames < 2)
        return;

    for (int c = 0; c < columns; ++c)
    {
        const int a = (int) ((juce::int64) c * frames / columns);
        const int b = juce::jmax (a + 1, (int) ((juce::int64) (c + 1) * frames / columns));
        const int step = juce::jmax (1, (b - a) / 256);
        float mn = 1.0f, mx = -1.0f;
        for (int ch = 0; ch < smp.numChannels; ++ch)
        {
            const float* d = smp.data (ch, mip);
            for (int i = a; i < b && i < frames; i += step)
            {
                mn = juce::jmin (mn, d[i]);
                mx = juce::jmax (mx, d[i]);
            }
        }
        if (mn > mx) mn = mx = 0.0f;
        lo[(size_t) c] = juce::jlimit (-1.0f, 1.0f, mn);
        hi[(size_t) c] = juce::jlimit (-1.0f, 1.0f, mx);
    }
}

void OscDisplay::paintWavetable (juce::Graphics& g, const State& s)
{
    const bool tall = getHeight() > 60;
    const auto pl = plot().withTrimmedBottom (tall ? 12.0f : 0.0f);
    const float mid = pl.getCentreY(), amp = pl.getHeight() * 0.5f;
    const juce::Colour c = s.v[0] > 0.5f ? col::ink : col::slate;

    dotted (g, pl.getX(), pl.getRight(), std::round (mid), col::rule (0.3f));
    if (table == nullptr)
        return;

    const int n = juce::jmax (16, (int) pl.getWidth());
    juce::Path wave;
    for (int i = 0; i <= n; ++i)
    {
        const float phase = (float) i / (float) n;
        const float v = cno::WavetableOsc::preview (*table, s.v[2], juce::roundToInt (s.v[3]), s.v[4], phase);
        const float x = pl.getX() + phase * pl.getWidth();
        const float y = mid - juce::jlimit (-1.0f, 1.0f, v) * amp * 0.94f;
        if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
    }
    g.setColour (c);
    g.strokePath (wave, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // where we are in the table: a hairline with the set position and, orange, where it is now
    if (tall && table->numFrames() > 1)
    {
        const float y = (float) getHeight() - 3.0f;
        g.setColour (col::rule (0.3f));
        g.fillRect (pl.getX(), y, pl.getWidth(), 1.0f);
        g.setColour (col::ink);
        g.fillRect (pl.getX() + s.v[11] * pl.getWidth() - 0.5f, y - 3.0f, 1.0f, 4.0f);
        g.setColour (col::buoy);
        g.fillRect (juce::jlimit (pl.getX(), pl.getRight() - 3.0f, pl.getX() + s.v[2] * pl.getWidth() - 1.5f), y - 5.0f, 3.0f, 8.0f);
    }
}

void OscDisplay::paintSample (juce::Graphics& g, const State& s, bool granular)
{
    const auto pl = plot();
    const float mid = pl.getCentreY(), amp = pl.getHeight() * 0.5f;
    const bool on = s.v[0] > 0.5f;
    const juce::Colour c = on ? col::ink : col::slate;

    if (sample == nullptr)
    {
        drawLabel (g, missing.isNotEmpty() ? "Sample not found: " + missing : juce::String ("No sample"), pl,
                   missing.isNotEmpty() ? col::buoyText : col::slate, juce::Justification::centred);
        return;
    }

    if (overviewFor != sample)
        buildOverview (sample);

    auto xOf = [&] (float v01) { return pl.getX() + juce::jlimit (0.0f, 1.0f, v01) * pl.getWidth(); };
    const bool looped = ! granular && juce::roundToInt (s.v[5]) != cno::LoopMode::OneShot;

    // the loop, or the spread of the grains, hatched
    if (looped || granular)
    {
        const float half = s.v[9] * s.v[9] * 0.5f;
        const float a = looped ? xOf (juce::jmin (s.v[6], s.v[7])) : xOf (s.v[2] - half);
        const float b = looped ? xOf (juce::jmax (s.v[6], s.v[7])) : xOf (s.v[2] + half);
        juce::Path area;
        area.addRectangle (a, pl.getY(), juce::jmax (2.0f, b - a), pl.getHeight());
        hatch (g, area, col::rule (0.16f));
    }

    g.setColour (c.withAlpha (on ? 0.85f : 0.5f));
    const int columns = (int) lo.size();
    for (int i = 0; i < columns; ++i)
    {
        const float top = mid - hi[(size_t) i] * amp, bottom = mid - lo[(size_t) i] * amp;
        g.fillRect (pl.getX() + (float) i, top, 1.0f, juce::jmax (1.0f, bottom - top));
    }

    auto marker = [&] (float v01, juce::Colour mc, bool flagRight)
    {
        const float x = xOf (v01);
        g.setColour (mc);
        g.fillRect (x - 0.5f, pl.getY(), 1.0f, pl.getHeight());
        g.fillRect (flagRight ? x : x - 5.0f, pl.getY(), 5.0f, 1.5f);
    };

    if (looped)
    {
        marker (s.v[6], col::ink, true);
        marker (s.v[7], col::ink, false);
    }
    marker (granular ? s.v[2] : s.v[11], col::buoy, true);

    if (s.v[10] >= 0.0f)
    {
        g.setColour (col::buoy);
        g.fillRect (xOf (s.v[10]) - 0.75f, pl.getY(), 1.5f, pl.getHeight());
    }
}

void OscDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    fillDisplay (g, b);
    shown = readState();
    const int type = juce::roundToInt (shown.v[1]);

    if (type == cno::OscType::Wavetable)
        paintWavetable (g, shown);
    else
        paintSample (g, shown, type == cno::OscType::Granular);

    if (fileOver)
    {
        g.setColour (col::paper.withAlpha (0.9f));
        g.fillRect (b);
        g.setColour (col::buoy);
        g.drawRect (b, 1.5f);
        drawLabel (g, type == cno::OscType::Wavetable ? "Drop to import" : "Drop to load", b, col::buoyText, juce::Justification::centred);
    }
}

void OscDisplay::mouseDown (const juce::MouseEvent& e)
{
    using namespace cno;
    if (pointer.isOther (e) || passOnMenuClick (*this, e))     // a right-click: the block's menu, not a move of START or a loop
        return;
    endDrag();
    pointer.hold (e);
    const int type = juce::roundToInt (p (OscP::Type));
    const auto pl = plot();
    const float x01 = juce::jlimit (0.0f, 1.0f, (e.position.x - pl.getX()) / pl.getWidth());

    dragHandle = 0;
    if (type == OscType::Sample && juce::roundToInt (p (OscP::SmpLoop)) != LoopMode::OneShot)
    {
        const float d0 = std::abs (x01 - p (OscP::Pos)), d1 = std::abs (x01 - p (OscP::SmpLoopStart)), d2 = std::abs (x01 - p (OscP::SmpLoopEnd));
        if (d1 < d0 && d1 <= d2) dragHandle = 1;
        else if (d2 < d0 && d2 < d1) dragHandle = 2;
    }

    const int offset = dragHandle == 1 ? OscP::SmpLoopStart : (dragHandle == 2 ? OscP::SmpLoopEnd : OscP::Pos);
    dragStart = p (offset);
    ctx.beginGesture (oscParam (osc, offset));
    if (type != OscType::Wavetable)
        mouseDrag (e);
}

void OscDisplay::mouseDrag (const juce::MouseEvent& e)
{
    using namespace cno;
    if (dragHandle < 0 || pointer.isOther (e))
        return;
    const int type = juce::roundToInt (p (OscP::Type));
    const auto pl = plot();
    const int offset = dragHandle == 1 ? OscP::SmpLoopStart : (dragHandle == 2 ? OscP::SmpLoopEnd : OscP::Pos);

    float v = type == OscType::Wavetable ? dragStart + (float) e.getDistanceFromDragStartX() / pl.getWidth()
                                         : (e.position.x - pl.getX()) / pl.getWidth();
    if (dragHandle == 1) v = juce::jmin (v, p (OscP::SmpLoopEnd) - 0.005f);
    if (dragHandle == 2) v = juce::jmax (v, p (OscP::SmpLoopStart) + 0.005f);
    ctx.setParam (oscParam (osc, offset), juce::jlimit (0.0f, 1.0f, v));
}

void OscDisplay::mouseUp (const juce::MouseEvent& e)
{
    if (! pointer.isOther (e))
        endDrag();
}

void OscDisplay::endDrag()
{
    using namespace cno;
    pointer.release();
    if (dragHandle < 0)
        return;
    const int offset = dragHandle == 1 ? OscP::SmpLoopStart : (dragHandle == 2 ? OscP::SmpLoopEnd : OscP::Pos);
    dragHandle = -1;
    ctx.endGesture (oscParam (osc, offset));
}

void OscDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu() && juce::roundToInt (p (cno::OscP::Type)) == cno::OscType::Wavetable && ctx.openWavetableEditor)
        ctx.openWavetableEditor (osc, false);
}

bool OscDisplay::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;m4a;caf;w64;bwf"))
            return true;
    return false;
}

void OscDisplay::filesDropped (const juce::StringArray& files, int, int)
{
    fileOver = false;
    for (const auto& name : files)
    {
        const juce::File f (name);
        if (! f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;m4a;caf;w64;bwf"))
            continue;
        const bool wavetable = juce::roundToInt (p (cno::OscP::Type)) == cno::OscType::Wavetable;
        if (wavetable)
        {
            // checked, read and kept in the Wavetables folder on a thread of its own, as Import
            // wavetable... does (a dropped file used to be read here, with no limit on its size,
            // and was not kept)
            juce::Component::SafePointer<OscDisplay> self (this);
            ctx.proc.importWavetableSoon (osc, f, [self] (const juce::String& error)
            {
                if (self != nullptr && error.isNotEmpty() && self->ctx.showMessage)
                    self->ctx.showMessage (error);
            });
            break;
        }
        const juce::String error = ctx.proc.importSample (osc, f);
        if (error.isNotEmpty() && ctx.showMessage)
            ctx.showMessage (error);
        break;
    }
    repaint();
}

// =============================================================================================
FilterDisplay::FilterDisplay (UiContext& c, FilterIds filterIds) : ctx (c), ids (filterIds)
{
    ctx.addListener (this);
    shown = settings();
    shownOn = ctx.value (ids.on) > 0.5f;
}

FilterDisplay::~FilterDisplay()
{
    endDrag();                      // the window closed in the middle of a drag
    ctx.removeListener (this);
}

float FilterDisplay::live (int id) const
{
    const float n = ctx.display().modNorm[id].load (std::memory_order_relaxed);
    return n >= 0.0f ? cno::paramInfo (id).toValue (n) : ctx.value (id);
}

cno::MultiFilter::Settings FilterDisplay::settings() const
{
    cno::MultiFilter::Settings s;
    s.type = juce::roundToInt (ctx.value (ids.type));
    s.cutoff = live (ids.cutoff);
    s.res = live (ids.res);
    s.drive = live (ids.drive);
    s.morph = live (ids.morph);
    return s;
}

void FilterDisplay::tick()
{
    const auto s = settings();
    const bool on = ctx.value (ids.on) > 0.5f;
    if (s.type != shown.type || on != shownOn || std::abs (std::log (s.cutoff / shown.cutoff)) > 0.004f
         || std::abs (s.res - shown.res) > 0.003f || std::abs (s.morph - shown.morph) > 0.003f || std::abs (s.drive - shown.drive) > 0.01f)
    {
        shown = s;
        shownOn = on;
        repaint();
    }
}

void FilterDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto pl = b.withTrimmedBottom (14.0f);            // the frequencies are written underneath
    const float topDb = 18.0f, bottomDb = -36.0f;
    auto yOf = [&] (float db) { return pl.getY() + (topDb - db) / (topDb - bottomDb) * pl.getHeight(); };
    auto xOf = [&] (float hz) { return pl.getX() + std::log (hz / 20.0f) / std::log (1000.0f) * pl.getWidth(); };

    const auto labelFont = monoFont (8.0f);
    for (float f : { 200.0f, 2000.0f })
        dottedDown (g, std::round (xOf (f)), pl.getY(), b.getBottom(), col::rule (0.2f));
    g.setColour (col::rule (0.3f));
    g.fillRect (pl.getX(), pl.getBottom(), pl.getWidth(), 1.0f);

    g.setColour (col::slate);
    g.setFont (labelFont);
    const float ly = pl.getBottom() + 3.0f;
    g.drawText ("20", juce::Rectangle<float> (pl.getX() + 2.0f, ly, 30.0f, 10.0f), juce::Justification::centredLeft, false);
    g.drawText ("200", juce::Rectangle<float> (xOf (200.0f) + 3.0f, ly, 30.0f, 10.0f), juce::Justification::centredLeft, false);
    g.drawText ("2k", juce::Rectangle<float> (xOf (2000.0f) + 3.0f, ly, 30.0f, 10.0f), juce::Justification::centredLeft, false);
    g.drawText ("20k", juce::Rectangle<float> (pl.getRight() - 32.0f, ly, 30.0f, 10.0f), juce::Justification::centredRight, false);

    const juce::Colour c = shownOn ? col::ink : col::slate;
    juce::Path curve;
    const int n = juce::jmax (8, (int) pl.getWidth());
    for (int i = 0; i <= n; ++i)
    {
        const float hz = 20.0f * std::pow (1000.0f, (float) i / (float) n);
        const float mag = cno::MultiFilter::magnitude (shown, hz, 48000.0f);
        const float db = 20.0f * std::log10 (juce::jmax (1.0e-5f, mag));
        const float x = pl.getX() + (float) i / (float) n * pl.getWidth();
        const float y = juce::jlimit (pl.getY() - 1.0f, pl.getBottom() + 2.0f, yOf (db));
        if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }

    g.saveState();
    g.reduceClipRegion (pl.getSmallestIntegerContainer());
    g.setColour (c);
    g.strokePath (curve, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.restoreState();

    // the cutoff, marked above the curve
    if (shownOn)
    {
        g.setColour (col::buoy);
        g.fillRect (juce::jlimit (pl.getX(), pl.getRight() - 2.0f, xOf (shown.cutoff) - 1.0f), pl.getY(), 2.0f, 8.0f);
    }
}

void FilterDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (pointer.isOther (e) || passOnMenuClick (*this, e))
        return;
    endDrag();
    pointer.hold (e);
    dragging = true;
    startCutoffNorm = cno::paramInfo (ids.cutoff).toNorm (ctx.value (ids.cutoff));
    startRes = ctx.value (ids.res);
    ctx.beginGesture (ids.cutoff);
    ctx.beginGesture (ids.res);
}

void FilterDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || pointer.isOther (e))
        return;
    const float w = (float) juce::jmax (1, getWidth()), h = (float) juce::jmax (1, getHeight());
    ctx.setParam (ids.cutoff, cno::paramInfo (ids.cutoff).toValue (juce::jlimit (0.0f, 1.0f, startCutoffNorm + (float) e.getDistanceFromDragStartX() / w)));
    ctx.setParam (ids.res, juce::jlimit (0.0f, 1.0f, startRes - (float) e.getDistanceFromDragStartY() / h));
}

void FilterDisplay::mouseUp (const juce::MouseEvent& e)
{
    if (! pointer.isOther (e))
        endDrag();
}

void FilterDisplay::endDrag()
{
    pointer.release();
    if (! std::exchange (dragging, false))
        return;
    ctx.endGesture (ids.cutoff);
    ctx.endGesture (ids.res);
}

// =============================================================================================
EnvDisplay::EnvDisplay (UiContext& c) : ctx (c)
{
    ctx.addListener (this);
}

EnvDisplay::~EnvDisplay()
{
    endDrag();                      // the window closed in the middle of a drag
    ctx.removeListener (this);
}

void EnvDisplay::setEnvelope (int index)
{
    endDrag();                      // (the gesture belongs to the envelope it began on)
    env = juce::jlimit (0, cno::kNumEnvs - 1, index);
    hover = drag = -1;
    liveX = -1.0f;
    repaint();
}

EnvDisplay::Geo EnvDisplay::geo() const
{
    using namespace cno;
    const auto a = getLocalBounds().toFloat().reduced (4.0f, 0.0f).withTrimmedTop (4.0f).withTrimmedBottom (2.0f);
    Geo q;
    q.width = a.getWidth();
    q.top = a.getY();
    q.bottom = a.getBottom();
    q.x0 = a.getX();
    q.xDelay = q.x0 + 0.10f * q.width * pn (EnvP::Delay);
    q.xAttack = q.xDelay + 0.20f * q.width * pn (EnvP::Attack);
    q.xHold = q.xAttack + 0.10f * q.width * pn (EnvP::Hold);
    q.xDecay = q.xHold + 0.22f * q.width * pn (EnvP::Decay);
    q.xSustain = q.xDecay + 0.14f * q.width;
    q.xRelease = q.xSustain + 0.24f * q.width * pn (EnvP::Release);
    q.sustain = pv (EnvP::Sustain);
    q.ac = pv (EnvP::AtkCurve);
    q.dc = pv (EnvP::DecCurve);
    q.rc = pv (EnvP::RelCurve);
    return q;
}

juce::Point<float> EnvDisplay::handlePos (const Geo& q, int handle) const
{
    const float h = q.bottom - q.top;
    auto shape = [] (float t, float c) { return cno::Envelope::shape (t, c); };
    switch (handle)
    {
        case Attack:        return { q.xAttack, q.top };
        case Decay:         return { q.xDecay, q.bottom - q.sustain * h };
        case Release:       return { q.xRelease, q.bottom };
        case AttackCurve:   return { 0.5f * (q.xDelay + q.xAttack), q.bottom - shape (0.5f, q.ac) * h };
        case DecayCurve:    return { 0.5f * (q.xHold + q.xDecay), q.bottom - (1.0f + (q.sustain - 1.0f) * shape (0.5f, q.dc)) * h };
        case ReleaseCurve:  return { 0.5f * (q.xSustain + q.xRelease), q.bottom - q.sustain * (1.0f - shape (0.5f, q.rc)) * h };
        default: break;
    }
    return {};
}

int EnvDisplay::handleAt (juce::Point<float> p) const
{
    const Geo q = geo();
    int best = -1;
    float bestDistance = 10.0f;
    for (int h = Attack; h <= ReleaseCurve; ++h)
    {
        // a curve handle on a segment of no length has nothing to bend
        if (h == AttackCurve && q.xAttack - q.xDelay < 6.0f) continue;
        if (h == DecayCurve && (q.xDecay - q.xHold < 6.0f || q.sustain > 0.98f)) continue;
        if (h == ReleaseCurve && (q.xRelease - q.xSustain < 6.0f || q.sustain < 0.02f)) continue;
        const float d = p.getDistanceFrom (handlePos (q, h)) + (h >= AttackCurve ? 2.0f : 0.0f);
        if (d < bestDistance) { bestDistance = d; best = h; }
    }
    return best;
}

void EnvDisplay::tick()
{
    bool changed = false;
    for (int i = 0; i < cno::EnvP::Count; ++i)
    {
        const float v = pv (i);
        if (! juce::exactlyEqual (v, shownValues[i])) { shownValues[i] = v; changed = true; }
    }

    const auto& d = ctx.display();
    const int stage = d.envStage[env].load (std::memory_order_relaxed);
    const float pos = juce::jlimit (0.0f, 1.0f, d.envPos[env].load (std::memory_order_relaxed));
    float x = -1.0f, y = 0.0f;
    if (stage != cno::Envelope::Idle && d.activeVoices.load (std::memory_order_relaxed) > 0)
    {
        const Geo q = geo();
        switch (stage)
        {
            case cno::Envelope::Delay:   x = q.x0 + pos * (q.xDelay - q.x0); break;
            case cno::Envelope::Attack:  x = q.xDelay + pos * (q.xAttack - q.xDelay); break;
            case cno::Envelope::Hold:    x = q.xAttack + pos * (q.xHold - q.xAttack); break;
            case cno::Envelope::Decay:   x = q.xHold + pos * (q.xDecay - q.xHold); break;
            case cno::Envelope::Sustain: x = 0.5f * (q.xDecay + q.xSustain); break;
            default:                     x = q.xSustain + pos * (q.xRelease - q.xSustain); break;
        }
        y = q.bottom - juce::jlimit (0.0f, 1.0f, d.envLevel[env].load (std::memory_order_relaxed)) * (q.bottom - q.top);
    }

    if (std::abs (x - liveX) > 0.4f || std::abs (y - liveY) > 0.4f)
    {
        liveX = x;
        liveY = y;
        changed = true;
    }

    if (changed)
        repaint();
}

void EnvDisplay::paint (juce::Graphics& g)
{
    const Geo q = geo();
    const float h = q.bottom - q.top;
    auto shape = [] (float t, float curve) { return cno::Envelope::shape (t, curve); };

    g.setColour (col::rule (0.35f));
    g.fillRect (0.0f, q.bottom, (float) getWidth(), 1.0f);

    juce::Path path;
    path.startNewSubPath (q.x0, q.bottom);
    path.lineTo (q.xDelay, q.bottom);
    const int steps = 20;
    for (int i = 1; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        path.lineTo (q.xDelay + t * (q.xAttack - q.xDelay), q.bottom - shape (t, q.ac) * h);
    }
    path.lineTo (q.xHold, q.top);
    for (int i = 1; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        path.lineTo (q.xHold + t * (q.xDecay - q.xHold), q.bottom - (1.0f + (q.sustain - 1.0f) * shape (t, q.dc)) * h);
    }
    path.lineTo (q.xSustain, q.bottom - q.sustain * h);
    for (int i = 1; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        path.lineTo (q.xSustain + t * (q.xRelease - q.xSustain), q.bottom - q.sustain * (1.0f - shape (t, q.rc)) * h);
    }

    juce::Path fill (path);
    fill.lineTo (q.xRelease, q.bottom);
    fill.closeSubPath();
    hatch (g, fill, col::rule (0.14f));
    g.setColour (col::ink);
    g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // the note-off point
    dottedDown (g, std::round (q.xSustain), q.top, q.bottom, col::rule (0.3f));

    for (int hnd = Attack; hnd <= ReleaseCurve; ++hnd)
    {
        if (hnd == AttackCurve && q.xAttack - q.xDelay < 6.0f) continue;
        if (hnd == DecayCurve && (q.xDecay - q.xHold < 6.0f || q.sustain > 0.98f)) continue;
        if (hnd == ReleaseCurve && (q.xRelease - q.xSustain < 6.0f || q.sustain < 0.02f)) continue;
        const auto p = handlePos (q, hnd);
        const bool active = hnd == hover || hnd == drag;
        if (hnd >= AttackCurve)
        {
            const float r = active ? 3.2f : 2.4f;
            g.setColour (col::paper);
            g.fillEllipse (p.x - r, p.y - r, r * 2.0f, r * 2.0f);
            g.setColour (active ? col::buoy : col::slate);
            g.drawEllipse (p.x - r, p.y - r, r * 2.0f, r * 2.0f, 1.2f);
        }
        else
        {
            handle (g, p, active ? 7.0f : 6.0f, active);
        }
    }

    if (liveX >= 0.0f)
    {
        g.setColour (col::buoy);
        g.fillEllipse (liveX - 2.5f, liveY - 2.5f, 5.0f, 5.0f);
    }

    const int shownHandle = drag >= 0 ? drag : hover;
    if (shownHandle >= 0)
    {
        using namespace cno;
        static const int which[6] = { EnvP::Attack, EnvP::Decay, EnvP::Release, EnvP::AtkCurve, EnvP::DecCurve, EnvP::RelCurve };
        const auto& info = paramInfo (envParam (env, which[shownHandle]));
        juce::String text = toJuce (info.name).fromFirstOccurrenceOf (" ", false, false).fromFirstOccurrenceOf (" ", false, false)
                          + "  " + toJuce (info.format (pv (which[shownHandle])));
        if (shownHandle == Decay)
            text += "   Sustain  " + toJuce (paramInfo (envParam (env, EnvP::Sustain)).format (pv (EnvP::Sustain)));
        drawValue (g, text, getLocalBounds().toFloat().reduced (2.0f, 0.0f).removeFromTop (13.0f), col::slate,
                   juce::Justification::centredRight, 10.0f);
    }
}

void EnvDisplay::mouseMove (const juce::MouseEvent& e)
{
    const int h = handleAt (e.position);
    if (h != hover)
    {
        hover = h;
        repaint();
    }
}

void EnvDisplay::mouseDown (const juce::MouseEvent& e)
{
    using namespace cno;
    if (pointer.isOther (e) || passOnMenuClick (*this, e))
        return;
    endDrag();
    pointer.hold (e);
    drag = handleAt (e.position);
    downAt = e.position;
    switch (drag)
    {
        case Attack:       startA = pn (EnvP::Attack);   ctx.beginGesture (envParam (env, EnvP::Attack)); break;
        case Decay:        startA = pn (EnvP::Decay);    startB = pv (EnvP::Sustain);
                           ctx.beginGesture (envParam (env, EnvP::Decay)); ctx.beginGesture (envParam (env, EnvP::Sustain)); break;
        case Release:      startA = pn (EnvP::Release);  ctx.beginGesture (envParam (env, EnvP::Release)); break;
        case AttackCurve:  startA = pv (EnvP::AtkCurve); ctx.beginGesture (envParam (env, EnvP::AtkCurve)); break;
        case DecayCurve:   startA = pv (EnvP::DecCurve); ctx.beginGesture (envParam (env, EnvP::DecCurve)); break;
        case ReleaseCurve: startA = pv (EnvP::RelCurve); ctx.beginGesture (envParam (env, EnvP::RelCurve)); break;
        default: break;
    }
    repaint();
}

void EnvDisplay::mouseDrag (const juce::MouseEvent& e)
{
    using namespace cno;
    if (drag < 0 || pointer.isOther (e))
        return;
    const Geo q = geo();
    const float dx = e.position.x - downAt.x, dy = e.position.y - downAt.y, h = juce::jmax (1.0f, q.bottom - q.top);
    auto setNorm = [&] (int offset, float n)
    {
        const int id = envParam (env, offset);
        ctx.setParam (id, paramInfo (id).toValue (juce::jlimit (0.0f, 1.0f, n)));
    };
    auto setValue = [&] (int offset, float v, float lo, float hi) { ctx.setParam (envParam (env, offset), juce::jlimit (lo, hi, v)); };

    switch (drag)
    {
        case Attack:       setNorm (EnvP::Attack, startA + dx / (0.20f * q.width)); break;
        case Decay:        setNorm (EnvP::Decay, startA + dx / (0.22f * q.width));
                           setValue (EnvP::Sustain, startB - dy / h, 0.0f, 1.0f); break;
        case Release:      setNorm (EnvP::Release, startA + dx / (0.24f * q.width)); break;
        case AttackCurve:  setValue (EnvP::AtkCurve, startA + dy / 45.0f, -1.0f, 1.0f); break;
        case DecayCurve:   setValue (EnvP::DecCurve, startA - dy / 45.0f, -1.0f, 1.0f); break;
        case ReleaseCurve: setValue (EnvP::RelCurve, startA - dy / 45.0f, -1.0f, 1.0f); break;
        default: break;
    }
}

void EnvDisplay::mouseUp (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    endDrag();
    repaint();
}

void EnvDisplay::endDrag()
{
    using namespace cno;
    pointer.release();
    const int was = std::exchange (drag, -1);
    switch (was)
    {
        case Attack:       ctx.endGesture (envParam (env, EnvP::Attack)); break;
        case Decay:        ctx.endGesture (envParam (env, EnvP::Decay)); ctx.endGesture (envParam (env, EnvP::Sustain)); break;
        case Release:      ctx.endGesture (envParam (env, EnvP::Release)); break;
        case AttackCurve:  ctx.endGesture (envParam (env, EnvP::AtkCurve)); break;
        case DecayCurve:   ctx.endGesture (envParam (env, EnvP::DecCurve)); break;
        case ReleaseCurve: ctx.endGesture (envParam (env, EnvP::RelCurve)); break;
        default: break;
    }
}

void EnvDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    using namespace cno;
    if (pointer.isOther (e) || e.mods.isPopupMenu())
        return;
    const int h = handleAt (e.position);
    const int offset = h == AttackCurve ? EnvP::AtkCurve : (h == DecayCurve ? EnvP::DecCurve : (h == ReleaseCurve ? EnvP::RelCurve : -1));
    if (offset >= 0)
        ctx.proc.setValue (envParam (env, offset), 0.0f);          // straight line
}

// =============================================================================================
namespace
{
    // What a screen reader is told of a drawing (a step pattern, an LFO shape): its title, and the
    // drawing in words as its value. The value is read only: the drawing is made with the mouse.
    class DrawingInWords : public juce::AccessibilityTextValueInterface
    {
    public:
        explicit DrawingInWords (std::function<juce::String()> words) : say (std::move (words)) {}
        bool isReadOnly() const override                          { return true; }
        juce::String getCurrentValueAsString() const override     { return say(); }
        void setValueAsString (const juce::String&) override      {}
    private:
        std::function<juce::String()> say;
    };

    std::unique_ptr<juce::AccessibilityHandler> drawingHandler (juce::Component& c, std::function<juce::String()> words)
    {
        return std::make_unique<juce::AccessibilityHandler> (c, juce::AccessibilityRole::image, juce::AccessibilityActions(),
                                                             juce::AccessibilityHandler::Interfaces { std::make_unique<DrawingInWords> (std::move (words)) });
    }

    void tellScreenReader (juce::Component& c)
    {
        if (auto* h = c.getAccessibilityHandler())
            h->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
    }
}

StepEditor::StepEditor (UiContext& c) : ctx (c)
{
    setTitle ("S1 steps");
    setDescription ("Drawn with the mouse");
    setComponentID ("stepEditor");
    ctx.addListener (this);
    pat = ctx.patch().lfos.seq[0];
    setTooltip ("Drag across the bars to draw the steps. Shift snaps to the grid. Double-click a bar to reset it. "
                "Click the marks under the bars to slide into a step.");
}

StepEditor::~StepEditor()
{
    ctx.removeListener (this);
}

std::unique_ptr<juce::AccessibilityHandler> StepEditor::createAccessibilityHandler()
{
    return drawingHandler (*this, [this] { return spoken(); });
}

juce::String StepEditor::spoken() const
{
    const int n = numSteps();
    juce::StringArray steps;
    for (int i = 0; i < n; ++i)
    {
        juce::String s = juce::String (i + 1) + ": " + juce::String (juce::roundToInt (pat.value[i] * 100.0f)) + "%";
        if (pat.chance[i] < 0.995f) s << ", chance " << juce::roundToInt (pat.chance[i] * 100.0f) << "%";
        if (pat.slide[i])           s << ", slides";
        steps.add (s);
    }
    return juce::String (n) + " steps. " + steps.joinIntoString ("; ");
}

void StepEditor::setSeq (int index)
{
    seq = juce::jlimit (0, cno::kNumSeqs - 1, index);
    setTitle ("S" + juce::String (seq + 1) + " steps");
    drag = Drag::None;
    pointer.release();
    hoverStep = -1;
    pat = ctx.patch().lfos.seq[seq];
    shownSteps = numSteps();
    repaint();
}

void StepEditor::setPattern (const cno::SeqPattern& p)
{
    pat = p;
    commit();
}

namespace
{
    bool samePattern (const cno::SeqPattern& a, const cno::SeqPattern& b)
    {
        for (int i = 0; i < cno::kMaxSeqSteps; ++i)
            if (! juce::exactlyEqual (a.value[i], b.value[i]) || ! juce::exactlyEqual (a.chance[i], b.chance[i]) || a.slide[i] != b.slide[i])
                return false;
        return true;
    }
}

void StepEditor::patchChanged()
{
    const auto& now = ctx.patch().lfos.seq[seq];
    if (drag != Drag::None)
    {
        if (samePattern (now, sent))
            return;                         // the stroke's own steps, coming back
        // Something else changed the pattern while it was being drawn (a preset loaded, an undo):
        // the stroke ends there. Its next move used to write the old pattern back over the new.
        drag = Drag::None;
        pointer.release();
    }
    pat = now;
    repaint();
    tellScreenReader (*this);
}

void StepEditor::commit()
{
    sent = pat;
    ctx.proc.setSeqPattern (seq, pat);
    repaint();
    tellScreenReader (*this);
}

int StepEditor::numSteps() const
{
    return juce::jlimit (1, cno::kMaxSeqSteps, juce::roundToInt (ctx.value (cno::seqParam (seq, cno::SeqP::Steps))));
}

void StepEditor::tick()
{
    const int step = ctx.display().seqStep[seq].load (std::memory_order_relaxed);
    const int n = numSteps();
    if (step != liveStep || n != shownSteps)
    {
        liveStep = step;
        shownSteps = n;
        repaint();
    }
}

juce::Rectangle<float> StepEditor::barArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop (16.0f).withTrimmedBottom (14.0f);
}

juce::Rectangle<float> StepEditor::slideRow() const
{
    const auto b = getLocalBounds().toFloat();
    return { b.getX(), b.getBottom() - 13.0f, b.getWidth(), 11.0f };
}

juce::Rectangle<float> StepEditor::switchBox (bool chance) const
{
    const float w = 46.0f;
    const float right = (float) getWidth();
    return chance ? juce::Rectangle<float> (right - w, 0.0f, w, 13.0f) : juce::Rectangle<float> (right - 2.0f * w - 2.0f, 0.0f, w, 13.0f);
}

int StepEditor::stepAt (float x) const
{
    const auto a = barArea();
    const float w = stepWidth();
    if (! (w > 0.0f))
        return 0;
    return juce::jlimit (0, cno::kMaxSeqSteps - 1, (int) std::floor (juce::jlimit (-1.0f, (float) cno::kMaxSeqSteps, (x - a.getX()) / w)));
}

float StepEditor::levelAt (float y, bool snap) const
{
    const auto a = barArea();
    if (chanceMode)
    {
        float c = juce::jlimit (0.0f, 1.0f, (a.getBottom() - y) / a.getHeight());
        if (snap) c = std::round (c * 10.0f) / 10.0f;
        return c;
    }
    float v = juce::jlimit (-1.0f, 1.0f, (a.getCentreY() - y) / (a.getHeight() * 0.5f));
    if (snap) v = std::round (v * 8.0f) / 8.0f;
    return v;
}

void StepEditor::setLevel (int step, float level)
{
    if (chanceMode) pat.chance[step] = level;
    else            pat.value[step] = level;
}

void StepEditor::paint (juce::Graphics& g)
{
    const auto a = barArea();
    const float sw = stepWidth();
    const int n = shownSteps;

    // grid: a dotted line every beat of four steps, the zero line, the floor
    for (int i = 4; i < cno::kMaxSeqSteps; i += 4)
        dottedDown (g, std::round (a.getX() + sw * (float) i), a.getY(), a.getBottom(), col::rule (i % 16 == 0 ? 0.35f : 0.2f));
    g.setColour (col::rule (0.35f));
    if (chanceMode) g.fillRect (a.getX(), a.getBottom() - 0.5f, sw * (float) n, 1.0f);
    else            g.fillRect (a.getX(), std::round (a.getCentreY()) - 0.5f, sw * (float) n, 1.0f);
    g.fillRect (0.0f, (float) getHeight() - 1.0f, (float) getWidth(), 1.0f);

    // step numbers on the beats
    for (int i = 0; i < cno::kMaxSeqSteps; i += 4)
        drawValue (g, juce::String (i + 1), { a.getX() + sw * (float) i + 1.0f, 1.0f, sw * 3.0f, 12.0f },
                   i < n ? col::slate : col::rule (0.35f), juce::Justification::centredLeft, 9.5f, Weight::Regular);

    // the bars
    for (int i = 0; i < cno::kMaxSeqSteps; ++i)
    {
        const bool on = i < n;
        const bool playing = on && i == liveStep;
        const bool hovered = i == hoverStep;
        const float x = a.getX() + sw * (float) i + sw * 0.2f;
        const float w = juce::jmax (2.0f, sw * 0.6f);
        juce::Colour c = playing ? col::buoy : (on ? col::ink : col::rule (0.35f));

        if (chanceMode)
        {
            const float h = juce::jmax (1.0f, pat.chance[i] * a.getHeight());
            const juce::Rectangle<float> r (x, a.getBottom() - h, w, h);
            g.setColour (c);
            g.drawRect (r, hovered ? 1.6f : 1.0f);
        }
        else
        {
            const float y = a.getCentreY() - pat.value[i] * a.getHeight() * 0.5f;
            const juce::Rectangle<float> r (x, juce::jmin (y, a.getCentreY()), w, juce::jmax (1.0f, std::abs (y - a.getCentreY())));
            if (on && ! playing) c = c.withAlpha (0.35f + 0.65f * pat.chance[i]);
            g.setColour (c);
            g.fillRect (r);
            if (hovered)
            {
                g.setColour (col::ink);
                g.drawRect (r.expanded (1.0f), 1.0f);
            }
        }

        // slide mark: an orange rising stroke when on, a short grey dash when off
        const auto row = slideRow();
        const float cx = a.getX() + sw * ((float) i + 0.5f);
        if (pat.slide[i])
        {
            g.setColour (on ? col::buoy : col::rule (0.35f));
            g.drawLine (a.getX() + sw * (float) i + 2.0f, row.getBottom() - 2.0f, a.getX() + sw * (float) (i + 1) - 2.0f, row.getY() + 2.0f, 1.3f);
        }
        else
        {
            g.setColour (on ? col::rule (0.45f) : col::rule (0.2f));
            g.fillRect (cx - 2.0f, row.getCentreY() - 0.5f, 4.0f, 1.0f);
        }
    }

    // the steps past STEPS are faded out
    g.setColour (col::paper.withAlpha (0.45f));
    g.fillRect (a.withLeft (a.getX() + sw * (float) n));

    // the hovered step's value, top left after the numbers
    if (hoverStep >= 0)
    {
        const juce::String v = chanceMode ? juce::String (juce::roundToInt (pat.chance[hoverStep] * 100.0f)) + " %"
                                          : juce::String (pat.value[hoverStep], 2);
        const auto box = juce::Rectangle<float> (switchBox (false).getX() - 112.0f, 0.0f, 108.0f, 14.0f);
        g.setColour (col::paper);
        g.fillRect (box);
        drawValue (g, "STEP " + juce::String (hoverStep + 1) + "  " + v, box, col::ink, juce::Justification::centredRight, 10.0f);
    }

    // VALUE / CHANCE
    for (const bool chance : { false, true })
    {
        const auto r = switchBox (chance);
        const bool on = chance == chanceMode;
        g.setColour (on ? col::ink : col::paper);
        g.fillRect (r);
        g.setColour (on ? col::ink : col::slate);
        g.drawRect (r, 1.0f);
        drawLabel (g, chance ? "CHANCE" : "VALUE", r, on ? col::paper : col::slate, juce::Justification::centred, 9.0f);
    }
}

void StepEditor::mouseMove (const juce::MouseEvent& e)
{
    const bool inSwitch = switchBox (false).contains (e.position) || switchBox (true).contains (e.position);
    const int step = (inSwitch || e.position.y < barArea().getY()) ? -1 : stepAt (e.position.x);
    setMouseCursor (inSwitch ? juce::MouseCursor::PointingHandCursor
                             : (slideRow().contains (e.position) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::CrosshairCursor));
    if (step != hoverStep)
    {
        hoverStep = step;
        repaint();
    }
}

void StepEditor::mouseDown (const juce::MouseEvent& e)
{
    if (pointer.isOther (e) || passOnMenuClick (*this, e))     // a second finger while one draws, or a right-click
        return;
    if (switchBox (false).contains (e.position)) { setEditingChance (false); return; }
    if (switchBox (true).contains (e.position))  { setEditingChance (true); return; }
    if (e.position.y < barArea().getY())
        return;

    const int step = stepAt (e.position.x);
    lastStep = step;
    pointer.hold (e);
    if (slideRow().contains (e.position))
    {
        drag = Drag::Slides;
        slideState = ! pat.slide[step];
        pat.slide[step] = slideState;
        commit();
        return;
    }

    drag = Drag::Bars;
    lastLevel = levelAt (e.position.y, e.mods.isShiftDown());
    setLevel (step, lastLevel);
    hoverStep = step;
    commit();
}

void StepEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::None || pointer.isOther (e))
        return;
    const int step = stepAt (e.position.x);

    if (drag == Drag::Slides)
    {
        bool changed = false;
        for (int i = juce::jmin (step, lastStep); i <= juce::jmax (step, lastStep); ++i)
            if (pat.slide[i] != slideState) { pat.slide[i] = slideState; changed = true; }
        lastStep = step;
        if (changed) commit();
        return;
    }

    // fill every step between the last position and this one, so a quick stroke leaves no gaps
    const float level = levelAt (e.position.y, e.mods.isShiftDown());
    const int from = lastStep;
    const int count = std::abs (step - from);
    for (int k = 0; k <= count; ++k)
    {
        const int i = from + (step > from ? k : -k);
        const float t = count == 0 ? 1.0f : (float) k / (float) count;
        setLevel (i, lastLevel + (level - lastLevel) * t);
    }
    lastStep = step;
    lastLevel = level;
    hoverStep = step;
    commit();
}

void StepEditor::mouseUp (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    pointer.release();
    drag = Drag::None;
    repaint();
}

void StepEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.position.y < barArea().getY() || slideRow().contains (e.position))
        return;
    setLevel (stepAt (e.position.x), chanceMode ? 1.0f : 0.0f);
    commit();
}

// =============================================================================================
LfoEditor::LfoEditor (UiContext& c) : ctx (c)
{
    setTitle ("LFO 1 shape");
    setDescription ("Drawn with the mouse");
    ctx.addListener (this);
    shape = ctx.patch().lfos.shape[0];
    setTooltip ("Drag points to draw the shape. Drag a line to bend it. Double-click to add or remove a point. Shift snaps to the grid.");
}

LfoEditor::~LfoEditor()
{
    ctx.removeListener (this);
}

std::unique_ptr<juce::AccessibilityHandler> LfoEditor::createAccessibilityHandler()
{
    return drawingHandler (*this, [this] { return spoken(); });
}

juce::String LfoEditor::spoken() const
{
    juce::StringArray points;
    for (int i = 0; i < shape.numPoints; ++i)
        points.add (juce::String (juce::roundToInt (shape.x[i] * 100.0f)) + "% along: " + juce::String (juce::roundToInt (shape.y[i] * 100.0f)) + "%"
                    + (std::abs (shape.curve[i]) >= 0.002f ? ", bent" : ""));
    return juce::String (shape.numPoints) + (shape.numPoints == 1 ? " point. " : " points. ") + points.joinIntoString ("; ");
}

void LfoEditor::setLfo (int index)
{
    lfo = juce::jlimit (0, cno::kNumLfos - 1, index);
    setTitle ("LFO " + juce::String (lfo + 1) + " shape");
    dragPoint = dragSegment = hoverPoint = hoverSegment = -1;
    shape = ctx.patch().lfos.shape[lfo];
    shownType = juce::roundToInt (ctx.value (cno::lfoParam (lfo, cno::LfoP::Type)));
    repaint();
}

void LfoEditor::setShape (const cno::LfoShape& s)
{
    shape = s;
    commit();
}

void LfoEditor::patchChanged()
{
    if (dragPoint < 0 && dragSegment < 0)
    {
        shape = ctx.patch().lfos.shape[lfo];
        repaint();
        tellScreenReader (*this);
    }
}

void LfoEditor::commit()
{
    ctx.proc.setLfoShape (lfo, shape);
    repaint();
    tellScreenReader (*this);
}

void LfoEditor::tick()
{
    const int type = juce::roundToInt (ctx.value (cno::lfoParam (lfo, cno::LfoP::Type)));
    const float phase = ctx.display().lfoPhase[lfo].load (std::memory_order_relaxed);
    if (type != shownType || std::abs (phase - livePhase) > 0.002f)
    {
        shownType = type;
        livePhase = phase;
        repaint();
    }
}

juce::Point<float> LfoEditor::toScreen (float x, float y) const
{
    const auto pl = plot();
    return { pl.getX() + x * pl.getWidth(), pl.getBottom() - y * pl.getHeight() };
}

int LfoEditor::pointAt (juce::Point<float> p) const
{
    int best = -1;
    float bestDistance = 9.0f;
    for (int i = 0; i < shape.numPoints; ++i)
    {
        const float d = p.getDistanceFrom (toScreen (shape.x[i], shape.y[i]));
        if (d < bestDistance) { bestDistance = d; best = i; }
    }
    return best;
}

int LfoEditor::segmentAt (juce::Point<float> p) const
{
    const auto pl = plot();
    const float x = (p.x - pl.getX()) / pl.getWidth();
    if (x < 0.0f || x > 1.0f)
        return -1;
    for (int i = 0; i < shape.numPoints - 1; ++i)
        if (x >= shape.x[i] && x <= shape.x[i + 1] && shape.x[i + 1] - shape.x[i] > 0.004f)
            return std::abs (toScreen (x, shape.eval (x)).y - p.y) < 12.0f ? i : -1;
    return -1;
}

void LfoEditor::paint (juce::Graphics& g)
{
    const auto pl = plot();
    const juce::Colour c = col::ink;

    for (int i = 1; i < 4; ++i)
        dottedDown (g, std::round (pl.getX() + pl.getWidth() * (float) i / 4.0f), 0.0f, (float) getHeight(), col::rule (0.2f));
    g.setColour (col::rule (0.35f));
    g.fillRect (0.0f, (float) getHeight() - 2.0f, (float) getWidth(), 1.0f);

    if (shownType != cno::LfoType::Shape)
    {
        // random types have no shape to draw: show what they do
        juce::Path path;
        juce::Random random (shownType == cno::LfoType::SampleHold ? 11 : 23);
        float previous = random.nextFloat();
        for (int i = 0; i < 8; ++i)
        {
            const float next = random.nextFloat();
            const float xa = (float) i / 8.0f, xb = (float) (i + 1) / 8.0f;
            if (shownType == cno::LfoType::SampleHold)
            {
                const auto a = toScreen (xa, previous), b = toScreen (xb, previous);
                if (i == 0) path.startNewSubPath (a); else path.lineTo (a);
                path.lineTo (b);
            }
            else
            {
                for (int k = 0; k <= 10; ++k)
                {
                    const float t = (float) k / 10.0f, s = t * t * (3.0f - 2.0f * t);
                    const auto pt = toScreen (xa + (xb - xa) * t, previous + (next - previous) * s);
                    if (i == 0 && k == 0) path.startNewSubPath (pt); else path.lineTo (pt);
                }
            }
            previous = next;
        }
        g.setColour (c.withAlpha (0.75f));
        g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        drawLabel (g, shownType == cno::LfoType::SampleHold ? "Random steps" : "Random glide", pl.reduced (2.0f, 0.0f).removeFromTop (12.0f), col::slate);
        if (livePhase >= 0.0f)
        {
            const float value = ctx.display().lfoValue[lfo].load (std::memory_order_relaxed);
            const auto dot = toScreen (juce::jlimit (0.0f, 1.0f, livePhase), juce::jlimit (0.0f, 1.0f, value));
            g.setColour (col::buoy);
            g.fillRect (dot.x - 0.75f, 0.0f, 1.5f, (float) getHeight());
        }
        return;
    }

    if (shape.numPoints < 2)
        return;

    juce::Path path;
    for (int i = 0; i < shape.numPoints - 1; ++i)
    {
        const auto a = toScreen (shape.x[i], shape.y[i]);
        if (i == 0) path.startNewSubPath (a); else path.lineTo (a);
        const float w = shape.x[i + 1] - shape.x[i];
        if (std::abs (shape.curve[i]) > 0.002f && w > 1.0e-4f)
            for (int k = 1; k < 16; ++k)
            {
                const float t = (float) k / 16.0f;
                path.lineTo (toScreen (shape.x[i] + w * t, shape.y[i] + (shape.y[i + 1] - shape.y[i]) * cno::LfoShape::curveMap (t, shape.curve[i])));
            }
    }
    path.lineTo (toScreen (shape.x[shape.numPoints - 1], shape.y[shape.numPoints - 1]));

    g.setColour (c);
    g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // where the LFO is now: an orange line through the whole height
    if (livePhase >= 0.0f)
    {
        const auto top = toScreen (livePhase, 1.0f);
        g.setColour (col::buoy);
        g.fillRect (top.x - 0.75f, 0.0f, 1.5f, (float) getHeight());
    }

    // the points: small squares, orange when they are being moved
    for (int i = 0; i < shape.numPoints; ++i)
    {
        const auto p = toScreen (shape.x[i], shape.y[i]);
        const bool active = i == hoverPoint || i == dragPoint;
        const auto r = juce::Rectangle<float> (active ? 6.0f : 4.5f, active ? 6.0f : 4.5f).withCentre (p);
        g.setColour (active ? col::buoy : col::paper);
        g.fillRect (r);
        g.setColour (active ? col::buoy : col::ink);
        g.drawRect (r, 1.2f);
    }
}

void LfoEditor::mouseMove (const juce::MouseEvent& e)
{
    const int point = pointAt (e.position);
    const int segment = point < 0 ? segmentAt (e.position) : -1;
    if (point != hoverPoint || segment != hoverSegment)
    {
        hoverPoint = point;
        hoverSegment = segment;
        setMouseCursor (point >= 0 ? juce::MouseCursor::PointingHandCursor
                                   : (segment >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor));
        repaint();
    }
}

void LfoEditor::mouseDown (const juce::MouseEvent& e)
{
    if (passOnMenuClick (*this, e) || shownType != cno::LfoType::Shape)
        return;
    downAt = e.position;
    dragPoint = pointAt (e.position);
    dragSegment = dragPoint < 0 ? segmentAt (e.position) : -1;
    if (dragSegment >= 0)
        startCurve = shape.curve[dragSegment];
}

void LfoEditor::mouseDrag (const juce::MouseEvent& e)
{
    const auto pl = plot();
    if (dragPoint >= 0 && dragPoint < shape.numPoints)
    {
        float x = (e.position.x - pl.getX()) / pl.getWidth();
        float y = (pl.getBottom() - e.position.y) / pl.getHeight();
        if (e.mods.isShiftDown())
        {
            x = std::round (x * 16.0f) / 16.0f;
            y = std::round (y * 8.0f) / 8.0f;
        }
        const int i = dragPoint;
        if (i == 0) x = 0.0f;
        else if (i == shape.numPoints - 1) x = 1.0f;
        else x = juce::jlimit (shape.x[i - 1], shape.x[i + 1], x);
        shape.x[i] = juce::jlimit (0.0f, 1.0f, x);
        shape.y[i] = juce::jlimit (0.0f, 1.0f, y);
        commit();
    }
    else if (dragSegment >= 0 && dragSegment < shape.numPoints - 1)
    {
        const int i = dragSegment;
        const float direction = shape.y[i + 1] >= shape.y[i] ? 1.0f : -1.0f;
        shape.curve[i] = juce::jlimit (-1.0f, 1.0f, startCurve + (e.position.y - downAt.y) / 60.0f * direction);
        commit();
    }
}

void LfoEditor::mouseUp (const juce::MouseEvent&)
{
    dragPoint = dragSegment = -1;
    repaint();
}

void LfoEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || shownType != cno::LfoType::Shape)
        return;

    const int i = pointAt (e.position);
    if (i > 0 && i < shape.numPoints - 1)
    {
        for (int k = i; k < shape.numPoints - 1; ++k)
        {
            shape.x[k] = shape.x[k + 1];
            shape.y[k] = shape.y[k + 1];
            shape.curve[k] = shape.curve[k + 1];
        }
        --shape.numPoints;
        commit();
    }
    else if (i < 0 && shape.numPoints < cno::kMaxLfoPoints && shape.numPoints >= 2)
    {
        const auto pl = plot();
        const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - pl.getX()) / pl.getWidth());
        const float y = juce::jlimit (0.0f, 1.0f, (pl.getBottom() - e.position.y) / pl.getHeight());
        int at = 1;
        while (at < shape.numPoints - 1 && shape.x[at] < x) ++at;
        for (int k = shape.numPoints; k > at; --k)
        {
            shape.x[k] = shape.x[k - 1];
            shape.y[k] = shape.y[k - 1];
            shape.curve[k] = shape.curve[k - 1];
        }
        shape.x[at] = x;
        shape.y[at] = y;
        shape.curve[at] = 0.0f;
        ++shape.numPoints;
        commit();
    }
}

// =============================================================================================
Scope::Scope (UiContext& c) : ctx (c)
{
    ctx.addListener (this);
    points.assign (256, 0.0f);
}

Scope::~Scope()
{
    ctx.removeListener (this);
}

void Scope::tick()
{
    const auto& d = ctx.display();
    constexpr int size = cno::kScopeSize, window = size / 2;
    float buffer[cno::kScopeSize];
    const int writePos = d.scopePos.load (std::memory_order_relaxed);
    float peak = 0.0f;
    for (int i = 0; i < size; ++i)
    {
        buffer[i] = d.scope[(size_t) ((writePos + i) & (size - 1))].load (std::memory_order_relaxed);
        peak = juce::jmax (peak, std::abs (buffer[i]));
    }

    shownPeak = juce::jmax (peak, shownPeak * 0.9f);
    if (peak < 1.0e-4f)
    {
        if (! silent)
        {
            silent = true;
            std::fill (points.begin(), points.end(), 0.0f);
            repaint();
        }
        return;
    }

    silent = false;
    int start = 0;
    for (int i = 1; i < window; ++i)
        if (buffer[i - 1] <= 0.0f && buffer[i] > 0.0f) { start = i; break; }

    // two values per column (lowest and highest), so fast waveforms keep their outline
    const int columns = (int) points.size() / 2, per = window / columns;
    for (int cIndex = 0; cIndex < columns; ++cIndex)
    {
        float mn = 1.0f, mx = -1.0f;
        for (int k = 0; k < per; ++k)
        {
            const float v = buffer[start + cIndex * per + k];
            mn = juce::jmin (mn, v);
            mx = juce::jmax (mx, v);
        }
        points[(size_t) (2 * cIndex)] = mn;
        points[(size_t) (2 * cIndex + 1)] = mx;
    }
    repaint();
}

void Scope::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // "OUTPUT  -6.2 dB" above the trace
    const float db = 20.0f * std::log10 (juce::jmax (1.0e-5f, shownPeak));
    drawLabel (g, "Output", b.withHeight (14.0f), col::slate);
    drawValue (g, silent ? juce::String::fromUTF8 ("\xe2\x88\x92inf") : (db < 0.0f ? juce::String::fromUTF8 ("\xe2\x88\x92") : juce::String())
                       + juce::String (std::abs (db), 1) + " dB",
               b.withHeight (14.0f), col::ink);

    const auto pl = b.withTrimmedTop (20.0f).withTrimmedBottom (2.0f);
    g.setColour (col::rule (0.3f));
    g.fillRect (pl.getX(), pl.getBottom(), pl.getWidth(), 1.0f);

    const float mid = pl.getCentreY(), amp = pl.getHeight() * 0.5f;
    const int columns = (int) points.size() / 2;
    juce::Path path;
    for (int i = 0; i < columns; ++i)
    {
        const float x = pl.getX() + pl.getWidth() * (float) i / (float) (columns - 1);
        const float lowY = mid - juce::jlimit (-1.0f, 1.0f, points[(size_t) (2 * i)]) * amp;
        const float highY = mid - juce::jlimit (-1.0f, 1.0f, points[(size_t) (2 * i + 1)]) * amp;
        if (i == 0) path.startNewSubPath (x, lowY); else path.lineTo (x, i % 2 == 0 ? lowY : highY);
        path.lineTo (x, i % 2 == 0 ? highY : lowY);
    }
    g.setColour (silent ? col::rule (0.4f) : col::ink);
    g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// =============================================================================================
Meter::Meter (UiContext& c) : ctx (c)
{
    ctx.addListener (this);
}

Meter::~Meter()
{
    ctx.removeListener (this);
}

void Meter::tick()
{
    auto& d = ctx.proc.engine().display();
    const float peaks[2] = { d.peakL.exchange (0.0f, std::memory_order_relaxed), d.peakR.exchange (0.0f, std::memory_order_relaxed) };
    bool changed = false;
    for (int c = 0; c < 2; ++c)
    {
        const float next = juce::jmax (peaks[c], level[c] * 0.84f);
        if (std::abs (next - level[c]) > 1.0e-4f) changed = true;
        level[c] = next < 1.0e-5f ? 0.0f : next;
        if (peaks[c] >= hold[c]) { hold[c] = peaks[c]; holdTicks[c] = 45; }
        else if (--holdTicks[c] < 0) { hold[c] *= 0.9f; if (hold[c] > 1.0e-4f) changed = true; else hold[c] = 0.0f; }
    }
    const float gr = juce::jlimit (0.0f, 24.0f, -20.0f * std::log10 (juce::jmax (0.05f, d.limiterGain.load (std::memory_order_relaxed))));
    if (std::abs (gr - reduction) > 0.05f) { reduction = gr; changed = true; }
    if (changed)
        repaint();
}

void Meter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    auto xOf = [&] (float gain)
    {
        const float db = 20.0f * std::log10 (juce::jmax (1.0e-4f, gain));
        return juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f) * b.getWidth();
    };

    // two hairline bars, left and right; the limiter's gain reduction in orange from the right
    const float barH = 3.0f, gap = 4.0f;
    for (int c = 0; c < 2; ++c)
    {
        const juce::Rectangle<float> bar (b.getX(), b.getY() + (float) c * (barH + gap), b.getWidth(), barH);
        g.setColour (col::ink.withAlpha (0.13f));
        g.fillRect (bar);
        g.setColour (level[c] > 0.966f ? col::buoy : col::ink);
        g.fillRect (bar.withWidth (xOf (level[c])));
        if (hold[c] > 1.0e-3f)
        {
            g.setColour (col::ink);
            g.fillRect (juce::jmin (b.getRight() - 1.5f, b.getX() + xOf (hold[c])), bar.getY() - 1.0f, 1.5f, barH + 2.0f);
        }
        if (reduction > 0.1f)
        {
            const float w = juce::jlimit (0.0f, 1.0f, reduction / 12.0f) * b.getWidth();
            g.setColour (col::buoy);
            g.fillRect (bar.withLeft (bar.getRight() - w));
        }
    }
}

} // namespace cnoidal
