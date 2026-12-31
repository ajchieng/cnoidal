// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - modulation sources: envelopes, LFOs and the modulation matrix.
#pragma once

#include "Params.h"

namespace cno
{

// =============================================================================================
// Envelope: delay / attack / hold / decay / sustain / release with a curve per moving stage.
// Curves: 0 is linear; negative values move quickly at first (the classic analogue shape),
// positive values start slowly. Stage times are exact, whatever the curve.
// =============================================================================================
class Envelope
{
public:
    enum Stage : uint8_t { Idle, Delay, Attack, Hold, Decay, Sustain, Release };

    struct Settings { float delay, attack, hold, decay, sustain, release, atkCurve, decCurve, relCurve; };

    void reset() noexcept               { stage = Idle; value = 0.0f; pos = 0.0f; start = 0.0f; }
    void noteOn() noexcept              { start = value; pos = 0.0f; stage = Delay; }
    void noteOff() noexcept             { if (stage != Idle) { start = value; pos = 0.0f; stage = Release; } }
    bool isActive() const noexcept      { return stage != Idle; }
    bool isReleasing() const noexcept   { return stage == Release || stage == Idle; }
    float level() const noexcept        { return value; }
    Stage currentStage() const noexcept { return stage; }
    float stagePosition() const noexcept { return pos; }

    static float shape (float x, float curve) noexcept
    {
        if (std::abs (curve) < 0.005f) return x;
        const float k = curve * 10.0f;
        return (std::exp (k * x) - 1.0f) / (std::exp (k) - 1.0f);
    }

    // Advances by dt seconds and returns the level at the end of that time.
    float advance (const Settings& s, float dt) noexcept
    {
        constexpr float minTime = 1.0e-4f;
        float remaining = dt;
        int guard = 8;

        while (remaining > 0.0f && --guard > 0)
        {
            switch (stage)
            {
                case Idle:
                    value = 0.0f;
                    return value;

                case Delay:
                    if (s.delay <= 0.0f) { stage = Attack; pos = 0.0f; start = value; break; }
                    pos += remaining / s.delay;
                    if (pos >= 1.0f) { remaining = (pos - 1.0f) * s.delay; stage = Attack; pos = 0.0f; start = value; }
                    else remaining = 0.0f;
                    break;

                case Attack:
                {
                    const float t = std::max (s.attack, minTime);
                    pos += remaining / t;
                    if (pos >= 1.0f) { remaining = (pos - 1.0f) * t; value = 1.0f; stage = Hold; pos = 0.0f; }
                    else { value = start + (1.0f - start) * shape (pos, s.atkCurve); remaining = 0.0f; }
                    break;
                }

                case Hold:
                    value = 1.0f;
                    if (s.hold <= 0.0f) { stage = Decay; pos = 0.0f; break; }
                    pos += remaining / s.hold;
                    if (pos >= 1.0f) { remaining = (pos - 1.0f) * s.hold; stage = Decay; pos = 0.0f; }
                    else remaining = 0.0f;
                    break;

                case Decay:
                {
                    const float t = std::max (s.decay, minTime);
                    pos += remaining / t;
                    if (pos >= 1.0f) { value = s.sustain; stage = Sustain; pos = 0.0f; }
                    else value = 1.0f + (s.sustain - 1.0f) * shape (pos, s.decCurve);
                    remaining = 0.0f;
                    break;
                }

                case Sustain:
                    value = s.sustain;
                    remaining = 0.0f;
                    break;

                case Release:
                {
                    const float t = std::max (s.release, minTime);
                    pos += remaining / t;
                    if (pos >= 1.0f) { value = 0.0f; stage = Idle; pos = 0.0f; }
                    else value = start * (1.0f - shape (pos, s.relCurve));
                    remaining = 0.0f;
                    break;
                }
            }
        }
        return value;
    }

private:
    Stage stage = Idle;
    float value = 0.0f, pos = 0.0f, start = 0.0f;
};

// =============================================================================================
// LFO shape: a list of breakpoints (x and y in 0..1) with a curve per segment. Plain data, so
// it can be copied between threads through a Mailbox.
// =============================================================================================
constexpr int kMaxLfoPoints = 48;

struct LfoShape
{
    int numPoints = 0;
    float x[kMaxLfoPoints] {}, y[kMaxLfoPoints] {}, curve[kMaxLfoPoints] {};

    void clear() noexcept { numPoints = 0; }
    void add (float px, float py, float pc = 0.0f) noexcept
    {
        if (numPoints < kMaxLfoPoints && std::isfinite (px) && std::isfinite (py) && std::isfinite (pc))
        { x[numPoints] = px; y[numPoints] = py; curve[numPoints] = pc; ++numPoints; }
    }

    static float curveMap (float t, float c) noexcept
    {
        if (std::abs (c) < 0.002f) return t;
        const float p = std::exp (std::abs (c) * 2.7725887f);            // power 1..16
        return c > 0.0f ? std::pow (t, p) : 1.0f - std::pow (1.0f - t, p);
    }

    float eval (float phase) const noexcept
    {
        if (numPoints <= 0) return 0.5f;
        if (numPoints == 1 || phase <= x[0]) return y[0];
        if (phase >= x[numPoints - 1]) return y[numPoints - 1];
        int i = 0;
        while (i < numPoints - 2 && phase >= x[i + 1]) ++i;
        const float w = x[i + 1] - x[i];
        if (w <= 1.0e-6f) return y[i + 1];
        return y[i] + (y[i + 1] - y[i]) * curveMap ((phase - x[i]) / w, curve[i]);
    }

    // ---- presets ----
    static LfoShape triangle() noexcept { LfoShape s; s.add (0, 0); s.add (0.5f, 1); s.add (1, 0); return s; }
    static LfoShape sine() noexcept
    {
        const float c = 0.2062f;     // power curve that best matches a quarter sine
        LfoShape s; s.add (0, 0.5f, -c); s.add (0.25f, 1, c); s.add (0.5f, 0.5f, -c); s.add (0.75f, 0, c); s.add (1, 0.5f); return s;
    }
    static LfoShape sawUp() noexcept    { LfoShape s; s.add (0, 0); s.add (1, 1); return s; }
    static LfoShape sawDown() noexcept  { LfoShape s; s.add (0, 1); s.add (1, 0); return s; }
    static LfoShape square() noexcept   { LfoShape s; s.add (0, 1); s.add (0.5f, 1); s.add (0.5f, 0); s.add (1, 0); return s; }
    static LfoShape pulseDecay() noexcept { LfoShape s; s.add (0, 1, -0.5f); s.add (1, 0); return s; }
    static LfoShape attackSwell() noexcept { LfoShape s; s.add (0, 0, 0.45f); s.add (1, 1); return s; }
    static LfoShape steps (int count, const float* levels) noexcept
    {
        LfoShape s;
        for (int i = 0; i < count; ++i)
        {
            s.add ((float) i / (float) count, levels[i]);
            s.add ((float) (i + 1) / (float) count, levels[i]);
        }
        return s;
    }
};

// Running state of one LFO (one per voice, plus one global instance for free-running mode).
struct LfoState
{
    double phase = 0.0;
    float  out = 0.5f;        // 0..1 after smoothing
    float  fade = 1.0f;       // 0..1 delay / fade-in gain
    float  time = 0.0f;       // seconds since the trigger
    float  shA = 0.5f, shB = 0.5f;
    bool   primed = false;
    Rng    rng;

    // (The output starts over too: a free LFO is read by the routes to another free LFO before it
    // has been advanced, and what it had when the sound before stopped made a render that begins
    // with a reset differ from one in a fresh engine.)
    void trigger (float startPhase, uint32_t seed) noexcept
    {
        phase = startPhase - std::floor (startPhase);
        time = 0.0f;
        out = 0.5f;
        fade = 1.0f;
        rng.seed (seed);
        shA = rng.uni(); shB = rng.uni();
        primed = false;
    }

    // rateHz may be modulated. Returns the unipolar output; `fade` holds the fade-in gain.
    float advance (const LfoShape& shape, int type, int mode, float rateHz, float dt,
                   float delay, float fadeTime, float smooth) noexcept
    {
        float raw;
        switch (type)
        {
            case LfoType::SampleHold:   raw = shA; break;
            case LfoType::SmoothRandom: { const float t = (float) phase; const float s = t * t * (3.0f - 2.0f * t); raw = shA + (shB - shA) * s; break; }
            default:                    raw = shape.eval ((float) phase); break;
        }

        if (! primed) { out = raw; primed = true; }
        else if (smooth > 0.001f)
        {
            const float tau = 0.002f + smooth * smooth * 0.5f;
            out += (raw - out) * (1.0f - std::exp (-dt / tau));
        }
        else out = raw;

        if (mode == LfoMode::Free) fade = 1.0f;
        else if (time < delay)     fade = 0.0f;
        else if (fadeTime > 1.0e-4f) fade = clamp01 ((time - delay) / fadeTime);
        else fade = 1.0f;

        time += dt;
        phase += (double) rateHz * dt;
        if (phase >= 1.0)
        {
            if (mode == LfoMode::OneShot) phase = 1.0;
            else
            {
                phase -= std::floor (phase);
                shA = shB; shB = rng.uni();
            }
        }
        return out;
    }
};

// =============================================================================================
// Step sequencer: up to 32 steps, each with a value (-1..1), a chance of firing and a slide flag.
// Plain data, copied between threads through a Mailbox along with the LFO shapes.
// =============================================================================================
struct SeqPattern
{
    float value[kMaxSeqSteps] {};
    float chance[kMaxSeqSteps] {};
    bool  slide[kMaxSeqSteps] {};

    SeqPattern() noexcept { *this = ramp(); }

    static SeqPattern blank() noexcept
    {
        SeqPattern p (Uninit {});
        for (int i = 0; i < kMaxSeqSteps; ++i) { p.value[i] = 0.0f; p.chance[i] = 1.0f; p.slide[i] = false; }
        return p;
    }
    // The default: 16 steps rising from -1 to +1.
    static SeqPattern ramp() noexcept
    {
        SeqPattern p = blank();
        for (int i = 0; i < 16; ++i) p.value[i] = -1.0f + 2.0f * (float) i / 15.0f;
        return p;
    }

private:
    struct Uninit {};
    explicit SeqPattern (Uninit) noexcept {}
};

// Settings of one sequencer for one evaluation (taken from its parameters).
struct SeqSettings
{
    int   steps = 16, mode = 0, dir = 0, start = 0;
    float glide = 0.0f, swing = 0.0f;
};

namespace SeqMode { enum : int { Free, Trigger, OneShot, PerNote, Count }; }
namespace SeqDir  { enum : int { Forward, Backward, PingPong, Random, Count }; }

// Deterministic hash of a step number, so that chance and random order come out the same however
// the sequencer reached that step (playing on, or jumping there with the host's song position).
inline uint32_t seqHash (int64_t k, uint32_t seed, uint32_t salt) noexcept
{
    uint32_t x = (uint32_t) k ^ ((uint32_t) ((uint64_t) k >> 32) * 0x9E3779B9u);
    x ^= seed + salt * 0x85EBCA6Bu;
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

inline int64_t seqFloorMod (int64_t a, int64_t n) noexcept { const int64_t m = a % n; return m < 0 ? m + n : m; }

// Pattern index played on step number k.
inline int seqIndex (int64_t k, const SeqSettings& s, uint32_t seed) noexcept
{
    const int n = clampi (s.steps, 1, kMaxSeqSteps);
    const int start = clampi (s.start, 0, n - 1);
    switch (s.dir)
    {
        case SeqDir::Backward: return (int) seqFloorMod ((int64_t) start - k, n);
        case SeqDir::PingPong:
        {
            if (n == 1) return 0;
            const int64_t period = 2 * (int64_t) n - 2;
            const int64_t m = seqFloorMod (k, period);
            return (int) seqFloorMod ((m < n ? m : period - m) + start, n);
        }
        case SeqDir::Random:   return (int) (seqHash (k, seed, 1u) % (uint32_t) n);
        default:               return (int) seqFloorMod ((int64_t) start + k, n);
    }
}

inline bool seqFires (int64_t k, int index, const SeqPattern& p, uint32_t seed) noexcept
{
    const float c = p.chance[index];
    if (c >= 0.999f) return true;
    if (c <= 0.001f) return false;
    return (float) (seqHash (k, seed, 2u) >> 8) * (1.0f / 16777216.0f) < c;
}

// Running state of one sequencer (one per voice, plus one global instance for Free mode).
// The output is bipolar, -1..1.
struct SeqState
{
    static constexpr int64_t kNone = INT64_MIN;

    double  pos = 0.0;              // steps since the trigger, before swing
    int64_t lastK = kNone;          // step number evaluated last
    int64_t firedCur = kNone;       // the step whose value is held now (the last one that fired)
    int64_t firedPrev = kNone;      // ... and the one held during the step before
    int     index = 0;              // pattern index of the current step
    float   out = 0.0f;
    uint32_t seed = 1u;

    // (the output and step start over too, as for an LFO: see LfoState::trigger)
    void trigger (uint32_t newSeed) noexcept { pos = 0.0; lastK = firedCur = firedPrev = kNone; seed = newSeed; out = 0.0f; index = 0; }

    // The last step at or before k that fired, looking back no further than minK.
    int64_t lastFired (int64_t k, int64_t minK, const SeqPattern& p, const SeqSettings& s) const noexcept
    {
        const int64_t n = clampi (s.steps, 1, kMaxSeqSteps);
        const int64_t stop = std::max (minK, k - 2 * n + 1);
        for (int64_t j = k; j >= stop; --j)
            if (seqFires (j, seqIndex (j, s, seed), p, seed)) return j;
        return kNone;
    }

    float valueOf (int64_t fired, const SeqPattern& p, const SeqSettings& s) const noexcept
    {
        return fired == kNone ? 0.0f : p.value[seqIndex (fired, s, seed)];
    }

    // Moves to step k. fromStart: the sequence began at step 0, so nothing before it counts.
    void enterStep (int64_t k, bool fromStart, const SeqPattern& p, const SeqSettings& s) noexcept
    {
        if (k == lastK) return;
        const int64_t minK = fromStart ? 0 : INT64_MIN / 2;
        if (lastK != kNone && k == lastK + 1)
        {
            firedPrev = firedCur;
            if (seqFires (k, seqIndex (k, s, seed), p, seed)) firedCur = k;
            // A held value lasts as long as a jump to here looks back (two cycles), and then rests at
            // 0: held for ever, the step played to differed from the same step jumped to.
            const int64_t window = 2 * (int64_t) clampi (s.steps, 1, kMaxSeqSteps) - 1;
            if (firedCur != kNone && firedCur < k - window) firedCur = kNone;
            if (firedPrev != kNone && firedPrev < k - 1 - window) firedPrev = kNone;
        }
        else
        {
            firedCur = lastFired (k, minK, p, s);
            firedPrev = k - 1 >= minK ? lastFired (k - 1, minK, p, s) : kNone;
        }
        lastK = k;
    }

    // Splits a position in steps into a step number and the fraction through that step, with swing:
    // even steps last (1 + swing) and odd steps (1 - swing) of a step.
    static int64_t split (double position, float swing, float& frac) noexcept
    {
        const double sw = clamp (swing, 0.0f, 0.9f);
        const double pairs = std::floor (position * 0.5);
        const double q = position - pairs * 2.0;
        const double b = 1.0 + sw;
        if (q < b) { frac = (float) (q / b); return (int64_t) pairs * 2; }
        frac = (float) ((q - b) / (1.0 - sw));
        return (int64_t) pairs * 2 + 1;
    }

    // Evaluates at a position (in steps); fromStart as for enterStep. Returns the output.
    float evaluate (double position, bool fromStart, const SeqPattern& p, const SeqSettings& s) noexcept
    {
        float frac = 0.0f;
        int64_t k = split (position, s.swing, frac);
        const int n = clampi (s.steps, 1, kMaxSeqSteps);
        if (s.mode == SeqMode::OneShot && k >= n - 1) { k = n - 1; frac = 1.0f; }
        enterStep (k, fromStart, p, s);
        index = seqIndex (k, s, seed);

        const float cur = valueOf (firedCur, p, s);
        out = cur;
        if (firedCur == k && s.glide > 0.001f && frac < s.glide && p.slide[index])
        {
            const float prev = valueOf (firedPrev, p, s);
            const float t = frac / s.glide;
            out = prev + (cur - prev) * (t * t * (3.0f - 2.0f * t));
        }
        return out;
    }

    // Per Note mode: hold step k for the whole note.
    float hold (int64_t k, const SeqPattern& p, const SeqSettings& s) noexcept
    {
        enterStep (k, false, p, s);
        index = seqIndex (k, s, seed);
        out = valueOf (firedCur, p, s);
        return out;
    }
};

// =============================================================================================
// Modulation matrix
// =============================================================================================
namespace ModSrc { enum : int {
    None, Env1, Env2, Env3, Env4, Lfo1, Lfo2, Lfo3, Lfo4, Macro1, Macro2, Macro3, Macro4, Macro5, Macro6, Macro7, Macro8,
    Velocity, KeyTrack, ModWheel, Aftertouch, PitchBend, Random, Slide, Seq1, Seq2, Count }; }

inline const char* modSourceName (int s) noexcept
{
    static const char* const n[ModSrc::Count] = {
        "None", "Env 1", "Env 2", "Env 3", "Env 4", "LFO 1", "LFO 2", "LFO 3", "LFO 4",
        "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Macro 5", "Macro 6", "Macro 7", "Macro 8",
        "Velocity", "Key Track", "Mod Wheel", "Aftertouch", "Pitch Bend", "Random", "MPE Slide", "Seq 1", "Seq 2" };
    return n[clampi (s, 0, ModSrc::Count - 1)];
}

inline const char* modSourceId (int s) noexcept
{
    static const char* const n[ModSrc::Count] = {
        "none", "env1", "env2", "env3", "env4", "lfo1", "lfo2", "lfo3", "lfo4",
        "macro1", "macro2", "macro3", "macro4", "macro5", "macro6", "macro7", "macro8",
        "velocity", "keytrack", "modwheel", "aftertouch", "pitchbend", "random", "slide", "seq1", "seq2" };
    return n[clampi (s, 0, ModSrc::Count - 1)];
}

inline int modSourceFromId (const std::string& id) noexcept
{
    for (int i = 0; i < ModSrc::Count; ++i)
        if (id == modSourceId (i)) return i;
    return ModSrc::None;
}

// The order sources are offered in menus, grouped the way the window shows them; a separator
// belongs after each source for which modSourceEndsGroup is true.
inline const int* modSourceMenuOrder (int& count) noexcept
{
    static const int order[] = {
        ModSrc::Env1, ModSrc::Env2, ModSrc::Env3, ModSrc::Env4,
        ModSrc::Lfo1, ModSrc::Lfo2, ModSrc::Lfo3, ModSrc::Lfo4, ModSrc::Seq1, ModSrc::Seq2,
        ModSrc::Macro1, ModSrc::Macro2, ModSrc::Macro3, ModSrc::Macro4, ModSrc::Macro5, ModSrc::Macro6, ModSrc::Macro7, ModSrc::Macro8,
        ModSrc::Velocity, ModSrc::KeyTrack, ModSrc::ModWheel, ModSrc::Aftertouch, ModSrc::PitchBend, ModSrc::Random, ModSrc::Slide };
    static_assert (sizeof (order) / sizeof (order[0]) == ModSrc::Count - 1, "every source once");
    count = (int) (sizeof (order) / sizeof (order[0]));
    return order;
}
inline bool modSourceEndsGroup (int s) noexcept { return s == ModSrc::Env4 || s == ModSrc::Seq2 || s == ModSrc::Macro8; }

// Sources that naturally swing both ways around their rest position.
inline bool modSourceIsBipolar (int s) noexcept
{
    return (s >= ModSrc::Lfo1 && s <= ModSrc::Lfo4) || s == ModSrc::KeyTrack || s == ModSrc::PitchBend
        || s == ModSrc::Seq1 || s == ModSrc::Seq2;
}

constexpr int kMaxModConnections = 64;

struct ModConnection
{
    int16_t source = ModSrc::None;
    int16_t via    = ModSrc::None;      // optional second source that scales the amount
    int16_t dest   = -1;                // parameter id
    bool    bipolar = false;
    float   amount = 0.0f;              // -1..1 of the destination's full range
};

struct ModMatrix
{
    int count = 0;
    ModConnection c[kMaxModConnections];

    int find (int source, int dest) const noexcept
    {
        for (int i = 0; i < count; ++i)
            if (c[i].source == source && c[i].dest == dest) return i;
        return -1;
    }

    int add (int source, int dest, float amount, bool bipolar, int via = ModSrc::None) noexcept
    {
        int i = find (source, dest);
        if (i < 0)
        {
            if (count >= kMaxModConnections) return -1;
            i = count++;
        }
        c[i].source = (int16_t) source; c[i].dest = (int16_t) dest; c[i].amount = std::isfinite (amount) ? amount : 0.0f;
        c[i].bipolar = bipolar; c[i].via = (int16_t) via;
        return i;
    }

    void remove (int index) noexcept
    {
        if (index < 0 || index >= count) return;
        for (int i = index; i < count - 1; ++i) c[i] = c[i + 1];
        --count;
        c[count] = ModConnection();
    }

    void clear() noexcept { *this = ModMatrix(); }
};

// Current value of every source. uni is 0..1, bi is -1..1 (both already include LFO fade-in).
struct ModSources
{
    float uni[ModSrc::Count] {};
    float bi[ModSrc::Count] {};

    void set (int s, float unipolar) noexcept           { uni[s] = unipolar; bi[s] = unipolar * 2.0f - 1.0f; }
    void setFaded (int s, float unipolar, float fade) noexcept { uni[s] = unipolar * fade; bi[s] = (unipolar * 2.0f - 1.0f) * fade; }
    void setBipolar (int s, float bipolar) noexcept     { bi[s] = bipolar; uni[s] = bipolar * 0.5f + 0.5f; }
};

// The matrix prepared for fast evaluation: connections grouped by distinct destination.
struct ModPlan
{
    struct Entry { uint8_t source, via; uint8_t slot; bool bipolar; float amount; };
    int numEntries = 0, numDests = 0;
    Entry entries[kMaxModConnections];
    int16_t dests[kMaxModConnections];
    bool sourceUsed[ModSrc::Count] {};

    // destFlags: which destinations to include (kModVoice, kModGlobal or both).
    void build (const ModMatrix& m, uint32_t destFlags = kModVoice | kModGlobal) noexcept
    {
        numEntries = numDests = 0;
        for (auto& u : sourceUsed) u = false;
        for (int i = 0; i < m.count; ++i)
        {
            const auto& c = m.c[i];
            if (c.source <= ModSrc::None || c.source >= ModSrc::Count) continue;
            if (c.dest < 0 || c.dest >= kNumParams || c.amount == 0.0f || ! std::isfinite (c.amount)) continue;
            if ((paramInfo (c.dest).flags & destFlags) == 0) continue;

            int slot = -1;
            for (int d = 0; d < numDests; ++d) if (dests[d] == c.dest) { slot = d; break; }
            if (slot < 0) { slot = numDests; dests[numDests++] = c.dest; }

            auto& e = entries[numEntries++];
            e.source = (uint8_t) c.source;
            e.via = (uint8_t) clampi (c.via, 0, ModSrc::Count - 1);
            e.slot = (uint8_t) slot;
            e.bipolar = c.bipolar;
            e.amount = c.amount;
            sourceUsed[c.source] = true;
            sourceUsed[e.via] = true;
        }
    }

    // Writes the modulated real value of every modulated destination into values[].
    void apply (const ModSources& src, const float* baseNorm, const ParamInfo* info, float* values) const noexcept
    {
        float acc[kMaxModConnections];
        for (int d = 0; d < numDests; ++d) acc[d] = 0.0f;
        for (int i = 0; i < numEntries; ++i)
        {
            const auto& e = entries[i];
            float v = (e.bipolar ? src.bi[e.source] : src.uni[e.source]) * e.amount;
            if (e.via != ModSrc::None) v *= src.uni[e.via];
            acc[e.slot] += v;
        }
        for (int d = 0; d < numDests; ++d)
        {
            const int id = dests[d];
            values[id] = info[id].toValue (baseNorm[id] + acc[d]);
        }
    }

    // Same, but returns the modulated normalised values (for the UI's modulation rings).
    void applyNorm (const ModSources& src, const float* baseNorm, float* normOut) const noexcept
    {
        float acc[kMaxModConnections];
        for (int d = 0; d < numDests; ++d) acc[d] = 0.0f;
        for (int i = 0; i < numEntries; ++i)
        {
            const auto& e = entries[i];
            float v = (e.bipolar ? src.bi[e.source] : src.uni[e.source]) * e.amount;
            if (e.via != ModSrc::None) v *= src.uni[e.via];
            acc[e.slot] += v;
        }
        for (int d = 0; d < numDests; ++d)
            normOut[dests[d]] = clamp01 (baseNorm[dests[d]] + acc[d]);
    }
};

} // namespace cno
