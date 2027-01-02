// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "BankQuality.h"

#include "Engine/Fft.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <map>
#include <tuple>

namespace cnoidal::quality
{

namespace
{
    using namespace cno;

    constexpr double kRate = assist::Player::kRate;
    constexpr int kBlock = assist::Player::kBlock;

    int blocksFor (double seconds) { return (int) (seconds * kRate / kBlock); }

    juce::File sourceFile (const juce::String& path) { return juce::File (CNOIDAL_SOURCE_DIR).getChildFile (path); }

    double dB (double power) { return 10.0 * std::log10 (juce::jmax (power, 1.0e-30)); }

    double percentile (std::vector<double> v, double p)
    {
        if (v.empty()) return 0.0;
        std::sort (v.begin(), v.end());
        const double at = p * (double) (v.size() - 1);
        const size_t i = (size_t) at;
        return i + 1 < v.size() ? v[i] + (at - (double) i) * (v[i + 1] - v[i]) : v.back();
    }

    juce::String num (double v, int places) { return juce::String (v, places); }

    // Heard24's bands: 24 from 40 Hz to 16 kHz, each a 24th of that range on a log scale.
    constexpr int kBands = 24;
    int bandOf (double hz) { return juce::jlimit (0, kBands - 1, (int) (std::log2 (hz / 40.0) / std::log2 (400.0) * kBands)); }
    double bandCentre (int b) { return 40.0 * std::pow (400.0, (b + 0.5) / kBands); }

    bool sustains (const juce::String& c)
    {
        return c == "Pad" || c == "Strings" || c == "Texture" || c == "Vocal" || c == "Brass" || c == "Arp" || c == "Sequence" || c == "FX"
            || c == "Cinematic";
    }

    int rootFor (const juce::String& c)
    {
        return c == "Bass" || c == "Drums" ? 36 : (c == "Lead" || c == "Bells" || c == "Pluck" ? 60 : 48);
    }

    // The pitch at `start` (a slice of 4096, both channels summed), in semitones as a MIDI note, from
    // the strongest repeat of its autocorrelation as measureNote finds it; NaN when there is no
    // clear one (clarity under 0.7).
    double pitchAt (const std::vector<float>& l, const std::vector<float>& r, size_t start)
    {
        constexpr int M = 4096;
        if (start + (size_t) M > l.size()) return std::nan ("");
        std::vector<std::complex<double>> acf ((size_t) M * 2);
        for (int k = 0; k < M; ++k) acf[(size_t) k] = 0.5 * (l[start + (size_t) k] + r[start + (size_t) k]);
        cno::fft (acf.data(), M * 2, false);
        for (auto& v : acf) v = std::norm (v);
        cno::fft (acf.data(), M * 2, true);
        const auto at = [&acf] (int k) { return acf[(size_t) k].real() / (1.0 - (double) k / M); };
        const int minLag = (int) (kRate / 2000.0), maxLag = (int) (kRate / 30.0);
        int lag = minLag;
        while (lag < maxLag && acf[(size_t) lag].real() > 0.0) ++lag;
        double best = 0.0;
        for (int k = lag; k < maxLag; ++k) best = juce::jmax (best, at (k));
        if (acf[0].real() <= 0.0 || best / acf[0].real() < 0.7) return std::nan ("");
        for (int k = lag + 1; k < maxLag - 1; ++k)
            if (at (k) >= 0.92 * best && at (k) >= at (k - 1) && at (k) >= at (k + 1))
            {
                const double y0 = at (k - 1), y1 = at (k), y2 = at (k + 1);
                const double shift = (y0 - 2.0 * y1 + y2) != 0.0 ? 0.5 * (y0 - y2) / (y0 - 2.0 * y1 + y2) : 0.0;
                return 12.0 * std::log2 (kRate / ((double) k + shift) / 440.0) + 69.0;
            }
        return std::nan ("");
    }

    // A slice's levels in sixth-octave bands from 40 Hz to 16 kHz (52 of them), in dB, both channels.
    constexpr int kFineBands = 52;
    void fineBandsAt (const std::vector<float>& l, const std::vector<float>& r, size_t start, double out[kFineBands])
    {
        constexpr int N = 4096;
        std::vector<std::complex<double>> fl ((size_t) N), fr ((size_t) N);
        for (int k = 0; k < N; ++k)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * k / N);
            fl[(size_t) k] = l[start + (size_t) k] * w;
            fr[(size_t) k] = r[start + (size_t) k] * w;
        }
        cno::fft (fl.data(), N, false);
        cno::fft (fr.data(), N, false);
        double power[kFineBands] {};
        for (int k = 1; k < N / 2; ++k)
        {
            const double hz = (double) k * kRate / N;
            if (hz >= 40.0 && hz < 16000.0)
                power[juce::jlimit (0, kFineBands - 1, (int) (std::log2 (hz / 40.0) * 6.0))] += std::norm (fl[(size_t) k]) + std::norm (fr[(size_t) k]);
        }
        for (int b = 0; b < kFineBands; ++b) out[b] = dB (power[b]);
    }
}

// =============================================================================================
juce::File prePlanFile() { return sourceFile ("Tests/reference/pre-plan-sounds.txt"); }

const std::set<juce::String>& prePlanNames()
{
    static const std::set<juce::String> names = []
    {
        std::set<juce::String> n;
        for (const auto& line : juce::StringArray::fromLines (prePlanFile().loadFileAsString()))
        {
            const juce::String t = line.trim();
            if (t.isEmpty() || t.startsWithChar ('#')) continue;
            n.insert (t.contains (" / ") ? t.fromFirstOccurrenceOf (" / ", false, false).trim() : t);
        }
        return n;
    }();
    return names;
}

bool predatesPlan (const juce::String& name) { return prePlanNames().count (name) > 0; }

namespace
{
    using Allowances = std::map<std::pair<juce::String, juce::String>, juce::String>;

    void addAllowance (Allowances& a, const juce::String& line)
    {
        const juce::String t = line.trim();
        if (t.isEmpty() || t.startsWithChar ('#') || ! t.contains (": ")) return;
        const juce::String who = t.upToFirstOccurrenceOf (": ", false, false).trim(), rest = t.fromFirstOccurrenceOf (": ", false, false);
        a[{ who, rest.upToFirstOccurrenceOf (":", false, false).trim().toLowerCase() }] = rest.fromFirstOccurrenceOf (":", false, false).trim();
    }

    Allowances& allowances()
    {
        static Allowances allowed = []
        {
            Allowances a;
            for (const auto& line : juce::StringArray::fromLines (sourceFile ("Tests/reference/new-sound-allowances.txt").loadFileAsString()))
                addAllowance (a, line);
            return a;
        }();
        return allowed;
    }
}

juce::String allowance (const juce::String& name, const juce::String& check)
{
    const auto& allowed = allowances();
    const auto it = allowed.find ({ name, check });
    return it == allowed.end() ? juce::String() : (it->second.isNotEmpty() ? it->second : juce::String ("allowed"));
}

void allowForTests (const juce::String& line) { addAllowance (allowances(), line); }

// =============================================================================================
SolidLimits solidLimits (const juce::String& c)
{
    if (c == "Pad" || c == "Vocal" || c == "Strings" || c == "Brass") return { true, 0.060, 1.5, true };
    if (c == "Chords" || c == "Lead" || c == "Arp" || c == "Sequence" || c == "Keys") return { true, 0.020, 1.5, false };
    if (c == "Pluck")   return { true, 0.010, 1.2, false };
    if (c == "Bells")   return { true, 0.010, 2.5, false };
    if (c == "Bass")    return { true, 0.010, 0.8, false };
    if (c == "Texture") return { true, 0.150, 2.5, true };
    return {};                                          // Drums, FX, Cinematic: a riser or a tail is the gesture
}

bool categoryHasRow (const juce::String& c)
{
    return solidLimits (c).applies || c == "Drums" || c == "FX" || c == "Cinematic";
}

juce::String judgedAs (const juce::String& name, const juce::String& category)
{
    if (category != "Templates")
        return category;
    const juce::String role = allowance (name, "role");
    return role.isEmpty() || role == "allowed" ? category : role;
}

juce::StringArray solidMisses (const juce::String& category, const assist::Measured& m)
{
    juce::StringArray out;
    if (! categoryHasRow (category))
    {
        out.add ("solid: the category " + category + " has no row of limits, so nothing would hold it"
                 + (category == "Templates" ? juce::String ("; name the template's role in Tests/reference/new-sound-allowances.txt (\"<name>: role: Bass\")")
                                            : juce::String()));
        return out;
    }
    const SolidLimits limit = solidLimits (category);
    if (! limit.applies)
        return out;
    if (! m.finite)
        out.add ("solid: plays something that is not a number");
    // (measureNote finds the speaking moment on a 5 ms grid, so a limit is met on the grid point itself)
    if (m.speak > limit.speak + 1.0e-6)
        out.add ("speaks: takes " + num (m.speak * 1000.0, 0) + " ms to reach half its loudest, more than " + num (limit.speak * 1000.0, 0) + " ms");
    if (m.tail > limit.stop + 1.0e-6)
        out.add ("stops: rings " + num (m.tail, 2) + " s after the key is let go, more than " + num (limit.stop, 1) + " s");
    if (limit.holds && m.fade < -6.0)
        out.add ("holds: falls " + num (-m.fade, 1) + " dB while the key is down, more than 6 dB");
    return out;
}

// =============================================================================================
LongNote playLongNote (assist::Player& player, const juce::String& category, bool twice)
{
    constexpr double kHeld = 4.0, kAfter = 1.0;
    LongNote h;
    h.hold = sustains (category) ? 4.0 : 1.0;
    const int root = rootFor (category);

    std::vector<float> l, r;
    player.reset();
    player.run (8);
    player.noteOn (root, 0.8f);
    player.run (blocksFor (kHeld), &l, &r);
    player.noteOff (root);
    const size_t held = l.size();
    player.run (blocksFor (kAfter), &l, &r);
    h.finite = assist::measure (l, r).finite;
    for (auto* channel : { &l, &r })
        for (auto& x : *channel)
            if (! std::isfinite (x)) x = 0.0f;

    // ---- frames of 4096 (85 ms), every 2048, over the held note
    constexpr int N = 4096, hop = N / 2;
    struct Frame
    {
        double start = 0.0, power = 0.0;
        double band[kBands] {};
        double weighted = 0.0, total = 0.0;                 // for the spectral centre, as measureNote weighs it
        double lowMid = 0.0, lowSide = 0.0, low = 0.0;      // below 200 Hz
        double ll = 0.0, rr = 0.0, lr = 0.0, mm = 0.0;      // the hop's own samples, unwindowed
    };
    std::vector<Frame> frames;
    std::vector<std::complex<double>> fl ((size_t) N), fr ((size_t) N);
    for (size_t start = 0; start + (size_t) N <= held; start += (size_t) hop)
    {
        Frame f;
        f.start = (double) start / kRate;
        for (int k = 0; k < N; ++k)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * k / N);
            fl[(size_t) k] = l[start + (size_t) k] * w;
            fr[(size_t) k] = r[start + (size_t) k] * w;
        }
        cno::fft (fl.data(), N, false);
        cno::fft (fr.data(), N, false);
        double top = 0.0;
        for (int k = 1; k < N / 2; ++k) top = juce::jmax (top, std::abs (0.5 * (fl[(size_t) k] + fr[(size_t) k])));
        for (int k = 1; k < N / 2; ++k)
        {
            const double hz = (double) k * kRate / N;
            const auto mid = 0.5 * (fl[(size_t) k] + fr[(size_t) k]), side = 0.5 * (fl[(size_t) k] - fr[(size_t) k]);
            const double p = std::norm (fl[(size_t) k]) + std::norm (fr[(size_t) k]);
            f.power += p;
            if (hz >= 40.0 && hz < 16000.0) f.band[bandOf (hz)] += p;
            if (hz >= 20.0 && hz < 200.0) { f.lowMid += std::norm (mid); f.lowSide += std::norm (side); f.low += p; }
            const double m = std::abs (mid);
            if (m >= 0.001 * top) { f.weighted += m * hz; f.total += m; }
        }
        for (size_t k = start; k < start + (size_t) hop; ++k)
        {
            f.ll += (double) l[k] * l[k]; f.rr += (double) r[k] * r[k]; f.lr += (double) l[k] * r[k];
            f.mm += 0.25 * ((double) l[k] + r[k]) * ((double) l[k] + r[k]);
        }
        frames.push_back (f);
    }
    double loudest = 0.0;
    for (const auto& f : frames) loudest = juce::jmax (loudest, f.power);
    const auto loud = [loudest] (const Frame& f) { return loudest > 0.0 && f.power >= 1.0e-3 * loudest; };

    // ---- body, fizz, mono, width
    double band[kBands] {}, ll = 0.0, rr = 0.0, lr = 0.0, mm = 0.0, lowMid = 0.0, lowSide = 0.0, low = 0.0, all = 0.0;
    std::vector<double> balances;
    for (const auto& f : frames)
        if (loud (f))
        {
            for (int b = 0; b < kBands; ++b) band[b] += f.band[b];
            ll += f.ll; rr += f.rr; lr += f.lr; mm += f.mm;
            lowMid += f.lowMid; lowSide += f.lowSide; low += f.low; all += f.power;
            balances.push_back (juce::jlimit (-24.0, 24.0, dB (f.ll + 1.0e-20) - dB (f.rr + 1.0e-20)));
        }
    double bandTotal = 0.0, bodyPower = 0.0, topBand = -300.0;
    for (int b = 0; b < kBands; ++b)
    {
        bandTotal += band[b];
        if (bandCentre (b) >= 100.0 && bandCentre (b) < 500.0) bodyPower += band[b];
        topBand = juce::jmax (topBand, dB (band[b]));
    }
    h.body = bandTotal > 0.0 ? dB (bodyPower) - dB (bandTotal) : -120.0;
    {
        double upper = 0.0, middle = 0.0;
        int nu = 0, nm = 0;
        for (int b = 0; b < kBands; ++b)
        {
            const double level = juce::jmax (dB (band[b]), topBand - 90.0), c = bandCentre (b);
            if (c >= 3000.0 && c < 8000.0) { upper += level; ++nu; }
            if (c >= 500.0 && c < 2000.0)  { middle += level; ++nm; }
        }
        h.fizz = bandTotal > 0.0 ? upper / nu - middle / nm : 0.0;
    }
    h.monoLoss = mm > 0.0 ? juce::jlimit (0.0, 60.0, dB (0.5 * (ll + rr)) - dB (mm)) : (ll + rr > 0.0 ? 60.0 : 0.0);
    h.lowSide = low >= 1.0e-3 * all && lowMid + lowSide > 0.0 ? juce::jlimit (-120.0, 40.0, dB (lowSide + 1.0e-30) - dB (lowMid + 1.0e-30)) : -120.0;
    h.width = ll > 0.0 && rr > 0.0 ? juce::jlimit (0.0, 2.0, 1.0 - lr / std::sqrt (ll * rr)) : 0.0;
    if (balances.size() > 2)
    {
        double mean = 0.0, sq = 0.0;
        for (double b : balances) mean += b;
        mean /= (double) balances.size();
        for (double b : balances) sq += (b - mean) * (b - mean);
        h.stereoMove = std::sqrt (sq / (double) balances.size());
    }

    // ---- the tone at the start and the end of the category's hold: the first half second against
    //      the last half second it sounds for. A note that dies sooner has no two half seconds
    //      apart: the two were then the same frames, and every short sound "stayed put", whatever
    //      its tone did. The frames it sounds in are cut in two instead, the first half against
    //      the second.
    {
        const double frameSeconds = (double) N / kRate;
        std::vector<const Frame*> sounding;                 // loud, and wholly inside the hold
        for (const auto& f : frames)
            if (loud (f) && f.start + frameSeconds <= h.hold + 1.0e-9) sounding.push_back (&f);
        h.soundingFrames = (int) sounding.size();
        const auto centreOf = [&sounding] (size_t from, size_t to)
        {
            double w = 0.0, t = 0.0;
            for (size_t i = from; i < to; ++i) { w += sounding[i]->weighted; t += sounding[i]->total; }
            return t > 0.0 ? w / t : 0.0;
        };
        if (! sounding.empty())
        {
            const double end = sounding.back()->start + frameSeconds;
            size_t first = 0, last = sounding.size();       // the start is the frames before `first`, the end those from `last`
            while (first < sounding.size() && sounding[first]->start + frameSeconds <= 0.5 + 1.0e-9) ++first;
            while (last > 0 && sounding[last - 1]->start >= juce::jmax (0.0, end - 0.5) - 1.0e-9) --last;
            if (last < first)                               // the two share frames: cut in two
            {
                first = juce::jmax ((size_t) 1, sounding.size() / 2);    // (one frame alone is both its start and its end)
                last = sounding.size() - first;
            }
            h.centreStart = centreOf (0, first);
            h.centreEnd = centreOf (last, sounding.size());
        }
        h.centreMove = h.centreStart > 0.0 && h.centreEnd > 0.0 ? std::abs (std::log2 (h.centreEnd / h.centreStart)) : 0.0;
    }

    // ---- how much the shape of the spectrum changes every quarter second
    {
        const int stride = juce::jmax (1, juce::roundToInt (0.25 * kRate / hop));
        std::vector<double> changes;
        const auto shape = [] (const Frame& f, double out[kBands])
        {
            double top = -300.0;
            for (int b = 0; b < kBands; ++b) top = juce::jmax (top, dB (f.band[b]));
            for (int b = 0; b < kBands; ++b) out[b] = juce::jmax (dB (f.band[b]) - top, -60.0);
        };
        for (size_t i = 0; i + (size_t) stride < frames.size(); ++i)
            if (loud (frames[i]) && loud (frames[i + (size_t) stride]))
            {
                double a[kBands], b[kBands], sum = 0.0;
                int counted = 0;
                shape (frames[i], a);
                shape (frames[i + (size_t) stride], b);
                for (int k = 0; k < kBands; ++k)
                    if (a[k] > -40.0 || b[k] > -40.0) { sum += (a[k] - b[k]) * (a[k] - b[k]); ++counted; }
                if (counted > 0) changes.push_back (std::sqrt (sum / counted));
            }
        double mean = 0.0;
        for (double c : changes) mean += c;
        h.flux = changes.empty() ? 0.0 : mean / (double) changes.size();
    }

    // ---- pitch, every 0.17 s from a quarter second in
    {
        constexpr int M = 4096;
        std::vector<std::complex<double>> acf ((size_t) M * 2);
        std::vector<double> pitches;
        for (size_t f = 0; f < frames.size(); f += 2)
        {
            const size_t start = (size_t) (frames[f].start * kRate + 0.5);
            if (! loud (frames[f]) || frames[f].start < 0.25 || start + (size_t) M > held) continue;
            for (int k = 0; k < M; ++k) acf[(size_t) k] = 0.5 * (l[start + (size_t) k] + r[start + (size_t) k]);
            std::fill (acf.begin() + M, acf.end(), std::complex<double> {});
            cno::fft (acf.data(), M * 2, false);
            for (auto& v : acf) v = std::norm (v);
            cno::fft (acf.data(), M * 2, true);
            const auto at = [&acf] (int k) { return acf[(size_t) k].real() / (1.0 - (double) k / M); };
            const int minLag = (int) (kRate / 2000.0), maxLag = (int) (kRate / 30.0);
            int lag = minLag;
            while (lag < maxLag && acf[(size_t) lag].real() > 0.0) ++lag;
            double best = 0.0;
            for (int k = lag; k < maxLag; ++k) best = juce::jmax (best, at (k));
            for (int k = lag + 1; k < maxLag - 1; ++k)
                if (at (k) >= 0.92 * best && at (k) >= at (k - 1) && at (k) >= at (k + 1))
                {
                    if (acf[0].real() > 0.0 && best / acf[0].real() >= 0.7)
                    {
                        const double y0 = at (k - 1), y1 = at (k), y2 = at (k + 1);
                        const double shift = (y0 - 2.0 * y1 + y2) != 0.0 ? 0.5 * (y0 - y2) / (y0 - 2.0 * y1 + y2) : 0.0;
                        pitches.push_back (12.0 * std::log2 (kRate / ((double) k + shift) / 440.0) + 69.0);
                    }
                    break;
                }
        }
        h.pitchMove = pitches.size() >= 5 ? percentile (pitches, 0.9) - percentile (pitches, 0.1) : 0.0;
    }

    // ---- rhythm: the level in 10 ms steps, less its one-second average, against itself later
    {
        const size_t step = (size_t) (0.010 * kRate);
        std::vector<double> env;
        for (size_t k = (size_t) (0.25 * kRate); k + step <= held; k += step)
        {
            double sum = 0.0;
            for (size_t j = k; j < k + step; ++j) sum += 0.5 * ((double) l[j] * l[j] + (double) r[j] * r[j]);
            env.push_back (dB (sum / (double) step));
        }
        double top = -300.0;
        for (double e : env) top = juce::jmax (top, e);
        for (auto& e : env) e = juce::jmax (e, top - 60.0);
        std::vector<double> x (env.size());
        for (size_t i = 0; i < env.size(); ++i)
        {
            const size_t a = i >= 50 ? i - 50 : 0, b = juce::jmin (env.size(), i + 51);
            double mean = 0.0;
            for (size_t j = a; j < b; ++j) mean += env[j];
            x[i] = env[i] - mean / (double) (b - a);
        }
        double spread = 0.0;
        for (double v : x) spread += v * v;
        spread = x.empty() ? 0.0 : std::sqrt (spread / (double) x.size());
        if (spread >= 0.5)
        {
            const auto corr = [&x] (size_t lag)
            {
                double xy = 0.0, xx = 0.0, yy = 0.0;
                for (size_t i = 0; i + lag < x.size(); ++i) { xy += x[i] * x[i + lag]; xx += x[i] * x[i]; yy += x[i + lag] * x[i + lag]; }
                return xx > 0.0 && yy > 0.0 ? xy / std::sqrt (xx * yy) : 0.0;
            };
            double previous = corr (7), now = corr (8);
            for (size_t lag = 8; lag <= 100 && lag + 1 < x.size(); ++lag)
            {
                const double next = corr (lag + 1);
                if (now >= previous && now >= next) h.rhythm = juce::jmax (h.rhythm, now);
                previous = now;
                now = next;
            }
        }
    }

    // ---- two more takes of the same note, each once the last has died away, without a reset
    if (twice)
    {
        double peak = 0.0;
        const size_t block = (size_t) (0.05 * kRate);
        for (size_t k = 0; k + block <= held; k += block)
        {
            double sum = 0.0;
            for (size_t j = k; j < k + block; ++j) sum += (double) l[j] * l[j] + (double) r[j] * r[j];
            peak = juce::jmax (peak, sum / (double) block);
        }
        // the slices of the first take that are loud enough to compare (within 30 dB of its loudest)
        constexpr int kSlice = 4096;
        const size_t length = juce::jmin (held, (size_t) blocksFor (h.hold) * (size_t) kBlock);
        double slicePeak = 0.0;
        std::vector<std::pair<size_t, double>> slices;
        for (size_t start = 0; start + (size_t) kSlice <= length; start += (size_t) kSlice / 2)
        {
            double sum = 0.0;
            for (size_t k = start; k < start + (size_t) kSlice; ++k) sum += (double) l[k] * l[k] + (double) r[k] * r[k];
            slices.push_back ({ start, sum });
            slicePeak = juce::jmax (slicePeak, sum);
        }

        for (int take = 2; take <= 3; ++take)
        {
            std::vector<float> wl, wr;
            for (int step = 0; step < 400 && peak > 0.0; ++step)             // up to 20 s, until 100 dB down
            {
                wl.clear(); wr.clear();
                player.run (blocksFor (0.05) + 1, &wl, &wr);
                double sum = 0.0;
                for (size_t j = 0; j < wl.size(); ++j) sum += (double) wl[j] * wl[j] + (double) wr[j] * wr[j];
                if (sum / (double) juce::jmax ((size_t) 1, wl.size()) < 1.0e-10 * peak) break;
            }
            std::vector<float> l2, r2;
            player.noteOn (root, 0.8f);
            player.run (blocksFor (h.hold), &l2, &r2);
            player.noteOff (root);
            player.run (blocksFor (0.2));
            for (auto* channel : { &l2, &r2 })
                for (auto& x : *channel)
                    if (! std::isfinite (x)) x = 0.0f;

            // What is heard, not the waveform: a note that only starts at another phase sounds the
            // same. The level in each sixth of an octave every 43 ms, and the pitch every 0.1 s.
            double spectral = 0.0;
            int compared = 0;
            for (const auto& [start, sum] : slices)
            {
                if (sum < 1.0e-3 * slicePeak || start + (size_t) kSlice > l2.size()) continue;
                double a[kFineBands], b[kFineBands], top = -300.0, diff = 0.0;
                fineBandsAt (l, r, start, a);
                fineBandsAt (l2, r2, start, b);
                for (int k = 0; k < kFineBands; ++k) top = juce::jmax (top, a[k]);
                int counted = 0;
                for (int k = 0; k < kFineBands; ++k)
                    if (a[k] > top - 40.0) { diff += std::abs (a[k] - juce::jmax (b[k], top - 60.0)); ++counted; }
                if (counted > 0) { spectral += diff / counted; ++compared; }
            }
            double cents = 0.0;
            int pitched = 0;
            for (size_t start = (size_t) (0.1 * kRate); start + (size_t) kSlice <= juce::jmin (length, l2.size()); start += (size_t) (0.1 * kRate))
            {
                const double p1 = pitchAt (l, r, start), p2 = pitchAt (l2, r2, start);
                if (std::isfinite (p1) && std::isfinite (p2) && std::abs (p1 - p2) < 1.0) { cents += 100.0 * std::abs (p1 - p2); ++pitched; }
            }
            h.twice = juce::jmax (h.twice, compared > 0 ? spectral / compared : 0.0);
            h.twiceCents = juce::jmax (h.twiceCents, pitched > 0 ? cents / pitched : 0.0);
        }
    }
    return h;
}

// =============================================================================================
Layers layersOf (const Patch& patch, const ParamValues& v)
{
    Layers layers;
    juce::StringArray has;
    const auto on = [&v] (int param) { return v[param] > 0.5f; };
    for (int o = 0; o < kNumOscs; ++o)
    {
        if (! on (oscParam (o, OscP::On)) || v[oscParam (o, OscP::Level)] <= 0.001f)
            continue;
        ++layers.sources;
        const int type = juce::roundToInt (v[oscParam (o, OscP::Type)]);
        const juce::String name = juce::String::charToString ((juce::juce_wchar) ('A' + o));
        if (type == OscType::Sample)   { layers.recorded = true; has.add ("osc " + name + " sample"); }
        else if (type == OscType::Granular) { layers.recorded = true; has.add ("osc " + name + " granular"); }
        else has.add ("osc " + name + " " + patch.osc[o].table.fromFirstOccurrenceOf (":", false, false));
        if (juce::roundToInt (v[oscParam (o, OscP::UniVoices)]) > 1) { layers.unison = true; has.add ("unison"); }
        if (juce::roundToInt (v[oscParam (o, OscP::XmodMode)]) != XmodMode::Off && v[oscParam (o, OscP::Xmod)] > 0.0f)
        {
            layers.saturation = true;                       // cross modulation adds partials of its own, as drive does
            has.add ("cross-mod");
        }
    }
    if (on (pid::SubOn) && v[pid::SubLevel] > 0.001f)     { ++layers.sources; has.add ("sub"); }
    if (on (pid::NoiseOn) && v[pid::NoiseLevel] > 0.001f) { ++layers.sources; has.add ("noise"); }
    if (on (pid::HyperOn) && v[pid::HyperMix] > 0.0f)     { layers.unison = true; has.add ("Hyper"); }
    if (on (pid::DistOn) && v[pid::DistDrive] > 0.0f && v[pid::DistMix] > 0.0f)
    {
        layers.saturation = true;
        const auto& types = paramInfo (pid::DistType).choices;
        const size_t type = (size_t) juce::jlimit (0, (int) types.size() - 1, juce::roundToInt (v[pid::DistType]));
        has.add ("distortion " + juce::String::fromUTF8 (types[type].c_str()));
    }
    if (on (pid::TapeOn) && v[pid::TapeSat] > 0.0f && v[pid::TapeMix] > 0.0f) { layers.saturation = true; has.add ("Tape"); }
    if (on (pid::RotOn) && v[pid::RotDrive] > 0.0f && v[pid::RotMix] > 0.0f)  { layers.saturation = true; has.add ("Rotary drive"); }
    for (int f = 0; f < kNumFilters; ++f)
        if (on (filterParam (f, FltP::On)) && v[filterParam (f, FltP::Drive)] >= 0.05f) { layers.saturation = true; has.add ("filter drive"); break; }
    if (on (pid::FxfOn) && v[pid::FxfDrive] >= 0.05f && v[pid::FxfMix] > 0.0f) { layers.saturation = true; has.add ("Filter effect drive"); }
    layers.text = has.joinIntoString (", ");
    return layers;
}

juce::String variationOf (const Patch& patch, const ParamValues& v)
{
    juce::StringArray why;
    const auto on = [&v] (int param) { return v[param] > 0.5f; };
    const auto used = [&patch] (int source)
    {
        for (int i = 0; i < patch.matrix.count; ++i)
            if ((patch.matrix.c[i].source == source || patch.matrix.c[i].via == source) && std::abs (patch.matrix.c[i].amount) > 0.0f)
                return true;
        return false;
    };
    if (used (ModSrc::Random)) why.add ("per-note random");
    for (int l = 0; l < kNumLfos; ++l)
        if (used (ModSrc::Lfo1 + l))
        {
            const int type = juce::roundToInt (v[lfoParam (l, LfoP::Type)]);
            if (type == LfoType::SampleHold || type == LfoType::SmoothRandom) why.addIfNotAlreadyThere ("random LFO");
            else if (juce::roundToInt (v[lfoParam (l, LfoP::Mode)]) == LfoMode::Free) why.addIfNotAlreadyThere ("free-running LFO");
        }
    for (int o = 0; o < kNumOscs; ++o)
        if (on (oscParam (o, OscP::On)))
        {
            const int type = juce::roundToInt (v[oscParam (o, OscP::Type)]);
            if (type == OscType::Granular) why.addIfNotAlreadyThere ("grains");
            else if (v[oscParam (o, OscP::PhaseRand)] > 0.0f) why.addIfNotAlreadyThere ("random start phase");
        }
    if (on (pid::NoiseOn) && v[pid::NoiseLevel] > 0.001f) why.add ("noise");
    if (on (pid::TapeOn) && (v[pid::TapeWow] > 0.0f || v[pid::TapeFlutter] > 0.0f)) why.add ("tape wow");
    for (int p : { pid::ChorusOn, pid::FlangerOn, pid::PhaserOn, pid::RotOn, pid::HyperOn })
        if (on (p)) { why.add ("free-running effect"); break; }
    return why.joinIntoString (", ");
}

// =============================================================================================
const Thresholds& thresholds()
{
    static const Thresholds t;
    return t;
}

bool polishApplies (const juce::String& category, const juce::String& check)
{
    if (check == "body")
        return category == "Pad" || category == "Chords" || category == "Bass" || category == "Vocal";
    if (check == "mono")
        return category != "FX" && category != "Cinematic";
    if (check == "fizz" && category == "Bells")     // a bell's bright partials are its sound
        return false;
    if (check == "twice" && category == "Bass")      // a sub hits the same way every time (the owner, 2026-12-31)
        return false;
    return category != "Drums" && category != "FX" && category != "Cinematic";
}

juce::StringArray polishMisses (const juce::String& category, const juce::String& name, const LongNote& h, const Layers& layers)
{
    juce::StringArray out;
    const Thresholds& t = thresholds();
    const auto miss = [&] (const char* check, const juce::String& what)
    {
        if (polishApplies (category, check) && allowance (name, check).isEmpty())
            out.add (juce::String (check) + ": " + what);
    };
    if (const double least = category == "Bass" ? t.bodyBass : t.body; h.body < least)
        miss ("body", "has " + num (h.body, 1) + " dB of its sound at 100-500 Hz, under " + num (least, 0) + " dB: thin");
    // (a note that sounds in one frame alone, a tick, has no start and end to tell apart)
    if (h.centreMove < t.moving && h.flux < t.movingFlux && h.soundingFrames != 1)
        miss ("moving", "its tone stays put: the centre goes from " + num (h.centreStart, 0) + " to " + num (h.centreEnd, 0)
                        + " Hz over the note, and the spectrum changes " + num (h.flux, 1) + " dB a quarter second");
    if (h.twice < t.twice && h.twiceCents < t.twiceCents)
        miss ("twice", "two takes of one note sound the same (their bands " + num (h.twice, 2) + " dB apart, their pitch "
                       + num (h.twiceCents, 2) + " cents): add per-voice drift or a per-note random");
    if (h.fizz > t.fizz)
        miss ("fizz", "its 3-8 kHz bands stand " + num (h.fizz, 1) + " dB above its 0.5-2 kHz bands");
    if (h.monoLoss > t.monoLoss)
        miss ("mono", "loses " + num (h.monoLoss, 1) + " dB in mono, more than " + num (t.monoLoss, 1) + " dB");
    if (h.lowSide > t.lowSide)
        miss ("mono", "is not mono below 200 Hz: its side is " + num (h.lowSide, 1) + " dB against its middle there");
    if (layers.bare())
        miss ("bare", "is one bare oscillator (" + layers.text + "), with no saturation, unison or second layer");
    return out;
}

Verdict judge (assist::Player& player, const Patch& patch, const ParamValues& values)
{
    Verdict v;
    const juce::String as = judgedAs (patch.name, patch.category);
    player.setParam (pid::Macro3, 0.0f);
    player.setParam (pid::Macro4, 0.0f);
    v.note = assist::measureNote (player, as, -1);
    v.held = playLongNote (player, as, true);
    v.layers = layersOf (patch, values);
    v.variation = variationOf (patch, values);
    v.solid = solidMisses (as, v.note);
    v.polish = polishMisses (as, patch.name, v.held, v.layers);
    return v;
}

} // namespace cnoidal::quality
