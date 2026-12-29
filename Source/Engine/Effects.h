// Cnoidal engine - the effects rack. Eleven stereo effects that can be reordered freely,
// plus the master limiter. Everything here runs at the host sample rate.
#pragma once

#include "Filter.h"
#include "Halfband.h"
#include "Params.h"
#include <vector>

namespace cno
{

namespace Fx { enum : int { Distortion, Filter, Hyper, Chorus, Flanger, Phaser, Delay, Reverb, Eq, Compressor, Multiband, Count }; }

inline const char* fxName (int fx) noexcept
{
    static const char* const n[Fx::Count] = { "Distortion", "Filter", "Hyper", "Chorus", "Flanger", "Phaser",
                                              "Delay", "Reverb", "EQ", "Compressor", "Multiband" };
    return n[clampi (fx, 0, Fx::Count - 1)];
}

inline const char* fxId (int fx) noexcept
{
    static const char* const n[Fx::Count] = { "distortion", "filter", "hyper", "chorus", "flanger", "phaser",
                                              "delay", "reverb", "eq", "compressor", "multiband" };
    return n[clampi (fx, 0, Fx::Count - 1)];
}

// Parameter id of each effect's on/off switch.
inline int fxOnParam (int fx) noexcept
{
    static const int p[Fx::Count] = { pid::DistOn, pid::FxfOn, pid::HyperOn, pid::ChorusOn, pid::FlangerOn, pid::PhaserOn,
                                      pid::DelayOn, pid::ReverbOn, pid::EqOn, pid::CompOn, pid::MbOn };
    return p[clampi (fx, 0, Fx::Count - 1)];
}

// Processing order of the rack (plain data, travels through a Mailbox).
struct FxOrder
{
    uint8_t slot[Fx::Count];
    FxOrder() noexcept { for (int i = 0; i < Fx::Count; ++i) slot[i] = (uint8_t) i; }

    bool isValid() const noexcept
    {
        bool seen[Fx::Count] {};
        for (int i = 0; i < Fx::Count; ++i)
        {
            if (slot[i] >= Fx::Count || seen[slot[i]]) return false;
            seen[slot[i]] = true;
        }
        return true;
    }
};

// ---------------------------------------------------------------------------------------------
// Building blocks
// ---------------------------------------------------------------------------------------------
class DelayLine
{
public:
    void resize (int minSamples)
    {
        int n = 16;
        while (n < minSamples + 8) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        pos = 0;
        filled = n;
    }
    void clear() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); filled = size(); }
    // What the line holds is silence from now on, without clearing it: a reset on the audio thread
    // does not have to clear megabytes in one block (a delay line of four seconds at 384 kHz).
    void forget() noexcept { filled = 0; }
    int  size() const noexcept { return (int) buf.size(); }
    int capacity() const noexcept { return mask - 4; }

    void write (float v) noexcept
    {
        pos = (pos + 1) & mask;
        buf[(size_t) pos] = v;
        if (filled <= mask) ++filled;
    }

    // `back` samples behind the most recent write (>= 0); what was written before forget() is silence.
    float at (int back) const noexcept { return back < filled ? buf[(size_t) ((pos - back) & mask)] : 0.0f; }

    // delay in samples behind the most recent write (>= 0).
    float readInt (int delay) const noexcept { return at (delay); }

    float readLinear (float delay) const noexcept
    {
        const int i = (int) delay;
        const float f = delay - (float) i;
        const float a = at (i), b = at (i + 1);
        return a + (b - a) * f;
    }

    float readCubic (float delay) const noexcept        // needs delay >= 1
    {
        const int i = (int) delay;
        const float f = delay - (float) i;
        const float t[4] = { at (i - 1), at (i), at (i + 1), at (i + 2) };
        return hermite (t + 1, f);
    }

private:
    std::vector<float> buf;
    int mask = 0, pos = 0;
    int filled = 0;                     // samples written since forget(), up to the size: the rest is silence
};

struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }
    float tick (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void copyCoefs (const Biquad& o) noexcept { b0 = o.b0; b1 = o.b1; b2 = o.b2; a1 = o.a1; a2 = o.a2; }

    void setLowpass (float freq, float q, float sr) noexcept;
    void setHighpass (float freq, float q, float sr) noexcept;
    void setPeak (float freq, float q, float gainDb, float sr) noexcept;
    void setLowShelf (float freq, float gainDb, float sr) noexcept;
    void setHighShelf (float freq, float gainDb, float sr) noexcept;
};

// ---------------------------------------------------------------------------------------------
class DistortionFx
{
public:
    void prepare (float sampleRate) noexcept;
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    float sr = 48000.0f;
    HalfbandUp up[2];
    HalfbandDown down[2];
    float os[2][kMaxChunk * 2];
    float tone[2] {}, dcX[2] {}, dcY[2] {}, hold[2] {};
    float holdPhase = 1.0f, mixPrev = 0.0f, gainPrev = 1.0f, prePrev = 1.0f;
    bool fresh = true;
};

class CompressorFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept { gr = 0.0f; }
    void process (float* l, float* r, int n, const float* v) noexcept;
    float gainReductionDb() const noexcept { return gr; }
private:
    float sr = 48000.0f, gr = 0.0f;
};

class MultibandFx
{
public:
    void prepare (float sampleRate) noexcept;
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v) noexcept;
private:
    float sr = 48000.0f;
    Biquad lp1[2][2], hp1[2][2], lp2[2][2], hp2[2][2], apLp[2][2], apHp[2][2];
    float env[3] {}, gain[3] { 1.0f, 1.0f, 1.0f }, gainStep[3] {};
    int stepLeft = 0;                   // samples left in the current 16-sample step (counted across host blocks)
    bool fresh = true;                  // after a reset each band starts at its gain, not ramped there from 1
};

class ChorusFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    float sr = 48000.0f, delayPrev = 0.0f, depthPrev = 0.0f;
    double phase = 0.0;                      // (double: a slow sweep at a high rate moves by less than a float can add)
    DelayLine line[2];
    bool fresh = true;
};

class FlangerFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v) noexcept;
private:
    float sr = 48000.0f;
    double phase = 0.0;                      // (as the chorus's)
    DelayLine line[2];
};

class PhaserFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    float sr = 48000.0f;
    double phase = 0.0;                      // (double: a sweep advanced in pieces must land where it does whole)
    float z[2][6] {}, last[2] {}, coef[2] {};
    bool fresh = true;                  // after a reset the all-pass starts where it is set, not swept there from 0
};

class DelayFx
{
public:
    static constexpr float kMaxSeconds = 4.0f;
    static double timeSeconds (const float* v, double bpm) noexcept;   // the delay time the settings ask for
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, double bpm) noexcept;
private:
    float sr = 48000.0f;
    DelayLine line[2];
    float time[2] {}, lpState[2] {}, hpState[2] {};
    bool fresh = true;
};

class ReverbFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v) noexcept;
private:
    static constexpr int kLines = 16, kDiffusers = 6;
    float sr = 48000.0f;
    DelayLine pre[2], diff[2][kDiffusers], line[2][kLines];
    float damp[2][kLines] {}, lfoPhase[kLines] {}, sizeSmooth = 1.0f, preSmooth = 0.0f;
    // The quarter-cycle pair, its delays stretched to `stretch` samples a step at high rates:
    // [side][section][the last 2 * stretch inputs / outputs], and the left side's lag.
    static constexpr int kMaxStretch = 8;
    float quadX[2][4][2 * kMaxStretch] {}, quadY[2][4][2 * kMaxStretch] {}, quadLag[kMaxStretch] {};
    int stretch = 1, quadPos = 0, lagPos = 0;
    float lowState[2] {}, highState[2] {};
    // The bass crossover sits far below the sample rate, where a float biquad's rounding is
    // amplified a few thousand times (enough for the last bit of the input to change the output at
    // -100 dB), so it runs in double.
    struct Section
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;
        void set (double freq, double rate, bool high) noexcept;
        void reset() noexcept { z1 = z2 = 0.0; }
        double tick (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    Section bassLp[2], bassHp[2][2];         // [stage], [side][stage]
    bool fresh = true;
};

class EqFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v) noexcept;
private:
    float sr = 48000.0f;
    Biquad band[2][3];
};

class FilterFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept { filter.reset(); }
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    MultiFilter filter;
    std::vector<float> comb[2];
    float dry[2][kMaxChunk];
};

class HyperFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v) noexcept;
private:
    float sr = 48000.0f;
    DelayLine line[2];
    double phase[7] {};                      // (as the chorus's)
    float dimPhase = 0.0f;
};

class LimiterFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; gain = 1.0f; }
    void process (float* l, float* r, int n) noexcept;
    float currentGain() const noexcept { return gain; }
private:
    float sr = 48000.0f, gain = 1.0f;
};

// ---------------------------------------------------------------------------------------------
class FxChain
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;

    // values: the full parameter array (real values, already modulated). n <= kMaxChunk.
    // ramp: the samples from here to the end of the control tick these values belong to (0: n).
    // The effects that ramp to new values arrive at the end of the tick, and a block that ends
    // before the tick does goes only part of the way: so the host's block size changes nothing.
    void process (float* l, float* r, int n, const float* values, const FxOrder& order, double bpm, int ramp = 0) noexcept;

    // Longest tail the current settings can produce, in seconds.
    static double tailSeconds (const float* values, double bpm) noexcept;

    float compressorReductionDb() const noexcept { return compressor.gainReductionDb(); }

private:
    void run (int fx, float* l, float* r, int n, const float* v, double bpm, int ramp) noexcept;
    void resetOne (int fx) noexcept;

    float sr = 48000.0f;
    DistortionFx distortion;
    FilterFx     filter;
    HyperFx      hyper;
    ChorusFx     chorus;
    FlangerFx    flanger;
    PhaserFx     phaser;
    DelayFx      delay;
    ReverbFx     reverb;
    EqFx         eq;
    CompressorFx compressor;
    MultibandFx  multiband;

    float active[Fx::Count] {};          // 0..1 fade used when an effect is switched on or off
    bool fresh = true;                   // just prepared or reset: each effect starts as it is set, with no fade
    float dryL[kMaxChunk], dryR[kMaxChunk];
};

} // namespace cno
