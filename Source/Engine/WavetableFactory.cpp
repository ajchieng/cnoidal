// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "WavetableFactory.h"

#include <algorithm>
#include <array>
#include <complex>

namespace cno
{
namespace
{
using Normalize = Wavetable::Normalize;
using cplx = std::complex<double>;
constexpr int H = Spectrum::kMaxH;

inline double alt (int h) noexcept      { return (h & 1) ? 1.0 : -1.0; }                     // (-1)^(h+1)
inline double frac (double x) noexcept  { return x - std::floor (x); }
inline double lorentz (double x) noexcept { return 1.0 / std::sqrt (1.0 + x * x); }
inline double gauss (double x) noexcept { return std::exp (-0.5 * x * x); }
inline double mix (double a, double b, double t) noexcept { return a + (b - a) * t; }
inline double smooth01 (double x) noexcept { x = x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x); return x * x * (3.0 - 2.0 * x); }

// ---- classic shapes, as exact Fourier series (zero-crossing at phase 0) -----------------------
void addSaw (Spectrum& sp, double amp)
{
    for (int h = 1; h <= H; ++h) sp.sine (h, amp * (2.0 / kPi) * alt (h) / h);
}

void addSquare (Spectrum& sp, double amp)
{
    for (int h = 1; h <= H; h += 2) sp.sine (h, amp * (4.0 / kPi) / h);
}

void addTriangle (Spectrum& sp, double amp)
{
    for (int h = 1; h <= H; h += 2)
        sp.sine (h, amp * (8.0 / (kPi * kPi)) / ((double) h * h) * ((((h - 1) / 2) % 2 == 0) ? 1.0 : -1.0));
}

void addPulse (Spectrum& sp, double duty, double amp)
{
    for (int h = 1; h <= H; ++h)
    {
        const double k = amp * 2.0 / (kPi * h);
        sp.cosine (h, k * std::sin (kTwoPi * h * duty));
        sp.sine (h, k * (1.0 - std::cos (kTwoPi * h * duty)));
    }
}

// Multiplies every harmonic by a complex response (magnitude and phase).
template <typename Fn> void applyResponse (Spectrum& sp, Fn&& response)
{
    for (int h = 1; h <= H; ++h)
    {
        cplx p (sp.c[(size_t) h], -sp.s[(size_t) h]);
        p *= response (h);
        sp.c[(size_t) h] = p.real();
        sp.s[(size_t) h] = -p.imag();
    }
}

inline cplx lowpass2 (double x, double q) noexcept  { return 1.0 / cplx (1.0 - x * x, x / q); }
inline cplx highpass2 (double x, double q) noexcept { return (-x * x) / cplx (1.0 - x * x, x / q); }
inline cplx bandpass2 (double x, double q) noexcept { return cplx (0.0, x / q) / cplx (1.0 - x * x, x / q); }

// ---- vowels -----------------------------------------------------------------------------------
struct Formant { double f, db, bw; };
using Vowel = std::array<Formant, 5>;

const Vowel vowelA {{ { 600, 0, 60 },  { 1040, -7, 70 },  { 2250, -9, 110 },  { 2450, -9, 120 },  { 2750, -20, 130 } }};
const Vowel vowelE {{ { 400, 0, 40 },  { 1620, -12, 80 }, { 2400, -9, 100 },  { 2800, -12, 120 }, { 3100, -18, 120 } }};
const Vowel vowelI {{ { 250, 0, 60 },  { 1750, -30, 90 }, { 2600, -16, 100 }, { 3050, -22, 120 }, { 3340, -28, 120 } }};
const Vowel vowelO {{ { 400, 0, 40 },  { 750, -11, 80 },  { 2400, -21, 100 }, { 2600, -20, 120 }, { 2900, -40, 120 } }};
const Vowel vowelU {{ { 350, 0, 40 },  { 600, -20, 80 },  { 2400, -32, 100 }, { 2675, -28, 120 }, { 2950, -36, 120 } }};

Vowel blendVowel (const Vowel& a, const Vowel& b, double t)
{
    Vowel v;
    for (size_t i = 0; i < 5; ++i)
    {
        v[i].f  = a[i].f * std::pow (b[i].f / a[i].f, t);
        v[i].db = mix (a[i].db, b[i].db, t);
        v[i].bw = mix (a[i].bw, b[i].bw, t);
    }
    return v;
}

Vowel vowelSequence (const Vowel* const* seq, int count, double t)
{
    const double x = t * (count - 1);
    const int i = std::min ((int) x, count - 2);
    return blendVowel (*seq[i], *seq[i + 1], smooth01 (x - i));
}

double vowelGain (const Vowel& v, double freq, double bwScale, double freqScale = 1.0)
{
    double g = 0.0;
    for (const auto& f : v)
        g += std::pow (10.0, f.db / 20.0) * lorentz ((freq - f.f * freqScale) / (f.bw * bwScale));
    return g;
}

// ---- cnoidal waves ----------------------------------------------------------------------------
// The Jacobi elliptic function cn (u | m) and the quarter period K (m), by the arithmetic-
// geometric mean (Abramowitz and Stegun 16.4 and 17.6). The complement m1 = 1 - m is what is
// given, so that m can come within 1e-15 of 1, where cn turns into sech and a cnoidal wave into a
// train of solitons.
struct Elliptic
{
    std::array<double, 40> a {}, c {};
    int n = 0;
    double K = kPi / 2.0;

    explicit Elliptic (double m1) noexcept
    {
        m1 = std::clamp (m1, 1.0e-15, 1.0);
        double b = std::sqrt (m1);
        a[0] = 1.0;
        c[0] = std::sqrt (1.0 - m1);
        while (n < 38 && c[(size_t) n] > 1.0e-16)
        {
            a[(size_t) n + 1] = 0.5 * (a[(size_t) n] + b);
            c[(size_t) n + 1] = 0.5 * (a[(size_t) n] - b);
            b = std::sqrt (a[(size_t) n] * b);
            ++n;
        }
        K = kPi / (2.0 * a[(size_t) n]);
    }

    double cn (double u) const noexcept
    {
        double phi = std::ldexp (a[(size_t) n] * u, n);
        for (int i = n; i >= 1; --i)
            phi = 0.5 * (phi + std::asin (std::clamp (c[(size_t) i] / a[(size_t) i] * std::sin (phi), -1.0, 1.0)));
        return std::cos (phi);
    }

    // one crest of cn^2 to a cycle, at p = 1/2, and zero at p = 0 and 1 (cn (K) = 0)
    double crest (double p) const noexcept { const double v = cn (2.0 * K * (p - 0.5)); return v * v; }

    // The crest on a grid of 4096 steps, worked out for one half and mirrored, for shapes that
    // bend or fold the wave itself: far cheaper than cn at every point of the analysis.
    std::vector<double> crestGrid() const
    {
        constexpr int steps = 4096;
        std::vector<double> g ((size_t) steps + 1);
        for (int i = 0; i <= steps / 2; ++i)
            g[(size_t) i] = g[(size_t) (steps - i)] = crest ((double) i / steps);
        return g;
    }

    static double crestAt (const std::vector<double>& g, double p) noexcept      // cubic, periodic
    {
        const int n = (int) g.size() - 1;
        const double x = frac (p) * n;
        const int i = std::min ((int) x, n - 1);
        const double f = x - i;
        const auto at = [&g, n] (int k) { return g[(size_t) (((k % n) + n) % n)]; };
        const double y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        return y1 + 0.5 * f * (y2 - y0 + f * (2.0 * y0 - 5.0 * y1 + 4.0 * y2 - y3 + f * (3.0 * (y1 - y2) + y3 - y0)));
    }
};

// cn^2 straight from its Fourier series: harmonic n has the amplitude n q^n / (1 - q^2n), where q
// is the nome exp (-pi K' / K) (Abramowitz and Stegun 16.23.2, squared and summed). The constant
// term and the common factor drop out, because every table is normalised.
void addCnoidal (Spectrum& sp, double m1)
{
    const double K = Elliptic (m1).K, Kc = Elliptic (1.0 - m1).K;
    const double q = std::exp (-kPi * Kc / K);
    double qn = 1.0;                                                           // q^(n-1)
    for (int n = 1; n <= H && (n == 1 || qn > 1.0e-12); ++n)
    {
        sp.cosine (n, ((n & 1) ? -1.0 : 1.0) * n * qn / (1.0 - qn * qn * q * q));
        qn *= q;
    }
}

// The two-soliton solution of the Korteweg-de Vries equation u_t + 6 u u_x + u_xxx = 0:
// u = 2 (ln tau)'' with tau = 1 + E1 + E2 + A E1 E2, Ei = exp (ki (x - ki^2 t)) and
// A = ((k1 - k2) / (k1 + k2))^2. The taller soliton is the faster: it runs into the smaller one,
// they merge for a moment, and both come out of it shifted.
double kdvTwoSoliton (double x, double time, double k1, double k2) noexcept
{
    const double lnA = 2.0 * std::log (std::abs (k1 - k2) / (k1 + k2));
    const double t1 = k1 * (x - k1 * k1 * time), t2 = k2 * (x - k2 * k2 * time);
    const double top = std::max ({ 0.0, t1, t2, t1 + t2 + lnA });          // every term is scaled by
    const double e0 = std::exp (-top), e1 = std::exp (t1 - top);               // exp (-top), so nothing
    const double e2 = std::exp (t2 - top), e12 = std::exp (t1 + t2 + lnA - top); // overflows; u is unchanged
    const double tau = e0 + e1 + e2 + e12;
    const double d1 = k1 * e1 + k2 * e2 + (k1 + k2) * e12;
    const double d2 = k1 * k1 * e1 + k2 * k2 * e2 + (k1 + k2) * (k1 + k2) * e12;
    return 2.0 * (d2 * tau - d1 * d1) / (tau * tau);
}

// ---- table definitions ------------------------------------------------------------------------
struct Def
{
    const char* name;
    const char* category;
    int frames;
    Normalize norm;
    void (*gen) (Spectrum&, double t, int frame);
    bool align = false;     // keep only the magnitudes and give every frame the same phases, so
                            // that morphing between frames never cancels harmonics
};

const Def defs[] =
{
    // =========================================== Basic ===========================================
    { "Basic Shapes", "Basic", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double seg = t * 4.0;
        if (seg < 1.0)       { sp.sine (1, 1.0 - seg); addTriangle (sp, seg); }
        else if (seg < 2.0)  { addTriangle (sp, 2.0 - seg); addSaw (sp, seg - 1.0); }
        else if (seg < 3.0)  { addSaw (sp, 3.0 - seg); addSquare (sp, seg - 2.0); }
        else                 { addPulse (sp, 0.5 - 0.4 * (seg - 3.0), 1.0); }
    } },

    { "Sine", "Basic", 1, Normalize::Loudness, [] (Spectrum& sp, double, int) { sp.sine (1, 1.0); } },
    { "Triangle", "Basic", 1, Normalize::Loudness, [] (Spectrum& sp, double, int) { addTriangle (sp, 1.0); } },
    { "Saw", "Basic", 1, Normalize::Loudness, [] (Spectrum& sp, double, int) { addSaw (sp, 1.0); } },
    { "Square", "Basic", 1, Normalize::Loudness, [] (Spectrum& sp, double, int) { addSquare (sp, 1.0); } },

    { "Pulse Width", "Basic", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        addPulse (sp, 0.5 - 0.47 * t, 1.0);
    } },

    { "Saw Build", "Basic", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double n = std::pow (2.0, 10.0 * t);
        addSaw (sp, 1.0);
        sp.shape ([n] (int h) { return std::clamp (n + 1.0 - h, 0.0, 1.0); });
    } },

    { "Square Build", "Basic", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double n = std::pow (2.0, 10.0 * t);
        addSquare (sp, 1.0);
        sp.shape ([n] (int h) { return std::clamp (n + 1.0 - h, 0.0, 1.0); });
    } },

    { "Tri to Saw", "Basic", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double peak = 0.5 - 0.48 * t;
        sp.fromFunction ([peak] (double p)
        {
            p = frac (p + peak * 0.5);
            return p < peak ? -1.0 + 2.0 * p / peak : 1.0 - 2.0 * (p - peak) / (1.0 - peak);
        });
    } },

    { "Sine Octaves", "Basic", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        for (int k = 0; k <= 7; ++k)
            sp.sine (1 << k, gauss ((k - 7.0 * t) / 0.9) + (k == 0 ? 0.35 : 0.0));
    } },

    { "Dual Saw", "Basic", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double d = 0.5 * t;
        for (int h = 1; h <= H; ++h)
        {
            const double a = (2.0 / kPi) * alt (h) / h;
            sp.sine (h, a);
            sp.polar (h, a, kTwoPi * h * d);
        }
    }, true },

    // =========================================== Analog ==========================================
    { "Analog Saw", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 2.0 * std::pow (2.0, 9.0 * t);
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return 1.0 / cplx (1.0, h / hc); });
    } },

    { "Analog Square", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 2.0 * std::pow (2.0, 9.0 * t);
        addPulse (sp, 0.48, 1.0);
        applyResponse (sp, [hc] (int h) { return 1.0 / cplx (1.0, h / hc); });
    } },

    { "Resonant Saw", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 1.2 * std::pow (2.0, 6.8 * t);
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return lowpass2 (h / hc, 4.5); });
    }, true },

    { "Resonant Square", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 1.2 * std::pow (2.0, 6.8 * t);
        addSquare (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return lowpass2 (h / hc, 5.0); });
    }, true },

    { "Acid", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 1.0 * std::pow (2.0, 6.5 * t);
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h)
        {
            const cplx one (1.0, h / hc);
            return 4.4 / (one * one * one * one + 3.4);
        });
    }, true },

    { "Band Sweep", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = std::pow (2.0, 7.0 * t);
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return bandpass2 (h / hc, 3.0); });
        sp.sine (1, 0.12);
    }, true },

    { "High Pass Sweep", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 0.4 * std::pow (2.0, 7.0 * t);
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return highpass2 (h / hc, 1.6); });
    }, true },

    { "Sync Saw", "Analog", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double r = 1.0 + 7.0 * t;
        sp.fromFunction ([r] (double p) { return 2.0 * frac (p * r + 0.5) - 1.0; });
    }, true },

    { "Sync Square", "Analog", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double r = 1.0 + 7.0 * t;
        sp.fromFunction ([r] (double p) { return frac (p * r) < 0.5 ? 1.0 : -1.0; });
    }, true },

    { "Sync Sine", "Analog", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double r = 1.0 + 15.0 * t;
        sp.fromFunction ([r] (double p) { return std::sin (kTwoPi * r * p) * (1.0 - p); });
    }, true },

    { "Octave Saw", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a saw handing over to a saw an octave up: the tone climbs an octave and stays in tune
        addSaw (sp, 1.0 - 0.85 * t);
        for (int k = 1; 2 * k <= H; ++k) sp.sine (2 * k, (0.3 + 1.2 * t) * (2.0 / kPi) * alt (k) / k);
    } },

    { "Power Stack", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a sine root under a saw an octave up, then a saw a twelfth up fading in: a power chord
        sp.sine (1, 0.7);
        for (int k = 1; 2 * k <= H; ++k) sp.sine (2 * k, (2.0 / kPi) * alt (k) / k);
        for (int k = 1; 3 * k <= H; ++k) sp.sine (3 * k, 0.8 * t * (2.0 / kPi) * alt (k) / k);
    } },

    { "Rectifier", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // an octave fuzz: a sine driven harder while its lower half is turned down, cut off
        // (half-wave) and then folded up (full-wave), where the tone has jumped an octave
        const double r = 2.0 * t - 1.0, g = 1.0 + 5.0 * t;
        sp.fromFunction ([r, g] (double p)
        {
            const double s = std::tanh (g * std::sin (kTwoPi * p)) / std::tanh (g);
            return s >= 0.0 ? s : -r * s;
        });
    } },

    { "Triangle Sync", "Analog", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double r = 1.0 + 7.0 * t;
        sp.fromFunction ([r] (double p) { const double q = frac (p * r); return q < 0.5 ? 4.0 * q - 1.0 : 3.0 - 4.0 * q; });
    }, true },

    // =========================================== Digital =========================================
    { "FM 1-1", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i = 8.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (kTwoPi * p + i * std::sin (kTwoPi * p)); });
    } },

    { "FM 2-1", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i = 6.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (kTwoPi * p + i * std::sin (2.0 * kTwoPi * p)); });
    } },

    { "FM 3-1", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i = 6.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (kTwoPi * p + i * std::sin (3.0 * kTwoPi * p)); });
    } },

    { "FM 7-1", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i = 4.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (kTwoPi * p + i * std::sin (7.0 * kTwoPi * p)); });
    } },

    { "FM Octave", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i = 5.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (2.0 * kTwoPi * p + i * std::sin (kTwoPi * p)); });
    } },

    { "FM Feedback", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double beta = 1.1 * t;
        const int M = 16384;
        std::vector<double> y ((size_t) M, 0.0);
        double y1 = 0.0, y2 = 0.0;
        for (int pass = 0; pass < 3; ++pass)
            for (int n = 0; n < M; ++n)
            {
                const double v = std::sin (kTwoPi * n / M + beta * 0.5 * (y1 + y2) * kPi);
                y2 = y1; y1 = v;
                y[(size_t) n] = v;
            }
        sp.fromFunction ([&y] (double p) { return y[(size_t) std::min ((int) y.size() - 1, (int) (p * (double) y.size() + 0.5))]; });
    } },

    { "Phase Distortion", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double d = 0.5 - 0.48 * t;
        sp.fromFunction ([d] (double p)
        {
            const double q = p < d ? 0.5 * p / d : 0.5 + 0.5 * (p - d) / (1.0 - d);
            return -std::cos (kTwoPi * q);
        });
    } },

    { "Wavefolder", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double g = 1.0 + 8.0 * t;
        sp.fromFunction ([g] (double p) { return std::sin (g * (kPi * 0.5) * std::sin (kTwoPi * p)); });
    } },

    { "Triangle Fold", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double g = 1.0 + 7.0 * t;
        sp.fromFunction ([g] (double p) { return (2.0 / kPi) * std::asin (std::sin (g * std::sin (kTwoPi * p) * kPi * 0.5)); });
    } },

    { "Overtones", "Digital", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double c = 1.0 + 31.0 * t;
        for (int h = 1; h <= 40; ++h) sp.sine (h, gauss ((h - c) / 0.45));
    } },

    { "Bit Crush", "Digital", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double levels = std::pow (2.0, 7.0 - 6.5 * t);
        sp.fromFunction ([levels] (double p) { return std::round (std::sin (kTwoPi * p) * levels) / levels; });
    } },

    { "Sample Hold", "Digital", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double steps = 64.0 * std::pow (2.0, -4.4 * t);
        sp.fromFunction ([steps] (double p) { return std::sin (kTwoPi * (std::floor (p * steps) + 0.5) / steps); });
    } },

    { "Odd Even", "Digital", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        addSaw (sp, 1.0);
        sp.shape ([t] (int h) { return (h & 1) ? 1.0 : 1.0 - t; });
    } },

    { "Harmonic Comb", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double n = 1.0 + 7.0 * t;
        addSaw (sp, 1.0);
        if (n > 1.001)
            sp.shape ([n] (int h) { return std::pow (0.5 + 0.5 * std::cos (kTwoPi * (h - 1) / n), 3.0); });
    } },

    { "Ring Metal", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double n = 2.0 + 14.0 * t;
        sp.fromFunction ([n] (double p) { return std::sin (kTwoPi * p) * std::sin (kTwoPi * n * p); });
        sp.sine (1, 0.25);
    }, true },

    { "Fractal", "Digital", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double a = 0.35 + 0.6 * t;
        for (int k = 0; k <= 9; ++k) sp.polar (1 << k, std::pow (a, k), 0.7 * k);
    } },

    { "Impulse", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double n = std::pow (2.0, 1.0 + 8.0 * t);
        for (int h = 1; h <= H; ++h) sp.cosine (h, std::clamp (n + 1.0 - h, 0.0, 1.0));
    } },

    { "Gauss Pulse", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double sigma = 0.15 * std::pow (2.0, -5.5 * t);
        for (int h = 1; h <= H; ++h) sp.cosine (h, std::exp (-2.0 * kPi * kPi * sigma * sigma * h * h));
    } },

    { "Digital Chaos", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        constexpr int keys = 9, harmonics = 96;
        static const auto table = []
        {
            std::vector<double> v ((size_t) keys * (harmonics + 1) + (harmonics + 1), 0.0);
            Rng rng (0xC0FFEEu);
            for (int k = 0; k < keys; ++k)
                for (int h = 1; h <= harmonics; ++h)
                {
                    const double r = rng.uni();
                    v[(size_t) k * (harmonics + 1) + (size_t) h] = (h == 1 ? 0.8 : r * r * r) * std::pow ((double) h, -0.6);
                }
            for (int h = 1; h <= harmonics; ++h)
                v[(size_t) keys * (harmonics + 1) + (size_t) h] = rng.uni() * kTwoPi;
            return v;
        }();

        const double x = t * (keys - 1);
        const int k0 = std::min ((int) x, keys - 2);
        const double f = smooth01 (x - k0);
        for (int h = 1; h <= harmonics; ++h)
        {
            const double a = mix (table[(size_t) k0 * (harmonics + 1) + (size_t) h],
                                  table[(size_t) (k0 + 1) * (harmonics + 1) + (size_t) h], f);
            sp.polar (h, a, table[(size_t) keys * (harmonics + 1) + (size_t) h]);
        }
    } },

    { "FM 3-2", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // carrier on the second harmonic, modulator on the third: the sidebands fill in the root
        const double i = 1.2 + 4.0 * t;
        sp.fromFunction ([i] (double p) { return std::sin (2.0 * kTwoPi * p + i * std::sin (3.0 * kTwoPi * p)); });
        sp.sine (1, 0.3);
    } },

    { "FM 7-2", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a 7 : 2 ratio, a metallic bell, over a root that keeps it in tune
        const double i = 0.8 + 3.2 * t;
        sp.fromFunction ([i] (double p) { return std::sin (2.0 * kTwoPi * p + i * std::sin (7.0 * kTwoPi * p)); });
        sp.sine (1, 0.6);
    } },

    { "FM Cascade", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i1 = 0.4 + 2.6 * t, i2 = 3.0 * t;
        sp.fromFunction ([i1, i2] (double p) { return std::sin (kTwoPi * p + i1 * std::sin (2.0 * kTwoPi * p + i2 * std::sin (3.0 * kTwoPi * p))); });
    } },

    { "Reso Window", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a resonance restarted every cycle under a triangular window, as phase distortion makes it
        const double r = 1.0 + 15.0 * t;
        sp.fromFunction ([r] (double p) { return (1.0 - std::abs (2.0 * p - 1.0)) * std::cos (kTwoPi * r * p); });
    } },

    { "Data Steps", "Digital", 32, Normalize::Loudness, [] (Spectrum& sp, double, int frame)
    {
        // steps from a fixed random stream: a new pattern, and a finer grid, on every frame
        const int steps = 8 + frame;
        Rng rng (0xD47Au + (uint32_t) frame * 104729u);
        std::array<double, 40> v {};
        for (int i = 0; i < steps; ++i) v[(size_t) i] = 2.0 * rng.uni() - 1.0;
        sp.fromFunction ([&v, steps] (double p) { return v[(size_t) std::min ((int) (p * steps), steps - 1)]; });
    } },

    { "Saw Fold", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double g = 1.0 + 11.0 * t;
        sp.fromFunction ([g] (double p) { return std::sin (0.5 * kPi * g * (2.0 * frac (p + 0.5) - 1.0)); });
    } },

    { "Chirp", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a sine that sweeps up inside every cycle, faster along the table: a laser zap at audio rate
        const double b = 16.0 * t * t;
        sp.fromFunction ([b] (double p) { return std::sin (kTwoPi * (p + b * p * p)) * std::sqrt (std::sin (kPi * p)); });
    } },

    { "Bitwise", "Digital", 32, Normalize::Loudness, [] (Spectrum& sp, double, int frame)
    {
        // bytebeat: 256 steps whose values are bit operations on the step number. A ramp k times
        // faster, XORed with the step number halved, puts the energy around harmonic k with a
        // spray of digital grit; k goes up by one on every frame
        const int k = 1 + frame;
        sp.fromFunction ([k] (double p)
        {
            const int n = std::min ((int) (p * 256.0), 255);
            return (double) (((n * k) ^ (n >> 1)) & 255) / 127.5 - 1.0;
        });
    } },

    { "Clipped Sine", "Digital", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double g = std::pow (2.0, 5.0 * t);
        sp.fromFunction ([g] (double p) { return std::clamp (g * std::sin (kTwoPi * p), -1.0, 1.0); });
    } },

    // =========================================== Spectral ========================================
    { "Spectral Tilt", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double alpha = 3.0 - 2.75 * t;
        for (int h = 1; h <= 512; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -alpha) * std::clamp ((512.0 - h) / 256.0, 0.0, 1.0));
    } },

    { "Harmonic Sweep", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double c = std::pow (2.0, 5.6 * t);
        for (int h = 1; h <= 200; ++h)
            sp.sine (h, alt (h) * (gauss ((h - c) / (0.8 + c / 6.0)) * std::pow ((double) h, -0.25) + (h == 1 ? 0.4 : 0.0)));
    } },

    { "Dual Formant", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double c1 = 2.0 * std::pow (2.0, 4.3 * t);
        const double c2 = 40.0 * std::pow (2.0, -4.3 * t);
        for (int h = 1; h <= 200; ++h)
            sp.sine (h, alt (h) * ((gauss ((h - c1) / (0.7 + c1 / 5.0)) + gauss ((h - c2) / (0.7 + c2 / 5.0))) * std::pow ((double) h, -0.3)
                                   + (h == 1 ? 0.3 : 0.0)));
    } },

    { "Comb Sweep", "Spectral", 128, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double delta = 3.0 + 37.0 * t;
        addSaw (sp, 1.0);
        sp.shape ([delta] (int h) { const double g = 0.5 + 0.5 * std::cos (kTwoPi * h / delta); return 0.03 + g * g; });
    } },

    { "Phaser Sweep", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 1.6 * std::pow (2.0, 4.5 * t);
        addSaw (sp, 1.0);
        sp.shape ([hc] (int h)
        {
            double g = 1.0;
            for (double k : { 1.0, 2.6, 6.3 })
            {
                const double l = std::log2 (h / (hc * k));
                g *= 1.0 - std::exp (-l * l / 0.03);
            }
            return g;
        });
    } },

    { "Vocoder Bands", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        for (int h = 1; h <= 300; ++h)
        {
            const double pos = std::log ((double) h) / std::log (1.6);         // band position
            const int k0 = (int) pos;
            const double f = pos - k0;
            auto bandGain = [t] (int k)
            {
                const double s = std::sin (kTwoPi * (t * (1.0 + (k % 3)) + k * 0.37));
                return 0.08 + 0.92 * (0.5 + 0.5 * s) * (0.5 + 0.5 * s);
            };
            sp.sine (h, alt (h) * std::pow ((double) h, -0.6) * mix (bandGain (k0), bandGain (k0 + 1), f));
        }
    } },

    { "Shimmer", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const auto rnd = []
        {
            std::vector<double> v (2 * 257);
            Rng rng (0xBADA55u);
            for (auto& x : v) x = rng.uni();
            return v;
        }();
        sp.sine (1, 1.0);
        sp.sine (2, 0.3);
        sp.sine (3, 0.1);
        for (int h = 12; h <= 256; ++h)
        {
            const double r = rnd[(size_t) h];
            const double l = std::log2 ((double) h) - (4.4 + 2.2 * t);
            sp.polar (h, t * r * r * r * std::exp (-l * l / 1.2) * 0.6, rnd[(size_t) (257 + h)] * kTwoPi);
        }
    } },

    { "Noise Wave", "Spectral", 24, Normalize::Loudness, [] (Spectrum& sp, double, int frame)
    {
        Rng phases (0x51DEu), amps (0x1234u + (uint32_t) frame * 7919u);
        for (int h = 1; h <= 240; ++h)
            sp.polar (h, std::pow ((double) h, -0.55) * (0.15 + 0.85 * amps.uni()), phases.uni() * kTwoPi);
    } },

    { "Prime Partials", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // the root and its prime-numbered harmonics only, more of them along the table
        const double top = 3.0 + 125.0 * t * t;
        sp.sine (1, 1.0);
        for (int h = 2; h <= 128; ++h)
        {
            bool prime = true;
            for (int d = 2; d * d <= h && prime; ++d) prime = h % d != 0;
            if (prime) sp.sine (h, alt (h) * std::pow ((double) h, -0.7) * std::clamp ((top - h) / 4.0 + 1.0, 0.0, 1.0));
        }
    } },

    { "Fibonacci", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const int fib[14] = { 1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610 };
        const double alpha = 1.6 - 1.3 * t;
        for (int i = 0; i < 14; ++i) sp.sine (fib[i], ((i & 1) ? -1.0 : 1.0) * std::pow ((double) fib[i], -alpha));
    } },

    { "Odd Bloom", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double c = 1.0 + 60.0 * t * t;
        sp.sine (1, 0.6);
        for (int h = 3; h <= 200; h += 2) sp.sine (h, gauss ((h - c) / (2.0 + c / 4.0)) / std::sqrt ((double) h));
    } },

    { "Even Bloom", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double c = 2.0 + 60.0 * t * t;
        sp.sine (1, 1.0);
        for (int h = 2; h <= 200; h += 2) sp.sine (h, gauss ((h - c) / (2.0 + c / 4.0)) / std::sqrt ((double) h));
    } },

    { "Partial Scatter", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // four sparse random spectra in turn, every harmonic gliding from one to the next
        constexpr int keys = 4, harmonics = 64;
        static const auto table = []
        {
            std::vector<double> v ((size_t) keys * (harmonics + 1), 0.0);
            Rng rng (0x5CA7u);
            for (int k = 0; k < keys; ++k)
                for (int h = 1; h <= harmonics; ++h)
                {
                    const double r = rng.uni();
                    v[(size_t) k * (harmonics + 1) + (size_t) h] = (h == 1 ? 1.0 : (r > 0.55 ? r : 0.0)) / std::sqrt ((double) h);
                }
            return v;
        }();

        const double x = t * (keys - 1);
        const int k0 = std::min ((int) x, keys - 2);
        const double f = smooth01 (x - k0);
        for (int h = 1; h <= harmonics; ++h)
            sp.sine (h, alt (h) * mix (table[(size_t) k0 * (harmonics + 1) + (size_t) h],
                                       table[(size_t) (k0 + 1) * (harmonics + 1) + (size_t) h], f));
    } },

    { "Metal Cluster", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // four clusters of high harmonics that narrow along the table into ringing points
        static const double centres[4] = { 17.0, 29.0, 43.0, 61.0 };
        const double w = 3.0 * std::pow (0.2, t);
        sp.sine (1, 1.0);
        for (int h = 2; h <= 120; ++h)
        {
            double g = 0.0;
            for (int i = 0; i < 4; ++i) g += gauss ((h - centres[i]) / w) / (1.0 + i);
            sp.polar (h, g, 1.7 * h);
        }
    } },

    // =========================================== Vocal ===========================================
    { "Vowels", "Vocal", 80, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const Vowel* const seq[] = { &vowelA, &vowelE, &vowelI, &vowelO, &vowelU };
        const Vowel v = vowelSequence (seq, 5, t);
        for (int h = 1; h <= 380; ++h)
            sp.sine (h, alt (h) / h * (0.2 + vowelGain (v, h * 110.0, 1.6)));
    } },

    { "Choir", "Vocal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const Vowel* const seq[] = { &vowelU, &vowelO, &vowelA };
        const Vowel v = vowelSequence (seq, 3, t);
        for (int h = 1; h <= 240; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -1.5) * (0.35 + vowelGain (v, h * 174.0, 2.2, 1.12)));
    } },

    { "Talk Box", "Vocal", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const Vowel* const seq[] = { &vowelI, &vowelA, &vowelO, &vowelU };
        const Vowel v = vowelSequence (seq, 4, t);
        for (int h = 1; h <= 380; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -0.8) * (0.1 + vowelGain (v, h * 110.0, 1.0)));
    } },

    { "Formant Sweep", "Vocal", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double f0 = 250.0 * std::pow (14.0, t);
        for (int h = 1; h <= 380; ++h)
            sp.sine (h, alt (h) / h * (0.15 + 3.0 * lorentz ((h * 110.0 - f0) / (f0 / 12.0))));
    } },

    { "Glottal", "Vocal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // the buzz of the vocal folds before the mouth shapes it (the slope of a Rosenberg pulse):
        // from a breathy voice, open most of the cycle, to a pressed one that snaps shut
        const double open = 0.9 - 0.6 * t;                     // the share of the cycle the folds are open
        const double tp = open * (0.6 + 0.15 * t), tn = open - tp;
        sp.fromFunction ([tp, tn] (double p)
        {
            if (p < tp)       return 0.5 * kPi / tp * std::sin (kPi * p / tp);
            if (p < tp + tn)  return -0.5 * kPi / tn * std::sin (0.5 * kPi * (p - tp) / tn);
            return 0.0;
        });
    } },

    { "Vowel Shift", "Vocal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // one sharp "ah" with all its formants moved together, from a giant's throat to a child's
        const double scale = 0.5 * std::pow (3.6, t);
        for (int h = 1; h <= 380; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -0.6) * (0.04 + vowelGain (vowelA, h * 130.0, 0.9, scale)));
    } },

    { "Overtone Singer", "Vocal", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a throat-singing drone: an "oo" with one narrow resonance picking out harmonics 4 to 16
        const double peak = 4.0 + 12.0 * t;
        for (int h = 1; h <= 200; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -1.0) * (0.25 + vowelGain (vowelU, h * 130.0, 1.4) + 14.0 * gauss ((h - peak) / 0.3)));
    } },

    { "Hum to Ah", "Vocal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a hummed "m", one low nasal resonance and a gap above it, opening into "ah"
        const double o = smooth01 (t);
        for (int h = 1; h <= 300; ++h)
        {
            const double f = h * 130.0;
            const double hum = (1.6 * lorentz ((f - 250.0) / 70.0) + 0.3 * lorentz ((f - 2200.0) / 300.0) + 0.04)
                             * (1.0 - 0.95 * gauss ((f - 1000.0) / 250.0));
            sp.sine (h, alt (h) * std::pow ((double) h, -0.7) * mix (hum, 0.04 + vowelGain (vowelA, f, 1.0), o));
        }
    } },

    // =========================================== Instrument ======================================
    { "Organ", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const int harmonic[10] = { 1, 2, 3, 4, 5, 6, 8, 10, 12, 16 };
        static const double reg[6][10] = {
            { 8, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 8, 4, 0, 2, 0, 0, 0, 0, 0, 0 },
            { 8, 8, 6, 0, 0, 0, 0, 0, 0, 0 },
            { 8, 6, 8, 6, 0, 4, 0, 0, 0, 0 },
            { 8, 8, 8, 8, 4, 6, 6, 2, 2, 4 },
            { 6, 0, 8, 0, 6, 0, 8, 4, 0, 6 } };
        const double x = t * 5.0;
        const int i = std::min ((int) x, 4);
        const double f = smooth01 (x - i);
        for (int k = 0; k < 10; ++k)
            sp.sine (harmonic[k], mix (reg[i][k], reg[i + 1][k], f) / 8.0);
    } },

    { "Electric Piano", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double i1 = 0.15 + 1.3 * t, i2 = 0.08 + 0.9 * t;
        sp.fromFunction ([i1, i2] (double p)
        {
            return 0.9 * std::sin (kTwoPi * p + i1 * std::sin (kTwoPi * p))
                 + 0.3 * i2 * std::sin (kTwoPi * 14.0 * p + 1.5 * std::sin (kTwoPi * p));
        });
    } },

    { "Strings", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double alpha = 1.5 - 0.6 * t;
        for (int h = 1; h <= 220; ++h)
        {
            const double f = h * 196.0;
            const double body = 1.2 * lorentz ((f - 280.0) / 80.0) + 1.0 * lorentz ((f - 450.0) / 100.0)
                              + 0.7 * lorentz ((f - 1100.0) / 300.0) + 0.9 * lorentz ((f - 2400.0) / 500.0)
                              + 0.5 * lorentz ((f - 3500.0) / 600.0);
            sp.sine (h, alt (h) * std::pow ((double) h, -alpha) * (0.5 + body));
        }
    } },

    { "Brass", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = 1.5 + 14.0 * t * t;
        addSaw (sp, 1.0);
        applyResponse (sp, [hc] (int h) { return lowpass2 (h / hc, 1.3) * (1.0 + 1.5 * lorentz ((h * 233.0 - 1300.0) / 400.0)); });
    }, true },

    { "Flute", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        sp.sine (1, 1.0);
        sp.sine (2, 0.12 + 0.45 * t);
        sp.sine (3, -(0.04 + 0.30 * t));
        sp.sine (4, 0.02 + 0.12 * t);
        sp.sine (5, -(0.01 + 0.08 * t));
        for (int h = 6; h <= 24; ++h) sp.sine (h, alt (h) * 0.05 * t / (h - 4.0));
    } },

    { "Reed", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        for (int h = 1; h <= 120; ++h)
        {
            const double formant = 1.0 + 1.2 * lorentz ((h * 147.0 - 1500.0) / 350.0);
            const double odd  = std::pow ((double) h, -1.1);
            const double even = (0.05 + 0.5 * t) * std::pow ((double) h, -1.3);
            sp.sine (h, alt (h) * ((h & 1) ? odd : even) * formant * std::exp (-h / (10.0 + 40.0 * t)));
        }
    } },

    { "Pluck Decay", "Instrument", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double k = 1.6 * std::pow (t, 1.3);
        addSaw (sp, 1.0);
        sp.shape ([k] (int h) { return std::exp (-k * std::pow ((double) h - 1.0, 0.9)); });
    } },

    { "Glass", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const int    ha[5] = { 1, 4, 9, 16, 25 };
        static const int    hb[5] = { 1, 3, 7, 13, 21 };
        static const double w[5]  = { 1.0, 0.5, 0.35, 0.2, 0.1 };
        for (int i = 0; i < 5; ++i)
        {
            sp.sine (ha[i], w[i] * (1.0 - t) * ((i & 1) ? -1.0 : 1.0));
            sp.sine (hb[i], w[i] * t);
        }
    } },

    { "Bell Tones", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const int    hs[8]   = { 1, 3, 5, 9, 13, 19, 27, 38 };
        static const double sign[8] = { 1, -1, 1, 1, -1, 1, -1, 1 };
        for (int i = 0; i < 8; ++i)
            sp.sine (hs[i], sign[i] * std::exp (-i * (1.3 - 1.15 * t)));
    } },

    { "Clavinet", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a struck string read by a pickup near one end: moving the pickup in sweeps its notches
        // down through the harmonics
        const double x = 0.06 + 0.24 * t;
        addPulse (sp, 0.15, 1.0);
        applyResponse (sp, [x] (int h)
        {
            return highpass2 (h / 1.4, 0.8) * std::abs (std::sin (kPi * h * x)) * (1.0 + 0.8 * lorentz ((h * 220.0 - 2200.0) / 700.0));
        });
    } },

    { "Harpsichord", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a string plucked near its end and then further in: the harmonics at multiples of the
        // pluck point drop out, and the top rolls off more along the table
        const double point = 1.0 / (14.0 - 11.0 * t);
        for (int h = 1; h <= 300; ++h)
            sp.sine (h, std::sin (kPi * h * point) / (double) h * std::exp (-h / (90.0 - 60.0 * t)));
    } },

    { "Clarinet", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a closed pipe: odd harmonics, the even ones creeping in as it is blown into its bright
        // upper register
        for (int h = 1; h <= 120; ++h)
        {
            const double f = h * 147.0;
            const double even = (h & 1) ? 1.0 : (f < 1500.0 ? 0.03 + 0.3 * t : 0.1 + 0.6 * t);
            sp.sine (h, alt (h) * even * std::pow ((double) h, -0.55) * std::exp (-f / (1200.0 + 5000.0 * t)));
        }
    } },

    { "Double Reed", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // an oboe's two nasal formants (about 1.1 and 2.9 kHz) sliding down to a bassoon's
        const double s = std::pow (0.45, t);
        for (int h = 1; h <= 100; ++h)
        {
            const double f = h * 196.0;
            const double body = 0.12 + 2.0 * lorentz ((f - 1150.0 * s) / (180.0 * s)) + 1.0 * lorentz ((f - 2900.0 * s) / (400.0 * s));
            sp.sine (h, alt (h) * body * std::pow ((double) h, -0.4) * std::exp (-f / 10000.0));
        }
    } },

    { "Muted Horn", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a trumpet through a harmon mute, the hand opening it: a narrow "wah" from 500 Hz to 2.5 kHz
        const double peak = 500.0 * std::pow (5.0, t);
        addSaw (sp, 1.0);
        applyResponse (sp, [peak] (int h) { return lowpass2 (h / 14.0, 0.7) * (0.12 + 3.0 * lorentz ((h * 233.0 - peak) / (peak / 6.0))); });
    }, true },

    { "Cello", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a bowed string, from over the fingerboard (sul tasto: soft and dark) to close to the
        // bridge (sul ponticello: glassy, its fundamental faint), through the body's resonances
        const double alpha = 1.9 - 1.3 * t, lowCut = 4.0 * t;
        for (int h = 1; h <= 300; ++h)
        {
            const double f = h * 98.0;
            const double body = 1.0 * lorentz ((f - 200.0) / 60.0) + 1.1 * lorentz ((f - 580.0) / 120.0)
                              + 0.6 * lorentz ((f - 1500.0) / 400.0) + 0.5 * lorentz ((f - 2800.0) / 700.0);
            const double cut = h / (h + lowCut);
            sp.sine (h, alt (h) * std::pow ((double) h, -alpha) * (0.45 + body) * cut * cut);
        }
    } },

    // Tuned bars and tines ring with partials that are not harmonics; these round them to the
    // nearest harmonic so the table stays in tune. Both run from the strike to the ring, for an
    // envelope to sweep.
    { "Mallet Decay", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a struck bar (about 1 : 3.9 : 9.2 : 16 : 25 : 36): the mallet's spread of high harmonics
        // dies first, then the bar's partials, the highest soonest, down to the root
        static const int hs[6] = { 1, 4, 9, 16, 25, 36 };
        static const double a0[6] = { 1.0, 0.8, 0.6, 0.45, 0.35, 0.25 };
        for (int i = 0; i < 6; ++i) sp.sine (hs[i], a0[i] * std::exp (-7.0 * t * (hs[i] - 1) / 8.0));
        Rng rng (0x3A11E7u);
        const double strike = 0.35 * std::exp (-30.0 * t);
        for (int h = 2; h <= 80; ++h)
        {
            const double r = rng.uni(), ph = rng.uni() * kTwoPi;
            sp.polar (h, strike * r / std::sqrt ((double) h), ph);
        }
    } },

    { "Tine Decay", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a struck tine: a metallic bark of clusters around harmonics 7 and 20 that dies quickly,
        // over a root and its octave that ring on
        sp.sine (1, 1.0);
        sp.sine (2, 0.35 * (0.3 + 0.7 * std::exp (-2.0 * t)));
        for (int h = 3; h <= 40; ++h)
            sp.sine (h, alt (h) * (0.9 * gauss ((h - 7.0) / 0.8) * std::exp (-5.0 * t) + 0.5 * gauss ((h - 20.0) / 1.5) * std::exp (-9.0 * t)));
    } },

    { "Steel Pan", "Instrument", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a pan note is tuned so that its partials fall on the root, octave and twelfth; bright
        // when struck, mellowing as it rings
        static const double w[8] = { 1.0, 0.9, 0.55, 0.7, 0.3, 0.35, 0.15, 0.2 };
        for (int h = 1; h <= 8; ++h) sp.polar (h, w[h - 1] * std::exp (-0.9 * t * (h - 1)), 0.6 * h);
    } },

    { "Pipe Organ", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a principal pipe; the 4', the 2' and a mixture are drawn in along the table
        auto pipe = [&sp] (int base, double level)
        {
            for (int k = 1; base * k <= 64; ++k) sp.sine (base * k, level * std::pow (0.42, k - 1) * (k == 2 ? 1.6 : 1.0));
        };
        pipe (1, 1.0);
        pipe (2, smooth01 (t * 3.0) * 0.7);
        pipe (4, smooth01 (t * 3.0 - 1.0) * 0.55);
        pipe (3, smooth01 (t * 3.0 - 2.0) * 0.35);
        pipe (6, smooth01 (t * 3.0 - 2.0) * 0.3);
        pipe (8, smooth01 (t * 3.0 - 2.0) * 0.25);
    } },

    // =========================================== Bass ============================================
    { "Sub Bass", "Bass", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double g = 0.5 + 11.5 * t * t;
        sp.fromFunction ([g] (double p) { return std::tanh (g * std::sin (kTwoPi * p)) / std::tanh (g); });
    } },

    { "Hollow Saw", "Bass", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double d = 0.05 + 0.4 * t;
        for (int h = 1; h <= H; ++h)
        {
            const double a = (2.0 / kPi) * alt (h) / h;
            sp.sine (h, a);
            sp.polar (h, -0.6 * a, kTwoPi * h * d);
        }
    }, true },

    { "Neuro", "Bass", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double r = 1.0 + 6.0 * t, idx = 3.0 * t;
        sp.fromFunction ([r, idx] (double p)
        {
            const double w = std::sin (kPi * p);
            return std::tanh (2.2 * (std::sin (kTwoPi * p)
                                     + w * w * 1.4 * std::sin (kTwoPi * r * p + idx * std::sin (kTwoPi * 3.0 * p))));
        });
    }, true },

    { "Growl", "Bass", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double s = std::sin (kPi * t);
        const double f1 = 300.0 + 500.0 * s * s;
        const double f2 = 900.0 + 1400.0 * t;
        const double f3 = 2800.0 - 800.0 * t;
        for (int h = 1; h <= 400; ++h)
        {
            const double f = h * 55.0;
            const double g = lorentz ((f - f1) / (f1 / 8.0)) + 0.7 * lorentz ((f - f2) / (f2 / 8.0)) + 0.4 * lorentz ((f - f3) / (f3 / 8.0));
            sp.sine (h, alt (h) * std::pow ((double) h, -0.9) * (0.1 + 2.0 * g));
        }
    } },

    { "Wobble", "Bass", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double hc = std::pow (2.0, 5.5 * t);
        addSaw (sp, 0.6);
        addSquare (sp, 0.4);
        applyResponse (sp, [hc] (int h) { return lowpass2 (h / hc, 8.0); });
    }, true },

    { "Tube Bass", "Bass", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a sine through a biased, harder-driven stage: one side clips before the other, which
        // adds even harmonics, warmer than the symmetric Sub Bass
        const double g = 1.0 + 7.0 * t, b = 0.15 + 0.5 * t;
        sp.fromFunction ([g, b] (double p) { return std::tanh (g * (std::sin (kTwoPi * p) + b)) - std::tanh (g * b); });
    } },

    { "Donk", "Bass", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        sp.sine (1, 1.0);
        sp.sine (2, 0.7);
        sp.sine (3, 0.15 * t);
        sp.sine (4, 0.45);
        sp.sine (6, 0.1 + 0.2 * t);
        sp.sine (8, 0.15 * t);
    } },

    { "Talking Bass", "Bass", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        static const Vowel* const seq[] = { &vowelU, &vowelO, &vowelA, &vowelE, &vowelI };
        const Vowel v = vowelSequence (seq, 5, t);
        for (int h = 1; h <= 400; ++h)
            sp.sine (h, alt (h) * std::pow ((double) h, -0.5) * (0.04 + 3.0 * vowelGain (v, h * 55.0, 0.7)));
        sp.sine (1, 0.5);                                                  // a bass needs its root
    } },

    // =========================================== Cnoidal =========================================
    // The waves the synth is named after: the shapes of long water waves in shallow water.
    { "Cnoidal", "Cnoidal", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // cn^2 (2K (p - 1/2) | m): a sine when m = 0, then sharper crests between flatter troughs
        // as m nears 1, until each crest is a soliton, sech^2
        addCnoidal (sp, std::pow (10.0, -13.0 * t));
    } },

    { "Cnoidal Pair", "Cnoidal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // two crests to a cycle, the second much lower, so the root stays
        const auto g = Elliptic (std::pow (10.0, -11.0 * t)).crestGrid();
        sp.fromFunction ([&g] (double p) { return (p < 0.5 ? 1.0 : 0.35) * Elliptic::crestAt (g, 2.0 * p); });
    } },

    { "Cnoidal Lean", "Cnoidal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a cnoidal wave leaning forward as it nears breaking: a steep front and a long back
        static const auto g = Elliptic (1.0e-3).crestGrid();
        const double s = 0.97 * t;
        sp.fromFunction ([s] (double p) { return Elliptic::crestAt (g, p + s / kTwoPi * (std::sin (kTwoPi * (p - 0.25)) + 1.0)); });
    } },

    { "Soliton Collision", "Cnoidal", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // two solitons, followed from between them: along the table the taller one catches the
        // smaller, they merge, and they part again (with copies a cycle either side, so it loops)
        constexpr double L = 40.0, k1 = 1.2, k2 = 0.9;
        const double time = -19.0 + 38.0 * t;
        sp.fromFunction ([time] (double p)
        {
            const double x = -0.5 * L + L * p + 0.5 * (k1 * k1 + k2 * k2) * time;
            return kdvTwoSoliton (x - L, time, k1, k2) + kdvTwoSoliton (x, time, k1, k2) + kdvTwoSoliton (x + L, time, k1, k2);
        });
    } },

    { "Soliton Train", "Cnoidal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a hump breaking up into solitons, as the KdV equation makes it: four crests with heights
        // 1, 9/16, 1/4 and 1/16, each as narrow as its height asks (width ~ 1 / sqrt (height)),
        // drawing apart along the table, the tallest in front
        static const double a[4] = { 1.0, 0.5625, 0.25, 0.0625 };
        sp.fromFunction ([t] (double p)
        {
            double y = 0.0;
            for (int j = 0; j < 4; ++j)
            {
                const double x = 0.5 + 0.75 * t * (0.5 - j / 3.0);
                const double w = (0.012 + 0.06 * (1.0 - t)) / std::sqrt (a[j]);
                for (int k = -1; k <= 1; ++k)
                {
                    const double c = 1.0 / std::cosh ((p - x + k) / w);
                    y += a[j] * c * c;
                }
            }
            return y;
        });
    } },

    { "Cnoidal Fold", "Cnoidal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a sharp cnoidal wave folded back on itself, more along the table
        static const auto grid = Elliptic (1.0e-6).crestGrid();
        const double g = 1.0 + 5.0 * t;
        sp.fromFunction ([g] (double p) { return std::sin (kPi * g * (Elliptic::crestAt (grid, p) - 0.5)); });
    } },

    // =========================================== Chip ============================================
    { "Chip Pulse", "Chip", 3, Normalize::Loudness, [] (Spectrum& sp, double, int frame)
    {
        // the three pulse widths of an 8-bit sound chip, one to a frame: 12.5 %, 25 % and 50 %
        static const double duty[3] = { 0.125, 0.25, 0.5 };
        const double d = duty[std::clamp (frame, 0, 2)];
        sp.fromFunction ([d] (double p) { return p < d ? 1.0 : -1.0; });
    } },

    { "Chip Triangle", "Chip", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double levels = std::round (16.0 * std::pow (0.25, t));         // 16 steps, down to 4
        sp.fromFunction ([levels] (double p)
        {
            const double tri = p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p;
            return (std::floor ((tri * 0.5 + 0.5) * levels * 0.9999) + 0.5) / levels * 2.0 - 1.0;
        });
    } },

    { "Chip Saw", "Chip", 32, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        const double levels = std::round (12.0 * std::pow (0.25, t));        // 12 steps, down to 3
        sp.fromFunction ([levels] (double p) { return (std::floor (p * levels * 0.9999) + 0.5) / levels * 2.0 - 1.0; });
    } },

    { "Chip Wave", "Chip", 8, Normalize::Loudness, [] (Spectrum& sp, double, int frame)
    {
        // 32 steps of 16 levels, as a sound chip's wave channel plays them: one shape to a frame
        std::array<double, 32> v {};
        Rng rng (0xC41Bu);
        for (int i = 0; i < 32; ++i)
        {
            const double x = (i + 0.5) / 32.0, s = std::sin (kTwoPi * x);
            double y = 0.0;
            switch (frame)
            {
                case 0:  y = s; break;
                case 1:  y = 2.0 * std::sin (kPi * x) - 1.0; break;
                case 2:  y = 2.0 * x - 1.0; break;
                case 3:  y = x < 0.25 ? 1.0 : -1.0; break;
                case 4:  y = std::sin (2.0 * kTwoPi * x) * (x < 0.5 ? 1.0 : 0.4); break;
                case 5:  y = 0.6 * s + 0.4 * std::sin (2.0 * kTwoPi * x); break;
                case 6:  y = std::floor (x * 4.0) / 1.5 - 1.0; break;
                default: y = 2.0 * rng.uni() - 1.0; break;
            }
            v[(size_t) i] = std::round ((0.5 + 0.5 * std::clamp (y, -1.0, 1.0)) * 15.0) / 7.5 - 1.0;
        }
        sp.fromFunction ([&v] (double p) { return v[(size_t) std::min ((int) (p * 32.0), 31)]; });
    } },

    // ================= made for the 500-sound plan (docs/design-new-material.md) =================
    // new ones go on the end, so no table moves in the list

    { "Rubber", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a stretched, bending wave, for squeaks and bounces: a firm fundamental under a loud second
        // partial whose ratio slides from 1:2 to 1:2.4 along the table, as rubber pulled tighter,
        // with fainter partials above it stretched the same way (the k-th at k to the power 1 + s,
        // s growing so the second lands on 2.4), the fourth a little louder. One cycle cannot hold
        // a partial between harmonics, so each bent partial is a sine at its ratio under a window
        // that closes at the cycle's ends: the wave never jumps, and each partial spreads over the
        // harmonics around it, its peak moving up as the rubber stretches. A soft, lopsided curve
        // thickens the whole with a little grain
        const double s = std::log2 (1.0 + 0.2 * t);
        sp.fromFunction ([s] (double p)
        {
            const double w = std::pow (std::sin (kPi * p), 2.0);
            double v = std::sin (kTwoPi * p);
            for (int k = 2; k <= 24; ++k)
            {
                const double amp = k == 2 ? 2.5 : (k == 4 ? 1.0 : 0.15 / std::sqrt ((double) k));
                v += amp * w * std::sin (kTwoPi * std::pow ((double) k, 1.0 + s) * p + 0.7 * k);
            }
            return std::tanh (0.5 * v + 0.2) - std::tanh (0.2);
        });
    { "Just Stack", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a just chord on one key: the played note and its octave as a firm root underneath, then two
        // octaves up the chord in whole-number ratios (harmonics 4, 5, 6 and 7: the root, 5:4, 3:2 and
        // 7:4), each a soft tone with partials of its own. Along the table 9:8 comes in and then 11:8,
        // an octave higher (harmonics 9 and 11), and the chord's partials brighten a little. Every
        // harmonic has a phase of its own, so the tones that share a partial add up rather than cancel
        // and the cycle stays round
        std::array<double, 97> amp {};
        amp[1] = 1.0;
        amp[2] = 0.55;                                                    // (no third harmonic: the fifth is the chord's)
        const double tilt = 2.2 - 0.7 * t;                                // each tone's partials fall as 1 / k^tilt
        const auto tone = [&amp, tilt] (int n, double a)
        {
            for (int k = 1; n * k < (int) amp.size(); ++k)
                amp[(size_t) (n * k)] += a * std::pow ((double) k, -tilt);
        };
        tone (4, 0.50);
        tone (5, 0.42);
        tone (6, 0.40);
        tone (7, 0.36);
        tone (9, 0.36 * smooth01 ((t - 0.1) / 0.45));
        tone (11, 0.28 * smooth01 ((t - 0.5) / 0.45));
        for (int h = 1; h < (int) amp.size(); ++h)
            if (amp[(size_t) h] > 0.0)
                sp.polar (h, amp[(size_t) h], kPi * (double) (h * h) / 12.0);
    } },
    // ==================== made after docs/presets-500-plan.md (docs/design-new-material.md) ======
    { "Fuzz Stack", "Analog", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // A saw leaning into a square, with a saw an octave up stacked on it, driven into a hard
        // clipper that grips ten times harder along the table: from a warm, lightly clipped edge to a
        // dense, flat-topped wall. A clean sine at the root and its octave, added after the clipper,
        // keep the low end round at any drive; the clipped partials are lifted towards the middle
        // and fall away steeply above the 26th, as through a speaker, so the fuzz is thick, not fizzy.
        const double lean = smooth01 (1.4 * t), drive = 1.3 * std::pow (10.0, t);
        sp.fromFunction ([lean, drive] (double p)
        {
            const double saw = 2.0 * frac (p + 0.5) - 1.0, square = frac (p) < 0.5 ? 1.0 : -1.0, octave = 2.0 * frac (2.0 * p + 0.5) - 1.0;
            const double x = drive * ((1.0 - lean) * saw + 0.8 * lean * square + 0.5 * octave);
            return std::clamp (x, -1.0, 1.0) + 0.6 * std::sin (kTwoPi * p) + 0.6 * std::sin (2.0 * kTwoPi * p);
        });
        sp.shape ([] (int h) { return (h < 3 ? 1.0 : std::pow (h / 3.0, 0.7)) / std::sqrt (1.0 + std::pow (h / 26.0, 12.0)); });
    }, true },
    // ====================== made for the 500-sound plan (docs/design-new-material.md) ======================
    // New tables go on the end, so no table moves in the list.
    { "Periodic Noise", "Digital", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // One cycle of seeded noise, played over and over: a buzz with the grain of noise in it, as
        // a sound chip's short noise loop makes it. The noise is low-passed, its corner rising from
        // the 5th harmonic to the 300th along the table, and it grows from under the root to well
        // over it, so the frames run from a pitched buzz to a hiss. The root and its octave stay
        // under every frame (the hiss end keeps them about 10 dB under the noise), so a sound built
        // on any frame still has a note and a body. The noise is the same in every frame, only
        // filtered and louder, so a sweep along the table never cancels itself.
        static const auto noise = []
        {
            std::vector<double> v (2 * (size_t) (H + 1), 0.0);          // magnitudes, then phases
            Rng rng (0x9E71C0u);
            for (int h = 1; h <= H; ++h)
            {
                // a complex Gaussian's magnitude (Rayleigh): what one cycle of white noise holds
                const double u = std::max (1.0e-9, (double) rng.uni());
                v[(size_t) h] = std::sqrt (-2.0 * std::log (u));
                v[(size_t) (H + 1 + h)] = rng.uni() * kTwoPi;
            }
            return v;
        }();
        const double corner = 5.0 * std::pow (60.0, t);
        const double share = 0.4 + 2.8 * t * t;
        const double scale = share / std::sqrt (1.2 * corner);        // the noise's power, whatever its width
        sp.sine (1, 1.0);
        sp.sine (2, 0.5);
        for (int h = 2; h <= H; ++h)
        {
            const double x = h / corner;
            sp.polar (h, scale * noise[(size_t) h] / std::sqrt (1.0 + x * x * x * x), noise[(size_t) (H + 1 + h)]);
        }
    { "Soft 4-bit", "Chip", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // A sine that turns into a triangle and then a rounded pulse (a sine driven into soft
        // clipping, leaning narrower at the end) along the table, reduced to the 16 levels of a 4-bit
        // wave channel on the upper frames only: the first frame stays smooth, and the steps come in
        // over the first third. Every shape here has slopes, so the steps are heard on all of them.
        // Under the steps a smooth fundamental and second harmonic keep the body, and the top rolls
        // off gently, so the stepping reads as grain over a full tone, not a bare, buzzing chip wave.
        const double toTri = smooth01 (t / 0.4), toPulse = smooth01 ((t - 0.4) / 0.45);
        const double lean = 0.3 * smooth01 ((t - 0.7) / 0.3);                  // the pulse narrows a little at the end
        const double steps = smooth01 ((t - 0.02) / 0.33);                     // none on the first frame, all by a third
        sp.fromFunction ([=] (double p)
        {
            const double sine = std::sin (kTwoPi * p);
            const double q = frac (p + 0.25);
            const double tri = q < 0.5 ? 4.0 * q - 1.0 : 3.0 - 4.0 * q;         // in phase with the sine
            const double pulse = std::tanh (2.0 * (sine + lean)) / std::tanh (2.0 * (1.0 + lean));
            const double shape = mix (mix (sine, tri, toTri), pulse, toPulse);
            const double four = std::round ((0.5 + 0.5 * std::clamp (shape, -1.0, 1.0)) * 15.0) / 7.5 - 1.0;
            const double body = sine + 0.42 * std::sin (2.0 * kTwoPi * p + 0.6);
            return 0.74 * mix (shape, four, steps) + 0.34 * body;
        });
        sp.shape ([] (int h) { return 1.0 / std::sqrt (1.0 + std::pow (h / 48.0, 4.0)); });
    { "Jawari Buzz", "Spectral", 64, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // A held note on a wide, curved bridge that the vibrating wire grazes once a cycle (a
        // jawari): the grazing knocks the upper partials up into a bright, buzzing band. Along the
        // table the band blooms, from a nearly plain, warm tone to a full buzz whose centre climbs
        // from the 8th harmonic to about the 20th, with notches from the point of contact moving
        // through it. A stiff wire's partials run a little sharp of the harmonics, more the higher
        // they go (B n^2); one cycle cannot hold them there, so each one is shared between the two
        // harmonics it falls between, which leaves the band uneven, and their phases run as a
        // stiff wire's do, so the slap spreads into a short chirp instead of a click. The root and
        // its octave stay full under all of it, the 3rd to 6th harmonics stay low so that the buzz
        // stands apart from the body, and the top falls away above the 26th harmonic, so the buzz
        // sits at 1-3 kHz on a middle note and does not fizz.
        static const auto jitter = []
        {
            std::array<double, 97> v {};
            Rng rng (0x7A4A11u);
            for (auto& x : v) x = 0.72 + 0.56 * rng.uni();
            return v;
        }();
        const double bloom = 0.12 + 0.88 * smooth01 (1.15 * t);
        const double centre = 8.0 * std::pow (2.0, 1.3 * t);
        const double contact = 1.0 / (7.3 + 3.1 * t);
        const double stiffness = 0.00025 + 0.0005 * t;
        sp.sine (1, 1.0);
        sp.sine (2, -0.8);
        sp.sine (3, 0.1);
        for (int n = 3; n <= 96; ++n)
        {
            const double band = gauss (std::log2 (n / centre) / 0.6);
            const double notch = 0.3 + 0.7 * std::abs (std::sin (kPi * n * contact));
            const double amp = std::pow ((double) n, -0.85) * (0.04 + 6.0 * bloom * band) * notch * jitter[(size_t) n]
                             * std::abs (lowpass2 (n / 26.0, 0.7));
            const double f = n * std::sqrt (1.0 + stiffness * n * n);
            const int low = (int) std::floor (f);
            const double share = f - low, phase = 0.9 * n + 0.018 * n * n;
            sp.polar (low, amp * (1.0 - share), phase);
            sp.polar (low + 1, amp * share, phase);
        }
    // ============================= made for the 500-sound plan ==============================
    // (docs/design-new-material.md), each just before the pack that first plays it. New ones go
    // on the end, so no table moves in the list.

    // A struck square plate over a soft body. A square plate held at its edges rings in modes (m, n)
    // at frequencies in the ratio m^2 + n^2, so with the cycle's own fundamental an octave under the
    // plate's lowest mode, (1, 1), every mode lands on a whole harmonic: 2, 5, 8, 10, 13, 17, 18,
    // 20, 25 ... an inharmonic ring that needs no detuning, under which harmonic 1 stays a plain
    // body. Along the table the strike moves from the plate's centre, which rings only the modes odd
    // both ways (round and hollow), out towards a corner, which rings them all, and the plate grows
    // brighter. Modes (m, n) and (n, m) ring at one frequency and are added; every mode has a phase
    // of its own, so the cycle has no single spike in it. The lowest mode never falls under about
    // two thirds of the body, wherever the plate is struck: the table keeps its first two harmonics.
    { "Plate Modes", "Spectral", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        sp.sine (1, 0.85);
        const double x = mix (0.5, 0.13, t), y = mix (0.5, 0.31, t);           // where the plate is struck
        const double fall = mix (1.35, 0.75, t);                                  // how fast the modes fall with frequency
        for (int m = 1; m <= 14; ++m)
            for (int n = m; n <= 14; ++n)
            {
                const int h = m * m + n * n;
                if (h > 160) continue;
                double a = std::sin (kPi * m * x) * std::sin (kPi * n * y);
                if (n != m) a += std::sin (kPi * n * x) * std::sin (kPi * m * y);
                a = std::abs (a) * std::pow (0.5 * h, -fall) * std::exp (-h / 120.0);
                if (h == 2) a = std::max (a, 0.55);
                sp.polar (h, a, 0.9 + 2.39996 * (m * 17 + n));
            }
    { "Undertones", "Vocal", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // the undertone series of a root: the root divided by 2, 3, 4, 6 and 8. One cycle cannot
        // hold a tone below its own pitch, so the cycle is 24 of the root's periods long: the root is
        // the 24th harmonic and its undertones fall on whole harmonics (1/2 on the 12th, 1/3 on the
        // 8th, 1/4 on the 6th, 1/6 on the 4th, 1/8 on the 3rd). The deepest two, 1/24 and 1/12, are
        // the key and its octave: a firm body, always there. The root sits on top, always there and
        // faint, a glint four and a half octaves up; along the table its undertones come in one by
        // one, 1/2 first and 1/8 last, so the stack fills from the top down. Every member is a pure
        // tone and the harmonics between them stay empty: dark and hollow
        sp.sine (1, 1.0);
        sp.sine (2, 0.5);
        sp.sine (24, 0.11);
        static const int member[5] = { 12, 8, 6, 4, 3 };                 // 1/2, 1/3, 1/4, 1/6, 1/8 of the root
        for (int k = 0; k < 5; ++k)
        {
            const double in = smooth01 (t * 5.0 - k * 0.9);
            sp.sine (member[k], alt (member[k]) * in * std::pow ((double) member[k], -0.75));
        }
    } },

    { "Tube Air", "Instrument", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int frame)
    {
        // a tube closed at one end: odd harmonics over a firm root, the 2nd kept for body, and breath
        // in the upper partials. The breath is a bed of every harmonic from about the 9th up, each at
        // a level and phase drawn afresh for every frame, peaking where a blown tube hisses, so that
        // a moving position makes it shift like air. Along the table the tube is blown harder: the
        // odd harmonics climb and the air grows
        sp.sine (1, 1.0);
        sp.sine (2, 0.28 + 0.06 * t);
        for (int h = 3; h <= 31; h += 2)
            sp.sine (h, alt (h) * std::pow ((double) h, -1.7 + 0.8 * t) * std::exp (-(double) h / (6.0 + 14.0 * t)));
        Rng rng (0x7ABEu + (uint32_t) frame * 7919u);
        const double air = 0.05 + 0.09 * t;
        for (int h = 9; h <= 90; ++h)
        {
            const double shape = std::exp (-0.5 * std::pow (std::log2 (h / 22.0) / 0.9, 2.0));     // peaks near the 22nd
            const double a = air * shape * (0.35 + 0.65 * rng.uni()) / std::sqrt ((double) h / 9.0);
            sp.polar (h, a, kTwoPi * rng.uni());
        }
    // ===================== made after the 500-sound plan (docs/design-new-material.md) ==========
    { "Gloss Saw", "Analog", 48, Normalize::Loudness, [] (Spectrum& sp, double t, int)
    {
        // a saw with a glossy top, bright without fizz: the top softened (a gentle slope from the
        // 12th harmonic, opening to the 24th along the table) and lifted in alternating bands an
        // octave wide, peaked on the root's octaves (the 4th, 8th, 16th ... harmonics) and dipped
        // between them, the peaks moving a tenth of an octave up along the table. The root and its
        // octave are left whole, for body.
        const double hc = 12.0 * std::pow (2.0, t), depth = 0.8 + 0.15 * t, shift = 0.1 * t;
        addSaw (sp, 1.0);
        sp.shape ([hc, depth, shift] (int h)
        {
            const double soft = 1.0 / std::sqrt (1.0 + (h / hc) * (h / hc));
            return h < 3 ? soft : soft * (1.0 + depth * std::cos (kTwoPi * (std::log2 ((double) h) - shift)));
        });
    } },
};

constexpr int kNumDefs = (int) (sizeof (defs) / sizeof (defs[0]));

const std::vector<FactoryTableInfo>& infoList()
{
    static const std::vector<FactoryTableInfo> list = []
    {
        std::vector<FactoryTableInfo> v;
        for (const auto& d : defs) v.push_back ({ d.name, d.category, d.frames });
        return v;
    }();
    return list;
}
} // namespace

// ---------------------------------------------------------------------------------------------
int numFactoryTables() noexcept { return kNumDefs; }

const FactoryTableInfo& factoryTableInfo (int index) noexcept
{
    return infoList()[(size_t) clampi (index, 0, kNumDefs - 1)];
}

int findFactoryTable (const std::string& name) noexcept
{
    for (int i = 0; i < kNumDefs; ++i)
        if (name == defs[i].name)
            return i;
    return -1;
}

namespace
{
    void renderFrame (const Def& d, Spectrum& sp, int f, float* out)
    {
        sp.clear();
        const double t = d.frames > 1 ? (double) f / (d.frames - 1) : 0.0;
        d.gen (sp, t, f);
        if (d.align)
            for (int h = 1; h <= H; ++h)
            {
                sp.s[(size_t) h] = alt (h) * sp.magnitude (h);
                sp.c[(size_t) h] = 0.0;
            }
        sp.render (out);
    }
}

std::shared_ptr<Wavetable> buildFactoryTable (int index)
{
    const auto& d = defs[clampi (index, 0, kNumDefs - 1)];
    std::vector<float> frames ((size_t) d.frames * Wavetable::kFrameSize);
    auto sp = std::make_unique<Spectrum>();

    for (int f = 0; f < d.frames; ++f)
        renderFrame (d, *sp, f, frames.data() + (size_t) f * Wavetable::kFrameSize);

    return Wavetable::fromFrames (d.name, frames.data(), d.frames, d.norm);
}

bool renderFactoryFrame (int index, int frame, float* out)
{
    if (index < 0 || index >= kNumDefs || out == nullptr)
        return false;
    const auto& d = defs[index];
    auto sp = std::make_unique<Spectrum>();
    renderFrame (d, *sp, clampi (frame, 0, std::min (d.frames, Wavetable::kMaxFrames) - 1), out);

    // as Wavetable::fromFrames leaves it, but for the level
    double mean = 0.0;
    for (int n = 0; n < Wavetable::kFrameSize; ++n) mean += out[n];
    mean /= Wavetable::kFrameSize;
    for (int n = 0; n < Wavetable::kFrameSize; ++n)
    {
        out[n] = (float) (out[n] - mean);
        if (! std::isfinite (out[n])) out[n] = 0.0f;
    }
    return true;
}

} // namespace cno
