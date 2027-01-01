// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - the effects that came with the rack: Stereo, Tremolo, Rotary, Tape, Lo-fi,
// Transient, Shifter, Pitch, Vowel, Grains, Stutter, Resonator and Spectral.
//
// As with the older effects, nothing here may depend on how the host cuts its blocks: every
// clock, random draw and counter runs sample by sample, settings change where a control tick
// begins, and what ramps (FxRamp) arrives where the tick ends.
#include "Effects.h"

namespace cno
{

namespace
{
    inline float wrap01 (float p) noexcept { return p - std::floor (p); }

    // sin (2 pi p) for p in [0, 1). Parabolic approximation, error below 0.1 %.
    inline float sin01 (float p) noexcept
    {
        const float t = 2.0f * p - 1.0f;
        const float y = 4.0f * t * (1.0f - std::abs (t));
        return -(0.225f * (y * std::abs (y) - y) + y);
    }

    inline float onePoleCoef (float freq, float sr) noexcept
    {
        return 1.0f - std::exp (-kTwoPiF * clamp (freq, 1.0f, sr * 0.49f) / sr);
    }

    // Per-sample multiplier that decays by 1/e in `seconds`.
    inline float timeCoef (float seconds, float sr) noexcept
    {
        return std::exp (-1.0f / (std::max (seconds, 1.0e-5f) * sr));
    }

    // A cheap near-equal-power blend: both at 0.75 halfway.
    inline void blend (float mix, float& dry, float& wet) noexcept
    {
        const float m = clamp01 (mix);
        dry = 1.0f - m * m;
        wet = m * (2.0f - m);
    }

    // A setting as a whole number in [lo, hi] (a value that is not a number reads as lo).
    inline int whole (float v, int lo, int hi) noexcept
    {
        return clampi ((int) std::lround (clamp (v, (float) lo, (float) hi)), lo, hi);
    }

    // The song position (in quarter notes) of each sample of a chunk, or the effect's own when the
    // song is not playing.
    struct BeatClock
    {
        double at0, perSample;
        BeatClock (const FxContext& c, double own, float sr) noexcept
            : at0 (c.playing && std::isfinite (c.ppq) ? c.ppq : own),
              perSample (clamp ((float) c.bpm, 1.0f, 999.0f) / (60.0 * (double) sr)) {}
        double at (int i) const noexcept { return at0 + (double) i * perSample; }
    };

    inline float bpmOf (const FxContext& c) noexcept { return clamp ((float) c.bpm, 1.0f, 999.0f); }
}

void BiquadD::butterworth (double freq, double rate, bool high) noexcept
{
    const double w = kTwoPi * freq / rate;
    const double cs = std::cos (w), alpha = std::sin (w) * 0.7071067811865476;
    const double a0 = 1.0 / (1.0 + alpha);
    b0 = (high ? 1.0 + cs : 1.0 - cs) * 0.5 * a0;
    b1 = (high ? -2.0 : 2.0) * b0;
    b2 = b0;
    a1 = -2.0 * cs * a0;
    a2 = (1.0 - alpha) * a0;
}

// ---------------------------------------------------------------------------------------------
// Stereo - mid and side: the side scaled for width and, below `mono`, taken out (two Butterworth
// high-passes, 24 dB an octave); then a balance and the output level.
// ---------------------------------------------------------------------------------------------
void StereoFx::reset() noexcept
{
    for (auto& s : side) s.reset();
    monoAt = -1.0f;
    width.fresh = gainL.fresh = gainR.fresh = true;
}

void StereoFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const float mono = clamp (v[pid::StereoMono], 0.0f, 500.0f);
    const bool cut = mono >= 10.0f;
    if (cut && std::abs (mono - monoAt) > 0.001f)
    {
        if (monoAt < 0.0f) for (auto& s : side) s.reset();
        for (auto& s : side) s.butterworth (mono, sr, true);
        monoAt = mono;
    }
    else if (! cut)
        monoAt = -1.0f;

    const float pan = clamp (v[pid::StereoPan], -1.0f, 1.0f);
    const float out = dbToGain (clamp (v[pid::StereoOut], -24.0f, 12.0f));
    const float pl = pan > 0.0f ? std::cos (pan * kPiF * 0.5f) : 1.0f;
    const float pr = pan < 0.0f ? std::cos (-pan * kPiF * 0.5f) : 1.0f;
    width.begin (clamp (v[pid::StereoWidth], 0.0f, 2.0f), ramp, n);
    gainL.begin (out * pl, ramp, n);
    gainR.begin (out * pr, ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (l[i] + r[i]);
        float s = 0.5f * (l[i] - r[i]);
        if (cut) s = (float) side[1].tick (side[0].tick ((double) s));
        s *= width.next();
        l[i] = (m + s) * gainL.next();
        r[i] = (m - s) * gainR.next();
    }
    width.end (ramp, n); gainL.end (ramp, n); gainR.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Tremolo - the level follows an LFO that runs from a sine to nearly a square; the right side's
// is up to half a turn behind (a half turn pans). Synced, it is locked to the song position.
// ---------------------------------------------------------------------------------------------
void TremoloFx::process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept
{
    const bool sync = v[pid::TremSync] > 0.5f;
    const double divBeats = divisionBeats (whole (v[pid::TremDiv], 0, kNumDivisions - 1));
    const bool locked = sync && context.playing && std::isfinite (context.ppq);
    const double inc = sync ? (double) bpmOf (context) / (60.0 * divBeats * (double) sr)
                            : (double) clamp (v[pid::TremRate], 0.1f, 20.0f) / (double) sr;
    const float k = clamp01 (v[pid::TremShape]) * 24.0f;       // squaring: y (1 + k) / (1 + k |y|)
    const float offset = clamp01 (v[pid::TremStereo]) * 0.5f;
    const BeatClock clock (context, 0.0, sr);
    depth.begin (clamp01 (v[pid::TremDepth]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        if (locked)
        {
            const double turns = clock.at (i) / divBeats;
            phase = turns - std::floor (turns);
        }
        const float d = depth.next();
        const auto gainAt = [&] (float p)
        {
            const float s = sin01 (wrap01 (p));
            const float y = s * (1.0f + k) / (1.0f + k * std::abs (s));
            return 1.0f - d * (0.5f - 0.5f * y);
        };
        l[i] *= gainAt ((float) phase);
        r[i] *= gainAt ((float) phase - offset);
        phase += inc;
        if (phase >= 1.0) phase -= std::floor (phase);
    }
    depth.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Rotary - a spinning speaker: the sound split at 800 Hz, the drum below and the horn above. Each
// turns at its own pace and speeds up or slows down with its own weight (the drum the heavier);
// two microphones a quarter turn apart hear each as a moving delay (pitch) and a moving level.
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr float kRotSplitHz = 800.0f;
    constexpr float kRotRate[2][2] = { { 0.67f, 5.7f }, { 0.8f, 6.7f } };      // [drum, horn][slow, fast]
    // (The same for both: the two bands of the split add back flat only when they are read at the
    // same delay. With the horn at 1.5 ms, half a millisecond ahead of the drum, they cancelled
    // around the split: 10 dB down at 800 Hz with DEPTH at 0, where the sound should pass as it is.)
    constexpr float kRotDelayMs[2] = { 2.0f, 2.0f };
    constexpr float kRotSwingMs[2] = { 0.35f, 1.0f };
    constexpr float kRotAm[2]      = { 0.3f, 0.5f };
}

void RotaryFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * 0.004f) + 8);
    reset();
}

void RotaryFx::reset() noexcept
{
    for (auto& band : split) for (auto& b : band) b.reset();
    for (auto& d : line) d.forget();
    phase[0] = 0.0; phase[1] = 0.25;
    fresh = true;
    mix.fresh = drive.fresh = depth.fresh = true;
}

void RotaryFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const int fast = whole (v[pid::RotSpeed], 0, 1);
    const float accel = clamp (v[pid::RotAccel], 0.2f, 5.0f);
    const float follow[2] = { 1.0f - timeCoef (accel * 1.6f, sr), 1.0f - timeCoef (accel, sr) };
    if (fresh) { speed[0] = kRotRate[0][fast]; speed[1] = kRotRate[1][fast]; fresh = false; }

    for (int s = 0; s < 2; ++s) { split[0][s].setLowpass (kRotSplitHz, 0.70710678f, sr); split[1][s].setHighpass (kRotSplitHz, 0.70710678f, sr); }

    const float balance = clamp01 (v[pid::RotBalance]);
    const float bandGain[2] = { std::min (1.0f, 2.0f * (1.0f - balance)), std::min (1.0f, 2.0f * balance) };
    float base[2], swing[2];
    for (int b = 0; b < 2; ++b)
    {
        base[b] = kRotDelayMs[b] * 0.001f * sr;
        swing[b] = kRotSwingMs[b] * 0.001f * sr;
    }
    mix.begin (clamp01 (v[pid::RotMix]), ramp, n);
    drive.begin (clamp01 (v[pid::RotDrive]), ramp, n);
    depth.begin (clamp01 (v[pid::RotDepth]), ramp, n);      // (glided: it moves where the rotors are heard from)

    for (int i = 0; i < n; ++i)
    {
        const float dv = drive.next(), dg = 1.0f + 6.0f * dv;
        const float dp = depth.next();
        float x = 0.5f * (l[i] + r[i]);
        x += dv * (fastTanh (x * dg) / std::sqrt (dg) - x);           // (clean with no drive)

        const float band[2] = { split[0][1].tick (split[0][0].tick (x)), split[1][1].tick (split[1][0].tick (x)) };
        float out[2] = { 0.0f, 0.0f };
        for (int b = 0; b < 2; ++b)
        {
            speed[b] += (kRotRate[b][fast] - speed[b]) * follow[b];
            line[b].write (band[b]);
            for (int mic = 0; mic < 2; ++mic)
            {
                const float p = wrap01 ((float) phase[b] + 0.25f * (float) mic);
                const float toward = sin01 (p);                       // the rotor's speed toward the mic
                const float facing = sin01 (wrap01 (p + 0.25f));      // how squarely it points at it
                const float d = std::max (2.0f, base[b] - dp * swing[b] * toward);
                out[mic] += line[b].readCubic (d) * bandGain[b] * (1.0f - dp * kRotAm[b] * (0.5f - 0.5f * facing));
            }
            phase[b] += (double) speed[b] / (double) sr;
            if (phase[b] >= 1.0) phase[b] -= 1.0;
        }

        float dry, wet;
        blend (mix.next(), dry, wet);
        l[i] = l[i] * dry + out[0] * wet;
        r[i] = r[i] * dry + out[1] * wet;
    }
    mix.end (ramp, n); drive.end (ramp, n); depth.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Tape - soft saturation (at twice the rate), then the transport's wow (slow, partly random) and
// flutter (fast) as a moving delay, then the losses of an old tape: the highs rolled off and a
// bump in the bass. Hiss rides under the music and dies with it, so silence stays silent.
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr float kTapeDelayMs   = 6.0f;
    constexpr float kTapeWowMs     = 2.5f;
    constexpr float kTapeFlutterMs = 0.12f;
}

void TapeFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * (kTapeDelayMs + kTapeWowMs + 1.0f) * 0.001f) + 8);
    reset();
}

void TapeFx::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        up[c].reset(); down[c].reset();
        line[c].forget();
        bump[c].reset();
        loss[c][0] = loss[c][1] = hissLp[c] = 0.0f;
    }
    env = wowSlow = wowTarget = 0.0f;
    wowLeft = 0;
    wowPhase = flutterPhase = 0.0;
    rng.seed (0x7A9E5u);
    sat.fresh = mix.fresh = wowDepth.fresh = flutterDepth.fresh = true;
}

void TapeFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    float* ch[2] = { l, r };
    float dryBuf[2][kMaxChunk];
    std::copy (l, l + n, dryBuf[0]);
    std::copy (r, r + n, dryBuf[1]);

    // saturation, at twice the rate (the ramp is held per host sample)
    sat.begin (clamp01 (v[pid::TapeSat]), ramp, n);
    float amount[kMaxChunk];
    for (int i = 0; i < n; ++i) amount[i] = sat.next();
    sat.end (ramp, n);
    for (int c = 0; c < 2; ++c)
    {
        up[c].process (ch[c], os[c], n);
        for (int i = 0; i < 2 * n; ++i)
        {
            const float a = amount[i >> 1], g = 1.0f + 3.0f * a, x = os[c][i];
            os[c][i] = x + a * (fastTanh (x * g) / g - x);              // (clean with none)
        }
        down[c].process (os[c], ch[c], n);
    }

    const float age = clamp01 (v[pid::TapeAge]);
    const float lossCoef = onePoleCoef (18000.0f * std::pow (0.14f, age), sr);
    for (auto& b : bump) b.setPeak (90.0f, 1.0f, 4.0f * age, sr);
    // (glided: they move where the tape is read)
    wowDepth.begin (clamp01 (v[pid::TapeWow]) * kTapeWowMs * 0.001f * sr, ramp, n);
    flutterDepth.begin (clamp01 (v[pid::TapeFlutter]) * kTapeFlutterMs * 0.001f * sr, ramp, n);
    const float base = kTapeDelayMs * 0.001f * sr;
    const float hiss = clamp01 (v[pid::TapeHiss]);
    const float hissGain = hiss * hiss * 0.03f;
    const float envFall = timeCoef (0.4f, sr), wowGlide = onePoleCoef (3.0f, sr), hissCoef = onePoleCoef (1500.0f, sr);
    const int wowHold = std::max (1, (int) (sr * 0.3f));
    mix.begin (clamp01 (v[pid::TapeMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        // the transport
        if (--wowLeft <= 0) { wowTarget = rng.bi(); wowLeft = wowHold; }
        wowSlow += (wowTarget - wowSlow) * wowGlide;
        const float wow = 0.65f * sin01 ((float) wowPhase) + 0.35f * wowSlow;
        const float flutter = sin01 ((float) flutterPhase);
        wowPhase += 0.5 / (double) sr;          if (wowPhase >= 1.0) wowPhase -= 1.0;
        flutterPhase += 7.0 / (double) sr;      if (flutterPhase >= 1.0) flutterPhase -= 1.0;
        const float d = std::max (2.0f, base + wowDepth.next() * wow + flutterDepth.next() * flutter);

        env = std::max (std::max (std::abs (dryBuf[0][i]), std::abs (dryBuf[1][i])), env * envFall);
        const float hissNow = hissGain * clamp01 (env * 8.0f);

        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c)
        {
            line[c].write (ch[c][i]);
            float y = line[c].readCubic (d);
            loss[c][0] += (y - loss[c][0]) * lossCoef;
            loss[c][1] += (loss[c][0] - loss[c][1]) * lossCoef;
            y = bump[c].tick (loss[c][1]);
            const float noise = rng.bi();
            hissLp[c] += (noise - hissLp[c]) * hissCoef;
            y += (noise - hissLp[c]) * hissNow;               // (high-passed: hiss, not rumble)
            ch[c][i] = dryBuf[c][i] * dry + y * wet;
        }
    }
    mix.end (ramp, n); wowDepth.end (ramp, n); flutterDepth.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Lo-fi - sample and hold on a clock that can jitter, fewer bits, crackle that comes with the
// music, and a tone control.
// ---------------------------------------------------------------------------------------------
void LofiFx::reset() noexcept
{
    clock = 0.0;
    held[0] = held[1] = 0.0f;
    for (auto& t : tone) t[0] = t[1] = 0.0f;
    click = env = jitterNow = 0.0f;
    rng.seed (0x10F1u);
    mix.fresh = true;
}

void LofiFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const double rate = (double) std::min (clamp (v[pid::LofiRate], 1000.0f, 48000.0f), sr);
    const double inc = rate / (double) sr;
    const float jitter = clamp01 (v[pid::LofiJitter]) * 0.6f;
    const float levels = std::exp2 (clamp (v[pid::LofiBits], 2.0f, 16.0f) - 1.0f);
    const float crackle = clamp01 (v[pid::LofiCrackle]);
    const float chance = crackle * crackle * 40.0f / sr;          // up to 40 clicks a second
    const float toneCoef = onePoleCoef (1200.0f * std::pow (15.0f, clamp01 (v[pid::LofiTone])), sr);
    const float clickFall = timeCoef (0.0003f, sr), envFall = timeCoef (0.5f, sr);
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::LofiMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        clock += inc * (1.0 + (double) (jitter * jitterNow));
        if (clock >= 1.0)
        {
            clock -= std::floor (clock);
            for (int c = 0; c < 2; ++c) held[c] = std::round (ch[c][i] * levels) / levels;
            jitterNow = rng.bi();
        }

        env = std::max (std::max (std::abs (l[i]), std::abs (r[i])), env * envFall);
        if (rng.uni() < chance * clamp01 (env * 10.0f))
            click = rng.bi() * (0.05f + 0.25f * crackle);
        click *= clickFall;

        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c)
        {
            tone[c][0] += (held[c] + click - tone[c][0]) * toneCoef;
            tone[c][1] += (tone[c][0] - tone[c][1]) * toneCoef;
            ch[c][i] = ch[c][i] * dry + tone[c][1] * wet;
        }
    }
    mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Transient - three level followers of both sides together: a fast one, one slow to rise and one
// slow to fall. Where the fast one leads the slow-rising one, a note is starting (attack); where
// the slow-falling one is above the fast one, a note is ringing out (sustain).
// ---------------------------------------------------------------------------------------------
void TransientFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const float speed = clamp01 (v[pid::TransSpeed]);
    const float fastRise = timeCoef (0.0003f, sr);
    const float fastFall = timeCoef (0.12f - 0.09f * speed, sr);
    const float slowRise = timeCoef (0.04f - 0.03f * speed, sr);
    const float slowFall = timeCoef (0.6f - 0.45f * speed, sr);
    const float attack = clamp (v[pid::TransAttack], -1.0f, 1.0f);
    const float sustain = clamp (v[pid::TransSustain], -1.0f, 1.0f);
    out.begin (dbToGain (clamp (v[pid::TransOut], -24.0f, 12.0f)), ramp, n);
    mix.begin (clamp01 (v[pid::TransMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const float x = std::max (std::abs (l[i]), std::abs (r[i]));
        fast = x + (x > fast ? fastRise : fastFall) * (fast - x);
        slowAtk = x + (x > slowAtk ? slowRise : fastFall) * (slowAtk - x);
        slowRel = x + (x > slowRel ? fastRise : slowFall) * (slowRel - x);

        const float floor = 1.0e-5f;
        // (each up to 12 dB: from silence the fast follower leads by far more than is wanted)
        const float atkDb = clamp (gainToDb ((fast + floor) / (slowAtk + floor)), 0.0f, 12.0f);   // at a start
        const float susDb = clamp (gainToDb ((slowRel + floor) / (fast + floor)), 0.0f, 12.0f);   // in a tail
        const float db = attack * atkDb + sustain * susDb;
        const float g = dbToGain (db) * out.next();
        const float m = mix.next();
        const float gain = 1.0f - m + m * g;
        l[i] *= gain;
        r[i] *= gain;
    }
    out.end (ramp, n); mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// The quarter-cycle pair (as the reverb's: four sections a side, each (k - z^-2s) / (1 - k z^-2s),
// and the first side one step late).
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr float kQuad[2][4] = { { 0.479400866f, 0.876218494f, 0.976597590f, 0.997499256f },
                                    { 0.161758498f, 0.733028932f, 0.945349700f, 0.990599157f } };
}

void QuadraturePair::prepare (float sampleRate) noexcept
{
    stretch = clampi ((int) std::lround (sampleRate / 48000.0f), 1, kMaxStretch);
    reset();
}

void QuadraturePair::reset() noexcept
{
    for (auto& side : xs) for (auto& s : side) std::fill (std::begin (s), std::end (s), 0.0f);
    for (auto& side : ys) for (auto& s : side) std::fill (std::begin (s), std::end (s), 0.0f);
    std::fill (std::begin (lag), std::end (lag), 0.0f);
    pos = lagPos = 0;
}

void QuadraturePair::tick (float x, float& inPhase, float& quarter) noexcept
{
    float out[2];
    for (int c = 0; c < 2; ++c)
    {
        float s = x;
        for (int k = 0; k < 4; ++k)
        {
            const float y = kQuad[c][k] * (s + ys[c][k][pos]) - xs[c][k][pos];
            xs[c][k][pos] = s;
            ys[c][k][pos] = y;
            s = y;
        }
        out[c] = s;
    }
    if (++pos >= 2 * stretch) pos = 0;
    std::swap (out[0], lag[lagPos]);
    if (++lagPos >= stretch) lagPos = 0;
    inPhase = out[0];
    quarter = out[1];
}

// ---------------------------------------------------------------------------------------------
// Shifter - every frequency moved by the same number of hertz (single sideband, from the
// quarter-cycle pair), or rung against a sine (both sidebands). The right side can move the other
// way.
// ---------------------------------------------------------------------------------------------
void ShifterFx::prepare (float sampleRate) noexcept
{
    sr = sampleRate;
    for (auto& p : pair) p.prepare (sr);
    reset();
}

void ShifterFx::reset() noexcept
{
    for (auto& p : pair) p.reset();
    phase[0] = phase[1] = 0.0;
    last[0] = last[1] = 0.0f;
    mix.fresh = true;
}

void ShifterFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const bool ring = whole (v[pid::ShiftMode], 0, 1) == ShiftMode::Ring;
    const float freq = clamp (v[pid::ShiftFreq], -2000.0f, 2000.0f);
    const float freqs[2] = { freq, freq * (1.0f - 2.0f * clamp01 (v[pid::ShiftStereo])) };
    const float fb = clamp (v[pid::ShiftFb], 0.0f, 0.95f);
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::ShiftMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c)
        {
            const float x = ch[c][i];
            const float in = x + fb * last[c];
            const float a = (float) (kTwoPi * phase[c]);
            float y;
            if (ring)
                y = in * std::sin (a);
            else
            {
                float re, im;
                pair[c].tick (in, re, im);
                y = re * std::cos (a) + im * std::sin (a);          // (the quarter-cycle side leads: + moves up)
            }
            last[c] = fastTanh (y);
            ch[c][i] = x * dry + y * wet;
            phase[c] += (double) freqs[c] / (double) sr;
            phase[c] -= std::floor (phase[c]);
        }
    }
    mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Pitch - two taps sweeping through a delay line, each faded in and out (sin^2 and cos^2: they
// sum to one) as the other takes over. Feedback through the tone control climbs in steps.
// ---------------------------------------------------------------------------------------------
void PitchFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * 0.21f) + 8);
    reset();
}

void PitchFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    phase = 0.0;
    last[0] = last[1] = tone[0] = tone[1] = 0.0f;
    mix.fresh = grain.fresh = true;
}

void PitchFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const float semis = (float) whole (v[pid::PitchSemis], -24, 24) + clamp (v[pid::PitchFine], -100.0f, 100.0f) * 0.01f;
    const double ratio = (double) semisToRatio (semis);
    const float fb = clamp (v[pid::PitchFb], 0.0f, 0.95f);
    const float toneSet = clamp01 (v[pid::PitchTone]);
    const float toneCoef = toneSet >= 0.999f ? 1.0f : onePoleCoef (600.0f * std::pow (30.0f, toneSet), sr);
    float* ch[2] = { l, r };
    grain.begin (clamp (v[pid::PitchGrain], 10.0f, 200.0f) * 0.001f * sr, ramp, n);
    mix.begin (clamp01 (v[pid::PitchMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const float len = grain.next();
        const float pa = (float) phase, pb = wrap01 (pa + 0.5f);
        const float wa = sin01 (pa * 0.5f), wb = sin01 (pb * 0.5f);   // sin (pi p)
        const float da = 2.0f + pa * len, db = 2.0f + pb * len;
        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c)
        {
            const float x = ch[c][i];
            line[c].write (x + fb * last[c]);
            float y = line[c].readCubic (da) * wa * wa + line[c].readCubic (db) * wb * wb;
            tone[c] += (y - tone[c]) * toneCoef;
            y = tone[c];
            last[c] = fastTanh (y);
            ch[c][i] = x * dry + y * wet;
        }
        phase += (1.0 - ratio) / (double) std::max (len, 1.0f);
        phase -= std::floor (phase);
    }
    grain.end (ramp, n); mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Vowel - three band-passes on the formants of a vowel (A, E, I, O, U, and the shades between),
// moved by an LFO and by the level. The filters are tuned every 16 samples.
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr float kFormantHz[5][3] = { { 730.0f, 1090.0f, 2440.0f }, { 530.0f, 1840.0f, 2480.0f },
                                         { 270.0f, 2290.0f, 3010.0f }, { 570.0f, 840.0f, 2410.0f },
                                         { 300.0f, 870.0f, 2240.0f } };
    constexpr float kFormantDb[5][3] = { { 0.0f, -5.0f, -12.0f }, { 0.0f, -8.0f, -10.0f }, { 0.0f, -12.0f, -12.0f },
                                         { 0.0f, -6.0f, -18.0f }, { 0.0f, -10.0f, -22.0f } };
    constexpr int kVowelStep = 16;
}

void VowelFx::formant (float place, int k, float& hz, float& db) noexcept
{
    const float at = clamp (place, 0.0f, 4.0f);
    const int a = std::min ((int) at, 3);
    const float t = at - (float) a;
    k = clampi (k, 0, 2);
    hz = std::exp (lerp (std::log (kFormantHz[a][k]), std::log (kFormantHz[a + 1][k]), t));
    db = lerp (kFormantDb[a][k], kFormantDb[a + 1][k], t);
}

void VowelFx::reset() noexcept
{
    for (auto& side : band) for (auto& b : side) b.reset();
    env = 0.0f;
    lfo = 0.0;
    stepLeft = 0;
    mix.fresh = true;
}

void VowelFx::tune (const float* v) noexcept
{
    const float move = clamp01 (v[pid::VowelDepth]) * 2.0f * sin01 ((float) lfo)
                     + clamp (v[pid::VowelFollow], -1.0f, 1.0f) * 4.0f * clamp01 (env * 4.0f);
    const float at = clamp (clamp (v[pid::VowelVowel], 0.0f, 4.0f) + move, 0.0f, 4.0f);
    const float shift = semisToRatio (clamp (v[pid::VowelShift], -12.0f, 12.0f));
    const float q = 2.0f + clamp01 (v[pid::VowelRes]) * 14.0f;
    makeup = 1.6f * std::sqrt (q);          // (a band-pass passes power in proportion to 1 / q)
    for (int k = 0; k < 3; ++k)
    {
        float hz, db;
        formant (at, k, hz, db);
        hz *= shift;
        gain[k] = dbToGain (db);
        // (state-variable band-passes: retuned like this under a fast LFO, biquads ran away)
        band[0][k].setBandpass (clamp (hz, 40.0f, sr * 0.45f), q, sr);
        band[1][k].copyCoefs (band[0][k]);
    }
}

void VowelFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const double inc = (double) clamp (v[pid::VowelRate], 0.02f, 10.0f) / (double) sr;
    const float rise = timeCoef (0.005f, sr), fall = timeCoef (0.12f, sr);
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::VowelMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const float x = std::max (std::abs (l[i]), std::abs (r[i]));
        env = x + (x > env ? rise : fall) * (env - x);
        if (--stepLeft <= 0) { tune (v); stepLeft = kVowelStep; }
        lfo += inc;
        if (lfo >= 1.0) lfo -= 1.0;

        const float m = mix.next();
        for (int c = 0; c < 2; ++c)
        {
            const float in = ch[c][i];
            float y = 0.0f;
            for (int k = 0; k < 3; ++k) y += band[c][k].tick (in) * gain[k];
            ch[c][i] = in + m * (y * makeup - in);
        }
    }
    mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Grains - up to 32 windowed grains of the last few seconds, started `time` back (give or take the
// spray), pitched, spread across the sides, fed back. Freeze stops the recording: the grains
// then play what is held.
//
// What is fed back is never louder than the loudest grain read: where the grains overlap so much
// that their sum outgrows what they read (many grains reading nearly the same place add up in
// step), the sum is taken as an average of them instead. So each pass round the loop is at most
// Feedback (90 %) of the last one, and the sound always dies away. (The sum used to be fed back
// as it is heard: DENSITY 60 and SIZE 500 ms gave a loop gain near 3, and FEEDBACK 50 % a drone
// that never stopped.)
//
// Each grain keeps the share of the overlap it was born into for its whole life. (Worked out
// afresh for every grain from the setting of the moment, SIZE turned down raised the share at
// once while the long grains already playing went on, 10 to 12 dB louder for some 300 ms.)
//
// Freeze holds what the line has taken in, so it waits until the line holds as much of the sound
// as the grains reach back over: it records on, frozen or not, until that much has gone in
// without a pause. (It used to stop at once, and after any reset, the line forgotten, a sound
// saved with FREEZE on played silence for good.)
//
// A line that filled while it was frozen (after a reset: a sound saved with FREEZE on, reopened
// or bounced) holds the first of the sound, which with a slow attack is the quiet foot of the
// note, 13 to 33 dB under what the player had frozen. So for a second after it has filled, a
// sound more than 1 dB louder than anything in it is taken in as well, as the first was, and the
// second starts again: the line ends up holding the sound as it was when it stopped growing.
// Frozen by hand while the sound plays, the line is held as it is.
// ---------------------------------------------------------------------------------------------
double GrainsFx::timeSeconds (const float* v, double bpm) noexcept
{
    double seconds = v[pid::GrainSync] > 0.5f
                       ? divisionBeats (whole (v[pid::GrainDiv], 0, kNumDivisions - 1)) * 60.0 / std::max (bpm, 1.0)
                       : (double) clamp (v[pid::GrainTime], 10.0f, 2000.0f) * 0.001;
    while (seconds > 2.0) seconds *= 0.5;
    return seconds;
}

void GrainsFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * kSeconds) + 16);
    reset();
}

void GrainsFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    for (auto& g : grains) g.live = false;
    last[0] = last[1] = 0.0f;
    untilNext = 0.0;
    heard = coming = comingPeak = 0.0f;
    heardFor = rising = 0;
    held = false;
    rng.seed (0x6A41u);
    mix.fresh = true;
}

void GrainsFx::process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept
{
    const float back = (float) timeSeconds (v, context.bpm) * sr;
    const int length = std::max (16, (int) (clamp (v[pid::GrainSize], 10.0f, 500.0f) * 0.001f * sr));
    const float density = clamp (v[pid::GrainDensity], 1.0f, 60.0f);
    const double step = (double) semisToRatio (clamp (v[pid::GrainPitch], -24.0f, 24.0f));
    const float spray = clamp01 (v[pid::GrainSpray]);
    const float fb = clamp (v[pid::GrainFb], 0.0f, 0.9f);
    const bool freeze = v[pid::GrainFreeze] > 0.5f;
    const float overlap = density * (float) length / sr;
    const float norm = 1.0f / std::sqrt (std::max (1.0f, overlap * 0.5f));
    const double cap = (double) line[0].capacity() - 4.0;
    const double gap = (double) sr / (double) density;
    // (frozen, a grain reads from where it starts towards the newest sample)
    const int needed = (int) std::min (std::max ((double) back, (double) length * step) + 2.0, cap);
    const float heardFall = timeCoef (0.05f, sr);
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::GrainMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const bool recording = ! freeze || ! held;
        coming = std::max ({ std::abs (l[i]), std::abs (r[i]), coming * heardFall });
        if (recording)
        {
            float loudest = 0.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float w = ch[c][i] + fb * fastTanh (last[c]);
                line[c].write (w);
                loudest = std::max (loudest, std::abs (w));
            }
            heard = std::max (loudest, heard * heardFall);
            heardFor = heard > 1.0e-4f ? std::min (heardFor + 1, (int) cap) : 0;
            comingPeak = heardFor > 0 ? std::max (comingPeak, coming) : 0.0f;
            held = heardFor >= needed;
            rising = freeze && held ? (int) sr : 0;
        }
        else if (rising > 0)
        {
            if (coming > 1.122f * comingPeak) { held = false; heardFor = 0; comingPeak = 0.0f; }
            else                              --rising;
        }

        untilNext -= 1.0;
        if (untilNext <= 0.0)
        {
            untilNext += gap * (1.0 + 0.5 * (double) (spray * rng.bi()));
            for (auto& g : grains)
            {
                if (g.live) continue;
                const double start = (double) back * (1.0 - 0.9 * (double) (spray * rng.uni()));
                // the grain must not run past the newest sample (pitched up) or the oldest (down)
                const double reach = (double) length * (step - (recording ? 1.0 : 0.0));
                g.back = clamp ((float) start, (float) std::max (2.0, reach + 2.0), (float) std::max (2.0, cap + std::min (0.0, reach)));
                g.age = 0;
                g.length = length;
                g.norm = norm;
                panGains (spray * rng.bi(), g.gl, g.gr);
                g.gl *= 0.70710678f; g.gr *= 0.70710678f;
                g.live = true;
                break;
            }
        }

        float out[2] = { 0.0f, 0.0f }, weight[2] = { 0.0f, 0.0f };
        for (auto& g : grains)
        {
            if (! g.live) continue;
            const float s = sin01 (0.5f * (float) g.age / (float) g.length);       // sin (pi t)
            const float w = s * s;
            const float d = (float) clamp ((float) g.back, 2.0f, (float) cap);
            out[0] += line[0].readCubic (d) * w * g.gl * g.norm;
            out[1] += line[1].readCubic (d) * w * g.gr * g.norm;
            weight[0] += w * g.gl * g.norm;
            weight[1] += w * g.gr * g.norm;
            g.back += (recording ? 1.0 : 0.0) - step;
            if (++g.age >= g.length) g.live = false;
        }

        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c)
        {
            // fed back: the sum as heard, or the grains' average where that is quieter (see above;
            // both already carry each grain's share)
            last[c] = out[c] * (weight[c] > 1.0f ? 1.0f / weight[c] : 1.0f);
            ch[c][i] = ch[c][i] * dry + out[c] * wet;
        }
    }
    mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Stutter - time is cut into segments of `repeats` slices. At the start of each segment a coin
// (weighted by Chance, and the same each time the song passes there) decides whether it
// stutters: then the first slice plays and is repeated for the rest of the segment, each repeat
// quieter (Decay) and lower (Drop). Locked to the song position, or to its own clock when the
// song is not playing.
// ---------------------------------------------------------------------------------------------
double StutterFx::sliceBeats (const float* v, double bpm) noexcept
{
    const int repeats = whole (v[pid::StutRepeats], 2, 16);
    double beats = divisionBeats (whole (v[pid::StutDiv], 0, kNumDivisions - 1));
    const double maxBeats = (double) kSeconds * 0.95 * std::max (bpm, 1.0) / 60.0;
    while (beats * (double) (repeats - 1) > maxBeats) beats *= 0.5;
    return beats;
}

void StutterFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * kSeconds) + 16);
    reset();
}

void StutterFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    ownBeats = 0.0;
    segment = INT64_MIN;
    stuttering = false;
    mix.fresh = true;
}

void StutterFx::process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept
{
    const int repeats = whole (v[pid::StutRepeats], 2, 16);
    const double slice = sliceBeats (v, context.bpm);
    const double segBeats = slice * (double) repeats;
    const BeatClock clock (context, ownBeats, sr);
    const double samplesPerBeat = 1.0 / clock.perSample;
    const double sliceSamples = slice * samplesPerBeat;
    const double fade = std::min (0.002 * (double) sr, sliceSamples * 0.25);
    const float chance = clamp01 (v[pid::StutChance]);
    const float decay = 1.0f - 0.75f * clamp01 (v[pid::StutDecay]);
    const float drop = clamp01 (v[pid::StutPitch]);
    const double cap = (double) line[0].capacity() - 4.0;
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::StutMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const double beat = clock.at (i);
        const double segPos = beat / segBeats;
        const int64_t seg = (int64_t) std::floor (segPos);
        if (seg != segment)
        {
            segment = seg;
            // a hash of the segment's number: the same segment of a song decides the same way
            uint64_t h = (uint64_t) seg * 0x9E3779B97F4A7C15ull;
            h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29;
            stuttering = (float) (h >> 40) * (1.0f / 16777216.0f) < chance;
        }

        for (int c = 0; c < 2; ++c) line[c].write (ch[c][i]);
        const float m = mix.next();

        const double inSeg = (segPos - (double) seg) * segBeats;          // beats into the segment
        const int j = std::min ((int) (inSeg / slice), repeats - 1);       // which slice
        if (! stuttering || j == 0 || m <= 0.0f) continue;

        const double u = (inSeg - (double) j * slice) * samplesPerBeat;  // samples into the slice
        const double rate = (double) std::exp2 (-drop * (float) j / (float) (repeats - 1));
        const double backBy = std::min ((double) j * sliceSamples + u * (1.0 - rate), cap);
        // the repeats take over from the music over `fade`, and give it back over `fade` at the
        // segment's end; between repeats each dips to silence over half that
        const double intoRepeats = (inSeg - slice) * samplesPerBeat, toEnd = (segBeats - inSeg) * samplesPerBeat;
        const float outer = clamp ((float) (std::min (intoRepeats, toEnd) / fade), 0.0f, 1.0f);
        const float inner = clamp ((float) (std::min (u, sliceSamples - u) / (0.5 * fade)), 0.0f, 1.0f);
        const float g = std::pow (decay, (float) (j - 1)) * inner;
        const float r0 = m * outer;
        for (int c = 0; c < 2; ++c)
        {
            const float y = line[c].readCubic ((float) std::max (2.0, backBy)) * g;
            ch[c][i] += r0 * (y - ch[c][i]);
        }
    }
    mix.end (ramp, n);
    ownBeats = clock.at (n);            // (stopped, the song's time runs on from where it was)
}

// ---------------------------------------------------------------------------------------------
// Resonator - four tuned, damped strings (a delay with a low-pass in its loop) that the sound
// rings through: on the latest key held, or on a fixed note, in a chord.
//
// A string is tuned by how far back its delay line is read (see readBack). As every comb also
// rings at 0 Hz, and lifts all that lies far below its note, what goes into a string is first
// rid of what lies three octaves and more below it (two DC blockers there, outside the loop).
// There used to be one DC blocker, at 6 Hz, inside each loop: its lead had the low strings sharp
// (+48 cents at note 24; the low-pass's delay was also taken at 0 Hz, which had the high strings
// sharp at BRIGHT 0 %, over +100 cents at note 96), and it did not stop the ring at 0 Hz but
// moved it up: with chord Octave on note 69, the string on note 93 also rang at 40 Hz, as loud
// as the strings on their notes (a sine there came out 16 dB up; now 16 dB down).
//
// Following the keys, every new key retunes the strings while they ring, and a ringing line read
// at a moving place is left with a mean that is not zero, which the loop then holds for as long
// as DECAY (at the defaults an offset 6 dB under the sound itself, at DECAY 10 s nearly full
// scale, and nothing after the rack takes it out). So the strings' sum goes through a high-pass
// on its way out, outside the loops, where it changes neither their tuning nor how long they
// ring: two poles at 20 Hz, or an octave under the lowest string where that is lower, so that no
// string's own note loses more than a quarter of a decibel.
// ---------------------------------------------------------------------------------------------
namespace
{
    // How far back a string's line is read (behind the newest sample: the line delays by one
    // more) for its resonance to peak `period` samples apart. In the loop are the line, the
    // low-pass (1 - p) / (1 - p z^-1) and `gain`. The low-pass delays the note by an amount that
    // depends on the note, so it is taken at the string's own frequency. And as the loop loses
    // more above the note than below it, the peak lies a little below the frequency at which the
    // loop comes round in phase (up to 20 cents, at BRIGHT 0 % and note 96): the phase is set
    // where the peak falls on the note instead.
    double readBack (double period, double p, double gain) noexcept
    {
        const double w = 2.0 * kPi / period, sw = std::sin (w), cw = std::cos (w);
        const double s2 = 4.0 * std::sin (0.5 * w) * std::sin (0.5 * w);               // 2 - 2 cos w
        const double q = (1.0 - p) * (1.0 - p) + p * s2;                                 // |1 - p e^-jw|^2
        const double lag = std::atan2 (p * sw, (1.0 - p) + 0.5 * p * s2) / w;           // the low-pass's delay at w, in samples
        // the loop's gain at w; how fast its log changes with w; how fast its phase does (the
        // loop's delay, negated)
        const double m = gain * (1.0 - p) / std::sqrt (q);
        const double slope = -p * sw / q;
        const double turn = -(period - lag + (p * cw - p * p) / q);
        // 1 / |1 - loop| peaks where slope (cos phase - m) = turn sin phase
        double phase = 0.0;
        for (int i = 0; i < 3; ++i)
            phase -= (slope * (std::cos (phase) - m) - turn * std::sin (phase)) / (-slope * std::sin (phase) - turn * std::cos (phase));
        const double back = period - 1.0 - lag - phase / w;
        return std::isfinite (back) ? back : period - 1.0;
    }

    constexpr float kChord[ResoChord::Count][ResonatorFx::kStrings] = {
        { -0.09f, -0.03f, 0.03f, 0.09f }, { 0.0f, 12.0f, 24.0f, -12.0f }, { 0.0f, 7.0f, 12.0f, 19.0f },
        { 0.0f, 4.0f, 7.0f, 12.0f },      { 0.0f, 3.0f, 7.0f, 12.0f },     { 0.0f, 5.0f, 7.0f, 12.0f } };
    constexpr float kStringPan[ResonatorFx::kStrings] = { -0.5f, 0.5f, -0.25f, 0.25f };
}

void ResonatorFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr / midiToHz (11.0f)) + 8);
    reset();
}

void ResonatorFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    for (auto& s : lp) s = 0.0f;
    for (auto& s : low) s[0] = s[1] = 0.0f;
    for (auto& t : tunedFor) std::fill (t, t + 3, 0.0f);
    for (auto& h : outHigh) h.reset();
    outHighAt = 0.0f;
    root = -1.0f;
    fresh = true;
    mix.fresh = true;
}

void ResonatorFx::process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept
{
    const bool keys = whole (v[pid::ResoFollow], 0, 1) == ResoFollow::Keys;
    // following the keys, the strings stay on the last one until another is played (on the
    // Note setting before the first)
    if (keys && context.numHeld > 0 && std::isfinite (context.heldPitch[0])) root = context.heldPitch[0];
    else if (! keys || root < 0.0f) root = (float) whole (v[pid::ResoNote], 24, 96);
    root = clamp (root, 12.0f, 108.0f);

    const int chord = whole (v[pid::ResoChord], 0, ResoChord::Count - 1);
    const float decay = clamp (v[pid::ResoDecay], 0.05f, 10.0f);
    const float bright = clamp01 (v[pid::ResoBright]);
    const float lpCoef = 0.15f + 0.85f * bright * bright;
    const float glide = onePoleCoef (40.0f, sr);
    const float longest = (float) line[0].capacity() - 4.0f;
    float target[kStrings], lowCoef[kStrings], gl[kStrings], gr[kStrings];
    for (int k = 0; k < kStrings; ++k)
    {
        const float note = clamp (root + kChord[chord][k], 11.0f, 127.0f);
        target[k] = clamp (sr / midiToHz (note), 3.0f, longest);
        lowCoef[k] = onePoleCoef (0.125f * sr / target[k], sr);         // (three octaves below the string)
        // (worked out again only when something it depends on has moved)
        const float key[3] = { target[k], lpCoef, decay };
        if (! std::equal (key, key + 3, tunedFor[k]))
        {
            const double gain = std::exp2 (-9.9657843 * (double) target[k] / ((double) decay * (double) sr));
            readTo[k] = clamp ((float) readBack (target[k], 1.0 - (double) lpCoef, gain), 2.0f, longest);
            std::copy (key, key + 3, tunedFor[k]);
        }
        panGains (kStringPan[k], gl[k], gr[k]);
    }
    if (fresh)
    {
        std::copy (target, target + kStrings, period);
        std::copy (readTo, readTo + kStrings, readAt);
        fresh = false;
    }
    const float outHighWanted = std::min (20.0f, 0.5f * sr / *std::max_element (target, target + kStrings));
    if (outHighWanted != outHighAt)
    {
        for (auto& h : outHigh) h.butterworth (outHighWanted, sr, true);
        outHighAt = outHighWanted;
    }
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::ResoMix]), ramp, n);

    for (int i = 0; i < n; ++i)
    {
        const float in = 0.05f * (l[i] + r[i]);
        float out[2] = { 0.0f, 0.0f };
        for (int k = 0; k < kStrings; ++k)
        {
            period[k] += (target[k] - period[k]) * glide;
            readAt[k] += (readTo[k] - readAt[k]) * glide;
            const float g = std::exp2 (-9.9657843f * period[k] / (decay * sr));      // 10^(-3 P / (decay sr))
            const float back = line[k].readCubic (readAt[k]);
            lp[k] += (back - lp[k]) * lpCoef;
            low[k][0] += (in - low[k][0]) * lowCoef[k];
            low[k][1] += (in - low[k][0] - low[k][1]) * lowCoef[k];
            const float y = in - low[k][0] - low[k][1] + g * lp[k];
            line[k].write (y);
            out[0] += y * gl[k];
            out[1] += y * gr[k];
        }
        const float m = mix.next();
        for (int c = 0; c < 2; ++c) ch[c][i] += m * ((float) outHigh[c].tick (out[c]) - ch[c][i]);
    }
    mix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Spectral - each frame's magnitudes are blurred into the last (or held: Freeze), tilted about
// 1 kHz, and moved up or down (each bin to its new place, its phase running at its new speed).
// Unmoved and unfrozen, each bin keeps the phase it came with, so a frame comes back as it went.
// (Both sides go through one FFT each way, and a bin that keeps its phase is scaled to its new size,
// not rebuilt from cos and sin. With an FFT per side each way, and cos, sin, a pow and atan2 twice
// per bin, Pad / Glacier took more than twice what Granular Voices does on Linux, where the maths
// library's calls cost more.)
//
// Freeze holds a frame worth holding: one whose window, and the one before it (whose phases give
// the bins' frequencies), were full of sound. Until there is one, frozen or not, each frame is taken
// as it comes. (It used to hold the first frame after a reset, mostly silence, or a quiet frame
// with every bin mistuned: a sound saved with FREEZE on played silence for good.)
//
// A frame taken while frozen (after a reset: a sound saved with FREEZE on, reopened or bounced) is
// the first that was full of sound, which with a slow attack is the quiet foot of the note, 22 to
// 42 dB under what the player had frozen. So for a second after it was taken, a full frame more
// than 1 dB louder (both sides together) takes its place, and the second starts again: what is
// held in the end is the sound as it was when it stopped growing. Frozen by hand while the sound
// plays, the frame then held stays.
// ---------------------------------------------------------------------------------------------
void SpectralFx::prepare (float sampleRate)
{
    sr = sampleRate;
    window.resize (kSize);
    for (int i = 0; i < kSize; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (kTwoPiF * (float) i / (float) kSize);
    for (int c = 0; c < 2; ++c)
    {
        in[c].assign (kSize, 0.0f);
        out[c].assign (kSize, 0.0f);
        mag[c].assign (kBins, 0.0f);
        freq[c].assign (kBins, 0.0f);
        lastPhase[c].assign (kBins, 0.0f);
        synthPhase[c].assign (kBins, 0.0f);
        bins[c].assign (kBins, {});
    }
    newMag.assign (kBins, 0.0f);
    newFreq.assign (kBins, 0.0f);
    tiltGain.assign (kBins, 1.0f);
    gainBinHz = 0.0f;
    unit.assign (kBins, {});
    buf.assign (kSize, {});

    // the FFT's twiddles, e^(-2 pi i j / N), worked out in double, and its bit-reversed order
    twiddle.resize (kSize / 2);
    for (int j = 0; j < kSize / 2; ++j)
        twiddle[(size_t) j] = { (float) std::cos (kTwoPi * j / kSize), (float) -std::sin (kTwoPi * j / kSize) };
    reversed.resize (kSize);
    int bits = 0;
    while ((1 << bits) < kSize) ++bits;
    for (int i = 0; i < kSize; ++i)
    {
        int r = 0;
        for (int b = 0; b < bits; ++b) if ((i >> b) & 1) r |= 1 << (bits - 1 - b);
        reversed[(size_t) i] = r;
    }
    reset();
}

void SpectralFx::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        std::fill (in[c].begin(), in[c].end(), 0.0f);
        std::fill (out[c].begin(), out[c].end(), 0.0f);
        std::fill (mag[c].begin(), mag[c].end(), 0.0f);
        // (and the phases: after a reset the same input must come out the same, SHIFT or FREEZE on)
        std::fill (freq[c].begin(), freq[c].end(), 0.0f);
        std::fill (lastPhase[c].begin(), lastPhase[c].end(), 0.0f);
        std::fill (synthPhase[c].begin(), synthPhase[c].end(), 0.0f);
        fresh[c] = true;
        heardFor[c] = 0;
        held[c] = false;
        rising[c] = 0;
    }
    heldLevel = 0.0;
    fill = pos = 0;
    mix.fresh = true;
}

// A radix-2 FFT of `buf`, in place, not scaled (forward: e^-i, as cno::fft). The twiddles come from
// the table, and the first two passes, whose twiddles are 1 and -i (+i going back), multiply nothing.
void SpectralFx::transform (bool inverse) noexcept
{
    std::complex<float>* a = buf.data();
    for (int i = 0; i < kSize; ++i)
    {
        const int j = reversed[(size_t) i];
        if (i < j) std::swap (a[i], a[j]);
    }
    for (int i = 0; i < kSize; i += 2)
    {
        const std::complex<float> u = a[i], w = a[i + 1];
        a[i] = u + w;
        a[i + 1] = u - w;
    }
    for (int i = 0; i < kSize; i += 4)
    {
        const std::complex<float> u0 = a[i], v0 = a[i + 2], u1 = a[i + 1], x = a[i + 3];
        const std::complex<float> v1 = inverse ? std::complex<float> (-x.imag(), x.real()) : std::complex<float> (x.imag(), -x.real());
        a[i] = u0 + v0;
        a[i + 2] = u0 - v0;
        a[i + 1] = u1 + v1;
        a[i + 3] = u1 - v1;
    }
    const float sign = inverse ? -1.0f : 1.0f;
    for (int len = 8; len <= kSize; len <<= 1)
    {
        const int half = len >> 1, step = kSize / len;
        for (int i = 0; i < kSize; i += len)
            for (int j = 0; j < half; ++j)
            {
                const std::complex<float> w = twiddle[(size_t) (j * step)];
                const float wr = w.real(), wi = sign * w.imag();
                const std::complex<float> p = a[i + j], q = a[i + j + half];
                const float xr = q.real() * wr - q.imag() * wi, xi = q.real() * wi + q.imag() * wr;
                a[i + j] = { p.real() + xr, p.imag() + xi };
                a[i + j + half] = { p.real() - xr, p.imag() - xi };
            }
    }
}

void SpectralFx::analyse() noexcept
{
    // the last kSize inputs of each side, oldest first (the oldest sits where the next one goes),
    // left as the real part and right as the imaginary, through one FFT
    for (int k = 0; k < kSize; ++k)
    {
        const size_t at = (size_t) ((pos + k) & (kSize - 1));
        buf[(size_t) k] = { in[0][at] * window[(size_t) k], in[1][at] * window[(size_t) k] };
    }
    transform (false);

    // and apart again: left = (Z[k] + conj Z[N-k]) / 2, right = (Z[k] - conj Z[N-k]) / 2i
    for (int k = 0; k < kBins; ++k)
    {
        const std::complex<float> z = buf[(size_t) k], y = buf[(size_t) ((kSize - k) & (kSize - 1))];
        bins[0][(size_t) k] = { 0.5f * (z.real() + y.real()), 0.5f * (z.imag() - y.imag()) };
        bins[1][(size_t) k] = { 0.5f * (z.imag() + y.imag()), 0.5f * (y.real() - z.real()) };
    }
}

bool SpectralFx::frame (int c, const float* v, bool louder) noexcept
{
    std::complex<float>* z = bins[c].data();
    const bool freeze = v[pid::SpecFreeze] > 0.5f;
    const float blur = 0.97f * std::sqrt (clamp01 (v[pid::SpecBlur]));
    const float tilt = clamp (v[pid::SpecTilt], -1.0f, 1.0f);
    const float ratio = semisToRatio (clamp (v[pid::SpecShift], -12.0f, 12.0f));
    const bool moved = std::abs (ratio - 1.0f) > 1.0e-4f;
    const bool keepPhase = ! moved && ! freeze;
    const float expect = kTwoPiF * (float) kHop / (float) kSize;     // a bin's turn per hop, per bin
    const float binHz = sr / (float) kSize;

    // analysis: each bin's magnitude and true frequency (in radians per hop); kept, its phase as it came
    for (int k = 0; k < kBins; ++k)
    {
        const std::complex<float> b = z[k];
        const double re = b.real(), im = b.imag(), m = std::sqrt (re * re + im * im);   // (in double: a bin too small to square in float)
        const float ph = std::arg (b);
        float dev = ph - lastPhase[c][(size_t) k] - expect * (float) k;
        dev -= kTwoPiF * std::round (dev / kTwoPiF);
        lastPhase[c][(size_t) k] = ph;
        newMag[(size_t) k] = (float) m;
        newFreq[(size_t) k] = expect * (float) k + dev;
        if (keepPhase)
        {
            synthPhase[c][(size_t) k] = ph;
            unit[(size_t) k] = m > 0.0 ? std::complex<float> ((float) (re / m), (float) (im / m)) : std::complex<float> (1.0f, 0.0f);
        }
    }

    // whether the newest hop held anything, and so whether the window, and the one before, are full of it
    double hop = 0.0;
    for (int k = 0; k < kHop; ++k)
    {
        const float x = in[c][(size_t) ((pos - kHop + k) & (kSize - 1))];
        hop += (double) x * (double) x;
    }
    heardFor[c] = hop > 1.0e-9 * kHop ? std::min (heardFor[c] + 1, 64) : 0;
    const bool full = heardFor[c] > kSize / kHop;
    bool taken = false;

    if (! freeze || ! held[c] || (louder && full))
    {
        const bool asItComes = fresh[c] || freeze;      // (frozen and waiting: each frame whole, not blurred into silence)
        for (int k = 0; k < kBins; ++k)
        {
            float& m = mag[c][(size_t) k];
            m = asItComes ? newMag[(size_t) k] : newMag[(size_t) k] + blur * (m - newMag[(size_t) k]);
            freq[c][(size_t) k] = newFreq[(size_t) k];
        }
        held[c] = full;
        taken = freeze && full;
    }

    // the tilt's gain for each bin, worked out again only when TILT (or the rate) has changed
    if (tilt != 0.0f && (tilt != gainTilt || binHz != gainBinHz))
    {
        for (int to = 0; to < kBins; ++to)
            tiltGain[(size_t) to] = std::pow (std::max ((float) to * binHz, 20.0f) / 1000.0f, tilt);
        gainTilt = tilt;
        gainBinHz = binHz;
    }

    // synthesis: tilt, move, and give each bin its phase
    std::fill (newMag.begin(), newMag.end(), 0.0f);
    std::fill (newFreq.begin(), newFreq.end(), 0.0f);
    for (int k = 0; k < kBins; ++k)
    {
        const int to = moved ? (int) std::lround ((float) k * ratio) : k;
        if (to < 0 || to >= kBins) continue;
        const float g = tilt == 0.0f ? 1.0f : tiltGain[(size_t) to];
        newMag[(size_t) to] += mag[c][(size_t) k] * g;
        newFreq[(size_t) to] = freq[c][(size_t) k] * (moved ? ratio : 1.0f);
    }
    if (keepPhase)
        for (int k = 0; k < kBins; ++k) z[k] = newMag[(size_t) k] * unit[(size_t) k];
    else
        for (int k = 0; k < kBins; ++k)
        {
            float& ph = synthPhase[c][(size_t) k];
            ph += newFreq[(size_t) k];
            ph -= kTwoPiF * std::floor (ph / kTwoPiF);
            z[k] = std::polar (newMag[(size_t) k], ph);
        }
    z[0] = { z[0].real(), 0.0f };
    z[kBins - 1] = { z[kBins - 1].real(), 0.0f };
    fresh[c] = false;
    return taken;
}

void SpectralFx::synthesise() noexcept
{
    // both sides back through one inverse FFT: X = left + i right, each side's bins above the
    // middle the mirror (the conjugate) of those below, so left comes back as the real part
    for (int k = 0; k < kBins; ++k)
    {
        const std::complex<float> l = bins[0][(size_t) k], r = bins[1][(size_t) k];
        buf[(size_t) k] = { l.real() - r.imag(), l.imag() + r.real() };
        if (k > 0 && k < kSize / 2) buf[(size_t) (kSize - k)] = { l.real() + r.imag(), r.real() - l.imag() };
    }
    transform (true);

    // overlap-add: four windows (Hann on both sides) sum to 1.5, so each frame is scaled by 2/3
    const float scale = (2.0f / 3.0f) / (float) kSize;
    for (int k = 0; k < kSize; ++k)
    {
        const size_t at = (size_t) ((pos + k) & (kSize - 1));
        out[0][at] += buf[(size_t) k].real() * window[(size_t) k] * scale;
        out[1][at] += buf[(size_t) k].imag() * window[(size_t) k] * scale;
    }
}

void SpectralFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    float* ch[2] = { l, r };
    mix.begin (clamp01 (v[pid::SpecMix]), ramp, n);
    for (int i = 0; i < n; ++i)
    {
        float y[2];
        for (int c = 0; c < 2; ++c)
        {
            in[c][(size_t) pos] = ch[c][i];
            y[c] = out[c][(size_t) pos];
            out[c][(size_t) pos] = 0.0f;
        }
        pos = (pos + 1) & (kSize - 1);
        if (++fill >= kHop)
        {
            fill = 0;
            // Frozen, with no frame held yet or one taken within the last second: how loud the two
            // windows are now, and whether that is more than 1 dB over the frame held (see above).
            const bool freeze = v[pid::SpecFreeze] > 0.5f;
            double level = 0.0;
            if (freeze && (rising[0] > 0 || rising[1] > 0 || ! held[0] || ! held[1]))
                for (int c = 0; c < 2; ++c)
                    for (int k = 0; k < kSize; ++k)                 // (through the window, as the frame takes them)
                    {
                        const double x = (double) in[c][(size_t) ((pos + k) & (kSize - 1))] * (double) window[(size_t) k];
                        level += x * x;
                    }
            const bool louder = level > 1.2589 * heldLevel;
            bool taken = false;
            analyse();
            for (int c = 0; c < 2; ++c)
            {
                const bool took = frame (c, v, louder && rising[c] > 0);
                if (! freeze)            rising[c] = 0;
                else if (took)           { rising[c] = (int) (sr / (float) kHop); taken = true; }
                else if (rising[c] > 0)  --rising[c];
            }
            synthesise();
            if (taken) heldLevel = level;
        }
        float dry, wet;
        blend (mix.next(), dry, wet);
        for (int c = 0; c < 2; ++c) ch[c][i] = ch[c][i] * dry + y[c] * wet;
    }
    mix.end (ramp, n);
}

} // namespace cno
