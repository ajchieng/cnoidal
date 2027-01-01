// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - effects rack implementation.
#include "Effects.h"

namespace cno
{

namespace
{
    // sin (2 pi p) for p in [0, 1). Parabolic approximation, error below 0.1 %.
    inline float sin01 (float p) noexcept
    {
        const float t = 2.0f * p - 1.0f;
        const float y = 4.0f * t * (1.0f - std::abs (t));
        return -(0.225f * (y * std::abs (y) - y) + y);
    }

    inline float wrap01 (float p) noexcept { return p - std::floor (p); }

    // One-pole low-pass coefficient for a corner frequency.
    inline float onePoleCoef (float freq, float sr) noexcept
    {
        return 1.0f - std::exp (-kTwoPiF * clamp (freq, 1.0f, sr * 0.49f) / sr);
    }

    // Per-sample multiplier that decays by 1/e in `seconds`.
    inline float timeCoef (float seconds, float sr) noexcept
    {
        return std::exp (-1.0f / (std::max (seconds, 1.0e-5f) * sr));
    }

    inline void equalPowerMix (float mix, float& dry, float& wet) noexcept
    {
        const float a = clamp01 (mix) * (kPiF * 0.5f);
        dry = std::cos (a);
        wet = std::sin (a);
    }
}

// ---------------------------------------------------------------------------------------------
// Biquad (RBJ cookbook)
// ---------------------------------------------------------------------------------------------
void Biquad::setLowpass (float freq, float q, float sr) noexcept
{
    const float w = kTwoPiF * clamp (freq, 10.0f, sr * 0.49f) / sr;
    const float cs = std::cos (w), alpha = std::sin (w) / (2.0f * q);
    const float a0 = 1.0f / (1.0f + alpha);
    b0 = (1.0f - cs) * 0.5f * a0; b1 = (1.0f - cs) * a0; b2 = b0;
    a1 = -2.0f * cs * a0; a2 = (1.0f - alpha) * a0;
}

void Biquad::setHighpass (float freq, float q, float sr) noexcept
{
    const float w = kTwoPiF * clamp (freq, 10.0f, sr * 0.49f) / sr;
    const float cs = std::cos (w), alpha = std::sin (w) / (2.0f * q);
    const float a0 = 1.0f / (1.0f + alpha);
    b0 = (1.0f + cs) * 0.5f * a0; b1 = -(1.0f + cs) * a0; b2 = b0;
    a1 = -2.0f * cs * a0; a2 = (1.0f - alpha) * a0;
}

void Biquad::setPeak (float freq, float q, float gainDb, float sr) noexcept
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w = kTwoPiF * clamp (freq, 10.0f, sr * 0.49f) / sr;
    const float cs = std::cos (w), alpha = std::sin (w) / (2.0f * std::max (q, 0.05f));
    const float a0 = 1.0f / (1.0f + alpha / A);
    b0 = (1.0f + alpha * A) * a0; b1 = -2.0f * cs * a0; b2 = (1.0f - alpha * A) * a0;
    a1 = b1; a2 = (1.0f - alpha / A) * a0;
}

void Biquad::setLowShelf (float freq, float gainDb, float sr) noexcept
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w = kTwoPiF * clamp (freq, 10.0f, sr * 0.49f) / sr;
    const float cs = std::cos (w), sn = std::sin (w);
    const float beta = 2.0f * std::sqrt (A) * (sn * 0.70710678f);
    const float a0 = 1.0f / ((A + 1.0f) + (A - 1.0f) * cs + beta);
    b0 = A * ((A + 1.0f) - (A - 1.0f) * cs + beta) * a0;
    b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cs) * a0;
    b2 = A * ((A + 1.0f) - (A - 1.0f) * cs - beta) * a0;
    a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cs) * a0;
    a2 = ((A + 1.0f) + (A - 1.0f) * cs - beta) * a0;
}

void Biquad::setHighShelf (float freq, float gainDb, float sr) noexcept
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w = kTwoPiF * clamp (freq, 10.0f, sr * 0.49f) / sr;
    const float cs = std::cos (w), sn = std::sin (w);
    const float beta = 2.0f * std::sqrt (A) * (sn * 0.70710678f);
    const float a0 = 1.0f / ((A + 1.0f) - (A - 1.0f) * cs + beta);
    b0 = A * ((A + 1.0f) + (A - 1.0f) * cs + beta) * a0;
    b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cs) * a0;
    b2 = A * ((A + 1.0f) + (A - 1.0f) * cs - beta) * a0;
    a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cs) * a0;
    a2 = ((A + 1.0f) - (A - 1.0f) * cs - beta) * a0;
}

// ---------------------------------------------------------------------------------------------
// State-variable filter (trapezoidal). Each response is the bilinear transform of the cookbook's
// analogue one, warped at the same frequency, so it matches the Biquad above; the shelves have
// its slope of 1, a q of 1 / sqrt 2.
// ---------------------------------------------------------------------------------------------
namespace
{
    double warped (float freq, float sr) noexcept { return std::tan (kPi * (double) clamp (freq, 10.0f, sr * 0.49f) / (double) sr); }
    constexpr double kShelfK = 1.41421356237309505;
}

void Svf::tune (double g, double damping) noexcept
{
    damp (damping);
    a1 = 1.0 / (1.0 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

void Svf::setBandpass (float freq, float q, float sr) noexcept
{
    const double damping = 1.0 / std::max ((double) q, 0.05);
    tune (warped (freq, sr), damping);
    m0 = 0.0; m1 = damping; m2 = 0.0;
}

void Svf::setPeak (float freq, float q, float gainDb, float sr) noexcept
{
    const double A = std::pow (10.0, (double) gainDb / 40.0);
    const double damping = 1.0 / (std::max ((double) q, 0.05) * A);
    tune (warped (freq, sr), damping);
    m0 = 1.0; m1 = damping * (A * A - 1.0); m2 = 0.0;
}

void Svf::setLowShelf (float freq, float gainDb, float sr) noexcept
{
    const double A = std::pow (10.0, (double) gainDb / 40.0);
    tune (warped (freq, sr) / std::sqrt (A), kShelfK);
    m0 = 1.0; m1 = kShelfK * (A - 1.0); m2 = A * A - 1.0;
}

void Svf::setHighShelf (float freq, float gainDb, float sr) noexcept
{
    const double A = std::pow (10.0, (double) gainDb / 40.0);
    tune (warped (freq, sr) * std::sqrt (A), kShelfK);
    m0 = A * A; m1 = kShelfK * (1.0 - A) * A; m2 = 1.0 - A * A;
}

// ---------------------------------------------------------------------------------------------
// Distortion - nine shapers. The analogue-style ones run 2x oversampled; the dry signal is mixed
// in at the oversampled rate so dry and wet stay phase-aligned at any mix setting.
// ---------------------------------------------------------------------------------------------
void DistortionFx::prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }

void DistortionFx::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        up[c].reset(); down[c].reset();
        tone[c] = dcX[c] = dcY[c] = hold[c] = 0.0f;
    }
    holdPhase = 1.0f;
    fresh = true;
}

void DistortionFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const int   type  = clampi ((int) std::lround (v[pid::DistType]), 0, DistType::Count - 1);
    const float drive = clamp01 (v[pid::DistDrive]);
    const float mix   = clamp01 (v[pid::DistMix]);
    const float toneP = clamp01 (v[pid::DistTone]);
    const bool  oversampled = type != DistType::Bitcrush && type != DistType::Downsample;
    const float rate = oversampled ? sr * 2.0f : sr;
    const int   m = oversampled ? n * 2 : n;

    static const float compExp[DistType::Count] = { 0.45f, 0.45f, 0.45f, 0.45f, 0.25f, 0.25f, 0.1f, 0.0f, 0.0f };
    static const float trim[DistType::Count]    = { 1.0f, 1.0f, 1.0f, 1.0f, 0.7f, 0.7f, 1.0f, 1.0f, 1.0f };
    const float pre = dbToGain (drive * (type == DistType::Rectify ? 24.0f : 36.0f));
    const float outGain = dbToGain (v[pid::DistLevel]) * std::pow (pre, -compExp[type])
                            * lerp (1.0f, trim[type], std::min (1.0f, drive * 4.0f));
    const float toneCoef = toneP > 0.995f ? 1.0f : onePoleCoef (400.0f * std::pow (50.0f, toneP), rate);
    const float dcCoef = 1.0f - 25.0f / rate;

    if (fresh) { mixPrev = mix; gainPrev = outGain; prePrev = pre; fresh = false; }
    const float inv = 1.0f / (float) (std::max (ramp, n) * (oversampled ? 2 : 1));        // (to the end of the tick)
    const float mixStep = (mix - mixPrev) * inv, gainStep = (outGain - gainPrev) * inv, preStep = (pre - prePrev) * inv;

    const float crushQ = std::exp2 (15.0f - 13.0f * drive);                 // 16 bit .. 3 bit
    const float holdInc = std::exp2 (-7.0f * drive);                        // sample-rate reduction
    const float rect = std::min (1.0f, drive * 2.0f);

    float* ch[2] = { l, r };
    float w[kMaxChunk * 2];
    float holdPhaseEnd = holdPhase;

    for (int c = 0; c < 2; ++c)
    {
        float* x = ch[c];
        if (oversampled) { up[c].process (ch[c], os[c], n); x = os[c]; }

        float g = prePrev;
        switch (type)
        {
            case DistType::SoftClip:
                for (int i = 0; i < m; ++i) { w[i] = fastTanh (x[i] * g); g += preStep; }
                break;
            case DistType::HardClip:
                for (int i = 0; i < m; ++i) { w[i] = clamp (x[i] * g, -1.0f, 1.0f); g += preStep; }
                break;
            case DistType::Tube:
                for (int i = 0; i < m; ++i)
                {
                    const float s = x[i] * g; g += preStep;
                    w[i] = s > 0.0f ? 1.0f - std::exp (-s) : fastTanh (s);
                }
                break;
            case DistType::Tape:
                for (int i = 0; i < m; ++i)
                {
                    const float s = x[i] * g; g += preStep;
                    w[i] = s / std::sqrt (1.0f + s * s);
                }
                break;
            case DistType::Fold:
                for (int i = 0; i < m; ++i)
                {
                    float t = x[i] * g * 0.25f + 0.75f; g += preStep;
                    t -= std::floor (t);
                    w[i] = 4.0f * std::abs (t - 0.5f) - 1.0f;
                }
                break;
            case DistType::SineFold:
                for (int i = 0; i < m; ++i) { w[i] = std::sin (x[i] * g); g += preStep; }
                break;
            case DistType::Rectify:
                for (int i = 0; i < m; ++i)
                {
                    const float s = x[i] + rect * (std::abs (x[i]) - x[i]);
                    w[i] = fastTanh (s * g); g += preStep;
                }
                break;
            case DistType::Bitcrush:
                for (int i = 0; i < m; ++i) w[i] = std::floor (x[i] * crushQ + 0.5f) / crushQ;
                break;
            default: // Downsample
            {
                float ph = holdPhase, h = hold[c];
                for (int i = 0; i < m; ++i)
                {
                    ph += holdInc;
                    if (ph >= 1.0f) { ph -= 1.0f; h = x[i]; }
                    w[i] = h;
                }
                hold[c] = h;
                holdPhaseEnd = ph;
                break;
            }
        }

        float mx = mixPrev, og = gainPrev, tn = tone[c], x1 = dcX[c], y1 = dcY[c];
        for (int i = 0; i < m; ++i)
        {
            tn += toneCoef * (w[i] - tn);
            const float d = tn - x1 + dcCoef * y1;
            x1 = tn; y1 = d;
            x[i] += mx * (d * og - x[i]);
            mx += mixStep; og += gainStep;
        }
        tone[c] = tn; dcX[c] = x1; dcY[c] = y1;

        if (oversampled) down[c].process (os[c], ch[c], n);
    }

    holdPhase = holdPhaseEnd;
    if (ramp > n)       // part of the way
    {
        mixPrev += mixStep * (float) m; gainPrev += gainStep * (float) m; prePrev += preStep * (float) m;
    }
    else
    {
        mixPrev = mix; gainPrev = outGain; prePrev = pre;
    }
}

// ---------------------------------------------------------------------------------------------
// Compressor - feed-forward, stereo-linked, soft knee, log-domain ballistics.
// ---------------------------------------------------------------------------------------------
void CompressorFx::process (float* l, float* r, int n, const float* v) noexcept
{
    const float thresh = v[pid::CompThresh];
    const float slope = 1.0f / std::max (1.0f, v[pid::CompRatio]) - 1.0f;
    const float atk = timeCoef (v[pid::CompAttack] * 0.001f, sr);
    const float rel = timeCoef (v[pid::CompRelease] * 0.001f, sr);
    const float makeup = v[pid::CompMakeup], mix = clamp01 (v[pid::CompMix]);
    constexpr float knee = 6.0f;

    float g = gr;
    for (int i = 0; i < n; ++i)
    {
        const float pk = std::max (std::abs (l[i]), std::abs (r[i]));
        const float over = gainToDb (pk) - thresh;
        float target = 0.0f;
        if (over > knee * 0.5f)        target = slope * over;
        else if (over > -knee * 0.5f)  { const float t = over + knee * 0.5f; target = slope * t * t / (2.0f * knee); }

        g = target + (g - target) * (target < g ? atk : rel);
        const float gain = 1.0f + mix * (std::exp ((g + makeup) * 0.115129255f) - 1.0f);
        l[i] *= gain; r[i] *= gain;
    }
    gr = g;
}

// ---------------------------------------------------------------------------------------------
// Multiband - three-band upward / downward compressor (the "OTT" sound).
// Linkwitz-Riley crossovers at 120 Hz and 2.5 kHz; the low band is phase-compensated so the
// bands sum back to an all-pass when no gain is applied.
// ---------------------------------------------------------------------------------------------
void MultibandFx::prepare (float sampleRate) noexcept
{
    sr = sampleRate;
    constexpr float f1 = 120.0f, f2 = 2500.0f, q = 0.70710678f;
    for (int c = 0; c < 2; ++c)
        for (int s = 0; s < 2; ++s)
        {
            lp1[c][s].setLowpass (f1, q, sr);  hp1[c][s].setHighpass (f1, q, sr);
            lp2[c][s].setLowpass (f2, q, sr);  hp2[c][s].setHighpass (f2, q, sr);
            apLp[c][s].setLowpass (f2, q, sr); apHp[c][s].setHighpass (f2, q, sr);
        }
    reset();
}

void MultibandFx::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
        for (int s = 0; s < 2; ++s)
        {
            lp1[c][s].reset(); hp1[c][s].reset(); lp2[c][s].reset(); hp2[c][s].reset();
            apLp[c][s].reset(); apHp[c][s].reset();
        }
    for (int b = 0; b < 3; ++b) { env[b] = 0.0f; gain[b] = 1.0f; gainStep[b] = 0.0f; }
    stepLeft = 0;
    fresh = true;
}

// Each band's gain is worked out every 16 samples from its envelope and moves there over the next
// 16. The steps are counted from the reset, not from the start of each host block, so the sound
// does not depend on how the host cuts its blocks.
void MultibandFx::process (float* l, float* r, int n, const float* v) noexcept
{
    const float depth = clamp01 (v[pid::MbDepth]);
    const float upAmt = clamp01 (v[pid::MbUp]), downAmt = clamp01 (v[pid::MbDown]);
    const float timeScale = 0.1f * std::pow (100.0f, clamp01 (v[pid::MbTime]));
    const float bandDb[3] = { v[pid::MbLow], v[pid::MbMid], v[pid::MbHigh] };
    const float outGain = dbToGain (v[pid::MbOut]);

    static const float atkMs[3] = { 12.0f, 16.0f, 6.0f }, relMs[3] = { 140.0f, 200.0f, 100.0f };
    float atk[3], rel[3];
    for (int b = 0; b < 3; ++b)
    {
        atk[b] = timeCoef (atkMs[b] * 0.001f * timeScale, sr);
        rel[b] = timeCoef (relMs[b] * 0.001f * timeScale, sr);
    }

    constexpr float downThresh = -14.0f, downSlope = 1.0f / 6.0f - 1.0f;
    constexpr float upThresh = -32.0f, upSlope = 1.0f - 1.0f / 2.5f;
    constexpr int kStep = 16;

    for (int i = 0; i < n; ++i)
    {
        if (stepLeft <= 0)
        {
            for (int b = 0; b < 3; ++b)
            {
                const float level = gainToDb (env[b]);
                float db = 0.0f;
                if (level > downThresh) db += (level - downThresh) * downSlope * downAmt;
                if (level < upThresh)
                    db += std::min (30.0f, (upThresh - level) * upSlope) * upAmt * clamp01 ((level + 84.0f) / 24.0f);
                const float target = dbToGain (depth * db + bandDb[b]);
                if (fresh) gain[b] = target;
                gainStep[b] = (target - gain[b]) / (float) kStep;
            }
            fresh = false;
            stepLeft = kStep;
        }
        --stepLeft;

        float band[3][2];
        const float in[2] = { l[i], r[i] };
        for (int c = 0; c < 2; ++c)
        {
            const float lo = lp1[c][1].tick (lp1[c][0].tick (in[c]));
            const float hi = hp1[c][1].tick (hp1[c][0].tick (in[c]));
            band[0][c] = apLp[c][1].tick (apLp[c][0].tick (lo)) + apHp[c][1].tick (apHp[c][0].tick (lo));
            band[1][c] = lp2[c][1].tick (lp2[c][0].tick (hi));
            band[2][c] = hp2[c][1].tick (hp2[c][0].tick (hi));
        }
        for (int b = 0; b < 3; ++b)
        {
            const float p = std::max (std::abs (band[b][0]), std::abs (band[b][1]));
            env[b] = p + (env[b] - p) * (p > env[b] ? atk[b] : rel[b]);
            gain[b] += gainStep[b];
        }
        l[i] = (band[0][0] * gain[0] + band[1][0] * gain[1] + band[2][0] * gain[2]) * outGain;
        r[i] = (band[0][1] * gain[0] + band[1][1] * gain[1] + band[2][1] * gain[2]) * outGain;
    }
}

// ---------------------------------------------------------------------------------------------
// Chorus - three modulated taps per channel.
//
// The chorus works above 150 Hz, and the bass passes as it is, as most choruses keep it: the sound
// is split by a Linkwitz-Riley crossover (24 dB an octave, its halves in phase, so they add up to
// the whole at every frequency), and only the upper half goes into the lines and the mix. Low down
// the sweep is small against the period, so the three taps' movements cancel in their sum: they
// added up to one still copy, DELAY late, which cut a deep notch against the dry sound that the LFO
// never moved (23 dB at 62.5 Hz at the default 8 ms, the fundamental of B1 to C2, and 7 dB a third
// either side).
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr double kChorusSplitHz = 150.0;
}

void ChorusFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * 0.045f));
    for (auto& side : split)
        for (int half = 0; half < 2; ++half)
            for (auto& s : side[half]) s.butterworth (kChorusSplitHz, sr, half == 1);
    reset();
}

void ChorusFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    for (auto& side : split)
        for (auto& half : side)
            for (auto& s : half) s.reset();
    phase = 0.0;
    fresh = true;
}

void ChorusFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const double inc = (double) v[pid::ChorusRate] / (double) sr;
    float dryG, wetG;
    equalPowerMix (v[pid::ChorusMix], dryG, wetG);
    wetG *= 0.5f;
    const float fb = clamp (v[pid::ChorusFb], 0.0f, 0.9f);
    const float delayMs = clamp (v[pid::ChorusDelay], 1.0f, 30.0f);
    const float delay = delayMs * 0.001f * sr;
    const float depth = clamp01 (v[pid::ChorusDepth]) * std::min (delayMs * 0.9f, 6.0f) * 0.001f * sr;

    if (fresh) { delayPrev = delay; depthPrev = depth; fresh = false; }
    const float span = (float) std::max (ramp, n);                       // (to the end of the tick)
    const float delayStep = (delay - delayPrev) / span, depthStep = (depth - depthPrev) / span;

    float* ch[2] = { l, r };
    float d = delayPrev, dep = depthPrev;
    double ph = phase;

    for (int i = 0; i < n; ++i)
    {
        d += delayStep; dep += depthStep;
        for (int c = 0; c < 2; ++c)
        {
            const float in = ch[c][i];
            const float base = (float) ph + 0.25f * (float) c;
            // (at least two samples back: nearer than that the cubic read reaches round to the oldest sample)
            const float t0 = line[c].readCubic (std::max (2.0f, d + dep * sin01 (wrap01 (base))));
            const float t1 = line[c].readCubic (std::max (2.0f, d + dep * sin01 (wrap01 (base + 0.3333333f))));
            const float t2 = line[c].readCubic (std::max (2.0f, d + dep * sin01 (wrap01 (base + 0.6666667f))));
            const float low = (float) split[c][0][1].tick (split[c][0][0].tick ((double) in));
            const float high = (float) split[c][1][1].tick (split[c][1][0].tick ((double) in));
            line[c].write (high + fb * t0);
            ch[c][i] = low + high * dryG + (t0 + t1 + t2) * wetG;
        }
        ph += inc;
        if (ph >= 1.0) ph -= 1.0;
    }

    phase = ph;
    delayPrev = ramp > n ? d : delay;
    depthPrev = ramp > n ? dep : depth;
}

// ---------------------------------------------------------------------------------------------
// Flanger - one short swept delay per channel with bipolar feedback.
// ---------------------------------------------------------------------------------------------
void FlangerFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * 0.012f));
    reset();
}

void FlangerFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    phase = 0.0;
    depth.fresh = offset.fresh = true;
}

void FlangerFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const double inc = (double) v[pid::FlangerRate] / (double) sr;
    const float fb = clamp (v[pid::FlangerFb], -0.95f, 0.95f);
    depth.begin (clamp01 (v[pid::FlangerDepth]) * 2.5f, ramp, n);
    offset.begin (clamp01 (v[pid::FlangerStereo]) * 0.5f, ramp, n);
    float dryG, wetG;
    equalPowerMix (v[pid::FlangerMix], dryG, wetG);
    const float base = 0.0015f * sr;
    const float inGain = 1.0f - 0.4f * std::abs (fb);
    const float maxDelay = (float) line[0].capacity() - 4.0f;

    float* ch[2] = { l, r };
    double ph = phase;

    for (int i = 0; i < n; ++i)
    {
        const float dep = depth.next(), off = offset.next();
        for (int c = 0; c < 2; ++c)
        {
            const float lfo = sin01 (wrap01 ((float) ph + off * (float) c));
            const float d = clamp (base * std::exp2 (dep * lfo), 2.0f, maxDelay);
            const float tap = line[c].readCubic (d);
            const float in = ch[c][i];
            line[c].write (in * inGain + fb * tap);
            ch[c][i] = in * dryG + tap * wetG;
        }
        ph += inc;
        if (ph >= 1.0) ph -= 1.0;
    }
    phase = ph;
    depth.end (ramp, n); offset.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Phaser - six all-pass stages per channel.
// ---------------------------------------------------------------------------------------------
void PhaserFx::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        for (auto& s : z[c]) s = 0.0f;
        last[c] = 0.0f; coef[c] = 0.0f;
    }
    phase = 0.0;
    fresh = true;
}

void PhaserFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const float rate = v[pid::PhaserRate];
    const float depth = clamp01 (v[pid::PhaserDepth]) * 2.0f;
    const float freq = v[pid::PhaserFreq];
    const float fb = clamp (v[pid::PhaserFb], -0.95f, 0.95f);
    const float offset = clamp01 (v[pid::PhaserStereo]) * 0.5f;
    float dryG, wetG;
    equalPowerMix (v[pid::PhaserMix], dryG, wetG);
    const float inGain = 1.0f - 0.4f * std::abs (fb);
    constexpr int kSub = 16;

    float* ch[2] = { l, r };

    // The coefficients move in steps of 16 samples, each aimed at the sweep where the step ends.
    // The first step ends where the control tick does: a block that stops short of it goes only
    // part of the way, so the host's block size changes nothing.
    for (int start = 0; start < n;)
    {
        const int span = start == 0 && ramp > 0 ? ramp : kSub;
        const int len = std::min (span, n - start);
        const float phEnd = (float) (phase + (double) rate * (double) span / (double) sr);

        for (int c = 0; c < 2; ++c)
        {
            const float lfo = sin01 (wrap01 (phEnd + offset * (float) c));
            const float f = clamp (freq * std::exp2 (depth * lfo), 20.0f, sr * 0.45f);
            const float t = std::tan (kPiF * f / sr);
            const float target = (t - 1.0f) / (t + 1.0f);
            float a = fresh ? target : coef[c];
            const float step = (target - a) / (float) span;
            float* x = ch[c] + start;
            float* zc = z[c];
            float fbState = last[c];

            for (int i = 0; i < len; ++i)
            {
                a += step;
                const float in = x[i];
                float s = in * inGain + fb * fbState;
                for (int k = 0; k < 6; ++k)
                {
                    const float y = a * s + zc[k];
                    zc[k] = s - a * y;
                    s = y;
                }
                fbState = s;
                x[i] = in * dryG + s * wetG;
            }
            last[c] = fbState;
            coef[c] = len < span ? a : target;
        }
        fresh = false;
        phase += (double) rate * (double) len / (double) sr;
        phase -= std::floor (phase);
        start += len;
    }
}

// ---------------------------------------------------------------------------------------------
// Delay - tempo-synced stereo / ping-pong / wide delay with filtered, softly saturated feedback.
// ---------------------------------------------------------------------------------------------
double DelayFx::timeSeconds (const float* v, double bpm) noexcept
{
    double seconds = v[pid::DelaySync] > 0.5f
                       ? divisionBeats ((int) std::lround (v[pid::DelayDiv])) * 60.0 / std::max (bpm, 1.0)
                       : (double) v[pid::DelayTime] * 0.001;
    while (seconds > (double) kMaxSeconds) seconds *= 0.5;      // stay in time with the tempo
    return std::max (seconds, 0.001);
}

void DelayFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * kMaxSeconds) + 16);
    reset();
}

void DelayFx::reset() noexcept
{
    // (Two lines of four seconds are megabytes: they are forgotten, not cleared. See DelayLine.)
    for (int c = 0; c < 2; ++c)
    {
        line[c].forget();
        lpState[c] = hpState[c] = 0.0f;
    }
    fresh = true;
}

void DelayFx::process (float* l, float* r, int n, const float* v, double bpm) noexcept
{
    const int mode = clampi ((int) std::lround (v[pid::DelayMode]), 0, DelayMode::Count - 1);
    const double samples = timeSeconds (v, bpm) * (double) sr;
    const double maxDelay = (double) line[0].capacity() - 2.0;
    const double target[2] = { std::clamp (std::round (samples), 1.0, maxDelay),
                               std::clamp (std::round (samples * (mode == DelayMode::Wide ? 0.75 : 1.0)), 1.0, maxDelay) };
    if (fresh) { time[0] = target[0]; time[1] = target[1]; fresh = false; }

    const double glide = 1.0 - std::exp (-1.0 / (0.08 * (double) sr));
    const float fb = clamp01 (v[pid::DelayFb]);
    const float lpC = onePoleCoef (v[pid::DelayHighCut], sr), hpC = onePoleCoef (v[pid::DelayLowCut], sr);
    float dryG, wetG;
    equalPowerMix (v[pid::DelayMix], dryG, wetG);

    auto sat = [] (float x) noexcept { return 2.0f * fastTanh (0.5f * x); };

    for (int i = 0; i < n; ++i)
    {
        float y[2];
        for (int c = 0; c < 2; ++c)
        {
            const double diff = target[c] - time[c];
            time[c] = std::abs (diff) < 0.002 ? target[c] : time[c] + diff * glide;

            float t = line[c].readLinear ((float) (time[c] - 1.0));
            lpState[c] += lpC * (t - lpState[c]); t = lpState[c];
            hpState[c] += hpC * (t - hpState[c]); t -= hpState[c];
            y[c] = t;
        }

        const float inL = l[i], inR = r[i];
        if (mode == DelayMode::PingPong)
        {
            line[0].write (0.6f * (inL + inR) + fb * sat (y[1]));
            line[1].write (fb * sat (y[0]));
        }
        else
        {
            line[0].write (inL + fb * sat (y[0]));
            line[1].write (inR + fb * sat (y[1]));
        }

        l[i] = inL * dryG + y[0] * wetG;
        r[i] = inR * dryG + y[1] * wetG;
    }
}

// ---------------------------------------------------------------------------------------------
// Reverb - pre-delay, then for each side a quarter-cycle all-pass chain, a cross-feed from the
// other side, six all-pass diffusers and a sixteen-line feedback delay network (Hadamard mixing
// matrix, per-line damping, slow delay modulation), read by one tap across all its lines.
//
// The two networks are the same, with the same modulation, and everything in front of them is
// all-pass, so a centred sound reaches both sides at the same level at every frequency and the
// diffusers alone decorrelate them. (One network read by different lines on each side gave every
// note its own lean: a centred sine leaned up to 12 dB one way or the other depending on its pitch,
// because each side heard a different set of resonances.)
//
// Each network also takes in the other side at half level, so a hard-panned sound's tail leans 6 dB
// its way rather than staying on its own side. The cross-feed is the same seen from either side, so
// sides that differ only in phase (chorus, stereo unison) still reach both networks at the same
// level; and it comes after two all-pass chains that hold the sides a quarter cycle apart (Olli
// Niemitalo's polyphase IIR Hilbert pair, within a degree of 90 from 20 Hz up at 44.1 and 48 kHz),
// so a centred sound's two halves add in power, not in phase: each note gets the same amount of
// reverb, and a wide sound as much as a centred one. (Added in phase, before any filter, the other
// side cancelled what differs between the sides and a wide pad lost up to 4 dB of reverb; added
// after the diffusers, a centred note's reverb rose or fell by up to 7 dB with its pitch, and the
// two sides of the tail came out nearly the same.)
//
// Below about 150 Hz the tail is made mono, through a Linkwitz-Riley crossover: the diffusers set
// the sides up to half a cycle apart in the bass, so on some notes the bass of the tail cancelled
// in mono. The crossover's two halves are in phase with each other, so this keeps a centred sound
// at the same level on both sides.
// ---------------------------------------------------------------------------------------------
namespace
{
    // Sixteen lines over the same 30 to 80 ms as the eight there once were, for twice the resonances
    // per Hz: with eight, a held pure tone's level and balance changed by several dB from one note
    // to the next, depending on whether it fell on a resonance.
    constexpr float kRevLineMs[16]   = { 29.7f, 31.9f, 34.3f, 37.1f, 39.1f, 41.1f, 43.7f, 47.9f,
                                         51.1f, 53.3f, 57.7f, 61.7f, 66.1f, 71.3f, 74.9f, 79.9f };
    // The tap that reads each network: +-1 per line (the same for both sides).
    constexpr float kRevTap[16]      = { 1, 1, -1, 1, 1, 1, -1, 1, -1, -1, 1, -1, -1, -1, 1, -1 };
    // Lengths unlike each other so the sides decorrelate (the best of about 120 random sets, by the
    // correlation between the sides), adding up to the same 30.4 ms so the tail starts at the same
    // moment on both.
    constexpr float kRevDiffMs[2][6] = { { 4.34f, 3.52f, 2.94f, 6.01f, 5.75f, 7.84f },
                                         { 5.25f, 4.74f, 4.84f, 6.38f, 6.43f, 2.76f } };
    constexpr float kRevDiffG[6]     = { 0.7f, 0.7f, 0.65f, 0.65f, 0.6f, 0.6f };
    constexpr float kRevCross        = 0.5f;
    // The quarter-cycle pair: four sections a side, each (k - z^-2) / (1 - k z^-2) with these k, and
    // one sample's delay after the left side's. Above 48 kHz every delay in it is stretched to
    // `stretch` samples (z^-2 becomes z^-2s), so it works from 20 Hz up at any rate, as at 48 kHz:
    // unstretched, it held only from 160 Hz up at 384 kHz, and below that the cross-feed added in
    // phase again.
    constexpr float kRevQuad[2][4]   = { { 0.479400866f, 0.876218494f, 0.976597590f, 0.997499256f },
                                         { 0.161758498f, 0.733028932f, 0.945349700f, 0.990599157f } };
    constexpr float kRevMaxScale     = 1.5f;
    constexpr float kRevModSwing     = 0.0014f;   // the longest the modulation stretches a line, in seconds
    constexpr float kRevWet          = 0.63f;
    constexpr float kRevMonoBelowHz  = 150.0f;
}

// A Butterworth half of the Linkwitz-Riley crossover (Q of 1 / sqrt 2); two in a row make each side.
void ReverbFx::Section::set (double freq, double rate, bool high) noexcept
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

void ReverbFx::prepare (float sampleRate)
{
    sr = sampleRate;
    stretch = clampi ((int) std::lround (sr / 48000.0f), 1, kMaxStretch);
    for (auto& p : pre) p.resize ((int) (sr * 0.26f));
    for (int c = 0; c < 2; ++c)
    {
        for (int k = 0; k < kDiffusers; ++k)
            diff[c][k].resize ((int) (sr * kRevDiffMs[c][k] * 0.001f) + 4);
        for (int k = 0; k < kLines; ++k)   // room for the modulation's swing too
            line[c][k].resize ((int) (sr * kRevLineMs[k] * 0.001f * kRevMaxScale) + (int) (kRevModSwing * sr) + 8);
        bassLp[c].set (kRevMonoBelowHz, sr, false);
        bassHp[c][0].set (kRevMonoBelowHz, sr, true);
        bassHp[c][1].set (kRevMonoBelowHz, sr, true);
    }
    reset();
}

void ReverbFx::reset() noexcept
{
    for (auto& p : pre) p.forget();
    for (int c = 0; c < 2; ++c)
    {
        for (auto& d : diff[c]) d.forget();
        for (int k = 0; k < kLines; ++k)
        {
            line[c][k].forget();
            damp[c][k] = 0.0f;
        }
        lowState[c] = highState[c] = 0.0f;
        for (auto& s : quadX[c]) std::fill (std::begin (s), std::end (s), 0.0f);
        for (auto& s : quadY[c]) std::fill (std::begin (s), std::end (s), 0.0f);
        bassLp[c].reset();
        bassHp[c][0].reset(); bassHp[c][1].reset();
    }
    for (int k = 0; k < kLines; ++k)
        lfoPhase[k] = (float) k / (float) kLines;
    std::fill (std::begin (quadLag), std::end (quadLag), 0.0f);
    quadPos = lagPos = 0;
    fresh = true;
}

void ReverbFx::process (float* l, float* r, int n, const float* v) noexcept
{
    const float targetScale = 0.35f + (kRevMaxScale - 0.35f) * clamp01 (v[pid::ReverbSize]);
    const float decay = clamp (v[pid::ReverbDecay], 0.1f, 60.0f);
    const float preTarget = clamp (v[pid::ReverbPredelay] * 0.001f * sr, 0.0f, (float) pre[0].capacity() - 2.0f);
    const float dampCoef = onePoleCoef (20000.0f * std::pow (0.06f, clamp01 (v[pid::ReverbDamp])), sr);
    const float lowCoef = onePoleCoef (v[pid::ReverbLowCut], sr);
    const float highCoef = onePoleCoef (v[pid::ReverbHighCut], sr);
    // Twice the depth it once had: the network's resonances are sparse (about 0.4 per Hz), and moving
    // them evens out a held note's level and balance from one note to the next.
    const float modDepth = clamp01 (v[pid::ReverbMod]) * kRevModSwing * sr;
    float dryG, wetG;
    equalPowerMix (v[pid::ReverbMix], dryG, wetG);
    wetG *= kRevWet;

    if (fresh) { sizeSmooth = targetScale; preSmooth = preTarget; fresh = false; }
    const float smooth = 1.0f - timeCoef (0.12f, sr);

    float baseLen[kLines], gain[kLines], lfoInc[kLines];
    for (int k = 0; k < kLines; ++k)
    {
        baseLen[k] = kRevLineMs[k] * 0.001f * sr;
        gain[k] = std::pow (10.0f, -3.0f * kRevLineMs[k] * 0.001f * targetScale / decay);
        lfoInc[k] = (0.27f + 0.09f * (float) k) / sr;
    }
    static_assert (std::size (kRevDiffG) == kDiffusers);
    int diffLen[2][kDiffusers];
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < kDiffusers; ++k)
            diffLen[c][k] = std::max (1, (int) (kRevDiffMs[c][k] * 0.001f * sr));
    const float crossNorm = 1.0f / std::sqrt (1.0f + kRevCross * kRevCross);

    for (int i = 0; i < n; ++i)
    {
        sizeSmooth += (targetScale - sizeSmooth) * smooth;
        preSmooth += (preTarget - preSmooth) * smooth;

        const auto diffuse = [&] (int c, int k, float s)
        {
            const float d = diff[c][k].readInt (diffLen[c][k] - 1);
            const float y = s - kRevDiffG[k] * d;
            diff[c][k].write (y);
            return kRevDiffG[k] * y + d;
        };

        const auto quadrature = [&] (int c, float s)
        {
            for (int k = 0; k < 4; ++k)
            {
                // (each ring holds the last 2 * stretch values: the one at quadPos is that many back)
                float* xs = quadX[c][k];
                float* ys = quadY[c][k];
                const float y = kRevQuad[c][k] * (s + ys[quadPos]) - xs[quadPos];
                xs[quadPos] = s;
                ys[quadPos] = y;
                s = y;
            }
            return s;
        };

        const float in[2] = { l[i], r[i] };
        float x[2];
        for (int c = 0; c < 2; ++c)
        {
            pre[c].write (in[c]);
            x[c] = quadrature (c, pre[c].readLinear (preSmooth));
        }
        if (++quadPos >= 2 * stretch) quadPos = 0;
        std::swap (x[0], quadLag[lagPos]);
        if (++lagPos >= stretch) lagPos = 0;

        float feed[2];
        for (int c = 0; c < 2; ++c)
        {
            feed[c] = (x[c] + kRevCross * x[1 - c]) * crossNorm;
            for (int k = 0; k < kDiffusers; ++k)
                feed[c] = diffuse (c, k, feed[c]);
        }

        float len[kLines];
        for (int k = 0; k < kLines; ++k)
        {
            lfoPhase[k] += lfoInc[k];
            if (lfoPhase[k] >= 1.0f) lfoPhase[k] -= 1.0f;
            len[k] = std::max (2.0f, baseLen[k] * sizeSmooth + modDepth * sin01 (lfoPhase[k]));
        }

        float w[2];
        for (int c = 0; c < 2; ++c)
        {
            const float s = feed[c];

            float h[kLines];
            for (int k = 0; k < kLines; ++k)
            {
                const float t = line[c][k].readCubic (len[k]);
                damp[c][k] += dampCoef * (t - damp[c][k]);
                h[k] = damp[c][k] * gain[k];
            }

            float tap = 0.0f;
            for (int k = 0; k < kLines; ++k)
                tap += kRevTap[k] * h[k];
            w[c] = tap * 0.70710678f;

            for (int step = 1; step < kLines; step <<= 1)
                for (int a = 0; a < kLines; a += step << 1)
                    for (int b = a; b < a + step; ++b)
                    {
                        const float u = h[b], q = h[b + step];
                        h[b] = u + q; h[b + step] = u - q;
                    }

            // 1/4 keeps the Hadamard mix lossless; the input is spread so the lines take in as much
            // in all as eight did.
            for (int k = 0; k < kLines; ++k)
                line[c][k].write (h[k] * 0.25f + s * ((k & 2) ? -0.35355339f : 0.35355339f));
        }

        float wl = w[0], wr = w[1];
        lowState[0] += lowCoef * (wl - lowState[0]);   wl -= lowState[0];
        lowState[1] += lowCoef * (wr - lowState[1]);   wr -= lowState[1];
        highState[0] += highCoef * (wl - highState[0]); wl = highState[0];
        highState[1] += highCoef * (wr - highState[1]); wr = highState[1];

        const double bass = bassLp[1].tick (bassLp[0].tick (0.5 * ((double) wl + (double) wr)));
        wl = (float) (bassHp[0][1].tick (bassHp[0][0].tick (wl)) + bass);
        wr = (float) (bassHp[1][1].tick (bassHp[1][0].tick (wr)) + bass);

        l[i] = in[0] * dryG + wl * wetG;
        r[i] = in[1] * dryG + wr * wetG;
    }
}

// ---------------------------------------------------------------------------------------------
// EQ - low shelf, parametric mid, high shelf. State-variable filters, so that the mid band can be
// swept by a fast LFO (as biquads, it ran away).
// ---------------------------------------------------------------------------------------------
void EqFx::reset() noexcept
{
    for (auto& c : band)
        for (auto& b : c) b.reset();
}

void EqFx::process (float* l, float* r, int n, const float* v) noexcept
{
    band[0][0].setLowShelf (v[pid::EqLowFreq], v[pid::EqLowGain], sr);
    band[0][1].setPeak (v[pid::EqMidFreq], v[pid::EqMidQ], v[pid::EqMidGain], sr);
    band[0][2].setHighShelf (std::min (v[pid::EqHighFreq], sr * 0.45f), v[pid::EqHighGain], sr);
    for (int b = 0; b < 3; ++b) band[1][b].copyCoefs (band[0][b]);

    for (int i = 0; i < n; ++i)
    {
        l[i] = band[0][2].tick (band[0][1].tick (band[0][0].tick (l[i])));
        r[i] = band[1][2].tick (band[1][1].tick (band[1][0].tick (r[i])));
    }
}

// ---------------------------------------------------------------------------------------------
// FX filter - the voice filter, on the whole mix.
// ---------------------------------------------------------------------------------------------
void FilterFx::prepare (float sampleRate)
{
    const int size = MultiFilter::combBufferSize (sampleRate);
    comb[0].assign ((size_t) size, 0.0f);
    comb[1].assign ((size_t) size, 0.0f);
    filter.prepare (sampleRate, comb[0].data(), comb[1].data(), size);
}

void FilterFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    MultiFilter::Settings s;
    s.type = clampi ((int) std::lround (v[pid::FxfType]), 0, FilterType::Count - 1);
    s.cutoff = v[pid::FxfCutoff];
    s.res = v[pid::FxfRes];
    s.drive = v[pid::FxfDrive];
    s.morph = v[pid::FxfMorph];
    const float mix = clamp01 (v[pid::FxfMix]);

    if (mix >= 0.999f) { filter.process (l, r, n, s, ramp); return; }

    std::copy (l, l + n, dry[0]);
    std::copy (r, r + n, dry[1]);
    filter.process (l, r, n, s, ramp);
    for (int i = 0; i < n; ++i)
    {
        l[i] = dry[0][i] + mix * (l[i] - dry[0][i]);
        r[i] = dry[1][i] + mix * (r[i] - dry[1][i]);
    }
}

// ---------------------------------------------------------------------------------------------
// Hyper / Dimension - a unison simulator (up to seven slowly sweeping micro-delays, each one a
// small constant pitch shift) followed by a dual-delay stereo widener.
//
// Where the voices' delays sweep far apart against the period, they add in power; where they
// move together (at DETUNE 0, and in the bass at any DETUNE) they add in amplitude, up to 9 dB
// louder with seven of them. Taken in power throughout, as it once was, DETUNE 0 came out 7 to 9 dB
// up and the bass 5.5 dB up at the default DETUNE. So the wet is split where the voices part (about
// 0.7 / the sweep's width in seconds, where delays spread over the sweep stop adding up in step),
// and each side is taken as it adds up.
//
// VOICES changed while sound plays: every voice's share glides to its new value across the tick
// (a voice that joins comes in from nothing, one that leaves goes out to nothing), and while they
// glide the wet's two gains are worked out sample by sample from the shares as they are. (The
// number of voices stepped where the tick began while the gains glided across it: for one tick
// seven voices played at one voice's gain, or the reverse, a click 5 to 6 dB over the sound.)
// ---------------------------------------------------------------------------------------------
namespace
{
    constexpr float kHyperParting = 0.7f;
}

void HyperFx::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& d : line) d.resize ((int) (sr * 0.07f));
    reset();
}

void HyperFx::reset() noexcept
{
    for (auto& d : line) d.forget();
    for (int k = 0; k < 7; ++k) phase[k] = (double) wrap01 (0.137f + 0.381966f * (float) k);
    dimPhase = 0.0f;
    for (auto& s : scale) s.fresh = true;
    for (auto& g : voiceL) g.fresh = true;
    for (auto& g : voiceR) g.fresh = true;
    speed.fresh = wetMix.fresh = true;
    low[0] = low[1] = 0.0f;
}

void HyperFx::process (float* l, float* r, int n, const float* v, int ramp) noexcept
{
    const int voices = clampi ((int) std::lround (v[pid::HyperVoices]), 1, 7);
    const float rateHz = 0.1f * std::pow (40.0f, clamp01 (v[pid::HyperRate]));
    const float slope = std::exp2 (clamp01 (v[pid::HyperDetune]) * 40.0f / 1200.0f) - 1.0f;
    const float swing = std::min (slope / (2.0f * rateHz), 0.040f) * sr;       // peak-to-peak, samples
    const float base = 0.003f * sr;
    const float mix = clamp01 (v[pid::HyperMix]);
    const float dim = clamp01 (v[pid::HyperDimension]);
    const float dryG = 1.0f - 0.4f * mix;

    float gl[7] {}, gr[7] {}, sum = 0.0f, sumSq = 0.0f;
    for (int k = 0; k < voices; ++k)
    {
        const float pan = voices == 1 ? 0.0f : 2.0f * (float) k / (float) (voices - 1) - 1.0f;
        gl[k] = std::min (1.0f, 1.0f - pan);
        gr[k] = std::min (1.0f, 1.0f + pan);
        sum += gl[k];
        sumSq += gl[k] * gl[k];
    }
    // (every voice's sweep, and its pace, glides to where it is set by the end of the tick:
    // stepped, they moved where the voice is read, a zipper under any movement of DETUNE or RATE)
    speed.begin (rateHz / sr, ramp, n);
    for (int k = 0; k < 7; ++k)
        scale[k].begin (swing / (1.0f + 0.13f * (float) k) * (0.55f + 0.45f * (float) (k + 1) / (float) voices), ramp, n);
    bool voicesMove = false, sounding[7];
    for (int k = 0; k < 7; ++k)
    {
        voiceL[k].begin (gl[k], ramp, n);
        voiceR[k].begin (gr[k], ramp, n);
        const bool moves = voiceL[k].cur != gl[k] || voiceR[k].cur != gr[k];
        voicesMove = voicesMove || moves;
        sounding[k] = k < voices || moves;
    }
    wetMix.begin (mix, ramp, n);
    // the wet's gain where the voices move together (below `low`) is MIX over togetherBy, and
    // where they move apart (above) MIX over apartBy
    const float togetherBy = std::max (sum, 1.0f), apartBy = std::sqrt (std::max (sumSq, 1.0f));
    const float parting = kHyperParting * sr / std::max (swing, 1.0e-3f);         // Hz
    const float lowCoef = parting > 0.25f * sr ? 1.0f : onePoleCoef (parting, sr);
    const bool wet = wetMix.cur > 0.0f || wetMix.target > 0.0f;
    const float dimInc = 0.35f / sr;
    const float dimBase = 0.008f * sr, dimSwing = 0.0025f * sr, dimG = dim * 0.7f;

    for (int i = 0; i < n; ++i)
    {
        const float inL = l[i], inR = r[i];
        line[0].write (inL);
        line[1].write (inR);

        float outL = inL * dryG, outR = inR * dryG;
        if (wet)
        {
            float wl = 0.0f, wr = 0.0f;
            float sumL = 0.0f, sumR = 0.0f, sumSqL = 0.0f, sumSqR = 0.0f;       // the shares as they are now
            const double pace = (double) speed.next();
            for (int k = 0; k < 7; ++k)
            {
                const float sc = scale[k].next();
                const float vl = voiceL[k].next(), vr = voiceR[k].next();
                if (! sounding[k]) continue;
                phase[k] += pace * (1.0 + 0.13 * (double) k);
                if (phase[k] >= 1.0) phase[k] -= 1.0;
                const float d = base + sc * 2.0f * std::abs ((float) phase[k] - 0.5f);
                wl += line[0].readLinear (d) * vl;
                wr += line[1].readLinear (d) * vr;
                sumL += vl; sumR += vr; sumSqL += vl * vl; sumSqR += vr * vr;
            }
            low[0] += lowCoef * (wl - low[0]);
            low[1] += lowCoef * (wr - low[1]);
            const float m = wetMix.next();
            if (voicesMove)
            {
                outL += low[0] * (m / std::max (sumL, 1.0f)) + (wl - low[0]) * (m / std::sqrt (std::max (sumSqL, 1.0f)));
                outR += low[1] * (m / std::max (sumR, 1.0f)) + (wr - low[1]) * (m / std::sqrt (std::max (sumSqR, 1.0f)));
            }
            else
            {
                const float tg = m / togetherBy, ap = m / apartBy;
                outL += low[0] * tg + (wl - low[0]) * ap;
                outR += low[1] * tg + (wr - low[1]) * ap;
            }
        }

        if (dim > 0.0f)
        {
            dimPhase += dimInc;
            if (dimPhase >= 1.0f) dimPhase -= 1.0f;
            const float tri = 4.0f * std::abs (dimPhase - 0.5f) - 1.0f;
            const float da = dimBase + dimSwing * tri, db = dimBase - dimSwing * tri;
            const float a = 0.5f * (line[0].readLinear (da) + line[1].readLinear (da));
            const float b = 0.5f * (line[0].readLinear (db) + line[1].readLinear (db));
            outL += dimG * (a - 0.5f * b);
            outR += dimG * (b - 0.5f * a);
        }

        l[i] = outL;
        r[i] = outR;
    }
    for (auto& s : scale) s.end (ramp, n);
    for (auto& g : voiceL) g.end (ramp, n);
    for (auto& g : voiceR) g.end (ramp, n);
    speed.end (ramp, n); wetMix.end (ramp, n);
}

// ---------------------------------------------------------------------------------------------
// Master limiter - zero latency: instant attack, smooth release. A safety net, not an effect.
// ---------------------------------------------------------------------------------------------
void LimiterFx::process (float* l, float* r, int n) noexcept
{
    constexpr float thresh = 0.966f;                 // -0.3 dBFS
    const float rel = 1.0f - timeCoef (0.1f, sr);
    float g = gain;
    for (int i = 0; i < n; ++i)
    {
        const float pk = std::max (std::abs (l[i]), std::abs (r[i]));
        const float target = pk > thresh ? thresh / pk : 1.0f;
        g = target < g ? target : g + (target - g) * rel;
        l[i] *= g; r[i] *= g;
    }
    gain = g;
}

// ---------------------------------------------------------------------------------------------
// The rack
// ---------------------------------------------------------------------------------------------
void FxChain::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    distortion.prepare (sr); filter.prepare (sr); hyper.prepare (sr); chorus.prepare (sr);
    flanger.prepare (sr); phaser.prepare (sr); delay.prepare (sr); reverb.prepare (sr);
    eq.prepare (sr); compressor.prepare (sr); multiband.prepare (sr);
    stereo.prepare (sr); tremolo.prepare (sr); rotary.prepare (sr); tape.prepare (sr); lofi.prepare (sr);
    transient.prepare (sr); shifter.prepare (sr); pitch.prepare (sr); vowel.prepare (sr); grains.prepare (sr);
    stutter.prepare (sr); resonator.prepare (sr); spectral.prepare (sr);
    for (auto& a : active) a = 0.0f;
    numRuns = 0;
    fresh = true;
}

void FxChain::reset() noexcept
{
    for (int fx = 0; fx < Fx::Count; ++fx) resetOne (fx);
    for (auto& a : active) a = 0.0f;
    numRuns = 0;
    fresh = true;
}

void FxChain::resetOne (int fx) noexcept
{
    switch (fx)
    {
        case Fx::Distortion: distortion.reset(); break;
        case Fx::Filter:     filter.reset(); break;
        case Fx::Hyper:      hyper.reset(); break;
        case Fx::Chorus:     chorus.reset(); break;
        case Fx::Flanger:    flanger.reset(); break;
        case Fx::Phaser:     phaser.reset(); break;
        case Fx::Delay:      delay.reset(); break;
        case Fx::Reverb:     reverb.reset(); break;
        case Fx::Eq:         eq.reset(); break;
        case Fx::Compressor: compressor.reset(); break;
        case Fx::Multiband:  multiband.reset(); break;
        case Fx::Stereo:     stereo.reset(); break;
        case Fx::Tremolo:    tremolo.reset(); break;
        case Fx::Rotary:     rotary.reset(); break;
        case Fx::Tape:       tape.reset(); break;
        case Fx::Lofi:       lofi.reset(); break;
        case Fx::Transient:  transient.reset(); break;
        case Fx::Shifter:    shifter.reset(); break;
        case Fx::Pitch:      pitch.reset(); break;
        case Fx::Vowel:      vowel.reset(); break;
        case Fx::Grains:     grains.reset(); break;
        case Fx::Stutter:    stutter.reset(); break;
        case Fx::Resonator:  resonator.reset(); break;
        case Fx::Spectral:   spectral.reset(); break;
        default: break;
    }
}

void FxChain::run (int fx, float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept
{
    // (the others take each value as it is for the whole call, or smooth it sample by sample)
    switch (fx)
    {
        case Fx::Distortion: distortion.process (l, r, n, v, ramp); break;
        case Fx::Filter:     filter.process (l, r, n, v, ramp); break;
        case Fx::Hyper:      hyper.process (l, r, n, v, ramp); break;
        case Fx::Chorus:     chorus.process (l, r, n, v, ramp); break;
        case Fx::Flanger:    flanger.process (l, r, n, v, ramp); break;
        case Fx::Phaser:     phaser.process (l, r, n, v, ramp); break;
        case Fx::Delay:      delay.process (l, r, n, v, context.bpm); break;
        case Fx::Reverb:     reverb.process (l, r, n, v); break;
        case Fx::Eq:         eq.process (l, r, n, v); break;
        case Fx::Compressor: compressor.process (l, r, n, v); break;
        case Fx::Multiband:  multiband.process (l, r, n, v); break;
        case Fx::Stereo:     stereo.process (l, r, n, v, ramp); break;
        case Fx::Tremolo:    tremolo.process (l, r, n, v, context, ramp); break;
        case Fx::Rotary:     rotary.process (l, r, n, v, ramp); break;
        case Fx::Tape:       tape.process (l, r, n, v, ramp); break;
        case Fx::Lofi:       lofi.process (l, r, n, v, ramp); break;
        case Fx::Transient:  transient.process (l, r, n, v, ramp); break;
        case Fx::Shifter:    shifter.process (l, r, n, v, ramp); break;
        case Fx::Pitch:      pitch.process (l, r, n, v, ramp); break;
        case Fx::Vowel:      vowel.process (l, r, n, v, ramp); break;
        case Fx::Grains:     grains.process (l, r, n, v, context, ramp); break;
        case Fx::Stutter:    stutter.process (l, r, n, v, context, ramp); break;
        case Fx::Resonator:  resonator.process (l, r, n, v, context, ramp); break;
        case Fx::Spectral:   spectral.process (l, r, n, v, ramp); break;
        default: break;
    }
}

// A new rack: what runs becomes the new rack, with each effect that left it and is still heard
// kept where it was (after the member of the new rack that came before it), to fade out there.
void FxChain::follow (const FxRack& next) noexcept
{
    uint8_t out[Fx::Count];
    int n = 0;
    bool placed[Fx::Count] {};
    for (int i = 0; i < next.count; ++i) { out[n++] = next.slot[i]; placed[next.slot[i]] = true; }

    int after = -1;                                  // where in `out` the last effect seen in the old list sits
    for (int i = 0; i < numRuns; ++i)
    {
        const int fx = runs[i];
        if (placed[fx])
        {
            for (int k = 0; k < n; ++k)
                if (out[k] == fx) { after = k; break; }
            continue;
        }
        if (active[fx] <= 0.0f) continue;            // silent already: nothing to fade
        std::copy_backward (out + (after + 1), out + n, out + n + 1);     // (after may be -1: add first)
        out[++after] = (uint8_t) fx;
        ++n;
        placed[fx] = true;
    }
    std::copy (out, out + n, runs);
    numRuns = n;
    rack = next;
}

void FxChain::process (float* l, float* r, int n, const float* v, const FxRack& next, const FxContext& context, int ramp) noexcept
{
    ramp = std::max (ramp, n);
    const float step = 1.0f / (0.015f * sr);

    // After a prepare or a reset there is nothing to fade from: every effect that is on is wholly
    // on from the first sample. (Fading them all in made the first 15 ms of a bounce, or of the
    // first note after the host reset the plug-in, sound unlike every later note.)
    if (fresh)
    {
        numRuns = 0;
        follow (next);
        for (int fx = 0; fx < Fx::Count; ++fx)
            active[fx] = next.contains (fx) && v[fxOnParam (fx)] > 0.5f ? 1.0f : 0.0f;
        fresh = false;
    }
    else if (next != rack)
        follow (next);

    for (int s = 0; s < numRuns; ++s)
    {
        const int fx = runs[s];
        const bool on = rack.contains (fx) && v[fxOnParam (fx)] > 0.5f;
        float a = active[fx];

        if (! on && a <= 0.0f)
            continue;
        if (on && a >= 1.0f) { run (fx, l, r, n, v, context, ramp); continue; }

        // switching on or off: cross-fade against the unprocessed signal
        std::copy (l, l + n, dryL);
        std::copy (r, r + n, dryR);
        run (fx, l, r, n, v, context, ramp);

        const float dir = on ? step : -step;
        for (int i = 0; i < n; ++i)
        {
            a = clamp01 (a + dir);
            l[i] = dryL[i] + a * (l[i] - dryL[i]);
            r[i] = dryR[i] + a * (r[i] - dryR[i]);
        }
        active[fx] = a;
        if (! on && a <= 0.0f) resetOne (fx);
    }

    // an effect that has left the rack and faded out stops being run
    int kept = 0;
    for (int s = 0; s < numRuns; ++s)
        if (rack.contains (runs[s]) || active[runs[s]] > 0.0f) runs[kept++] = runs[s];
    numRuns = kept;
}

double FxChain::tailSeconds (const float* v, const FxRack& rack, double bpm) noexcept
{
    const auto on = [&] (int fx) { return rack.contains (fx) && v[fxOnParam (fx)] > 0.5f; };
    double t = 0.1;
    if (on (Fx::Delay))
    {
        const double fb = clamp (v[pid::DelayFb], 0.0f, 0.99f);
        const double repeats = fb > 0.001 ? std::log (0.001) / std::log (fb) : 1.0;
        t += std::min (DelayFx::timeSeconds (v, bpm) * (repeats + 1.0), 60.0);
    }
    if (on (Fx::Reverb))
        t += (double) v[pid::ReverbDecay] * 1.2 + (double) v[pid::ReverbPredelay] * 0.001;

    // passes of a feedback loop until it has fallen 60 dB
    const auto passes = [] (float fb) { const double f = clamp (fb, 0.0f, 0.99f); return f > 0.001 ? std::log (0.001) / std::log (f) : 0.0; };
    if (on (Fx::Rotary) || on (Fx::Tape)) t += 0.05;
    if (on (Fx::Shifter)) t += 0.05 + 0.01 * passes (v[pid::ShiftFb]);
    if (on (Fx::Pitch))
    {
        const double grain = (double) clamp (v[pid::PitchGrain], 10.0f, 200.0f) * 0.001;
        t += grain * (1.0 + passes (v[pid::PitchFb]));
    }
    if (on (Fx::Grains))
    {
        if (v[pid::GrainFreeze] > 0.5f) return 90.0;
        const double time = GrainsFx::timeSeconds (v, bpm), size = (double) clamp (v[pid::GrainSize], 10.0f, 500.0f) * 0.001;
        t += (time + size) * (1.0 + passes (v[pid::GrainFb]));
    }
    if (on (Fx::Stutter))
        t += std::min (StutterFx::sliceBeats (v, bpm) * (double) clampi ((int) std::lround (clamp (v[pid::StutRepeats], 2.0f, 16.0f)), 2, 16)
                           * 60.0 / std::max (bpm, 1.0), (double) StutterFx::kSeconds);
    if (on (Fx::Resonator))
        t += (double) clamp (v[pid::ResoDecay], 0.05f, 10.0f) * 1.1;
    if (on (Fx::Spectral))
    {
        if (v[pid::SpecFreeze] > 0.5f) return 90.0;
        // a blurred magnitude keeps 0.97 sqrt (blur) of itself each hop
        const double keep = 0.97 * std::sqrt ((double) clamp01 (v[pid::SpecBlur]));
        const double hops = keep > 0.001 ? std::log (0.001) / std::log (keep) : 0.0;
        t += (double) (SpectralFx::kSize + SpectralFx::kHop * hops) / 22050.0;     // (at the lowest rate the hops are longest)
    }
    return std::min (t, 90.0);
}

} // namespace cno
