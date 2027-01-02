// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "TextureFactory.h"
#include "Fft.h"

#include <algorithm>
#include <complex>
#include <mutex>

namespace cno
{
namespace
{
constexpr double kRate = 48000.0;

struct Stereo
{
    std::vector<float> l, r;
    explicit Stereo (int n = 0) : l ((size_t) n, 0.0f), r ((size_t) n, 0.0f) {}
    int size() const noexcept { return (int) l.size(); }
};

void normalise (Stereo& s, float targetRms, float maxPeak)
{
    double sum = 0.0; float peak = 0.0f;
    for (int i = 0; i < s.size(); ++i)
    {
        sum += (double) s.l[(size_t) i] * s.l[(size_t) i] + (double) s.r[(size_t) i] * s.r[(size_t) i];
        peak = std::max ({ peak, std::abs (s.l[(size_t) i]), std::abs (s.r[(size_t) i]) });
    }
    if (peak <= 0.0f) return;
    const float rms = (float) std::sqrt (sum / (2.0 * std::max (1, s.size())));
    const float g = std::min (targetRms / std::max (rms, 1.0e-9f), maxPeak / peak);
    for (auto& v : s.l) v *= g;
    for (auto& v : s.r) v *= g;
}

// Gives both channels the same energy, so no sample leans to one side.
void centre (Stereo& s)
{
    double el = 0.0, er = 0.0;
    for (int i = 0; i < s.size(); ++i)
    {
        el += (double) s.l[(size_t) i] * s.l[(size_t) i];
        er += (double) s.r[(size_t) i] * s.r[(size_t) i];
    }
    if (el <= 0.0 || er <= 0.0) return;
    const double mean = std::sqrt (0.5 * (el + er));
    const float gl = (float) (mean / std::sqrt (el)), gr = (float) (mean / std::sqrt (er));
    for (auto& v : s.l) v *= gl;
    for (auto& v : s.r) v *= gr;
}

// One-shots are scaled to a peak instead: their loudness lives in the attack.
void normalisePeak (Stereo& s, float peakTarget)
{
    float peak = 0.0f;
    for (int i = 0; i < s.size(); ++i) peak = std::max ({ peak, std::abs (s.l[(size_t) i]), std::abs (s.r[(size_t) i]) });
    if (peak <= 0.0f) return;
    const float g = peakTarget / peak;
    for (auto& v : s.l) v *= g;
    for (auto& v : s.r) v *= g;
}

void fadeIn (Stereo& s, int samples)
{
    for (int i = 0; i < samples && i < s.size(); ++i)
    {
        const float g = (float) i / (float) samples;
        s.l[(size_t) i] *= g;
        s.r[(size_t) i] *= g;
    }
}

void fadeOut (Stereo& s, int samples)
{
    const int n = s.size();
    for (int i = 0; i < samples && i < n; ++i)
    {
        const float g = (float) i / (float) samples;
        s.l[(size_t) (n - 1 - i)] *= g;
        s.r[(size_t) (n - 1 - i)] *= g;
    }
}

// -------------------------------------------------------------------------------------------
// Spectral pad synthesis: every partial is smeared into a narrow band of sine components with
// random phases, and one inverse FFT turns the whole spectrum into a seamless loop. The band
// width is what makes it sound like an ensemble rather than one static waveform.
// -------------------------------------------------------------------------------------------
struct Partial { double freq, amp, bwHz; };

struct Formant { double freq, bw, gain; };

double formantGain (double f, const Formant* fm, int count, double floorLevel = 0.03)
{
    double g = floorLevel;
    for (int i = 0; i < count; ++i)
    {
        const double d = (f - fm[i].freq) / fm[i].bw;
        g += fm[i].gain * std::exp (-d * d);
    }
    return g;
}

template <typename NoiseFn>
Stereo padSynth (int order, const std::vector<Partial>& partials, NoiseFn&& noise, uint32_t seed, double spread)
{
    const int n = 1 << order;
    const int half = n / 2;
    const double binHz = kRate / (double) n;
    std::vector<float> mag ((size_t) half, 0.0f);

    for (const auto& p : partials)
    {
        if (p.amp <= 0.0 || p.freq <= 0.0 || p.freq >= kRate * 0.45) continue;
        const double centre = p.freq / binHz;
        const double bw = std::max (p.bwHz / binHz, 0.6);
        const int lo = std::max (1, (int) (centre - 4.0 * bw)), hi = std::min (half - 1, (int) (centre + 4.0 * bw) + 1);
        const double scale = p.amp / std::sqrt (bw);        // equal energy whatever the band width
        for (int b = lo; b <= hi; ++b)
        {
            const double d = ((double) b - centre) / bw;
            mag[(size_t) b] += (float) (scale * std::exp (-d * d));
        }
    }

    for (int b = 1; b < half; ++b)
    {
        const double a = noise ((double) b * binHz);
        if (a > 0.0) mag[(size_t) b] += (float) a;
    }

    Stereo out (n);
    std::vector<std::complex<float>> buf ((size_t) n);
    std::vector<float> phase ((size_t) half);
    Rng rng (seed);
    for (auto& ph : phase) ph = rng.uni() * kTwoPiF;

    for (int c = 0; c < 2; ++c)
    {
        buf[0] = 0.0f;
        buf[(size_t) half] = 0.0f;
        for (int b = 1; b < half; ++b)
        {
            const float ph = phase[(size_t) b] + (c == 1 ? (float) spread * rng.bi() * kPiF : 0.0f);
            const std::complex<float> v (mag[(size_t) b] * std::cos (ph), mag[(size_t) b] * std::sin (ph));
            buf[(size_t) b] = v;
            buf[(size_t) (n - b)] = std::conj (v);
        }
        fft (buf.data(), n, true);
        auto& dst = c == 0 ? out.l : out.r;
        for (int i = 0; i < n; ++i) dst[(size_t) i] = buf[(size_t) i].real();
    }
    return out;
}

auto noNoise = [] (double) { return 0.0; };

double cents (double c) { return std::exp2 (c / 1200.0) - 1.0; }

// Harmonic series with a per-harmonic amplitude function.
template <typename AmpFn>
std::vector<Partial> harmonics (double f0, double bwCents, double bwGrowth, AmpFn&& amp, int maxHarmonic = 160)
{
    std::vector<Partial> p;
    for (int h = 1; h <= maxHarmonic; ++h)
    {
        const double f = f0 * h;
        if (f > 18000.0) break;
        const double a = amp (h, f);
        if (a > 1.0e-5) p.push_back ({ f, a, cents (bwCents) * f0 * std::pow ((double) h, bwGrowth) });
    }
    return p;
}

// -------------------------------------------------------------------------------------------
// Modal synthesis for struck and plucked one-shots: a sum of decaying sine partials.
// -------------------------------------------------------------------------------------------
struct Mode { double freq, amp, decay, pan; };   // decay: seconds to fall by 60 dB

void addModes (Stereo& s, const std::vector<Mode>& modes, uint32_t seed)
{
    Rng rng (seed);
    const int n = s.size();
    for (const auto& m : modes)
    {
        if (m.freq >= kRate * 0.45 || m.amp == 0.0) continue;
        const double w = kTwoPi * m.freq / kRate;
        const double r = std::pow (10.0, -3.0 / (std::max (m.decay, 0.01) * kRate));
        const double cr = r * std::cos (w), sr = r * std::sin (w);
        const double ph = (double) rng.uni() * 0.6;
        double re = m.amp * std::sin (ph), im = m.amp * std::cos (ph);       // output = re; starts near zero
        const float gl = (float) std::sqrt (0.5 * (1.0 - m.pan)), gr = (float) std::sqrt (0.5 * (1.0 + m.pan));
        for (int i = 0; i < n; ++i)
        {
            s.l[(size_t) i] += (float) re * gl;
            s.r[(size_t) i] += (float) re * gr;
            const double t = re * cr + im * sr;
            im = im * cr - re * sr;
            re = t;
        }
    }
}

// A short filtered noise burst: the sound of the mallet, hammer or pick.
void addStrike (Stereo& s, double lengthSeconds, double brightnessHz, double amp, uint32_t seed)
{
    Rng rng (seed);
    const int n = std::min (s.size(), (int) (lengthSeconds * kRate));
    const double a = 1.0 - std::exp (-kTwoPi * brightnessHz / kRate);
    double lpL = 0.0, lpR = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double env = std::pow (1.0 - (double) i / (double) n, 3.0);
        lpL += a * ((double) rng.bi() - lpL);
        lpR += a * ((double) rng.bi() - lpR);
        s.l[(size_t) i] += (float) (lpL * env * amp);
        s.r[(size_t) i] += (float) (lpR * env * amp);
    }
}

// -------------------------------------------------------------------------------------------
// Building blocks for drums and effects: a state-variable filter, band-limited oscillators,
// shaped noise and falling sine tones.
// -------------------------------------------------------------------------------------------
struct Svf    // trapezoidal state-variable filter; band output has unity gain at its peak
{
    double ic1 = 0.0, ic2 = 0.0, a1 = 0.0, a2 = 0.0, a3 = 0.0, k = 1.0;

    void set (double hz, double q) noexcept
    {
        const double g = std::tan (kPi * std::clamp (hz, 10.0, kRate * 0.48) / kRate);
        k = 1.0 / q;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void run (double x, double& low, double& band, double& high) noexcept
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        low = v2;
        band = k * v1;
        high = x - k * v1 - v2;
    }

    double lp (double x) noexcept { double l, b, h; run (x, l, b, h); return l; }
    double bp (double x) noexcept { double l, b, h; run (x, l, b, h); return b; }
    double hp (double x) noexcept { double l, b, h; run (x, l, b, h); return h; }
};

constexpr double kButterworth = 0.70710678;

double polyBlep (double t, double dt) noexcept
{
    if (t < dt)        { t /= dt;               return t + t - t * t - 1.0; }
    if (t > 1.0 - dt)  { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
    return 0.0;
}

struct BlepOsc
{
    double phase = 0.0, dt = 0.0;

    double saw() noexcept
    {
        const double v = 2.0 * phase - 1.0 - polyBlep (phase, dt);
        advance();
        return v;
    }

    double square() noexcept
    {
        double v = phase < 0.5 ? 1.0 : -1.0;
        v += polyBlep (phase, dt);
        v -= polyBlep (std::fmod (phase + 0.5, 1.0), dt);
        advance();
        return v;
    }

    void advance() noexcept { phase += dt; if (phase >= 1.0) phase -= 1.0; }
};

// Band-passed noise under an envelope. width 0 puts the same noise in both channels, 1 puts
// independent noise in each.
template <typename EnvFn>
void addNoise (Stereo& s, double hpHz, double lpHz, double amp, double width, uint32_t seed, EnvFn&& env)
{
    Rng rng (seed);
    Svf h[2], l[2];
    for (int c = 0; c < 2; ++c) { h[c].set (hpHz, kButterworth); l[c].set (lpHz, kButterworth); }
    const double wc = std::sqrt (1.0 - width), wi = std::sqrt (width);
    for (int i = 0; i < s.size(); ++i)
    {
        const double e = amp * env ((double) i / kRate);
        const double common = rng.bi(), a = rng.bi(), b = rng.bi();
        s.l[(size_t) i] += (float) (l[0].lp (h[0].hp (wc * common + wi * a)) * e);
        s.r[(size_t) i] += (float) (l[1].lp (h[1].hp (wc * common + wi * b)) * e);
    }
}

// A sine that falls from startHz towards endHz with time constant `sweep`, holds full level
// for `hold` seconds, then decays with time constant `decay`. drive > 0 saturates it.
void addDrop (Stereo& s, double startHz, double endHz, double sweep, double hold, double decay, double amp, double drive = 0.0)
{
    double ph = 0.0;
    const double norm = drive > 0.0 ? 1.0 / std::tanh (drive) : 1.0;
    for (int i = 0; i < s.size(); ++i)
    {
        const double t = (double) i / kRate;
        const double env = t < hold ? 1.0 : std::exp (-(t - hold) / decay);
        double v = std::sin (ph) * env;
        if (drive > 0.0) v = std::tanh (drive * v) * norm;
        s.l[(size_t) i] += (float) (amp * v);
        s.r[(size_t) i] += (float) (amp * v);
        ph += kTwoPi * (endHz + (startHz - endHz) * std::exp (-t / sweep)) / kRate;
        if (ph > kTwoPi) ph -= kTwoPi;
    }
}

// A bank of square waves at unrelated pitches, high-passed: the metallic noise of hats,
// cymbals and cowbells. Mono.
template <typename EnvFn>
void addMetal (Stereo& s, const std::vector<double>& freqs, double hpHz, double lpHz, double amp, uint32_t seed, EnvFn&& env)
{
    Rng rng (seed);
    std::vector<BlepOsc> osc;
    for (double f : freqs) osc.push_back ({ (double) rng.uni(), f / kRate });
    Svf h1, h2, l1;
    h1.set (hpHz, kButterworth);
    h2.set (hpHz, kButterworth);
    l1.set (lpHz, kButterworth);
    const double scale = amp / (double) std::max<size_t> (1, freqs.size());
    for (int i = 0; i < s.size(); ++i)
    {
        double sum = 0.0;
        for (auto& o : osc) sum += o.square();
        const float v = (float) (l1.lp (h2.hp (h1.hp (sum))) * scale * env ((double) i / kRate));
        s.l[(size_t) i] += v;
        s.r[(size_t) i] += v;
    }
}

// Adds a short event to a looping texture, wrapping around its end.
void addWrapped (Stereo& s, int at, float v, double pan, int i)
{
    const size_t idx = (size_t) ((at + i) & (s.size() - 1));
    s.l[idx] += v * (float) std::sqrt (0.5 * (1.0 - pan));
    s.r[idx] += v * (float) std::sqrt (0.5 * (1.0 + pan));
}

double smoothstep (double x) noexcept
{
    x = std::clamp (x, 0.0, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

// -------------------------------------------------------------------------------------------
// The library
// -------------------------------------------------------------------------------------------
const double kC2 = 65.406391, kC3 = 130.812783, kC4 = 261.625565;
constexpr int kPadOrder = 18;        // 262144 frames, 5.46 s

Stereo analogStrings()
{
    const Formant body[] = { { 500.0, 400.0, 0.6 }, { 2600.0, 1400.0, 0.5 } };
    return padSynth (kPadOrder, harmonics (kC3, 22.0, 1.0, [&] (int h, double f) { return formantGain (f, body, 2, 0.35) / h; }), noNoise, 11, 0.9);
}

Stereo choir (const Formant* fm, int count, uint32_t seed, double breath, double f0 = kC3)
{
    auto partials = harmonics (f0, 38.0, 0.9, [&] (int h, double f) { return formantGain (f, fm, count, 0.012) / std::pow ((double) h, 0.75); });
    return padSynth (kPadOrder, partials, [&] (double f) { return breath * formantGain (f, fm, count, 0.01) * std::exp (-f / 9000.0); }, seed, 1.0);
}

Stereo choirAah()
{
    const Formant fm[] = { { 800.0, 110.0, 1.0 }, { 1150.0, 130.0, 0.63 }, { 2900.0, 200.0, 0.14 }, { 3900.0, 260.0, 0.07 }, { 4950.0, 300.0, 0.02 } };
    return choir (fm, 5, 21, 0.0015);
}

Stereo choirOoh()
{
    const Formant fm[] = { { 350.0, 90.0, 1.0 }, { 700.0, 110.0, 0.3 }, { 2700.0, 200.0, 0.06 }, { 3800.0, 260.0, 0.03 }, { 4950.0, 300.0, 0.01 } };
    return choir (fm, 5, 22, 0.0012);
}

Stereo vocalMist()
{
    const Formant fm[] = { { 600.0, 160.0, 1.0 }, { 1700.0, 260.0, 0.4 }, { 2800.0, 320.0, 0.2 }, { 3900.0, 400.0, 0.1 } };
    return choir (fm, 4, 23, 0.012);
}

Stereo warmPad()
{
    return padSynth (kPadOrder, harmonics (kC3, 34.0, 1.0, [] (int h, double) { return 1.0 / std::pow ((double) h, 1.55); }), noNoise, 31, 1.0);
}

Stereo glassPad()
{
    std::vector<Partial> p;
    const double ratios[] = { 1.0, 2.0, 2.76, 4.0, 5.404, 6.0, 8.933, 11.34, 13.0, 16.0, 18.64, 24.0 };
    const double amps[]   = { 1.0, 0.45, 0.5, 0.2, 0.34, 0.12, 0.22, 0.12, 0.08, 0.06, 0.05, 0.03 };
    for (int i = 0; i < 12; ++i)
        p.push_back ({ kC3 * 2.0 * ratios[i], amps[i], cents (7.0) * kC3 * 2.0 * std::sqrt (ratios[i]) });
    return padSynth (kPadOrder, p, noNoise, 41, 1.0);
}

Stereo bowedMetal()
{
    std::vector<Partial> p;
    for (int k = 1; k <= 28; ++k)
    {
        const double ratio = std::pow ((double) k, 1.43) * (1.0 + 0.012 * std::sin (k * 2.7));
        p.push_back ({ kC3 * ratio, 1.0 / std::pow ((double) k, 0.85), cents (4.0 + 0.5 * k) * kC3 * ratio });
    }
    return padSynth (kPadOrder, p, [] (double f) { return 0.0006 * std::exp (-f / 5000.0); }, 51, 1.0);
}

Stereo organHall()
{
    const double draw[] = { 0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0 };
    const double amps[] = { 0.7, 1.0, 0.55, 0.8, 0.35, 0.5, 0.15, 0.2, 0.3 };
    std::vector<Partial> p;
    for (int i = 0; i < 9; ++i) p.push_back ({ kC3 * draw[i], amps[i], cents (5.0) * kC3 * draw[i] });
    return padSynth (kPadOrder, p, noNoise, 61, 0.8);
}

Stereo deepDrone()
{
    auto p = harmonics (kC2, 14.0, 1.25, [] (int h, double) { return ((h & 1) ? 1.0 : 0.45) / std::pow ((double) h, 1.2); }, 120);
    return padSynth (kPadOrder, p, [] (double f) { return 0.0012 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 420.0)) * 1.6); }, 71, 1.0);
}

Stereo shimmer()
{
    std::vector<Partial> p;
    for (int oct = 0; oct < 7; ++oct)
    {
        const double f = kC3 * std::exp2 ((double) oct);
        const double a = std::exp (-std::abs (oct - 3.5) * 0.45);
        p.push_back ({ f, a, cents (18.0) * f });
        p.push_back ({ f * 1.4983, a * 0.42, cents (18.0) * f * 1.4983 });        // fifths
        p.push_back ({ f * 1.2599, a * 0.12, cents (18.0) * f * 1.2599 });        // a hint of thirds
    }
    return padSynth (kPadOrder, p, [] (double f) { return f > 5000.0 ? 0.0005 * std::exp (-(f - 5000.0) / 6000.0) : 0.0; }, 81, 1.0);
}

Stereo brassEnsemble()
{
    const Formant body[] = { { 950.0, 650.0, 1.0 }, { 2400.0, 900.0, 0.35 } };
    return padSynth (kPadOrder, harmonics (kC3, 16.0, 1.0, [&] (int h, double f) { return formantGain (f, body, 2, 0.05) / std::pow ((double) h, 0.6); }), noNoise, 91, 0.8);
}

Stereo hollowReed()
{
    const Formant body[] = { { 1300.0, 700.0, 1.0 } };
    return padSynth (kPadOrder, harmonics (kC3, 18.0, 1.0, [&] (int h, double f) { return (h & 1) ? formantGain (f, body, 1, 0.25) / h : 0.02 / h; }), noNoise, 101, 0.7);
}

// ---- atmospheres ----
template <typename EnvFn>
void modulate (Stereo& s, EnvFn&& env)
{
    const int n = s.size();
    for (int i = 0; i < n; ++i)
    {
        const double t = (double) i / (double) n;        // 0..1 over the loop
        s.l[(size_t) i] *= (float) env (t, 0);
        s.r[(size_t) i] *= (float) env (t, 1);
    }
}

Stereo air()
{
    return padSynth (kPadOrder, {}, [] (double f) { return std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 6500.0)) * 1.1); }, 111, 1.0);
}

Stereo wind()
{
    auto s = padSynth (kPadOrder, {}, [] (double f) { return std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 700.0)) * 1.5); }, 121, 1.0);
    auto whistle = padSynth (kPadOrder, {}, [] (double f) { const double d = std::log2 (std::max (f, 20.0) / 1900.0) * 9.0; return std::exp (-d * d); }, 122, 1.0);
    modulate (s, [] (double t, int c) { return 0.55 + 0.3 * std::sin (kTwoPi * (2.0 * t + 0.13 * c)) + 0.15 * std::sin (kTwoPi * (5.0 * t + 0.4 + 0.2 * c)); });
    modulate (whistle, [] (double t, int c) { const double m = 0.5 + 0.5 * std::sin (kTwoPi * (3.0 * t + 0.25 * c)); return 0.5 * m * m * m; });
    for (int i = 0; i < s.size(); ++i) { s.l[(size_t) i] += whistle.l[(size_t) i]; s.r[(size_t) i] += whistle.r[(size_t) i]; }
    return s;
}

Stereo ocean()
{
    auto s = padSynth (kPadOrder, {}, [] (double f) { return std::pow (std::max (f, 30.0) / 200.0, -0.55) * (f < 9000.0 ? 1.0 : std::exp (-(f - 9000.0) / 3000.0)); }, 131, 1.0);
    modulate (s, [] (double t, int c)
    {
        const double ph = t + 0.04 * c;
        const double wave = 0.5 - 0.5 * std::cos (kTwoPi * ph);                  // one long swell per loop
        return 0.2 + 0.8 * std::pow (wave, 2.2);
    });
    return s;
}

Stereo rain()
{
    const int n = 1 << kPadOrder;
    auto s = padSynth (kPadOrder, {}, [] (double f) { return 0.5 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 5000.0)) * 0.9); }, 141, 1.0);
    normalise (s, 0.035f, 0.5f);
    Rng rng (142);
    for (int d = 0; d < 900; ++d)                                               // individual drops, wrapped around the loop
    {
        const int at = (int) (rng.uni() * (float) n);
        const double f = 1500.0 + 6000.0 * rng.uni() * rng.uni();
        const double amp = 0.05 + 0.3 * std::pow ((double) rng.uni(), 3.0);
        const double pan = rng.bi();
        const int len = 300 + (int) (rng.uni() * 900.0f);
        const double w = kTwoPi * f / kRate;
        for (int i = 0; i < len; ++i)
        {
            const double env = std::exp (-6.0 * (double) i / (double) len);
            const float v = (float) (amp * env * std::sin (w * i));
            const size_t idx = (size_t) ((at + i) & (n - 1));
            s.l[idx] += v * (float) std::sqrt (0.5 * (1.0 - pan));
            s.r[idx] += v * (float) std::sqrt (0.5 * (1.0 + pan));
        }
    }
    return s;
}

Stereo vinyl()
{
    const int n = 1 << kPadOrder;
    auto s = padSynth (kPadOrder, { { 50.0, 0.004, 0.6 }, { 100.0, 0.002, 0.6 }, { 150.0, 0.001, 0.6 } },
                       [] (double f) { return 0.00002 * std::pow (std::max (f, 30.0) / 1000.0, -0.4); }, 151, 0.6);
    normalise (s, 0.02f, 0.5f);
    Rng rng (152);
    for (int c = 0; c < 420; ++c)                                               // crackles and pops
    {
        const int at = (int) (rng.uni() * (float) n);
        const bool pop = rng.uni() < 0.06f;
        const double amp = pop ? 0.5 + 0.4 * rng.uni() : 0.04 + 0.25 * std::pow ((double) rng.uni(), 2.5);
        const int len = pop ? 90 : 12 + (int) (rng.uni() * 20.0f);
        const double pan = rng.bi() * 0.7;
        const double sign = rng.uni() < 0.5f ? -1.0 : 1.0;
        for (int i = 0; i < len; ++i)
        {
            const double x = (double) i / (double) len;
            const float v = (float) (sign * amp * std::exp (-7.0 * x) * std::cos (kPi * x * (pop ? 3.0 : 1.0)));
            const size_t idx = (size_t) ((at + i) & (n - 1));
            s.l[idx] += v * (float) std::sqrt (0.5 * (1.0 - pan));
            s.r[idx] += v * (float) std::sqrt (0.5 * (1.0 + pan));
        }
    }
    return s;
}

// ---- one-shots ----
Stereo bell()
{
    Stereo s ((int) (kRate * 5.0));
    const double ratios[] = { 0.5, 1.0, 1.183, 1.506, 2.0, 2.514, 2.662, 3.011, 4.166, 5.433, 6.796, 8.215 };
    const double amps[]   = { 0.35, 1.0, 0.55, 0.45, 0.7, 0.3, 0.28, 0.22, 0.2, 0.13, 0.09, 0.06 };
    std::vector<Mode> m;
    for (int i = 0; i < 12; ++i)
        for (int k = 0; k < 2; ++k)                                             // doubled, slightly detuned: slow beating
            m.push_back ({ kC4 * ratios[i] * (1.0 + (k ? 0.0011 : -0.0007) * (1 + i % 3)), amps[i] * 0.5,
                           5.5 / (1.0 + 0.45 * ratios[i]), (k ? 0.5 : -0.5) * (0.3 + 0.05 * i) });
    addModes (s, m, 201);
    addStrike (s, 0.012, 7000.0, 0.5, 202);
    fadeOut (s, 2400);
    return s;
}

Stereo kalimba()
{
    Stereo s ((int) (kRate * 2.5));
    addModes (s, { { kC4, 1.0, 2.2, 0.0 }, { kC4 * 2.0, 0.06, 1.0, -0.2 }, { kC4 * 5.37, 0.22, 0.25, 0.25 }, { kC4 * 6.27, 0.12, 0.18, -0.3 },
                   { kC4 * 9.9, 0.06, 0.09, 0.1 }, { kC4 * 0.5, 0.05, 0.6, 0.0 } }, 211);
    addStrike (s, 0.006, 5000.0, 0.35, 212);
    fadeOut (s, 2400);
    return s;
}

Stereo marimba()
{
    Stereo s ((int) (kRate * 2.0));
    addModes (s, { { kC4, 1.0, 1.3, 0.0 }, { kC4 * 3.93, 0.28, 0.3, -0.2 }, { kC4 * 9.6, 0.09, 0.1, 0.2 }, { kC4 * 0.995, 0.3, 1.1, 0.3 },
                   { kC4 * 2.0, 0.04, 0.5, -0.1 } }, 221);
    addStrike (s, 0.008, 2500.0, 0.3, 222);
    fadeOut (s, 2400);
    return s;
}

Stereo musicBox()
{
    Stereo s ((int) (kRate * 3.5));
    const double f = kC4 * 2.0;
    addModes (s, { { f, 1.0, 3.0, -0.1 }, { f * 1.002, 0.5, 2.6, 0.2 }, { f * 3.02, 0.3, 1.2, 0.3 }, { f * 5.94, 0.2, 0.6, -0.3 },
                   { f * 9.8, 0.1, 0.3, 0.1 }, { f * 14.7, 0.05, 0.18, -0.15 } }, 231);
    addStrike (s, 0.004, 9000.0, 0.3, 232);
    fadeOut (s, 2400);
    return s;
}

Stereo glassHit()
{
    Stereo s ((int) (kRate * 4.0));
    std::vector<Mode> m;
    Rng rng (241);
    for (int k = 1; k <= 22; ++k)
    {
        const double ratio = 1.0 + 0.71 * (k - 1) + 0.045 * (k - 1) * (k - 1) + 0.03 * rng.bi();
        m.push_back ({ kC4 * 2.0 * ratio, 1.0 / (1.0 + 0.35 * k), 3.8 / (1.0 + 0.3 * k), (double) rng.bi() * 0.6 });
    }
    addModes (s, m, 242);
    addStrike (s, 0.003, 12000.0, 0.5, 243);
    fadeOut (s, 2400);
    return s;
}

Stereo feltPiano()
{
    Stereo s ((int) (kRate * 5.0));
    std::vector<Mode> m;
    constexpr double B = 0.00035;                                               // string stiffness
    for (int h = 1; h <= 44; ++h)
    {
        const double f = kC4 * h * std::sqrt (1.0 + B * h * h);
        const double amp = std::exp (-(double) h / 7.5) / std::pow ((double) h, 0.35) * (1.0 - 0.6 * std::exp (-std::pow ((h - 8.0) / 1.2, 2.0)));
        const double decay = 6.5 / (1.0 + 0.22 * h);
        m.push_back ({ f * 0.99965, amp * 0.5, decay, -0.25 });                  // two strings a fraction of a cent apart
        m.push_back ({ f * 1.00035, amp * 0.5, decay * 0.92, 0.25 });
    }
    addModes (s, m, 251);
    addStrike (s, 0.02, 900.0, 0.22, 252);
    fadeOut (s, 4800);
    return s;
}

// Karplus-Strong string with a two-point average loop filter and a pick-position comb.
Stereo pluckedString()
{
    Stereo s ((int) (kRate * 4.0));
    for (int c = 0; c < 2; ++c)
    {
        Rng rng (261);                                                           // the same pluck in both channels
        const double period = kRate / (kC4 * (c ? 1.0006 : 0.9994));
        const int len = (int) (period - 0.6);                                    // the averaging filter adds half a sample
        const double frac = period - 0.5 - (double) len;                         // 0.1 .. 1.1, made up by an all-pass
        const double ap = (1.0 - frac) / (1.0 + frac);
        std::vector<double> line ((size_t) len);
        double lp = 0.0;
        for (auto& v : line) { lp += 0.45 * ((double) rng.bi() - lp); v = lp; }
        const int pick = std::max (1, len / 5);
        for (int i = len - 1; i >= pick; --i) line[(size_t) i] -= line[(size_t) (i - pick)];

        auto& out = c == 0 ? s.l : s.r;
        double prev = 0.0, apX = 0.0, apY = 0.0;
        int idx = 0;
        for (int i = 0; i < s.size(); ++i)
        {
            const double x = line[(size_t) idx];
            out[(size_t) i] = (float) x;
            const double avg = 0.5 * (x + prev) * 0.9985;
            prev = x;
            const double y = ap * avg + apX - ap * apY;
            apX = avg; apY = y;
            line[(size_t) idx] = y;
            if (++idx >= len) idx = 0;
        }
    }
    fadeOut (s, 4800);
    return s;
}

// ---- more voices ----
Stereo choirEeh()
{
    const Formant fm[] = { { 270.0, 90.0, 1.0 }, { 2300.0, 180.0, 0.35 }, { 3000.0, 220.0, 0.25 }, { 3700.0, 260.0, 0.08 }, { 4950.0, 300.0, 0.02 } };
    return choir (fm, 5, 24, 0.0012);
}

Stereo choirEhh()
{
    const Formant fm[] = { { 530.0, 100.0, 1.0 }, { 1850.0, 160.0, 0.45 }, { 2500.0, 200.0, 0.2 }, { 3500.0, 260.0, 0.07 }, { 4950.0, 300.0, 0.02 } };
    return choir (fm, 5, 25, 0.0014);
}

Stereo choirOhh()
{
    const Formant fm[] = { { 450.0, 100.0, 1.0 }, { 800.0, 110.0, 0.5 }, { 2830.0, 200.0, 0.07 }, { 3800.0, 260.0, 0.03 }, { 4950.0, 300.0, 0.01 } };
    return choir (fm, 5, 26, 0.0012);
}

Stereo bassChoir()
{
    const Formant fm[] = { { 400.0, 80.0, 1.0 }, { 750.0, 100.0, 0.45 }, { 2400.0, 180.0, 0.1 }, { 3300.0, 240.0, 0.04 } };
    return choir (fm, 4, 27, 0.0010, kC2);
}

// Two breaths a loop: a soft "oo" in, a longer "ah" out, with a pause between.
Stereo breath()
{
    const Formant ah[] = { { 700.0, 250.0, 1.0 }, { 1200.0, 300.0, 0.6 }, { 2600.0, 400.0, 0.35 }, { 3500.0, 500.0, 0.2 } };
    const Formant oo[] = { { 350.0, 200.0, 1.0 }, { 900.0, 300.0, 0.4 }, { 2400.0, 400.0, 0.25 }, { 4200.0, 800.0, 0.2 } };
    auto out = padSynth (kPadOrder, {}, [&] (double f) { return formantGain (f, ah, 4, 0.05) * std::exp (-f / 7000.0); }, 281, 1.0);
    auto in  = padSynth (kPadOrder, {}, [&] (double f) { return formantGain (f, oo, 4, 0.08) * std::min (1.0, f / 1500.0); }, 282, 1.0);
    modulate (out, [] (double t, int c)
    {
        const double u = std::fmod (2.0 * t + 0.01 * c, 1.0);
        if (u < 0.42 || u > 0.97) return 0.0;
        const double w = std::sin (kPi * (u - 0.42) / 0.55);
        return w * w;
    });
    modulate (in, [] (double t, int c)
    {
        const double u = std::fmod (2.0 * t + 0.01 * c, 1.0);
        if (u > 0.38) return 0.0;
        const double w = std::sin (kPi * u / 0.38);
        return 0.5 * w * w;
    });
    for (int i = 0; i < out.size(); ++i) { out.l[(size_t) i] += in.l[(size_t) i]; out.r[(size_t) i] += in.r[(size_t) i]; }
    return out;
}

// Unvoiced vowels, a, i and u, fading into one another three times a loop.
Stereo whisper()
{
    const Formant vowels[3][4] = {
        { { 800.0, 150.0, 1.0 }, { 1200.0, 170.0, 0.6 }, { 2600.0, 250.0, 0.3 }, { 3500.0, 300.0, 0.15 } },
        { { 300.0, 120.0, 0.6 }, { 2300.0, 200.0, 1.0 }, { 3000.0, 250.0, 0.6 }, { 3700.0, 300.0, 0.3 } },
        { { 350.0, 120.0, 1.0 }, { 750.0, 140.0, 0.5 }, { 2500.0, 250.0, 0.15 }, { 3500.0, 300.0, 0.08 } },
    };
    Stereo sum (1 << kPadOrder);
    for (int k = 0; k < 3; ++k)
    {
        auto v = padSynth (kPadOrder, {}, [&] (double f)
        {
            const double hiss = 0.15 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 7000.0)) * 2.0);
            return formantGain (f, vowels[k], 4, 0.02) + hiss;
        }, 291 + (uint32_t) k, 1.0);
        // cos^2 windows a third of a cycle apart always add up to 1.5
        modulate (v, [k] (double t, int c)
        {
            const double w = std::cos (kPi * 3.0 * t - kPi * k / 3.0 + 0.05 * c);
            return w * w * (0.8 + 0.2 * std::sin (kTwoPi * 5.0 * t));
        });
        for (int i = 0; i < sum.size(); ++i) { sum.l[(size_t) i] += v.l[(size_t) i]; sum.r[(size_t) i] += v.r[(size_t) i]; }
    }
    return sum;
}

// ---- more atmospheres ----
Stereo fire()
{
    const int n = 1 << kPadOrder;
    auto s = padSynth (kPadOrder, {}, [] (double f)
    {
        return (f > 25.0 ? 1.0 / (1.0 + std::pow (f / 180.0, 2.0)) : 0.0) + 0.02 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 4500.0)) * 1.2);
    }, 301, 1.0);
    const auto activity = [] (double t, int c)
    {
        return 0.6 + 0.25 * std::sin (kTwoPi * (3.0 * t + 0.1 * c)) + 0.15 * std::sin (kTwoPi * (7.0 * t + 0.3))
                   + 0.1 * std::sin (kTwoPi * (13.0 * t + 0.7 + 0.2 * c));
    };
    modulate (s, activity);
    normalise (s, 0.05f, 0.5f);

    Rng rng (302);
    for (int e = 0; e < 2400; ++e)                                               // crackles come in bursts
    {
        const int at = (int) (rng.uni() * (float) n);
        if (rng.uni() > 0.5 * activity ((double) at / n, 0)) continue;
        const double pan = rng.bi() * 0.8;
        if (rng.uni() < 0.75f)                                                  // a tick: a few bright samples of noise
        {
            const int len = 30 + (int) (rng.uni() * 90.0f);
            const double amp = 0.02 + 0.3 * std::pow ((double) rng.uni(), 4.0);
            double prev = 0.0;
            for (int i = 0; i < len; ++i)
            {
                const double x = rng.bi(), hp = x - prev;
                prev = x;
                addWrapped (s, at, (float) (amp * hp * std::exp (-7.0 * i / len)), pan, i);
            }
        }
        else                                                                    // a pop: a short, low ring
        {
            const int len = 200 + (int) (rng.uni() * 400.0f);
            const double amp = 0.1 + 0.4 * std::pow ((double) rng.uni(), 3.0);
            const double w = kTwoPi * (400.0 + 1200.0 * rng.uni()) / kRate;
            for (int i = 0; i < len; ++i)
                addWrapped (s, at, (float) (amp * std::sin (w * i) * std::exp (-6.0 * i / len)), pan, i);
        }
    }
    return s;
}

// Wind that rises and drops away: the higher band only speaks in the gusts.
Stereo windGusts()
{
    auto low  = padSynth (kPadOrder, {}, [] (double f) { return std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 280.0)) * 1.8); }, 311, 1.0);
    auto high = padSynth (kPadOrder, {}, [] (double f) { return 0.6 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 1400.0)) * 2.2); }, 312, 1.0);
    const auto gust = [] (double t, int c)
    {
        const double g = 0.45 + 0.25 * std::sin (kTwoPi * (t + 0.05 * c)) + 0.2 * std::sin (kTwoPi * (2.0 * t + 0.31 + 0.04 * c))
                       + 0.12 * std::sin (kTwoPi * (4.0 * t + 0.67)) + 0.08 * std::sin (kTwoPi * (7.0 * t + 0.2));
        return std::clamp (g, 0.05, 1.0);
    };
    modulate (low, [&] (double t, int c) { const double g = gust (t, c); return 0.15 + 0.85 * g * g; });
    modulate (high, [&] (double t, int c) { const double g = gust (t, c); return 1.3 * g * g * g * g; });
    for (int i = 0; i < low.size(); ++i) { low.l[(size_t) i] += high.l[(size_t) i]; low.r[(size_t) i] += high.r[(size_t) i]; }
    return low;
}

// Bubbles ring at a pitch set by their size and glide up as they rise.
Stereo bubbles()
{
    const int n = 1 << kPadOrder;
    auto s = padSynth (kPadOrder, {}, [] (double f) { return 0.4 / (1.0 + std::pow (std::max (f, 20.0) / 300.0, 2.0)); }, 321, 1.0);
    normalise (s, 0.02f, 0.3f);
    Rng rng (322);
    int at = 0;
    for (int b = 0; b < 650; ++b)
    {
        at = rng.uni() < 0.4f ? at + 240 + (int) (rng.uni() * 1700.0f) : (int) (rng.uni() * (float) n);    // some follow one another
        const double f0 = 350.0 + 2600.0 * std::pow ((double) rng.uni(), 2.2);
        const double tau = 0.0035 + 2.2 / f0;
        const double rise = 0.15 + 0.5 * rng.uni();
        const double amp = 0.08 + 0.4 * std::pow ((double) rng.uni(), 3.0);
        const double pan = rng.bi() * 0.7;
        const int len = (int) (6.0 * tau * kRate);
        double ph = 0.0;
        for (int i = 0; i < len; ++i)
        {
            const double t = (double) i / kRate;
            const double attack = std::min (1.0, (double) i / 48.0);                         // 1 ms, so it does not click
            addWrapped (s, at, (float) (amp * attack * std::exp (-t / tau) * std::sin (ph)), pan, i);
            ph += kTwoPi * f0 * (1.0 + rise * (double) i / len) / kRate;
        }
    }
    return s;
}

// Crickets chirping at their own rates over a faint night hiss.
Stereo nightInsects()
{
    const int n = 1 << kPadOrder;
    auto s = padSynth (kPadOrder, {}, [] (double f)
    {
        return 0.002 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 3000.0))) + 0.004 / (1.0 + std::pow (std::max (f, 20.0) / 200.0, 2.0));
    }, 331, 1.0);
    normalise (s, 0.012f, 0.2f);
    struct Insect { double carrier; int chirps, pulses; double pulseMs, gapMs, amp, pan; };
    const Insect insects[] = { { 4600.0, 11, 3, 14.0, 22.0, 0.25, -0.6 }, { 5200.0, 13, 4, 10.0, 18.0, 0.18, 0.5 },
                               { 4100.0, 8, 2, 20.0, 30.0, 0.2, 0.15 },   { 3800.0, 17, 3, 8.0, 15.0, 0.12, -0.25 },
                               { 6100.0, 23, 1, 25.0, 0.0, 0.08, 0.8 } };
    Rng rng (332);
    for (const auto& in : insects)
        for (int j = 0; j < in.chirps; ++j)
        {
            const int start = j * (n / in.chirps) + (int) (rng.bi() * 0.02f * (float) n / (float) in.chirps);
            const int len = (int) (in.pulseMs * 0.001 * kRate), gap = (int) (in.gapMs * 0.001 * kRate);
            for (int p = 0; p < in.pulses; ++p)
            {
                const double w = kTwoPi * in.carrier * (1.0 + 0.004 * rng.bi()) / kRate;
                for (int i = 0; i < len; ++i)
                {
                    const double e = std::sin (kPi * i / len);
                    addWrapped (s, start + p * (len + gap), (float) (in.amp * e * e * std::sin (w * i)), in.pan, i);
                }
            }
        }
    return s;
}

// ---- cinematic ----
Stereo tensionBed()
{
    std::vector<Partial> p;
    const double tones[] = { 1.0, 1.0595, 1.4142, 2.1189 };       // a semitone cluster and a tritone
    const double level[] = { 1.0, 0.8, 0.6, 0.35 };
    for (int k = 0; k < 4; ++k)
        for (int h = 1; h <= 24; ++h)
        {
            const double f = kC3 * tones[k] * h;
            p.push_back ({ f, level[k] / std::pow ((double) h, 1.25), cents (9.0) * f / std::sqrt ((double) h) });
        }
    auto s = padSynth (kPadOrder, p, [] (double f) { return 0.0008 * std::exp (-std::abs (std::log2 (std::max (f, 20.0) / 3200.0)) * 2.0); }, 341, 1.0);
    modulate (s, [] (double t, int c) { return 0.75 + 0.25 * std::sin (kTwoPi * (6.0 * t + 0.1 * c)); });
    return s;
}

Stereo impact()
{
    Stereo s ((int) (kRate * 4.5));
    addDrop (s, 95.0, 34.0, 0.09, 0.03, 0.75, 1.0, 2.5);
    addNoise (s, 60.0, 5000.0, 0.9, 0.5, 351, [] (double t) { return std::exp (-t / 0.035); });
    addNoise (s, 30.0, 700.0, 0.5, 1.0, 352, [] (double t) { return (1.0 - std::exp (-t / 0.02)) * std::exp (-t / 1.3); });
    addModes (s, { { 43.0, 0.5, 3.5, -0.3 }, { 61.0, 0.4, 3.0, 0.3 }, { 89.0, 0.3, 2.4, -0.1 }, { 131.0, 0.2, 1.8, 0.2 }, { 187.0, 0.12, 1.3, 0.0 } }, 353);
    fadeOut (s, 9600);
    return s;
}

Stereo subDrop()
{
    Stereo s ((int) (kRate * 3.5));
    addDrop (s, 160.0, 27.0, 0.55, 0.4, 1.2, 1.0, 1.6);
    fadeOut (s, 9600);
    return s;
}

// Noise through a band-pass that climbs five octaves, under a rising tone.
Stereo riser()
{
    constexpr double T = 6.0;
    Stereo s ((int) (kRate * T));
    Rng rng (361);
    Svf bp[2];
    double ph1 = 0.0, ph2 = 0.0;
    for (int i = 0; i < s.size(); ++i)
    {
        const double t = (double) i / kRate, x = t / T;
        if ((i & 15) == 0)
            for (int c = 0; c < 2; ++c)
                bp[c].set (250.0 * std::pow (32.0, std::pow (x, 1.3)) * (1.0 + (c ? 0.04 : -0.04) * std::sin (kTwoPi * 0.7 * t)), 4.0);
        const double amp = std::pow (x, 2.2);
        const double f = 220.0 * std::pow (8.0, x);
        const double tone = 0.12 * x * x * (std::sin (ph1) + 0.6 * std::sin (ph2));
        ph1 += kTwoPi * f / kRate;
        ph2 += kTwoPi * f * 1.4983 / kRate;
        s.l[(size_t) i] = (float) (amp * bp[0].bp (rng.bi()) + tone);
        s.r[(size_t) i] = (float) (amp * bp[1].bp (rng.bi()) + tone);
    }
    fadeOut (s, 960);
    return s;
}

// A decaying wash on C, played backwards so that it swells into the beat.
Stereo reverseSwell()
{
    Stereo s ((int) (kRate * 3.5));
    addNoise (s, 80.0, 6000.0, 0.6, 1.0, 371, [] (double t) { return std::exp (-t / 0.6); });
    const double chord[] = { 1.0, 1.4983, 2.0, 2.5198, 3.0 };
    std::vector<Mode> m;
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 2; ++k)
            m.push_back ({ kC3 * chord[i] * (k ? 1.002 : 0.998), 0.25, 3.0 - 0.3 * i, k ? 0.5 : -0.5 });
    addModes (s, m, 372);
    std::reverse (s.l.begin(), s.l.end());
    std::reverse (s.r.begin(), s.r.end());
    fadeOut (s, 480);
    return s;
}

// A rod dragged over metal: stick-slip impulses ringing a bank of inharmonic resonators.
Stereo metalScrape()
{
    Stereo s ((int) (kRate * 4.5));
    const double freqs[] = { 387.0, 911.0, 1474.0, 2163.0, 2829.0, 3611.0, 4473.0, 5370.0, 6421.0, 7588.0 };
    constexpr int R = 10;
    Svf res[R], grit;
    grit.set (2000.0, kButterworth);
    Rng rng (381);
    double slip = 0.0;
    for (int i = 0; i < s.size(); ++i)
    {
        const double t = (double) i / kRate;
        if ((i & 15) == 0)
            for (int k = 0; k < R; ++k)
                res[k].set (freqs[k] * (1.0 + 0.015 * std::sin (kTwoPi * 0.25 * t + k)), 80.0 + 7.0 * k);
        const double gesture = smoothstep (t / 0.25) * (1.0 - smoothstep ((t - 3.6) / 0.9)) * (0.7 + 0.3 * std::sin (kTwoPi * 0.9 * t));
        slip += (45.0 + 25.0 * std::sin (kTwoPi * 0.4 * t) + 20.0 * rng.bi()) / kRate;
        double impulse = 0.0;
        if (slip >= 1.0) { slip -= 1.0; impulse = 0.5 + 0.5 * rng.uni(); }
        const double x = gesture * (impulse + 0.25 * rng.bi());
        double l = 0.0, r = 0.0;
        for (int k = 0; k < R; ++k)
        {
            const double y = res[k].bp (x) * 4.0;
            const double pan = ((k * 7) % R) / (R - 1.0) * 1.4 - 0.7;
            l += y * std::sqrt (0.5 * (1.0 - pan));
            r += y * std::sqrt (0.5 * (1.0 + pan));
        }
        const double g = 0.1 * grit.hp (x);
        s.l[(size_t) i] = (float) (l + g);
        s.r[(size_t) i] = (float) (r + g);
    }
    fadeOut (s, 4800);
    return s;
}

// Detuned saws on C2, G2 and C3 through a low-pass that bursts open, then saturated.
Stereo braam()
{
    constexpr double T = 5.0;
    Stereo s ((int) (kRate * T));
    struct Voice { double ratio, cents, amp; };
    const Voice voices[] = { { 0.5, 0.0, 0.7 }, { 1.0, -14.0, 1.0 }, { 1.0, -6.0, 1.0 }, { 1.0, 0.0, 1.0 }, { 1.0, 7.0, 1.0 }, { 1.0, 13.0, 1.0 },
                             { 1.4983, -8.0, 0.7 }, { 1.4983, 5.0, 0.7 }, { 2.0, -4.0, 0.5 }, { 2.0, 9.0, 0.5 } };
    constexpr int V = 10;
    Rng rng (391);
    for (int c = 0; c < 2; ++c)
    {
        BlepOsc osc[V];
        double total = 0.0;
        for (int v = 0; v < V; ++v)
        {
            const double detune = c ? voices[v].cents : -voices[v].cents;
            osc[v] = { (double) rng.uni(), kC2 * voices[v].ratio * std::exp2 (detune / 1200.0) / kRate };
            total += voices[v].amp;
        }
        Svf lp;
        auto& out = c == 0 ? s.l : s.r;
        for (int i = 0; i < s.size(); ++i)
        {
            const double t = (double) i / kRate;
            if ((i & 7) == 0)
                lp.set (120.0 + 2600.0 * (1.0 - std::exp (-t / 0.08)) * (0.35 + 0.65 * std::exp (-t / 0.9)), 1.4);
            double sum = 0.0;
            for (int v = 0; v < V; ++v) sum += voices[v].amp * osc[v].saw();
            const double env = (1.0 - std::exp (-t / 0.03)) * (0.85 + 0.15 * std::exp (-t)) * (t < 3.8 ? 1.0 : std::exp (-(t - 3.8) / 0.35));
            out[(size_t) i] = (float) (std::tanh (1.8 * lp.lp (sum / total)) * env);
        }
    }
    fadeOut (s, 4800);
    return s;
}

// ---- drums ----
Stereo kickDrum()
{
    Stereo s ((int) (kRate * 0.9));
    addDrop (s, 230.0, 48.0, 0.035, 0.02, 0.28, 1.0, 1.5);
    addNoise (s, 1500.0, 9000.0, 0.35, 0.2, 401, [] (double t) { return std::exp (-t / 0.002); });
    fadeOut (s, 2400);
    return s;
}

Stereo kickPunch()
{
    Stereo s ((int) (kRate * 0.75));
    addDrop (s, 330.0, 58.0, 0.022, 0.01, 0.13, 1.0, 3.0);
    addNoise (s, 2500.0, 10000.0, 0.5, 0.2, 411, [] (double t) { return std::exp (-t / 0.0015); });
    fadeOut (s, 2400);
    return s;
}

// A long, tuned sub kick: lands on C2, so it plays in tune as a bass.
Stereo subBoom()
{
    Stereo s ((int) (kRate * 2.6));
    addDrop (s, 190.0, kC2, 0.05, 0.05, 0.9, 1.0, 1.8);
    addNoise (s, 1500.0, 8000.0, 0.15, 0.2, 421, [] (double t) { return std::exp (-t / 0.002); });
    fadeOut (s, 4800);
    return s;
}

Stereo snareDrum()
{
    Stereo s ((int) (kRate * 0.7));
    addDrop (s, 290.0, 185.0, 0.012, 0.0, 0.07, 0.8, 1.2);
    addDrop (s, 480.0, 330.0, 0.01, 0.0, 0.045, 0.35);
    addNoise (s, 1200.0, 9500.0, 0.6, 0.5, 431, [] (double t) { return std::exp (-t / 0.11); });
    fadeOut (s, 2400);
    return s;
}

Stereo snareCrack()
{
    Stereo s ((int) (kRate * 0.5));
    addDrop (s, 380.0, 240.0, 0.01, 0.0, 0.05, 0.7, 2.0);
    addNoise (s, 2000.0, 12000.0, 0.8, 0.5, 441, [] (double t) { return std::exp (-t / 0.07); });
    fadeOut (s, 2400);
    return s;
}

Stereo clap()
{
    Stereo s ((int) (kRate * 0.8));
    const auto env = [] (double t)
    {
        const double at[] = { 0.0, 0.011, 0.023, 0.034 }, amp[] = { 0.8, 0.9, 0.85, 1.0 };
        double e = 0.0;
        for (int k = 0; k < 4; ++k) if (t >= at[k]) e += amp[k] * std::exp (-(t - at[k]) / 0.0045);
        if (t >= 0.034) e += 0.55 * std::exp (-(t - 0.034) / 0.16);
        return e;
    };
    addNoise (s, 900.0, 2800.0, 1.0, 0.7, 451, env);
    addNoise (s, 2500.0, 9000.0, 0.25, 0.7, 452, env);
    fadeOut (s, 2400);
    return s;
}

const std::vector<double> kHatTones { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };

Stereo closedHat()
{
    Stereo s ((int) (kRate * 0.3));
    addMetal (s, kHatTones, 7000.0, 16000.0, 1.0, 461, [] (double t) { return std::exp (-t / 0.022); });
    addNoise (s, 8000.0, 16000.0, 0.4, 0.6, 462, [] (double t) { return std::exp (-t / 0.018); });
    fadeOut (s, 1200);
    return s;
}

Stereo openHat()
{
    Stereo s ((int) (kRate * 1.3));
    addMetal (s, kHatTones, 7000.0, 16000.0, 1.0, 471, [] (double t) { return std::exp (-t / 0.32); });
    addNoise (s, 8000.0, 16000.0, 0.4, 0.6, 472, [] (double t) { return std::exp (-t / 0.25); });
    fadeOut (s, 4800);
    return s;
}

Stereo crash()
{
    Stereo s ((int) (kRate * 4.0));
    std::vector<double> tones;
    for (double f : kHatTones) { tones.push_back (f * 1.47); tones.push_back (f * 2.13); }
    addMetal (s, tones, 3500.0, 15000.0, 1.0, 481, [] (double t) { return std::exp (-t / 1.1); });
    addNoise (s, 3000.0, 14000.0, 0.6, 1.0, 482, [] (double t) { return std::exp (-t / 0.8); });
    fadeOut (s, 9600);
    return s;
}

Stereo tomLow()
{
    Stereo s ((int) (kRate * 1.3));
    addDrop (s, 140.0, 92.0, 0.06, 0.0, 0.35, 1.0, 1.2);
    addDrop (s, 230.0, 150.0, 0.04, 0.0, 0.12, 0.25);
    addNoise (s, 300.0, 4000.0, 0.15, 0.3, 491, [] (double t) { return std::exp (-t / 0.04); });
    fadeOut (s, 4800);
    return s;
}

Stereo tomHigh()
{
    Stereo s ((int) (kRate * 1.0));
    addDrop (s, 250.0, 170.0, 0.05, 0.0, 0.25, 1.0, 1.2);
    addDrop (s, 410.0, 280.0, 0.035, 0.0, 0.09, 0.25);
    addNoise (s, 400.0, 5000.0, 0.15, 0.3, 501, [] (double t) { return std::exp (-t / 0.035); });
    fadeOut (s, 4800);
    return s;
}

Stereo rimShot()
{
    Stereo s ((int) (kRate * 0.3));
    addModes (s, { { 1680.0, 1.0, 0.06, 0.0 }, { 520.0, 0.45, 0.04, 0.0 }, { 3350.0, 0.35, 0.025, 0.0 }, { 2440.0, 0.2, 0.03, 0.0 } }, 511);
    addNoise (s, 2500.0, 12000.0, 0.5, 0.3, 512, [] (double t) { return std::exp (-t / 0.0015); });
    fadeOut (s, 1200);
    return s;
}

// One shake: a swell of beads striking the shell, each a tiny burst.
Stereo shaker()
{
    Stereo s ((int) (kRate * 0.35));
    std::vector<float> grains ((size_t) s.size(), 0.0f);
    Rng rng (521);
    const auto gesture = [] (double t) { return t < 0.04 ? (t / 0.04) * (t / 0.04) : std::exp (-(t - 0.04) / 0.06); };
    for (int g = 0; g < 90; ++g)
    {
        const double t0 = 0.01 + 0.16 * std::pow ((double) rng.uni(), 0.7);
        const double a = gesture (t0) * (0.4 + 0.6 * rng.uni());
        for (int i = (int) (t0 * kRate); i < s.size(); ++i)
        {
            const double d = (double) i / kRate - t0;
            if (d > 0.015) break;
            grains[(size_t) i] += (float) (a * std::min (1.0, d / 0.0003) * std::exp (-d / 0.0025));
        }
    }
    addNoise (s, 4500.0, 13000.0, 1.0, 0.5, 522, [&] (double t)
    {
        const int i = std::min ((int) (t * kRate), s.size() - 1);
        return gesture (t) * 0.35 + (double) grains[(size_t) i];
    });
    fadeOut (s, 1200);
    return s;
}

Stereo cowbell()
{
    Stereo s ((int) (kRate * 0.8));
    addMetal (s, { 540.0, 800.0 }, 350.0, 5000.0, 1.0, 531, [] (double t) { return 0.55 * std::exp (-t / 0.012) + 0.45 * std::exp (-t / 0.2); });
    fadeOut (s, 2400);
    return s;
}

// -------------------------------------------------------------------------------------------
// Made for the 500-sound plan (docs/design-new-material.md), each just before the pack that
// first plays it.
// -------------------------------------------------------------------------------------------

// A held C3 on a loop of worn tape, just under two seconds: a warm tone that wows, drifts and
// flutters, saturates on its way onto the tape, loses its top to the head and sits on hiss 24 dB
// down, with the splice ticking past once a loop. Every movement turns a whole number of times in
// the loop and every filter runs round it twice, so the end meets the start with no seam. The
// splice is the only join heard, and it falls part-way through, not where a note starts.
Stereo tapeLoop()
{
    // 256 cycles of C3, in a length each of the five reduced copies can halve evenly (a multiple of
    // 32, SampleData::create): 93,952 frames, which puts the note 0.3 cents under C3. At 93,936,
    // the nearest length, the smallest copy met its own start half a frame early.
    constexpr int cycles = 256;
    const int n = 32 * (int) std::lround (cycles * kRate / kC3 / 32.0);
    const double loopSeconds = n / kRate;
    const auto turn = [loopSeconds] (int perLoop, double t, double phase)
    {
        return std::sin (2.0 * kPi * ((double) perLoop * t / loopSeconds + phase));
    };

    // pitch: wow (one and three turns a loop), flutter (14 and 23 turns, 7 and 12 Hz); level: an
    // uneven coat of oxide; brightness: the head's loss swelling twice a loop
    Rng rng (611);
    struct Wobble { int perLoop; double depth, phase; };
    std::vector<Wobble> pitch, level, bright;
    for (const auto& [perLoop, cents] : { std::pair { 1, 7.0 }, { 3, 2.5 }, { 14, 1.2 }, { 23, 0.5 } })
        pitch.push_back ({ perLoop, cents, (double) rng.uni() });
    for (const auto& [perLoop, db] : { std::pair { 1, 0.6 }, { 5, 0.25 } })
        level.push_back ({ perLoop, db, (double) rng.uni() });
    bright.push_back ({ 2, 0.35, (double) rng.uni() });
    const auto sum = [&turn] (const std::vector<Wobble>& w, double t)
    {
        double v = 0.0;
        for (const auto& x : w) v += x.depth * turn (x.perLoop, t, x.phase);
        return v;
    };

    // the tone's phase, scaled so it turns exactly `cycles` times in the loop
    std::vector<double> phase ((size_t) n);
    {
        double acc = 0.0;
        for (int i = 0; i < n; ++i) { phase[(size_t) i] = acc; acc += std::exp2 (sum (pitch, i / kRate) / 1200.0); }
        for (auto& p : phase) p *= 2.0 * kPi * cycles / acc;
    }

    // a warm stack of harmonics, the even ones a little lower, its top rolled off by the head
    const double f0 = cycles / loopSeconds;
    const int harmonicsBelow = (int) (12000.0 / f0);
    std::vector<double> tone ((size_t) n), amp ((size_t) harmonicsBelow + 1);
    constexpr int kBlock = 32;
    for (int i = 0; i < n; ++i)
    {
        if (i % kBlock == 0)
        {
            const double corner = 3200.0 * std::exp2 (sum (bright, i / kRate));
            for (int k = 1; k <= harmonicsBelow; ++k)
                amp[(size_t) k] = ((k & 1) ? 1.0 : 0.7) / std::pow ((double) k, 1.1) * std::exp (-k * f0 / corner);
        }
        // sin (k x) for every k by the Chebyshev recurrence
        const double x = phase[(size_t) i], c2 = 2.0 * std::cos (x);
        double before = 0.0, now = std::sin (x), v = 0.0;
        for (int k = 1; k <= harmonicsBelow; ++k)
        {
            v += amp[(size_t) k] * now;
            const double next = c2 * now - before;
            before = now;
            now = next;
        }
        tone[(size_t) i] = v * std::pow (10.0, sum (level, i / kRate) / 20.0);
    }

    // onto the tape: driven into a soft, slightly lopsided curve (even harmonics)
    double peak = 1.0e-9;
    for (double v : tone) peak = std::max (peak, std::abs (v));
    constexpr double kDrive = 2.4, kBias = 0.08;
    for (auto& v : tone) v = std::tanh (kDrive * (v / peak + kBias)) - std::tanh (kDrive * kBias);

    // hiss: noise loud only above 1.5 kHz, partly different in each ear
    std::vector<double> hiss[2] = { std::vector<double> ((size_t) n), std::vector<double> ((size_t) n) };
    for (int i = 0; i < n; ++i)
    {
        const double shared = rng.bi();
        for (auto& h : hiss) h[(size_t) i] = 0.8 * shared + 0.6 * rng.bi();
    }

    // the head and the tape's band, run twice round the loop so the filters' state meets itself
    Svf lowCut[2], headLoss[2], hissLow[2], hissHigh[2];
    for (int c = 0; c < 2; ++c)
    {
        lowCut[c].set (35.0, kButterworth);
        headLoss[c].set (6000.0, kButterworth);
        hissLow[c].set (1500.0, kButterworth);
        hissHigh[c].set (11000.0, kButterworth);
    }
    Stereo s (n);
    double toneRms = 0.0, hissRms = 0.0;
    std::vector<double> shapedHiss[2] = { std::vector<double> ((size_t) n), std::vector<double> ((size_t) n) };
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < n; ++i)
            for (int c = 0; c < 2; ++c)
            {
                const double t = headLoss[c].lp (lowCut[c].hp (tone[(size_t) i]));
                const double h = hissHigh[c].lp (hissLow[c].hp (hiss[c][(size_t) i]));
                if (pass == 0) continue;
                (c == 0 ? s.l : s.r)[(size_t) i] = (float) t;
                shapedHiss[c][(size_t) i] = h;
                toneRms += t * t;
                hissRms += h * h;
            }
    const double hissGain = std::sqrt (toneRms / std::max (hissRms, 1.0e-30)) * std::pow (10.0, -24.0 / 20.0);
    for (int i = 0; i < n; ++i)
    {
        s.l[(size_t) i] += (float) (hissGain * shapedHiss[0][(size_t) i]);
        s.r[(size_t) i] += (float) (hissGain * shapedHiss[1][(size_t) i]);
    }

    // the splice: the level dips 4 dB for 25 ms where the two ends of the tape are joined
    const int splice = (int) (0.62 * n);
    const int dip = (int) (0.025 * kRate);
    for (int i = 0; i < dip; ++i)
    {
        const double g = std::pow (10.0, -4.0 / 20.0 * 0.5 * (1.0 - std::cos (2.0 * kPi * i / dip)));
        s.l[(size_t) (splice - dip / 2 + i)] *= (float) g;
        s.r[(size_t) (splice - dip / 2 + i)] *= (float) g;
    }
    // and ticks: a few milliseconds of crackle, peaking at about the tone's own peak
    constexpr double kTickPeak = 1.2;
    Svf tickLow, tickHigh;
    tickLow.set (900.0, kButterworth);
    tickHigh.set (6000.0, kButterworth);
    std::vector<double> tick ((size_t) (0.008 * kRate));
    double tickPeak = 1.0e-9;
    for (size_t i = 0; i < tick.size(); ++i)
    {
        tick[i] = std::exp (-((double) i / kRate) / 0.0015) * tickHigh.lp (tickLow.hp (rng.bi()));
        tickPeak = std::max (tickPeak, std::abs (tick[i]));
    }
    for (size_t i = 0; i < tick.size(); ++i)
    {
        const double v = kTickPeak * tick[i] / tickPeak;
        s.l[(size_t) splice + i] += (float) v;
        s.r[(size_t) splice + i] += (float) (0.9 * v);
    }
    return s;
}

// ---- creatures and machines (pack 20 of the 500-sound plan) ----

// Fourteen bird calls, one every half second, for grains and for a sample start that lands on a
// call. Each call is a few syllables of a sine whose pitch follows a contour of its own (a sweep
// up or down, bent early or late, a trill, a warble), frequency-modulated by its own second
// harmonic with an index that fades through the syllable, so the calls are full, not bare
// whistles. The calls sit between 1.4 and 6 kHz at C4 and pan about the middle; a faint, warm
// air runs under them so a grain between calls is not silence.
Stereo birdChirps()
{
    constexpr int kCalls = 14;
    constexpr double kSlot = 0.5;
    Stereo s ((int) (kRate * kCalls * kSlot));
    Rng rng (701);

    struct Syllable { double at, length, f0, f1, curve, fm, trillHz, trillDepth, amp; };
    const auto sing = [&s] (const Syllable& y, double callStart, double pan)
    {
        const int start = (int) ((callStart + y.at) * kRate), len = (int) (y.length * kRate);
        const float gl = (float) std::sqrt (0.5 * (1.0 - pan)), gr = (float) std::sqrt (0.5 * (1.0 + pan));
        double ph = 0.0;
        for (int i = 0; i < len && start + i < s.size(); ++i)
        {
            const double u = (double) i / len, t = (double) i / kRate;
            const double f = std::clamp (y.f0 * std::pow (y.f1 / y.f0, std::pow (u, y.curve)) * (1.0 + y.trillDepth * std::sin (kTwoPi * y.trillHz * t)), 900.0, 8500.0);
            ph += kTwoPi * f / kRate;
            if (ph > 1000.0 * kTwoPi) ph -= 1000.0 * kTwoPi;
            const double attack = std::min (1.0, t / 0.004), env = attack * std::pow (std::sin (kPi * u), 0.6);
            const double index = y.fm * (1.0 - 0.7 * u);
            const double v = y.amp * env * (std::sin (ph + index * std::sin (2.0 * ph)) + 0.22 * std::sin (2.0 * ph + 0.3));
            s.l[(size_t) (start + i)] += (float) v * gl;
            s.r[(size_t) (start + i)] += (float) v * gr;
        }
    };

    // the styles in an order that does not repeat in fives
    const int styles[kCalls] = { 0, 2, 1, 4, 3, 1, 0, 2, 4, 3, 2, 0, 4, 1 };
    for (int c = 0; c < kCalls; ++c)
    {
        const double callStart = c * kSlot + 0.01, pan = 0.6 * rng.bi();
        const double base = 1700.0 + 1900.0 * rng.uni();
        std::vector<Syllable> call;
        switch (styles[c])
        {
            case 0:     // sweeps: three to five, each rising or falling by up to an octave
            {
                const int count = 3 + (int) (rng.uni() * 3.0f);
                double at = 0.0;
                for (int k = 0; k < count && at < 0.4; ++k)
                {
                    const double length = 0.055 + 0.04 * rng.uni(), sweep = (rng.uni() < 0.6f ? 1.0 : -1.0) * (0.3 + 0.7 * rng.uni());
                    call.push_back ({ at, length, base, base * std::exp2 (sweep), 0.5 + 1.5 * rng.uni(), 0.5 + 0.6 * rng.uni(), 0.0, 0.0, 0.8 + 0.2 * rng.uni() });
                    at += length + 0.018 + 0.03 * rng.uni();
                }
                break;
            }
            case 1:     // a trill: quick falling chips, twelve to sixteen a second
            {
                const int count = 6 + (int) (rng.uni() * 5.0f);
                const double step = 1.0 / (12.0 + 4.0 * rng.uni());
                for (int k = 0; k < count && k * step < 0.42; ++k)
                    call.push_back ({ k * step, 0.6 * step, base * 1.3, base * 0.8, 0.7, 0.7, 0.0, 0.0, 0.7 + 0.3 * (1.0 - (double) k / count) });
                break;
            }
            case 2:     // a warble: one long tone that rises and falls, shaken 20-30 times a second
                call.push_back ({ 0.0, 0.32 + 0.08 * rng.uni(), base * 0.85, base * (1.1 + 0.3 * rng.uni()), 0.8, 0.4, 20.0 + 10.0 * rng.uni(), 0.06, 0.9 });
                break;
            case 3:     // a two-part whistle: a held tone and a second that bends away from it
            {
                const double first = 0.13 + 0.05 * rng.uni();
                call.push_back ({ 0.0, first, base, base * 1.04, 1.0, 0.25, 0.0, 0.0, 0.9 });
                const double bendTo = base * (rng.uni() < 0.5f ? 0.82 : 1.2);
                call.push_back ({ first + 0.04, 0.16 + 0.06 * rng.uni(), base * 0.9, bendTo, 0.6, 0.35, 6.0, 0.015, 0.85 });
                break;
            }
            default:    // chatter: short chips with contours of their own, at uneven times
            {
                double at = 0.0;
                for (int k = 0; k < 7 && at < 0.42; ++k)
                {
                    const double f0 = base * (0.8 + 0.5 * rng.uni()), f1 = f0 * std::exp2 (1.2 * rng.bi());
                    call.push_back ({ at, 0.022 + 0.02 * rng.uni(), f0, f1, 1.0, 0.9, 0.0, 0.0, 0.6 + 0.4 * rng.uni() });
                    at += 0.045 + 0.05 * rng.uni();
                }
                break;
            }
        }
        for (const auto& y : call) sing (y, callStart, pan);
    }

    // a faint, warm air under the calls, 34 dB down, partly different in each ear
    addNoise (s, 250.0, 3000.0, 0.02, 0.7, 702, [] (double) { return 1.0; });
    fadeOut (s, 2400);
    return s;
}

// Frogs, then insects: five croaks in the first half, three kinds of stridulation in the second.
// A croak is a pulse train (the larynx) through three formants, pulsed again at 9 to 45 Hz (the
// trill of a croak): a bullfrog's deep "o", two short high calls, a toad's long pulsed trill and a
// second, lower bullfrog. The insects are click trains, each click a ringing of the body at 2.6
// to 7 kHz: a cicada's buzz that swells, a katydid's rasps and a low, pulsed trill. Croaks come
// first, so a start or a grain position under one half picks frogs and over the other insects.
Stereo frogAndInsect()
{
    Stereo s ((int) (kRate * 8.0));
    Rng rng (711);

    struct Croak { double at, length, f0, fall, amHz, amDepth; Formant fm[3]; double amp, pan; };
    const auto croak = [&s, &rng] (const Croak& c)
    {
        const int start = (int) (c.at * kRate), len = (int) (c.length * kRate);
        Svf res[3];
        for (int k = 0; k < 3; ++k) res[k].set (c.fm[k].freq, c.fm[k].freq / c.fm[k].bw);
        Svf glottis;
        glottis.set (c.f0 * 6.0, kButterworth);
        const float gl = (float) std::sqrt (0.5 * (1.0 - c.pan)), gr = (float) std::sqrt (0.5 * (1.0 + c.pan));
        double ph = 0.0, body = 0.0;
        for (int i = 0; i < len && start + i < s.size(); ++i)
        {
            const double u = (double) i / len, t = (double) i / kRate;
            const double f = c.f0 * (1.0 - c.fall * u) * (1.0 + 0.004 * rng.bi());
            ph += f / kRate;
            double pulse = 0.0;
            if (ph >= 1.0) { ph -= 1.0; pulse = 1.0; }
            body += kTwoPi * f / kRate;
            const double src = glottis.lp (pulse * 40.0) + 0.02 * rng.bi();
            double v = 0.0;
            for (int k = 0; k < 3; ++k) v += c.fm[k].gain * res[k].bp (src);
            v += 0.35 * std::sin (body);                                          // the throat's own low note
            const double am = 1.0 - c.amDepth * (0.5 - 0.5 * std::cos (kTwoPi * c.amHz * t));
            const double env = std::min (1.0, t / 0.015) * std::min (1.0, (c.length - t) / 0.06);
            const float out = (float) (c.amp * env * am * v);
            s.l[(size_t) (start + i)] += out * gl;
            s.r[(size_t) (start + i)] += out * gr;
        }
    };
    // formants: 'o' for the bullfrogs, brighter for the small frogs
    croak ({ 0.08, 1.0, 112.0, 0.12, 11.0, 0.8, { { 330.0, 90.0, 1.0 }, { 640.0, 140.0, 0.6 }, { 1700.0, 260.0, 0.2 } }, 1.0, -0.15 });
    croak ({ 1.3, 0.09, 262.0, 0.05, 44.0, 0.9, { { 900.0, 180.0, 1.0 }, { 1900.0, 300.0, 0.7 }, { 2900.0, 400.0, 0.3 } }, 0.55, 0.4 });
    croak ({ 1.45, 0.12, 250.0, 0.08, 44.0, 0.9, { { 880.0, 180.0, 1.0 }, { 1850.0, 300.0, 0.7 }, { 2900.0, 400.0, 0.3 } }, 0.6, 0.4 });
    croak ({ 1.8, 0.09, 275.0, 0.05, 48.0, 0.9, { { 950.0, 180.0, 1.0 }, { 2000.0, 300.0, 0.7 }, { 3000.0, 400.0, 0.3 } }, 0.5, -0.45 });
    croak ({ 2.1, 1.3, 168.0, -0.04, 22.0, 0.95, { { 500.0, 110.0, 1.0 }, { 1100.0, 200.0, 0.55 }, { 2300.0, 330.0, 0.2 } }, 0.8, 0.2 });
    croak ({ 3.55, 0.8, 88.0, 0.1, 9.0, 0.75, { { 290.0, 80.0, 1.0 }, { 580.0, 130.0, 0.55 }, { 1500.0, 240.0, 0.15 } }, 1.0, -0.3 });

    // a click train: each click a short ringing of the body at `carrier` (and a weaker ring an
    // octave up), at `rate` a second, under an envelope
    struct Train { double at, length, rate, carrier, ring, amp, pan; };
    const auto stridulate = [&s, &rng] (const Train& tr, auto&& envelope)
    {
        const int start = (int) (tr.at * kRate), len = (int) (tr.length * kRate);
        const double w1 = kTwoPi * tr.carrier / kRate, w2 = kTwoPi * tr.carrier * 1.97 / kRate;
        const double r1 = std::exp (-1.0 / (tr.ring * kRate)), r2 = std::exp (-1.0 / (0.6 * tr.ring * kRate));
        double ph = 0.0, a1 = 0.0, b1 = 0.0, a2 = 0.0, b2 = 0.0;
        const float gl = (float) std::sqrt (0.5 * (1.0 - tr.pan)), gr = (float) std::sqrt (0.5 * (1.0 + tr.pan));
        for (int i = 0; i < len && start + i < s.size(); ++i)
        {
            const double t = (double) i / kRate;
            ph += tr.rate * (1.0 + 0.03 * rng.bi()) / kRate;
            const double e = envelope (t / tr.length, t);
            if (ph >= 1.0) { ph -= 1.0; a1 += e * (0.8 + 0.2 * rng.uni()); a2 += 0.35 * e; }
            // two decaying rotators: a click rings and dies within a millisecond or two
            const double na1 = r1 * (a1 * std::cos (w1) - b1 * std::sin (w1)), nb1 = r1 * (a1 * std::sin (w1) + b1 * std::cos (w1));
            const double na2 = r2 * (a2 * std::cos (w2) - b2 * std::sin (w2)), nb2 = r2 * (a2 * std::sin (w2) + b2 * std::cos (w2));
            a1 = na1; b1 = nb1; a2 = na2; b2 = nb2;
            const float out = (float) (tr.amp * (b1 + b2));
            s.l[(size_t) (start + i)] += out * gl;
            s.r[(size_t) (start + i)] += out * gr;
        }
    };
    // a cicada: 380 clicks a second at 4.3 kHz, swelling and fading, shaken at 28 Hz
    stridulate ({ 4.6, 1.5, 380.0, 4300.0, 0.0012, 0.55, 0.25 },
                [] (double u, double t) { return std::sin (kPi * std::pow (u, 0.7)) * (0.75 + 0.25 * std::sin (kTwoPi * 28.0 * t)); });
    // a katydid: four rasps of about 20 clicks at 6.5 kHz
    stridulate ({ 6.25, 0.75, 420.0, 6500.0, 0.0006, 0.5, -0.4 },
                [] (double, double t) { const double p = std::fmod (t, 0.19); return p < 0.05 ? std::sin (kPi * p / 0.05) : 0.0; });
    // a low trill at 2.6 kHz, pulsed 50 times a second
    stridulate ({ 7.1, 0.8, 900.0, 2600.0, 0.0015, 0.45, 0.1 },
                [] (double u, double t) { const double p = std::fmod (t, 0.02); return (p < 0.008 ? 1.0 : 0.0) * std::min (1.0, (1.0 - u) / 0.1); });
    fadeOut (s, 2400);
    return s;
}

// An engine held at one speed, on C2: 128 firings in just under two seconds (a four-cylinder
// engine's four strokes, 32 turns of the cam), each a pressure pulse and a burst of combustion
// noise, the four cylinders a little unequal, so the crank and cam turn under the note as a
// rumble. The pulses ring a resonant exhaust (a pipe's modes and a muffler) and are driven into a
// soft clip; the valves tick once a stroke and the intake hisses with each firing. The speed wavers
// by a few cents, once and three times a loop. Every movement turns a whole number of times in the
// loop and every filter runs round it twice, so it has no seam.
Stereo engine()
{
    constexpr int firings = 128;
    const int n = 32 * (int) std::lround (firings * kRate / kC2 / 32.0);
    const double loopSeconds = n / kRate;
    Rng rng (721);

    // where each firing falls: the speed wavers, scaled so exactly `firings` fit in the loop
    const double w1 = (double) rng.uni(), w3 = (double) rng.uni();
    std::vector<double> at;
    {
        std::vector<double> phase ((size_t) n + 1);
        double acc = 0.0;
        for (int i = 0; i <= n; ++i)
        {
            phase[(size_t) i] = acc;
            const double t = i / kRate;
            acc += std::exp2 ((4.0 * std::sin (kTwoPi * (t / loopSeconds + w1)) + 1.5 * std::sin (kTwoPi * (3.0 * t / loopSeconds + w3))) / 1200.0);
        }
        for (auto& p : phase) p *= firings / acc;
        int next = 0;
        for (int i = 0; i < n && next < firings; ++i)
            if (phase[(size_t) i + 1] >= next)
            {
                at.push_back (i + (next - phase[(size_t) i]) / std::max (1.0e-9, phase[(size_t) i + 1] - phase[(size_t) i]));
                ++next;
            }
    }

    // the excitation: pulses and combustion noise, wrapped round the loop; the valve ticks apart
    std::vector<double> pulse ((size_t) n), hiss ((size_t) n), tick ((size_t) n);
    const double cylinder[4] = { 1.0, 0.84, 0.95, 0.76 };
    const double tau = 0.0008;
    for (int k = 0; k < firings; ++k)
    {
        const double amp = cylinder[k % 4] * (1.0 + 0.05 * rng.bi());
        const int first = (int) std::floor (at[(size_t) k]);
        for (int i = 0; i < (int) (0.012 * kRate); ++i)
        {
            const double x = (first + i - at[(size_t) k]) / kRate;
            if (x < 0.0) continue;
            const size_t idx = (size_t) ((first + i) % n);
            pulse[idx] += amp * (x / tau) * std::exp (1.0 - x / tau);
            hiss[idx] += amp * std::exp (-x / 0.003) * rng.bi();
        }
        for (int i = 0; i < (int) (0.002 * kRate); ++i)          // a valve: a tick a stroke
            tick[(size_t) ((first + (int) (0.35 * kRate / kC2) + i) % n)] += (0.6 + 0.4 * rng.uni()) * std::exp (-i / (0.0003 * kRate)) * rng.bi();
    }

    // the exhaust: a pipe's modes and a muffler, then a soft clip; the intake and valves above it
    struct Mode2 { double hz, q, gain; };
    const Mode2 pipe[] = { { 98.0, 3.0, 0.9 }, { 196.0, 4.0, 0.6 }, { 305.0, 5.0, 0.5 }, { 720.0, 6.0, 0.4 }, { 1380.0, 4.0, 0.3 }, { 2600.0, 3.0, 0.15 } };
    constexpr int kModes = (int) (sizeof (pipe) / sizeof (pipe[0]));
    Svf modes[2][kModes], muffler[2], lowCut[2], hissBand[2][2], tickHigh[2], top[2];
    for (int c = 0; c < 2; ++c)
    {
        for (int k = 0; k < kModes; ++k) modes[c][k].set (pipe[k].hz * (c ? 1.012 : 0.988), pipe[k].q);
        muffler[c].set (800.0, kButterworth);
        lowCut[c].set (28.0, kButterworth);
        hissBand[c][0].set (500.0, kButterworth);
        hissBand[c][1].set (3200.0, kButterworth);
        tickHigh[c].set (2500.0, kButterworth);
        top[c].set (6500.0, kButterworth);
    }
    std::vector<double> breeze[2] = { std::vector<double> ((size_t) n), std::vector<double> ((size_t) n) };
    for (int i = 0; i < n; ++i)
    {
        const double shared = rng.bi();
        for (auto& b : breeze) b[(size_t) i] = 0.2 * shared + 0.2 * rng.bi();
    }
    Stereo s (n);
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < n; ++i)
            for (int c = 0; c < 2; ++c)
            {
                const double x = pulse[(size_t) i] + 0.25 * hiss[(size_t) i];
                double v = 1.1 * muffler[c].lp (x);
                for (int k = 0; k < kModes; ++k) v += pipe[k].gain * modes[c][k].bp (x);
                v = std::tanh (2.0 * lowCut[c].hp (v));
                const double air = 0.11 * hissBand[c][1].lp (hissBand[c][0].hp (hiss[(size_t) i] + breeze[c][(size_t) i]));
                const double valve = 0.05 * tickHigh[c].hp (tick[(size_t) i]);
                const double out = top[c].lp (v + air + valve);
                if (pass == 1) (c == 0 ? s.l : s.r)[(size_t) i] = (float) out;
            }
    return s;
}

struct Def
{
    FactorySampleInfo info;
    Stereo (*build)();
    bool oneShot;
};

const Def kDefs[] = {
    { { "Analog Strings", "Pads",        48.0f, true }, analogStrings, false },
    { { "Warm Pad",       "Pads",        48.0f, true }, warmPad,       false },
    { { "Glass Pad",      "Pads",        60.0f, true }, glassPad,      false },
    { { "Shimmer",        "Pads",        48.0f, true }, shimmer,       false },
    { { "Organ Hall",     "Pads",        48.0f, true }, organHall,     false },
    { { "Brass Ensemble", "Pads",        48.0f, true }, brassEnsemble, false },
    { { "Hollow Reed",    "Pads",        48.0f, true }, hollowReed,    false },
    { { "Bowed Metal",    "Pads",        48.0f, true }, bowedMetal,    false },
    { { "Deep Drone",     "Pads",        36.0f, true }, deepDrone,     false },
    { { "Choir Aah",      "Voices",      48.0f, true }, choirAah,      false },
    { { "Choir Ooh",      "Voices",      48.0f, true }, choirOoh,      false },
    { { "Vocal Mist",     "Voices",      48.0f, true }, vocalMist,     false },
    { { "Choir Eeh",      "Voices",      48.0f, true }, choirEeh,      false },
    { { "Choir Ehh",      "Voices",      48.0f, true }, choirEhh,      false },
    { { "Choir Ohh",      "Voices",      48.0f, true }, choirOhh,      false },
    { { "Bass Choir",     "Voices",      36.0f, true }, bassChoir,     false },
    { { "Breath",         "Voices",      60.0f, true }, breath,        false },
    { { "Whisper",        "Voices",      60.0f, true }, whisper,       false },
    { { "Air",            "Atmospheres", 60.0f, true }, air,           false },
    { { "Wind",           "Atmospheres", 60.0f, true }, wind,          false },
    { { "Ocean",          "Atmospheres", 60.0f, true }, ocean,         false },
    { { "Rain",           "Atmospheres", 60.0f, true }, rain,          false },
    { { "Vinyl",          "Atmospheres", 60.0f, true }, vinyl,         false },
    { { "Fire",           "Atmospheres", 60.0f, true }, fire,          false },
    { { "Wind Gusts",     "Atmospheres", 60.0f, true }, windGusts,     false },
    { { "Bubbles",        "Atmospheres", 60.0f, true }, bubbles,       false },
    { { "Night Insects",  "Atmospheres", 60.0f, true }, nightInsects,  false },
    { { "Tension Bed",    "Cinematic",   48.0f, true }, tensionBed,    false },
    { { "Impact",         "Cinematic",   60.0f, false }, impact,       true },
    { { "Sub Drop",       "Cinematic",   60.0f, false }, subDrop,      true },
    { { "Riser",          "Cinematic",   60.0f, false }, riser,        true },
    { { "Reverse Swell",  "Cinematic",   48.0f, false }, reverseSwell, true },
    { { "Metal Scrape",   "Cinematic",   60.0f, false }, metalScrape,  true },
    { { "Braam",          "Cinematic",   36.0f, false }, braam,        true },
    { { "Felt Piano",     "Keys",        60.0f, false }, feltPiano,    true },
    { { "Bell",           "Keys",        60.0f, false }, bell,         true },
    { { "Music Box",      "Keys",        72.0f, false }, musicBox,     true },
    { { "Kalimba",        "Keys",        60.0f, false }, kalimba,      true },
    { { "Marimba",        "Keys",        60.0f, false }, marimba,      true },
    { { "Glass Hit",      "Keys",        72.0f, false }, glassHit,     true },
    { { "Plucked String", "Keys",        60.0f, false }, pluckedString, true },
    { { "Kick",           "Drums",       60.0f, false }, kickDrum,     true },
    { { "Kick Punch",     "Drums",       60.0f, false }, kickPunch,    true },
    { { "Sub Boom",       "Drums",       36.0f, false }, subBoom,      true },
    { { "Snare",          "Drums",       60.0f, false }, snareDrum,    true },
    { { "Snare Crack",    "Drums",       60.0f, false }, snareCrack,   true },
    { { "Clap",           "Drums",       60.0f, false }, clap,         true },
    { { "Closed Hat",     "Drums",       60.0f, false }, closedHat,    true },
    { { "Open Hat",       "Drums",       60.0f, false }, openHat,      true },
    { { "Crash",          "Drums",       60.0f, false }, crash,        true },
    { { "Tom Low",        "Drums",       60.0f, false }, tomLow,       true },
    { { "Tom High",       "Drums",       60.0f, false }, tomHigh,      true },
    { { "Rim",            "Drums",       60.0f, false }, rimShot,      true },
    { { "Shaker",         "Drums",       60.0f, false }, shaker,       true },
    { { "Cowbell",        "Drums",       60.0f, false }, cowbell,      true },
    // made for the 500-sound plan; new ones go on the end, so no sample moves in the list
    { { "Tape Loop",      "Pads",        48.0f, true }, tapeLoop,      false },
    { { "Bird Chirps",    "Atmospheres", 60.0f, false }, birdChirps,   true },
    { { "Frog and Insect", "Atmospheres", 48.0f, false }, frogAndInsect, true },
    { { "Engine",         "Atmospheres", 36.0f, true }, engine,        false },
};

constexpr int kNumDefs = (int) (sizeof (kDefs) / sizeof (kDefs[0]));
} // namespace

// ---------------------------------------------------------------------------------------------
int numFactorySamples() noexcept { return kNumDefs; }

const FactorySampleInfo& factorySampleInfo (int index) noexcept
{
    return kDefs[clampi (index, 0, kNumDefs - 1)].info;
}

int findFactorySample (const std::string& name) noexcept
{
    for (int i = 0; i < kNumDefs; ++i)
        if (name == kDefs[i].info.name) return i;
    return -1;
}

SamplePtr buildFactorySample (int index)
{
    static std::mutex mutex;
    static std::weak_ptr<const SampleData> cache[kNumDefs];

    if (index < 0 || index >= kNumDefs)
        return {};

    std::lock_guard<std::mutex> lock (mutex);
    if (auto existing = cache[index].lock())
        return existing;

    const Def& d = kDefs[index];
    Stereo s = d.build();
    centre (s);
    if (d.oneShot) { fadeIn (s, 24); normalisePeak (s, 0.9f); }
    else           normalise (s, 0.16f, 0.95f);

    auto sample = SampleData::create (d.info.name, std::string ("factory:") + d.info.name, kRate, s.l.data(), s.r.data(), s.size(), ! d.oneShot && d.info.loopable);
    sample->rootNote = d.info.rootNote;
    sample->loopable = d.info.loopable;
    cache[index] = sample;
    return sample;
}

} // namespace cno
