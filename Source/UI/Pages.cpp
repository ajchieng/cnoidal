// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Pages.h"

#include "Plugin/Settings.h"

#include <complex>

namespace cnoidal
{

namespace
{
    constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

    struct ParamRange { int first, last; };

    ParamRange fxParams (int fx)
    {
        const int on = cno::fxOnParam (fx);
        return { on, on + cno::fxParamCount (fx) - 1 };
    }

    float biquadDb (const cno::Biquad& b, float freq, float sampleRate)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * (double) freq / (double) sampleRate;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = std::polar (1.0, -2.0 * w);
        const auto num = (double) b.b0 + (double) b.b1 * z1 + (double) b.b2 * z2;
        const auto den = 1.0 + (double) b.a1 * z1 + (double) b.a2 * z2;
        return (float) (20.0 * std::log10 (juce::jmax (1.0e-6, std::abs (num / den))));
    }

    juce::Path stroked (const juce::Path& p, float thickness)
    {
        juce::Path out;
        juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (out, p);
        return out;
    }


    juce::String shortParamName (const cno::ParamInfo& info)
    {
        const juce::String name = toJuce (info.name), group = toJuce (info.group);
        return name.startsWith (group + " ") ? name.substring (group.length() + 1) : name;
    }
}

// =============================================================================================
FxViz::FxViz (UiContext& c, int effect) : ctx (c), fx (effect)
{
    const auto range = fxParams (fx);
    firstParam = range.first;
    lastParam = range.last;
    shown.assign ((size_t) (lastParam - firstParam + 1), -1.0e9f);
    setInterceptsMouseClicks (false, false);
    ctx.addListener (this);
}

FxViz::~FxViz()
{
    ctx.removeListener (this);
}

float FxViz::live (int id) const
{
    const float n = ctx.display().modNorm[id].load (std::memory_order_relaxed);
    return n >= 0.0f ? cno::paramInfo (id).toValue (n) : ctx.value (id);
}

void FxViz::tick()
{
    if (! isShowing())
        return;

    bool changed = false;
    for (int id = firstParam; id <= lastParam; ++id)
    {
        const auto& info = cno::paramInfo (id);
        const float v = live (id);
        float& s = shown[(size_t) (id - firstParam)];
        if (std::abs (v - s) > 2.0e-4f * juce::jmax (1.0e-3f, info.max - info.min))
        {
            s = v;
            changed = true;
        }
    }

    float m = meter;
    if (fx == cno::Fx::Compressor)  m = std::round (ctx.display().compressorDb.load (std::memory_order_relaxed) * 4.0f) / 4.0f;
    else if (fx == cno::Fx::Delay || fx == cno::Fx::Tremolo || fx == cno::Fx::Grains || fx == cno::Fx::Stutter)
        m = std::round (ctx.display().bpm.load (std::memory_order_relaxed) * 10.0f) / 10.0f;
    if (! juce::exactlyEqual (m, meter))
    {
        meter = m;
        changed = true;
    }

    if (changed)
    {
        if (fx == cno::Fx::Distortion)
            computeWave();
        repaint();
    }
}

void FxViz::computeWave()
{
    // run a sine through the real effect and show what comes out
    if (shaper == nullptr)
        shaper = std::make_unique<cno::DistortionFx>();

    float values[cno::kNumParams] {};
    for (int id = firstParam; id <= lastParam; ++id)
        values[id] = live (id);
    values[cno::pid::DistLevel] = 0.0f;

    constexpr int cycle = 256;
    shaper->prepare (48000.0f);
    shaper->reset();
    wave.assign ((size_t) cycle * 2, 0.0f);
    float l[cycle], r[cycle];
    for (int block = 0; block < 4; ++block)
    {
        for (int i = 0; i < cycle; ++i)
            l[i] = r[i] = 0.7f * std::sin (kTwoPi * (float) i / (float) cycle);
        shaper->process (l, r, cycle, values);
        if (block >= 2)
            std::copy (l, l + cycle, wave.begin() + (block - 2) * cycle);
    }
}

void FxViz::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const bool on = ctx.value (cno::fxOnParam (fx)) > 0.5f;
    const juce::Colour c = on ? col::ink : col::slate;
    const auto a = b.reduced (0.0f, 2.0f);
    g.setColour (col::rule (0.25f));
    g.fillRect (b.getX(), b.getBottom() - 1.0f, b.getWidth(), 1.0f);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (b.reduced (1.0f).toNearestInt());

    switch (fx)
    {
        case cno::Fx::Distortion: paintDistortion (g, a, c); break;
        case cno::Fx::Hyper:      paintHyper (g, a, c); break;
        case cno::Fx::Chorus:
        case cno::Fx::Flanger:
        case cno::Fx::Phaser:     paintSweep (g, a, c); break;
        case cno::Fx::Delay:      paintDelay (g, a, c); break;
        case cno::Fx::Reverb:     paintReverb (g, a, c); break;
        case cno::Fx::Eq:         paintEq (g, a, c); break;
        case cno::Fx::Compressor: paintCompressor (g, a, c); break;
        case cno::Fx::Multiband:  paintMultiband (g, a, c); break;
        case cno::Fx::Stereo:     paintStereo (g, a, c); break;
        case cno::Fx::Tremolo:    paintTremolo (g, a, c); break;
        case cno::Fx::Rotary:     paintRotary (g, a, c); break;
        case cno::Fx::Tape:       paintTape (g, a, c); break;
        case cno::Fx::Lofi:       paintLofi (g, a, c); break;
        case cno::Fx::Transient:  paintTransient (g, a, c); break;
        case cno::Fx::Shifter:    paintShifter (g, a, c); break;
        case cno::Fx::Pitch:      paintPitch (g, a, c); break;
        case cno::Fx::Vowel:      paintVowel (g, a, c); break;
        case cno::Fx::Grains:     paintGrains (g, a, c); break;
        case cno::Fx::Stutter:    paintStutter (g, a, c); break;
        case cno::Fx::Resonator:  paintResonator (g, a, c); break;
        case cno::Fx::Spectral:   paintSpectral (g, a, c); break;
        default: break;
    }
}

void FxViz::paintDistortion (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    if (wave.empty())
        computeWave();

    const float mid = a.getCentreY(), half = a.getHeight() * 0.5f;
    g.setColour (col::grid);
    g.fillRect (a.getX(), mid - 0.5f, a.getWidth(), 1.0f);

    juce::Path p;
    const int n = (int) wave.size();
    for (int i = 0; i < n; ++i)
    {
        const float x = a.getX() + a.getWidth() * (float) i / (float) (n - 1);
        const float y = mid - juce::jlimit (-1.0f, 1.0f, wave[(size_t) i]) * half;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (c);
    g.fillPath (stroked (p, 1.5f));
}

void FxViz::paintHyper (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const int voices = juce::jlimit (1, 7, juce::roundToInt (live (pid::HyperVoices)));
    const float detune = live (pid::HyperDetune), mix = live (pid::HyperMix), dimension = live (pid::HyperDimension);
    const float cx = a.getCentreX();

    if (dimension > 0.01f)
    {
        const float w = a.getWidth() * (0.45f + 0.55f * dimension);
        g.setColour (c.withAlpha (0.06f + 0.16f * dimension));
        g.fillRoundedRectangle (cx - w * 0.5f, a.getY() + 2.0f, w, a.getHeight() - 4.0f, 4.0f);
    }

    g.setColour (col::textDim);
    g.fillRoundedRectangle (cx - 1.0f, a.getY(), 2.0f, a.getHeight(), 1.0f);

    for (int k = 0; k < voices; ++k)
    {
        const float pan = voices == 1 ? 0.35f : 2.0f * (float) k / (float) (voices - 1) - 1.0f;
        const float x = cx + pan * (a.getWidth() * 0.5f - 3.0f) * (0.12f + 0.88f * detune);
        const float h = a.getHeight() * (0.3f + 0.6f * mix) * (1.0f - 0.3f * std::abs (pan));
        g.setColour (c.withAlpha (0.35f + 0.65f * mix));
        g.fillRoundedRectangle (x - 1.0f, a.getBottom() - h, 2.0f, h, 1.0f);
    }
}

void FxViz::paintSweep (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const int rateId  = fx == Fx::Chorus ? pid::ChorusRate : (fx == Fx::Flanger ? pid::FlangerRate : pid::PhaserRate);
    const int depthId = fx == Fx::Chorus ? pid::ChorusDepth : (fx == Fx::Flanger ? pid::FlangerDepth : pid::PhaserDepth);
    const int mixId   = fx == Fx::Chorus ? pid::ChorusMix : (fx == Fx::Flanger ? pid::FlangerMix : pid::PhaserMix);
    const float offset = fx == Fx::Chorus ? 0.25f : 0.5f * live (fx == Fx::Flanger ? pid::FlangerStereo : pid::PhaserStereo);

    const float cycles = 1.0f + 5.0f * paramInfo (rateId).toNorm (live (rateId));
    const float depth = juce::jmax (0.02f, live (depthId)), mix = live (mixId);
    const float mid = a.getCentreY(), half = a.getHeight() * 0.5f - 1.0f;

    g.setColour (col::grid);
    g.fillRect (a.getX(), mid - 0.5f, a.getWidth(), 1.0f);

    for (int side = 1; side >= 0; --side)
    {
        juce::Path p;
        const int steps = 96;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const float y = mid - std::sin (kTwoPi * (cycles * t + (side == 1 ? offset : 0.0f))) * depth * half;
            const float x = a.getX() + a.getWidth() * t;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (c.withAlpha ((side == 1 ? 0.4f : 1.0f) * (0.4f + 0.6f * mix)));
        g.fillPath (stroked (p, 1.5f));
    }
}

void FxViz::paintDelay (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    float values[kNumParams] {};
    for (int id = firstParam; id <= lastParam; ++id)
        values[id] = live (id);

    const float time = (float) DelayFx::timeSeconds (values, (double) ctx.display().bpm.load (std::memory_order_relaxed));
    const float feedback = juce::jlimit (0.0f, 0.98f, values[pid::DelayFb]), mix = values[pid::DelayMix];
    const int mode = juce::roundToInt (values[pid::DelayMode]);
    const float window = 2.5f, mid = a.getCentreY(), half = a.getHeight() * 0.5f;

    g.setColour (col::grid);
    g.fillRect (a.getX(), mid - 0.5f, a.getWidth(), 1.0f);
    g.setColour (col::textDim);
    g.fillRoundedRectangle (a.getX(), a.getY(), 2.0f, a.getHeight(), 1.0f);            // the dry sound

    float level = 1.0f;
    for (int tap = 1; tap <= 48; ++tap)
    {
        const float t = time * (float) tap;
        if (t > window || level < 0.03f)
            break;
        const float x = a.getX() + a.getWidth() * t / window;
        const float h = level * half * (0.35f + 0.65f * mix);
        g.setColour (c.withAlpha (0.45f + 0.55f * level));
        const bool up = mode != DelayMode::PingPong || (tap % 2) == 1;
        const bool down = mode != DelayMode::PingPong || (tap % 2) == 0;
        const float shift = mode == DelayMode::Wide ? 2.5f : 0.0f;
        if (up)   g.fillRoundedRectangle (x - 1.0f, mid - h, 2.0f, h, 1.0f);
        if (down) g.fillRoundedRectangle (x - 1.0f + shift, mid, 2.0f, h, 1.0f);
        level *= feedback;
    }
}

void FxViz::paintReverb (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float decay = live (pid::ReverbDecay), pre = live (pid::ReverbPredelay) * 0.001f;
    const float damp = live (pid::ReverbDamp), mix = live (pid::ReverbMix);
    const auto xAt = [a] (float seconds) { return a.getX() + a.getWidth() * std::sqrt (juce::jlimit (0.0f, 1.0f, seconds / 30.0f)); };

    const auto curve = [&] (float length)
    {
        juce::Path p;
        p.startNewSubPath (xAt (pre), a.getBottom());
        const int steps = 40;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            p.lineTo (xAt (pre + t * length), a.getBottom() - (1.0f - t) * a.getHeight());
        }
        p.closeSubPath();
        return p;
    };

    const float strength = 0.35f + 0.65f * mix;
    const juce::Path low = curve (decay), high = curve (decay * (1.0f - 0.75f * damp));
    g.setColour (c.withAlpha (0.14f * strength));
    g.fillPath (low);
    g.setColour (c.withAlpha (0.3f * strength));
    g.fillPath (high);
    g.setColour (c.withAlpha (strength));
    g.strokePath (low, juce::PathStrokeType (1.3f));
}

void FxViz::paintEq (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float sr = 48000.0f;
    Biquad low, mid, high;
    low.setLowShelf (live (pid::EqLowFreq), live (pid::EqLowGain), sr);
    mid.setPeak (live (pid::EqMidFreq), live (pid::EqMidQ), live (pid::EqMidGain), sr);
    high.setHighShelf (live (pid::EqHighFreq), live (pid::EqHighGain), sr);

    const float centre = a.getCentreY(), half = a.getHeight() * 0.5f;
    g.setColour (col::grid);
    g.fillRect (a.getX(), centre - 0.5f, a.getWidth(), 1.0f);

    juce::Path line;
    const int steps = 100;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const float freq = 20.0f * std::pow (1000.0f, t);
        const float db = biquadDb (low, freq, sr) + biquadDb (mid, freq, sr) + biquadDb (high, freq, sr);
        const float x = a.getX() + a.getWidth() * t;
        const float y = centre - juce::jlimit (-1.0f, 1.0f, db / 20.0f) * half;
        if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
    }

    juce::Path fill (line);
    fill.lineTo (a.getRight(), centre);
    fill.lineTo (a.getX(), centre);
    fill.closeSubPath();
    g.setColour (c.withAlpha (0.16f));
    g.fillPath (fill);
    g.setColour (c);
    g.fillPath (stroked (line, 1.5f));
}

void FxViz::paintCompressor (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float threshold = live (pid::CompThresh), ratio = juce::jmax (1.0f, live (pid::CompRatio));
    const float makeup = live (pid::CompMakeup), mix = live (pid::CompMix);
    const float slope = 1.0f / ratio - 1.0f, knee = 6.0f, floorDb = -60.0f;

    const auto plot = a.withTrimmedRight (10.0f);
    const auto xAt = [plot, floorDb] (float db) { return plot.getX() + plot.getWidth() * (db - floorDb) / -floorDb; };
    const auto yAt = [plot, floorDb] (float db) { return plot.getBottom() - plot.getHeight() * juce::jlimit (0.0f, 1.0f, (db - floorDb) / -floorDb); };

    g.setColour (col::grid);
    g.drawLine (plot.getX(), plot.getBottom(), plot.getRight(), plot.getY(), 1.0f);
    g.fillRect (xAt (threshold) - 0.5f, plot.getY(), 1.0f, plot.getHeight());

    juce::Path line;
    const int steps = 60;
    for (int i = 0; i <= steps; ++i)
    {
        const float in = floorDb + -floorDb * (float) i / (float) steps;
        const float over = in - threshold;
        float change = 0.0f;
        if (over > knee * 0.5f)        change = slope * over;
        else if (over > -knee * 0.5f)  { const float t = over + knee * 0.5f; change = slope * t * t / (2.0f * knee); }
        const float out = in + mix * (change + makeup);
        if (i == 0) line.startNewSubPath (xAt (in), yAt (out)); else line.lineTo (xAt (in), yAt (out));
    }
    g.setColour (c);
    g.fillPath (stroked (line, 1.5f));

    // gain reduction, live
    const juce::Rectangle<float> bar (a.getRight() - 4.0f, a.getY(), 4.0f, a.getHeight());
    g.setColour (col::control);
    g.fillRoundedRectangle (bar, 2.0f);
    const float amount = juce::jlimit (0.0f, 1.0f, -meter / 24.0f);
    if (amount > 0.01f)
    {
        g.setColour (juce::Colour (0xffffb020));
        g.fillRoundedRectangle (bar.withHeight (bar.getHeight() * amount), 2.0f);
    }
}

void FxViz::paintMultiband (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float depth = live (pid::MbDepth), up = live (pid::MbUp), down = live (pid::MbDown);
    const float gains[3] = { live (pid::MbLow), live (pid::MbMid), live (pid::MbHigh) };
    const float mid = a.getCentreY(), half = a.getHeight() * 0.5f;
    const float w = a.getWidth() / 3.0f;

    g.setColour (col::grid);
    g.fillRect (a.getX(), mid - 0.5f, a.getWidth(), 1.0f);

    for (int band = 0; band < 3; ++band)
    {
        const float x = a.getX() + w * (float) band + 5.0f, bw = w - 10.0f;
        const float centre = mid - gains[band] / 12.0f * half * 0.4f;
        const float above = juce::jmax (1.5f, depth * up * half * 0.6f), below = juce::jmax (1.5f, depth * down * half * 0.6f);
        g.setColour (c.withAlpha (0.85f));
        g.fillRoundedRectangle (x, centre - above, bw, above, 2.0f);
        g.setColour (c.withAlpha (0.35f));
        g.fillRoundedRectangle (x, centre, bw, below, 2.0f);
    }
}


// ---- the effects that came with the rack ------------------------------------------------------
namespace
{
    void midline (juce::Graphics& g, juce::Rectangle<float> a)
    {
        g.setColour (col::grid);
        g.fillRect (a.getX(), a.getCentreY() - 0.5f, a.getWidth(), 1.0f);
    }

    // A path through `steps` + 1 points of y = f (t), t from 0 to 1, across `a` (f: -1 bottom to 1 top).
    template <typename F>
    juce::Path curveOf (juce::Rectangle<float> a, int steps, F&& f)
    {
        juce::Path p;
        const float mid = a.getCentreY(), half = a.getHeight() * 0.5f - 1.0f;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const float x = a.getX() + a.getWidth() * t, y = mid - juce::jlimit (-1.0f, 1.0f, f (t)) * half;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        return p;
    }

    // A fixed scatter, the same at every repaint.
    float scatter (int i, int salt) noexcept
    {
        uint32_t h = (uint32_t) i * 2654435761u ^ (uint32_t) salt * 40503u;
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        return (float) (h & 0xffff) / 65535.0f;
    }
}

void FxViz::paintStereo (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float width = live (pid::StereoWidth), mono = live (pid::StereoMono), pan = live (pid::StereoPan);
    const float out = juce::Decibels::decibelsToGain (live (pid::StereoOut));
    const float cx = a.getCentreX() + pan * a.getWidth() * 0.3f, half = a.getWidth() * 0.5f - 2.0f;

    g.setColour (col::textDim);
    g.fillRoundedRectangle (a.getCentreX() - 1.0f, a.getY(), 2.0f, a.getHeight(), 1.0f);
    // the image, from the bass (bottom) to the top: narrow below `mono`, `width` wide above it
    const int rows = 8;
    for (int k = 0; k < rows; ++k)
    {
        const float hz = 30.0f * std::pow (600.0f, (float) k / (float) (rows - 1));
        const float w = hz < mono ? 0.04f : juce::jlimit (0.04f, 1.0f, 0.5f * width);
        const float h = a.getHeight() / (float) rows;
        const float y = a.getBottom() - h * (float) (k + 1);
        g.setColour (c.withAlpha (juce::jlimit (0.2f, 1.0f, 0.35f + 0.5f * out)));
        g.fillRoundedRectangle (cx - w * half, y + 1.0f, juce::jmax (2.0f, 2.0f * w * half), h - 2.0f, 1.5f);
    }
}

void FxViz::paintTremolo (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float depth = live (pid::TremDepth), k = live (pid::TremShape) * 24.0f, offset = 0.5f * live (pid::TremStereo);
    const float cycles = live (pid::TremSync) > 0.5f ? 4.0f : 1.0f + 5.0f * paramInfo (pid::TremRate).toNorm (live (pid::TremRate));
    midline (g, a);
    for (int side = 1; side >= 0; --side)
    {
        const auto p = curveOf (a, 160, [&] (float t)
        {
            const float s = std::sin (kTwoPi * (cycles * t - (side == 1 ? offset : 0.0f)));
            const float y = s * (1.0f + k) / (1.0f + k * std::abs (s));
            return 1.0f - 2.0f * depth * (0.5f - 0.5f * y) * 0.95f;
        });
        g.setColour (c.withAlpha (side == 1 ? 0.4f : 1.0f));
        g.fillPath (stroked (p, 1.5f));
    }
}

void FxViz::paintRotary (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const bool fast = live (pid::RotSpeed) > 0.5f;
    const float balance = live (pid::RotBalance), depth = live (pid::RotDepth);
    // the drum (left, larger) and the horn (right): a ring each, with a trail as long as it is fast
    const float r = juce::jmin (a.getHeight() * 0.42f, a.getWidth() * 0.2f);
    const juce::Point<float> centres[2] = { { a.getX() + a.getWidth() * 0.3f, a.getCentreY() }, { a.getX() + a.getWidth() * 0.72f, a.getCentreY() } };
    const float radius[2] = { r, r * 0.7f };
    const float level[2] = { juce::jmin (1.0f, 2.0f * (1.0f - balance)), juce::jmin (1.0f, 2.0f * balance) };
    for (int b = 0; b < 2; ++b)
    {
        const auto o = centres[b];
        g.setColour (col::grid);
        g.drawEllipse (o.x - radius[b], o.y - radius[b], 2.0f * radius[b], 2.0f * radius[b], 1.0f);
        const float trail = (fast ? 4.2f : 1.1f) * (0.4f + 0.6f * depth);
        juce::Path arc;
        arc.addCentredArc (o.x, o.y, radius[b], radius[b], 0.0f, (float) b * 1.3f, (float) b * 1.3f + trail, true);
        g.setColour (c.withAlpha (0.25f + 0.75f * level[b]));
        g.fillPath (stroked (arc, 2.0f));
    }
}

void FxViz::paintTape (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float wow = live (pid::TapeWow), flutter = live (pid::TapeFlutter), sat = live (pid::TapeSat);
    const float hiss = live (pid::TapeHiss), age = live (pid::TapeAge);
    midline (g, a);
    // the speed of the tape: wow slow and wide, flutter fast and small
    const auto speed = curveOf (a, 200, [&] (float t)
    {
        return 0.75f * wow * std::sin (kTwoPi * 1.2f * t) + 0.25f * wow * std::sin (kTwoPi * 3.1f * t + 1.0f)
             + 0.18f * flutter * std::sin (kTwoPi * 17.0f * t);
    });
    g.setColour (c.withAlpha (0.45f + 0.55f * (1.0f - 0.6f * age)));
    g.fillPath (stroked (speed, 1.3f + 1.4f * sat));
    // hiss: a fine grain along the bottom
    if (hiss > 0.01f)
    {
        g.setColour (c.withAlpha (0.15f + 0.5f * hiss));
        for (int i = 0; i < 60; ++i)
            g.fillRect (a.getX() + a.getWidth() * scatter (i, 3), a.getBottom() - 2.0f - 6.0f * hiss * scatter (i, 4), 1.0f, 1.0f);
    }
}

void FxViz::paintLofi (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float rate = live (pid::LofiRate), bits = live (pid::LofiBits), jitter = live (pid::LofiJitter);
    // one cycle of a sine, held at the sample rate and rounded to the bits (drawn coarser than heard)
    const int steps = juce::jlimit (4, 96, juce::roundToInt (96.0f * rate / 48000.0f));
    const float levels = std::exp2 (juce::jlimit (1.0f, 6.0f, bits * 0.4f));
    midline (g, a);
    g.setColour (col::textDim);
    g.fillPath (stroked (curveOf (a, 96, [] (float t) { return 0.85f * std::sin (kTwoPi * t); }), 1.0f));
    juce::Path p;
    const float mid = a.getCentreY(), half = a.getHeight() * 0.5f - 1.0f;
    float x0 = a.getX();
    for (int i = 0; i < steps; ++i)
    {
        const float t0 = (float) i / (float) steps, t1 = juce::jlimit (t0, 1.0f, ((float) i + 1.0f + jitter * (scatter (i, 7) - 0.5f)) / (float) steps);
        const float v = std::round (0.85f * std::sin (kTwoPi * t0) * levels) / levels;
        const float y = mid - v * half, x1 = a.getX() + a.getWidth() * (i == steps - 1 ? 1.0f : t1);
        if (i == 0) p.startNewSubPath (x0, y); else p.lineTo (x0, y);
        p.lineTo (x1, y);
        x0 = x1;
    }
    g.setColour (c);
    g.fillPath (stroked (p, 1.3f));
}

void FxViz::paintTransient (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float attack = live (pid::TransAttack), sustain = live (pid::TransSustain), speed = live (pid::TransSpeed);
    // a hit as it comes in (faint) and as it goes out: its front scaled by Attack, its tail by Sustain
    const auto hit = [] (float t) { return std::min (t * 40.0f, 1.0f) * std::exp (-t * 5.0f); };
    const auto shaped = [&] (float t)
    {
        const float front = std::exp (-t * (40.0f + 60.0f * speed));
        const float tail = 1.0f - std::exp (-t * (8.0f + 12.0f * speed));
        const float db = attack * 12.0f * front + sustain * 12.0f * tail;
        return hit (t) * juce::Decibels::decibelsToGain (db);
    };
    const auto area = a.reduced (0.0f, 1.0f);
    const auto plot = [&] (auto f, float alpha, float thickness)
    {
        juce::Path p;
        for (int i = 0; i <= 120; ++i)
        {
            const float t = (float) i / 120.0f;
            const float y = area.getBottom() - juce::jlimit (0.0f, 1.0f, f (t) / 2.0f) * area.getHeight();
            if (i == 0) p.startNewSubPath (area.getX(), y); else p.lineTo (area.getX() + area.getWidth() * t, y);
        }
        g.setColour (c.withAlpha (alpha));
        g.fillPath (stroked (p, thickness));
    };
    plot (hit, 0.3f, 1.0f);
    plot (shaped, 1.0f, 1.5f);
}

void FxViz::paintShifter (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const bool ring = live (pid::ShiftMode) > 0.5f;
    const float freq = live (pid::ShiftFreq), mix = live (pid::ShiftMix);
    // a few harmonics of a 200 Hz tone (faint) and where they go, on a line from 0 to 2.4 kHz
    const auto xAt = [a] (float hz) { return a.getX() + a.getWidth() * juce::jlimit (0.0f, 1.0f, hz / 2400.0f); };
    g.setColour (col::grid);
    g.fillRect (a.getX(), a.getBottom() - 1.0f, a.getWidth(), 1.0f);
    for (int h = 1; h <= 5; ++h)
    {
        const float hz = 200.0f * (float) h, height = a.getHeight() * (1.0f - 0.13f * (float) h);
        g.setColour (col::textDim);
        g.fillRect (xAt (hz) - 0.5f, a.getBottom() - height, 1.0f, height);
        g.setColour (c.withAlpha (0.4f + 0.6f * mix));
        for (float to : { hz + freq, ring ? hz - freq : -1.0e9f })
        {
            const float f = std::abs (to);
            if (to < -1.0e8f || f > 2400.0f) continue;
            g.fillRoundedRectangle (xAt (f) - 1.0f, a.getBottom() - height * (ring ? 0.7f : 0.95f), 2.0f, height * (ring ? 0.7f : 0.95f), 1.0f);
        }
    }
}

void FxViz::paintPitch (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float semis = live (pid::PitchSemis) + live (pid::PitchFine) * 0.01f, fb = live (pid::PitchFb), mix = live (pid::PitchMix);
    const float mid = a.getCentreY(), half = a.getHeight() * 0.5f - 2.0f;
    const auto yAt = [&] (float st) { return mid - juce::jlimit (-1.0f, 1.0f, st / 24.0f) * half; };
    g.setColour (col::textDim);
    g.fillRect (a.getX(), mid - 0.75f, a.getWidth() * 0.3f, 1.5f);           // the note as played
    // the shifted copy, and with feedback each repeat a step further
    float level = 1.0f, st = semis;
    for (int step = 0; step < 6 && level > 0.05f; ++step)
    {
        const float x0 = a.getX() + a.getWidth() * (0.3f + 0.12f * (float) step);
        g.setColour (c.withAlpha ((0.35f + 0.65f * mix) * level));
        g.fillRoundedRectangle (x0, yAt (st) - 1.0f, a.getWidth() * 0.11f, 2.0f, 1.0f);
        level *= fb;
        st += semis;
    }
}

void FxViz::paintVowel (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float place = live (pid::VowelVowel), shift = std::exp2 (live (pid::VowelShift) / 12.0f);
    const float q = 2.0f + live (pid::VowelRes) * 14.0f, depth = live (pid::VowelDepth);
    const float sr = 48000.0f;
    const auto responseAt = [&] (float p, float hz)
    {
        float sum = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            float f, db;
            VowelFx::formant (p, k, f, db);
            const float x = std::log2 (hz / (f * shift)) * q * 0.7f;
            sum += juce::Decibels::decibelsToGain (db) / (1.0f + x * x);
        }
        return sum;
    };
    juce::ignoreUnused (sr);
    const auto plot = [&] (float p, float alpha)
    {
        juce::Path line;
        for (int i = 0; i <= 120; ++i)
        {
            const float t = (float) i / 120.0f, hz = 100.0f * std::pow (60.0f, t);
            const float y = a.getBottom() - juce::jlimit (0.0f, 1.0f, responseAt (p, hz)) * (a.getHeight() - 2.0f);
            if (i == 0) line.startNewSubPath (a.getX(), y); else line.lineTo (a.getX() + a.getWidth() * t, y);
        }
        g.setColour (c.withAlpha (alpha));
        g.fillPath (stroked (line, 1.4f));
    };
    if (depth > 0.01f)
    {
        plot (juce::jlimit (0.0f, 4.0f, place - 2.0f * depth), 0.25f);
        plot (juce::jlimit (0.0f, 4.0f, place + 2.0f * depth), 0.25f);
    }
    plot (place, 1.0f);
}

void FxViz::paintGrains (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    float values[kNumParams] {};
    for (int id = firstParam; id <= lastParam; ++id) values[id] = live (id);
    const float back = (float) GrainsFx::timeSeconds (values, (double) ctx.display().bpm.load (std::memory_order_relaxed));
    const float size = values[pid::GrainSize] * 0.001f, density = values[pid::GrainDensity], spray = values[pid::GrainSpray];
    const float pitch = values[pid::GrainPitch], mix = values[pid::GrainMix];
    const bool freeze = values[pid::GrainFreeze] > 0.5f;
    // grains by where they start (right: now, left: two seconds back) and their pitch (up, down)
    const float window = juce::jmax (0.05f, back * 1.3f);                   // the picture spans a little more than `time`
    const auto xAt = [a, window] (float seconds) { return a.getRight() - a.getWidth() * juce::jlimit (0.0f, 1.0f, seconds / window); };
    g.setColour (freeze ? c.withAlpha (0.12f) : col::grid);
    g.fillRect (freeze ? a : juce::Rectangle<float> (a.getX(), a.getCentreY() - 0.5f, a.getWidth(), 1.0f));
    const int count = juce::jlimit (3, 24, juce::roundToInt (density * 0.8f));
    for (int i = 0; i < count; ++i)
    {
        const float start = back * (1.0f - 0.9f * spray * scatter (i, 1));
        const float w = juce::jlimit (2.0f, a.getWidth() * 0.4f, a.getWidth() * size / window);
        const float y = a.getCentreY() - (pitch / 24.0f) * a.getHeight() * 0.4f + (scatter (i, 2) - 0.5f) * spray * a.getHeight() * 0.6f;
        g.setColour (c.withAlpha (0.25f + 0.5f * mix));
        g.fillRoundedRectangle (xAt (start) - w * 0.5f, y - 1.5f, w, 3.0f, 1.5f);
    }
}

void FxViz::paintStutter (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const int repeats = juce::jlimit (2, 16, juce::roundToInt (live (pid::StutRepeats)));
    const float chance = live (pid::StutChance), decay = 1.0f - 0.75f * live (pid::StutDecay), drop = live (pid::StutPitch);
    // the first slice as played, then its repeats: each quieter (shorter) and lower (further down)
    const float w = a.getWidth() / (float) repeats;
    float level = 1.0f;
    for (int j = 0; j < repeats; ++j)
    {
        const float lower = j == 0 ? 0.0f : drop * (float) j / (float) (repeats - 1);
        const float h = (a.getHeight() - 4.0f) * level * (1.0f - 0.45f * lower);
        const float y = a.getY() + 2.0f + (a.getHeight() - 4.0f - h) * (0.5f + 0.5f * lower);
        g.setColour (j == 0 ? col::textDim : c.withAlpha (0.25f + 0.75f * chance));
        g.fillRoundedRectangle (a.getX() + w * (float) j + 1.0f, y, juce::jmax (1.0f, w - 2.0f), juce::jmax (1.5f, h), 1.5f);
        if (j > 0) level *= decay;
    }
}

void FxViz::paintResonator (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    static const float chords[ResoChord::Count][4] = { { -0.09f, -0.03f, 0.03f, 0.09f }, { 0, 12, 24, -12 }, { 0, 7, 12, 19 },
                                                       { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 5, 7, 12 } };
    const int chord = juce::jlimit (0, ResoChord::Count - 1, juce::roundToInt (live (pid::ResoChord)));
    const float decay = live (pid::ResoDecay), bright = live (pid::ResoBright), mix = live (pid::ResoMix);
    // the strings on a line of two octaves either side of the note (unison: spread out to be seen)
    g.setColour (col::grid);
    g.fillRect (a.getX(), a.getBottom() - 1.0f, a.getWidth(), 1.0f);
    const float ring = juce::jlimit (0.15f, 1.0f, 0.3f + 0.25f * std::log2 (1.0f + decay));
    for (int k = 0; k < 4; ++k)
    {
        const float st = chord == ResoChord::Unison ? chords[0][k] * 30.0f : chords[chord][k];
        const float x = a.getX() + a.getWidth() * (0.5f + st / 52.0f);
        const float h = (a.getHeight() - 2.0f) * ring;
        g.setColour (c.withAlpha (0.35f + 0.65f * mix));
        g.fillRoundedRectangle (x - 1.0f, a.getBottom() - h, 2.0f, h, 1.0f);
        // overtones, fainter as the strings are darker
        for (int o = 2; o <= 3; ++o)
        {
            const float xo = x + a.getWidth() * 12.0f * std::log2 ((float) o) / 52.0f;
            if (xo > a.getRight()) break;
            g.setColour (c.withAlpha ((0.1f + 0.4f * bright) * (0.35f + 0.65f * mix)));
            g.fillRect (xo - 0.5f, a.getBottom() - h * 0.5f, 1.0f, h * 0.5f);
        }
    }
}

void FxViz::paintSpectral (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
{
    using namespace cno;
    const float blur = live (pid::SpecBlur), tilt = live (pid::SpecTilt), shift = live (pid::SpecShift), mix = live (pid::SpecMix);
    const bool freeze = live (pid::SpecFreeze) > 0.5f;
    if (freeze)
    {
        g.setColour (c.withAlpha (0.12f));
        g.fillRect (a);
    }
    // a made-up spectrum: rough peaks, smoothed by Blur, leaning by Tilt, moved by Shift
    const auto plot = [&] (float smooth, float lean, float move, float alpha, float thickness)
    {
        const auto p = curveOf (a, 140, [&] (float t)
        {
            const float u = t - move / 48.0f;
            float y = 0.0f;
            for (int h = 1; h <= 9; ++h)
            {
                const float centre = std::log2 ((float) h) / std::log2 (10.0f) * 0.85f + 0.05f;
                const float x = (u - centre) * (60.0f - 50.0f * smooth);
                y += std::exp (-x * x) / (float) h * (1.0f + smooth * 0.8f);
            }
            y = juce::jlimit (0.0f, 1.0f, y * (1.0f + lean * (t - 0.4f) * 1.6f));
            return 2.0f * y - 0.95f;
        });
        g.setColour (c.withAlpha (alpha));
        g.fillPath (stroked (p, thickness));
    };
    plot (0.0f, 0.0f, 0.0f, 0.25f, 1.0f);
    plot (blur, tilt, shift, 0.4f + 0.6f * mix, 1.5f);
}

// =============================================================================================
FocusItem::FocusItem()
{
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (false);
    setInterceptsMouseClicks (false, false);
}

void FocusItem::paint (juce::Graphics& g)
{
    if (hasKeyboardFocus (false))
    {
        g.setColour (col::buoy);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.75f), 2.0f, 1.5f);
    }
}

bool FocusItem::keyPressed (const juce::KeyPress& key)
{
    if (! key.getModifiers().isAnyModifierKeyDown()
         && (key.isKeyCode (juce::KeyPress::returnKey) || key.isKeyCode (juce::KeyPress::spaceKey)))
    {
        if (onPress) onPress();
        return true;
    }
    return onKey != nullptr && onKey (key);
}

std::unique_ptr<juce::AccessibilityHandler> FocusItem::createAccessibilityHandler()
{
    // a button: what it is and where, as things are now, in its title (a button's "On" or "Off"
    // would read as the effect's switch), and in its help what a press does
    struct Item final : public juce::AccessibilityHandler
    {
        explicit Item (FocusItem& i) : juce::AccessibilityHandler (i, juce::AccessibilityRole::button, actionsOf (i)), item (i) {}

        static juce::AccessibilityActions actionsOf (FocusItem& i)
        {
            auto actions = juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press, [&i] { if (i.onPress) i.onPress(); });
            if (i.onMenu)
                actions.addAction (juce::AccessibilityActionType::showMenu, [&i] { if (i.onMenu) i.onMenu(); });
            return actions;
        }

        juce::String getTitle() const override     { return item.title ? item.title() : item.getTitle(); }
        juce::String getHelp() const override      { return item.help ? item.help() : item.getHelpText(); }

        FocusItem& item;
    };
    return std::make_unique<Item> (*this);
}

void FocusItem::stateChanged()
{
    if (isShowing())
        if (auto* handler = getAccessibilityHandler())
            handler->notifyAccessibilityEvent (juce::AccessibilityEvent::titleChanged);
}

namespace
{
    // The keyboard goes from item to item as usual, but a click on a row of the rack or on the
    // pool (on a fader, say) does not hand it to the row's or the pool's item, as JUCE would to
    // the first child that takes it: it goes on to the page, as a click on any control does, so
    // that an open value box closes and keys meant for the host reach it.
    struct ClicksPassItemsBy final : public juce::KeyboardFocusTraverser
    {
        juce::Component* getDefaultComponent (juce::Component*) override   { return nullptr; }
    };
}

// =============================================================================================
FxStrip::FxStrip (UiContext& c, int effect)
    : fx (effect), ctx (c), power (c, cno::fxOnParam (effect), {}, Toggle::Style::Power)
{
    using namespace cno;

    // the slot, from the keyboard and to a screen reader
    handle.title = [this]
    {
        return "Slot " + juce::String (position + 1) + ": " + juce::String (cno::fxName (fx)) + (power.isOn() ? "" : ", switched off")
             + (selected ? ", selected" : "");
    };
    handle.help = []
    {
        return juce::String ("Press to select the slot, so that an effect picked from the pool takes its place. "
                             "Option-Up and Option-Down move the effect, Delete takes it out of the rack.");
    };
    handle.onPress = [this] { if (onSelect) onSelect (fx); };
    handle.onKey = [this] (const juce::KeyPress& key)
    {
        const auto mods = key.getModifiers();
        const bool up = key.isKeyCode (juce::KeyPress::upKey), down = key.isKeyCode (juce::KeyPress::downKey);
        if ((up || down) && mods.isAltDown() && ! mods.isCommandDown() && ! mods.isCtrlDown() && ! mods.isShiftDown())
        {
            if (onMove) onMove (fx, up ? -1 : 1);
            return true;
        }
        if (mods.isAnyModifierKeyDown())
            return false;
        if (up || down)
        {
            if (onStep) onStep (fx, up ? -1 : 1);
            return true;
        }
        if (key.isKeyCode (juce::KeyPress::deleteKey) || key.isKeyCode (juce::KeyPress::backspaceKey))
        {
            if (onRemove) onRemove (fx);
            return true;
        }
        return false;
    };
    handle.onMenu = [this]                      // what a right-click on the row offers: copy and paste
    {
        moduleMenu (ctx, *this, CnoidalProcessor::Module::Fx, fx, juce::SystemClipboard::getTextFromClipboard())
            .showMenuAsync (menuOptions (&handle));
    };
    addAndMakeVisible (handle);

    addAndMakeVisible (power);
    power.onValueChange = [this] { repaint(); handle.stateChanged(); };

    // shorter names where the full one would crowd the value, as on the chart
    const auto shortLabel = [] (int id) -> juce::String
    {
        switch (id)
        {
            case pid::CompThresh:     return "THRESH";
            case pid::EqLowFreq:      return "LO F";
            case pid::EqLowGain:      return "LO G";
            case pid::EqMidFreq:      return "MID F";
            case pid::EqMidGain:      return "MID G";
            case pid::EqHighFreq:     return "HI F";
            case pid::EqHighGain:     return "HI G";
            case pid::ReverbPredelay: return "PRE-DLY";
            case pid::ReverbDamp:     return "DAMP";
            case pid::ReverbLowCut:
            case pid::DelayLowCut:    return "LO CUT";
            case pid::ReverbHighCut:
            case pid::DelayHighCut:   return "HI CUT";
            case pid::ChorusFb:
            case pid::FlangerFb:
            case pid::PhaserFb:
            case pid::DelayFb:        return "FEEDBK";
            case pid::HyperDimension: return "DIMENS.";
            case pid::MbDown:         return "DOWN";
            case pid::StereoMono:     return "MONO <";
            case pid::TapeSat:        return "SAT";
            case pid::ShiftFb:
            case pid::PitchFb:
            case pid::GrainFb:        return "FEEDBK";
            case pid::VowelVowel:     return "VOWEL";
            case pid::ResoBright:     return "BRIGHT";
            default:                  return {};
        }
    };

    const auto faders = [this, shortLabel] (int firstColumn, std::initializer_list<int> ids)
    {
        int column = firstColumn;
        for (int id : ids)
            add<Fader> (column++, id, shortLabel (id));
    };
    // a sync switch in one column, and the time or the division (whichever it calls for) in the next
    const auto syncedTime = [this] (int column, int syncId, int timeId, int divId)
    {
        sync = &add<Toggle> (column, syncId, juce::String(), Toggle::Style::Line);
        syncTime = &add<Fader> (column + 1, timeId);
        syncDivision = &add<ChoiceBox> (column + 1, divId);
        sync->onValueChange = [this] { updateSyncControls(); };
        updateSyncControls();
    };

    switch (fx)
    {
        case Fx::Distortion:
            type = std::make_unique<ChoiceBox> (c, pid::DistType);
            faders (0, { pid::DistDrive, pid::DistTone, pid::DistMix, pid::DistLevel });
            break;
        case Fx::Filter:
            type = std::make_unique<ChoiceBox> (c, pid::FxfType);
            faders (0, { pid::FxfCutoff, pid::FxfRes, pid::FxfDrive, pid::FxfMorph, pid::FxfMix });
            break;
        case Fx::Hyper:
            faders (0, { pid::HyperRate, pid::HyperDetune });
            add<NumBox> (2, pid::HyperVoices);
            faders (3, { pid::HyperDimension, pid::HyperMix });
            break;
        case Fx::Chorus:
            faders (0, { pid::ChorusRate, pid::ChorusDepth, pid::ChorusDelay, pid::ChorusFb, pid::ChorusMix });
            break;
        case Fx::Flanger:
            faders (0, { pid::FlangerRate, pid::FlangerDepth, pid::FlangerFb, pid::FlangerStereo, pid::FlangerMix });
            break;
        case Fx::Phaser:
            faders (0, { pid::PhaserRate, pid::PhaserDepth, pid::PhaserFreq, pid::PhaserFb, pid::PhaserStereo, pid::PhaserMix });
            break;
        case Fx::Delay:
            type = std::make_unique<ChoiceBox> (c, pid::DelayMode);
            syncedTime (0, pid::DelaySync, pid::DelayTime, pid::DelayDiv);
            faders (2, { pid::DelayFb, pid::DelayLowCut, pid::DelayHighCut, pid::DelayMix });
            break;
        case Fx::Reverb:
            faders (0, { pid::ReverbSize, pid::ReverbDecay, pid::ReverbPredelay, pid::ReverbDamp, pid::ReverbLowCut,
                         pid::ReverbHighCut, pid::ReverbMod, pid::ReverbMix });
            break;
        case Fx::Eq:
            subtitle = "3 band";
            faders (0, { pid::EqLowFreq, pid::EqLowGain, pid::EqMidFreq, pid::EqMidGain, pid::EqMidQ, pid::EqHighFreq, pid::EqHighGain });
            break;
        case Fx::Compressor:
            faders (0, { pid::CompThresh, pid::CompRatio, pid::CompAttack, pid::CompRelease, pid::CompMakeup, pid::CompMix });
            break;
        case Fx::Multiband:
            subtitle = "3 band";
            faders (0, { pid::MbDepth, pid::MbTime, pid::MbUp, pid::MbDown, pid::MbLow, pid::MbMid, pid::MbHigh, pid::MbOut });
            break;
        case Fx::Stereo:
            subtitle = "mid / side";
            faders (0, { pid::StereoWidth, pid::StereoMono, pid::StereoPan, pid::StereoOut });
            break;
        case Fx::Tremolo:
            syncedTime (0, pid::TremSync, pid::TremRate, pid::TremDiv);
            faders (2, { pid::TremDepth, pid::TremShape, pid::TremStereo });
            break;
        case Fx::Rotary:
            type = std::make_unique<ChoiceBox> (c, pid::RotSpeed);
            faders (0, { pid::RotAccel, pid::RotBalance, pid::RotDepth, pid::RotDrive, pid::RotMix });
            break;
        case Fx::Tape:
            faders (0, { pid::TapeWow, pid::TapeFlutter, pid::TapeSat, pid::TapeHiss, pid::TapeAge, pid::TapeMix });
            break;
        case Fx::Lofi:
            faders (0, { pid::LofiRate, pid::LofiBits, pid::LofiJitter, pid::LofiCrackle, pid::LofiTone, pid::LofiMix });
            break;
        case Fx::Transient:
            faders (0, { pid::TransAttack, pid::TransSustain, pid::TransSpeed, pid::TransOut, pid::TransMix });
            break;
        case Fx::Shifter:
            type = std::make_unique<ChoiceBox> (c, pid::ShiftMode);
            faders (0, { pid::ShiftFreq, pid::ShiftFb, pid::ShiftStereo, pid::ShiftMix });
            break;
        case Fx::Pitch:
            add<NumBox> (0, pid::PitchSemis);
            faders (1, { pid::PitchFine, pid::PitchGrain, pid::PitchFb, pid::PitchTone, pid::PitchMix });
            break;
        case Fx::Vowel:
            faders (0, { pid::VowelVowel, pid::VowelShift, pid::VowelRes, pid::VowelRate, pid::VowelDepth, pid::VowelFollow, pid::VowelMix });
            break;
        case Fx::Grains:
            under = std::make_unique<Toggle> (c, pid::GrainFreeze, "FREEZE", Toggle::Style::Pill);
            syncedTime (0, pid::GrainSync, pid::GrainTime, pid::GrainDiv);
            faders (2, { pid::GrainSize, pid::GrainDensity, pid::GrainPitch, pid::GrainSpray, pid::GrainFb, pid::GrainMix });
            break;
        case Fx::Stutter:
            add<ChoiceBox> (0, pid::StutDiv);
            faders (1, { pid::StutChance });
            add<NumBox> (2, pid::StutRepeats);
            faders (3, { pid::StutDecay, pid::StutPitch, pid::StutMix });
            break;
        case Fx::Resonator:
            type = std::make_unique<ChoiceBox> (c, pid::ResoFollow);
            add<NumBox> (0, pid::ResoNote);
            add<ChoiceBox> (1, pid::ResoChord);
            faders (2, { pid::ResoDecay, pid::ResoBright, pid::ResoMix });
            break;
        case Fx::Spectral:
            faders (0, { pid::SpecBlur });
            add<Toggle> (1, pid::SpecFreeze, juce::String(), Toggle::Style::Line);
            faders (2, { pid::SpecTilt, pid::SpecShift, pid::SpecMix });
            break;
        default:
            break;
    }
    if (under != nullptr)
        addAndMakeVisible (*under);

    if (type != nullptr)
    {
        type->compact = true;
        addAndMakeVisible (*type);
        type->onValueChange = [this] { resized(); };
    }

    if (fx == Fx::Filter)
        viz = std::make_unique<FilterDisplay> (c, FilterIds { pid::FxfOn, pid::FxfType, pid::FxfCutoff, pid::FxfRes, pid::FxfDrive, pid::FxfMorph });
    else
        viz = std::make_unique<FxViz> (c, fx);
    addAndMakeVisible (*viz);

    // a screen reader goes through the row as it reads: the slot, its switch, its type, the
    // controls from left to right, the picture (and not by height, which put the switch after the faders)
    int order = 0;
    handle.setExplicitFocusOrder (++order);
    power.setExplicitFocusOrder (++order);
    if (type != nullptr)  type->setExplicitFocusOrder (++order);
    if (under != nullptr) under->setExplicitFocusOrder (++order);
    for (auto& slot : slots)
        slot.comp->setExplicitFocusOrder (++order);
    viz->setExplicitFocusOrder (++order);
}

void FxStrip::updateSyncControls()
{
    if (sync == nullptr || syncTime == nullptr || syncDivision == nullptr)
        return;
    const bool synced = sync->isOn();
    syncTime->setVisible (! synced);
    syncDivision->setVisible (synced);
}

void FxStrip::resized()
{
    const int h = getHeight();
    handle.setBounds (42, 3, kFaderLeft - 50, h - 7);          // around the number, the name and the type
    power.setBounds (kDotX - 8, h / 2 - 8, 16, 16);
    if (type != nullptr)
    {
        const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (monoFont (11.0f), type->valueText())) + 16;
        type->setBounds (88, 27, juce::jmin (140, w), 18);
    }
    if (under != nullptr)
        under->setBounds (88, 27, 64, 18);
    for (auto& slot : slots)
        slot.comp->setBounds (kFaderLeft + slot.column * kFaderStep, (h - Fader::kLineHeight) / 2, kFaderWidth, Fader::kLineHeight);
    viz->setBounds (getWidth() - 24 - 140, 9, 140, h - 18);
}

std::unique_ptr<juce::ComponentTraverser> FxStrip::createKeyboardFocusTraverser()
{
    return std::make_unique<ClicksPassItemsBy>();
}

bool FxStrip::inGrip (juce::Point<int> p) const
{
    return p.x >= 42 && p.x < kFaderLeft - 10 && ! (type != nullptr && type->getBounds().contains (p))
        && ! (under != nullptr && under->getBounds().contains (p));
}

void FxStrip::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    if (dragging)
    {
        g.setColour (col::ink.withAlpha (0.05f));
        g.fillRect (b.withTrimmedLeft (24.0f).withTrimmedRight (24.0f));
    }
    g.setColour (col::rule (0.2f));
    g.fillRect (24.0f, b.getBottom() - 1.0f, b.getWidth() - 48.0f, 1.0f);

    const float mid = b.getCentreY();
    drawValue (g, juce::String (position + 1).paddedLeft ('0', 2), juce::Rectangle<float> (46.0f, mid - 7.0f, 30.0f, 14.0f),
               col::slate, juce::Justification::centredLeft, 10.0f);

    const bool twoLines = type != nullptr || under != nullptr || subtitle.isNotEmpty();
    const juce::Rectangle<float> nameArea (88.0f, twoLines ? 8.0f : mid - 10.0f, (float) kFaderLeft - 98.0f, 20.0f);
    drawHeading (g, {}, cno::fxName (fx), nameArea, 12.0f);
    if (subtitle.isNotEmpty())
        drawValue (g, subtitle, juce::Rectangle<float> (88.0f, 27.0f, 140.0f, 18.0f), col::ink, juce::Justification::centredLeft);
}

void FxStrip::paintOverChildren (juce::Graphics& g)
{
    // switched off: the controls and the picture fade, the name stays
    if (! power.isOn())
    {
        g.setColour (col::paper.withAlpha (0.55f));
        g.fillRect (getLocalBounds().withTrimmedLeft (kFaderLeft - 4).withTrimmedBottom (1));
    }
    // the selected slot: a tint over the row and a mark at its left
    if (selected)
    {
        g.setColour (col::ink.withAlpha (0.045f));
        g.fillRect (getLocalBounds().withTrimmedLeft (24).withTrimmedRight (24).withTrimmedBottom (1));
        g.setColour (col::buoy);
        g.fillRect (20.0f, 6.0f, 2.0f, (float) getHeight() - 13.0f);
    }
}

void FxStrip::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (inGrip (e.getPosition()) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void FxStrip::mouseDown (const juce::MouseEvent& e)
{
    moved = false;
    if (e.mods.isPopupMenu())
    {
        showModuleMenu (ctx, *this, CnoidalProcessor::Module::Fx, fx);
        return;
    }
    dragging = inGrip (e.getPosition());
    if (dragging)
    {
        toFront (false);
        repaint();
    }
}

void FxStrip::mouseDrag (const juce::MouseEvent& e)
{
    moved = moved || e.getDistanceFromDragStart() > 3;
    if (dragging && moved && onDrag && getParentComponent() != nullptr)
        onDrag (fx, e.getEventRelativeTo (getParentComponent()).y);
}

void FxStrip::mouseUp (const juce::MouseEvent& e)
{
    if (dragging)
    {
        dragging = false;
        repaint();
    }
    if (! moved && ! e.mods.isPopupMenu() && onSelect)
        onSelect (fx);
}

// =============================================================================================
FxPool::FxPool()
{
    setRepaintsOnMouseActivity (false);
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        auto item = std::make_unique<FocusItem>();
        item->title = [this, fx]
        {
            const int at = rack.indexOf (fx);
            return juce::String (cno::fxName (fx)) + (at >= 0 ? ", in slot " + juce::String (at + 1) : juce::String());
        };
        item->help = [this, fx] { return pickWords (fx) + ". " + cno::fxKindName (cno::fxKind (fx)) + ": " + cno::fxBlurb (fx); };
        item->onPress = [this, fx] { if (onPick) onPick (fx); };
        item->onKey = [this, fx] (const juce::KeyPress& key)
        {
            if (key.getModifiers().isAnyModifierKeyDown())
                return false;
            const int dx = key.isKeyCode (juce::KeyPress::leftKey) ? -1 : (key.isKeyCode (juce::KeyPress::rightKey) ? 1 : 0);
            const int dy = key.isKeyCode (juce::KeyPress::upKey) ? -1 : (key.isKeyCode (juce::KeyPress::downKey) ? 1 : 0);
            if (dx == 0 && dy == 0)
                return false;
            step (fx, dx, dy);
            return true;
        };
        addAndMakeVisible (*item);
        items.push_back (std::move (item));
    }
}

void FxPool::show (const cno::FxRack& r, int selectedSlot)
{
    if (r == rack && selectedSlot == slot)
        return;
    rack = r;
    slot = selectedSlot;
    repaint();
    for (auto& item : items)
        item->stateChanged();
}

juce::String FxPool::pickWords (int fx) const
{
    const juce::String slotName = "slot " + juce::String (slot + 1);
    if (rack.contains (fx))
        return "Press to select slot " + juce::String (rack.indexOf (fx) + 1);
    if (slot < rack.count)
        return "Press to put it in " + slotName + " in place of " + cno::fxName (rack.slot[slot]);
    if (rack.count < cno::kRackSlots)
        return "Press to add it to the rack, in " + slotName;
    return "The rack is full";
}

void FxPool::step (int fx, int dx, int dy)
{
    // up and down: the next effect in its kind's column; left and right: the nearest effect in
    // the next column that way
    const auto from = chip[fx];
    int best = -1, bestScore = std::numeric_limits<int>::max();
    for (int other = 0; other < cno::Fx::Count; ++other)
    {
        const auto r = chip[other];
        if (other == fx || r.isEmpty())
            continue;
        int score = 0;
        if (dy != 0)
        {
            const int d = (r.getY() - from.getY()) * dy;
            if (r.getX() != from.getX() || d <= 0)
                continue;
            score = d;
        }
        else
        {
            const int d = (r.getX() - from.getX()) * dx;
            if (d <= 0)
                continue;
            score = d * 1000 + std::abs (r.getY() - from.getY());
        }
        if (score < bestScore)
        {
            best = other;
            bestScore = score;
        }
    }
    if (best >= 0)
        items[(size_t) best]->grabKeyboardFocus();
}

void FxPool::resized()
{
    // a column for each kind that has effects in it, the effects under its name
    int kinds = 0;
    bool used[cno::FxKind::Count] {};
    for (int fx = 0; fx < cno::Fx::Count; ++fx) used[cno::fxKind (fx)] = true;
    for (bool u : used) kinds += u ? 1 : 0;

    const int gap = 10, chipH = 15, top = 20;          // (six to a column must fit under the rack)
    const int w = (getWidth() - gap * (kinds - 1)) / juce::jmax (1, kinds);
    int column = 0, order = 0;
    for (int k = 0; k < cno::FxKind::Count; ++k)
    {
        kindArea[k] = {};
        if (! used[k]) continue;
        const int x = column++ * (w + gap);
        kindArea[k] = { x, 0, w, top - 4 };
        int row = 0;
        for (int fx = 0; fx < cno::Fx::Count; ++fx)
            if (cno::fxKind (fx) == k)
            {
                chip[fx] = { x, top + row++ * (chipH + 2), w, chipH };
                items[(size_t) fx]->setBounds (chip[fx]);
                items[(size_t) fx]->setExplicitFocusOrder (++order);    // a kind's effects together, as they are drawn
            }
    }
}

std::unique_ptr<juce::ComponentTraverser> FxPool::createKeyboardFocusTraverser()
{
    return std::make_unique<ClicksPassItemsBy>();
}

int FxPool::effectAt (juce::Point<int> p) const
{
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
        if (chip[fx].contains (p)) return fx;
    return -1;
}

void FxPool::paint (juce::Graphics& g)
{
    for (int k = 0; k < cno::FxKind::Count; ++k)
        if (! kindArea[k].isEmpty())
            drawLabel (g, cno::fxKindName (k), kindArea[k].toFloat(), col::slate);

    const int inSlot = slot < rack.count ? rack.slot[slot] : -1;
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        const auto r = chip[fx].toFloat();
        const bool here = fx == inSlot, racked = rack.contains (fx), full = rack.count >= cno::kRackSlots && slot >= rack.count;
        if (here)
        {
            g.setColour (col::ink);
            g.fillRoundedRectangle (r, 2.0f);
        }
        else
        {
            g.setColour (fx == hover && ! full ? col::ink.withAlpha (0.06f) : col::paper);
            g.fillRoundedRectangle (r, 2.0f);
            g.setColour (racked ? col::ink : col::rule (0.35f));
            g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, racked ? 1.2f : 1.0f);
        }
        const juce::Colour text = here ? col::paper : (racked ? col::ink : (full ? col::textFaint : col::slate));
        g.setColour (text);
        g.setFont (monoFont (10.0f, racked || here ? Weight::SemiBold : Weight::Medium));
        g.drawFittedText (juce::String (cno::fxName (fx)).toUpperCase(), r.reduced (8.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1);
        if (racked)
        {
            // where it sits in the rack
            g.setFont (monoFont (9.0f));
            g.drawText (juce::String (rack.indexOf (fx) + 1).paddedLeft ('0', 2), r.reduced (6.0f, 0.0f), juce::Justification::centredRight);
        }
    }
}

void FxPool::mouseMove (const juce::MouseEvent& e)
{
    const int fx = effectAt (e.getPosition());
    if (fx != hover)
    {
        hover = fx;
        setTooltip (fx >= 0 ? juce::String (cno::fxBlurb (fx)) : juce::String());
        setMouseCursor (fx >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void FxPool::mouseExit (const juce::MouseEvent&)
{
    if (hover >= 0) { hover = -1; repaint(); }
}

void FxPool::mouseUp (const juce::MouseEvent& e)
{
    // A right-click picks nothing (it put the effect under it into the selected slot): Copy and
    // Paste are on the rack's rows above.
    if (e.mods.isPopupMenu())
        return;
    const int fx = effectAt (e.getPosition());
    if (fx >= 0 && chip[fx].contains (e.getMouseDownPosition()) && onPick)
        onPick (fx);
}

// =============================================================================================
FxPage::FxPage (UiContext& c)
    : ctx (c), modBar (c, "01", "Rack", juce::String::fromUTF8 ("Signal runs top to bottom \xc2\xb7 drag to reorder \xc2\xb7 click a row to swap it"))
{
    addAndMakeVisible (modBar);
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        auto* strip = strips.add (new FxStrip (c, fx));
        strip->onDrag = [this] (int effect, int y) { dragStrip (effect, y); };
        strip->onSelect = [this] (int effect) { select (rack.indexOf (effect)); };
        strip->onMove = [this] (int effect, int delta)
        {
            select (rack.indexOf (effect), false);
            moveSelected (delta);
        };
        strip->onRemove = [this] (int effect)
        {
            const int slot = rack.indexOf (effect);
            select (slot, false);
            removeSelected();
            focusSlot (slot);                           // the effect that took its place, or the open slot
        };
        strip->onStep = [this] (int effect, int delta) { focusSlot (rack.indexOf (effect) + delta); };
        addChildComponent (strip);
    }

    // the first open slot: selected, it takes the next effect picked from the pool
    addItem.title = [this]
    {
        return "Slot " + juce::String (rack.count + 1) + ": empty, add an effect" + (selected == rack.count ? ", selected" : "");
    };
    addItem.help = [] { return juce::String ("Press to select the slot, then pick an effect from the pool to add it here."); };
    addItem.onPress = [this] { select (rack.count); };
    addItem.onKey = [this] (const juce::KeyPress& key)
    {
        if (key.getModifiers().isAnyModifierKeyDown() || ! key.isKeyCode (juce::KeyPress::upKey))
            return false;
        focusSlot (rack.count - 1);
        return true;
    };
    addChildComponent (addItem);

    addAndMakeVisible (pool);
    pool.onPick = [this] (int fx) { pick (fx); };
    addAndMakeVisible (remove);
    remove.onClick = [this] { removeSelected(); };
    moveUp.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 10.0f), 2, colour, 1.5f); };
    moveDown.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour colour) { icon::chevron (g, a.withSizeKeepingCentre (10.0f, 10.0f), 3, colour, 1.5f); };
    moveUp.onClick = [this] { moveSelected (-1); };
    moveDown.onClick = [this] { moveSelected (1); };
    addChildComponent (moveUp);
    addChildComponent (moveDown);
    rack = c.patch().fxRack;
    showSelected();
    ctx.addListener (this);
}

FxPage::~FxPage()
{
    ctx.removeListener (this);
    auto& animator = juce::Desktop::getInstance().getAnimator();
    for (auto* strip : strips)
        animator.cancelAnimation (strip, false);
}

void FxPage::paint (juce::Graphics& g)
{
    g.setColour (col::rule (0.2f));
    g.fillRect (24.0f, (float) kRowsTop - 1.0f, (float) getWidth() - 48.0f, 1.0f);

    const float h = (float) FxStrip::kHeight, half = h * 0.5f;

    // an open slot that is selected (a filled one marks itself)
    if (selected >= rack.count)
    {
        const float selTop = (float) (kRowsTop + selected * FxStrip::kHeight);
        g.setColour (col::ink.withAlpha (0.045f));
        g.fillRect (24.0f, selTop, (float) getWidth() - 48.0f, h - 1.0f);
        g.setColour (col::buoy);
        g.fillRect (20.0f, selTop + 6.0f, 2.0f, h - 13.0f);
    }

    // the route line through the dots, top to bottom, on to the open slots in a fainter line
    if (rack.count > 1)
    {
        g.setColour (col::ink);
        g.fillRect ((float) FxStrip::kDotX - 0.75f, (float) kRowsTop + half, 1.5f, h * (float) (rack.count - 1));
    }
    for (int i = rack.count; i < cno::kRackSlots; ++i)
    {
        const float top = (float) kRowsTop + h * (float) i, mid = top + half;
        g.setColour (col::rule (0.35f));
        if (i > 0)
            g.fillRect ((float) FxStrip::kDotX - 0.5f, mid - h, 1.0f, h);
        g.drawEllipse ((float) FxStrip::kDotX - 4.0f, mid - 4.0f, 8.0f, 8.0f, 1.0f);
        drawValue (g, juce::String (i + 1).paddedLeft ('0', 2), juce::Rectangle<float> (46.0f, mid - 7.0f, 30.0f, 14.0f),
                   col::textFaint, juce::Justification::centredLeft, 10.0f);
        if (i == rack.count)
            drawLabel (g, "+ ADD EFFECT", juce::Rectangle<float> (88.0f, mid - 7.0f, 200.0f, 14.0f), i == selected ? col::buoyText : col::slate);
        g.setColour (col::rule (0.2f));
        g.fillRect (24.0f, top + h - 1.0f, (float) getWidth() - 48.0f, 1.0f);
    }

    // the panel under the rack: what is selected, and the pool
    const float panelTop = (float) rowsBottom() + 12.0f;
    const int inSlot = selected < rack.count ? rack.slot[selected] : -1;
    const juce::String slotText = "SLOT " + juce::String (selected + 1).paddedLeft ('0', 2);
    drawLabel (g, slotText, juce::Rectangle<float> (24.0f, panelTop, 200.0f, 14.0f), col::slate);
    if (inSlot >= 0)
    {
        drawHeading (g, {}, cno::fxName (inSlot), juce::Rectangle<float> (24.0f, panelTop + 18.0f, 260.0f, 22.0f), 15.0f);
        g.setColour (col::ink);
        g.setFont (uiFont (13.0f));
        g.drawFittedText (cno::fxBlurb (inSlot), juce::Rectangle<int> (24, (int) panelTop + 44, 250, 54), juce::Justification::topLeft, 3);
    }
    else
    {
        drawHeading (g, {}, "Empty", juce::Rectangle<float> (24.0f, panelTop + 18.0f, 260.0f, 22.0f), 15.0f);
        g.setColour (col::slate);
        g.setFont (uiFont (13.0f));
        g.drawFittedText (rack.count >= cno::kRackSlots ? juce::String ("The rack is full: remove an effect to make room.")
                                                        : juce::String ("Pick an effect on the right to add it here."),
                          juce::Rectangle<int> (24, (int) panelTop + 44, 250, 54), juce::Justification::topLeft, 3);
    }
    drawLabel (g, inSlot >= 0 ? "SWAP " + slotText + " FOR" : "ADD TO " + slotText,
               juce::Rectangle<float> ((float) pool.getX(), panelTop, 300.0f, 14.0f), col::slate);

    g.setColour (col::rule (0.2f));
    g.fillRect (24.0f, (float) getHeight() - 1.0f, (float) getWidth() - 48.0f, 1.0f);
}

void FxPage::resized()
{
    modBar.setBounds (24, 4, getWidth() - 48, 20);
    const int panelTop = rowsBottom() + 12;
    remove.setBounds (24, getHeight() - 30, 80, 20);
    moveUp.setBounds (112, getHeight() - 30, 24, 20);
    moveDown.setBounds (140, getHeight() - 30, 24, 20);
    if (bigViz != nullptr)
        bigViz->setBounds (296, panelTop + 18, 260, juce::jmax (40, getHeight() - panelTop - 30));
    pool.setBounds (580, panelTop + 18, getWidth() - 24 - 580, juce::jmax (40, getHeight() - panelTop - 22));
    layout (false);
}

void FxPage::layout (bool animate)
{
    auto& animator = juce::Desktop::getInstance().getAnimator();
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        auto* strip = strips[fx];
        const int i = rack.indexOf (fx);
        if (i < 0)
        {
            animator.cancelAnimation (strip, false);
            strip->setVisible (false);
            continue;
        }
        strip->setPosition (i);
        strip->setSelected (i == selected);
        const juce::Rectangle<int> target (0, kRowsTop + i * FxStrip::kHeight, getWidth(), FxStrip::kHeight);
        const bool wasShown = strip->isVisible();
        strip->setVisible (true);
        if (animate && wasShown && isShowing() && ! strip->getBounds().isEmpty() && strip->getBounds() != target)
            animator.animateComponent (strip, target, 1.0f, 110, false, 1.0, 1.0);
        else
        {
            animator.cancelAnimation (strip, false);
            strip->setBounds (target);
        }
    }
    const bool open = rack.count < cno::kRackSlots;
    addItem.setVisible (open);
    if (open)
        addItem.setBounds (42, kRowsTop + rack.count * FxStrip::kHeight + 3, FxStrip::kFaderLeft - 50, FxStrip::kHeight - 7);
    addItem.stateChanged();
    repaint();
}

void FxPage::mouseDown (const juce::MouseEvent& e)
{
    // a click on an open slot picks the first one: the rack has no gaps
    const int row = (e.y - kRowsTop) / FxStrip::kHeight;
    if (e.y >= kRowsTop && row >= rack.count && row < cno::kRackSlots)
        select (rack.count);
}

void FxPage::select (int slot, bool say)
{
    slot = juce::jlimit (0, juce::jmin ((int) rack.count, cno::kRackSlots - 1), slot);
    if (slot == selected)
        return;
    selected = slot;
    showSelected();
    repaint();
    if (say)
        tell ("Slot " + juce::String (slot + 1) + " selected: "
              + (slot < rack.count ? juce::String (cno::fxName (rack.slot[slot])) : juce::String ("empty, pick an effect to add")));
}

void FxPage::focusSlot (int slot)
{
    if (juce::isPositiveAndBelow (slot, (int) rack.count))
        strips[rack.slot[slot]]->focusHandle();
    else if (slot == rack.count && addItem.isVisible())
        addItem.grabKeyboardFocus();
}

void FxPage::tell (const juce::String& what)
{
    juce::AccessibilityHandler::postAnnouncement (what, juce::AccessibilityHandler::AnnouncementPriority::medium);
}

void FxPage::showSelected()
{
    selected = juce::jlimit (0, juce::jmin ((int) rack.count, cno::kRackSlots - 1), selected);
    const int fx = selected < rack.count ? rack.slot[selected] : -1;
    if (fx != bigVizFx)
    {
        bigViz.reset();
        bigVizFx = fx;
        if (fx == cno::Fx::Filter)
        {
            using namespace cno;
            bigViz = std::make_unique<FilterDisplay> (ctx, FilterIds { pid::FxfOn, pid::FxfType, pid::FxfCutoff, pid::FxfRes, pid::FxfDrive, pid::FxfMorph });
        }
        else if (fx >= 0)
            bigViz = std::make_unique<FxViz> (ctx, fx);
        if (bigViz != nullptr)
            addAndMakeVisible (*bigViz);
    }
    const juce::String name = fx >= 0 ? juce::String (cno::fxName (fx)) : juce::String();
    remove.setVisible (fx >= 0);
    remove.setTooltip (fx >= 0 ? "Take " + name + " out of the rack" : juce::String());
    remove.setTitle (fx >= 0 ? "Remove " + name : juce::String());
    // one slot earlier or later: what a drag does, for those who would rather not drag
    moveUp.setVisible (fx >= 0);
    moveDown.setVisible (fx >= 0);
    moveUp.setEnabled (fx >= 0 && selected > 0);
    moveDown.setEnabled (fx >= 0 && selected < rack.count - 1);
    moveUp.setTooltip (fx >= 0 ? "Move " + name + " one slot up: earlier in the signal" : juce::String());
    moveDown.setTooltip (fx >= 0 ? "Move " + name + " one slot down: later in the signal" : juce::String());
    moveUp.setTitle (fx >= 0 ? "Move " + name + " up" : juce::String ("Move up"));
    moveDown.setTitle (fx >= 0 ? "Move " + name + " down" : juce::String ("Move down"));
    pool.show (rack, selected);
    for (auto* strip : strips)
        strip->setSelected (rack.indexOf (strip->fx) == selected);
    addItem.stateChanged();
    if (getWidth() > 0) resized();
}

void FxPage::pick (int fx)
{
    if (rack.contains (fx))                      // already there: go to it
    {
        select (rack.indexOf (fx));
        return;
    }
    cno::FxRack next = rack;
    juce::String edit, said;
    const juce::String slotName = "slot " + juce::String (selected + 1);
    if (selected < rack.count)
    {
        edit = "Swap " + juce::String (cno::fxName (rack.slot[selected])) + " for " + cno::fxName (fx);
        said = juce::String (cno::fxName (fx)) + " in " + slotName + ", in place of " + cno::fxName (rack.slot[selected]);
        next.slot[selected] = (uint8_t) fx;
    }
    else if (rack.count < cno::kRackSlots)
    {
        edit = "Add " + juce::String (cno::fxName (fx));
        said = juce::String (cno::fxName (fx)) + " added in " + slotName;
        next.slot[next.count++] = (uint8_t) fx;
    }
    else
        return;
    ctx.proc.endUndoGroup();                    // (a key pressed again soon after is a step of its own too)
    ctx.proc.setFxRack (next, edit);
    showRack (next);
    tell (said);
}

void FxPage::removeSelected()
{
    if (selected >= rack.count)
        return;
    cno::FxRack next = rack;
    const juce::String name = cno::fxName (rack.slot[selected]);
    std::copy (next.slot + selected + 1, next.slot + next.count, next.slot + selected);
    next.slot[--next.count] = 0;
    ctx.proc.endUndoGroup();
    ctx.proc.setFxRack (next, "Remove " + name);
    showRack (next);
    tell (name + " taken out of the rack");
}

// A rack this page has just made, shown at once: the copy of the patch the page reads is brought
// up to date a moment later, and the keyboard may need to go to a slot of the new rack now.
// The selected slot stays where it is.
void FxPage::showRack (const cno::FxRack& next)
{
    rack = next;
    showSelected();
    layout (false);
}

void FxPage::dragStrip (int fx, int y)
{
    if (y < kRowsTop - FxStrip::kHeight)
        return;
    moveEffect (fx, juce::jlimit (0, juce::jmax (0, rack.count - 1), (y - kRowsTop) / FxStrip::kHeight));
}

void FxPage::moveSelected (int delta)
{
    const int target = selected + delta;
    if (selected >= rack.count || ! juce::isPositiveAndBelow (target, (int) rack.count))
        return;
    const int fx = rack.slot[selected];
    ctx.proc.endUndoGroup();
    moveEffect (fx, target);
    tell (juce::String (cno::fxName (fx)) + " moved to slot " + juce::String (target + 1));
}

void FxPage::moveEffect (int fx, int target)
{
    const int from = rack.indexOf (fx);
    if (from < 0 || from == target || ! juce::isPositiveAndBelow (target, (int) rack.count))
        return;

    cno::FxRack next = rack;
    const uint8_t moved = next.slot[from];
    if (from < target) for (int i = from; i < target; ++i) next.slot[i] = next.slot[i + 1];
    else               for (int i = from; i > target; --i) next.slot[i] = next.slot[i - 1];
    next.slot[target] = moved;

    rack = next;
    selected = target;
    ctx.proc.setFxRack (next, "Move " + juce::String (cno::fxName (fx)));
    showSelected();
    layout (true);
}

void FxPage::patchChanged()
{
    const auto& r = ctx.patch().fxRack;
    if (r != rack)
    {
        // the selection follows its effect when it moves, and stays in place when it leaves
        const int was = selected < rack.count ? rack.slot[selected] : -1;
        rack = r;
        if (was >= 0 && rack.contains (was)) selected = rack.indexOf (was);
        showSelected();
        layout (false);
    }
}

// =============================================================================================
namespace
{
    juce::String sourceName (UiContext& ctx, int s)
    {
        if (s >= cno::ModSrc::Macro1 && s < cno::ModSrc::Macro1 + cno::kNumMacros)
            return ctx.patch().macroName[s - cno::ModSrc::Macro1];
        return cno::modSourceName (s);
    }

    // "Osc A · Position", "Filter 1 · Cutoff", "Amp Level"
    juce::String destName (int id)
    {
        const auto& info = cno::paramInfo (id);
        const juce::String name = toJuce (info.name), group = toJuce (info.group);
        return name.startsWith (group + " ") ? group + juce::String::fromUTF8 (" \xc2\xb7 ") + name.substring (group.length() + 1) : name;
    }

    // a route to an effect that is not in the rack: kept, but it moves nothing until the effect is put back
    bool outOfRack (UiContext& ctx, int dest)
    {
        const int fx = cno::fxOfParam (dest);
        return fx >= 0 && ! ctx.patch().fxRack.contains (fx);
    }

    // a code in a box, as in the code bar: "L1"; returns its width
    float drawCode (juce::Graphics& g, const juce::String& code, float x, float centreY, bool lit)
    {
        const auto f = monoFont (10.0f, Weight::SemiBold);
        const float w = juce::GlyphArrangement::getStringWidth (f, code) + 12.0f;
        const juce::Rectangle<float> box (x, centreY - 10.0f, w, 20.0f);
        g.setColour (lit ? col::buoy : col::rule (0.36f));
        g.drawRect (box.reduced (0.5f), 1.0f);
        g.setColour (lit ? col::buoyText : col::ink);
        g.setFont (f);
        g.drawText (code, box, juce::Justification::centred, false);
        return w;
    }

    constexpr int kRowHeight = 35;
    constexpr int kColVia = 144, kColDest = 278, kColAmount = 528;     // inside a row
}

// ---------------------------------------------------------------------------------------------
// How far a route moves its destination: a centre-zero hairline, then the amount in figures.
class MatrixPage::AmountBar : public juce::Component, public juce::SettableTooltipClient
{
public:
    AmountBar() { setTooltip ("Drag to set the depth. Shift for fine steps, double-click for zero."); }

    void set (float newValue, bool isBipolar)
    {
        if (! juce::exactlyEqual (newValue, value) || isBipolar != bipolar)
        {
            value = newValue;
            bipolar = isBipolar;
            repaint();
        }
    }

    juce::Rectangle<float> bar() const      { return getLocalBounds().toFloat().withTrimmedRight (60.0f); }

    void paint (juce::Graphics& g) override
    {
        const auto b = bar();
        const float y = std::round (b.getCentreY()) + 4.0f, cx = b.getCentreX(), half = b.getWidth() * 0.5f;

        g.setColour (col::rule (0.25f));
        for (int k = 1; k < 8; ++k)
            g.fillRect (b.getX() + std::round (b.getWidth() * (float) k / 8.0f), y - 5.0f, 1.0f, 5.0f);
        g.setColour (hover || dragging ? col::rule (0.6f) : col::rule (0.4f));
        g.fillRect (b.getX(), y, b.getWidth(), 1.0f);
        g.setColour (col::ink);
        g.fillRect (cx - 0.5f, y - 8.0f, 1.0f, 9.0f);

        const float extent = juce::jlimit (-1.0f, 1.0f, value) * half;
        const float from = bipolar ? cx - std::abs (extent) : cx, to = cx + (bipolar ? std::abs (extent) : extent);
        g.fillRect (juce::jmin (from, to), y - 1.0f, std::abs (to - from), 2.0f);
        g.setColour (col::buoy);
        g.fillRect (juce::jlimit (b.getX(), b.getRight() - 3.0f, cx + extent - 1.5f), y - 7.0f, 3.0f, 12.0f);
        if (bipolar && std::abs (extent) > 2.0f)
            g.fillRect (juce::jlimit (b.getX(), b.getRight() - 3.0f, cx - extent - 1.5f), y - 7.0f, 3.0f, 12.0f);

        const int percent = juce::roundToInt (value * 100.0f);
        drawValue (g, (bipolar ? juce::String::fromUTF8 ("\xc2\xb1") : (percent > 0 ? "+" : "")) + juce::String (bipolar ? std::abs (percent) : percent) + " %",
                   getLocalBounds().toFloat().withLeft (b.getRight() + 4.0f), dragging ? col::buoyText : col::ink);
    }

    void mouseEnter (const juce::MouseEvent&) override   { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override    { hover = false; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (passOnMenuClick (*this, e))                     // the row's (it selects the route); a right-drag used to set the amount
            return;
        lastX = e.position.x;
        working = value;
        dragging = true;
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging)
            return;
        const float dx = e.position.x - lastX;
        lastX = e.position.x;
        working = juce::jlimit (-1.0f, 1.0f, working + dx / juce::jmax (40.0f, bar().getWidth() * 0.5f) * (e.mods.isShiftDown() ? 0.1f : 1.0f));
        if (onChange) onChange (std::round (working * 200.0f) / 200.0f);
    }

    void mouseUp (const juce::MouseEvent&) override       { dragging = false; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onChange) onChange (0.0f); }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const float turn = wheelTurn (e, wheel);
        if (std::abs (turn) < 1.0e-4f || ! e.mods.isShiftDown())
        {
            juce::Component::mouseWheelMove (e, wheel);          // a plain wheel scrolls the list
            return;
        }
        const float step = turn * 0.25f;
        if (onChange) onChange (juce::jlimit (-1.0f, 1.0f, std::round ((value + step) * 100.0f) / 100.0f));
    }

    std::function<void (float)> onChange;

private:
    float value = 0.0f, working = 0.0f, lastX = 0.0f;
    bool bipolar = false, hover = false, dragging = false;
};

// ---------------------------------------------------------------------------------------------
class MatrixPage::Row : public juce::Component
{
public:
    Row (MatrixPage& p, int rowIndex) : index (rowIndex), page (p)
    {
        for (auto* b : { &source, &via, &dest, &bipolar, &remove })
        {
            b->filled = false;
            addAndMakeVisible (*b);
        }
        addAndMakeVisible (amount);

        source.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour) { paintSource (g, a, route().source, "Choose a source", true); };
        via.drawIcon    = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour) { paintSource (g, a, route().via, juce::String::fromUTF8 ("\xe2\x80\x94"), false); };
        dest.drawIcon   = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
        {
            const int d = route().dest;
            const bool valid = d >= 0 && d < cno::kNumParams;
            const bool idle = valid && outOfRack (page.ctx, d);
            g.setColour (valid && ! idle ? (dest.isOver() ? col::buoyText : col::ink) : col::slate);
            g.setFont (uiFont (12.0f, Weight::Medium));
            g.drawText (valid ? destName (d) + (idle ? juce::String::fromUTF8 ("  \xc2\xb7  not in the rack") : juce::String())
                              : juce::String ("Choose a destination"), a, juce::Justification::centredLeft, true);
        };
        remove.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c) { icon::cross (g, a.withSizeKeepingCentre (10.0f, 10.0f), c, 1.4f); };
        remove.setTooltip ("Remove this route");
        source.setTitle ("Source");
        via.setTitle ("Scaled by");
        dest.setTitle ("Destination");
        bipolar.setTitle ("Bipolar");
        remove.setTitle ("Remove this route");
        bipolar.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
        {
            const bool on = route().bipolar;
            const auto box = a.withSizeKeepingCentre (20.0f, 18.0f);
            g.setColour (on ? col::buoy : (bipolar.isOver() ? col::ink : col::rule (0.36f)));
            g.drawRect (box, 1.0f);
            g.setColour (on ? col::buoyText : col::slate);
            g.setFont (monoFont (11.0f, Weight::SemiBold));
            g.drawText (juce::String::fromUTF8 ("\xc2\xb1"), box, juce::Justification::centred, false);
        };
        bipolar.setTooltip ("Bipolar: swing both ways around the value's setting, instead of one way from it");

        source.onClick = [this] { showSourceMenu (false); };
        via.onClick = [this] { showSourceMenu (true); };
        dest.onClick = [this] { showDestMenu(); };
        bipolar.onClick = [this] { change ([] (cno::ModConnection& c) { c.bipolar = ! c.bipolar; }); };
        amount.onChange = [this] (float v) { change ([v] (cno::ModConnection& c) { c.amount = v; }); };

        // removing a route rebuilds the list, so let this click finish first
        remove.onClick = [this]
        {
            juce::Component::SafePointer<MatrixPage> safePage (&page);
            const int i = index;
            juce::MessageManager::callAsync ([safePage, i]
            {
                if (safePage == nullptr) return;
                cno::ModMatrix m = safePage->ctx.patch().matrix;
                m.remove (i);
                safePage->select (-1);
                safePage->ctx.setMatrix (m);
            });
        };

        refresh();
    }

    void paint (juce::Graphics& g) override
    {
        if (page.selected == index)
        {
            g.setColour (col::ink.withAlpha (0.06f));
            g.fillRect (getLocalBounds());
        }
        g.setColour (col::rule (0.2f));
        g.fillRect (0, getHeight() - 1, getWidth(), 1);
    }

    void mouseDown (const juce::MouseEvent&) override   { page.select (index); }

    void resized() override
    {
        const int h = getHeight() - 1;
        source.setBounds (0, 0, kColVia - 10, h);
        via.setBounds (kColVia, 0, kColDest - kColVia - 10, h);
        dest.setBounds (kColDest, 0, kColAmount - kColDest - 10, h);
        amount.setBounds (kColAmount, 0, 196, h);
        bipolar.setBounds (getWidth() - 52, 0, 26, h);
        remove.setBounds (getWidth() - 24, 0, 24, h);
    }

    void refresh()
    {
        const auto& c = route();
        amount.set (c.amount, c.bipolar);
        repaint();
        for (auto* b : { &source, &via, &dest, &bipolar })
            b->repaint();
    }

    const int index;

private:
    const cno::ModConnection& route() const   { return page.ctx.patch().matrix.c[juce::jlimit (0, cno::kMaxModConnections - 1, index)]; }

    void paintSource (juce::Graphics& g, juce::Rectangle<float> a, int s, const juce::String& placeholder, bool canLight)
    {
        const bool valid = s > cno::ModSrc::None && s < cno::ModSrc::Count;
        float x = a.getX();
        if (valid)
            x += drawCode (g, modCode (s), x, a.getCentreY(), canLight && page.selected == index) + 9.0f;
        g.setColour (valid ? col::ink : col::slate);
        g.setFont (uiFont (12.0f, Weight::Medium));
        g.drawText (valid ? sourceName (page.ctx, s) : placeholder, a.withLeft (x), juce::Justification::centredLeft, true);
    }

    void change (const std::function<void (cno::ModConnection&)>& edit)
    {
        cno::ModMatrix m = page.ctx.patch().matrix;
        if (index >= m.count)
            return;

        cno::ModConnection edited = m.c[index];
        edit (edited);
        if (edited.source > cno::ModSrc::None && edited.dest >= 0)
            for (int j = 0; j < m.count; ++j)
                if (j != index && m.c[j].source == edited.source && m.c[j].dest == edited.dest)
                {
                    if (page.ctx.showMessage)
                        page.ctx.showMessage (juce::String (cno::modSourceName (edited.source)) + " already modulates "
                                              + toJuce (cno::paramInfo (edited.dest).name));
                    return;
                }

        m.c[index] = edited;
        page.select (index);
        page.ctx.setMatrix (m);
    }

    void showSourceMenu (bool forVia)
    {
        juce::PopupMenu m;
        juce::Component::SafePointer<Row> self (this);
        const int current = forVia ? route().via : route().source;

        if (forVia)
        {
            m.addItem ("Nothing", true, current == cno::ModSrc::None,
                       [self] { if (self != nullptr) self->change ([] (cno::ModConnection& c) { c.via = cno::ModSrc::None; }); });
            m.addSeparator();
        }
        int numSources = 0;
        const int* sources = cno::modSourceMenuOrder (numSources);
        for (int k = 0; k < numSources; ++k)
        {
            const int s = sources[k];
            m.addItem (modCode (s) + "   " + sourceName (page.ctx, s), true, s == current, [self, s, forVia]
            {
                if (self == nullptr) return;
                self->change ([s, forVia] (cno::ModConnection& c)
                {
                    if (forVia) { c.via = (int16_t) s; return; }
                    if (c.source == cno::ModSrc::None)
                    {
                        // a new route: start it off the way this kind of source usually works
                        c.bipolar = cno::modSourceIsBipolar (s);
                        if (juce::exactlyEqual (c.amount, 0.0f)) c.amount = c.bipolar ? 0.25f : 0.35f;
                    }
                    c.source = (int16_t) s;
                });
            });
            if (cno::modSourceEndsGroup (s))
                m.addSeparator();
        }
        m.showMenuAsync (menuOptions (forVia ? &via : &source).withMinimumWidth (160));
    }

    void showDestMenu()
    {
        // grouped the way the instrument is laid out
        // grouped the way the instrument is laid out; the effects as the rack holds them, the rest
        // of the pool in a menu of their own
        static const char* const groupOrder[] = {
            "Osc A", "Osc B", "Osc C", "Sub", "Noise", "Filter 1", "Filter 2", "Filters", "Voice",
            "Env 1", "Env 2", "Env 3", "Env 4", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Seq 1", "Seq 2", nullptr };

        juce::PopupMenu m;
        juce::Component::SafePointer<Row> self (this);
        const int current = route().dest;
        const auto& params = cno::paramTable();

        // the settings of one group (or of one effect) as a menu, and whether it holds the current one
        const auto addGroup = [&] (juce::PopupMenu& into, const juce::String& title, std::function<bool (int)> belongs)
        {
            juce::PopupMenu sub;
            bool holdsCurrent = false;
            for (int id = 0; id < cno::kNumParams; ++id)
            {
                const auto& param = params[(size_t) id];
                if (! param.isModulatable() || ! belongs (id))
                    continue;
                holdsCurrent = holdsCurrent || id == current;
                sub.addItem (shortParamName (param), true, id == current,
                             [self, id] { if (self != nullptr) self->change ([id] (cno::ModConnection& c) { c.dest = (int16_t) id; }); });
            }
            if (sub.getNumItems() == 0)
                return false;
            juce::PopupMenu::Item item (title);
            item.subMenu = std::make_unique<juce::PopupMenu> (sub);
            item.isTicked = holdsCurrent;
            into.addItem (std::move (item));
            return holdsCurrent;
        };

        for (const char* group : groupOrder)
        {
            if (group == nullptr) { m.addSeparator(); continue; }
            const juce::String name (group);
            addGroup (m, name, [&params, name] (int id) { return params[(size_t) id].group == name.toStdString() && cno::fxOfParam (id) < 0; });
        }

        const auto& rack = page.ctx.patch().fxRack;
        for (int i = 0; i < rack.count; ++i)
        {
            const int fx = rack.slot[i];
            addGroup (m, cno::fxName (fx), [fx] (int id) { return cno::fxOfParam (id) == fx; });
        }
        juce::PopupMenu others;
        bool othersHold = false;
        for (int u = 0; u < cno::Fx::Count; ++u)
            if (const int fx = cno::fxUsualOrder()[u]; ! rack.contains (fx))
                othersHold = addGroup (others, cno::fxName (fx), [fx] (int id) { return cno::fxOfParam (id) == fx; }) || othersHold;
        if (others.getNumItems() > 0)
        {
            juce::PopupMenu::Item item ("Not in the rack");
            item.subMenu = std::make_unique<juce::PopupMenu> (others);
            item.isTicked = othersHold;
            m.addItem (std::move (item));
        }
        m.addSeparator();
        addGroup (m, "Master", [&params] (int id) { return params[(size_t) id].group == "Master" && cno::fxOfParam (id) < 0; });

        m.showMenuAsync (menuOptions (&dest).withMinimumWidth (dest.getWidth()));
    }

    MatrixPage& page;
    FlatButton source, via, dest, bipolar, remove;
    AmountBar amount;
};

// ---------------------------------------------------------------------------------------------
// Every route as a line from its source to its destination. A "scaled by" source is a dashed
// line to a diamond on the route it scales. Click a line to pick its row.
class MatrixPage::RouteMap : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RouteMap (MatrixPage& p) : page (p) {}

    void paint (juce::Graphics& g) override
    {
        build();
        const auto b = getLocalBounds().toFloat();

        drawLabel (g, "Sources", juce::Rectangle<float> (0.0f, 8.0f, 200.0f, 14.0f), col::slate);
        drawLabel (g, "Destinations", juce::Rectangle<float> (kDestX + 14.0f, 8.0f, 200.0f, 14.0f), col::slate);
        for (float x : { 200.0f, 360.0f, 520.0f })
            for (float y = 22.0f; y < b.getBottom() - 4.0f; y += 4.0f)
            {
                g.setColour (col::rule (0.2f));
                g.fillRect (x, y, 1.0f, 1.0f);
            }

        if (sources.empty())
        {
            drawLabel (g, "Nothing is modulated yet: drag a code onto any value, or add a route below", b, col::slate, juce::Justification::centred);
            return;
        }

        const auto& m = page.ctx.patch().matrix;
        // unselected routes first, the selected one on top
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < m.count; ++i)
            {
                const auto& c = m.c[i];
                const bool sel = i == page.selected;
                if (sel != (pass == 1) || ! valid (c))
                    continue;
                const auto path = curve (c);
                const bool idle = outOfRack (page.ctx, c.dest);
                g.setColour ((sel ? col::buoy : col::ink).withAlpha (idle ? 0.3f : 1.0f));
                g.strokePath (path, juce::PathStrokeType (sel ? 2.0f : 1.2f));

                if (c.via > cno::ModSrc::None)
                {
                    const auto mid = path.getPointAlongPath (path.getLength() * 0.5f);
                    const juce::Point<float> from (kSourceX, rowY (sourceRow (c.via)));
                    juce::Path dash;
                    dash.startNewSubPath (from);
                    dash.cubicTo (from.translated ((mid.x - from.x) * 0.5f, 0.0f), mid.translated (-(mid.x - from.x) * 0.3f, 0.0f), mid);
                    juce::Path dashed;
                    const float pattern[] = { 3.0f, 3.0f };
                    juce::PathStrokeType (1.2f).createDashedStroke (dashed, dash, pattern, 2);
                    g.fillPath (dashed);

                    juce::Path diamond;
                    diamond.addQuadrilateral (mid.x, mid.y - 5.5f, mid.x + 5.5f, mid.y, mid.x, mid.y + 5.5f, mid.x - 5.5f, mid.y);
                    g.setColour (col::paper);
                    g.fillPath (diamond);
                    g.setColour (sel ? col::buoy : col::ink);
                    g.strokePath (diamond, juce::PathStrokeType (1.2f));
                }
            }

        // the ends
        const auto selectedRoute = juce::isPositiveAndBelow (page.selected, m.count) ? m.c[page.selected] : cno::ModConnection();
        for (size_t r = 0; r < sources.size(); ++r)
        {
            const float y = rowY ((int) r);
            const int s = sources[r];
            const bool lit = valid (selectedRoute) && selectedRoute.source == s;
            g.setColour (col::ink);
            g.setFont (monoFont (10.0f, Weight::SemiBold));
            g.drawText (modCode (s), juce::Rectangle<float> (0.0f, y - 8.0f, 30.0f, 16.0f), juce::Justification::centredLeft, false);
            g.setColour (col::slate);
            g.setFont (uiFont (11.0f));
            g.drawText (sourceName (page.ctx, s), juce::Rectangle<float> (28.0f, y - 8.0f, kSourceX - 34.0f, 16.0f), juce::Justification::centredLeft, true);
            dot (g, { kSourceX, y }, lit);
        }
        for (size_t r = 0; r < dests.size(); ++r)
        {
            const float y = rowY ((int) r, (int) dests.size());
            const bool lit = valid (selectedRoute) && selectedRoute.dest == dests[r];
            const bool idle = outOfRack (page.ctx, dests[r]);
            g.setColour (idle ? col::slate : col::ink);
            g.setFont (uiFont (11.0f));
            g.drawText (destName (dests[r]) + (idle ? juce::String (" (not in the rack)") : juce::String()), juce::Rectangle<float> (kDestX + 14.0f, y - 8.0f, b.getRight() - kDestX - 14.0f, 16.0f),
                        juce::Justification::centredLeft, true);
            dot (g, { kDestX, y }, lit);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        build();
        const auto& m = page.ctx.patch().matrix;
        int best = -1;
        float bestDistance = 6.0f;
        for (int i = 0; i < m.count; ++i)
        {
            if (! valid (m.c[i]))
                continue;
            juce::Point<float> nearest;
            const auto path = curve (m.c[i]);
            path.getNearestPoint (e.position, nearest);
            const float d = nearest.getDistanceFrom (e.position);
            if (d < bestDistance) { bestDistance = d; best = i; }
        }
        page.select (best);
    }

private:
    static constexpr float kSourceX = 96.0f, kDestX = 626.0f;

    static bool valid (const cno::ModConnection& c)
    {
        return c.source > cno::ModSrc::None && c.source < cno::ModSrc::Count && juce::isPositiveAndBelow ((int) c.dest, cno::kNumParams);
    }

    // which sources and destinations are in use, in the order of the code bar and the parameter list
    void build()
    {
        sources.clear();
        dests.clear();
        const auto& m = page.ctx.patch().matrix;
        for (int i = 0; i < m.count; ++i)
        {
            if (! valid (m.c[i]))
                continue;
            for (int s : { (int) m.c[i].source, (int) m.c[i].via })
                if (s > cno::ModSrc::None && std::find (sources.begin(), sources.end(), s) == sources.end())
                    sources.push_back (s);
            if (std::find (dests.begin(), dests.end(), (int) m.c[i].dest) == dests.end())
                dests.push_back (m.c[i].dest);
        }
        std::sort (sources.begin(), sources.end());
        std::sort (dests.begin(), dests.end());
    }

    float rowY (int row, int count = -1) const
    {
        const int n = juce::jmax (1, count < 0 ? (int) sources.size() : count);
        const float top = 38.0f, bottom = (float) getHeight() - 16.0f;
        const float pitch = n > 1 ? juce::jmin (36.0f, (bottom - top) / (float) (n - 1)) : 0.0f;
        return top + pitch * (float) row;
    }

    int sourceRow (int s) const     { return (int) (std::find (sources.begin(), sources.end(), s) - sources.begin()); }
    int destRow (int d) const       { return (int) (std::find (dests.begin(), dests.end(), d) - dests.begin()); }

    juce::Path curve (const cno::ModConnection& c) const
    {
        const juce::Point<float> a (kSourceX, rowY (sourceRow (c.source))), z (kDestX, rowY (destRow (c.dest), (int) dests.size()));
        const float pull = (z.x - a.x) * 0.45f;
        juce::Path p;
        p.startNewSubPath (a);
        p.cubicTo (a.translated (pull, 0.0f), z.translated (-pull, 0.0f), z);
        return p;
    }

    static void dot (juce::Graphics& g, juce::Point<float> p, bool lit)
    {
        const float r = lit ? 4.5f : 3.0f;
        g.setColour (lit ? col::buoy : col::ink);
        g.fillEllipse (p.x - r, p.y - r, r * 2.0f, r * 2.0f);
    }

    MatrixPage& page;
    std::vector<int> sources, dests;
};

// ---------------------------------------------------------------------------------------------
MatrixPage::MatrixPage (UiContext& c)
    : ctx (c), map (std::make_unique<RouteMap> (*this)), global (c, juce::String())
{
    using namespace cno;
    addAndMakeVisible (*map);
    addAndMakeVisible (global);

    global.setGrid (0, 0, (kRightW - 22) / 2, Fader::kLineHeight, 39, 22);
    global.choice (0, 0, 1, pid::Oversample);
    global.toggle (0, 1, pid::LimiterOn);
    global.fader (1, 0, pid::MasterTune);
    global.num (1, 1, pid::Transpose);
    global.toggle (2, 0, pid::MpeOn);
    global.num (2, 1, pid::MpeBend);

    addButton.filled = false;
    addButton.drawIcon = [this] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour)
    {
        g.setColour (addButton.isOver() ? col::buoyText : col::ink);
        g.setFont (uiFont (11.0f, Weight::SemiBold, 0.14f));
        g.drawText ("+ ADD ROUTE", a, juce::Justification::centredRight, false);
    };
    addButton.setTooltip ("Add a modulation route");
    addButton.setTitle ("Add a modulation route");
    addButton.onClick = [this] { addRoute(); };
    addAndMakeVisible (addButton);

    viewport.setViewedComponent (&rowHolder, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);

    for (auto* editor : { &author, &notes })
    {
        editor->setFont (uiFont (13.0f));
        editor->setIndents (0, 4);
        editor->onFocusLost = [this] { commitInfo (true); };
        // The sound takes the text as it is typed (all of one go at it is one undo step): saved
        // after a pause, the project could be saved by the host in that pause without it.
        editor->onTextChange = [this, editor]
        {
            typed = true;
            authorTyped = authorTyped || editor == &author;
            commitInfo (false);
        };
        addAndMakeVisible (*editor);
    }
    author.setComponentID ("author");
    notes.setComponentID ("notes");
    author.setTitle ("Author");                         // (what a screen reader says: without one, only "edit text")
    notes.setTitle ("Notes");
    author.setInputRestrictions (64);
    author.onReturnKey = [this] { commitInfo (true); };
    notes.setMultiLine (true, true);
    notes.setReturnKeyStartsNewLine (true);
    notes.setInputRestrictions (2000);
    notes.setLineSpacing (24.0f / juce::jmax (1.0f, uiFont (13.0f).getHeight()));

    lookAndFeelChanged();
    ctx.addListener (this);
    rebuild();
    patchChanged();
}

// Text already in an editor keeps the colour it was typed in: repaint it in the current palette.
void MatrixPage::lookAndFeelChanged()
{
    author.setTextToShowWhenEmpty ("Who made this sound", col::slate);
    notes.setTextToShowWhenEmpty ("What it is for, how to play it", col::slate);
    for (auto* editor : { &author, &notes })
    {
        colourTextBox (*editor, juce::Colours::transparentBlack, juce::Colours::transparentBlack);
        editor->setColour (juce::TextEditor::highlightColourId, col::buoy.withAlpha (0.25f));
        editor->setColour (juce::CaretComponent::caretColourId, col::ink);
    }
}

MatrixPage::~MatrixPage()
{
    cancelPendingUpdate();
    ctx.removeListener (this);
    commitInfo (true);          // typing not yet saved (the window closed, or the palette changed) is kept
}

void MatrixPage::visibilityChanged()
{
    if (! isVisible())
        commitInfo (true);
}

void MatrixPage::resized()
{
    map->setBounds (kLeftX, 28, kLeftW, kRoutesTop - 28);
    addButton.setBounds (kLeftX + kLeftW - 120, kRoutesTop, 120, 24);
    viewport.setBounds (kLeftX, kRowsTop, kLeftW + 10, getHeight() - kRowsTop - 6);

    global.setBounds (kRightX, 40, kRightW, 120);
    author.setBounds (kRightX, 298, kRightW, 24);
    notes.setBounds (kRightX, 365, kRightW, 120);
    rebuild();
}

void MatrixPage::paint (juce::Graphics& g)
{
    const auto heading = [&g] (const juce::String& number, const juce::String& title, int x, int y, int w)
    {
        drawHeading (g, number, title, juce::Rectangle<float> ((float) x, (float) y + 4.0f, (float) w, 24.0f));
        g.setColour (col::rule (0.2f));
        g.fillRect ((float) x, (float) y + 27.0f, (float) w, 1.0f);
    };
    const auto headingEnd = [] (const juce::String& number, const juce::String& title, int x)
    {
        return (float) x + juce::GlyphArrangement::getStringWidth (monoFont (10.0f), number) + 10.0f
             + juce::GlyphArrangement::getStringWidth (uiFont (11.0f, Weight::SemiBold, 0.14f), title.toUpperCase());
    };

    // the rule between the columns
    g.setColour (col::ink);
    g.fillRect ((float) (kRightX - 24), 0.0f, 1.0f, (float) getHeight());

    // 01 Map, 02 Routes
    heading ("01", "Map", kLeftX, 0, kLeftW);
    drawLabel (g, juce::String::fromUTF8 ("Each line is one route \xc2\xb7 dashed line scales a route"),
               juce::Rectangle<float> (headingEnd ("01", "Map", kLeftX) + 18.0f, 4.0f, 500.0f, 24.0f), col::slate);

    heading ("02", "Routes", kLeftX, kRoutesTop - 2, kLeftW);
    drawValue (g, juce::String (rows.size()), juce::Rectangle<float> (headingEnd ("02", "Routes", kLeftX) + 14.0f, (float) kRoutesTop + 2.0f, 40.0f, 24.0f),
               col::slate, juce::Justification::centredLeft, 10.0f);

    const float hy = (float) kRowsTop - 21.0f;
    drawLabel (g, "Source", juce::Rectangle<float> ((float) kLeftX, hy, 120.0f, 16.0f), col::slate);
    drawLabel (g, "Scaled by", juce::Rectangle<float> ((float) (kLeftX + kColVia), hy, 120.0f, 16.0f), col::slate);
    drawLabel (g, "Destination", juce::Rectangle<float> ((float) (kLeftX + kColDest), hy, 120.0f, 16.0f), col::slate);
    drawLabel (g, "Amount", juce::Rectangle<float> ((float) (kLeftX + kColAmount), hy, 120.0f, 16.0f), col::slate);
    g.setColour (col::rule (0.2f));
    g.fillRect ((float) kLeftX, (float) kRowsTop - 1.0f, (float) kLeftW, 1.0f);

    // 03 Global, 04 Log, 05 Handling
    heading ("03", "Global", kRightX, 0, kRightW);
    heading ("04", "Log", kRightX, 168, kRightW);
    if (presetNumber.isNotEmpty())
        drawValue (g, presetNumber, juce::Rectangle<float> ((float) kRightX, 172.0f, (float) kRightW, 24.0f), col::slate,
                   juce::Justification::centredRight, 10.0f);

    const float half = (float) (kRightW - 22) / 2.0f, x2 = (float) kRightX + half + 22.0f;
    drawLabel (g, "Name", juce::Rectangle<float> ((float) kRightX, 214.0f, half, 14.0f), col::slate);
    drawLabel (g, "Category", juce::Rectangle<float> (x2, 214.0f, half, 14.0f), col::slate);
    g.setColour (col::ink);
    g.setFont (uiFont (13.0f, Weight::SemiBold));
    g.drawText (patchName, juce::Rectangle<float> ((float) kRightX, 236.0f, half, 20.0f), juce::Justification::centredLeft, true);
    g.drawText (patchCategory, juce::Rectangle<float> (x2, 236.0f, half, 20.0f), juce::Justification::centredLeft, true);
    g.setColour (col::rule (0.4f));
    g.fillRect ((float) kRightX, 258.0f, half, 1.0f);
    g.fillRect (x2, 258.0f, half, 1.0f);

    drawLabel (g, "Author", juce::Rectangle<float> ((float) kRightX, 279.0f, (float) kRightW, 14.0f), col::slate);
    g.setColour (col::rule (0.4f));
    g.fillRect ((float) kRightX, 322.0f, (float) kRightW, 1.0f);
    drawLabel (g, "Notes", juce::Rectangle<float> ((float) kRightX, 343.0f, (float) kRightW, 14.0f), col::slate);
    g.setColour (col::rule (0.2f));
    for (float y = 386.0f; y <= 482.0f; y += 24.0f)
        g.fillRect ((float) kRightX, y, (float) kRightW, 1.0f);

    heading ("05", "Handling", kRightX, 502, kRightW);
    static const char* const lines[] = {
        "Double-click a value to reset it",
        "Alt-click a value to type it in",
        "Hold Shift while dragging for fine steps",
        "Drop audio onto an oscillator to load it" };
    float y = 538.0f;
    g.setColour (col::ink);
    g.setFont (uiFont (12.0f, Weight::Medium));
    for (const char* line : lines)
    {
        g.drawText (line, juce::Rectangle<float> ((float) kRightX, y, (float) kRightW, 18.0f), juce::Justification::centredLeft, true);
        y += 20.0f;
    }
}

void MatrixPage::select (int route)
{
    selected = juce::isPositiveAndBelow (route, ctx.patch().matrix.count) ? route : -1;
    for (auto* row : rows)
        row->refresh();
    map->repaint();
}

void MatrixPage::rebuild()
{
    const int count = ctx.patch().matrix.count;
    if (rows.size() != count)
    {
        rows.clear();
        for (int i = 0; i < count; ++i)
            rowHolder.addAndMakeVisible (rows.add (new Row (*this, i)));
        if (selected >= count || (selected < 0 && count > 0))
            selected = count > 0 ? 0 : -1;  // keep one route picked out on the map
    }

    const int w = kLeftW;
    rowHolder.setSize (w, juce::jmax (1, count * kRowHeight));
    for (int i = 0; i < rows.size(); ++i)
        rows[i]->setBounds (0, i * kRowHeight, w, kRowHeight);
    map->repaint();
    repaint();
}

void MatrixPage::handleAsyncUpdate()
{
    rebuild();
}

void MatrixPage::patchChanged()
{
    const auto& patch = ctx.patch();
    if (patch.matrix.count != rows.size())
        triggerAsyncUpdate();               // a row may be in the middle of handling a click
    else
        for (auto* row : rows)
            row->refresh();
    map->repaint();

    // Nº, as in the header
    juce::String number;
    const int index = ctx.proc.currentPresetIndex();
    const auto& list = ctx.proc.presets.presets();
    if (juce::isPositiveAndBelow (index, list.size()))
    {
        int n = 0;
        for (int i = 0; i <= index; ++i)
            if (list.getReference (i).factory == list.getReference (index).factory)
                ++n;
        number = (list.getReference (index).factory ? juce::String::fromUTF8 ("N\xc2\xba ") : juce::String ("U ")) + juce::String (n).paddedLeft ('0', 3);
    }

    if (patch.name != patchName || patch.category != patchCategory || number != presetNumber)
    {
        patchName = patch.name;
        patchCategory = patch.category;
        presetNumber = number;
        repaint();
    }
    // Author and notes changed by something else (a preset loaded, an undo) replace what the
    // boxes show, typing or not; any other change leaves the boxes alone.
    if (patch.author != shownAuthor || patch.notes != shownNotes)
    {
        typed = authorTyped = false;
        shownAuthor = patch.author;
        shownNotes = patch.notes;
        if (author.getText() != patch.author) author.setText (patch.author, false);
        if (notes.getText() != patch.notes)   notes.setText (patch.notes, false);
    }
}

void MatrixPage::addRoute()
{
    cno::ModMatrix m = ctx.patch().matrix;
    if (m.find (cno::ModSrc::None, -1) >= 0)
        return;                             // there is already an empty row waiting to be filled in
    if (m.add (cno::ModSrc::None, -1, 0.0f, false) < 0)
    {
        if (ctx.showMessage) ctx.showMessage ("All " + juce::String (cno::kMaxModConnections) + " routes are in use: remove one first");
        return;
    }
    ctx.setMatrix (m);

    juce::Component::SafePointer<MatrixPage> self (this);
    juce::MessageManager::callAsync ([self] { if (self != nullptr) self->viewport.setViewPosition (0, self->rowHolder.getHeight()); });
}

void MatrixPage::commitInfo (bool finished)
{
    if (std::exchange (typed, false))
    {
        const auto& patch = ctx.patch();
        const juce::String a = author.getText().trim(), n = notes.getText();
        shownAuthor = a;
        shownNotes = n;
        if (a != patch.author || n != patch.notes)
            ctx.proc.setPatchInfo (a, n);
    }
    // A name typed by hand is remembered for the next new sound, once the box is left: a pause
    // while it was being typed or rubbed out used to keep whatever part of it was there.
    if (finished && std::exchange (authorTyped, false))
        if (const juce::String a = author.getText().trim(); a.isNotEmpty())
            settings::setAuthor (a);
}

} // namespace cnoidal
