// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Oscillator.h"

namespace cno
{

// =============================================================================================
std::shared_ptr<SampleData> SampleData::create (std::string name, std::string source, double sampleRate,
                                                const float* left, const float* right, int numFrames, bool seamless)
{
    auto s = std::make_shared<SampleData>();
    s->name = std::move (name);
    s->source = std::move (source);
    s->sampleRate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    s->numFrames = std::max (0, numFrames);
    s->numChannels = right != nullptr ? 2 : 1;

    for (int c = 0; c < s->numChannels; ++c)
    {
        const float* src = c == 0 ? left : right;
        s->ch[0][c].assign ((size_t) s->numFrames + 2 * kPad, 0.0f);
        if (src != nullptr)
            for (int i = 0; i < s->numFrames; ++i)
                s->ch[0][c][(size_t) (i + kPad)] = std::isfinite (src[i]) ? clamp (src[i], -kMaxLevel, kMaxLevel) : 0.0f;   // a float file can hold anything
    }

    // The guards around a seamless loop hold the audio from its other end, so a read across the
    // seam interpolates between real neighbours and not towards silence.
    s->seamless = seamless && s->numFrames >= 2 * kPad;
    const auto wrapGuards = [s] (std::vector<float>& v, int frames)
    {
        if (! s->seamless || frames < kPad) return;
        for (int g = 0; g < kPad; ++g)
        {
            v[(size_t) g] = v[(size_t) (frames + g)];                   // before the start: the end
            v[(size_t) (frames + kPad + g)] = v[(size_t) (kPad + g)];   // after the end: the start
        }
    };
    for (int c = 0; c < s->numChannels; ++c)
        wrapGuards (s->ch[0][c], s->numFrames);

    // Octave-reduced copies: a linear-phase low-pass (Kaiser-windowed sinc, pass band to 0.19 fs,
    // stop band from 0.25 fs) followed by dropping every other frame.
    constexpr int M = 47, taps = 2 * M + 1;
    static const std::array<float, taps> fir = []
    {
        auto bessel = [] (double x)
        {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 40; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
            return sum;
        };
        std::array<float, taps> h {};
        const double fc = 0.22, beta = 8.5, norm = bessel (beta);
        double total = 0.0;
        for (int n = 0; n < taps; ++n)
        {
            const double x = (double) (n - M);
            const double sinc = x == 0.0 ? 2.0 * fc : std::sin (kTwoPi * fc * x) / (kPi * x);
            const double r = x / (double) M;
            const double w = bessel (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / norm;
            h[(size_t) n] = (float) (sinc * w);
            total += sinc * w;
        }
        for (auto& v : h) v = (float) (v / total);
        return h;
    }();

    int length = s->numFrames;
    std::vector<float> round;                                           // a seamless level with M frames of its other end on each side
    while (s->numMips < kMaxMips && length >= 64)
    {
        const int k = s->numMips;
        const int half = (length + 1) / 2;
        for (int c = 0; c < s->numChannels; ++c)
        {
            const auto& in = s->ch[k - 1][c];
            auto& out = s->ch[k][c];
            out.assign ((size_t) half + 2 * kPad, 0.0f);
            const int inSize = (int) in.size();
            if (s->seamless)                                            // round the seam: the filter reaches into the other end
            {
                // length >= 64 > M, so one turn round the loop is enough on either side.
                round.resize ((size_t) (length + 2 * M));
                for (int j = 0; j < length + 2 * M; ++j)
                {
                    int at = j - M;
                    if (at < 0) at += length; else if (at >= length) at -= length;
                    round[(size_t) j] = in[(size_t) (at + kPad)];
                }
                for (int i = 0; i < half; ++i)
                {
                    const float* x = round.data() + 2 * i;              // frame 2i - M of the loop
                    float acc = 0.0f;
                    for (int t = 0; t < taps; ++t) acc += x[t] * fir[(size_t) t];
                    out[(size_t) (i + kPad)] = acc;
                }
            }
            else
            {
                for (int i = 0; i < half; ++i)
                {
                    const int centre = 2 * i + kPad;
                    float acc = 0.0f;
                    const int lo = std::max (0, centre - M), hi = std::min (inSize - 1, centre + M);
                    for (int j = lo; j <= hi; ++j) acc += in[(size_t) j] * fir[(size_t) (j - centre + M)];
                    out[(size_t) (i + kPad)] = acc;
                }
            }
            wrapGuards (out, half);
        }
        length = half;
        ++s->numMips;
    }
    return s;
}

// =============================================================================================
void UnisonLayout::compute (int voices, float detune, float blend) noexcept
{
    count = clampi (voices, 1, kMaxUnison);
    if (count == 1)
    {
        ratio[0] = 1.0f; gain[0] = 1.0f; panPos[0] = 0.0f;
        return;
    }

    const float maxCents = 100.0f * std::pow (clamp01 (detune), 1.5f);
    const bool odd = (count & 1) != 0;
    const int numCentre = odd ? 1 : 2;
    const int numSide = count - numCentre;
    const float a = clamp01 (blend) * (kPiF * 0.5f);
    const float centreGain = (numSide == 0 ? 1.0f : std::cos (a)) / std::sqrt ((float) numCentre);
    const float sideGain   = numSide == 0 ? 0.0f : std::sin (a) / std::sqrt ((float) numSide);
    const int half = count / 2;
    // Two copies are both detuned, with no centre one to set their level against, so BLEND sets
    // how far apart they sit instead: at 70 %, its default, where DETUNE puts them (as they always
    // did), less draws them in towards the note (at 0 %, on it), more spreads them a little
    // further. (It did nothing at UNISON 2.)
    constexpr float defaultBlend = 0.7f;
    const float spread = numSide > 0 || std::abs (blend - defaultBlend) < 1.0e-6f ? 1.0f
                                                                                 : std::sin (a) / std::sin (defaultBlend * (kPiF * 0.5f));

    for (int u = 0; u < count; ++u)
    {
        const float d = -1.0f + 2.0f * (float) u / (float) (count - 1);
        // Slightly uneven spacing avoids the regular beating of an evenly spread stack.
        const float shaped = (d < 0.0f ? -0.97f : 1.0f) * std::pow (std::abs (d), 1.3f);
        ratio[u] = std::exp2 (shaped * maxCents * spread / 1200.0f);

        int ring;
        bool centre;
        if (odd) { ring = std::abs (u - half); centre = (u == half); }
        else     { ring = u < half ? half - 1 - u : u - half; centre = (u == half - 1 || u == half); }
        gain[u] = centre ? centreGain : sideGain;

        const float mag = odd ? (float) ring / (float) half : ((float) ring + 0.5f) / (float) half;
        const float side = ((d > 0.0f) == ((ring & 1) == 1)) ? 1.0f : -1.0f;
        panPos[u] = (odd && centre) ? 0.0f : side * mag;
    }
}

// =============================================================================================
// floor for the hot loops: a truncation and a correction (std::floor is a library call on x86-64
// built without SSE 4.1). For |x| below 2^31.
inline float fastFloor (float x) noexcept
{
    const float t = (float) (int) x;
    return t > x ? t - 1.0f : t;
}

namespace
{
inline float warpSlope (int mode, float a) noexcept
{
    switch (mode)
    {
        case WarpMode::Sync: case WarpMode::SyncSmooth: return 1.0f + 15.0f * a;
        case WarpMode::BendPlus: case WarpMode::BendMinus: return 1.0f + a * (2.0f + 8.0f * a);
        case WarpMode::BendBoth: { const float c = std::abs (2.0f * a - 1.0f); return 1.0f + c * (2.0f + 8.0f * c); }
        case WarpMode::Pwm:    return 1.0f / (1.0f - 0.95f * a);
        case WarpMode::Asym:   return 1.0f / (1.0f - 0.9f * a);
        case WarpMode::Mirror: return 2.0f * (1.0f + a * (2.0f + 8.0f * a));
        default: return 1.0f;
    }
}

// Reshapes the phase (0..1). gain receives a multiplier for the modes that also change level.
//
// `Use` only tells one place that calls this from another. Each then gets a copy of the function
// to itself, which the compiler builds into the loop around it instead of calling it.
template <int Use>
inline float applyWarp (int mode, float p, float a, float steps, float& gain) noexcept
{
    switch (mode)
    {
        case WarpMode::Sync:
            p *= 1.0f + 15.0f * a;
            return p - (float) (int) p;

        case WarpMode::SyncSmooth:
        {
            float w = 2.0f * p - 1.0f;
            w *= w; w *= w; w *= w;
            gain = 1.0f - w;
            p *= 1.0f + 15.0f * a;
            return p - (float) (int) p;
        }

        case WarpMode::BendPlus:
            return p / (1.0f + a * (2.0f + 8.0f * a) * (1.0f - p));

        case WarpMode::BendMinus:
            return 1.0f - (1.0f - p) / (1.0f + a * (2.0f + 8.0f * a) * p);

        case WarpMode::BendBoth:
        {
            const float c = 2.0f * a - 1.0f;
            const float ca = std::abs (c);
            const float s = ca * (2.0f + 8.0f * ca);
            const bool lower = p < 0.5f;
            const float q = lower ? 2.0f * p : 2.0f * (1.0f - p);
            const float b = c >= 0.0f ? q / (1.0f + s * (1.0f - q)) : 1.0f - (1.0f - q) / (1.0f + s * q);
            return lower ? 0.5f * b : 1.0f - 0.5f * b;
        }

        case WarpMode::Pwm:
        {
            const float w = 1.0f - 0.95f * a;
            return p < w ? p / w : 1.0f;
        }

        case WarpMode::Asym:
        {
            const float m = 0.5f - 0.45f * a;
            return p < m ? 0.5f * p / m : 0.5f + 0.5f * (p - m) / (1.0f - m);
        }

        case WarpMode::Mirror:
        {
            const float q = p < 0.5f ? 2.0f * p : 2.0f * (1.0f - p);
            return q / (1.0f + a * (2.0f + 8.0f * a) * (1.0f - q));
        }

        case WarpMode::Flip:
            if (p > 1.0f - a) gain = -1.0f;
            return p;

        case WarpMode::Quantize:
            return fastFloor (p * steps) * (1.0f / steps);

        default: break;
    }
    return p;
}

inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

// The same for a corner (a sudden change of slope rather than of value): polyBLEP integrated,
// (1 - |x|)^3 / 6 within a sample of the corner, x being the distance in samples. `d` is the
// phase from the corner, `dt` the phase step per sample. Multiplied by the change of slope per sample.
inline float polyBlamp (float d, float dt) noexcept
{
    d -= std::floor (d + 0.5f);
    const float x = std::abs (d) / dt;
    if (x >= 1.0f) return 0.0f;
    const float y = 1.0f - x;
    return y * y * y * (1.0f / 6.0f);
}

struct HannTable
{
    static constexpr int kSize = 1024;
    float v[kSize + 2];
    HannTable() noexcept
    {
        for (int i = 0; i <= kSize + 1; ++i)
            v[i] = 0.5f - 0.5f * std::cos (kPiF * (float) std::min (i, kSize) / (float) kSize);
    }
    float at (float x01) const noexcept
    {
        const float x = clamp01 (x01) * (float) kSize;
        const int i = (int) x;
        return v[i] + (v[i + 1] - v[i]) * (x - (float) i);
    }
};

const HannTable& hannTable() noexcept
{
    static const HannTable t;
    return t;
}

// Phase modulation spreads every harmonic of the carrier into side bands. Harmonic h swings
// h * depth cycles either way, at the modulator's rate, which puts side bands around it out to
// roughly h * swing, plus a tail of a few more that are still loud enough to matter. This is that
// tail, counted in side bands, for a table whose harmonics run up to `lim` (a share of the sample
// rate). carrier and modInc are in cycles per sample, depth in cycles.
inline float fmTail (float lim, float carrier, float modInc, float depth) noexcept
{
    const float step = carrier + kTwoPiF * depth * modInc;       // per harmonic, cycles per sample
    const float beta = kTwoPiF * depth * (lim / step);           // modulation index of the highest harmonic
    return (2.0f + 2.5f * std::cbrt (beta)) * beta / (beta + 0.02f);
}

// How many of the table's harmonics then fit below `lim`.
inline float harmonicsUnderFm (float lim, float carrier, float modInc, float depth, float tail) noexcept
{
    return std::max (lim - tail * modInc, 0.0f) / (carrier + kTwoPiF * depth * modInc);
}

// A modulated oscillator fades between two neighbouring band-limited copies of its table as the
// depth moves (see WavetableOsc::render). This is the share of the brighter one, `past` (0..1) of
// the way to the duller. It plays alone for most of the way, so that a depth which stays where
// it is usually costs one read of the table and not two.
constexpr float kOneCopyUntil = 0.75f;
inline float brighterShare (float past) noexcept { return clamp01 ((1.0f - past) * (1.0f / (1.0f - kOneCopyUntil))); }

// POSITION in frames, from 0 to the last. One within a hair of a whole frame is taken as on it. A
// piece of a block (WavetableOsc::render) ends on whole frame k, handed over as k / last, and back
// in frames that has to be k exactly: it decides which pair of frames the piece plays. The product
// can come out a hair either side of k, the more so as the compiler may fuse it into what is done
// with it next (-ffp-contract=fast); built with the thread sanitizer, every upward crossing stepped.
inline float framesAt (float pos, int numFrames) noexcept
{
    const float at = clamp01 (pos) * (float) (numFrames - 1);
    const float whole = std::round (at);
    return std::abs (at - whole) < 1.0e-4f ? whole : at;
}
} // namespace

// =============================================================================================
// Sync restarts the wave and Flip turns it upside down, in no time at all. Played like that, the
// jump holds frequencies far above anything the sample rate can carry, and they come back as
// tones that do not belong to the note. So a jump is spread over a few samples: the wave before
// and the wave after are crossfaded along this curve, the running sum of a low-pass kernel. What
// the kernel passes of the jump is kept, and the rest is never made.
//
// The curve is stored once, for a kernel that cuts off at half the sample rate. Spreading a jump
// over more samples than `length` lowers the cut-off in proportion, and the oscillator picks the
// spread for every voice (see WavetableOsc::render).
struct EdgeTable
{
    static constexpr int kSize = 1024;
    float v[kSize + 2] {};
    float length = 16.0f;                                        // samples a jump is spread over, at the least
    float cutoff = 0.5f, pass = 0.42f, stop = 0.58f;             // of the kernel at that length, cycles per sample
    float perPass = 1.0f, perStop = 1.0f;                        // cutoff / pass and cutoff / stop

    EdgeTable() noexcept
    {
        // A Kaiser-windowed sinc. It holds what lies past `stop` down by this many dB, which sets
        // the window and, with the length, how wide the band between `pass` and `stop` is.
        const double rejection = 46.0;
        const double beta = 0.5842 * std::pow (rejection - 21.0, 0.4) + 0.07886 * (rejection - 21.0);
        const double transition = (rejection - 8.0) / (2.285 * kTwoPi * (double) length);
        pass = (float) ((double) cutoff - 0.5 * transition);
        stop = (float) ((double) cutoff + 0.5 * transition);
        perPass = cutoff / pass;
        perStop = cutoff / stop;

        auto bessel = [] (double x)
        {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 40; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
            return sum;
        };
        auto kernel = [&] (double u)                             // u: -0.5 .. 0.5 across the kernel
        {
            const double t = u * (double) length;
            const double sinc = std::abs (t) < 1.0e-9 ? 2.0 * (double) cutoff : std::sin (kTwoPi * (double) cutoff * t) / (kPi * t);
            return sinc * bessel (beta * std::sqrt (std::max (0.0, 1.0 - 4.0 * u * u)));
        };

        constexpr int sub = 16;
        std::array<double, kSize + 1> sum {};
        double total = 0.0;
        for (int i = 0; i < kSize; ++i)
        {
            for (int j = 0; j < sub; ++j)
                total += kernel (((double) i + ((double) j + 0.5) / sub) / kSize - 0.5);
            sum[(size_t) i + 1] = total;
        }
        for (int i = 0; i <= kSize; ++i) v[i] = (float) (sum[(size_t) i] / total);
        v[kSize + 1] = 1.0f;
    }

    float at (float x) const noexcept                            // x: -0.5 (not yet) .. 0.5 (done)
    {
        const float f = clamp ((x + 0.5f) * (float) kSize, 0.0f, (float) kSize);
        const int i = (int) f;
        return v[i] + (v[i + 1] - v[i]) * (f - (float) i);
    }
};

namespace
{
const EdgeTable& edgeTable() noexcept
{
    static const EdgeTable t;
    return t;
}

// A jump is never spread over more than this many times the table's own length.
constexpr float kMaxEdgeStretch = 8.0f;

// Reads the wave at a phase: from one band-limited copy of the table or from two neighbouring
// copies mixed, and in either case from one frame of the table or from two.
//
// `Use` is there for the same reason as in applyWarp.
struct WaveReader
{
    struct Copy { const float* a; const float* b; float sizeF; int size; };
    Copy bright, dull;
    bool oneFrame, oneCopy;

    // p within 0..1. brightMix is the share of the brighter copy.
    template <int Use>
    float within (float p, float frameMix, float brightMix) const noexcept
    {
        float x = p * bright.sizeF;
        int idx = std::min ((int) x, bright.size);
        float t = x - (float) idx;
        float v = hermite (bright.a + idx, t);
        if (! oneFrame) v += (hermite (bright.b + idx, t) - v) * frameMix;
        if (oneCopy) return v;

        x = p * dull.sizeF;
        idx = std::min ((int) x, dull.size);
        t = x - (float) idx;
        float w = hermite (dull.a + idx, t);
        if (! oneFrame) w += (hermite (dull.b + idx, t) - w) * frameMix;
        return w + (v - w) * brightMix;
    }

    // p anywhere
    template <int Use>
    float at (float p, float frameMix, float brightMix) const noexcept
    {
        return within<Use> (p - fastFloor (p), frameMix, brightMix);
    }
};
} // namespace

// =============================================================================================
float WavetableOsc::preview (const Wavetable& table, float pos, int warpMode, float warp, float phase01) noexcept
{
    float gain = 1.0f;
    const float a = clamp01 (warp);
    float p = clamp (phase01, 0.0f, 0.999999f);
    if (warpMode != WarpMode::None)
        p = clamp (applyWarp<0> (warpMode, p, a, std::exp2 (8.0f - 7.0f * a), gain), 0.0f, 0.999999f);
    return table.lookup (clamp01 (pos), p) * gain;
}

void WavetableOsc::prepare (float engineRate) noexcept
{
    sr = engineRate;
    invSr = 1.0f / engineRate;
    // Harmonics may run up to the point where their alias would land back below ~21 kHz.
    limit = std::max (0.5f, 1.0f - 21000.0f / engineRate);

    // Sync and Flip (see EdgeTable) need room above the table's highest harmonic for what their
    // jumps add to it. So the table may reach a little past twice the top of hearing, which
    // leaves every harmonic that can be heard in place whichever copy is read, and never past
    // half the sample rate.
    audible = std::min (20000.0f / engineRate, 0.45f);
    edge = &edgeTable();
    edgeLimit = std::min ({ limit, 0.5f, 2.2f * audible });

    // Sync Smooth fades each cycle out before the restart, which hides most of the jump already.
    // Spreading what is left pays off only with oversampling: without it, there is no room for
    // what the spreading itself adds, and the mode sounds cleaner left alone.
    smoothEdges = engineRate >= 70000.0f;

    fresh = true;
    layoutVoices = -1;
}

void WavetableOsc::noteOn (float startPhase, float randomAmount, uint32_t seed) noexcept
{
    rng.seed (seed);
    for (int u = 0; u < kMaxUnison; ++u)
    {
        float p = startPhase + rng.uni() * randomAmount;
        p -= std::floor (p);
        phase[u] = (uint32_t) ((double) p * 4294967295.0);
        fb1[u] = fb2[u] = 0.0f;
        inc[u] = 0;
    }
    fresh = true;
}

void WavetableOsc::render (float* outL, float* outR, float* raw, int n, const Settings& s) noexcept
{
    // A block reads one pair of neighbouring frames. A position that crosses from one frame to the
    // next within the block (an envelope or a fast LFO on POSITION) is therefore played in pieces,
    // each within one pair, so the morph moves on smoothly instead of jumping at every crossing.
    if (! fresh && ! inPiece && s.table != nullptr && n > 1 && s.table->numFrames() > 1)
    {
        const float last = (float) (s.table->numFrames() - 1);
        const float from = posPrev, to = framesAt (s.pos, s.table->numFrames());
        const int crossings = std::abs ((int) std::floor (to) - (int) std::floor (from));
        if (crossings > 0 && std::abs (to - from) > 1.0e-6f)
        {
            constexpr int kMostPieces = 8;
            float targets[kMostPieces];
            int pieces = 0;
            if (crossings < kMostPieces)
            {
                const float dir = to > from ? 1.0f : -1.0f;
                for (float k = dir > 0.0f ? std::floor (from) + 1.0f : std::ceil (from) - 1.0f; (to - k) * dir > 0.0f && pieces < kMostPieces - 1; k += dir)
                    targets[pieces++] = k;
            }
            else
                for (int j = 1; j < kMostPieces; ++j)
                    targets[pieces++] = from + (to - from) * (float) j / (float) kMostPieces;
            targets[pieces++] = to;

            // Each piece also takes its share of every other ramp the block makes (level, pan,
            // pitch, warp, FM and AM depth): given the block's targets, the first piece did all of
            // the tick's change and the rest of it stayed flat, a zipper at the rate of the crossings.
            inPiece = true;
            int done = 0;
            for (int j = 0; j < pieces && done < n; ++j)
            {
                int end = j == pieces - 1 ? n : (int) std::lround ((targets[j] - from) / (to - from) * (float) n);
                end = clampi (end, done + 1, n - (pieces - 1 - j > 0 ? 1 : 0));
                const float t = (float) end / (float) n;
                const auto along = [t] (float a, float b) { return a + (b - a) * t; };
                Settings piece = s;
                piece.pos = targets[j] / last;
                piece.freq = blockStart.freq > 0.0f && s.freq > 0.0f ? blockStart.freq * std::pow (s.freq / blockStart.freq, t) : s.freq;
                piece.level = along (blockStart.level, s.level);
                piece.pan = along (blockStart.pan, s.pan);
                piece.width = along (blockStart.width, s.width);
                piece.warp = along (blockStart.warp, s.warp);
                piece.xmod = along (blockStart.xmod, s.xmod);
                if (s.xmodSignal != nullptr) piece.xmodSignal = s.xmodSignal + done;
                render (outL + done, outR + done, raw + done, end - done, piece);
                done = end;
            }
            inPiece = false;
            blockStart = { s.freq, s.level, s.pan, s.width, s.warp, s.xmod };
            return;
        }
    }

    std::fill (outL, outL + n, 0.0f);
    std::fill (outR, outR + n, 0.0f);
    std::fill (raw, raw + n, 0.0f);
    if (s.table == nullptr || n <= 0)
        return;

    const int voices = clampi (s.voices, 1, kMaxUnison);
    if (voices != layoutVoices || std::abs (s.detune - layoutDetune) > 1.0e-5f || std::abs (s.blend - layoutBlend) > 1.0e-5f)
    {
        const int old = layoutVoices;
        layout.compute (voices, s.detune, s.blend);
        if (! fresh && old >= 1 && voices > old)        // voices added while the note sounds; a new note set its own phases
            for (int u = old; u < voices; ++u) { phase[u] = rng.nextU32(); inc[u] = 0; gL[u] = gR[u] = 0.0f; }
        // Voices taken away while the note sounds go on for 5 ms more, their level going to nothing
        // (stopped between two samples, they clicked). The layout keeps their pitch and place in the
        // stereo field: compute() leaves the entries above `voices` alone.
        dropping.layoutChanged (fresh, old, voices);
        layoutVoices = voices; layoutDetune = s.detune; layoutBlend = s.blend;
    }

    const Wavetable& wt = *s.table;
    const int numFrames = wt.numFrames();
    const float posAbs = framesAt (s.pos, numFrames);
    int fA = std::min ((int) posAbs, numFrames - 1);
    float fracEnd = posAbs - (float) fA;
    // Coming up onto a whole frame k (a piece ends on one at every upward crossing, and the top of
    // the table is one), the block is still in the pair below it and ends there with the morph
    // whole. Taken as the start of the pair above, frame k would play from the block's first
    // sample: a step at every upward crossing. (Coming down onto k is already in its own pair.)
    if (! fresh && fA > 0 && fracEnd == 0.0f && posPrev < posAbs)
    {
        --fA;
        fracEnd = 1.0f;
    }
    const int fB = std::min (fA + 1, numFrames - 1);
    const float fracStart = fresh ? fracEnd : clamp (posPrev - (float) fA, 0.0f, 1.0f);
    const bool single = (fA == fB) || (fracEnd == 0.0f && fracStart == 0.0f);
    const float inv = 1.0f / (float) n;
    const float dFrac = (fracEnd - fracStart) * inv;

    const bool warped = s.warpMode != WarpMode::None;
    const float warpEnd = clamp01 (s.warp);
    const float warpStart = fresh ? warpEnd : warpPrev;
    const float steps = std::exp2 (8.0f - 7.0f * warpEnd);

    const float xm = clamp01 (s.xmod);
    const bool fmWanted = s.xmodMode == XmodMode::FM && (s.xmodSignal != nullptr || s.selfMod);
    const float fmEnd = fmWanted ? xm * xm * (s.selfMod ? 1.0f : 4.0f) : 0.0f;       // peak deviation in cycles
    const float fmStart = fresh ? fmEnd : xmodPrev;
    const bool fmOn = fmWanted && (fmEnd > 0.0f || fmStart > 0.0f);

    const bool syncSmooth = s.warpMode == WarpMode::SyncSmooth && smoothEdges;
    const bool sync = s.warpMode == WarpMode::Sync || syncSmooth, flip = s.warpMode == WarpMode::Flip;
    const int topHarmonic = single ? wt.topHarmonic (fA) : std::max (wt.topHarmonic (fA), wt.topHarmonic (fB));
    const float slope = warped ? warpSlope (s.warpMode, std::max (warpStart, warpEnd)) : 1.0f;
    const float lim = (sync || flip) ? edgeLimit : limit;
    const float baseInc = clamp (s.freq * invSr, 0.0f, 0.49f);
    const int lastMip = Wavetable::kNumMips - 1;

    // What phase modulation costs in harmonics (see fmTail). The unison voices are close enough
    // in pitch to share the tail; each then counts its own harmonics.
    const bool ownPitch = s.selfMod || s.xmodFreq <= 0.0f;       // the modulator moves with this oscillator
    const float modIncBase = ownPitch ? baseInc : std::min (s.xmodFreq * invSr, 0.5f);
    const float tail = fmEnd > 0.0f ? fmTail (lim, std::max (baseInc * slope, 1.0e-9f), modIncBase, fmEnd) : 0.0f;

    const int playing = std::max (voices, dropping.count);
    const float leaving = dropping.fade (n, sr);
    for (int u = 0; u < playing; ++u)
    {
        const float incF = std::min (baseInc * layout.ratio[u], 0.49f);
        const uint32_t incT = (uint32_t) ((double) incF * 4294967296.0);
        const uint32_t incS = (fresh || inc[u] == 0) ? incT : inc[u];
        const int32_t dInc = (int32_t) (((int64_t) incT - (int64_t) incS) / n);

        // the brightest copy of the table whose harmonics all stay below the limit
        const float carrier = std::max (incF * slope, 1.0e-9f);
        const int strict = Wavetable::mipForHarmonics (lim / carrier);

        float pl, pr;
        panGains (s.pan + layout.panPos[u] * s.width, pl, pr);
        const float gu = layout.gain[u] * (u >= voices ? leaving : 1.0f);
        const float tL = s.level * gu * pl, tR = s.level * gu * pr;
        const float gm = gu;
        float gl = fresh ? tL : gL[u], gr = fresh ? tR : gR[u];
        const float dgl = (tL - gl) * inv, dgr = (tR - gr) * inv;

        uint32_t ph = phase[u], ic = incS;
        float fr = fracStart;

        if (! warped && ! fmOn)
        {
            const auto& mip = wt.mip (strict);
            const float* a = mip.frame (fA);
            const float* b = mip.frame (fB);
            mipPos[u] = (float) strict;

            const int shift = 32 - mip.bits;
            const uint32_t mask = (1u << shift) - 1u;
            const float scale = 1.0f / (float) (1u << shift);

            // Below about 70 kHz the top octave a copy holds can be heard. Within a quarter of an
            // octave of the point where the next, darker copy takes over, the two are mixed, so a
            // bend, a glide or vibrato across it does not drop that octave at once.
            float darker = 0.0f;
            if (sr < 70000.0f && strict < Wavetable::kNumMips - 1)
            {
                const float toNext = (float) strict - std::log2 (1024.0f * carrier / lim);
                if (toNext < 0.25f)
                    darker = 1.0f - std::max (0.0f, toNext) * 4.0f;
            }
            const auto& next = wt.mip (darker > 0.0f ? strict + 1 : strict);
            const float* na = next.frame (fA);
            const float* nb = next.frame (fB);
            const int nShift = 32 - next.bits;
            const uint32_t nMask = (1u << nShift) - 1u;
            const float nScale = 1.0f / (float) (1u << nShift);

            if (single)
            {
                for (int i = 0; i < n; ++i)
                {
                    ph += ic; ic += (uint32_t) dInc;
                    float v = hermite (a + (ph >> shift), (float) (ph & mask) * scale);
                    if (darker > 0.0f)
                        v += (hermite (na + (ph >> nShift), (float) (ph & nMask) * nScale) - v) * darker;
                    gl += dgl; gr += dgr;
                    outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                }
            }
            else
            {
                for (int i = 0; i < n; ++i)
                {
                    ph += ic; ic += (uint32_t) dInc;
                    const uint32_t idx = ph >> shift;
                    const float t = (float) (ph & mask) * scale;
                    const float va = hermite (a + idx, t);
                    fr += dFrac;
                    float v = va + (hermite (b + idx, t) - va) * fr;
                    if (darker > 0.0f)
                    {
                        const uint32_t nIdx = ph >> nShift;
                        const float nt = (float) (ph & nMask) * nScale;
                        const float nva = hermite (na + nIdx, nt);
                        v += (nva + (hermite (nb + nIdx, nt) - nva) * fr - v) * darker;
                    }
                    gl += dgl; gr += dgr;
                    outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                }
            }
        }
        else
        {
            // ---- which copies of the table ----
            // Phase modulation leaves room for fewer harmonics the deeper it goes. Stepping from
            // one copy to the next as the depth moves would be heard, so the oscillator fades
            // between two neighbouring copies, both of which fit: it aims one copy past the
            // count. While the modulation costs under a fiftieth of the harmonics it eases in
            // from the copy an unmodulated oscillator reads, so that turning the depth up from
            // nothing is not a step either.
            float posEnd = (float) strict;
            if (fmEnd > 0.0f)
            {
                const float fit = harmonicsUnderFm (lim, carrier, ownPitch ? incF : modIncBase, fmEnd, tail);
                const float target = clamp (std::log2 (1024.0f / std::max (fit, 0.5f)) + 1.0f, (float) strict, (float) lastMip);
                const float lost = 1.0f - fit * carrier / lim;
                posEnd += (target - (float) strict) * clamp01 (lost * 50.0f);
            }
            float posStart = fresh ? posEnd : std::max (mipPos[u], (float) strict);

            // One pair of copies per block: a move that would leave the pair stops at its edge
            // and carries on in the next block.
            const int mipA = posEnd >= posStart ? std::min ((int) posStart, lastMip)
                                                : std::max ((int) std::ceil (posStart) - 1, strict);
            const int mipB = std::min (mipA + 1, lastMip);
            posStart = clamp (posStart, (float) mipA, (float) mipB);
            posEnd = clamp (posEnd, (float) mipA, (float) mipB);
            mipPos[u] = posEnd;

            float mixA = mipA == mipB ? 1.0f : brighterShare (posStart - (float) mipA);
            const float mixAEnd = mipA == mipB ? 1.0f : brighterShare (posEnd - (float) mipA);
            const float dMixA = (mixAEnd - mixA) * inv;
            const bool onlyA = mixA >= 1.0f && mixAEnd >= 1.0f;
            const bool onlyB = mixA <= 0.0f && mixAEnd <= 0.0f;

            const auto& finer = wt.mip (onlyB ? mipB : mipA);
            const auto& coarser = wt.mip (mipB);
            const bool twoCopies = ! onlyA && ! onlyB && topHarmonic > coarser.maxHarmonic;    // else both hold the whole wave
            const WaveReader wave { { finer.frame (fA), finer.frame (fB), (float) finer.size, finer.size },
                                    { coarser.frame (fA), coarser.frame (fB), (float) coarser.size, coarser.size },
                                    single, ! twoCopies };

            float wa = warpStart, fd = fmStart;
            const float dwa = (warpEnd - warpStart) * inv, dfd = (fmEnd - fmStart) * inv;
            float f1 = fb1[u], f2 = fb2[u];

            // ---- how far Sync and Flip spread their jumps (see EdgeTable) ----
            // A jump puts side bands around every harmonic of the wave it cuts, and the kernel
            // decides how far out they reach. Around the highest harmonic they must end before
            // the frequency that would fold back into hearing (stopBy). But they must last as far
            // as the next harmonic along, and to the top of hearing if the wave itself ends
            // below it, or the sound changes (passTo). Where both cannot be had, the sound wins.
            const EdgeTable& curve = *edge;
            const uint64_t whole = (uint64_t) 1 << 32;
            float span = 1.0f, dSpan = 0.0f;
            uint64_t reach = whole;
            uint32_t stepMax = 1;
            int nearRun = n;
            if (sync || flip)
            {
                const float lowest = sync ? (1.0f + 15.0f * warpEnd) * incF : incF;
                const float highest = (float) std::min (topHarmonic, wt.mip (strict).maxHarmonic) * lowest;
                const float stopBy = (1.0f - audible) - highest;
                const float passTo = std::max (lowest, audible - highest);
                const float cutoff = clamp (std::max (stopBy * curve.perStop, passTo * curve.perPass),
                                            curve.cutoff * (1.0f / kMaxEdgeStretch), curve.cutoff);
                const float samples = curve.length * (curve.cutoff / cutoff);      // that a jump is spread over
                const float spanEnd = clamp (samples * incF, 1.0e-9f, 1.0f);
                span = (fresh || spanPrev[u] <= 0.0f) ? spanEnd : spanPrev[u];
                dSpan = (spanEnd - span) * inv;
                spanPrev[u] = spanEnd;

                // Most samples are nowhere near a jump. Those are made in loops of their own,
                // which do not look for one. Within `reach` of a jump (a phase, 2^32 to the
                // cycle) the loops that do take over, for `nearRun` samples at a time.
                reach = (uint64_t) (std::min (0.5 * (double) std::max (span, spanEnd) + 1.0e-6, 0.5) * 4294967296.0);
                stepMax = std::max (incS, incT) + (uint32_t) n;                    // no sample moves the phase further
                nearRun = std::min ((int) samples + 3, n);
            }

            const int warpMode = s.warpMode;
            const bool selfMod = s.selfMod;
            const float* const modulator = s.xmodSignal;

            // The loops below differ only in how they make the sample (v) from the phase of the
            // note (p, 0..1) and the push from the modulator (fm, in cycles).
            if (sync)
            {
                // The wave runs `rate` times through each cycle and starts again with the next.
                // Near that restart, play the cycle on the other side of it as well, carried on
                // as if it had not been cut off, and fade from the earlier one to the later.
                // Sync Smooth also turns each cycle down to nothing at both its ends; carried on
                // past an end, that fade keeps its slope and goes below zero.
                for (int i = 0; i < n;)
                {
                    // far from the restart
                    const uint64_t at = ph;
                    const bool away = (at >= reach) & (at + reach < whole);
                    const uint32_t room = (uint32_t) (whole - reach - at);         // means nothing unless away
                    const int clear = away ? (int) std::min (room / stepMax, (uint32_t) (n - i)) : 0;

                    for (const int end = i + clear; i < end; ++i)
                    {
                        ph += ic; ic += (uint32_t) dInc;
                        const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);  // always below 1
                        wa += dwa; fr += dFrac; mixA += dMixA;
                        float fm = 0.0f;
                        if (fmOn) { fd += dfd; fm = (selfMod ? 0.5f * (f1 + f2) : modulator[i]) * fd; }

                        float v = wave.at<0> ((1.0f + 15.0f * wa) * p + fm, fr, mixA);
                        if (syncSmooth)
                        {
                            float w = 2.0f * p - 1.0f;
                            w *= w; w *= w; w *= w;
                            v *= 1.0f - w;
                        }

                        f2 = f1; f1 = v;
                        gl += dgl; gr += dgr;
                        outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                    }

                    // near it
                    float sp = span + dSpan * (float) i;
                    for (const int end = std::min (i + nearRun, n); i < end; ++i)
                    {
                        ph += ic; ic += (uint32_t) dInc;
                        const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);
                        wa += dwa; fr += dFrac; mixA += dMixA; sp += dSpan;
                        float fm = 0.0f;
                        if (fmOn) { fd += dfd; fm = (selfMod ? 0.5f * (f1 + f2) : modulator[i]) * fd; }

                        const float rate = 1.0f + 15.0f * wa;
                        float v = wave.at<1> (rate * p + fm, fr, mixA);
                        if (syncSmooth)
                        {
                            float w = 2.0f * p - 1.0f;
                            w *= w; w *= w; w *= w;
                            v *= 1.0f - w;
                        }

                        const float half = 0.5f * sp;
                        if (p < half || p > 1.0f - half)
                        {
                            const float d = p < half ? p : p - 1.0f;               // from the restart: past it, or still before
                            float other = wave.at<2> (rate * (d >= 0.0f ? d + 1.0f : d) + fm, fr, mixA);
                            if (syncSmooth) other *= -fastTanh (16.0f * std::abs (d));
                            const float later = curve.at (d / sp);                 // share of the later of the two cycles
                            v += (other - v) * (d >= 0.0f ? 1.0f - later : later);
                        }

                        f2 = f1; f1 = v;
                        gl += dgl; gr += dgr;
                        outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                    }
                }
            }
            else if (flip)
            {
                // Upside down from 1 - wa to the end of the cycle. Where it turns over may move
                // during the block: it stays between turnLo and turnHi, `reach` included.
                const double turn0 = 1.0 - (double) warpStart, turn1 = 1.0 - (double) warpEnd;
                const double reachCycles = (double) reach * (1.0 / 4294967296.0);
                const uint64_t turnLo = (uint64_t) (std::clamp (std::min (turn0, turn1) - reachCycles, 0.0, 1.0) * 4294967296.0);
                const uint64_t turnHi = (uint64_t) (std::clamp (std::max (turn0, turn1) + reachCycles, 0.0, 1.0) * 4294967296.0);

                for (int i = 0; i < n;)
                {
                    // far from both turning points: the wave is one way up all the while
                    const uint64_t at = ph;
                    const bool before = at < turnLo, after = at > turnHi;
                    const bool away = (at >= reach) & (at + reach < whole) & (before | after);
                    const uint32_t room = (uint32_t) ((before ? turnLo : whole - reach) - at);    // means nothing unless away
                    const int clear = away ? (int) std::min (room / stepMax, (uint32_t) (n - i)) : 0;
                    const float way = after ? -1.0f : 1.0f;

                    for (const int end = i + clear; i < end; ++i)
                    {
                        ph += ic; ic += (uint32_t) dInc;
                        const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);
                        fr += dFrac; mixA += dMixA;
                        float fm = 0.0f;
                        if (fmOn) { fd += dfd; fm = (selfMod ? 0.5f * (f1 + f2) : modulator[i]) * fd; }

                        const float v = (fmOn ? wave.at<3> (p + fm, fr, mixA) : wave.within<4> (p, fr, mixA)) * way;

                        f2 = f1; f1 = v;
                        gl += dgl; gr += dgr;
                        outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                    }

                    // near one. `turned` is how far over the wave is: 0 or 1 away from the two
                    // turning points, in between near them.
                    float sp = span + dSpan * (float) i, w = warpStart + dwa * (float) i;
                    for (const int end = std::min (i + nearRun, n); i < end; ++i)
                    {
                        ph += ic; ic += (uint32_t) dInc;
                        const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);
                        w += dwa; fr += dFrac; mixA += dMixA; sp += dSpan;
                        float fm = 0.0f;
                        if (fmOn) { fd += dfd; fm = (selfMod ? 0.5f * (f1 + f2) : modulator[i]) * fd; }

                        const float half = 0.5f * sp;
                        const float over = p - (1.0f - w);
                        float turned = over >= 0.0f ? 1.0f : 0.0f;
                        float d = over - fastFloor (over + 0.5f);                  // from where it turns over
                        if (std::abs (d) < half) turned += curve.at (d / sp) - (d >= 0.0f ? 1.0f : 0.0f);
                        d = p < 0.5f ? p : p - 1.0f;                               // from where it turns back
                        if (std::abs (d) < half) turned -= curve.at (d / sp) - (d >= 0.0f ? 1.0f : 0.0f);
                        const float v = (fmOn ? wave.at<5> (p + fm, fr, mixA) : wave.within<6> (p, fr, mixA)) * (1.0f - 2.0f * turned);

                        f2 = f1; f1 = v;
                        gl += dgl; gr += dgr;
                        outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                    }
                }
            }
            else if (! fmOn && ! twoCopies)
            {
                // the other warps, on their own
                const float* const a = finer.frame (fA);
                const float* const b = finer.frame (fB);
                const int size = finer.size;
                const float sizeF = (float) size;

                for (int i = 0; i < n; ++i)
                {
                    ph += ic; ic += (uint32_t) dInc;
                    const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);
                    wa += dwa; fr += dFrac;

                    float g = 1.0f;
                    const float x = applyWarp<1> (warpMode, p, wa, steps, g) * sizeF;
                    const int idx = std::min ((int) x, size);
                    const float t = x - (float) idx;
                    float v = hermite (a + idx, t);
                    if (! single) v += (hermite (b + idx, t) - v) * fr;
                    v *= g;

                    f2 = f1; f1 = v;
                    gl += dgl; gr += dgr;
                    outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                }
            }
            else
            {
                // phase modulation, with any of the other warps
                for (int i = 0; i < n; ++i)
                {
                    ph += ic; ic += (uint32_t) dInc;
                    const float p = (float) (ph >> 8) * (1.0f / 16777216.0f);
                    wa += dwa; fr += dFrac; mixA += dMixA;
                    float fm = 0.0f;
                    if (fmOn) { fd += dfd; fm = (selfMod ? 0.5f * (f1 + f2) : modulator[i]) * fd; }

                    float g = 1.0f;
                    const float q = warped ? applyWarp<2> (warpMode, p, wa, steps, g) : p;
                    const float v = wave.at<7> (q + fm, fr, mixA) * g;

                    f2 = f1; f1 = v;
                    gl += dgl; gr += dgr;
                    outL[i] += v * gl; outR[i] += v * gr; raw[i] += v * gm;
                }
            }

            fb1[u] = f1; fb2[u] = f2;
        }

        phase[u] = ph; inc[u] = incT; gL[u] = tL; gR[u] = tR;
    }

    // AM / RM: the depth moves across the block, as level, pan, warp and FM depth do
    const bool ring = (s.xmodMode == XmodMode::AM || s.xmodMode == XmodMode::RM) && s.xmodSignal != nullptr && ! s.selfMod;
    const float ringEnd = ring ? xm : 0.0f, ringStart = fresh ? ringEnd : ringPrev;
    if (ring && (ringEnd > 0.0f || ringStart > 0.0f))
    {
        const bool am = s.xmodMode == XmodMode::AM;
        const float step = (ringEnd - ringStart) * inv;
        float depth = ringStart;
        for (int i = 0; i < n; ++i)
        {
            depth += step;
            const float x = s.xmodSignal[i];
            const float m = am ? 1.0f - depth * (0.5f - 0.5f * x) : 1.0f - depth * (1.0f - x);
            outL[i] *= m; outR[i] *= m; raw[i] *= m;
        }
    }

    posPrev = posAbs; warpPrev = warpEnd; xmodPrev = fmEnd; ringPrev = ringEnd;
    if (! inPiece)
        blockStart = { s.freq, s.level, s.pan, s.width, s.warp, s.xmod };
    fresh = false;
}

// =============================================================================================
void SampleOsc::noteOn (uint32_t seed) noexcept
{
    rng.seed (seed);
    fresh = true;
}

void SampleOsc::render (float* outL, float* outR, float* raw, int n, const Settings& s) noexcept
{
    std::fill (outL, outL + n, 0.0f);
    std::fill (outR, outR + n, 0.0f);
    std::fill (raw, raw + n, 0.0f);
    if (s.sample == nullptr || s.sample->numFrames < 16 || n <= 0)
        return;

    const SampleData& smp = *s.sample;
    const int N = smp.numFrames;
    const double last = (double) (N - 1);

    const int voices = clampi (s.voices, 1, kMaxUnison);
    const bool layoutChanged = voices != layoutVoices || std::abs (s.detune - layoutDetune) > 1.0e-5f
                            || std::abs (s.blend - layoutBlend) > 1.0e-5f;
    if (layoutChanged)
    {
        const int old = layoutVoices;
        layout.compute (voices, s.detune, s.blend);
        if (! fresh && old >= 1 && voices > old)
            for (int u = old; u < voices; ++u)
            {
                // A few milliseconds from voice 1, as at note-on: in step with it, the added voices
                // added up in phase and played about 12 dB louder until the detune pulled them apart.
                const double apart = (double) rng.uni() * 0.005 * smp.sampleRate;
                pos[u] = std::clamp (pos[0] + (dir[0] < 0.0f ? -apart : apart), 0.0, last);
                dir[u] = dir[0]; done[u] = done[0]; looped[u] = looped[0]; gL[u] = gR[u] = 0.0f;
            }
        dropping.layoutChanged (fresh, old, voices);                         // (as the wavetable oscillator does)
        layoutVoices = voices; layoutDetune = s.detune; layoutBlend = s.blend;
    }

    if (fresh)
    {
        // The unison voices start a few milliseconds apart: started on the same frame they would
        // add up in phase until the detune pulls them apart, and the attack would come out up to
        // 12 dB louder than one voice's (their levels are set for voices that do not line up).
        const double startFrame = (double) clamp01 (s.start) * last;
        for (int u = 0; u < kMaxUnison; ++u)
        {
            const double apart = u == 0 ? 0.0 : (double) rng.uni() * 0.005 * smp.sampleRate;
            pos[u] = s.reverse ? std::max (0.0, last - startFrame - apart) : std::min (last, startFrame + apart);
            dir[u] = s.reverse ? -1.0f : 1.0f;
            done[u] = false;
            looped[u] = false;
        }
    }

    // Loop region, in frames. A loop over the whole of a seamless sample is all of it: the frame
    // after the last is the first again (as one frame shorter, it would skip one on every pass,
    // forward or in REVERSE).
    const bool loops = s.loopMode == LoopMode::Forward;
    const bool whole = smp.seamless && loops && clamp01 (s.loopStart) <= 0.0f && clamp01 (s.loopEnd) >= 1.0f;
    double ls = (double) clamp01 (s.loopStart) * last;
    double le = whole ? (double) N : (double) clamp01 (s.loopEnd) * last;
    if (le < ls + 16.0) { le = std::min (last, ls + 16.0); ls = std::max (0.0, le - 16.0); }
    const double top = whole ? le : last;           // the furthest the position goes
    const double wanted = (double) clamp01 (s.xfade) * 0.5 * (le - ls);
    // With nothing before the loop start and nothing after its end to fade with (a loop over the
    // whole of a sample that is not seamless: LOOP START and LOOP END where they start out), the
    // loop starts later by the fade's length, so the fade has the audio before that to borrow.
    if (! whole && loops && wanted >= 2.0 && ls < 2.0 && last - 2.0 - le < 2.0)
        ls += wanted;
    const double loopLen = le - ls;
    // The fade borrows audio from beyond one end of the loop, whichever has more room (with a
    // little before the start and plenty after the end, the fade used to shrink to the little).
    // Audio from before the start (xf) fades in as the position nears the end, so that where it
    // jumps back to is where the fade has arrived; audio from after the end (xfAfter) carries on
    // for a moment once round, and fades into the start. Played in REVERSE, the two change places:
    // what follows the start, going down, is the audio after the end.
    const double roomBefore = whole || ! loops ? 0.0 : std::min (wanted, ls);
    const double roomAfter  = whole || ! loops ? 0.0 : std::min (wanted, last - 2.0 - le);
    const bool beforeSide = roomBefore >= roomAfter;
    const double xf = beforeSide ? roomBefore : 0.0;
    const bool useXfade = xf >= 2.0;
    const double xfStart = le - xf;
    const float xfInv = useXfade ? (float) (1.0 / xf) : 0.0f;
    const double xfAfter = beforeSide ? 0.0 : roomAfter;
    const bool useAfter = xfAfter >= 2.0;
    const float afterInv = useAfter ? (float) (1.0 / xfAfter) : 0.0f;

    const double baseRate = (double) s.ratio * smp.sampleRate / (double) sr;
    const bool stereo = smp.numChannels > 1;
    const float inv = 1.0f / (float) n;

    const int playing = std::max (voices, dropping.count);
    const float leaving = dropping.fade (n, sr);
    for (int u = 0; u < playing; ++u)
    {
        float pl, pr;
        panGains (s.pan + layout.panPos[u] * s.width, pl, pr);
        const float gu = layout.gain[u] * (u >= voices ? leaving : 1.0f);       // (a voice taken away fades out)
        const float tL = s.level * gu * pl, tR = s.level * gu * pr;
        const float gm = gu;
        float gl = fresh ? tL : gL[u], gr = fresh ? tR : gR[u];
        const float dgl = (tL - gl) * inv, dgr = (tR - gr) * inv;
        gL[u] = tL; gR[u] = tR;

        if (done[u])
            continue;

        const double rate = std::min (baseRate * (double) layout.ratio[u], 64.0);
        float darker = 0.0f;                                    // share of the next copy, near where it takes over
        const int mip = smp.mipForRate (rate, 0.1, darker);
        const double scale = 1.0 / (double) (1 << mip);
        const float* dL = smp.data (0, mip);
        const float* dR = smp.data (1, mip);
        const float* nL = smp.data (0, darker > 0.0f ? mip + 1 : mip);
        const float* nR = smp.data (1, darker > 0.0f ? mip + 1 : mip);
        double p = pos[u];
        float d = dir[u];
        if (p > top) p = top; else if (p < 0.0) p = 0.0;         // the sample may have been swapped for a shorter one

        for (int i = 0; i < n; ++i)
        {
            const double pm = p * scale;
            const int ip = (int) pm;
            const float t = (float) (pm - (double) ip);
            float vl = hermite (dL + ip, t);
            float vr = stereo ? hermite (dR + ip, t) : vl;
            if (darker > 0.0f)
            {
                const double pn = pm * 0.5;
                const int in = (int) pn;
                const float tn = (float) (pn - (double) in);
                const float nl = hermite (nL + in, tn);
                vl += (nl - vl) * darker;
                vr += ((stereo ? hermite (nR + in, tn) : nl) - vr) * darker;
            }

            // (forward, the fade with what is before the start comes before the jump and the one
            // with what is after the end after it; in REVERSE the other way round)
            const bool down = d < 0.0f;
            if (useXfade && p >= xfStart && (! down || looped[u]))
            {
                // LOOP END can be moved back past the play position (a stepped LFO, automation, a
                // shorter sample): beyond the loop end the far side plays alone, it is not extrapolated.
                const float w = clamp01 ((float) (p - xfStart) * xfInv);
                const double q = (p - loopLen) * scale;
                const int iq = (int) q;
                const float tq = (float) (q - (double) iq);
                const float wl = hermite (dL + iq, tq);
                vl += (wl - vl) * w;
                vr += ((stereo ? hermite (dR + iq, tq) : wl) - vr) * w;
            }
            else if (useAfter && p < ls + xfAfter && (down || looped[u]))
            {
                const float w = clamp01 ((float) (p - ls) * afterInv);  // 0 at the loop start: all of what follows the end
                const double q = (p + loopLen) * scale;
                const int iq = (int) q;
                const float tq = (float) (q - (double) iq);
                const float al = hermite (dL + iq, tq);
                vl = al + (vl - al) * w;
                vr = (stereo ? hermite (dR + iq, tq) : al) + (vr - (stereo ? hermite (dR + iq, tq) : al)) * w;
            }

            gl += dgl; gr += dgr;
            outL[i] += vl * gl; outR[i] += vr * gr; raw[i] += 0.5f * (vl + vr) * gm;

            p += rate * (double) d;

            if (s.loopMode == LoopMode::OneShot)
            {
                if (p >= last || p < 0.0) { done[u] = true; p = clamp ((float) p, 0.0f, (float) last); break; }
            }
            else if (s.loopMode == LoopMode::Forward)
            {
                // One loop length back is the ordinary case. More than one out (the loop was moved
                // or is shorter than a step) folds the whole way in, or the position runs off to the end.
                if (d > 0.0f) { if (p >= le) { looped[u] = true; if ((p -= loopLen) >= le) p = ls + std::fmod (p - ls, loopLen); } }
                else          { if (p < ls)  { looped[u] = true; if ((p += loopLen) < ls) p = le - std::fmod (le - p, loopLen); } }
            }
            else if ((d > 0.0f && p >= le) || (d < 0.0f && p < ls))
            {
                // Ping-pong: a position that leaves the loop is folded back into it, as if it had
                // bounced off its ends all the way. (Reflected once, an overshoot of more than a
                // loop length, as when LOOP END is moved back behind the position, landed outside
                // the loop, and bounced off the other end and back again in the samples after.)
                // One still on its way into the loop (from START, before it) plays on into it.
                const double period = 2.0 * loopLen;
                double x = std::fmod (p - ls, period);
                if (x < 0.0) x += period;
                if (x > loopLen) { p = le - (x - loopLen); d = -d; }
                else               p = ls + x;
            }

            if (p < 0.0) p = 0.0; else if (p > top) p = top;
        }

        pos[u] = p; dir[u] = d;
    }

    shownPos = (float) (pos[0] / last);
    fresh = false;
}

// =============================================================================================
void GranularOsc::prepare (float engineRate) noexcept
{
    sr = engineRate;
    (void) hannTable();
}

void GranularOsc::noteOn (uint32_t seed) noexcept
{
    rng.seed (seed);
    for (auto& g : grains) g.active = false;
    untilNext = 0.0f;
    scan = 0.0;
    fresh = true;
}

void GranularOsc::render (float* outL, float* outR, float* raw, int n, const Settings& s) noexcept
{
    std::fill (outL, outL + n, 0.0f);
    std::fill (outR, outR + n, 0.0f);
    std::fill (raw, raw + n, 0.0f);
    if (s.sample == nullptr || s.sample->numFrames < 64 || n <= 0)
        return;

    const SampleData& smp = *s.sample;
    const int N = smp.numFrames;
    const double last = (double) (N - 2);
    const bool stereo = smp.numChannels > 1;
    const double srRatio = smp.sampleRate / (double) sr;
    const auto& hann = hannTable();

    // Density times size is how many grains sound at once, and a voice has room for kMaxGrains.
    // Asked for more, it would have to drop grains while still turning each one down as if all
    // of them played. So the rate is held where the grains fit, and the level stays where it was.
    const float sizeSec = clamp (s.size, 0.002f, 2.0f);
    const float density = std::min (clamp (s.density, 0.5f, 400.0f), kMaxOverlap / sizeSec);
    const float norm = 1.3f / std::sqrt (std::max (1.0f, density * sizeSec));
    const float interval = sr / density;

    for (auto& g : grains)                                       // the sample may have been swapped for a shorter one
        if (g.active && g.mip >= smp.numMips) g.active = false;

    int i = 0;
    while (i < n)
    {
        if (untilNext <= 0.0f)
        {
            Grain* slot = nullptr;
            for (auto& g : grains) if (! g.active) { slot = &g; break; }

            if (slot != nullptr)
            {
                Grain& g = *slot;
                const float sp = clamp01 (s.spray);
                float p01 = s.position + (float) scan + sp * sp * 0.5f * rng.bi();
                p01 -= std::floor (p01);

                const float pr = clamp01 (s.pitchRand);
                const float semis = pr * pr * 12.0f * rng.bi() + s.detune * 0.5f * rng.bi();
                const bool rev = rng.uni() < s.reverse;
                const double rate = std::min ((double) s.ratio * std::exp2 ((double) semis / 12.0) * srRatio, 64.0);

                g.length = std::max (32, (int) (sizeSec * sr));
                g.mip = smp.mipForRate (rate);
                g.scale = 1.0 / (double) (1 << g.mip);
                g.rate = rev ? -rate : rate;

                // The whole grain fits in the sample, so its window is never cut short at the end
                // (half of all grains start near the end at the default position, since spray wraps
                // round): a grain that would run past it starts earlier, and one longer than the
                // whole sample is shortened. Backwards, it starts inside the sample and ends at or after its start.
                double travel = rate * (double) g.length;
                if (travel > last - 2.0)
                {
                    g.length = std::max (8, (int) ((last - 2.0) / rate));
                    travel = rate * (double) g.length;
                }
                const double from = (double) p01 * last;
                g.pos = rev ? std::min (last - 1.0, std::max (from + travel, travel + 1.0))
                            : std::max (0.0, std::min (from, last - 1.0 - travel));
                g.age = 0;
                g.peak = 0.05f + 0.9f * clamp01 (s.shape);

                float pl, prr;
                panGains (s.pan + rng.bi() * clamp01 (s.width), pl, prr);
                g.gL = pl * norm; g.gR = prr * norm; g.gM = norm;
                g.active = true;
            }
            untilNext += interval * (0.5f + rng.uni());
        }

        const int run = std::min (n - i, std::max (1, (int) std::ceil (untilNext)));

        for (auto& g : grains)
        {
            if (! g.active) continue;
            const int count = std::min (run, g.length - g.age);
            const float invLen = 1.0f / (float) g.length;
            const float invRise = 1.0f / g.peak, invFall = 1.0f / (1.0f - g.peak);
            const float* dL = smp.data (0, g.mip);
            const float* dR = smp.data (1, g.mip);
            double p = g.pos;
            int age = g.age;
            bool alive = true;

            for (int j = 0; j < count; ++j)
            {
                if (p < 0.0 || p >= last) { alive = false; break; }
                const double pm = p * g.scale;
                const int ip = (int) pm;
                const float t = (float) (pm - (double) ip);
                const float vl = hermite (dL + ip, t);
                const float vr = stereo ? hermite (dR + ip, t) : vl;
                const float x = (float) age * invLen;
                const float w = hann.at (x < g.peak ? x * invRise : (1.0f - x) * invFall);
                outL[i + j] += vl * w * g.gL;
                outR[i + j] += vr * w * g.gR;
                raw[i + j] += 0.5f * (vl + vr) * w * g.gM;
                p += g.rate;
                ++age;
            }

            g.pos = p; g.age = age;
            if (! alive || age >= g.length) g.active = false;
        }

        untilNext -= (float) run;
        i += run;
    }

    // Scan through the sample: a speed of 1 moves at the sample's natural rate. (Kept in double:
    // one tick's step through a long sample at a slow speed is less than a float near 1 can
    // hold, so a slow SCAN through a minute of audio stood still, in reverse at once and forward
    // from halfway on, and speeds near that were up to 30 % off.)
    scan += (double) s.speed * ((double) n / (double) sr) * (smp.sampleRate / (double) N);
    scan -= std::floor (scan);
    float shown = s.position + (float) scan;
    shownPos = shown - std::floor (shown);

    const float lv0 = fresh ? s.level : levelPrev;
    const float dlv = (s.level - lv0) / (float) n;
    float lv = lv0;
    for (int k = 0; k < n; ++k)
    {
        lv += dlv;
        outL[k] *= lv; outR[k] *= lv;
    }
    levelPrev = s.level;
    fresh = false;
}

// =============================================================================================
void SubOsc::render (float* outL, float* outR, float* raw, int n, int shape, float freq, float level, float pan) noexcept
{
    const float incT = clamp (freq * invSr, 0.0f, 0.45f);
    float pl, pr;
    panGains (pan, pl, pr);
    const float tL = level * pl, tR = level * pr;
    float inc = fresh ? incT : incPrev, gl = fresh ? tL : gLPrev, gr = fresh ? tR : gRPrev;
    const float inv = 1.0f / (float) n;
    const float dInc = (incT - inc) * inv, dgl = (tL - gl) * inv, dgr = (tR - gr) * inv;
    float p = phase;

    for (int i = 0; i < n; ++i)
    {
        inc += dInc;
        p += inc;
        if (p >= 1.0f) p -= 1.0f;

        float v;
        switch (shape)
        {
            case SubShape::Triangle:
                // its two corners rounded off, as the other shapes' edges are, so high notes do not alias
                v = p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
                v += 8.0f * inc * (polyBlamp (p - 0.75f, inc) - polyBlamp (p - 0.25f, inc));
                break;
            case SubShape::Saw:
            {
                float q = p + 0.5f; if (q >= 1.0f) q -= 1.0f;          // zero crossing at phase 0
                v = 2.0f * q - 1.0f - polyBlep (q, inc);
                break;
            }
            case SubShape::Square:
            {
                float q = p + 0.5f; if (q >= 1.0f) q -= 1.0f;
                v = (p < 0.5f ? 1.0f : -1.0f) + polyBlep (p, inc) - polyBlep (q, inc);
                break;
            }
            case SubShape::Pulse:
            {
                float q = p + 0.75f; if (q >= 1.0f) q -= 1.0f;
                v = (p < 0.25f ? 1.0f : -1.0f) + polyBlep (p, inc) - polyBlep (q, inc) + 0.5f;
                break;
            }
            default: v = std::sin (kTwoPiF * p); break;
        }

        gl += dgl; gr += dgr;
        outL[i] = v * gl; outR[i] = v * gr; raw[i] = v;
    }

    phase = p; incPrev = incT; gLPrev = tL; gRPrev = tR;
    fresh = false;
}

// =============================================================================================
void NoiseOsc::noteOn (uint32_t seed) noexcept
{
    chan[0] = Channel();                                 // the colouring filters start from rest,
    chan[1] = Channel();
    for (auto& channel : up) for (auto& u : channel) u.reset();   // and so do those up to the engine's rate (no tail of the last note)
    chan[0].rng.seed (seed * 2654435761u + 1u);
    chan[1].rng.seed (seed * 40503u + 977u);
    fresh = true;
}

float NoiseOsc::Channel::next (int type, float sampleRate, float color) noexcept
{
    const float w = rng.bi();
    auto pinkStep = [this] (float white)
    {
        pink[0] = 0.99886f * pink[0] + white * 0.0555179f;
        pink[1] = 0.99332f * pink[1] + white * 0.0750759f;
        pink[2] = 0.96900f * pink[2] + white * 0.1538520f;
        pink[3] = 0.86650f * pink[3] + white * 0.3104856f;
        pink[4] = 0.55000f * pink[4] + white * 0.5329522f;
        pink[5] = -0.7616f * pink[5] - white * 0.0168980f;
        const float out = (pink[0] + pink[1] + pink[2] + pink[3] + pink[4] + pink[5] + pink[6] + white * 0.5362f) * 0.11f;
        pink[6] = white * 0.115926f;
        return out;
    };

    switch (type)
    {
        case NoiseType::Pink:  return pinkStep (w) * 1.8f;
        case NoiseType::Brown: brown = (brown + 0.02f * w) / 1.02f; return brown * 5.0f;
        case NoiseType::Blue:
        {
            const float pnk = pinkStep (w);
            const float v = (pnk - last) * 3.2f;
            last = pnk;
            return v;
        }
        case NoiseType::Crackle:
            if (rng.uni() < 45.0f / sampleRate) crackle = (rng.uni() < 0.5f ? -1.0f : 1.0f) * (0.4f + 0.6f * rng.uni());
            else crackle *= 0.93f;
            return crackle;
        case NoiseType::Digital:
            if (--holdCount <= 0)
            {
                hold = w;
                holdCount = std::max (1, (int) (sampleRate / (2000.0f * std::exp2 (3.0f * color))));
            }
            return hold;
        default: break;
    }
    return w;
}

void NoiseOsc::render (float* outL, float* outR, float* raw, int n, int type, float level, float pan,
                       float color, float width) noexcept
{
    float pl, pr;
    panGains (pan, pl, pr);
    const float tL = level * pl, tR = level * pr;
    float gl = fresh ? tL : gLPrev, gr = fresh ? tR : gRPrev;
    const float inv = 1.0f / (float) n;
    const float dgl = (tL - gl) * inv, dgr = (tR - gr) * inv;
    width = clamp01 (width);
    color = clamp (color, -1.0f, 1.0f);

    // Made at the host's rate (a piece that is not a whole number of host samples, which the
    // engine does not ask for, is made at its own rate)
    const int m = (os > 1 && n % os == 0) ? n / os : n;
    const float rate = m != n ? hostRate : sr;

    // levels that keep each type where it was at 2x, the default QUALITY, when it was made at the engine's rate
    static constexpr float kTrim[NoiseType::Count] = { 0.70711f, 1.0116f, 1.028f, 0.5565f, 0.6894f, 0.99655f };
    const float trim = kTrim[clampi (type, 0, NoiseType::Count - 1)];

    // Colour: a one-pole low-pass (dark) or high-pass (bright) tilt
    const bool tilt = type != NoiseType::Digital && std::abs (color) > 0.01f;
    float coef = 1.0f, makeup = 1.0f;
    if (tilt)
    {
        const float fc = color < 0.0f ? 20000.0f * std::pow (150.0f / 20000.0f, -color) : 20.0f * std::pow (400.0f, color);
        coef = 1.0f - std::exp (-kTwoPiF * std::min (fc, rate * 0.45f) / rate);
        makeup = color < 0.0f ? 1.0f + 2.5f * -color : 1.0f + color;
    }

    float made[2][kMaxEngineBlock], twice[2][kMaxEngineBlock], wide[2][kMaxEngineBlock];
    const int count = std::min (m, kMaxEngineBlock);
    for (int i = 0; i < count; ++i)
        for (int c = 0; c < 2; ++c)
        {
            float x = chan[c].next (type, rate, color) * trim;
            if (tilt)
            {
                chan[c].lp += (x - chan[c].lp) * coef;
                x = (color < 0.0f ? chan[c].lp : x - chan[c].lp) * makeup;
            }
            made[c][i] = x;
        }

    float* v[2] = { made[0], made[1] };
    if (m != n && os >= 2)
        for (int c = 0; c < 2; ++c)
        {
            up[c][0].process (made[c], twice[c], count);
            v[c] = twice[c];
            if (os == 4)
            {
                up[c][1].process (twice[c], wide[c], 2 * count);
                v[c] = wide[c];
            }
        }

    for (int i = 0; i < std::min (n, kMaxEngineBlock); ++i)
    {
        const float a = v[0][i], b = v[1][i];
        const float right = a + (b - a) * width;
        gl += dgl; gr += dgr;
        outL[i] = a * gl; outR[i] = right * gr; raw[i] = a;
    }

    gLPrev = tL; gRPrev = tR;
    fresh = false;
}

} // namespace cno
