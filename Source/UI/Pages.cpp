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
        using namespace cno;
        switch (fx)
        {
            case Fx::Distortion: return { pid::DistOn, pid::DistLevel };
            case Fx::Filter:     return { pid::FxfOn, pid::FxfMix };
            case Fx::Hyper:      return { pid::HyperOn, pid::HyperMix };
            case Fx::Chorus:     return { pid::ChorusOn, pid::ChorusMix };
            case Fx::Flanger:    return { pid::FlangerOn, pid::FlangerMix };
            case Fx::Phaser:     return { pid::PhaserOn, pid::PhaserMix };
            case Fx::Delay:      return { pid::DelayOn, pid::DelayMix };
            case Fx::Reverb:     return { pid::ReverbOn, pid::ReverbMix };
            case Fx::Eq:         return { pid::EqOn, pid::EqHighGain };
            case Fx::Compressor: return { pid::CompOn, pid::CompMix };
            default:             return { pid::MbOn, pid::MbOut };
        }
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
    else if (fx == cno::Fx::Delay)  m = std::round (ctx.display().bpm.load (std::memory_order_relaxed) * 10.0f) / 10.0f;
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

// =============================================================================================
FxStrip::FxStrip (UiContext& c, int effect)
    : fx (effect), ctx (c), power (c, cno::fxOnParam (effect), {}, Toggle::Style::Power)
{
    using namespace cno;
    addAndMakeVisible (power);
    power.onValueChange = [this] { repaint(); };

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
            default:                  return {};
        }
    };

    const auto faders = [this, shortLabel] (int firstColumn, std::initializer_list<int> ids)
    {
        int column = firstColumn;
        for (int id : ids)
            add<Fader> (column++, id, shortLabel (id));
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
            delaySync = &add<Toggle> (0, pid::DelaySync, juce::String(), Toggle::Style::Line);
            delayTime = &add<Fader> (1, pid::DelayTime);
            delayDivision = &add<ChoiceBox> (1, pid::DelayDiv);
            faders (2, { pid::DelayFb, pid::DelayLowCut, pid::DelayHighCut, pid::DelayMix });
            delaySync->onValueChange = [this] { updateDelayControls(); };
            updateDelayControls();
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
        default:
            subtitle = "3 band";
            faders (0, { pid::MbDepth, pid::MbTime, pid::MbUp, pid::MbDown, pid::MbLow, pid::MbMid, pid::MbHigh, pid::MbOut });
            break;
    }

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
}

void FxStrip::updateDelayControls()
{
    if (delaySync == nullptr || delayTime == nullptr || delayDivision == nullptr)
        return;
    const bool synced = delaySync->isOn();
    delayTime->setVisible (! synced);
    delayDivision->setVisible (synced);
}

void FxStrip::resized()
{
    const int h = getHeight();
    power.setBounds (kDotX - 8, h / 2 - 8, 16, 16);
    if (type != nullptr)
    {
        const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (monoFont (11.0f), type->valueText())) + 16;
        type->setBounds (88, 27, juce::jmin (140, w), 18);
    }
    for (auto& slot : slots)
        slot.comp->setBounds (kFaderLeft + slot.column * kFaderStep, (h - Fader::kLineHeight) / 2, kFaderWidth, Fader::kLineHeight);
    viz->setBounds (getWidth() - 24 - 140, 9, 140, h - 18);
}

bool FxStrip::inGrip (juce::Point<int> p) const
{
    return p.x >= 42 && p.x < kFaderLeft - 10 && ! (type != nullptr && type->getBounds().contains (p));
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

    const bool twoLines = type != nullptr || subtitle.isNotEmpty();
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
}

void FxStrip::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (inGrip (e.getPosition()) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void FxStrip::mouseDown (const juce::MouseEvent& e)
{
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
    if (dragging && onDrag && getParentComponent() != nullptr)
        onDrag (fx, e.getEventRelativeTo (getParentComponent()).y);
}

void FxStrip::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        dragging = false;
        repaint();
    }
}

// =============================================================================================
FxPage::FxPage (UiContext& c)
    : ctx (c), modBar (c, "01", "Chain", juce::String::fromUTF8 ("Signal runs top to bottom \xc2\xb7 drag a row to reorder"))
{
    addAndMakeVisible (modBar);
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        auto* strip = strips.add (new FxStrip (c, fx));
        strip->onDrag = [this] (int effect, int y) { dragStrip (effect, y); };
        addAndMakeVisible (strip);
    }
    order = c.patch().fxOrder;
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

    // the route line through the dots, top to bottom
    const float half = (float) FxStrip::kHeight * 0.5f;
    g.setColour (col::ink);
    g.fillRect ((float) FxStrip::kDotX - 0.75f, (float) kRowsTop + half, 1.5f, (float) (FxStrip::kHeight * (cno::Fx::Count - 1)));
}

void FxPage::resized()
{
    modBar.setBounds (24, 4, getWidth() - 48, 20);
    layout (false);
}

void FxPage::layout (bool animate)
{
    auto& animator = juce::Desktop::getInstance().getAnimator();
    for (int i = 0; i < cno::Fx::Count; ++i)
    {
        auto* strip = strips[order.slot[i]];
        strip->setPosition (i);
        const juce::Rectangle<int> target (0, kRowsTop + i * FxStrip::kHeight, getWidth(), FxStrip::kHeight);
        if (animate && isShowing() && ! strip->getBounds().isEmpty() && strip->getBounds() != target)
            animator.animateComponent (strip, target, 1.0f, 110, false, 1.0, 1.0);
        else
        {
            animator.cancelAnimation (strip, false);
            strip->setBounds (target);
        }
    }
}

void FxPage::dragStrip (int fx, int y)
{
    const int target = juce::jlimit (0, cno::Fx::Count - 1, (y - kRowsTop) / FxStrip::kHeight);
    int from = -1;
    for (int i = 0; i < cno::Fx::Count; ++i)
        if (order.slot[i] == fx) from = i;
    if (from < 0 || from == target || y < kRowsTop - FxStrip::kHeight)
        return;

    const uint8_t moved = order.slot[from];
    if (from < target) for (int i = from; i < target; ++i) order.slot[i] = order.slot[i + 1];
    else               for (int i = from; i > target; --i) order.slot[i] = order.slot[i - 1];
    order.slot[target] = moved;

    ctx.proc.setFxOrder (order);
    layout (true);
}

void FxPage::patchChanged()
{
    const auto& o = ctx.patch().fxOrder;
    if (std::memcmp (o.slot, order.slot, sizeof (order.slot)) != 0)
    {
        order = o;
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
        lastX = e.position.x;
        working = value;
        dragging = true;
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float dx = e.position.x - lastX;
        lastX = e.position.x;
        working = juce::jlimit (-1.0f, 1.0f, working + dx / juce::jmax (40.0f, bar().getWidth() * 0.5f) * (e.mods.isShiftDown() ? 0.1f : 1.0f));
        if (onChange) onChange (std::round (working * 200.0f) / 200.0f);
    }

    void mouseUp (const juce::MouseEvent&) override       { dragging = false; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onChange) onChange (0.0f); }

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
            g.setColour (valid ? (dest.isOver() ? col::buoyText : col::ink) : col::slate);
            g.setFont (uiFont (12.0f, Weight::Medium));
            g.drawText (valid ? destName (d) : juce::String ("Choose a destination"), a, juce::Justification::centredLeft, true);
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
        static const char* const groupOrder[] = {
            "Osc A", "Osc B", "Osc C", "Sub", "Noise", "Filter 1", "Filter 2", "Filters", "Voice",
            "Env 1", "Env 2", "Env 3", "Env 4", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Seq 1", "Seq 2", nullptr,
            "Distortion", "FX Filter", "Hyper", "Chorus", "Flanger", "Phaser", "Delay", "Reverb", "EQ", "Compressor", "Multiband", nullptr,
            "Master" };

        juce::PopupMenu m;
        juce::Component::SafePointer<Row> self (this);
        const int current = route().dest;
        const auto& params = cno::paramTable();

        for (const char* group : groupOrder)
        {
            if (group == nullptr)
            {
                m.addSeparator();
                continue;
            }

            juce::PopupMenu sub;
            bool holdsCurrent = false;
            for (int id = 0; id < cno::kNumParams; ++id)
            {
                const auto& param = params[(size_t) id];
                if (! param.isModulatable() || param.group != group)
                    continue;
                holdsCurrent = holdsCurrent || id == current;
                sub.addItem (shortParamName (param), true, id == current,
                             [self, id] { if (self != nullptr) self->change ([id] (cno::ModConnection& c) { c.dest = (int16_t) id; }); });
            }
            if (sub.getNumItems() == 0)
                continue;

            juce::PopupMenu::Item item (group);
            item.subMenu = std::make_unique<juce::PopupMenu> (sub);
            item.isTicked = holdsCurrent;
            m.addItem (std::move (item));
        }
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
                g.setColour (sel ? col::buoy : col::ink);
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
            g.setColour (col::ink);
            g.setFont (uiFont (11.0f));
            g.drawText (destName (dests[r]), juce::Rectangle<float> (kDestX + 14.0f, y - 8.0f, b.getRight() - kDestX - 14.0f, 16.0f),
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
