// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - the effects: a pool of stereo effects, up to eight of them in a rack in any order,
// plus the master limiter. Everything here runs at the host sample rate.
#pragma once

#include "Filter.h"
#include "Halfband.h"
#include "Params.h"
#include <complex>
#include <vector>

namespace cno
{

namespace Fx { enum : int { Distortion, Filter, Hyper, Chorus, Flanger, Phaser, Delay, Reverb, Eq, Compressor, Multiband,
                            // came with the rack (ids are saved: only ever add at the end)
                            Stereo, Tremolo, Rotary, Tape, Lofi, Transient, Shifter, Pitch, Vowel, Grains, Stutter, Resonator, Spectral,
                            Count }; }

inline const char* fxName (int fx) noexcept
{
    static const char* const n[Fx::Count] = { "Distortion", "Filter", "Hyper", "Chorus", "Flanger", "Phaser",
                                              "Delay", "Reverb", "EQ", "Compressor", "Multiband",
                                              "Stereo", "Tremolo", "Rotary", "Tape", "Lo-fi", "Transient", "Shifter", "Pitch",
                                              "Vowel", "Grains", "Stutter", "Resonator", "Spectral" };
    return n[clampi (fx, 0, Fx::Count - 1)];
}

inline const char* fxId (int fx) noexcept
{
    static const char* const n[Fx::Count] = { "distortion", "filter", "hyper", "chorus", "flanger", "phaser",
                                              "delay", "reverb", "eq", "compressor", "multiband",
                                              "stereo", "tremolo", "rotary", "tape", "lofi", "transient", "shifter", "pitch",
                                              "vowel", "grains", "stutter", "resonator", "spectral" };
    return n[clampi (fx, 0, Fx::Count - 1)];
}

// The kinds the pool is sorted into.
namespace FxKind { enum : int { Drive, FilterEq, Modulation, SpaceTime, PitchTone, Dynamics, Count }; }

inline const char* fxKindName (int kind) noexcept
{
    static const char* const n[FxKind::Count] = { "Drive", "Filter & EQ", "Modulation", "Space & time", "Pitch & tone", "Level & width" };
    return n[clampi (kind, 0, FxKind::Count - 1)];
}

inline int fxKind (int fx) noexcept
{
    static const int k[Fx::Count] = { FxKind::Drive, FxKind::FilterEq, FxKind::Modulation, FxKind::Modulation, FxKind::Modulation,
                                      FxKind::Modulation, FxKind::SpaceTime, FxKind::SpaceTime, FxKind::FilterEq, FxKind::Dynamics,
                                      FxKind::Dynamics,
                                      FxKind::Dynamics, FxKind::Modulation, FxKind::Modulation, FxKind::Drive, FxKind::Drive,
                                      FxKind::Dynamics, FxKind::PitchTone, FxKind::PitchTone, FxKind::FilterEq, FxKind::SpaceTime,
                                      FxKind::SpaceTime, FxKind::PitchTone, FxKind::PitchTone };
    return k[clampi (fx, 0, Fx::Count - 1)];
}

// What an effect does, in a line.
inline const char* fxBlurb (int fx) noexcept
{
    static const char* const b[Fx::Count] = {
        "Shapes the wave: soft and hard clipping, tube, tape, folding, crushing.",
        "A filter over the whole mix, after the voices.",
        "Thickens the mix with up to seven detuned copies.",
        "A wavering copy beside the sound, for width and shimmer.",
        "A short sweeping echo with feedback: the jet-plane whoosh.",
        "Moving notches through the spectrum.",
        "Echoes, free or locked to the tempo, stereo or ping-pong.",
        "A room, hall or endless wash around the sound.",
        "Three bands of tone: low shelf, a bell in the middle, high shelf.",
        "Evens out the level: loud parts down, then made up.",
        "Three bands squeezed and lifted on their own, for a dense, loud sound.",
        "Narrows or widens the stereo image, makes the bass mono, pans the whole.",
        "The level rises and falls, free or with the tempo; out of step on each side it pans.",
        "A spinning speaker: horn and drum turning slow or fast, with their own pace.",
        "Wobbling, saturated, darkened like a worn tape, with hiss under the music.",
        "A lower sample rate and fewer bits, with a jittering clock and crackle.",
        "Makes the start of each note hit harder or softer, and its ring longer or shorter.",
        "Moves every frequency by the same number of hertz, or rings against a tone.",
        "A copy shifted in pitch; fed back, it climbs or falls in steps.",
        "Three formant peaks that sing a vowel, moved by their own LFO or the level.",
        "Small grains of the recent past, scattered, pitched and held.",
        "Repeats a slice in time with the song, by chance, falling away or dropping in pitch.",
        "Tuned strings the sound rings through, on the keys played or on one note.",
        "Smears and freezes the spectrum, tilts and moves it." };
    return b[clampi (fx, 0, Fx::Count - 1)];
}

// The effects of every build before the rack (1.0 to 1.2), all of them always there.
constexpr int kFxLegacy = 11;

// The effect a saved id names, or -1.
inline int fxFromId (const std::string& id) noexcept
{
    for (int fx = 0; fx < Fx::Count; ++fx)
        if (id == fxId (fx)) return fx;
    return -1;
}

// Parameter id of each effect's on/off switch.
inline int fxOnParam (int fx) noexcept
{
    static const int p[Fx::Count] = { pid::DistOn, pid::FxfOn, pid::HyperOn, pid::ChorusOn, pid::FlangerOn, pid::PhaserOn,
                                      pid::DelayOn, pid::ReverbOn, pid::EqOn, pid::CompOn, pid::MbOn,
                                      pid::StereoOn, pid::TremOn, pid::RotOn, pid::TapeOn, pid::LofiOn, pid::TransOn, pid::ShiftOn,
                                      pid::PitchOn, pid::VowelOn, pid::GrainOn, pid::StutOn, pid::ResoOn, pid::SpecOn };
    return p[clampi (fx, 0, Fx::Count - 1)];
}

// Each effect's parameters are one run of ids, its on/off switch first.
inline int fxParamCount (int fx) noexcept
{
    static const int c[Fx::Count] = { 6, 7, 6, 6, 6, 7, 9, 9, 8, 7, 9,
                                      pid::TremOn - pid::StereoOn, pid::RotOn - pid::TremOn, pid::TapeOn - pid::RotOn,
                                      pid::LofiOn - pid::TapeOn, pid::TransOn - pid::LofiOn, pid::ShiftOn - pid::TransOn,
                                      pid::PitchOn - pid::ShiftOn, pid::VowelOn - pid::PitchOn, pid::GrainOn - pid::VowelOn,
                                      pid::StutOn - pid::GrainOn, pid::ResoOn - pid::StutOn, pid::SpecOn - pid::ResoOn,
                                      pid::Count - pid::SpecOn };
    return c[clampi (fx, 0, Fx::Count - 1)];
}

// The effect a parameter belongs to, or -1.
inline int fxOfParam (int id) noexcept
{
    for (int fx = 0; fx < Fx::Count; ++fx)
        if (id >= fxOnParam (fx) && id < fxOnParam (fx) + fxParamCount (fx)) return fx;
    return -1;
}

// The order effects take when nothing else says where they go (the fixed order of 1.0 to 1.2
// for the first eleven).
inline const uint8_t* fxUsualOrder() noexcept
{
    static const uint8_t o[Fx::Count] = { Fx::Distortion, Fx::Tape, Fx::Lofi, Fx::Transient, Fx::Filter, Fx::Vowel,
                                          Fx::Shifter, Fx::Pitch, Fx::Resonator, Fx::Hyper, Fx::Chorus, Fx::Flanger,
                                          Fx::Phaser, Fx::Tremolo, Fx::Rotary, Fx::Stutter, Fx::Grains, Fx::Delay,
                                          Fx::Spectral, Fx::Reverb, Fx::Eq, Fx::Compressor, Fx::Multiband, Fx::Stereo };
    return o;
}

// The rack: the effects a sound uses, up to kRackSlots of them, in the order the signal runs
// through them. Each effect is in it at most once. Plain data, travels through a Mailbox.
constexpr int kRackSlots = 8;

struct FxRack
{
    uint8_t count = 0;
    uint8_t slot[kRackSlots] {};

    // The rack of a new sound: eight of the effects of 1.0 to 1.2, all off.
    FxRack() noexcept
    {
        for (int fx : { Fx::Distortion, Fx::Filter, Fx::Chorus, Fx::Phaser, Fx::Delay, Fx::Reverb, Fx::Eq, Fx::Compressor })
            slot[count++] = (uint8_t) fx;
    }

    static FxRack empty() noexcept { FxRack r; r.count = 0; std::fill (r.slot, r.slot + kRackSlots, (uint8_t) 0); return r; }

    // Up to kRackSlots effects out of `order` (n of them), the highest `rank` first (ties: the
    // earlier in `order`), in `order`'s sequence. An effect ranked 0 or less is left out.
    static FxRack choose (const uint8_t* order, int n, const int* rank) noexcept
    {
        uint8_t byRank[Fx::Count];
        int m = 0;
        bool seen[Fx::Count] {};
        for (int i = 0; i < n; ++i)
            if (order[i] < Fx::Count && ! seen[order[i]] && rank[order[i]] > 0) { byRank[m++] = order[i]; seen[order[i]] = true; }
        std::stable_sort (byRank, byRank + m, [rank] (uint8_t a, uint8_t b) { return rank[a] > rank[b]; });
        bool take[Fx::Count] {};
        for (int i = 0; i < std::min (m, kRackSlots); ++i) take[byRank[i]] = true;
        FxRack r = empty();
        for (int i = 0; i < n; ++i)
            if (order[i] < Fx::Count && take[order[i]]) { r.slot[r.count++] = order[i]; take[order[i]] = false; }
        return r;
    }

    // `base`, with every effect that `values` switch on in it: those of `base` first, in its order,
    // then the others where the usual order puts them; effects of `base` that are off make room
    // when the rack is full.
    static FxRack holdingOn (const FxRack& base, const float* values) noexcept
    {
        uint8_t order[Fx::Count];
        const int n = withTheRest (base, order);
        int rank[Fx::Count] {};
        for (int i = 0; i < n; ++i) rank[order[i]] = base.contains (order[i]) ? 1 : 0;
        for (int fx = 0; fx < Fx::Count; ++fx)
            if (values[fxOnParam (fx)] > 0.5f) rank[fx] = 2;
        return choose (order, n, rank);
    }

    // `base` with `fx` in it as well, where holdingOn would put it. In a full rack it takes the
    // place of an effect that `values` leave off (the last of them, as holdingOn chooses); when
    // every slot holds an effect that is on there is no room, and `base` comes back as it was.
    // An effect of `base` that is on is never taken out.
    static FxRack adding (const FxRack& base, int fx, const float* values) noexcept
    {
        if (fx < 0 || fx >= Fx::Count || base.contains (fx))
            return base;
        uint8_t order[Fx::Count];
        const int n = withTheRest (base, order);
        int rank[Fx::Count] {};
        for (int i = 0; i < n; ++i)
            if (base.contains (order[i])) rank[order[i]] = values[fxOnParam (order[i])] > 0.5f ? 3 : 1;
        rank[fx] = 2;
        const FxRack r = choose (order, n, rank);
        return r.contains (fx) ? r : base;
    }

    bool contains (int fx) const noexcept { return indexOf (fx) >= 0; }
    int indexOf (int fx) const noexcept
    {
        for (int i = 0; i < count && i < kRackSlots; ++i)
            if (slot[i] == fx) return i;
        return -1;
    }

    bool isValid() const noexcept
    {
        if (count > kRackSlots) return false;
        bool seen[Fx::Count] {};
        for (int i = 0; i < count; ++i)
        {
            if (slot[i] >= Fx::Count || seen[slot[i]]) return false;
            seen[slot[i]] = true;
        }
        return true;
    }

    bool operator== (const FxRack& o) const noexcept
    {
        return count == o.count && std::equal (slot, slot + count, o.slot);
    }
    bool operator!= (const FxRack& o) const noexcept { return ! (*this == o); }

private:
    // Every effect, in an order of `base`'s effects first, in base's order, and each of the others
    // after the last effect already placed that comes before it in the usual order. Returns how
    // many: all of them.
    static int withTheRest (const FxRack& base, uint8_t* order) noexcept
    {
        int n = 0;
        bool listed[Fx::Count] {};
        for (int i = 0; i < base.count && i < kRackSlots; ++i)
            if (base.slot[i] < Fx::Count && ! listed[base.slot[i]]) { order[n++] = base.slot[i]; listed[base.slot[i]] = true; }
        for (int u = 0; u < Fx::Count; ++u)
        {
            const uint8_t fx = fxUsualOrder()[u];
            if (listed[fx]) continue;
            int at = 0;
            for (int k = 0; k < u; ++k)
                for (int i = 0; i < n; ++i)
                    if (order[i] == fxUsualOrder()[k]) at = std::max (at, i + 1);
            std::copy_backward (order + at, order + n, order + n + 1);
            order[at] = fx;
            ++n;
            listed[fx] = true;
        }
        return n;
    }
};

// What the effects may know about the song and the keys, chunk by chunk.
struct FxContext
{
    double bpm = 120.0;
    double ppq = 0.0;                   // the song position at the start of the chunk, in quarter notes
    bool playing = false;               // whether ppq is the host's (otherwise the effects keep time themselves)
    int numHeld = 0;                    // keys held or ringing, latest first
    float heldPitch[4] {};              // as notes (tuning applied)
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

// A state-variable filter integrated by the trapezoidal rule (A. Simper's linear trapezoidal
// SVF), in double. Held still, it answers as the Biquad of the same name and settings does, but
// for rounding. Its state is that of two integrators, which keeps its meaning when the settings
// move, so a filter retuned every few samples (by a square LFO, say) does not pump energy into
// itself as a direct-form biquad does: Vowel's formants and the EQ's mid band, both biquads, ran
// away to infinity that way.
//
// The peak and the band-pass weigh the band by the damping k (m1). When k rises (Q turned down, or
// the gain of the peak), what the state holds was built up under the smaller k, and the output
// rose with k at once, up to 27 dB over either end held still, dying away only at the new
// damping. So when k rises the state is scaled down by as much: the output carries on at the
// level it had and settles from there. (Never up: that pumps energy in. And both states, as the
// energy swings between them: scaling the band alone left 20 dB of the jump.)
struct Svf
{
    double a1 = 1.0, a2 = 0.0, a3 = 0.0;    // from the frequency and the damping
    double m0 = 1.0, m1 = 0.0, m2 = 0.0;    // how much of the input, the band and the low pass make the output
    double ic1 = 0.0, ic2 = 0.0;
    double k = 0.0;                         // the damping it is tuned to (0: not yet tuned)

    void reset() noexcept { ic1 = ic2 = 0.0; }
    float tick (float x) noexcept
    {
        const double v0 = x, v3 = v0 - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        return (float) (m0 * v0 + m1 * v1 + m2 * v2);
    }
    void copyCoefs (const Svf& o) noexcept { damp (o.k); a1 = o.a1; a2 = o.a2; a3 = o.a3; m0 = o.m0; m1 = o.m1; m2 = o.m2; }

    void setBandpass (float freq, float q, float sr) noexcept;              // 0 dB at the centre
    void setPeak (float freq, float q, float gainDb, float sr) noexcept;
    void setLowShelf (float freq, float gainDb, float sr) noexcept;
    void setHighShelf (float freq, float gainDb, float sr) noexcept;

private:
    void tune (double g, double damping) noexcept;      // g = tan (pi f / rate), damping = 1 / q
    void damp (double to) noexcept { if (k > 0.0 && to > k) { ic1 *= k / to; ic2 *= k / to; } k = to; }
};

// A value that moves to each new setting by the end of the control tick it was set in, however
// the tick is cut into calls (see FxChain::process): begin() with the setting at the start of each
// call, next() for each sample, end() after the call.
struct FxRamp
{
    float cur = 0.0f, target = 0.0f, step = 0.0f;
    bool fresh = true;
    void begin (float to, int ramp, int n) noexcept
    {
        if (fresh || ! std::isfinite (cur)) { cur = to; fresh = false; }
        target = to;
        step = (to - cur) / (float) std::max ({ ramp, n, 1 });
    }
    float next() noexcept { cur += step; return cur; }
    void end (int ramp, int n) noexcept { if (ramp <= n) cur = target; }
};

// A biquad in double, for corners far below the sample rate.
struct BiquadD
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;
    void butterworth (double freq, double rate, bool high) noexcept;
    void reset() noexcept { z1 = z2 = 0.0; }
    double tick (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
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
    BiquadD split[2][2][2];                  // [side][below, above][section]: the crossover at 150 Hz
    bool fresh = true;
};

class FlangerFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    float sr = 48000.0f;
    double phase = 0.0;                      // (as the chorus's)
    DelayLine line[2];
    FxRamp depth, offset;                    // (they move where the delay is read: glided, not stepped each tick)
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
    double time[2] {};                       // (double: a float glide stalled short of a long time, the sum no longer changing)
    float lpState[2] {}, hpState[2] {};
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
    Svf band[2][3];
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
    void process (float* l, float* r, int n, const float* v, int ramp = 0) noexcept;     // ramp: as FxChain::process
private:
    float sr = 48000.0f;
    DelayLine line[2];
    double phase[7] {};                      // (as the chorus's)
    float dimPhase = 0.0f;
    FxRamp scale[7];                         // each voice's sweep, in samples (glided: it moves where the voice is read)
    FxRamp speed;                            // the sweeps' pace, in turns a sample (glided: a step in it is a step in pitch)
    FxRamp voiceL[7], voiceR[7];             // each voice's share of the left and of the right (glided: VOICES changes them all)
    FxRamp wetMix;                           // MIX, which the wet's two gains are worked out from (see Effects.cpp)
    float low[2] {};                         // the wet below the frequency where the voices part
};

// ---------------------------------------------------------------------------------------------
// The effects that came with the rack (MoreEffects.cpp)
// ---------------------------------------------------------------------------------------------

class StereoFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f, monoAt = -1.0f;
    BiquadD side[2];
    FxRamp width, gainL, gainR;
};

class TremoloFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept { phase = 0.0; depth.fresh = true; }
    void process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept;
private:
    float sr = 48000.0f;
    double phase = 0.0;
    FxRamp depth;
};

class RotaryFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f;
    Biquad split[2][2];                     // [low, high][stage]
    DelayLine line[2];                      // [drum, horn]
    double phase[2] {};                     // [drum, horn], in turns
    float speed[2] {};                      // turns a second
    bool fresh = true;
    FxRamp mix, drive, depth;
};

class TapeFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f;
    HalfbandUp up[2];
    HalfbandDown down[2];
    float os[2][kMaxChunk * 2];
    DelayLine line[2];
    Biquad bump[2];
    float loss[2][2] {}, hissLp[2] {}, env = 0.0f, wowSlow = 0.0f, wowTarget = 0.0f;
    int wowLeft = 0;
    double wowPhase = 0.0, flutterPhase = 0.0;
    Rng rng;
    FxRamp sat, mix, wowDepth, flutterDepth;
};

class LofiFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f;
    double clock = 0.0;
    float held[2] {}, tone[2][2] {}, click = 0.0f, env = 0.0f, jitterNow = 0.0f;
    Rng rng;
    FxRamp mix;
};

class TransientFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept { fast = slowAtk = slowRel = 0.0f; out.fresh = mix.fresh = true; }
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f, fast = 0.0f, slowAtk = 0.0f, slowRel = 0.0f;
    FxRamp out, mix;
};

// Niemitalo's pair of all-pass chains, whose outputs stay a quarter cycle apart from 20 Hz up at
// 48 kHz (at higher rates every delay is stretched, so the band starts where it does at 48 kHz).
class QuadraturePair
{
public:
    void prepare (float sampleRate) noexcept;
    void reset() noexcept;
    void tick (float x, float& inPhase, float& quarter) noexcept;
private:
    static constexpr int kMaxStretch = 8;
    float xs[2][4][2 * kMaxStretch] {}, ys[2][4][2 * kMaxStretch] {}, lag[kMaxStretch] {};
    int stretch = 1, pos = 0, lagPos = 0;
};

class ShifterFx
{
public:
    void prepare (float sampleRate) noexcept;
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f;
    QuadraturePair pair[2];
    double phase[2] {};
    float last[2] {};
    FxRamp mix;
};

class PitchFx
{
public:
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
private:
    float sr = 48000.0f;
    DelayLine line[2];
    double phase = 0.0;
    float last[2] {}, tone[2] {};
    FxRamp mix, grain;
};

class VowelFx
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
    // Formant k (0 to 2) at a place from 0 (A) to 4 (U): its frequency and level.
    static void formant (float place, int k, float& hz, float& db) noexcept;
private:
    void tune (const float* v) noexcept;
    float sr = 48000.0f, env = 0.0f, makeup = 1.0f;
    double lfo = 0.0;
    Svf band[2][3];
    float gain[3] {};
    int stepLeft = 0;
    FxRamp mix;
};

class GrainsFx
{
public:
    static constexpr float kSeconds = 4.0f;
    static double timeSeconds (const float* v, double bpm) noexcept;   // how far back the grains start
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept;
private:
    // (norm: the share of the overlap it was born into, kept for its whole life)
    struct Grain { double back = 0.0; int age = 0, length = 0; float gl = 1.0f, gr = 1.0f, norm = 1.0f; bool live = false; };
    static constexpr int kMaxGrains = 32;
    float sr = 48000.0f, last[2] {};
    DelayLine line[2];
    Grain grains[kMaxGrains];
    double untilNext = 0.0;
    float heard = 0.0f;                     // how loud what has gone into the line lately is
    int heardFor = 0;                       // samples in a row of something heard going into the line (to the line's length)
    bool held = false;                      // the line holds enough of the sound to freeze
    float coming = 0.0f;                    // how loud what comes in is (as `heard`, without what is fed back)
    float comingPeak = 0.0f;                // the loudest `coming` has been over those samples
    int rising = 0;                         // samples for which a frozen line still takes a louder sound in (see MoreEffects.cpp)
    Rng rng;
    FxRamp mix;
};

class StutterFx
{
public:
    static constexpr float kSeconds = 8.0f;
    static double sliceBeats (const float* v, double bpm) noexcept;    // one slice, made to fit the buffer
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept;
private:
    float sr = 48000.0f;
    DelayLine line[2];
    double ownBeats = 0.0;                  // the time kept here while the song is not playing
    int64_t segment = INT64_MIN;            // the segment the decision below is for
    bool stuttering = false;
    FxRamp mix;
};

class ResonatorFx
{
public:
    static constexpr int kStrings = 4;
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept;
private:
    float sr = 48000.0f, root = -1.0f;            // the note the strings are tuned on (-1: none yet)
    DelayLine line[kStrings];
    float period[kStrings] {}, lp[kStrings] {}, low[kStrings][2] {};   // (low: each string's two DC blockers on the way in)
    float readAt[kStrings] {}, readTo[kStrings] {};     // how far back each line is read, and where that is gliding to
    float tunedFor[kStrings][3] {};                     // the period, low-pass and decay readTo was worked out for
    BiquadD outHigh[2];                                 // the strings' sum on its way out, rid of what a retuning leaves at 0 Hz
    float outHighAt = 0.0f;                             // the frequency outHigh is set to (0: not set yet)
    bool fresh = true;
    FxRamp mix;
};

// A short-time spectrum of each side, 2048 points every 512 samples: its wet signal is one frame
// (2048 samples) late. The dry signal is not delayed. The two sides share one FFT each way (left as
// the real part, right as the imaginary), and each bin keeps its phase, when nothing moves it, by
// being scaled to its new size: half as many FFTs as one per side, and no cos or sin per bin.
class SpectralFx
{
public:
    static constexpr int kSize = 2048, kHop = 512, kBins = kSize / 2 + 1;
    void prepare (float sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept;
    static int latency() noexcept { return kSize; }
private:
    void analyse() noexcept;                                            // the window of both sides into bins[0] and bins[1]
    bool frame (int channel, const float* v, bool louder) noexcept;    // true: frozen, it has taken a frame to hold
    void synthesise() noexcept;                                         // bins[0] and bins[1] back, added into `out`
    void transform (bool inverse) noexcept;                             // `buf` in place, not scaled
    float sr = 48000.0f;
    std::vector<float> window, in[2], out[2], mag[2], freq[2], lastPhase[2], synthPhase[2], newMag, newFreq, tiltGain;
    std::vector<std::complex<float>> buf, bins[2], twiddle, unit;      // (unit: each bin's phase as a point on the circle)
    std::vector<int> reversed;                                          // each index with its bits the other way round
    float gainTilt = 0.0f, gainBinHz = 0.0f;                            // what tiltGain was worked out for (0 Hz: not yet)
    int fill = 0;                           // samples since the last frame
    int pos = 0;                            // where the next sample goes in the rings
    bool fresh[2] { true, true };           // no frame analysed yet since the reset
    int heardFor[2] {};                     // frames in a row whose newest hop held something
    bool held[2] {};                        // the frame in `mag` is one worth freezing
    double heldLevel = 0.0;                 // how loud the two windows were when a frozen frame was last taken
    int rising[2] {};                       // frames for which a louder one still takes a frozen frame's place (see MoreEffects.cpp)
    FxRamp mix;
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
    // An effect runs while it is in the rack and switched on. One that leaves the rack fades out
    // where it was, as one switched off does, while one that comes in fades in.
    void process (float* l, float* r, int n, const float* values, const FxRack& rack, const FxContext& context, int ramp = 0) noexcept;

    // Longest tail the current settings can produce, in seconds.
    static double tailSeconds (const float* values, const FxRack& rack, double bpm) noexcept;

    float compressorReductionDb() const noexcept { return compressor.gainReductionDb(); }

private:
    void run (int fx, float* l, float* r, int n, const float* v, const FxContext& context, int ramp) noexcept;
    void resetOne (int fx) noexcept;
    void follow (const FxRack& rack) noexcept;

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
    StereoFx     stereo;
    TremoloFx    tremolo;
    RotaryFx     rotary;
    TapeFx       tape;
    LofiFx       lofi;
    TransientFx  transient;
    ShifterFx    shifter;
    PitchFx      pitch;
    VowelFx      vowel;
    GrainsFx     grains;
    StutterFx    stutter;
    ResonatorFx  resonator;
    SpectralFx   spectral;

    float active[Fx::Count] {};          // 0..1 fade used when an effect is switched on or off
    bool fresh = true;                   // just prepared or reset: each effect starts as it is set, with no fade
    FxRack rack = FxRack::empty();       // the rack as last processed
    uint8_t runs[Fx::Count] {};          // what is processed: the rack, with any effects leaving it where they were
    int numRuns = 0;
    float dryL[kMaxChunk], dryR[kMaxChunk];
};

} // namespace cno
