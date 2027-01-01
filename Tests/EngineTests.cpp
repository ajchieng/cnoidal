// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - engine tests. Plain C++, no framework: every check prints a line when it fails and
// the program returns the number of failures.
//
//   CnoidalEngineTests            run everything
//   CnoidalEngineTests --quick    fewer random patches

#include "Engine/Effects.h"
#include "Engine/Engine.h"
#include "Engine/Fft.h"
#include "Engine/Scala.h"
#include "Engine/TextureFactory.h"
#include "Engine/WavetableFactory.h"

#include <algorithm>
#include <clocale>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace cno;

namespace
{
int failures = 0, checks = 0;

void expect (bool ok, const char* what, const std::string& detail = {})
{
    ++checks;
    if (! ok)
    {
        ++failures;
        std::printf ("FAIL  %s%s%s\n", what, detail.empty() ? "" : ": ", detail.c_str());
    }
}

std::string num (double v) { char b[48]; std::snprintf (b, sizeof (b), "%.6g", v); return b; }

struct Audio
{
    std::vector<float> l, r;

    bool finite() const
    {
        for (size_t i = 0; i < l.size(); ++i)
            if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) return false;
        return true;
    }
    float peak (size_t from = 0, size_t to = ~(size_t) 0) const
    {
        float p = 0.0f;
        for (size_t i = from; i < std::min (to, l.size()); ++i) p = std::max ({ p, std::abs (l[i]), std::abs (r[i]) });
        return p;
    }
    double rms (size_t from = 0, size_t to = ~(size_t) 0) const
    {
        double s = 0.0; to = std::min (to, l.size());
        for (size_t i = from; i < to; ++i) s += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
        return to > from ? std::sqrt (s / (double) (to - from)) : 0.0;
    }
};

Event on (int at, int note, float velocity = 0.8f)   { Event e; e.offset = at; e.type = Event::NoteOn; e.number = (uint8_t) note; e.value = velocity; return e; }
Event off (int at, int note)                          { Event e; e.offset = at; e.type = Event::NoteOff; e.number = (uint8_t) note; return e; }

Audio render (Engine& e, std::vector<Event> events, int total, int block = 256, Transport tr = {})
{
    Audio out;
    out.l.assign ((size_t) total, 0.0f);
    out.r.assign ((size_t) total, 0.0f);
    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });
    size_t next = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        std::vector<Event> local;
        while (next < events.size() && events[next].offset < pos + n) { Event ev = events[next++]; ev.offset -= pos; local.push_back (ev); }
        e.process (out.l.data() + pos, out.r.data() + pos, n, local.data(), (int) local.size(), tr);
        if (tr.playing) tr.ppq += n * tr.bpm / (60.0 * e.sampleRate());
    }
    return out;
}

std::shared_ptr<Resources> resources (const char* a = "Basic Shapes", const char* b = "Analog Saw", const char* c = "Vowels")
{
    auto res = std::make_shared<Resources>();
    res->table[0] = buildFactoryTable (findFactoryTable (a));
    res->table[1] = buildFactoryTable (findFactoryTable (b));
    res->table[2] = buildFactoryTable (findFactoryTable (c));
    res->sample[0] = buildFactorySample (findFactorySample ("Analog Strings"));
    res->sample[1] = buildFactorySample (findFactorySample ("Felt Piano"));
    res->sample[2] = buildFactorySample (findFactorySample ("Choir Aah"));
    return res;
}

// Frequency of a clean periodic signal, from its upward zero crossings.
double frequencyOf (const std::vector<float>& x, size_t from, size_t to, double sr)
{
    double first = -1.0, last = -1.0;
    int count = 0;
    for (size_t i = from + 1; i < to; ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double t = (double) (i - 1) + (double) -x[i - 1] / ((double) x[i] - (double) x[i - 1]);
            if (first < 0.0) first = t;
            last = t;
            ++count;
        }
    return count > 1 ? (count - 1) * sr / (last - first) : 0.0;
}

// Everything in a held note that does not sit on one of its harmonics, below 20 kHz, in dB
// against the harmonics. Tones that fold back from above half the sample rate land there.
// topEnd, if given, receives the level of the harmonics from 5 to 18 kHz (dB, from any zero).
double strayTones (const std::vector<float>& x, size_t from, double f0, double sr, double* topEnd = nullptr)
{
    const int N = 1 << 16;
    std::vector<std::complex<double>> bins ((size_t) N);
    for (int k = 0; k < N; ++k)                                   // a 4-term Blackman-Harris window: side lobes at -92 dB
    {
        const double a = kTwoPi * k / (N - 1);
        const double w = 0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2.0 * a) - 0.01168 * std::cos (3.0 * a);
        bins[(size_t) k] = (double) x[from + (size_t) k] * w;
    }
    fft (bins.data(), N, false);

    const double binHz = sr / N;
    std::vector<char> onHarmonic ((size_t) N / 2, 0);
    for (int h = 1; h * f0 < sr * 0.5; ++h)
    {
        const int centre = (int) std::lround (h * f0 / binHz);
        for (int k = std::max (0, centre - 10); k <= std::min (N / 2 - 1, centre + 10); ++k) onHarmonic[(size_t) k] = 1;
    }

    double strays = 0.0, harmonics = 0.0, top = 0.0;
    for (int k = (int) (30.0 / binHz); k < (int) (20000.0 / binHz); ++k)
    {
        const double power = std::norm (bins[(size_t) k]);
        if (! onHarmonic[(size_t) k]) { strays += power; continue; }
        harmonics += power;
        if (k * binHz >= 5000.0 && k * binHz < 18000.0) top += power;
    }
    if (topEnd != nullptr) *topEnd = 10.0 * std::log10 (top + 1.0e-30);
    return 10.0 * std::log10 (strays / (harmonics + 1.0e-30) + 1.0e-30);
}

struct Random
{
    uint32_t s = 0x1234567u;
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    int below (int n) { return std::min (n - 1, (int) (uni() * (float) n)); }
};

// Racks that between them hold every effect, eight at most to a rack, in the usual order.
std::vector<FxRack> racksForEveryEffect()
{
    std::vector<FxRack> racks;
    for (int u = 0; u < Fx::Count; ++u)
    {
        if (u % kRackSlots == 0) racks.push_back (FxRack::empty());
        racks.back().slot[racks.back().count++] = fxUsualOrder()[u];
    }
    return racks;
}

// A random rack of one to eight effects.
FxRack randomRack (Random& rnd)
{
    uint8_t all[Fx::Count];
    for (int fx = 0; fx < Fx::Count; ++fx) all[fx] = (uint8_t) fx;
    for (int i = Fx::Count - 1; i > 0; --i) std::swap (all[i], all[rnd.below (i + 1)]);
    FxRack r = FxRack::empty();
    r.count = (uint8_t) (1 + rnd.below (kRackSlots));
    std::copy (all, all + r.count, r.slot);
    return r;
}

// ---------------------------------------------------------------------------------------------
// A host that sets a locale where the decimal mark is a comma and text is UTF-8 (GTK and Qt
// programs on Linux do): the built-in tunings are still read, and a PHASE is still typed back as
// it is shown. (The four equal-step tunings were written with the comma and then refused,
// "note 1 (63,15789) is neither cents nor a ratio"; and the C library, asked byte by byte, took
// the degree sign's bytes for a capital and a space.) Run first: the built-in tunings' text is
// written once, the first time anything asks for it.
void underACommaLocale()
{
    const char* was = std::setlocale (LC_ALL, nullptr);
    const std::string before = was != nullptr ? was : "C";
    const char* got = nullptr;
    for (const char* name : { "de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE", "German_Germany.1252", "de-DE" })
        if ((got = std::setlocale (LC_ALL, name)) != nullptr)
            break;
    char half[16];
    std::snprintf (half, sizeof (half), "%.1f", 0.5);
    if (got == nullptr || std::strchr (half, ',') == nullptr)
    {
        std::printf ("  (no locale with a decimal comma here: the built-in tunings and the PHASE text are not checked under one)\n");
        std::setlocale (LC_ALL, before.c_str());
        return;
    }

    int read = 0;
    std::string firstRefused;
    for (const auto& s : builtInScales())
    {
        Scale scale;
        std::string error;
        if (parseScale (s.scl, scale, error)) ++read;
        else if (firstRefused.empty()) firstRefused = std::string (s.name) + ": " + error;
    }
    expect (read == (int) builtInScales().size() && read >= 7, "under a locale with a decimal comma, every built-in tuning is read",
            num (read) + " of " + num ((double) builtInScales().size()) + (firstRefused.empty() ? "" : "; " + firstRefused));

    int tried = 0, refused = 0;
    std::string first;
    for (int id = 0; id < kNumParams; ++id)
    {
        const auto& info = paramInfo (id);
        if (info.unit != PUnit::Degrees) continue;
        for (const float norm : { 0.0f, 0.25f, 0.5f, 0.77f, 1.0f })
        {
            const float value = info.toValue (norm);
            const std::string shown = info.format (value);
            float back = -1.0f;
            ++tried;
            if (! info.parse (shown, back, true) || std::abs (back - value) > 0.6f / 360.0f)
                if (refused++ == 0) first = info.id + " shown as \"" + shown + "\"";
        }
    }
    expect (tried >= 35 && refused == 0, "under a UTF-8 locale, a PHASE is typed back as it is shown",
            num (refused) + " of " + num (tried) + " refused" + (first.empty() ? "" : ", the first " + first));
    std::setlocale (LC_ALL, before.c_str());
}

void parameterTable()
{
    const auto& table = paramTable();
    expect ((int) table.size() == kNumParams, "parameter table size");

    std::set<std::string> ids;
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamInfo& p = table[(size_t) i];
        expect (! p.id.empty() && ids.insert (p.id).second, "parameter id is unique", p.id);
        expect (findParam (p.id) == i, "findParam finds the parameter", p.id);
        expect (p.max > p.min, "parameter range", p.id);
        expect (p.def >= p.min && p.def <= p.max, "parameter default inside its range", p.id);
        expect (std::abs (p.toNorm (p.min)) < 1.0e-5f && std::abs (p.toNorm (p.max) - 1.0f) < 1.0e-5f, "ends of the range map to 0 and 1", p.id);

        float previous = p.toValue (0.0f);
        bool rising = true, roundTrip = true;
        for (int k = 1; k <= 20; ++k)
        {
            const float norm = (float) k / 20.0f, value = p.toValue (norm);
            if (value < previous) rising = false;
            previous = value;
            if (! p.isDiscrete() && std::abs (p.toNorm (value) - norm) > 1.0e-3f) roundTrip = false;
        }
        expect (rising, "value rises with the knob", p.id);
        expect (roundTrip, "value -> position -> value round trip", p.id);
        if (p.isDiscrete() && p.type != PType::Bool && ! p.choices.empty())
            expect ((int) p.choices.size() == p.numSteps() + 1, "one name per choice", p.id);

        float parsed = 0.0f;
        const std::string text = p.format (p.def);
        expect (! text.empty(), "default formats to text", p.id);
        const bool parses = p.parse (text, parsed);
        expect (parses, "formatted default can be read back", p.id + " '" + text + "'");
        if (parses)
            expect (std::abs (p.toNorm (parsed) - p.toNorm (p.def)) < 0.02f, "formatted default parses back", p.id + " '" + text + "'");

        // what the plug-in shows can be typed back in as it is shown
        bool typedBack = true;
        std::string refused;
        for (float norm : { 0.0f, 0.13f, 0.5f, 0.87f, 1.0f })
        {
            const std::string shown = p.format (p.toValue (norm));
            float back = 0.0f;
            if (! p.parse (shown, back, true)) { typedBack = false; refused = shown; }
        }
        expect (typedBack, "every value as shown can be typed back", p.id + " '" + refused + "'");
    }

    // a decimal comma, and text that is not a value for the parameter
    {
        const auto typed = [] (const char* id, const char* text, float& v) { return paramInfo (findParam (id)).parse (text, v, true); };
        float v = 0.0f;
        expect (typed ("fxf_cutoff", "2,5k", v) && std::abs (v - 2500.0f) < 0.5f, "\"2,5k\" is 2500 Hz", std::to_string (v));
        expect (typed ("fxf_cutoff", "1,2 kHz", v) && std::abs (v - 1200.0f) < 0.5f, "\"1,2 kHz\" is 1200 Hz", std::to_string (v));
        expect (typed ("vel_sens", "37,5", v) && std::abs (v - 0.375f) < 1.0e-4f, "\"37,5\" is 37.5 %", std::to_string (v));
        expect (! typed ("fxf_cutoff", "440 bananas", v), "\"440 bananas\" is not typed in as 440 Hz");
        expect (! typed ("fxf_cutoff", "1,2,3", v), "nor is \"1,2,3\"");
        expect (paramInfo (findParam ("fxf_cutoff")).parse ("440 bananas", v) && std::abs (v - 440.0f) < 0.5f,
                "(a file's text is still read as far as it is understood)");
    }
}

// Audio Unit hosts know a parameter by its place in a list that is sorted by ParamInfo::since, and
// within each release by a hash of the id (JUCE's wrapper does this). So the parameters of
// release 1 must stay exactly the 323 that 1.1.0 shipped: this is their ids, one to a line, in
// the table's order, hashed (FNV-1a). A parameter added, removed or renamed among them changes it,
// and then automation in projects saved with 1.1.0 lands on the wrong controls. (So does one moved
// among them, which the hosts would not mind: the test is stricter than it needs to be.)
void parameterOrder()
{
    uint64_t hash = 0xcbf29ce484222325ull;
    int first = 0, later = 0;
    bool laterAreNumbered = true;
    for (const ParamInfo& p : paramTable())
    {
        if (p.since != 1)
        {
            ++later;
            if (p.since < 2 || p.since > kParamRelease) laterAreNumbered = false;
            continue;
        }
        ++first;
        for (const char c : p.id + "\n")
            hash = (hash ^ (uint64_t) (unsigned char) c) * 0x100000001b3ull;
    }
    expect (first == 323 && hash == 0xf7b84447d721c87full, "the parameters of 1.1.0 are all there, in the order 1.1.0 had them",
            std::to_string (first) + " of them");
    expect (laterAreNumbered && first + later == kNumParams, "every parameter added since carries the number of its release");
    // 1.2 as far as the sequencers (with macros 5 to 8 after macro 4) keeps its place at the head
    // of the table, and the effects that came with the rack come after it. No host keeps these indexes: an Audio Unit host's list goes
    // by `since` and then by a hash of the id (above), and AU addresses, VST3 and CLAP all go by
    // hashes of the ids, so saved automation stays in place by the ids and their `since` alone.
    // This keeps the table's own order, the order a host shows when it lists the parameters as the
    // plug-in gives them, as builds of 1.2 had it; it is stricter than any host needs.
    uint64_t hash12 = 0xcbf29ce484222325ull;
    for (int id = 0; id < pid::StereoOn; ++id)
        for (const char c : paramInfo (id).id + "\n")
            hash12 = (hash12 ^ (uint64_t) (unsigned char) c) * 0x100000001b3ull;
    char hex[32]; std::snprintf (hex, sizeof (hex), "%016llx", (unsigned long long) hash12);
    expect (pid::StereoOn == 348 && hash12 == 0x3b65dd6499d5f8dbull, "the parameters of 1.2 up to the sequencers keep their order",
            std::to_string (pid::StereoOn) + " of them, " + hex);
    expect (paramInfo (oscParam (0, OscP::Direct)).since == 2 && paramInfo (seqParam (0, SeqP::Steps)).since == 2
                && paramInfo (seqParam (kNumSeqs - 1, SeqP::Start)).since == 2,
            "DIRECT and the step sequencers are numbered as additions of 1.2");
}

void factoryContent()
{
    std::set<std::string> names;
    for (int i = 0; i < numFactoryTables(); ++i)
    {
        const std::string name = factoryTableInfo (i).name;
        expect (names.insert (name).second && findFactoryTable (name) == i, "wavetable name is unique", name);
        const std::shared_ptr<Wavetable> t = buildFactoryTable (i);
        bool ok = t != nullptr && t->numFrames() >= 1;
        float pk = 0.0f;
        if (ok)
            for (int f = 0; f < t->numFrames(); ++f)
            {
                const float* frame = t->sourceFrame (f);
                for (int k = 0; k < Wavetable::kFrameSize; ++k) { if (! std::isfinite (frame[k])) ok = false; pk = std::max (pk, std::abs (frame[k])); }
            }
        expect (ok && pk > 0.05f && pk < 4.0f, "wavetable builds, finite and audible", name + " peak " + num (pk));
    }

    names.clear();
    for (int i = 0; i < numFactorySamples(); ++i)
    {
        const std::string name = factorySampleInfo (i).name;
        expect (names.insert (name).second && findFactorySample (name) == i, "sample name is unique", name);
        const SamplePtr s = buildFactorySample (i);
        bool ok = s != nullptr && s->numFrames > 1000 && s->numChannels >= 1;
        double energy[2] = { 0.0, 0.0 };
        float pk = 0.0f;
        if (ok)
            for (int c = 0; c < s->numChannels; ++c)
                for (int k = 0; k < s->numFrames; ++k)
                {
                    const float v = s->ch[0][c][(size_t) (k + SampleData::kPad)];
                    if (! std::isfinite (v)) ok = false;
                    pk = std::max (pk, std::abs (v));
                    energy[c] += (double) v * v;
                }
        expect (ok && pk > 0.1f && pk <= 1.0f, "sample builds, finite, audible, not clipped", name + " peak " + num (pk));
        if (ok && s->numChannels == 2)
            expect (std::abs (10.0 * std::log10 (energy[0] / energy[1])) < 1.0, "sample is centred", name + " L-R " + num (10.0 * std::log10 (energy[0] / energy[1])) + " dB");
    }
}

// The single-cycle tools behind the wavetable editor.
void waveTools()
{
    const int N = Wavetable::kFrameSize;
    std::vector<float> f ((size_t) N), g ((size_t) N), mags (64);
    const auto peakOf = [N] (const std::vector<float>& x) { float p = 0.0f; for (int n = 0; n < N; ++n) p = std::max (p, std::abs (x[(size_t) n])); return p; };
    const auto meanOf = [N] (const std::vector<float>& x) { double m = 0.0; for (int n = 0; n < N; ++n) m += x[(size_t) n]; return m / N; };

    wave::makeShape (wave::Shape::Sine, f.data());
    wave::harmonics (f.data(), mags.data(), 64);
    float others = 0.0f;
    for (int h = 2; h <= 64; ++h) others = std::max (others, mags[(size_t) (h - 1)]);
    expect (std::abs (mags[0] - 1.0f) < 1.0e-4f && others < 1.0e-5f, "a sine is one harmonic", "h1 " + num (mags[0]) + " rest " + num (others));
    expect (std::abs (f[(size_t) (N / 4)] - 1.0f) < 1.0e-4f && std::abs (f[0]) < 1.0e-4f, "and starts at zero, rising");

    const wave::Shape shapes[] = { wave::Shape::Triangle, wave::Shape::Saw, wave::Shape::Square, wave::Shape::Pulse };
    for (const auto shape : shapes)
    {
        wave::makeShape (shape, f.data());
        expect (std::abs (peakOf (f) - 1.0f) < 1.0e-4f && std::abs (meanOf (f)) < 1.0e-4, "a basic shape has a peak of 1 and no offset",
                "shape " + num ((int) shape) + " peak " + num (peakOf (f)) + " mean " + num (meanOf (f)));
    }

    wave::makeShape (wave::Shape::Square, f.data());
    wave::harmonics (f.data(), mags.data(), 64);
    expect (mags[1] < 1.0e-4f && mags[3] < 1.0e-4f && std::abs (mags[2] / mags[0] - 1.0f / 3.0f) < 1.0e-3f, "a square has only odd harmonics, falling as 1/h",
            "h2 " + num (mags[1]) + " h3/h1 " + num (mags[2] / mags[0]));
    wave::makeShape (wave::Shape::Saw, f.data());
    wave::harmonics (f.data(), mags.data(), 64);
    expect (std::abs (mags[1] / mags[0] - 0.5f) < 1.0e-3f && f[(size_t) (N / 4)] < 0.0f && f[(size_t) (3 * N / 4)] > 0.0f, "a saw has every harmonic and rises across the cycle");
    wave::makeShape (wave::Shape::Silence, f.data());
    expect (peakOf (f) == 0.0f, "silence is silent");

    // changing one harmonic leaves the others alone and keeps its phase
    wave::makeShape (wave::Shape::Saw, f.data());
    wave::harmonics (f.data(), mags.data(), 64);
    const float h2 = mags[1], h5 = mags[4];
    wave::setHarmonic (f.data(), 3, 0.0f);
    wave::setHarmonic (f.data(), 5, 0.25f);
    wave::harmonics (f.data(), mags.data(), 64);
    expect (mags[2] < 1.0e-5f && std::abs (mags[4] - 0.25f) < 1.0e-4f && std::abs (mags[1] - h2) < 1.0e-4f && h5 > 0.0f, "one harmonic can be set without touching the rest",
            "h3 " + num (mags[2]) + " h5 " + num (mags[4]) + " h2 " + num (mags[1]));
    wave::makeShape (wave::Shape::Silence, f.data());
    wave::setHarmonic (f.data(), 4, 0.5f);
    expect (std::abs (f[0]) < 1.0e-4f && std::abs (f[(size_t) (N / 16)] - 0.5f) < 1.0e-4f, "a harmonic added to silence comes in as a sine");

    // normalise, invert, reverse, smooth
    for (int n = 0; n < N; ++n) f[(size_t) n] = 0.3f + 0.2f * std::sin (6.283185307f * (float) n / (float) N);
    wave::normalise (f.data());
    expect (std::abs (peakOf (f) - 1.0f) < 1.0e-4f && std::abs (meanOf (f)) < 1.0e-4, "normalise removes the offset and brings the peak to 1");
    wave::makeShape (wave::Shape::Silence, f.data());
    wave::normalise (f.data());
    expect (peakOf (f) == 0.0f, "normalising silence leaves silence");

    wave::makeShape (wave::Shape::Saw, f.data());
    g = f;
    wave::invert (g.data());
    bool flipped = true;
    for (int n = 0; n < N; ++n) flipped = flipped && g[(size_t) n] == -f[(size_t) n];
    expect (flipped, "invert turns the wave upside down");
    g = f;
    wave::reverse (g.data());
    bool backwards = g[0] == f[0];
    for (int n = 1; n < N; ++n) backwards = backwards && g[(size_t) n] == f[(size_t) (N - n)];
    wave::reverse (g.data());
    expect (backwards && g == f, "reverse runs the cycle backwards, and twice puts it back");

    wave::harmonics (f.data(), mags.data(), 64);
    const float low = mags[0], high = mags[63];
    wave::smooth (f.data());
    wave::harmonics (f.data(), mags.data(), 64);
    expect (mags[0] > 0.99f * low && mags[63] < 0.95f * high && mags[63] > 0.5f * high, "smooth leaves the bottom alone and takes a little off higher up",
            "h1 " + num (mags[0] / low) + " h64 " + num (mags[63] / high));

    // morphing: the ends stay what they were, and the level holds up in the middle of a spectral morph
    std::vector<float> two ((size_t) (2 * N));
    wave::makeShape (wave::Shape::Sine, two.data());
    for (int n = 0; n < N; ++n) two[(size_t) (N + n)] = -two[(size_t) n];              // the same sine, upside down
    for (const bool spectral : { false, true })
    {
        const std::vector<float> out = wave::morph (two.data(), 2, 9, spectral);
        bool ends = (int) out.size() == 9 * N;
        for (int n = 0; ends && n < N; ++n)
            ends = std::abs (out[(size_t) n] - two[(size_t) n]) < 1.0e-5f && std::abs (out[(size_t) (8 * N + n)] - two[(size_t) (N + n)]) < 1.0e-5f;
        expect (ends, "a morph keeps its first and last frame", spectral ? "spectral" : "crossfade");

        float middle = 0.0f;
        for (int n = 0; ends && n < N; ++n) middle = std::max (middle, std::abs (out[(size_t) (4 * N + n)]));
        if (spectral) expect (middle > 0.99f, "a spectral morph between opposite phases keeps its level", num (middle));
        else          expect (middle < 1.0e-4f, "where a crossfade between them cancels", num (middle));
    }
    const std::vector<float> one = wave::morph (two.data(), 1, 4, true);
    expect ((int) one.size() == 4 * N && std::equal (one.begin() + 3 * N, one.end(), two.begin()), "one frame morphs into copies of itself");

    // a table built from edited frames keeps what was drawn
    wave::makeShape (wave::Shape::Triangle, f.data());
    const auto table = Wavetable::fromFrames ("edited", f.data(), 1, Wavetable::Normalize::None);
    float worst = 0.0f;
    for (int n = 0; n < N; ++n) worst = std::max (worst, std::abs (table->sourceFrame (0)[n] - f[(size_t) n]));
    expect (table->numFrames() == 1 && worst < 1.0e-5f, "a table built from an edited frame keeps its shape", num (worst));

    // and knows how far up its harmonics go, which the oscillator needs for Sync, Flip and FM
    wave::makeShape (wave::Shape::Sine, f.data());
    const auto sine = Wavetable::fromFrames ("sine", f.data(), 1, Wavetable::Normalize::None);
    wave::makeShape (wave::Shape::Saw, f.data());
    const auto saw = Wavetable::fromFrames ("saw", f.data(), 1, Wavetable::Normalize::None);
    expect (sine->topHarmonic (0) == 1 && saw->topHarmonic (0) > 900, "a table knows its highest harmonic",
            "sine " + num (sine->topHarmonic (0)) + " saw " + num (saw->topHarmonic (0)));
}

// Imported wavetables: a cycle of any length keeps its own harmonics and gains no others, and one
// bad sample in a frame costs that sample, not the frame
void importedTables()
{
    const int N = Wavetable::kFrameSize;
    std::vector<float> mags ((size_t) (N / 2 - 1));
    for (const int length : { 600, 256, 1000, 4096 })
    {
        const int top = std::min ((length - 1) / 2, N / 2 - 1);     // the highest harmonic it can hold, and a frame can
        std::vector<float> saw ((size_t) length);
        const int made = length / 2 - 1;                             // every harmonic the cycle can hold
        for (int n = 0; n < length; ++n)
        {
            double v = 0.0;
            for (int h = 1; h <= made; ++h) v += std::sin (kTwoPi * h * n / length) / h;
            saw[(size_t) n] = (float) (0.5 * v);
        }
        const auto table = Wavetable::fromAudio ("saw", saw.data(), length, length);
        wave::harmonics (table->sourceFrame (0), mags.data(), (int) mags.size());
        float stray = 0.0f, wrong = 0.0f;
        for (int h = 2; h <= (int) mags.size(); ++h)
        {
            const float want = h <= top ? mags[0] / (float) h : 0.0f;
            if (h > top) stray = std::max (stray, mags[(size_t) (h - 1)] / mags[0]);
            else         wrong = std::max (wrong, std::abs (mags[(size_t) (h - 1)] - want) / mags[0]);
        }
        expect (stray < 1.0e-4f && wrong < 1.0e-4f, "a cycle of any length keeps its own harmonics and gains none above them",
                "length " + num (length) + ": strays up to " + num (20.0 * std::log10 (stray + 1.0e-12)) + " dB, harmonics off by up to "
                    + num (20.0 * std::log10 (wrong + 1.0e-12)) + " dB of the first");
    }

    std::vector<float> frames ((size_t) (2 * N));
    wave::makeShape (wave::Shape::Saw, frames.data());
    wave::makeShape (wave::Shape::Saw, frames.data() + N);
    frames[(size_t) (N + 100)] = std::numeric_limits<float>::quiet_NaN();
    const auto table = Wavetable::fromFrames ("bad", frames.data(), 2, Wavetable::Normalize::PerFrame);
    float peak = 0.0f;
    for (int n = 0; n < N; ++n) peak = std::max (peak, std::abs (table->sourceFrame (1)[n]));
    expect (peak > 0.9f, "one sample that is not a number does not silence its frame", "peak " + num (peak));
}

void tuning()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (sr);
        engine->setResources (resources ("Sine"));
        ParamValues p;
        p[oscParam (0, OscP::UniVoices)] = 1.0f;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        engine->params() = p;
        engine->reset();

        for (int note : { 33, 69, 93 })
        {
            const int n = (int) sr;
            const Audio a = render (*engine, { on (0, note), off (n - 2000, note) }, n + (int) (0.5 * sr));
            const double want = 440.0 * std::exp2 ((note - 69) / 12.0);
            const double got = frequencyOf (a.l, (size_t) (0.1 * sr), (size_t) (0.9 * sr), sr);
            expect (std::abs (1200.0 * std::log2 (got / want)) < 0.5, "note is in tune",
                    "note " + num (note) + " at " + num (sr) + " Hz: " + num (got) + " Hz instead of " + num (want));
            engine->reset();
        }
    }

    // A tuning table with pitches that are not numbers, or far off the keyboard: those keys play,
    // at their own pitch or at the edge, and nothing reaches the output that is not a number
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (48000.0);
        engine->setResources (resources());
        ParamValues p;
        p[oscParam (0, OscP::Type)] = (float) OscType::Sample;
        engine->params() = p;
        Tuning t;
        t.pitch[60] = std::numeric_limits<float>::quiet_NaN();
        t.pitch[61] = std::numeric_limits<float>::infinity();
        t.pitch[62] = 1.0e9f;
        engine->setTuning (t);
        engine->reset();
        const Audio a = render (*engine, { on (0, 60), on (0, 61), on (0, 62) }, 24000);
        bool finite = true;
        for (size_t i = 0; i < a.l.size(); ++i) finite = finite && std::isfinite (a.l[i]) && std::isfinite (a.r[i]);
        expect (finite && a.rms (4800) > 1.0e-3, "keys whose tuning is not a number, or far off the keyboard, still play",
                "rms " + num (a.rms (4800)));
    }
}

// Scala scales and keyboard mappings: what they say, the pitch of every key, what is refused,
// and keys a mapping leaves out play nothing
void scala()
{
    const auto tuningOf = [] (const std::string& scl, const std::string& kbm, std::string& error)
    {
        error.clear();
        Scale scale;
        KeyMap map = KeyMap::standard();
        Tuning t;
        if (! parseScale (scl, scale, error)) return std::make_pair (false, t);
        if (! kbm.empty() && ! parseKeyMap (kbm, map, error)) return std::make_pair (false, t);
        const bool ok = makeTuning (scale, map, t, error);
        return std::make_pair (ok, t);
    };
    std::string error;

    // twelve equal steps, written every way a step can be: the keyboard as it always was
    {
        const std::string scl = "! twelve.scl\n!\n12-tone equal temperament\n 12\n!\n100.0\n200.\n300.0 cents\n400.0\n500.0\n600.0\n"
                                "700.0\n800.0\n900.0\n1000.0\n1100.0\n2/1\n";
        Scale scale;
        expect (parseScale (scl, scale, error) && scale.description == "12-tone equal temperament" && scale.cents.size() == 12,
                "a Scala scale is read: its description and its notes", error);
        const auto [ok, t] = tuningOf (scl, "", error);
        float worst = 0.0f;
        for (int k = 0; k < 128; ++k) worst = std::max (worst, std::abs (t.pitch[k] - (float) k));
        expect (ok && worst < 1.0e-4f, "twelve equal steps tune every key as usual", "off by " + num (worst));
    }

    // a scale of ratios, Windows line ends, a blank description
    {
        const auto [ok, t] = tuningOf ("\r\n 7\r\n9/8\r\n5/4\r\n4/3\r\n3/2\r\n5/3\r\n15/8\r\n2\r\n", "", error);
        expect (ok && std::abs (t.pitch[60] - 60.0f) < 1.0e-4f && std::abs (t.pitch[62] - (60.0f + 12.0f * (float) std::log2 (5.0 / 4.0))) < 1.0e-4f
                 && std::abs (t.pitch[67] - 72.0f) < 1.0e-4f && std::abs (t.pitch[53] - 48.0f) < 1.0e-4f,
                "a scale of ratios: middle C plays its first note, and it repeats an octave up and down", error);
    }

    // the scales that come with Cnoidal read, and 19 equal steps are 19 to the octave
    for (const auto& s : builtInScales())
    {
        const auto [ok, t] = tuningOf (s.scl, "", error);
        expect (ok && std::abs (t.pitch[60] - 60.0f) < 1.0e-4f, "a scale that comes with Cnoidal reads, with middle C in its place", s.name);
    }
    {
        const auto [ok, t] = tuningOf (builtInScales()[3].scl, "", error);
        expect (ok && std::abs (t.pitch[79] - 72.0f) < 1.0e-3f && std::abs (t.pitch[61] - (60.0f + 12.0f / 19.0f)) < 1.0e-4f,
                "19 equal steps: 19 keys to the octave", num (t.pitch[79]));
    }

    // what is refused
    {
        Scale scale;
        expect (! parseScale ("only a description\n", scale, error), "a scale with no number of notes is refused");
        expect (! parseScale ("x\n 3\n100.0\n200.0\n", scale, error) && error.find ("3") != std::string::npos,
                "a scale that lists fewer notes than it says is refused", error);
        expect (! parseScale ("x\n 2\n100.0\nhello\n", scale, error), "a note that is neither cents nor a ratio is refused", error);
        expect (! parseScale ("x\n 2\n-3/2\n2/1\n", scale, error) && ! parseScale ("x\n 2\n3/0\n2/1\n", scale, error),
                "a ratio below zero, or over nothing, is refused");
        expect (! parseScale ("x\n 0\n", scale, error) && ! parseScale ("x\n 100000\n", scale, error), "a scale of no notes, or far too many, is refused");
        KeyMap map;
        expect (! parseKeyMap ("12\n0\n127\n60\n", map, error), "a mapping that stops short is refused", error);
        expect (! parseKeyMap ("12\n0\n200\n60\n69\n440.0\n12\n", map, error), "a mapping with a key beyond 127 is refused", error);
        expect (! parseKeyMap ("0\n0\n127\n60\n69\n-440\n0\n", map, error), "a mapping with a frequency below zero is refused", error);
    }

    // a scale whose notes are too far apart to play as the file says is refused, with the reason;
    // a scale of few notes, whose keys run past hearing at the ends of the keyboard, is not
    {
        const auto [huge, t1] = tuningOf ("huge\n 1\n1.e308\n", "", error);
        expect (! huge && error.find ("no pitch") != std::string::npos, "a scale with a period of 1e308 cents is refused", error);
        const auto [tiny, t2] = tuningOf ("tiny\n 1\n1/99999999999999999999\n", "", error);
        expect (! tiny && error.find ("can be played") != std::string::npos, "a scale with a step of 1/99999999999999999999 is refused", error);
        const auto [low, t3] = tuningOf ("twelve\n 1\n100.0\n", "0\n0\n127\n60\n69\n0.0001\n0\n", error);
        expect (! low && error.find ("can be played") != std::string::npos, "a mapping whose reference is 0.0001 Hz is refused", error);

        const auto [five, t5] = tuningOf ("five\n 5\n240.0\n480.0\n720.0\n960.0\n2/1\n", "", error);
        expect (five && std::abs (t5.pitch[65] - 72.0f) < 1.0e-4f && std::abs (t5.pitch[55] - 48.0f) < 1.0e-4f
                 && std::abs (t5.pitch[0] - Tuning::lowest) < 1.0e-4f && std::abs (t5.pitch[127] - Tuning::highest) < 1.0e-4f,
                "five equal steps to the octave: read, with the keys past hearing held at the edge", error);
        const auto [six, t6] = tuningOf ("whole tone\n 6\n200.0\n400.0\n600.0\n800.0\n1000.0\n2/1\n", "", error);
        expect (six && std::abs (t6.pitch[66] - 72.0f) < 1.0e-4f && std::abs (t6.pitch[127] - Tuning::highest) < 1.0e-4f,
                "a whole-tone scale is read", error);
        const auto [one, t7] = tuningOf ("octaves\n 1\n2/1\n", "", error);
        expect (one && std::abs (t7.pitch[61] - 72.0f) < 1.0e-4f && std::abs (t7.pitch[59] - 48.0f) < 1.0e-4f,
                "a scale of one note, an octave a key, is read", error);
    }

    // a mapping of the white keys onto a scale of seven notes: the black keys are silent
    const std::string seven = "seven\n 7\n200.0\n400.0\n500.0\n700.0\n900.0\n1100.0\n1200.0\n";
    const std::string whiteKeys = "! white.kbm\n12\n0\n127\n60\n69\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n";
    {
        const auto [ok, t] = tuningOf (seven, whiteKeys, error);
        expect (ok && t.silent[61] && t.silent[70] && ! t.silent[60] && ! t.silent[72] && std::abs (t.pitch[69] - 69.0f) < 1.0e-4f
                 && std::abs (t.pitch[72] - 72.0f) < 1.0e-4f && std::abs (t.pitch[48] - 60.0f) > 11.99f,
                "a keyboard mapping: keys it leaves out are silent, its reference key is at its frequency", error);
        const auto [ok2, t2] = tuningOf (seven, "12\n0\n127\n60\n61\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n", error);
        expect (! ok2, "a mapping whose reference key plays nothing is refused", error);
        const auto [ok3, t3] = tuningOf (seven, "0\n48\n72\n60\n69\n440.0\n0\n", error);
        expect (ok3 && t3.silent[47] && t3.silent[73] && ! t3.silent[48] && ! t3.silent[72], "keys outside a mapping's range are silent", error);
    }

    // in the engine: a silent key plays nothing, and a tuned key plays at its pitch
    {
        auto engine = std::make_unique<Engine>();
        const double sr = 48000.0;
        engine->prepare (sr);
        engine->setResources (resources ("Sine"));
        ParamValues p;
        p[oscParam (0, OscP::UniVoices)] = 1.0f;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        engine->params() = p;
        const auto [ok, t] = tuningOf (builtInScales()[3].scl, "", error);
        engine->setTuning (t);
        engine->reset();
        const int n = (int) sr;
        const Audio a = render (*engine, { on (0, 61), off (n - 2000, 61) }, n);
        const double want = 440.0 * std::exp2 ((t.pitch[61] - 69.0) / 12.0);
        const double got = frequencyOf (a.l, (size_t) (0.1 * sr), (size_t) (0.9 * sr), sr);
        expect (ok && std::abs (1200.0 * std::log2 (got / want)) < 0.5, "a tuned key plays at its pitch", num (got) + " Hz instead of " + num (want));

        const auto [ok2, t2] = tuningOf (seven, whiteKeys, error);
        engine->setTuning (t2);
        engine->reset();
        const Audio b = render (*engine, { on (0, 61), on (0, 70) }, 12000);
        expect (ok2 && b.peak() < 1.0e-6f, "a key the mapping leaves out plays nothing", "peak " + num (b.peak()));
        const Audio c = render (*engine, { on (0, 60) }, 12000);
        expect (c.peak() > 1.0e-2f, "and the keys it maps still play", "peak " + num (c.peak()));
    }

    // a round of the scale, in keys: what the arpeggiator's OCTAVES move by
    {
        const auto [a, t12] = tuningOf (builtInScales()[0].scl, "", error);
        const auto [b, t19] = tuningOf (builtInScales()[3].scl, "", error);
        const auto [c, tw] = tuningOf (seven, whiteKeys, error);
        expect (a && b && c && t12.keysPerRound == 12 && t19.keysPerRound == 19 && tw.keysPerRound == 12 && Tuning().keysPerRound == 12,
                "a round of the scale is 12 keys in twelve steps, 19 in 19 steps, and the length of a keyboard mapping",
                num (t12.keysPerRound) + ", " + num (t19.keysPerRound) + ", " + num (tw.keysPerRound));
        for (const auto& s : builtInScales())
            if (std::string (s.name).find ("Bohlen") != std::string::npos)
            {
                const auto [ok, t] = tuningOf (s.scl, "", error);
                expect (ok && t.keysPerRound == 13, "Bohlen-Pierce: a round is 13 keys (the tritave)", num (t.keysPerRound));
            }
    }

    // ARP OCTAVES under 19 equal steps: the second octave is an octave up (19 keys), not 12 keys
    // (+7.58 semitones). In Chord mode too.
    for (const int mode : { (int) ArpMode::Up, (int) ArpMode::Chord })
    {
        auto engine = std::make_unique<Engine>();
        const double sr = 48000.0;
        engine->prepare (sr);
        engine->setResources (resources ("Sine"));
        ParamValues p;
        p[oscParam (0, OscP::UniVoices)] = 1.0f;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[pid::ArpOn] = 1.0f;
        p[pid::ArpMode] = (float) mode;
        p[pid::ArpOctaves] = 2.0f;
        p[pid::ArpRate] = 8.0f;                                      // 1/4: half a second at 120 BPM
        p[pid::ArpGate] = 0.9f;
        engine->params() = p;
        const auto [ok, t] = tuningOf (builtInScales()[3].scl, "", error);
        engine->setTuning (t);
        engine->reset();
        const Audio a = render (*engine, { on (0, 60) }, (int) sr);
        const double first = frequencyOf (a.l, (size_t) (0.05 * sr), (size_t) (0.4 * sr), sr);
        const double second = frequencyOf (a.l, (size_t) (0.55 * sr), (size_t) (0.9 * sr), sr);
        const double cents = 1200.0 * std::log2 (second / std::max (first, 1.0));
        expect (ok && std::abs (cents - 1200.0) < 2.0, mode == ArpMode::Chord ? "ARP Chord OCTAVES in 19 equal steps go up an octave"
                                                                            : "ARP OCTAVES in 19 equal steps go up an octave",
                num (cents) + " cents (" + num (first) + " Hz, then " + num (second) + " Hz)");
    }

    // A tuning that leaves out a key that is held (ENG3): the note ends, as if let go, and its
    // release keeps its pitch. It sounded on, jumped to the key's twelve-step pitch. In Mono, a
    // key let go no longer falls back to a held key the tuning has left out.
    {
        const auto [ok19, t19] = tuningOf (builtInScales()[3].scl, "", error);
        const auto [okW, tW] = tuningOf (seven, whiteKeys, error);
        const double sr = 48000.0;
        const auto sine = [&] (float release, int mode)
        {
            auto engine = std::make_unique<Engine>();
            engine->prepare (sr);
            engine->setResources (resources ("Sine"));
            ParamValues p;
            p[oscParam (0, OscP::UniVoices)] = 1.0f;
            p[oscParam (0, OscP::PhaseRand)] = 0.0f;
            p[envParam (0, EnvP::Release)] = release;
            p[pid::VoiceMode] = (float) mode;
            p[pid::LimiterOn] = 0.0f;
            engine->params() = p;
            engine->reset();
            return engine;
        };
        const int half = (int) (0.5 * sr);

        auto a = sine (0.01f, VoiceMode::Poly);
        a->setTuning (t19);
        render (*a, { on (0, 61) }, half);
        a->setTuning (tW);
        const Audio a1 = render (*a, {}, half);
        expect (ok19 && okW && a1.peak ((size_t) (0.2 * sr)) < 1.0e-4f && a->display().activeVoices.load() == 0,
                "a tuning that leaves out a held key: its note ends", "peak " + num (a1.peak ((size_t) (0.2 * sr))));

        auto b = sine (2.0f, VoiceMode::Poly);
        b->setTuning (t19);
        render (*b, { on (0, 61) }, half);
        b->setTuning (tW);
        const Audio b1 = render (*b, {}, half);
        const double want = 440.0 * std::exp2 ((t19.pitch[61] - 69.0) / 12.0);
        const double got = frequencyOf (b1.l, (size_t) (0.05 * sr), (size_t) (0.45 * sr), sr);
        expect (std::abs (1200.0 * std::log2 (got / want)) < 2.0 && b1.rms ((size_t) (0.4 * sr)) < 0.9 * b1.rms (0, (size_t) (0.1 * sr)),
                "... and as it dies away it keeps the pitch it had", num (got) + " Hz, it had " + num (want) + " Hz");

        auto c = sine (0.01f, VoiceMode::Mono);
        render (*c, { on (0, 61), on (100, 64) }, half);
        c->setTuning (tW);
        render (*c, {}, half);
        const Audio c1 = render (*c, { off (0, 64) }, half);
        expect (c1.peak ((size_t) (0.2 * sr)) < 1.0e-4f, "Mono: a key let go does not fall back to a held key the tuning leaves out",
                "peak " + num (c1.peak ((size_t) (0.2 * sr))));

        auto d = sine (0.01f, VoiceMode::Mono);
        render (*d, { on (0, 64), on (100, 61) }, half);
        d->setTuning (tW);
        const Audio d1 = render (*d, {}, half);
        const double e4 = 440.0 * std::exp2 ((tW.pitch[64] - 69.0) / 12.0);
        const double heard = frequencyOf (d1.l, (size_t) (0.2 * sr), (size_t) (0.45 * sr), sr);
        expect (std::abs (1200.0 * std::log2 (heard / e4)) < 2.0, "Mono: a tuning that leaves out the key playing moves the note to the held key it plays",
                num (heard) + " Hz, the held key is " + num (e4) + " Hz");
    }
}

// ---------------------------------------------------------------------------------------------
// Held notes go on through what used to cut them: QUALITY changed while they sound (ENG1), ARP
// switched on or off while keys are held (CF3). And Reset All Controllers puts the wheel, bend
// and pedal back to rest (CF4).
void heldNotesCarryOn()
{
    const double sr = 48000.0;
    const auto sineEngine = [sr] (ParamValues p)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (sr);
        e->setResources (resources ("Sine"));
        p[oscParam (0, OscP::UniVoices)] = 1.0f;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[envParam (0, EnvP::Release)] = 0.01f;
        p[pid::LimiterOn] = 0.0f;
        e->params() = p;
        e->reset();
        return e;
    };
    const auto join = [] (Audio a, const Audio& b) { a.l.insert (a.l.end(), b.l.begin(), b.l.end()); a.r.insert (a.r.end(), b.r.begin(), b.r.end()); return a; };
    const auto maxStep = [] (const Audio& a, size_t from, size_t to)
    {
        float m = 0.0f;
        for (size_t i = std::max<size_t> (from, 1); i < std::min (to, a.l.size()); ++i) m = std::max (m, std::abs (a.l[i] - a.l[i - 1]));
        return m;
    };
    const auto db = [] (double a, double b) { return 20.0 * std::log10 (std::max (a, 1.0e-12) / std::max (b, 1.0e-12)); };
    const auto chord = [] { return std::vector<Event> { on (0, 48), on (0, 52), on (0, 55) }; };
    const size_t half = (size_t) (0.5 * sr);

    // QUALITY changed with a chord held: no click, and the chord sounds on at its level
    for (const auto& [from, to] : { std::pair { 0, 2 }, std::pair { 2, 0 }, std::pair { 1, 0 }, std::pair { 0, 1 } })
    {
        ParamValues p;
        p[pid::Oversample] = (float) from;
        auto e = sineEngine (p);
        Audio a = render (*e, chord(), (int) half);
        e->params()[pid::Oversample] = (float) to;
        a = join (a, render (*e, {}, (int) half));
        const float steady = maxStep (a, (size_t) (0.2 * sr), half - 2000);
        const float around = maxStep (a, half - 500, half + (size_t) (0.04 * sr));
        const double level = db (a.rms (half + (size_t) (0.1 * sr), 2 * half), a.rms ((size_t) (0.2 * sr), half - 2000));
        const std::string what = num (1 << from) + "x to " + num (1 << to) + "x";
        expect (around <= 1.5f * steady + 1.0e-4f, ("QUALITY " + what + " with a chord held: no click").c_str(),
                "largest step " + num (around) + " (" + num (steady) + " while it was held)");
        expect (std::abs (level) < 1.0 && e->display().activeVoices.load() == 3, ("QUALITY " + what + ": the held chord sounds on").c_str(),
                num (level) + " dB, " + num (e->display().activeVoices.load()) + " voices");
    }

    // ... changed and changed back before the fade is over: it fades in again, nothing starts over
    {
        auto e = sineEngine (ParamValues());
        Audio a = render (*e, chord(), (int) half, 64);
        e->params()[pid::Oversample] = 2.0f;
        a = join (a, render (*e, {}, 64, 64));
        e->params()[pid::Oversample] = 1.0f;
        a = join (a, render (*e, {}, (int) half, 64));
        const float steady = maxStep (a, (size_t) (0.2 * sr), half - 2000);
        const float around = maxStep (a, half - 500, half + (size_t) (0.04 * sr));
        expect (around <= 1.5f * steady + 1.0e-4f && e->display().activeVoices.load() == 3
                 && std::abs (db (a.rms (half + (size_t) (0.1 * sr), a.l.size()), a.rms ((size_t) (0.2 * sr), half - 2000))) < 1.0,
                "QUALITY changed and changed back at once: the chord fades back in, unbroken", "largest step " + num (around) + " (" + num (steady) + ")");
    }

    // ... with the chord held by the pedal: still held by it afterwards, and let go with it
    {
        auto e = sineEngine (ParamValues());
        std::vector<Event> ev = chord();
        Event pedal; pedal.type = Event::Controller; pedal.number = 64; pedal.value = 1.0f; pedal.offset = 100;
        ev.push_back (pedal);
        ev.push_back (off (200, 48)); ev.push_back (off (200, 52)); ev.push_back (off (200, 55));
        render (*e, ev, (int) half);
        e->params()[pid::Oversample] = 2.0f;
        const Audio b = render (*e, {}, (int) half);
        const int during = e->display().activeVoices.load();
        pedal.value = 0.0f; pedal.offset = 0;
        const Audio c = render (*e, { pedal }, (int) half);
        expect (during == 3 && b.rms ((size_t) (0.2 * sr), half) > 0.01 && c.peak ((size_t) (0.2 * sr)) < 1.0e-4f,
                "QUALITY changed with the chord held by the pedal: it sounds on, and stops when the pedal is let go",
                num (during) + " voices, then peak " + num (c.peak ((size_t) (0.2 * sr))));
    }

    // ARP switched on with a chord held: the arpeggiator plays it; switched off again with the keys
    // still down: the chord sounds as held; keys up: silence
    const auto notesIn = [] (const Audio& a, size_t from, size_t to)
    {
        int notes = 0;
        bool sounding = false;
        for (size_t w = from; w + 64 <= std::min (to, a.l.size()); w += 64)
        {
            const bool now = a.peak (w, w + 64) > 1.0e-3f;
            if (now && ! sounding) ++notes;
            sounding = now;
        }
        return notes;
    };
    {
        ParamValues p;
        p[pid::ArpGate] = 0.3f;
        p[pid::ArpRate] = 14.0f;                                     // 1/16: 8 steps a second at 120 BPM
        auto e = sineEngine (p);
        render (*e, chord(), (int) (0.3 * sr));
        e->params()[pid::ArpOn] = 1.0f;
        const Audio a = render (*e, {}, (int) sr);
        const int played = notesIn (a, (size_t) (0.05 * sr), (size_t) sr);
        expect (played >= 6, "ARP switched on with a chord held: the arpeggiator plays the chord", num (played) + " notes in a second");

        e->params()[pid::ArpOn] = 0.0f;
        const Audio b = render (*e, {}, (int) half);
        const int voices = e->display().activeVoices.load();
        expect (voices == 3 && b.rms ((size_t) (0.2 * sr), half) > 0.01, "ARP switched off with the keys still down: the chord sounds as held",
                num (voices) + " voices, level " + num (b.rms ((size_t) (0.2 * sr), half)));

        const Audio c = render (*e, { off (0, 48), off (0, 52), off (0, 55) }, (int) half);
        expect (c.peak ((size_t) (0.2 * sr)) < 1.0e-4f && e->display().activeVoices.load() == 0, "and let go, it stops",
                "peak " + num (c.peak ((size_t) (0.2 * sr))));
    }
    // ... and with the chord held by the pedal: the arpeggiator plays it while the pedal is down
    {
        ParamValues p;
        p[pid::ArpGate] = 0.3f;
        p[pid::ArpRate] = 14.0f;
        auto e = sineEngine (p);
        std::vector<Event> ev = chord();
        Event pedal; pedal.type = Event::Controller; pedal.number = 64; pedal.value = 1.0f; pedal.offset = 100;
        ev.push_back (pedal);
        ev.push_back (off (200, 48)); ev.push_back (off (200, 52)); ev.push_back (off (200, 55));
        render (*e, ev, (int) (0.3 * sr));
        e->params()[pid::ArpOn] = 1.0f;
        const Audio a = render (*e, {}, (int) sr);
        pedal.value = 0.0f; pedal.offset = 0;
        const Audio b = render (*e, { pedal }, (int) half);
        expect (notesIn (a, (size_t) (0.05 * sr), (size_t) sr) >= 6 && b.peak ((size_t) (0.2 * sr)) < 1.0e-4f,
                "ARP switched on with the chord held by the pedal: it plays the chord until the pedal is let go",
                num (notesIn (a, (size_t) (0.05 * sr), (size_t) sr)) + " notes, then peak " + num (b.peak ((size_t) (0.2 * sr))));
    }

    // Reset All Controllers (CC 121): pitch bend back to rest; the pedal let go
    {
        auto e = sineEngine (ParamValues());
        Event bend; bend.type = Event::PitchBend; bend.value = 1.0f; bend.offset = 0;
        const Audio a = render (*e, { on (0, 57), bend }, (int) half);
        Event reset; reset.type = Event::Controller; reset.number = 121; reset.value = 0.0f; reset.offset = 0;
        const Audio b = render (*e, { reset }, (int) half);
        const double bent = frequencyOf (a.l, (size_t) (0.2 * sr), half, sr);
        const double after = frequencyOf (b.l, (size_t) (0.2 * sr), half, sr);
        expect (bent > 220.0 * std::exp2 (1.5 / 12.0) && std::abs (1200.0 * std::log2 (after / 220.0)) < 2.0,
                "Reset All Controllers puts pitch bend back to rest", num (bent) + " Hz bent, " + num (after) + " Hz after");

        auto f = sineEngine (ParamValues());
        Event pedal; pedal.type = Event::Controller; pedal.number = 64; pedal.value = 1.0f; pedal.offset = 100;
        render (*f, { on (0, 57), pedal, off (200, 57) }, (int) half);
        const Audio c = render (*f, { reset }, (int) half);
        expect (c.peak ((size_t) (0.2 * sr)) < 1.0e-4f && f->display().activeVoices.load() == 0,
                "Reset All Controllers lets go of the pedal, and the notes it held end", "peak " + num (c.peak ((size_t) (0.2 * sr))));
    }
}

void silenceAndRelease()
{
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());
    ParamValues p;
    engine->params() = p;
    engine->reset();

    const Audio idle = render (*engine, {}, 48000);
    expect (idle.peak() == 0.0f, "nothing played, nothing heard", "peak " + num (idle.peak()));

    const Audio note = render (*engine, { on (0, 60), off (24000, 60) }, 96000);
    expect (note.finite() && note.rms (4800, 24000) > 0.01, "a held note is heard", "rms " + num (note.rms (4800, 24000)));
    expect (note.peak (72000) < 1.0e-5f, "a released note falls silent", "peak " + num (note.peak (72000)));

    // every effect on, a full rack at a time: the tail has to die away too
    for (int fx = 0; fx < Fx::Count; ++fx) p[fxOnParam (fx)] = 1.0f;
    p[pid::DistDrive] = 0.2f;
    for (const auto& rack : racksForEveryEffect())
    {
        engine->setFxRack (rack);
        engine->params() = p;
        engine->reset();
        const int tail = (int) (48000.0 * 30.0);
        const Audio wet = render (*engine, { on (0, 60), off (24000, 60) }, tail);
        expect (wet.finite() && wet.peak() <= 1.0f, "a full rack of effects on: finite and inside full scale", "peak " + num (wet.peak()));
        expect (wet.peak ((size_t) tail - 48000) < 1.0e-4f, "a full rack of effects on: the tail dies away", "peak " + num (wet.peak ((size_t) tail - 48000)));
    }
    engine->setFxRack (FxRack());
}

void blockSizes()
{
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());

    ParamValues p;
    p[oscParam (0, OscP::PhaseRand)] = 0.0f;
    p[oscParam (1, OscP::On)] = 1.0f; p[oscParam (1, OscP::PhaseRand)] = 0.0f; p[oscParam (1, OscP::Octave)] = 1.0f;
    p[filterParam (0, FltP::On)] = 1.0f; p[filterParam (0, FltP::Cutoff)] = 900.0f; p[filterParam (0, FltP::Res)] = 0.5f;
    p[fxOnParam (Fx::Delay)] = 1.0f; p[fxOnParam (Fx::Reverb)] = 1.0f; p[fxOnParam (Fx::Chorus)] = 1.0f;
    ModMatrix m;
    m.add (ModSrc::Env2, filterParam (0, FltP::Cutoff), 0.4f, false);
    m.add (ModSrc::Lfo1, oscParam (0, OscP::Pos), 0.3f, true);
    engine->setModMatrix (m);
    engine->params() = p;

    const std::vector<Event> events = { on (0, 48), on (777, 55), on (5000, 60), off (20011, 48), off (24000, 55), off (30000, 60), on (30001, 62), off (40000, 62) };
    const int total = 60000;

    engine->reset();
    const Audio reference = render (*engine, events, total, 256);
    expect (reference.finite() && reference.rms() > 0.005, "reference render is audible");

    auto compare = [&] (const Audio& ref, float tolerance, const char* what)
    {
        for (int block : { 1, 17, 64, 100, 441, 512, 4096 })
        {
            engine->reset();
            const Audio other = render (*engine, events, total, block);
            float worst = 0.0f;
            for (int i = 0; i < total; ++i)
                worst = std::max ({ worst, std::abs (other.l[(size_t) i] - ref.l[(size_t) i]), std::abs (other.r[(size_t) i] - ref.r[(size_t) i]) });
            expect (worst <= tolerance * ref.peak(), what,
                    "block " + num (block) + ": differs by " + num (20.0 * std::log10 (worst / ref.peak() + 1.0e-12)) + " dB of the peak");
        }
    };

    // voices, modulation and most effects come out the same to the last bit or two
    compare (reference, 1.0e-6f, "the sound does not depend on the host's block size");

    engine->reset();
    const Audio again = render (*engine, events, total, 256);
    expect (std::memcmp (again.l.data(), reference.l.data(), sizeof (float) * (size_t) total) == 0
         && std::memcmp (again.r.data(), reference.r.data(), sizeof (float) * (size_t) total) == 0, "a render after a reset repeats exactly");

    // every effect on: they too work on the control ticks, which run on across host blocks. A
    // ramp cut by a block boundary goes on from where it stopped, which is not the same to the
    // last bit, and the delay, reverb and phaser feedback carry those last bits round: each effect
    // alone stays within about -100 dB, all of them together within about -80 dB.
    for (int fx = 0; fx < Fx::Count; ++fx) p[fxOnParam (fx)] = 1.0f;
    // each effect alone, so one that depends on the block size cannot hide behind the others
    for (int fx = 0; fx < Fx::Count; ++fx)
    {
        FxRack one = FxRack::empty(); one.slot[one.count++] = (uint8_t) fx;
        engine->setFxRack (one);
        engine->params() = p;
        engine->reset();
        const Audio alone = render (*engine, events, total, 256);
        compare (alone, 3.0e-4f, (std::string ("the host's block size changes nothing that can be heard: ") + fxName (fx)).c_str());
    }
    for (const auto& rack : racksForEveryEffect())
    {
        engine->setFxRack (rack);
        engine->params() = p;
        engine->reset();
        const Audio everything = render (*engine, events, total, 256);
        compare (everything, 3.0e-4f, "a full rack of effects on: the host's block size changes nothing that can be heard");
    }
    engine->setFxRack (FxRack());

    // and a fast LFO on the effects and the master: each value is read where a tick begins and
    // each ramp ends where the tick does, wherever the host's blocks begin and end
    ModMatrix routed = m;
    routed.add (ModSrc::Lfo1, pid::MasterVolume, 0.4f, true);
    routed.add (ModSrc::Lfo1, pid::FxfCutoff, 0.5f, true);
    routed.add (ModSrc::Lfo1, pid::DistDrive, 0.5f, true);
    routed.add (ModSrc::Lfo1, pid::ChorusDelay, 0.5f, true);
    routed.add (ModSrc::Lfo1, pid::PhaserFreq, 0.5f, true);
    routed.add (ModSrc::Lfo1, pid::EqMidGain, 0.5f, true);
    routed.add (ModSrc::Lfo1, pid::DelayMix, 0.5f, true);
    engine->setModMatrix (routed);
    p[lfoParam (0, LfoP::Rate)] = 25.0f;
    engine->params() = p;
    engine->reset();
    const Audio modulated = render (*engine, events, total, 256);
    compare (modulated, 3.0e-4f, "an LFO on the effects and the master: the host's block size changes nothing that can be heard");
    engine->setModMatrix (ModMatrix());
}

// The reverb does what its comments say: a centred sound's tail is as loud on both sides, below
// 150 Hz the tail is mono, no line is read before the shortest one has filled (at any sample rate,
// with SIZE and MOD at their largest), and the tail dies away by 60 dB in about DECAY seconds.
void reverb()
{
    struct Wet { std::vector<float> l, r; };
    const auto play = [] (float rate, std::vector<float> l, std::vector<float> r, ParamValues& p)
    {
        ReverbFx rv;
        rv.prepare (rate);
        for (size_t at = 0; at < l.size(); at += 64)
        {
            const int n = (int) std::min<size_t> (64, l.size() - at);
            rv.process (l.data() + at, r.data() + at, n, p.v);
        }
        return Wet { std::move (l), std::move (r) };
    };
    const auto rmsOf = [] (const std::vector<float>& x, size_t from)
    {
        double sum = 0.0;
        for (size_t i = from; i < x.size(); ++i) sum += (double) x[i] * x[i];
        return std::sqrt (sum / (double) (x.size() - from));
    };

    ParamValues p;
    p[pid::ReverbMix] = 1.0f;                                   // the tail alone
    const size_t n = 4 * 48000;

    // a centred tone, held, at several pitches
    double worst = 0.0;
    for (double f : { 82.4, 146.8, 220.0, 440.0, 880.0, 1760.0 })
    {
        std::vector<float> x (n);
        for (size_t i = 0; i < n; ++i) x[i] = 0.3f * (float) std::sin (2.0 * kPi * f * (double) i / 48000.0);
        const Wet w = play (48000.0f, x, x, p);
        worst = std::max (worst, std::abs (20.0 * std::log10 (rmsOf (w.l, n / 2) / rmsOf (w.r, n / 2))));
    }
    expect (worst < 0.2, "the reverb of a centred tone is as loud on the left as on the right", "out by up to " + num (worst) + " dB");

    // two unrelated noises: below 150 Hz the tail is the same on both sides
    {
        std::mt19937 gen (7);
        std::normal_distribution<float> noise (0.0f, 0.2f);
        std::vector<float> a (n), b (n);
        for (size_t i = 0; i < n; ++i) { a[i] = noise (gen); b[i] = noise (gen); }
        const Wet w = play (48000.0f, a, b, p);
        // what is left of the sum and of the difference after four one-pole low-passes at 40 Hz
        const double c = 1.0 - std::exp (-2.0 * kPi * 40.0 / 48000.0);
        double sumLp[4] {}, diffLp[4] {}, sumE = 0.0, diffE = 0.0;
        for (size_t i = 0; i < n; ++i)
        {
            double x = (double) w.l[i] + w.r[i], y = (double) w.l[i] - w.r[i];
            for (int k = 0; k < 4; ++k) { sumLp[k] += c * (x - sumLp[k]); x = sumLp[k]; diffLp[k] += c * (y - diffLp[k]); y = diffLp[k]; }
            if (i > n / 2) { sumE += x * x; diffE += y * y; }
        }
        const double side = 10.0 * std::log10 (diffE / sumE);
        expect (side < -20.0, "below 150 Hz the reverb's tail is mono", "what differs between the sides is " + num (side) + " dB against what they share");
    }

    // an impulse, SIZE and MOD at the top: the first 40 ms are silent (the shortest line is 44 ms)
    ParamValues big;
    big[pid::ReverbMix] = 1.0f; big[pid::ReverbSize] = 1.0f; big[pid::ReverbMod] = 1.0f; big[pid::ReverbPredelay] = 0.0f;
    for (float rate : { 44100.0f, 48000.0f, 52450.0f, 61200.0f, 96000.0f, 352800.0f, 384000.0f })
    {
        const size_t len = (size_t) (rate * 0.8f), at = (size_t) (rate * 0.44f);
        std::vector<float> x (len, 0.0f);
        x[at] = 1.0f;
        const Wet w = play (rate, x, x, big);
        float early = 0.0f, later = 0.0f;
        for (size_t i = at; i < len; ++i)
            (i < at + (size_t) (0.04f * rate) ? early : later) = std::max ({ i < at + (size_t) (0.04f * rate) ? early : later, std::abs (w.l[i]), std::abs (w.r[i]) });
        expect (early < 1.0e-6f && later > 1.0e-3f, "with SIZE and MOD at the top, no reverb line is read too early", num (rate) + " Hz: " + num (early) + " in the first 40 ms");
    }

    // a burst of noise: the time the tail takes to fall by 60 dB (from its fall between -5 and -35 dB)
    for (float decay : { 1.0f, 2.5f, 6.0f })
    {
        ParamValues q;
        q[pid::ReverbMix] = 1.0f; q[pid::ReverbDecay] = decay; q[pid::ReverbDamp] = 0.0f; q[pid::ReverbMod] = 0.0f;
        q[pid::ReverbLowCut] = 20.0f; q[pid::ReverbHighCut] = 20000.0f; q[pid::ReverbPredelay] = 0.0f;
        const size_t len = (size_t) (48000.0f * (decay * 1.5f + 1.0f));
        std::mt19937 gen (3);
        std::normal_distribution<float> noise (0.0f, 0.2f);
        std::vector<float> x (len, 0.0f);
        for (size_t i = 0; i < 480; ++i) x[i] = noise (gen);
        const Wet w = play (48000.0f, x, x, q);
        std::vector<double> left (len);
        double acc = 0.0;
        for (size_t i = len; i-- > 0;) { acc += (double) w.l[i] * w.l[i] + (double) w.r[i] * w.r[i]; left[i] = acc; }
        double t5 = -1.0, t35 = -1.0;
        for (size_t i = 0; i < len && t35 < 0.0; ++i)
        {
            const double db = 10.0 * std::log10 (left[i] / left[0]);
            if (t5 < 0.0 && db < -5.0) t5 = (double) i / 48000.0;
            if (db < -35.0) t35 = (double) i / 48000.0;
        }
        const double rt60 = 2.0 * (t35 - t5);
        expect (t5 >= 0.0 && std::abs (rt60 / decay - 1.0) < 0.15, "the reverb's tail falls by 60 dB in about DECAY", "DECAY " + num (decay) + " s: " + num (rt60) + " s");
    }
}

// An oscillator with DIRECT on skips both filters: it sounds as if the filters were off.
void oscDirect()
{
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());

    ParamValues p;
    p[oscParam (0, OscP::PhaseRand)] = 0.0f;
    const auto play = [&] (bool filterOn, bool direct)
    {
        p[filterParam (0, FltP::On)] = filterOn ? 1.0f : 0.0f;
        p[filterParam (0, FltP::Cutoff)] = 200.0f;
        p[filterParam (0, FltP::Res)] = 0.0f;
        p[oscParam (0, OscP::Direct)] = direct ? 1.0f : 0.0f;
        engine->params() = p;
        engine->reset();
        return render (*engine, { on (0, 72) }, 24000);
    };

    const Audio dry = play (false, false), filtered = play (true, false), direct = play (true, true);
    expect (filtered.rms (4800) < 0.5 * dry.rms (4800), "a low filter darkens the oscillator",
            "rms " + num (filtered.rms (4800)) + " against " + num (dry.rms (4800)));
    expect (direct.l == dry.l && direct.r == dry.r, "DIRECT sends the oscillator past the filter",
            "rms " + num (direct.rms (4800)) + " against " + num (dry.rms (4800)));

    // DIRECT switched while a note sounds: from the filter to the output over a few milliseconds,
    // not in one sample (a sine, so that any step larger than its own is the switch's)
    engine->setResources (resources ("Sine"));
    p[filterParam (0, FltP::On)] = 1.0f;
    p[oscParam (0, OscP::Direct)] = 0.0f;
    engine->params() = p;
    engine->reset();
    const Audio before = render (*engine, { on (0, 72) }, 24000);
    p[oscParam (0, OscP::Direct)] = 1.0f;
    engine->params() = p;
    const Audio after = render (*engine, {}, 4800);
    double own = 0.0, at = 0.0;
    for (size_t i = 12001; i < before.l.size(); ++i) own = std::max (own, (double) std::abs (before.l[i] - before.l[i - 1]));
    at = std::abs (after.l[0] - before.l.back());
    for (size_t i = 1; i < after.l.size(); ++i) at = std::max (at, (double) std::abs (after.l[i] - after.l[i - 1]));
    const double sineOwn = kTwoPi * 523.25 / 48000.0 * std::max ((double) dry.peak(), 1.0e-6);
    expect (at < 1.5 * std::max (own, sineOwn), "switching DIRECT in a held note does not click",
            "largest step " + num (at) + " against the sound's own " + num (std::max (own, sineOwn)));
}

void voiceLimit()
{
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());
    ParamValues p;
    p[pid::PolyVoices] = 4.0f;
    p[envParam (0, EnvP::Release)] = 0.01f;
    engine->params() = p;
    engine->reset();

    std::vector<Event> events;
    for (int i = 0; i < 24; ++i) events.push_back (on (i * 200, 40 + i));
    const Audio a = render (*engine, events, 48000);
    expect (a.finite(), "voice stealing: finite");
    expect (engine->display().activeVoices.load() <= 4, "no more voices than the limit", num (engine->display().activeVoices.load()));

    Event all; all.type = Event::AllNotesOff; all.offset = 0;
    const Audio b = render (*engine, { all }, 48000);
    expect (b.peak (24000) < 1.0e-5f, "all-notes-off silences the held notes", "peak " + num (b.peak (24000)));
    expect (engine->display().activeVoices.load() == 0, "no voices left after all-notes-off");
}

// ---------------------------------------------------------------------------------------------
// One oscillator, one voice, a note held: what the measurements below listen to.
struct Tone
{
    int quality;            // 0 = 1x, 1 = 2x, 2 = 4x
    const char* table;
    int note;
    int warpMode;
    float warp;
    float fm;               // depth of phase modulation by a sine at the same pitch, 0 for none
};

double strayTonesOf (const Tone& t, double* topEnd = nullptr)
{
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources (t.table, "Sine", "Sine"));

    ParamValues p;
    p[pid::Oversample] = (float) t.quality;
    p[pid::LimiterOn] = 0.0f;
    p[oscParam (0, OscP::UniVoices)] = 1.0f;
    p[oscParam (0, OscP::PhaseRand)] = 0.0f;
    p[oscParam (0, OscP::WarpMode)] = (float) t.warpMode;
    p[oscParam (0, OscP::Warp)] = t.warp;
    if (t.fm > 0.0f)
    {
        p[oscParam (0, OscP::XmodMode)] = (float) XmodMode::FM;
        p[oscParam (0, OscP::XmodSrc)] = (float) XmodSrc::OscB;
        p[oscParam (0, OscP::Xmod)] = t.fm;
        p[oscParam (1, OscP::On)] = 1.0f;                      // the modulator, not heard itself
        p[oscParam (1, OscP::Level)] = 0.0f;
        p[oscParam (1, OscP::UniVoices)] = 1.0f;
        p[oscParam (1, OscP::PhaseRand)] = 0.0f;
    }
    engine->params() = p;
    engine->reset();

    const Audio a = render (*engine, { on (0, t.note) }, 110000);
    return strayTones (a.l, 24000, 440.0 * std::exp2 ((t.note - 69) / 12.0), 48000.0, topEnd);
}

std::string describe (const Tone& t)
{
    const char* const qualities[] = { "1x", "2x", "4x" };
    return std::string (qualities[t.quality]) + " " + t.table + " note " + num (t.note)
         + (t.warpMode != WarpMode::None ? " warp mode " + num (t.warpMode) + " at " + num (t.warp) : std::string())
         + (t.fm > 0.0f ? " FM " + num (t.fm) : std::string());
}

// Sync restarts the wave and Flip turns it over, in no time at all, and phase modulation spreads
// the harmonics of a bright table far up. Played as they stand, all three put tones into the
// note that do not belong to it: at -30 to -45 dB before the oscillator learned better.
void cleanWarpsAndFm()
{
    const Tone tones[] = {
        { 1, "Saw",    48, WarpMode::Sync, 0.41f, 0.0f }, { 1, "Saw",    60, WarpMode::Sync, 0.41f, 0.0f }, { 1, "Saw",  72, WarpMode::Sync, 0.41f, 0.0f },
        { 1, "Vowels", 55, WarpMode::Sync, 0.23f, 0.0f }, { 1, "Sine",   60, WarpMode::Sync, 0.61f, 0.0f },
        { 1, "Saw",    48, WarpMode::Flip, 0.23f, 0.0f }, { 1, "Saw",    60, WarpMode::Flip, 0.23f, 0.0f }, { 1, "Saw",  72, WarpMode::Flip, 0.23f, 0.0f },
        { 1, "Vowels", 55, WarpMode::Flip, 0.61f, 0.0f }, { 1, "Sine",   60, WarpMode::Flip, 0.41f, 0.0f },
        { 1, "Saw",    48, WarpMode::None, 0.0f,  0.5f }, { 1, "Saw",    60, WarpMode::None, 0.0f,  0.5f }, { 1, "Saw",  72, WarpMode::None, 0.0f,  0.5f },
        { 1, "Vowels", 55, WarpMode::None, 0.0f,  0.3f }, { 1, "Saw",    60, WarpMode::None, 0.0f,  1.0f },
        { 1, "Saw",    60, WarpMode::SyncSmooth, 0.41f, 0.0f },
        { 0, "Saw",    48, WarpMode::Sync, 0.41f, 0.0f }, { 0, "Saw",    48, WarpMode::Flip, 0.23f, 0.0f }, { 0, "Saw",  48, WarpMode::None, 0.0f,  0.5f },
        { 2, "Saw",    72, WarpMode::Sync, 0.41f, 0.0f }, { 2, "Saw",    72, WarpMode::Flip, 0.23f, 0.0f }, { 2, "Saw",  72, WarpMode::None, 0.0f,  0.5f },
    };
    for (const Tone& t : tones)
    {
        // They measure -83 to -105 dB. Without oversampling there is less room to work in.
        const double strays = strayTonesOf (t), limit = t.quality == 0 ? -70.0 : -80.0;
        expect (strays < limit, "Sync, Flip and FM add no tones of their own", describe (t) + ": " + num (strays) + " dB");
    }

    // The cure is not to dull the sound. What 2x plays above 5 kHz is what 4x plays.
    for (const int mode : { (int) WarpMode::Sync, (int) WarpMode::Flip })
        for (const int note : { 48, 72 })
        {
            double at2x = 0.0, at4x = 0.0;
            strayTonesOf ({ 1, "Saw", note, mode, 0.41f, 0.0f }, &at2x);
            strayTonesOf ({ 2, "Saw", note, mode, 0.41f, 0.0f }, &at4x);
            expect (std::abs (at2x - at4x) < 0.5, "Sync and Flip keep their top end", "warp mode " + num (mode) + " note " + num (note) + ": " + num (at2x - at4x) + " dB");
        }

    // Phase modulation costs a bright table some of its harmonics. A modulator that is switched
    // off must cost it none: the note sounds as it does with the modulation at nothing.
    Audio fromNothing[2];
    for (int pass = 0; pass < 2; ++pass)
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (48000.0);
        engine->setResources (resources ("Saw", "Sine", "Sine"));
        ParamValues p;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[oscParam (0, OscP::XmodMode)] = (float) XmodMode::FM;
        p[oscParam (0, OscP::XmodSrc)] = (float) XmodSrc::OscB;
        p[oscParam (0, OscP::Xmod)] = pass == 0 ? 0.0f : 0.8f;
        p[oscParam (1, OscP::On)] = 0.0f;
        engine->params() = p;
        engine->reset();
        fromNothing[pass] = render (*engine, { on (0, 48) }, 24000);
    }
    expect (fromNothing[0].rms() > 0.01 && fromNothing[0].l == fromNothing[1].l && fromNothing[0].r == fromNothing[1].r,
            "FM from an oscillator that is switched off changes nothing");
}

// New wavetables or samples can arrive while notes sound. Every voice is then told to work out
// its modulation afresh at once, in the middle of audio it had made ahead, and used to drop the
// rest of that audio: a hole of up to 15 samples in every note. The same tables handed over
// again must change nothing.
void tableSwap()
{
    for (const int quality : { 0, 1 })
        for (const int block : { 37, 256, 441 })
        {
            const int total = 4800;
            Audio out[2];
            for (int pass = 0; pass < 2; ++pass)
            {
                auto engine = std::make_unique<Engine>();
                engine->prepare (48000.0);
                const auto res = resources ("Sine");
                engine->setResources (res);
                ParamValues p;
                p[pid::Oversample] = (float) quality;
                p[pid::LimiterOn] = 0.0f;
                p[oscParam (0, OscP::PhaseRand)] = 0.0f;
                engine->params() = p;
                engine->reset();

                out[pass].l.assign ((size_t) total, 0.0f);
                out[pass].r.assign ((size_t) total, 0.0f);
                const Event note = on (0, 69);
                Transport tr;
                for (int pos = 0; pos < total; pos += block)
                {
                    if (pass == 1 && pos >= 2000 && pos < 2000 + block)
                        engine->setResources (std::make_shared<Resources> (*res));      // the same tables and samples, as a new set
                    engine->process (out[pass].l.data() + pos, out[pass].r.data() + pos, std::min (block, total - pos), pos == 0 ? &note : nullptr, pos == 0 ? 1 : 0, tr);
                }
            }

            float worst = 0.0f;
            for (int i = 0; i < total; ++i)
                worst = std::max ({ worst, std::abs (out[1].l[(size_t) i] - out[0].l[(size_t) i]), std::abs (out[1].r[(size_t) i] - out[0].r[(size_t) i]) });
            expect (out[0].peak() > 0.05f && worst <= 1.0e-4f * out[0].peak(), "new tables arriving leave no hole in a held note",
                    "quality " + num (quality) + " block " + num (block) + ": differs by " + num (worst) + " of a peak of " + num (out[0].peak()));
        }
}

// Density times size is how many grains sound at once. A voice has room for 48, and past that
// the level used to fall by up to 5 dB: every grain was turned down for company that never came.
void granularDensity()
{
    const auto level = [] (float size, float density)
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (48000.0);
        engine->setResources (resources());
        ParamValues p;
        p[pid::LimiterOn] = 0.0f;
        p[oscParam (0, OscP::Type)] = (float) OscType::Granular;
        p[oscParam (0, OscP::GrnSize)] = size;
        p[oscParam (0, OscP::GrnDensity)] = density;
        p[oscParam (0, OscP::GrnSpray)] = 0.5f;
        engine->params() = p;
        engine->reset();
        const Audio a = render (*engine, { on (0, 60) }, 48000 * 6);
        return 20.0 * std::log10 (a.rms (48000 * 2) + 1.0e-12);
    };

    for (const float size : { 0.5f, 1.0f })
    {
        const double sparse = level (size, 20.0f), dense = level (size, 200.0f);
        expect (sparse > -60.0 && std::abs (dense - sparse) < 1.0, "granular holds its level however dense the grains",
                "size " + num (size) + " s: " + num (sparse) + " dB at 20 grains a second, " + num (dense) + " dB at 200");
    }
}

// Random settings for every parameter, random routes, random notes. Whatever the patch, the
// output has to stay finite and (with the limiter on) inside full scale.
// ---------------------------------------------------------------------------------------------
// Step sequencers
// ---------------------------------------------------------------------------------------------
void sequencers()
{
    // ---- the pattern and the playing order ----
    SeqSettings s;
    s.steps = 4;
    auto indices = [&s] (int count)
    {
        std::string out;
        for (int k = 0; k < count; ++k) out += std::to_string (seqIndex (k, s, 1u));
        return out;
    };
    s.dir = SeqDir::Forward;  expect (indices (6) == "012301", "forward order", indices (6));
    s.dir = SeqDir::Backward; expect (indices (6) == "032103", "backward order", indices (6));
    s.dir = SeqDir::PingPong; expect (indices (8) == "01232101", "ping-pong order", indices (8));
    s.dir = SeqDir::Forward; s.start = 2;
    expect (indices (4) == "2301", "START moves where the pattern begins", indices (4));
    s.start = 0;
    s.dir = SeqDir::Random;
    {
        bool inRange = true, varied = false;
        for (int k = 0; k < 200; ++k)
        {
            const int i = seqIndex (k, s, 77u);
            inRange = inRange && i >= 0 && i < 4;
            varied = varied || i != seqIndex (0, s, 77u);
        }
        expect (inRange && varied, "random order stays inside the pattern and moves");
    }
    s.dir = SeqDir::Forward;

    SeqPattern pat = SeqPattern::blank();
    pat.value[0] = -1.0f; pat.value[1] = -0.25f; pat.value[2] = 0.5f; pat.value[3] = 1.0f;

    {
        SeqState st; st.trigger (5u);
        bool exact = true;
        for (int k = 0; k < 9; ++k)
            exact = exact && std::abs (st.evaluate (k + 0.5, true, pat, s) - pat.value[k % 4]) < 1.0e-6f;
        expect (exact, "inside a step the output is that step's value");
    }

    // swing: even steps last 1 + swing, odd steps 1 - swing
    {
        float frac = 0.0f;
        const int64_t a = SeqState::split (0.5, 0.5f, frac);
        expect (a == 0 && std::abs (frac - 1.0f / 3.0f) < 1.0e-5f, "swing lengthens even steps", num ((double) frac));
        const int64_t b = SeqState::split (1.6, 0.5f, frac);
        expect (b == 1 && std::abs (frac - 0.2f) < 1.0e-5f, "swing shortens odd steps", num ((double) frac));
        const int64_t c = SeqState::split (2.2, 0.5f, frac);
        expect (c == 2, "swing keeps pairs of steps on the grid");
    }

    // glide: only into steps with their slide on, reaching the value by GLIDE of the step
    {
        SeqPattern g = pat;
        g.slide[1] = true;
        SeqSettings gs = s; gs.glide = 0.5f;
        SeqState st; st.trigger (5u);
        st.evaluate (0.5, true, g, gs);
        const float mid = st.evaluate (1.25, true, g, gs);
        const float after = st.evaluate (1.75, true, g, gs);
        const float hard = st.evaluate (2.1, true, g, gs);
        expect (mid > -1.0f && mid < -0.25f, "a slide moves between the two values", num (mid));
        expect (std::abs (after + 0.25f) < 1.0e-6f, "a slide has arrived after GLIDE of the step", num (after));
        expect (std::abs (hard - 0.5f) < 1.0e-6f, "a step without slide jumps at once", num (hard));
    }

    // chance: a step that does not fire holds the step before it
    {
        SeqPattern c = pat;
        c.chance[1] = 0.0f;
        SeqState st; st.trigger (5u);
        st.evaluate (0.5, true, c, s);
        expect (std::abs (st.evaluate (1.5, true, c, s) + 1.0f) < 1.0e-6f, "a step with no chance keeps the value before it");
        SeqPattern none = pat;
        for (auto& v : none.chance) v = 0.0f;
        SeqState quiet; quiet.trigger (5u);
        expect (std::abs (quiet.evaluate (2.5, true, none, s)) < 1.0e-6f, "with nothing firing the output rests at zero");
    }

    // One Shot plays the steps once and holds the last
    {
        SeqSettings o = s; o.mode = SeqMode::OneShot;
        SeqState st; st.trigger (5u);
        expect (std::abs (st.evaluate (100.0, true, pat, o) - 1.0f) < 1.0e-6f && st.index == 3, "One Shot holds the last step");
    }

    // playing on or jumping to a step gives the same result, with chance and random order, also
    // with chances so low that long runs of steps do not fire (a held value used to last for ever
    // when played on, and two cycles when jumped to)
    for (const float chance : { 0.5f, 0.2f, 0.05f })
    {
        SeqPattern c = pat;
        for (int i = 0; i < 4; ++i) c.chance[i] = chance;
        SeqSettings r = s; r.dir = SeqDir::Random;
        SeqState played; played.trigger (99u);
        int differ = 0;
        for (int k = 0; k < 800; ++k)
        {
            const float v = played.evaluate (k + 0.5, false, c, r);
            SeqState jumped; jumped.trigger (99u);
            differ += std::abs (jumped.evaluate (k + 0.5, false, c, r) - v) < 1.0e-6f ? 0 : 1;
        }
        expect (differ == 0, "a step comes out the same whether played to or jumped to",
                "chance " + std::to_string (chance) + ": " + std::to_string (differ) + " of 800 differ");
    }

    // ---- in the engine ----
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());
    const double sr = 48000.0;

    ParamValues p;
    p[oscParam (0, OscP::PhaseRand)] = 0.0f;
    p[envParam (0, EnvP::Attack)] = 0.0f;
    p[envParam (0, EnvP::Release)] = 0.01f;
    p[pid::AmpLevel] = 0.5f;
    p[seqParam (0, SeqP::Steps)] = 2.0f;
    p[seqParam (0, SeqP::Sync)] = 0.0f;
    p[seqParam (0, SeqP::Rate)] = 10.0f;                 // 0.1 s a step
    p[seqParam (0, SeqP::Mode)] = (float) SeqMode::Trigger;

    LfoShapes shapes;
    shapes.seq[0] = SeqPattern::blank();
    for (int i = 0; i < kMaxSeqSteps; ++i) shapes.seq[0].value[i] = i % 2 == 0 ? 1.0f : -1.0f;
    engine->setLfoShapes (shapes);

    ModMatrix m;
    m.add (ModSrc::Seq1, pid::AmpLevel, 0.5f, true);      // level 1 on even steps, 0 on odd ones
    engine->setModMatrix (m);
    engine->params() = p;
    engine->reset();

    auto window = [sr] (double from, double to) { return std::make_pair ((size_t) (from * sr), (size_t) (to * sr)); };
    {
        const Audio a = render (*engine, { on (0, 60) }, (int) (0.4 * sr));
        const auto w1 = window (0.02, 0.08), w2 = window (0.12, 0.18), w3 = window (0.22, 0.28);
        const double loud = a.rms (w1.first, w1.second), quiet = a.rms (w2.first, w2.second), again = a.rms (w3.first, w3.second);
        expect (loud > 0.01 && quiet < loud * 0.05 && again > loud * 0.8, "a sequencer on LEVEL gates the note step by step",
                num (loud) + " / " + num (quiet) + " / " + num (again));
    }

    // Per Note: each new note moves one step on
    {
        p[seqParam (0, SeqP::Mode)] = (float) SeqMode::PerNote;
        engine->params() = p;
        engine->reset();
        const int len = (int) (0.1 * sr);
        const Audio a = render (*engine, { on (0, 60), off (len, 60), on (2 * len, 60), off (3 * len, 60), on (4 * len, 60), off (5 * len, 60) }, 6 * len);
        const double first = a.rms ((size_t) (len / 4), (size_t) (len * 3 / 4));
        const double second = a.rms ((size_t) (2 * len + len / 4), (size_t) (2 * len + len * 3 / 4));
        const double third = a.rms ((size_t) (4 * len + len / 4), (size_t) (4 * len + len * 3 / 4));
        expect (first > 0.01 && second < first * 0.05 && third > first * 0.8, "Per Note moves one step for every note",
                num (first) + " / " + num (second) + " / " + num (third));

        // notes that start together share a step
        engine->reset();
        const Audio chord = render (*engine, { on (0, 60), on (0, 64), on (0, 67) }, len);
        expect (chord.rms ((size_t) (len / 4), (size_t) len) > first * 1.5, "the notes of a chord share one step");

        // so do the notes of a chord played by hand, some milliseconds apart (and not in one control tick)
        engine->reset();
        const Audio strum = render (*engine, { on (0, 60), on (37, 64), on ((int) (0.02 * sr), 67) }, len);
        expect (strum.rms ((size_t) (len / 4), (size_t) len) > first * 1.5, "the notes of a chord played 20 ms apart share one step",
                num (strum.rms ((size_t) (len / 4), (size_t) len)) + " against one note's " + num (first));

        // while a note 50 ms after the first is a note of its own, on the next (silent) step
        engine->reset();
        const Audio later = render (*engine, { on (0, 60), on ((int) (0.05 * sr), 64) }, len);
        expect (later.rms ((size_t) (len / 4), (size_t) len) < first * 1.2, "a note 50 ms later takes the next step",
                num (later.rms ((size_t) (len / 4), (size_t) len)) + " against one note's " + num (first));
    }

    // free-running and locked to the song position: the same step whichever point playback starts from
    {
        p[seqParam (0, SeqP::Mode)] = (float) SeqMode::Free;
        p[seqParam (0, SeqP::Sync)] = 1.0f;
        p[seqParam (0, SeqP::Steps)] = 7.0f;
        p[seqParam (0, SeqP::Dir)] = (float) SeqDir::Random;
        p[seqParam (0, SeqP::Swing)] = 0.3f;
        engine->params() = p;
        for (int i = 0; i < kMaxSeqSteps; ++i) shapes.seq[0].chance[i] = 0.6f;
        engine->setLfoShapes (shapes);

        Transport tr; tr.playing = true; tr.bpm = 120.0; tr.ppq = 0.0;
        bool same = true;
        for (const double endPpq : { 3.3, 7.9, 12.2 })
        {
            engine->reset();
            render (*engine, { on (0, 60) }, (int) (endPpq * 0.5 * sr), 256, tr);
            const float fromStart = engine->display().seqValue[0].load();
            const int stepFromStart = engine->display().seqStep[0].load();

            Transport late = tr; late.ppq = endPpq - 0.5;
            engine->reset();
            render (*engine, { on (0, 60) }, (int) (0.25 * sr), 256, late);
            same = same && stepFromStart == engine->display().seqStep[0].load()
                        && std::abs (fromStart - engine->display().seqValue[0].load()) < 1.0e-5f;
        }
        expect (same, "a synced free sequencer follows the song position");
    }

    // with chance and random order on, the host's block size still changes nothing
    {
        p[oscParam (1, OscP::On)] = 1.0f; p[oscParam (1, OscP::PhaseRand)] = 0.0f;
        p[filterParam (0, FltP::On)] = 1.0f;
        p[seqParam (1, SeqP::Mode)] = (float) SeqMode::Trigger;
        p[seqParam (1, SeqP::Dir)] = (float) SeqDir::PingPong;
        p[seqParam (1, SeqP::Glide)] = 0.4f;
        engine->params() = p;
        for (auto& sl : shapes.seq[1].slide) sl = true;
        for (auto& c : shapes.seq[1].chance) c = 0.7f;
        engine->setLfoShapes (shapes);
        ModMatrix mm;
        mm.add (ModSrc::Seq1, pid::AmpLevel, 0.4f, true);
        mm.add (ModSrc::Seq2, filterParam (0, FltP::Cutoff), 0.3f, true);
        // (not MASTER or an effect: those take their modulation in steps counted from the start of each
        // host block, whatever the source, so there the block size makes a small difference)
        engine->setModMatrix (mm);

        Transport tr; tr.playing = true; tr.bpm = 133.0;
        const std::vector<Event> events = { on (0, 48), on (3001, 55), off (20000, 48), on (26000, 60), off (40000, 55), off (44000, 60) };
        engine->reset();
        const Audio ref = render (*engine, events, 50000, 256, tr);
        float worst = 0.0f;
        for (int block : { 1, 33, 441, 4096 })
        {
            engine->reset();
            const Audio other = render (*engine, events, 50000, block, tr);
            for (size_t i = 0; i < other.l.size(); ++i)
                worst = std::max ({ worst, std::abs (other.l[i] - ref.l[i]), std::abs (other.r[i] - ref.r[i]) });
        }
        expect (ref.rms() > 0.005 && worst <= 1.0e-6f * ref.peak(), "sequencers do not depend on the host's block size",
                num (20.0 * std::log10 (worst / ref.peak() + 1.0e-12)) + " dB");
    }

    // A passage played again from the same place in the song, after other notes have been played:
    // the same steps fire (the dice used to come from how many notes had been played before)
    {
        for (auto& c : shapes.seq[0].chance) c = 0.5f;
        engine->setLfoShapes (shapes);
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f; p[pid::ChorusOn] = 0.0f;
        engine->params() = p;
        Transport at; at.playing = true; at.bpm = 120.0; at.ppq = 16.0;
        Transport elsewhere = at; elsewhere.ppq = 64.0;
        engine->reset();
        const Audio first = render (*engine, { on (0, 48), off (40000, 48) }, 96000, 256, at);
        render (*engine, { on (0, 50), off (4000, 50), on (5000, 52), off (9000, 52), on (9500, 53), off (12000, 53) }, 96000, 256, elsewhere);
        const Audio again = render (*engine, { on (0, 48), off (40000, 48) }, 96000, 256, at);
        float worst = 0.0f;
        for (size_t i = 0; i < first.l.size(); ++i) worst = std::max (worst, std::abs (first.l[i] - again.l[i]));
        expect (first.rms() > 0.005 && worst <= 1.0e-5f * first.peak(), "a passage with chance plays the same every time it is played",
                num (20.0 * std::log10 (worst / first.peak() + 1.0e-12)) + " dB");
    }
    engine->setModMatrix (ModMatrix());

    // with no note sounding, a free sequencer still moves what it is routed to: the effects and
    // MASTER then take the sources at rest, and those have to carry S1 / S2 as well
    const auto freeSeqValue = [&] (float macro, int samples)
    {
        ParamValues q;
        q[seqParam (0, SeqP::Mode)] = (float) SeqMode::Free;
        q[seqParam (0, SeqP::Sync)] = 0.0f;
        q[seqParam (0, SeqP::Rate)] = 1.0f;
        q[pid::Macro1] = macro;
        engine->params() = q;
        engine->setLfoShapes (LfoShapes());                  // the default ramp: every step different
        ModMatrix mm;
        mm.add (ModSrc::Macro1, seqParam (0, SeqP::Rate), 1.0f, false);
        engine->setModMatrix (mm);
        engine->reset();
        render (*engine, {}, samples);
        const float v = engine->display().seqValue[0].load();
        engine->setModMatrix (ModMatrix());
        return v;
    };
    {
        std::set<float> seen;
        for (int k = 1; k <= 6; ++k)
            seen.insert (freeSeqValue (0.0f, (int) (k * 1.1 * sr)));
        expect (seen.size() >= 5, "a free sequencer moves with no note sounding", num ((int) seen.size()) + " values in 6 steps");
    }

    // and in Free mode, routes to its RATE take effect (from the sources all voices share)
    {
        const float slow = freeSeqValue (0.0f, (int) (2.5 * sr)), fast = freeSeqValue (1.0f, (int) (2.5 * sr));
        expect (std::abs (fast - slow) > 0.05f, "a route to a free sequencer's rate takes effect", num (slow) + " / " + num (fast));
    }
}

// Every macro moves what it is routed to: a voice's filter, and MASTER, which belongs to no
// voice. (Macros 5 to 8 came in 1.2; with the engine feeding only the first four, nothing else
// in the tests noticed.)
void macros()
{
    auto engine = std::make_unique<Engine>();
    const double sr = 48000.0;
    engine->prepare (sr);
    engine->setResources (resources());

    // the level of a held note, with the macro at `value` and routed to `dest`
    const auto level = [&] (int macro, float value, int dest, float amount)
    {
        ParamValues p;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[filterParam (0, FltP::On)] = 1.0f;
        p[filterParam (0, FltP::Cutoff)] = 200.0f;
        p[filterParam (0, FltP::Res)] = 0.0f;
        p[pid::Macro1 + macro] = value;
        engine->params() = p;
        ModMatrix m;
        m.add (ModSrc::Macro1 + macro, dest, amount, false);
        engine->setModMatrix (m);
        engine->reset();
        return render (*engine, { on (0, 72) }, (int) (0.4 * sr)).rms ((size_t) (0.2 * sr));
    };

    for (int macro = 0; macro < kNumMacros; ++macro)
    {
        const std::string name = "macro " + std::to_string (macro + 1);
        const double closed = level (macro, 0.0f, filterParam (0, FltP::Cutoff), 1.0f),
                     open   = level (macro, 1.0f, filterParam (0, FltP::Cutoff), 1.0f);
        expect (closed > 1.0e-4 && open > 2.0 * closed, "a macro routed to a voice's filter opens it",
                name + ": rms " + num (closed) + " at 0, " + num (open) + " at 1");

        const double full = level (macro, 0.0f, pid::MasterVolume, -0.5f),
                     down = level (macro, 1.0f, pid::MasterVolume, -0.5f);
        expect (full > 1.0e-4 && down < 0.1 * full, "a macro routed to MASTER turns the whole sound down",
                name + ": rms " + num (full) + " at 0, " + num (down) + " at 1");
    }
    engine->setModMatrix (ModMatrix());
}

// After a prepare or a reset (a bounce, the host's Reset, the end of a bypass) an effect that is on
// is on from the first sample: the first note sounds like every later one. Every effect used to
// fade in over the first 15 ms.
void effectsFromTheStart()
{
    const auto play = [] (int delay)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources());
        ParamValues p;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[fxOnParam (Fx::Distortion)] = 1.0f;
        p[pid::DistDrive] = paramInfo (pid::DistDrive).toValue (0.8f);
        p[fxOnParam (Fx::Eq)] = 1.0f;                                   // (effects with no movement of their own)
        p[fxOnParam (Fx::Compressor)] = 1.0f;
        p[fxOnParam (Fx::Multiband)] = 1.0f;
        FxRack rack = FxRack::empty();
        for (int fx : { Fx::Distortion, Fx::Eq, Fx::Compressor, Fx::Multiband }) rack.slot[rack.count++] = (uint8_t) fx;
        e->setFxRack (rack);
        e->params() = p;
        e->reset();
        const Audio a = render (*e, { on (delay, 57) }, delay + 4800, 64);
        return std::vector<float> (a.l.begin() + delay, a.l.end());
    };
    const auto first = play (0), later = play (4800);
    float worst = 0.0f, peak = 0.0f;
    for (size_t i = 0; i < first.size(); ++i)
    {
        worst = std::max (worst, std::abs (first[i] - later[i]));
        peak = std::max (peak, std::abs (later[i]));
    }
    expect (peak > 0.01f && worst <= 1.0e-5f * peak, "effects that are on are on from the first sample after a reset",
            "a note at once differs from the same note 100 ms later by " + num (20.0 * std::log10 (worst / std::max (peak, 1.0e-9f) + 1.0e-12)) + " dB");
}

// The rack: which effects it may hold and how it is chosen, that an effect out of it does
// nothing, and that putting effects in and taking them out fades instead of clicking.

// ---- the effects that came with the rack, each on its own ---------------------------------------
// One effect in the rack, run sample-exactly in control ticks, with the song at 120 bpm.
struct OneEffect
{
    std::unique_ptr<FxChain> chain = std::make_unique<FxChain>();
    ParamValues v;
    FxRack rack = FxRack::empty();
    FxContext context;

    explicit OneEffect (int fx)
    {
        chain->prepare (48000.0);
        rack.slot[rack.count++] = (uint8_t) fx;
        v[fxOnParam (fx)] = 1.0f;
    }
    void run (Audio& a, double ppqAtStart = 0.0)
    {
        for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
        {
            const int n = (int) std::min ((size_t) kControlBlock, a.l.size() - pos);
            FxContext c = context;
            if (c.playing) c.ppq = ppqAtStart + (double) pos * c.bpm / (60.0 * 48000.0);
            chain->process (a.l.data() + pos, a.r.data() + pos, n, v.v, rack, c, kControlBlock);
        }
    }
};

Audio sine (double hz, int samples, float level = 0.5f)
{
    Audio a;
    a.l.resize ((size_t) samples);
    for (int i = 0; i < samples; ++i) a.l[(size_t) i] = level * (float) std::sin (kTwoPi * hz * i / 48000.0);
    a.r = a.l;
    return a;
}

Audio noise (int samples, uint32_t seed = 7, float level = 0.3f)
{
    Rng rng (seed);
    Audio a;
    a.l.resize ((size_t) samples); a.r.resize ((size_t) samples);
    for (int i = 0; i < samples; ++i) { a.l[(size_t) i] = level * rng.bi(); a.r[(size_t) i] = level * rng.bi(); }
    return a;
}

// The Spectral effect's steps as they were before its two sides shared one FFT (Source/Engine/
// MoreEffects.cpp at bcb5805: an FFT per side each way, the phase rebuilt from cos and sin, a pow per
// bin), but with its FFTs in double. The float cno::fft it used was 110 dB from the exact spectrum
// (its twiddles are multiplied up, and drift), the table FFT SpectralFx has now 138 dB; so against
// the old effect as it was the test would mostly measure the old effect's own error.
class PlainSpectral
{
public:
    static constexpr int kSize = 2048, kHop = 512, kBins = kSize / 2 + 1;
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        window.resize (kSize);
        for (int i = 0; i < kSize; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (kTwoPiF * (float) i / (float) kSize);
        for (int c = 0; c < 2; ++c)
        {
            in[c].assign (kSize, 0.0f); out[c].assign (kSize, 0.0f); mag[c].assign (kBins, 0.0f);
            freq[c].assign (kBins, 0.0f); lastPhase[c].assign (kBins, 0.0f); synthPhase[c].assign (kBins, 0.0f);
            fresh[c] = true; heardFor[c] = 0; held[c] = false; rising[c] = 0;
        }
        newMag.assign (kBins, 0.0f); newFreq.assign (kBins, 0.0f); spec.assign (kSize, {});
        heldLevel = 0.0; fill = pos = 0; mix.fresh = true;
    }
    void process (float* l, float* r, int n, const float* v, int ramp) noexcept
    {
        float* ch[2] = { l, r };
        mix.begin (clamp01 (v[pid::SpecMix]), ramp, n);
        for (int i = 0; i < n; ++i)
        {
            float y[2];
            for (int c = 0; c < 2; ++c) { in[c][(size_t) pos] = ch[c][i]; y[c] = out[c][(size_t) pos]; out[c][(size_t) pos] = 0.0f; }
            pos = (pos + 1) & (kSize - 1);
            if (++fill >= kHop)
            {
                fill = 0;
                const bool freeze = v[pid::SpecFreeze] > 0.5f;
                double level = 0.0;
                if (freeze && (rising[0] > 0 || rising[1] > 0 || ! held[0] || ! held[1]))
                    for (int c = 0; c < 2; ++c)
                        for (int k = 0; k < kSize; ++k)
                        {
                            const double x = (double) in[c][(size_t) ((pos + k) & (kSize - 1))] * (double) window[(size_t) k];
                            level += x * x;
                        }
                const bool louder = level > 1.2589 * heldLevel;
                bool taken = false;
                for (int c = 0; c < 2; ++c)
                {
                    const bool took = frame (c, v, louder && rising[c] > 0);
                    if (! freeze)            rising[c] = 0;
                    else if (took)           { rising[c] = (int) (sr / (float) kHop); taken = true; }
                    else if (rising[c] > 0)  --rising[c];
                }
                if (taken) heldLevel = level;
            }
            const float m = clamp01 (mix.next());
            const float dry = 1.0f - m * m, wet = m * (2.0f - m);
            for (int c = 0; c < 2; ++c) ch[c][i] = ch[c][i] * dry + y[c] * wet;
        }
        mix.end (ramp, n);
    }
private:
    bool frame (int c, const float* v, bool louder) noexcept
    {
        for (int k = 0; k < kSize; ++k)
            spec[(size_t) k] = { (double) (in[c][(size_t) ((pos + k) & (kSize - 1))] * window[(size_t) k]), 0.0 };
        fft (spec.data(), kSize, false);
        const bool freeze = v[pid::SpecFreeze] > 0.5f;
        const float blur = 0.97f * std::sqrt (clamp01 (v[pid::SpecBlur]));
        const float tilt = clamp (v[pid::SpecTilt], -1.0f, 1.0f);
        const float ratio = semisToRatio (clamp (v[pid::SpecShift], -12.0f, 12.0f));
        const bool moved = std::abs (ratio - 1.0f) > 1.0e-4f;
        const float expect = kTwoPiF * (float) kHop / (float) kSize;
        const float binHz = sr / (float) kSize;
        for (int k = 0; k < kBins; ++k)
        {
            const std::complex<float> z (spec[(size_t) k]);
            const float ph = std::arg (z);
            float dev = ph - lastPhase[c][(size_t) k] - expect * (float) k;
            dev -= kTwoPiF * std::round (dev / kTwoPiF);
            lastPhase[c][(size_t) k] = ph;
            newMag[(size_t) k] = std::abs (z);
            newFreq[(size_t) k] = expect * (float) k + dev;
        }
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
            const bool asItComes = fresh[c] || freeze;
            for (int k = 0; k < kBins; ++k)
            {
                float& m = mag[c][(size_t) k];
                m = asItComes ? newMag[(size_t) k] : newMag[(size_t) k] + blur * (m - newMag[(size_t) k]);
                freq[c][(size_t) k] = newFreq[(size_t) k];
            }
            held[c] = full;
            taken = freeze && full;
        }
        const bool keepPhase = ! moved && ! freeze;
        if (keepPhase)
            for (int k = 0; k < kBins; ++k) synthPhase[c][(size_t) k] = std::arg (std::complex<float> (spec[(size_t) k]));
        std::fill (newMag.begin(), newMag.end(), 0.0f);
        std::fill (newFreq.begin(), newFreq.end(), 0.0f);
        for (int k = 0; k < kBins; ++k)
        {
            const int to = moved ? (int) std::lround ((float) k * ratio) : k;
            if (to < 0 || to >= kBins) continue;
            const float g = tilt == 0.0f ? 1.0f : std::pow (std::max ((float) to * binHz, 20.0f) / 1000.0f, tilt);
            newMag[(size_t) to] += mag[c][(size_t) k] * g;
            newFreq[(size_t) to] = freq[c][(size_t) k] * (moved ? ratio : 1.0f);
        }
        for (int k = 0; k < kBins; ++k)
        {
            float& ph = synthPhase[c][(size_t) k];
            if (! keepPhase) { ph += newFreq[(size_t) k]; ph -= kTwoPiF * std::floor (ph / kTwoPiF); }
            spec[(size_t) k] = std::complex<double> (std::polar (newMag[(size_t) k], ph));
            if (k > 0 && k < kSize / 2) spec[(size_t) (kSize - k)] = std::conj (spec[(size_t) k]);
        }
        spec[0] = { spec[0].real(), 0.0 };
        spec[kSize / 2] = { spec[kSize / 2].real(), 0.0 };
        fft (spec.data(), kSize, true);
        const float scale = (2.0f / 3.0f) / (float) kSize;
        for (int k = 0; k < kSize; ++k)
            out[c][(size_t) ((pos + k) & (kSize - 1))] += (float) spec[(size_t) k].real() * window[(size_t) k] * scale;
        fresh[c] = false;
        return taken;
    }
    float sr = 48000.0f;
    std::vector<float> window, in[2], out[2], mag[2], freq[2], lastPhase[2], synthPhase[2], newMag, newFreq;
    std::vector<std::complex<double>> spec;             // (in double: see above)
    int fill = 0, pos = 0;
    bool fresh[2] { true, true };
    int heardFor[2] {};
    bool held[2] {};
    double heldLevel = 0.0;
    int rising[2] {};
    FxRamp mix;
};


// The strongest frequency in 8192 samples of one side, from `from` on (to a bin's width, 5.9 Hz).
double strongest (const std::vector<float>& x, size_t from, double* toNext = nullptr, double near = -1.0)
{
    constexpr int N = 8192;
    std::vector<std::complex<double>> b (N);
    for (int i = 0; i < N; ++i)
        b[(size_t) i] = x[from + (size_t) i] * (0.5 - 0.5 * std::cos (kTwoPi * i / N));
    fft (b.data(), N, false);
    int best = 1;
    for (int k = 1; k < N / 2; ++k) if (std::abs (b[(size_t) k]) > std::abs (b[(size_t) best])) best = k;
    if (toNext != nullptr && near > 0.0)
    {
        const int k = (int) std::lround (near * N / 48000.0);
        double m = 0.0;
        for (int j = std::max (1, k - 2); j <= k + 2; ++j) m = std::max (m, std::abs (b[(size_t) j]));
        *toNext = 20.0 * std::log10 (m / std::abs (b[(size_t) best]) + 1e-12);
    }
    // between bins: the peak of a parabola through the best and its neighbours
    const double a = std::abs (b[(size_t) best - 1]), c = std::abs (b[(size_t) best]), d = std::abs (b[(size_t) best + 1]);
    const double off = (a - 2.0 * c + d) != 0.0 ? 0.5 * (a - d) / (a - 2.0 * c + d) : 0.0;
    return ((double) best + off) * 48000.0 / N;
}

// Where the spectrum of x peaks within a semitone of `hz`, in cents from it, to about 0.01 cent:
// the spectrum of all of x, worked out at each frequency tried (x should have died away by its end).
double peakCents (const std::vector<float>& x, double rate, double hz)
{
    const auto level = [&] (double cents)
    {
        const double w = kTwoPi * hz * std::exp2 (cents / 1200.0) / rate;
        const std::complex<double> turn (std::cos (w), -std::sin (w));
        std::complex<double> at (1.0, 0.0), sum (0.0, 0.0);
        for (size_t i = 0; i < x.size(); ++i)
        {
            sum += (double) x[i] * at;
            at *= turn;
            if ((i & 1023) == 1023) at /= std::abs (at);
        }
        return std::abs (sum);
    };
    double best = -100.0, top = -1.0;
    for (double c = -100.0; c <= 100.0; c += 4.0)
        if (const double m = level (c); m > top) { top = m; best = c; }
    // golden-section search between the neighbours of the best
    const double g = 0.5 * (std::sqrt (5.0) - 1.0);
    double a = best - 4.0, b = best + 4.0, c1 = b - g * (b - a), c2 = a + g * (b - a), f1 = level (c1), f2 = level (c2);
    for (int i = 0; i < 40; ++i)
    {
        if (f1 > f2) { b = c2; c2 = c1; f2 = f1; c1 = b - g * (b - a); f1 = level (c1); }
        else         { a = c1; c1 = c2; f1 = f2; c2 = a + g * (b - a); f2 = level (c2); }
    }
    return 0.5 * (a + b);
}

void newEffects()
{
    // every effect, every setting not a number or endless, alone and all at once: the sound stays a number
    // (the engine hands effects only values inside their ranges; these must not need that)
    for (int fx = kFxLegacy; fx < Fx::Count; ++fx)
    {
        bool ok = true;
        for (const float bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
                                 -std::numeric_limits<float>::infinity(), 1.0e30f })
        {
            for (int id = fxOnParam (fx) + 1; id <= fxOnParam (fx) + fxParamCount (fx); ++id)
            {
                OneEffect e (fx);
                if (id < fxOnParam (fx) + fxParamCount (fx)) e.v[id] = bad;
                else for (int k = fxOnParam (fx) + 1; k < id; ++k) e.v[k] = bad;
                e.context.playing = true;
                Audio a = noise (4800);
                e.run (a);
                ok = ok && a.finite();
            }
        }
        expect (ok, "a setting that is not a number, or endless, leaves the sound a number", fxName (fx));
    }

    // silence in, silence out, and a level near the input's at the settings a new sound has
    for (int fx = kFxLegacy; fx < Fx::Count; ++fx)
    {
        OneEffect e (fx);
        Audio quiet; quiet.l.assign (48000, 0.0f); quiet.r = quiet.l;
        e.run (quiet);
        expect (quiet.peak() == 0.0f, "silence in, silence out", fxName (fx));

        // (on a saw, whose overtones fall away as most music's do)
        OneEffect f (fx);
        Audio a = sine (110.0, 48000), dry;
        for (size_t i = 0; i < a.l.size(); ++i) a.l[i] = a.r[i] = 0.4f * (2.0f * (float) std::fmod (110.0 * (double) i / 48000.0, 1.0) - 1.0f);
        dry = a;
        f.run (a);
        const double db = 20.0 * std::log10 (a.rms (12000) / dry.rms (12000));
        expect (std::abs (db) < 6.0, "as a new sound has it, the level stays near the input's", std::string (fxName (fx)) + ": " + num (db) + " dB");
    }

    // Stereo: no width is mono; mono below 200 Hz takes the bass out of the sides only
    {
        OneEffect e (Fx::Stereo);
        e.v[pid::StereoWidth] = 0.0f;
        Audio a = noise (9600);
        e.run (a);
        float worst = 0.0f;
        for (size_t i = 0; i < a.l.size(); ++i) worst = std::max (worst, std::abs (a.l[i] - a.r[i]));
        expect (worst < 1.0e-6f, "Stereo: no width leaves both sides the same");

        const auto sideLevel = [] (double hz)
        {
            OneEffect m (Fx::Stereo);
            m.v[pid::StereoMono] = 200.0f;
            Audio s = sine (hz, 48000);
            for (auto& x : s.r) x = -x;                                     // all side
            m.run (s);
            return 20.0 * std::log10 (s.rms (24000) / (0.5 / std::sqrt (2.0)));
        };
        expect (sideLevel (50.0) < -20.0 && std::abs (sideLevel (2000.0)) < 0.5, "Stereo: Mono Below takes only the bass out of the sides",
                num (sideLevel (50.0)) + " dB at 50 Hz, " + num (sideLevel (2000.0)) + " dB at 2 kHz");
    }

    // Shifter: every frequency moves by the same number of hertz, up or down
    for (const float by : { 100.0f, -100.0f })
    {
        OneEffect e (Fx::Shifter);
        e.v[pid::ShiftFreq] = by; e.v[pid::ShiftMix] = 1.0f;
        Audio a = sine (1000.0, 24000);
        e.run (a);
        double image = 0.0;
        const double f = strongest (a.l, 12000, &image, 1000.0 - by);
        expect (std::abs (f - (1000.0 + by)) < 8.0 && image < -30.0, "Shifter: a 1 kHz tone comes out moved by the setting",
                num (by) + " Hz: strongest at " + num (f) + " Hz, mirror image " + num (image) + " dB");
    }

    // Pitch: up an octave doubles the frequency
    {
        OneEffect e (Fx::Pitch);
        e.v[pid::PitchMix] = 1.0f;
        Audio a = sine (300.0, 24000);
        e.run (a);
        const double f = strongest (a.l, 12000);
        expect (std::abs (f - 600.0) < 8.0, "Pitch: +12 semitones doubles the frequency", "strongest at " + num (f) + " Hz");
    }

    // Resonator: it rings on the key held, or on its note
    for (const bool keys : { true, false })
    {
        OneEffect e (Fx::Resonator);
        e.v[pid::ResoFollow] = keys ? (float) ResoFollow::Keys : (float) ResoFollow::Fixed;
        e.v[pid::ResoChord] = (float) ResoChord::Octave;
        e.v[pid::ResoNote] = 69.0f;
        e.v[pid::ResoMix] = 1.0f;
        e.context.numHeld = 1; e.context.heldPitch[0] = 57.0f;
        Audio a = noise (24000);
        std::fill (a.l.begin() + 960, a.l.end(), 0.0f);
        std::fill (a.r.begin() + 960, a.r.end(), 0.0f);
        e.run (a);
        const double want = keys ? 220.0 : 440.0;
        // the strings are an octave apart: the strongest is one of them
        const double f = strongest (a.l, 4800);
        const double ratio = std::log2 (f / want);
        expect (std::abs (ratio - std::round (ratio)) < 0.02, keys ? "Resonator: following the keys, it rings on the key held"
                                                                     : "Resonator: fixed, it rings on its note", "strongest at " + num (f) + " Hz");
    }

    // Resonator: its strings are in tune, low and high, dull and bright. An impulse in; the peak
    // of what rings out within a semitone of the note, found to a hundredth of a cent. At the
    // usual BRIGHT, chord Fifth: no other string has anything near the note. At BRIGHT 0 % the
    // high strings are so damped that they are broad, and every chord's other strings overlap the
    // note; Unison's four (3 and 9 cents either side of it) run together into one peak on it.
    // (The loop's DC blocker and low-pass were not made up for at the string's frequency: note 24
    // was 48 cents sharp, and at BRIGHT 0 % note 96 over a semitone.)
    for (const double rate : { 44100.0, 48000.0 })
        for (const float bright : { 0.0f, paramInfo (pid::ResoBright).def })
        {
            double worst = 0.0;
            std::string where;
            for (int note = 24; note <= 96; note += 6)
            {
                OneEffect e (Fx::Resonator);
                e.chain->prepare (rate);
                e.v[pid::ResoFollow] = (float) ResoFollow::Fixed;
                e.v[pid::ResoChord] = (float) (bright > 0.0f ? ResoChord::Fifth : ResoChord::Unison);
                e.v[pid::ResoNote] = (float) note;
                e.v[pid::ResoMix] = 1.0f;
                e.v[pid::ResoBright] = bright;
                Audio a;
                a.l.assign ((size_t) (rate * 2.5), 0.0f);
                a.l[0] = 1.0f;
                a.r = a.l;
                e.run (a);
                for (size_t i = 0; i < a.l.size(); ++i) a.l[i] += a.r[i];
                const double cents = peakCents (a.l, rate, 440.0 * std::exp2 ((note - 69) / 12.0));
                if (std::abs (cents) >= worst) { worst = std::abs (cents); where = "note " + std::to_string (note) + ": " + num (cents) + " cents"; }
            }
            expect (worst < 3.0, "Resonator: each string rings on its note, within 3 cents, from note 24 to 96",
                    num (rate) + " Hz, BRIGHT " + num (bright * 100.0f) + " %: worst " + where);
        }

    // Spectral, with nothing to do: the sound comes back as it went in, one frame late
    {
        OneEffect e (Fx::Spectral);
        e.v[pid::SpecBlur] = 0.0f; e.v[pid::SpecMix] = 1.0f;
        Audio a = noise (24000), dry = a;
        e.run (a);
        double err = 0.0, ref = 0.0;
        for (size_t i = 8192; i < a.l.size(); ++i)
        {
            const float d = dry.l[i - (size_t) SpectralFx::latency()];
            err += (a.l[i] - d) * (a.l[i] - d); ref += d * d;
        }
        expect (10.0 * std::log10 (err / ref) < -60.0, "Spectral: with nothing set it gives the sound back, one frame late",
                num (10.0 * std::log10 (err / ref)) + " dB");
    }

    // Spectral, its two sides through one FFT: what it gives is what an FFT for each side gave, as it
    // comes, tilted and blurred (Pad / Glacier), moved, frozen on a slow attack, with one side silent
    // (nothing of the other may cross into it), and moved halfway. With each bin keeping its phase
    // the two agree to within the FFTs' rounding (measured: -135 to -138 dB). Moved or frozen, each
    // bin's phase runs on by its frequency, which float holds to about 1e-4 radian per hop in the top
    // bins, and which way a build rounds it grows into a drift: the effect as it was, built at -O2
    // and at -O3, parts from itself by -46 dB (moved) and -44 dB (frozen) over these 3 s. So there
    // the test asks only for -30 dB, which a wrong phase or a side crossed would miss by far.
    {
        struct Case { const char* name; float blur, tilt, shift, freeze; bool leftOnly; int shiftAt; float shiftThen; double most; };
        const Case cases[] = {
            { "as it comes",                     0.0f,  0.0f, 0.0f, 0.0f, false, -1, 0.0f, -120.0 },
            { "blurred and tilted, as Glacier",  0.6f, -0.3f, 0.0f, 0.0f, false, -1, 0.0f, -120.0 },
            { "moved up 7 and tilted",           0.3f,  0.3f, 7.0f, 0.0f, false, -1, 0.0f,  -30.0 },
            { "frozen on a slow attack",         0.0f,  0.0f, 0.0f, 1.0f, false, -1, 0.0f,  -30.0 },
            { "left only",                       0.5f,  0.0f, 0.0f, 0.0f, true,  -1, 0.0f, -120.0 },
            { "moved down 5 halfway",            0.2f,  0.0f, 0.0f, 0.0f, false, 72000, -5.0f, -30.0 } };
        for (const auto& c : cases)
        {
            const int samples = 48000 * 3;
            Audio a = noise (samples, 11);
            for (int i = 0; i < samples; ++i)
            {
                if (c.freeze > 0.5f) { const float rise = std::min (1.0f, (float) i / 72000.0f); a.l[(size_t) i] *= rise; a.r[(size_t) i] *= rise; }
                if (c.leftOnly) a.r[(size_t) i] = 0.0f;
            }
            Audio plain = a;
            ParamValues v;
            v[pid::SpecOn] = 1.0f; v[pid::SpecMix] = 1.0f; v[pid::SpecBlur] = c.blur; v[pid::SpecTilt] = c.tilt;
            v[pid::SpecShift] = c.shift; v[pid::SpecFreeze] = c.freeze;
            ParamValues later = v;
            later[pid::SpecShift] = c.shiftThen;
            auto fast = std::make_unique<SpectralFx>();
            auto slow = std::make_unique<PlainSpectral>();
            fast->prepare (48000.0f);
            slow->prepare (48000.0f);
            for (int pos = 0; pos < samples; pos += kControlBlock)
            {
                const float* now = c.shiftAt >= 0 && pos >= c.shiftAt ? later.v : v.v;
                fast->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, now, kControlBlock);
                slow->process (plain.l.data() + pos, plain.r.data() + pos, kControlBlock, now, kControlBlock);
            }
            double err = 0.0, ref = 0.0, right = 0.0;
            for (int i = 0; i < samples; ++i)
            {
                const double dl = a.l[(size_t) i] - plain.l[(size_t) i], dr = a.r[(size_t) i] - plain.r[(size_t) i];
                err += dl * dl + dr * dr;
                ref += (double) plain.l[(size_t) i] * plain.l[(size_t) i] + (double) plain.r[(size_t) i] * plain.r[(size_t) i];
                right += (double) a.r[(size_t) i] * a.r[(size_t) i];
            }
            const double off = 10.0 * std::log10 ((err + 1.0e-30) / ref);
            expect (off < c.most, (std::string ("Spectral: one FFT for both sides gives what one per side gave, ") + c.name).c_str(),
                    num (off) + " dB from it (at most " + num (c.most) + ")");
            if (c.leftOnly)
            {
                const double crossed = 10.0 * std::log10 ((right + 1.0e-30) / ref);
                expect (crossed < -120.0, "Spectral: with the right side silent, nothing of the left crosses into it", num (crossed) + " dB");
            }
        }
    }

    // Tremolo, synced: its level follows the song position, wherever playing starts
    {
        const auto at = [] (double startBeat)
        {
            OneEffect e (Fx::Tremolo);
            e.v[pid::TremDepth] = 1.0f;
            e.context.playing = true;
            Audio a; a.l.assign (48000, 1.0f); a.r = a.l;
            e.run (a, startBeat);
            return a;
        };
        const Audio from0 = at (0.0), fromLater = at (0.75);            // three eighths in: 18000 samples
        float worst = 0.0f;
        for (size_t i = 0; i < 30000; ++i) worst = std::max (worst, std::abs (from0.l[i + 18000] - fromLater.l[i]));
        expect (worst < 1.0e-3f, "Tremolo: synced, its level is the same at the same place in the song", num (worst));
    }

    // Stutter: never by chance 0; by chance 1, the later slices of each segment repeat the first
    {
        OneEffect never (Fx::Stutter);
        never.v[pid::StutChance] = 0.0f;
        never.context.playing = true;
        Audio a = noise (48000), dry = a;
        never.run (a);
        expect (std::equal (a.l.begin(), a.l.end(), dry.l.begin()), "Stutter: by chance 0 the sound passes untouched");

        OneEffect always (Fx::Stutter);
        always.v[pid::StutChance] = 1.0f;
        always.context.playing = true;
        Audio b = noise (48000), dry2 = b;
        always.run (b);
        // a sixteenth at 120 bpm is 6000 samples; the second slice of the first segment plays the first
        float worst = 0.0f;
        for (size_t i = 6000 + 400; i < 12000 - 400; ++i) worst = std::max (worst, std::abs (b.l[i] - dry2.l[i - 6000]));
        expect (worst < 1.0e-4f, "Stutter: by chance 1 the second slice repeats the first", num (worst));
    }

    // Grains: frozen, they go on playing what they hold after the sound has stopped
    for (const bool freeze : { true, false })
    {
        OneEffect e (Fx::Grains);
        e.v[pid::GrainMix] = 1.0f; e.v[pid::GrainFb] = 0.0f;
        Audio a = noise (96000);
        e.run (a);           // fills the buffer
        e.v[pid::GrainFreeze] = freeze ? 1.0f : 0.0f;
        Audio quiet; quiet.l.assign (96000, 0.0f); quiet.r = quiet.l;
        e.run (quiet);
        const double level = quiet.rms (48000);
        expect (freeze ? level > 0.01 : level == 0.0, freeze ? "Grains: frozen, they play on after the sound stops"
                                                             : "Grains: not frozen, they fall silent after the sound stops", num (level));
    }

    // Grains, fed back: however many grains overlap, a burst dies away by 60 dB within the tail the
    // effect reports. (Many long grains reading nearly the same place used to add up to a loop gain
    // near 3: FEEDBACK 50 %, DENSITY 60, SIZE 500 ms droned on at +1 dBFS for good.)
    {
        struct Setting { float fb, density, size, spray; };
        for (const Setting s : { Setting { 0.9f, 60.0f, 500.0f, 0.3f }, Setting { 0.9f, 60.0f, 500.0f, 0.0f },
                                 Setting { 0.5f, 60.0f, 500.0f, 0.3f }, Setting { 0.9f, 30.0f, 200.0f, 0.3f } })
        {
            OneEffect e (Fx::Grains);
            e.v[pid::GrainMix] = 1.0f; e.v[pid::GrainFb] = s.fb; e.v[pid::GrainDensity] = s.density;
            e.v[pid::GrainSize] = s.size; e.v[pid::GrainSpray] = s.spray;
            const double tail = FxChain::tailSeconds (e.v.v, e.rack, e.context.bpm);
            const size_t burst = 24000, end = burst + (size_t) (tail * 48000.0);
            Audio a = noise ((int) end, 11, 0.5f);
            std::fill (a.l.begin() + (long) burst, a.l.end(), 0.0f);
            std::fill (a.r.begin() + (long) burst, a.r.end(), 0.0f);
            e.run (a);
            const float loudest = a.peak(), last = a.peak (end - 4800);
            expect (a.finite() && loudest > 0.05f && last <= 1.0e-3f * loudest, "Grains: fed back, a burst dies away by 60 dB within the tail reported",
                    "FEEDBACK " + num (s.fb * 100.0f) + " %, DENSITY " + num (s.density) + ", SIZE " + num (s.size) + " ms, SPRAY " + num (s.spray * 100.0f)
                        + " %: the last 100 ms of " + num (tail) + " s peak " + num (20.0 * std::log10 (last / loudest + 1.0e-12)) + " dB");
        }
    }

    // Transient: Attack lifts the start of a hit, Sustain lowers its tail
    {
        const auto hit = [] (float attack, float sustain)
        {
            OneEffect e (Fx::Transient);
            e.v[pid::TransAttack] = attack; e.v[pid::TransSustain] = sustain;
            Audio a = sine (200.0, 24000);
            for (size_t i = 0; i < a.l.size(); ++i) a.l[i] = a.r[i] = a.l[i] * std::exp (-(float) i / 6000.0f);
            e.run (a);
            return a;
        };
        const Audio plain = hit (0.0f, 0.0f), punch = hit (1.0f, -1.0f);
        expect (punch.rms (0, 480) > plain.rms (0, 480) * 1.6 && punch.rms (9600, 19200) < plain.rms (9600, 19200) * 0.7,
                "Transient: Attack lifts the start of a hit and Sustain lowers its tail",
                num (punch.rms (0, 480) / plain.rms (0, 480)) + " at the start, " + num (punch.rms (9600, 19200) / plain.rms (9600, 19200)) + " in the tail");
    }
}

// The effects that came with the rack, with what changes from one control tick to the next: a
// setting moved at every tick glides across the tick instead of jumping where it begins.
void newEffectsGlide()
{
    // Each effect's setting that it glides (its MIX, or what does the most), moved from one end to
    // the other at every tick (16 samples): the steepest step from one sample to the next where a
    // tick begins is no steeper than within the ticks. A setting that jumped where each tick
    // begins would make all of its change there, in one step.
    struct Glided { int fx, id; float lo, hi; };
    const Glided glided[] = {
        { Fx::Stereo, pid::StereoWidth, 0.0f, 2.0f },  { Fx::Tremolo, pid::TremDepth, 0.0f, 1.0f },
        { Fx::Rotary, pid::RotMix, 0.0f, 1.0f },       { Fx::Tape, pid::TapeMix, 0.0f, 1.0f },
        { Fx::Lofi, pid::LofiMix, 0.0f, 1.0f },        { Fx::Transient, pid::TransOut, -24.0f, 12.0f },
        { Fx::Shifter, pid::ShiftMix, 0.0f, 1.0f },    { Fx::Pitch, pid::PitchMix, 0.0f, 1.0f },
        { Fx::Vowel, pid::VowelMix, 0.0f, 1.0f },      { Fx::Grains, pid::GrainMix, 0.0f, 1.0f },
        { Fx::Stutter, pid::StutMix, 0.0f, 1.0f },     { Fx::Resonator, pid::ResoMix, 0.0f, 1.0f },
        { Fx::Spectral, pid::SpecMix, 0.0f, 1.0f } };
    static_assert (std::size (glided) == Fx::Count - kFxLegacy, "one for each effect that came with the rack");
    for (const Glided& g : glided)
    {
        OneEffect e (g.fx);
        e.context.playing = true;
        e.v[pid::StutChance] = 1.0f;                                // (so that the stutter is heard)
        Audio a;                                                    // (the sides differ, for Stereo)
        for (int i = 0; i < 72000; ++i)
        {
            a.l.push_back (0.5f * (float) std::sin (kTwoPi * 220.0 * i / 48000.0));
            a.r.push_back (0.5f * (float) std::sin (kTwoPi * 331.0 * i / 48000.0));
        }
        for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
        {
            e.v[g.id] = (pos / kControlBlock) % 2 == 0 ? g.lo : g.hi;
            FxContext c = e.context;
            c.ppq = (double) pos * c.bpm / (60.0 * 48000.0);
            e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, c, kControlBlock);
        }
        float atTick = 0.0f, within = 0.0f;
        for (size_t i = 24000; i < a.l.size(); ++i)
        {
            const float step = std::max (std::abs (a.l[i] - a.l[i - 1]), std::abs (a.r[i] - a.r[i - 1]));
            float& steepest = i % kControlBlock == 0 ? atTick : within;
            steepest = std::max (steepest, step);
        }
        expect (a.finite() && within > 0.0f && atTick <= 1.5f * within, "a setting moved at every tick glides across the tick: no step where it begins",
                std::string (fxName (g.fx)) + ", " + paramInfo (g.id).name + ": steepest " + num (atTick) + " where a tick begins, "
                    + num (within) + " within");
    }
}

// Vowel's formants and the EQ's mid band, retuned at every tick by a square LFO: they follow it
// and stay about as loud as they are held still. (As direct-form biquads they pumped energy into
// themselves: Vowel at RES 100 % ran up to the output guard, which silenced the note, and the EQ
// ran away to infinity at 22.05 kHz.)
void filtersUnderFastModulation()
{
    // One effect at `rate`, playing noise, with the setting `id` switched between lo and hi by a
    // square wave at `hz` (0: held at lo): its loudest sample after the first tenth of a second.
    const auto loudest = [] (double rate, int fx, int id, float lo, float hi, double hz, ParamValues v)
    {
        FxChain chain;
        chain.prepare (rate);
        FxRack rack = FxRack::empty();
        rack.slot[rack.count++] = (uint8_t) fx;
        v[fxOnParam (fx)] = 1.0f;
        const FxContext context;
        std::mt19937 rng (5);
        std::uniform_real_distribution<float> noise (-0.3f, 0.3f);
        float l[kControlBlock], r[kControlBlock], peak = 0.0f;
        double phase = 0.0;
        for (long done = 0; done < (long) (rate * 1.5); done += kControlBlock)
        {
            v[id] = hz > 0.0 && std::fmod (phase, 1.0) >= 0.5 ? hi : lo;
            phase += hz * kControlBlock / rate;
            for (int i = 0; i < kControlBlock; ++i) { l[i] = noise (rng); r[i] = noise (rng); }
            chain.process (l, r, kControlBlock, v.v, rack, context, kControlBlock);
            for (int i = 0; i < kControlBlock; ++i)
            {
                if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) return std::numeric_limits<float>::infinity();
                if (done > (long) (rate * 0.1)) peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) });
            }
        }
        return peak;
    };
    const auto check = [&] (const char* what, double rate, int fx, int id, float lo, float hi, const ParamValues& v, float allowedDb)
    {
        const float still = std::max (loudest (rate, fx, id, lo, lo, 0.0, v), loudest (rate, fx, id, hi, hi, 0.0, v));
        float worst = 0.0f;
        double at = 0.0;
        for (const double hz : { 23.0, 44.0, 56.0, 65.0, 79.0, 85.0, 100.0 })
            if (const float p = loudest (rate, fx, id, lo, hi, hz, v); ! (p <= worst)) { worst = p; at = hz; }
        expect (std::isfinite (worst) && worst <= still * std::pow (10.0f, allowedDb / 20.0f),
                "a filter effect swept by a square LFO stays about as loud as held still",
                std::string (what) + " at " + num (rate) + " Hz: " + num (20.0 * std::log10 (worst / still)) + " dB over held still, at a "
                    + num (at) + " Hz square (" + num (allowedDb) + " allowed)");
    };

    for (const double rate : { 22050.0, 48000.0, 96000.0 })
    {
        ParamValues vowel;
        vowel[pid::VowelRes] = 1.0f;
        vowel[pid::VowelVowel] = 2.0f;                              // (I: its formants are the farthest apart)
        check ("Vowel, SHIFT -12 <-> +12, RES 100 %", rate, Fx::Vowel, pid::VowelShift, -12.0f, 12.0f, vowel, 6.0f);

        // Near the top of a 22.05 kHz rate the mid band is so wide (in the filter's own terms) that
        // what it held at 10 kHz rings on for a moment at 100 Hz: up to 15 dB over held still,
        // dying away within some 25 ms. Elsewhere it is within 2 dB.
        for (const float q : { 1.0f, 10.0f })
        {
            ParamValues eq;
            eq[pid::EqMidQ] = q;
            eq[pid::EqMidGain] = 18.0f;
            check (q < 2.0f ? "EQ, MID FREQ 100 Hz <-> 10 kHz, Q 1, +18 dB" : "EQ, MID FREQ 100 Hz <-> 10 kHz, Q 10, +18 dB",
                   rate, Fx::Eq, pid::EqMidFreq, 100.0f, 10000.0f, eq, rate < 30000.0 ? 18.0f : 6.0f);
        }

        // MID Q and Vowel's RES, which set how much the band is weighed by: turned down, the
        // resonance the band held was read with the new weight at once (up to 12 dB over held
        // still on noise, 25 dB on a tone at the centre)
        ParamValues eq;
        eq[pid::EqMidFreq] = 1000.0f;
        eq[pid::EqMidGain] = 18.0f;
        check ("EQ, MID Q 0.2 <-> 10, 1 kHz, +18 dB", rate, Fx::Eq, pid::EqMidQ, 0.2f, 10.0f, eq, 2.0f);
        check ("Vowel, RES 0 <-> 100 %, A", rate, Fx::Vowel, pid::VowelRes, 0.0f, 1.0f, ParamValues(), 2.0f);
    }

    // The FX Filter's resonance, the same (and the comb's feedback: turned down part of the way,
    // what the comb held was lifted by its output's makeup)
    struct Swept { const char* what; int type; float lo; };
    for (const Swept& s : { Swept { "FX Filter BP12, RES 0 <-> 100 %", FilterType::BP12, 0.0f },
                            Swept { "FX Filter Notch, RES 0 <-> 100 %", FilterType::Notch, 0.0f },
                            Swept { "FX Filter Peak (+18 dB), RES 0 <-> 100 %", FilterType::Peak, 0.0f },
                            Swept { "FX Filter Formant, RES 0 <-> 100 %", FilterType::Formant, 0.0f },
                            Swept { "FX Filter Comb -, RES 50 <-> 100 %", FilterType::CombMinus, 0.5f } })
    {
        ParamValues f;
        f[pid::FxfType] = (float) s.type;
        f[pid::FxfCutoff] = s.type == FilterType::CombMinus ? 110.0f : 1000.0f;
        f[pid::FxfMorph] = 0.0f;
        f[pid::FxfMix] = 1.0f;
        check (s.what, 48000.0, Fx::Filter, pid::FxfRes, s.lo, 1.0f, f, 2.0f);
    }

    // ... and the voice filters, which are the same filter: an envelope pulling a Peak filter's RES
    // from 100 % to 0 in 5 ms under a held saw is never louder than the filter held at either end
    // (it was 14 dB louder)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources ("Saw", "Saw", "Saw"));
        const auto play = [&e] (float from, float to)
        {
            ParamValues p;
            p[oscParam (0, OscP::PhaseRand)] = 0.0f;
            p[pid::LimiterOn] = 0.0f;
            p[pid::VelSens] = 0.0f;
            p[filterParam (0, FltP::On)] = 1.0f;
            p[filterParam (0, FltP::Type)] = (float) FilterType::Peak;
            p[filterParam (0, FltP::Cutoff)] = 220.0f;
            p[filterParam (0, FltP::Morph)] = 0.0f;
            p[filterParam (0, FltP::KeyTrack)] = 0.0f;
            p[filterParam (0, FltP::Res)] = to;
            p[envParam (1, EnvP::Attack)] = 0.0f;
            p[envParam (1, EnvP::Hold)] = 0.3f;
            p[envParam (1, EnvP::Decay)] = 0.005f;
            p[envParam (1, EnvP::Sustain)] = 0.0f;
            ModMatrix m;
            if (from != to) m.add (ModSrc::Env2, filterParam (0, FltP::Res), from - to, false);
            e->setModMatrix (m);
            e->setFxRack (FxRack::empty());
            e->params() = p;
            e->reset();
            const Audio a = render (*e, { on (0, 45) }, 48000);
            return a.peak (14400);
        };
        const float held = std::max (play (1.0f, 1.0f), play (0.0f, 0.0f)), pulled = play (1.0f, 0.0f);
        expect (held > 0.01f && pulled <= held * 1.26f, "a voice's Peak filter, RES pulled from 100 % to 0 in 5 ms: no louder than held at either end",
                num (20.0 * std::log10 (pulled / std::max (held, 1.0e-9f))) + " dB over the louder end held still");
    }

    // ... and through the whole engine: a square LFO at 100 Hz on Vowel's SHIFT, at RES 100 %, under
    // a held note, never reaches the output guard (it used to, within half a second, and the guard
    // silenced the note)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources());
        ParamValues p;
        p[fxOnParam (Fx::Vowel)] = 1.0f;
        p[pid::VowelRes] = 1.0f;
        p[pid::VowelVowel] = 2.0f;
        p[lfoParam (0, LfoP::Sync)] = 0.0f;
        p[lfoParam (0, LfoP::Rate)] = 100.0f;
        p[lfoParam (0, LfoP::Mode)] = 0.0f;                        // (free)
        e->params() = p;
        LfoShapes shapes;
        shapes.shape[0] = LfoShape::square();
        e->setLfoShapes (shapes);
        ModMatrix m;
        m.add (ModSrc::Lfo1, pid::VowelShift, 0.5f, true);
        e->setModMatrix (m);
        FxRack rack = FxRack::empty();
        rack.slot[rack.count++] = (uint8_t) Fx::Vowel;
        e->setFxRack (rack);
        e->reset();
        const Audio a = render (*e, { on (0, 48) }, 4 * 48000);
        expect (a.finite() && e->display().guardTrips.load() == 0 && a.peak (24000) > 0.01f && a.peak (24000) < 0.5f,
                "Vowel's SHIFT on a 100 Hz square LFO, RES 100 %: the held note plays on, and the output guard is never reached",
                "guard trips " + num (e->display().guardTrips.load()) + ", peak " + num (20.0 * std::log10 (a.peak (24000) + 1.0e-9)) + " dBFS");
    }
}

// A voice filter's TYPE changed under a held saw: the type it was fades out as the new one fades in,
// so the change makes no step larger than either type's own. (The filter started the new type from
// silence, a step five times the sound's own, even from LP24 to LP12.)
void filterTypeChange()
{
    for (const int to : { (int) FilterType::LP12, (int) FilterType::LadderLP24, (int) FilterType::Formant })
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources ("Saw", "Saw", "Saw"));
        ParamValues p;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[pid::LimiterOn] = 0.0f;
        p[filterParam (0, FltP::On)] = 1.0f;
        p[filterParam (0, FltP::Type)] = (float) FilterType::LP24;
        p[filterParam (0, FltP::Cutoff)] = 400.0f;
        p[filterParam (0, FltP::Res)] = 0.3f;
        p[envParam (0, EnvP::Attack)] = 0.0f;
        p[envParam (0, EnvP::Decay)] = 0.0f;
        p[envParam (0, EnvP::Sustain)] = 1.0f;
        e->setFxRack (FxRack::empty());
        e->params() = p;
        e->reset();
        const Audio before = render (*e, { on (0, 45) }, 12800, 64);
        p[filterParam (0, FltP::Type)] = (float) to;
        e->params() = p;
        const Audio after = render (*e, {}, 4800, 64);
        const auto steepest = [] (const std::vector<float>& x, size_t from, size_t to)
        {
            float s = 0.0f;
            for (size_t i = std::max<size_t> (from, 1); i < std::min (to, x.size()); ++i) s = std::max (s, std::abs (x[i] - x[i - 1]));
            return s;
        };
        const float own = std::max (steepest (before.l, 10800, 12800), steepest (after.l, 1440, 4800));
        const float at = std::max (std::abs (after.l[0] - before.l.back()), steepest (after.l, 0, 480));
        expect (own > 0.0f && at <= 1.5f * own, "a filter's TYPE changed under a held note: no step larger than the sound's own",
                std::string ("LP24 to type ") + num (to) + ": steepest " + num (at) + " in the 10 ms after, " + num (own) + " held");
    }

    // TYPE changed twice within the 5 ms the first change takes to fade (TYPE swept across several):
    // still no step larger than the types' own. (The second change took the one fading slot at
    // once: the type fading out stopped within a sample and the one part-way in began to fade out
    // from full level, a step up to 15 dB over either type held.) Two sines, so that the types' own
    // steps are small.
    {
        struct Sweep { int first, second, third, gap; };
        for (const Sweep sweep : { Sweep { FilterType::LP24, FilterType::HP24, FilterType::BP12, 96 }, Sweep { FilterType::LP24, FilterType::LadderLP24, FilterType::Formant, 64 },
                                   Sweep { FilterType::HP12, FilterType::CombPlus, FilterType::Phaser, 64 } })
        {
            float held = 0.0f, swept = 0.0f;
            for (int pass = 0; pass < 4; ++pass)                    // 0 to 2: each type held; 3: the changes
            {
                MultiFilter filter;
                const int size = MultiFilter::combBufferSize (48000.0f);
                std::vector<float> combL ((size_t) size), combR ((size_t) size);
                filter.prepare (48000.0f, combL.data(), combR.data(), size);
                MultiFilter::Settings set;
                set.cutoff = 1000.0f;
                set.res = 0.3f;
                const int at = 24000;
                float last = 0.0f;
                for (int done = 0; done < 28800; done += kControlBlock)
                {
                    set.type = pass == 0 ? sweep.first : (pass == 1 ? sweep.second : (pass == 2 ? sweep.third
                             : (done < at ? sweep.first : (done < at + sweep.gap ? sweep.second : sweep.third))));
                    float l[kControlBlock], r[kControlBlock];
                    for (int i = 0; i < kControlBlock; ++i)
                        l[i] = r[i] = (float) (0.3 * std::sin (kTwoPi * 220.0 * (done + i) / 48000.0) + 0.15 * std::sin (kTwoPi * 1730.0 * (done + i) / 48000.0));
                    filter.process (l, r, kControlBlock, set, kControlBlock);
                    for (int i = 0; i < kControlBlock; ++i)
                    {
                        const float step = std::abs (l[i] - last);
                        last = l[i];
                        if (pass < 3 && done >= 14400) held = std::max (held, step);
                        if (pass == 3 && done >= at && done < at + sweep.gap + 576) swept = std::max (swept, step);
                    }
                }
            }
            expect (held > 0.0f && swept <= 1.5f * held, "a filter's TYPE changed twice within the first change's fade: no step larger than the types' own",
                    "types " + num (sweep.first) + ", " + num (sweep.second) + " and, " + num (sweep.gap) + " samples later, " + num (sweep.third) + ": steepest "
                        + num (swept) + " in the 12 ms after, " + num (held) + " held");
        }
    }
}

// What the evening audit of 31 December found in the effects, each held to what was fixed.
void effectsHoldTheirLevel()
{
    const auto rmsDb = [] (const std::vector<float>& x, size_t from, size_t to)
    {
        double s = 0.0;
        for (size_t i = from; i < to; ++i) s += (double) x[i] * x[i];
        return 10.0 * std::log10 (s / (double) (to - from) + 1.0e-30);
    };

    // Chorus: the bass passes as it is. (Below 150 Hz the taps' movements cancel in their sum,
    // which cut a still notch at 1 / (2 DELAY): 23 dB at 62.5 Hz at the default 8 ms.)
    {
        float worst = 0.0f;
        std::string where;
        for (const float delayMs : { 4.0f, 8.0f, 15.0f })
            for (const double hz : { 31.25, 50.0, 62.5, 75.0, 100.0 })
            {
                OneEffect e (Fx::Chorus);
                e.v[pid::ChorusDelay] = delayMs;
                Audio a = sine (hz, 72000, 0.25f);
                const double in = rmsDb (a.l, 24000, 72000);
                e.run (a);
                const float off = (float) std::abs (0.5 * (rmsDb (a.l, 24000, 72000) + rmsDb (a.r, 24000, 72000)) - in);
                if (off > worst) { worst = off; where = "DELAY " + num (delayMs) + " ms, " + num (hz) + " Hz"; }
            }
        expect (worst <= 2.0f, "Chorus: the bass comes out as loud as it goes in", num (worst) + " dB off, at " + where);
    }

    // Hyper, MIX 100 %, seven voices: about as loud at DETUNE 0 as at the default, and in the bass
    // as elsewhere. (Its voices were taken as adding in power, where at DETUNE 0, and in the bass,
    // they add in amplitude: 7.5 dB louder at DETUNE 0, 5.3 dB in the bass.)
    {
        const auto level = [&] (float detune, bool bass)
        {
            OneEffect e (Fx::Hyper);
            e.v[pid::HyperMix] = 1.0f;
            e.v[pid::HyperVoices] = 7.0f;
            e.v[pid::HyperDetune] = detune;
            Audio a = bass ? sine (60.0, 96000, 0.25f) : noise (96000, 9, 0.25f);
            Audio in = a;
            e.run (a);
            return 0.5 * (rmsDb (a.l, 48000, 96000) + rmsDb (a.r, 48000, 96000)) - 0.5 * (rmsDb (in.l, 48000, 96000) + rmsDb (in.r, 48000, 96000));
        };
        const double usual = level (0.3f, false), still = level (0.0f, false), bass = level (0.3f, true);
        expect (std::abs (still - usual) <= 2.5 && std::abs (bass - usual) <= 4.0, "Hyper: as loud at DETUNE 0 and in the bass as at the default DETUNE",
                "noise " + num (usual) + " dB, at DETUNE 0 " + num (still) + " dB; a 60 Hz sine " + num (bass) + " dB");
    }

    // Hyper: VOICES switched between 1 and 7 while sound plays is no louder than either held. (The
    // number of voices stepped where the tick began while the wet's gains glided across it: for
    // one tick seven voices played at one voice's gain, 5 to 6 dB over.)
    for (const bool allUp : { false, true })
    {
        const auto loudest = [allUp] (int plan)                     // 0: one voice held, 1: seven held, 2: switched
        {
            OneEffect e (Fx::Hyper);
            if (allUp) { e.v[pid::HyperRate] = 1.0f; e.v[pid::HyperDetune] = 1.0f; e.v[pid::HyperDimension] = 1.0f; e.v[pid::HyperMix] = 1.0f; }
            float peak = 0.0f;
            for (int tick = 0; tick < 48000 * 2 / kControlBlock; ++tick)
            {
                const double t = (double) tick * kControlBlock / 48000.0;
                bool seven = plan == 1;
                if (plan == 2)
                    seven = t < 0.6 ? false : (t < 1.0 ? true : (t < 1.4 ? false : (t < 1.6 ? ((int) ((t - 1.4) / 0.05) & 1) == 0 : (t < 1.7 ? (tick & 1) != 0 : false))));
                e.v[pid::HyperVoices] = seven ? 7.0f : 1.0f;
                float l[kControlBlock], r[kControlBlock];
                for (int i = 0; i < kControlBlock; ++i)
                {
                    const double at = (double) (tick * kControlBlock + i) / 48000.0;
                    l[i] = r[i] = (float) (0.25 * std::sin (kTwoPi * 110.0 * at) + 0.12 * std::sin (kTwoPi * 1730.0 * at));
                }
                e.chain->process (l, r, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
                if (t >= (plan == 2 ? 0.6 : 0.2) && t < 1.9)
                    for (int i = 0; i < kControlBlock; ++i) peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) });
            }
            return peak;
        };
        const float held = std::max (loudest (0), loudest (1)), switched = loudest (2);
        const double over = 20.0 * std::log10 (switched / std::max (held, 1.0e-9f));
        expect (held > 0.01f && over <= 3.0, "Hyper: VOICES switched between 1 and 7 while sound plays is no louder than either held",
                std::string (allUp ? "its other settings at their largest" : "its other settings as they come") + ": " + num (over) + " dB over");
    }

    // Rotary, DEPTH 0, MIX 100 %: the sound passes as it is, around the split too. (The horn was
    // read half a millisecond ahead of the drum, and the two bands cancelled where they meet:
    // 10 dB down at 800 Hz.)
    {
        float worst = 0.0f;
        std::string where;
        for (const double hz : { 200.0, 566.0, 673.0, 800.0, 951.0, 1131.0, 3200.0 })
        {
            OneEffect e (Fx::Rotary);
            e.v[pid::RotDepth] = 0.0f; e.v[pid::RotMix] = 1.0f; e.v[pid::RotDrive] = 0.0f;
            Audio a = sine (hz, 48000, 0.25f);
            const double in = rmsDb (a.l, 24000, 48000);
            e.run (a);
            const float off = (float) std::abs (0.5 * (rmsDb (a.l, 24000, 48000) + rmsDb (a.r, 24000, 48000)) - in);
            if (off > worst) { worst = off; where = num (hz) + " Hz"; }
        }
        expect (worst <= 0.5f, "Rotary: with DEPTH at 0 the sound comes out as loud as it goes in, around its split too", num (worst) + " dB off, at " + where);
    }

    // Grains: SIZE turned down while long grains play is no louder for it. (The grains already
    // playing took the new, larger share of the overlap: 12 dB louder for 300 ms.)
    {
        OneEffect e (Fx::Grains);
        e.v[pid::GrainMix] = 1.0f; e.v[pid::GrainDensity] = 60.0f; e.v[pid::GrainSize] = 500.0f;
        e.v[pid::GrainFb] = 0.0f; e.v[pid::GrainSpray] = 0.3f; e.v[pid::GrainTime] = 250.0f;
        Audio a = noise (48000 * 3, 3, 0.25f);
        for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
        {
            const double t = (double) pos / 48000.0;
            if (t >= 2.0) e.v[pid::GrainSize] = (float) std::max (10.0, 500.0 - 490.0 * (t - 2.0) / 0.03);
            e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
        }
        double before = 0.0, loudest = -300.0;
        for (int w = 20; w < 40; ++w) before += 0.05 * a.rms ((size_t) w * 2400, (size_t) (w + 1) * 2400);
        for (int w = 40; w < 60; ++w) loudest = std::max (loudest, a.rms ((size_t) w * 2400, (size_t) (w + 1) * 2400));
        const double over = 20.0 * std::log10 (loudest / std::max (before, 1.0e-12));
        expect (over <= 4.0, "Grains: SIZE turned down from 500 ms to 10 ms while grains play is not louder for it",
                "the loudest 50 ms after it " + num (over) + " dB over the level before");
    }

    // Settings that move where a delay is read, moved by a slow sine: they glide across each tick,
    // so the sound keeps to its own frequencies. (Taken once a tick, they stepped the read position
    // at the tick rate, a zipper 40 to 80 dB louder than the sound's own top.)
    {
        struct Moved { int fx, id; std::vector<std::pair<int, float>> set; };
        const Moved moved[] = {
            { Fx::Hyper, pid::HyperDetune, { { pid::HyperVoices, 1.0f }, { pid::HyperMix, 1.0f } } },
            { Fx::Hyper, pid::HyperRate, { { pid::HyperVoices, 1.0f }, { pid::HyperMix, 1.0f }, { pid::HyperDetune, 1.0f } } },
            { Fx::Flanger, pid::FlangerDepth, { { pid::FlangerMix, 1.0f }, { pid::FlangerFb, 0.0f } } },
            { Fx::Rotary, pid::RotDepth, { { pid::RotDrive, 0.0f } } },
            { Fx::Tape, pid::TapeWow, { { pid::TapeSat, 0.0f }, { pid::TapeFlutter, 0.0f }, { pid::TapeAge, 0.0f } } } };
        for (const Moved& m : moved)
        {
            const auto top = [&m] (bool moving)
            {
                OneEffect e (m.fx);
                for (const auto& [id, value] : m.set) e.v[id] = value;
                constexpr int N = 32768;
                Audio a = sine (220.0, 24000 + N, 0.5f);
                for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
                {
                    e.v[m.id] = moving ? (float) (0.5 + 0.5 * std::sin (kTwoPi * 2.0 * (double) pos / 48000.0)) : 0.5f;
                    e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
                }
                std::vector<std::complex<double>> b (N);
                for (int i = 0; i < N; ++i) b[(size_t) i] = (0.5 - 0.5 * std::cos (kTwoPi * i / N)) * a.l[24000 + (size_t) i];
                fft (b.data(), N, false);
                double high = 0.0, all = 0.0;
                for (int k = 1; k < N / 2; ++k) { all += std::norm (b[(size_t) k]); if (k * 48000.0 / N > 2000.0) high += std::norm (b[(size_t) k]); }
                return 10.0 * std::log10 (high / all + 1.0e-30);
            };
            const double held = top (false), swept = top (true);
            expect (swept <= held + 30.0, "a setting that moves where a delay is read glides across the tick: no zipper",
                    std::string (fxName (m.fx)) + ", " + paramInfo (m.id).name + ": above 2 kHz " + num (swept) + " dB swept, " + num (held) + " dB held");
        }
    }

    // Delay: a new time is reached exactly. (The glide, in float, stalled where its step fell
    // below what a float can add to the time: 2000 to 1990 ms at 48 kHz stayed 15 samples late.)
    {
        OneEffect e (Fx::Delay);
        e.v[pid::DelaySync] = 0.0f; e.v[pid::DelayTime] = 2000.0f; e.v[pid::DelayFb] = 0.0f; e.v[pid::DelayMix] = 1.0f;
        e.v[pid::DelayMode] = 0.0f; e.v[pid::DelayLowCut] = 20.0f; e.v[pid::DelayHighCut] = 20000.0f;
        Audio a;
        a.l.assign (48000 * 6, 0.0f);
        a.r = a.l;
        const size_t impulse = 48000 * 3;
        a.l[impulse] = a.r[impulse] = 1.0f;
        for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
        {
            if (pos > 0) e.v[pid::DelayTime] = 1990.0f;
            e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
        }
        size_t best = impulse + 1;
        for (size_t i = impulse + 1; i < a.l.size() - 1; ++i) if (a.l[i] > a.l[best]) best = i;
        const double side = std::max (a.l[best - 1], a.l[best + 1]);
        const double at = (double) best + (a.l[best + 1] >= a.l[best - 1] ? 1.0 : -1.0) * side / ((double) a.l[best] + side) - (double) impulse;
        expect (std::abs (at - 95520.0) < 0.5, "Delay: a time changed from 2000 to 1990 ms is reached exactly",
                "the echo comes " + num (at) + " samples after the impulse, for 95520");
    }
}

// FREEZE holds what was heard, whatever came before it: after a reset (a sound recalled with FREEZE
// on, a bounce, the effect switched on with it on), Spectral and Grains wait until they have a
// window of the sound to hold. (They froze the first frame after the reset, mostly silence.) And
// Spectral, SHIFT on, plays the same after a reset as from new.
void freezeAfterReset()
{
    for (const int fx : { (int) Fx::Spectral, (int) Fx::Grains })
        for (const bool switchedOn : { false, true })
        {
            OneEffect e (fx);
            e.v[fx == Fx::Spectral ? pid::SpecFreeze : pid::GrainFreeze] = 1.0f;
            e.v[fx == Fx::Spectral ? pid::SpecMix : pid::GrainMix] = 1.0f;
            e.v[pid::SpecBlur] = 0.0f;
            Audio a = sine (440.0, 96000, 0.5f);
            const double in = a.rms (72000, 81600);
            if (! switchedOn)
            {
                std::fill (a.l.begin(), a.l.begin() + 14400, 0.0f);
                std::fill (a.r.begin(), a.r.begin() + 14400, 0.0f);
            }
            for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
            {
                if (switchedOn) e.v[fxOnParam (fx)] = pos >= 48000 ? 1.0f : 0.0f;
                e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
            }
            const double level = 20.0 * std::log10 (a.rms (72000, 81600) / in), hz = strongest (a.l, 72000);
            const double allowed = fx == Fx::Spectral ? 3.0 : 10.0;           // (grains overlap with gaps between)
            expect (std::abs (level) <= allowed && std::abs (hz - 440.0) < 10.0, "FREEZE after a reset holds the sound, not the silence before it",
                    std::string (fxName (fx)) + (switchedOn ? ", switched on with FREEZE on" : ", FREEZE on from the start, the sound from 0.3 s")
                        + ": " + num (level) + " dB against the sound, strongest at " + num (hz) + " Hz");
        }

    // ... and what they hold of a sound that comes in slowly is the sound, not the quiet foot of
    // its attack: while it still grows, what is held is taken again. (The first moment over -90 or
    // -80 dBFS was held: with a pad's attack, 13 to 42 dB under what the player had frozen.) But
    // FREEZE switched on by hand while the sound plays holds that moment, whatever comes after.
    for (const int fx : { (int) Fx::Spectral, (int) Fx::Grains })
        for (const bool byHand : { false, true })
        {
            OneEffect e (fx);
            const int freeze = fx == Fx::Spectral ? pid::SpecFreeze : pid::GrainFreeze;
            e.v[fx == Fx::Spectral ? pid::SpecMix : pid::GrainMix] = 1.0f;
            e.v[pid::SpecBlur] = 0.0f;
            Audio a = sine (440.0, 144000, 0.5f);
            const double full = a.rms (120000, 129600);
            for (size_t i = 0; i < a.l.size(); ++i)
            {
                // from the start: a swell over one second. By hand: quiet for two seconds, then 14 dB up.
                const float g = byHand ? (i < 96000 ? 0.2f : 1.0f) : std::min (1.0f, (float) i / 48000.0f);
                a.l[i] *= g; a.r[i] *= g;
            }
            for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
            {
                e.v[freeze] = byHand && pos < 72000 ? 0.0f : 1.0f;      // (by hand: at 1.5 s, in the quiet part)
                e.chain->process (a.l.data() + pos, a.r.data() + pos, kControlBlock, e.v.v, e.rack, e.context, kControlBlock);
            }
            const double level = 20.0 * std::log10 (a.rms (120000, 129600) / full) - (byHand ? 20.0 * std::log10 (0.2) : 0.0);
            const double allowed = fx == Fx::Spectral ? 3.0 : 10.0;           // (as above)
            expect (std::abs (level) <= allowed, byHand ? "FREEZE switched on while a sound plays holds that moment, though the sound grows louder after it"
                                                       : "FREEZE on from a reset holds a sound that comes in slowly as loud as it gets, not the foot of its attack",
                    std::string (fxName (fx)) + ": " + num (level) + " dB against " + (byHand ? "the sound as it was when frozen" : "the sound at its full level"));
        }

    ParamValues v;
    v[pid::SpecShift] = 7.0f;
    v[pid::SpecMix] = 1.0f;
    const auto play = [&v] (FxChain& chain, bool saw)
    {
        FxRack rack = FxRack::empty();
        rack.slot[rack.count++] = (uint8_t) Fx::Spectral;
        v[pid::SpecOn] = 1.0f;
        Audio a = saw ? Audio() : noise (48000, 4);
        if (saw)
        {
            for (int i = 0; i < 48000; ++i) a.l.push_back (0.3f * (float) (2.0 * std::fmod (110.0 * i / 48000.0, 1.0) - 1.0));
            a.r = a.l;
        }
        for (size_t pos = 0; pos < a.l.size(); pos += kControlBlock)
            chain.process (a.l.data() + pos, a.r.data() + pos, kControlBlock, v.v, rack, FxContext(), kControlBlock);
        return a;
    };
    auto fresh = std::make_unique<FxChain>(), used = std::make_unique<FxChain>();
    fresh->prepare (48000.0);
    used->prepare (48000.0);
    const Audio first = play (*fresh, true);
    play (*used, false);
    used->reset();
    const Audio again = play (*used, true);
    float worst = 0.0f;
    for (size_t i = 0; i < first.l.size(); ++i) worst = std::max (worst, std::abs (first.l[i] - again.l[i]));
    expect (first.peak() > 0.01f && worst <= 1.0e-6f * first.peak(), "Spectral, SHIFT +7: after a reset the same input comes out the same",
            "differs by " + num (20.0 * std::log10 (worst / std::max (first.peak(), 1.0e-9f) + 1.0e-12)) + " dB of the peak");
}

// The effects that came with the rack, played by the engine: what they take from it.
void newEffectsInTheEngine()
{
    const auto engineWith = [] (int fx, ParamValues& p)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources());
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[fxOnParam (fx)] = 1.0f;
        FxRack one = FxRack::empty();
        one.slot[one.count++] = (uint8_t) fx;
        e->setFxRack (one);
        e->params() = p;
        e->reset();
        return e;
    };

    // Synced, with the song playing: each chunk the effects are given starts where the song is
    // at its first sample, so Tremolo and Stutter are where the song is at any host block size.
    // (Given where the chunk ends, they were a chunk late: as much as the host's block, up to a
    // tick.) Grains, synced, take only the tempo; they are here so that stays so.
    for (const int fx : { Fx::Tremolo, Fx::Stutter, Fx::Grains })
    {
        ParamValues p;
        p[pid::TremDepth] = 1.0f;
        p[pid::StutChance] = 1.0f;
        p[pid::GrainSync] = 1.0f; p[pid::GrainMix] = 1.0f;
        auto engine = engineWith (fx, p);
        Transport tr;
        tr.playing = true; tr.bpm = 120.0; tr.ppq = 2.3;                // (off the beat)
        const std::vector<Event> events = { on (0, 57), on (12000, 64), off (40000, 57), off (52000, 64) };
        const int total = 60000;
        const Audio reference = render (*engine, events, total, 256, tr);
        for (const int block : { 1, 7 })
        {
            engine->reset();
            const Audio other = render (*engine, events, total, block, tr);
            float worst = 0.0f;
            for (size_t i = 0; i < (size_t) total; ++i)
                worst = std::max ({ worst, std::abs (other.l[i] - reference.l[i]), std::abs (other.r[i] - reference.r[i]) });
            expect (reference.peak() > 0.01f && worst <= 3.0e-4f * reference.peak(), "synced, with the song playing: the host's block size changes nothing that can be heard",
                    std::string (fxName (fx)) + ", block " + num (block) + " against 256: differs by "
                        + num (20.0 * std::log10 (worst / reference.peak() + 1.0e-12)) + " dB of the peak");
        }
    }

    // The Resonator, following the keys: with two held, it rings on the newer one, whichever it is.
    // A and D (110 and 146.8 Hz): neither is near a harmonic of the other's string.
    for (const bool lowFirst : { true, false })
    {
        ParamValues p;
        p[pid::ResoFollow] = (float) ResoFollow::Keys;
        p[pid::ResoChord] = (float) ResoChord::Unison;
        p[pid::ResoMix] = 1.0f;
        auto engine = engineWith (Fx::Resonator, p);
        const int older = lowFirst ? 45 : 50, newer = lowFirst ? 50 : 45;
        const Audio a = render (*engine, { on (0, older), on (9600, newer) }, 9600 + 57600, 256);
        const auto level = [&a] (double hz)
        {
            std::complex<double> sum (0.0, 0.0);
            const size_t from = 28800, to = a.l.size();
            for (size_t i = from; i < to; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (kTwoPi * (double) (i - from) / (double) (to - from));
                sum += w * (double) (a.l[i] + a.r[i]) * std::polar (1.0, -kTwoPi * hz * (double) i / 48000.0);
            }
            return std::abs (sum);
        };
        const double db = 20.0 * std::log10 (level (440.0 * std::exp2 ((newer - 69) / 12.0)) / (level (440.0 * std::exp2 ((older - 69) / 12.0)) + 1.0e-12));
        expect (a.finite() && db > 12.0, "Resonator: following the keys, with two held it rings on the newer",
                "note " + num (older) + " then " + num (newer) + ": the newer's note " + num (db) + " dB above the older's");
    }

    // The Resonator, following the keys, under a melody: it leaves no offset in the output. (Each
    // new key retunes the strings while they ring, which left them with a mean that they held for
    // as long as DECAY: 0.12 at the defaults, 6 dB under the sound itself, and nearly full scale
    // at DECAY 10 s.) What is measured lies below 8 Hz, where no note or string of the melody is.
    for (const bool longest : { false, true })
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (48000.0);
        engine->setResources (resources ("Saw", "Saw", "Saw"));
        ParamValues p;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        p[pid::VelSens] = 0.0f;
        p[pid::LimiterOn] = 0.0f;
        for (int f = 0; f < kNumFilters; ++f) p[filterParam (f, FltP::On)] = 0.0f;
        p[envParam (0, EnvP::Release)] = 0.05f;
        p[pid::ResoOn] = 1.0f;
        if (longest) { p[pid::ResoDecay] = 10.0f; p[pid::ResoBright] = 1.0f; p[pid::ResoMix] = 1.0f; }
        FxRack one = FxRack::empty();
        one.slot[one.count++] = (uint8_t) Fx::Resonator;
        engine->setFxRack (one);
        engine->params() = p;
        engine->reset();
        std::vector<Event> melody;
        int at = 0;
        for (int repeat = 0; repeat < 3; ++repeat)
            for (const int note : { 45, 57, 52, 60, 48, 64, 43, 55, 67, 50, 62, 47, 59, 41, 53, 65 })
            {
                melody.push_back (on (at, note));
                melody.push_back (off (at + 12000 - 64, note));
                at += 12000;
            }
        const Audio a = render (*engine, melody, at + 96000, 256);
        BiquadD low[2];
        for (auto& b : low) b.butterworth (8.0, 48000.0, false);
        double offset = 0.0, after = 0.0;
        for (size_t i = 0; i < a.l.size(); ++i)
        {
            const double y = low[1].tick (low[0].tick ((double) a.l[i]));
            offset = std::max (offset, std::abs (y));
            if (i == (size_t) at + 48000) after = std::abs (y);
        }
        expect (a.finite() && a.rms (0, (size_t) at) > 0.05 && offset <= (longest ? 0.06 : 0.02) && after <= 1.0e-3,
                "Resonator: following the keys under a melody, it leaves no offset in the output",
                std::string (longest ? "DECAY 10 s, BRIGHT and MIX 100 %" : "its settings as they come") + ": below 8 Hz at most " + num (offset)
                    + ", and " + num (after) + " a second after the last note (the sound itself " + num (a.rms (0, (size_t) at)) + " rms)");
    }
}

// One plain check for each of a handful of controls that nothing else here names: set it, play a
// note, compare one number. (The audit of 1 January planted ordinary faults in the engine, a
// swapped constant, a flipped sign, a dropped clamp, and these fourteen passed every test.)
void plainControls()
{
    // osc A alone on a sine, in step, held at full level; no filter, no effects, no limiter
    const auto plainSine = [] (ParamValues p, const FxRack& rack = FxRack::empty())
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (resources ("Sine", "Sine", "Sine"));
        e->setFxRack (rack);
        p[pid::LimiterOn] = 0.0f;
        p[oscParam (0, OscP::PhaseRand)] = 0.0f;
        for (int f = 0; f < kNumFilters; ++f) p[filterParam (f, FltP::On)] = 0.0f;
        e->params() = p;
        e->reset();
        return e;
    };
    const auto held = []
    {
        ParamValues p;
        p[pid::VelSens] = 0.0f;
        p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Decay)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f;
        return p;
    };

    // MASTER at its lowest is silence, not 60 dB down
    {
        ParamValues p = held();
        p[pid::MasterVolume] = paramInfo (pid::MasterVolume).min;
        auto e = plainSine (p);
        const Audio a = render (*e, { on (0, 69) }, 9600);
        expect (a.peak() == 0.0f, "MASTER at its lowest is silence", "peak " + num (a.peak()));
    }

    // the output is held to 64 (+36 dBFS) when the gains are extreme and the limiter is off: four
    // octaves of A through 24 dB of make-up, the Stereo effect's +12 dB and the master's +12 dB
    // would be well over 100
    {
        ParamValues p = held();
        p[oscParam (0, OscP::Level)] = 1.0f;
        p[pid::MasterVolume] = 12.0f;
        p[pid::CompOn] = 1.0f; p[pid::CompThresh] = 0.0f; p[pid::CompRatio] = 1.0f; p[pid::CompMakeup] = 24.0f; p[pid::CompMix] = 1.0f;
        p[pid::StereoOn] = 1.0f; p[pid::StereoOut] = 12.0f;
        FxRack rack = FxRack::empty();
        rack.slot[rack.count++] = (uint8_t) Fx::Compressor;
        rack.slot[rack.count++] = (uint8_t) Fx::Stereo;
        auto e = plainSine (p, rack);
        const Audio a = render (*e, { on (0, 45, 1.0f), on (0, 57, 1.0f), on (0, 69, 1.0f), on (0, 81, 1.0f) }, 9600);
        expect (a.peak() == 64.0f && e->display().guardTrips.load() == 0, "a sound far too loud, the limiter off, is held to the output's ceiling of 64 and played",
                "peak " + num (a.peak()) + ", safety net " + num (e->display().guardTrips.load()) + " times");
    }

    // Stereo, PAN to the right: the left is the quieter side
    {
        OneEffect e (Fx::Stereo);
        e.v[pid::StereoPan] = 0.6f;
        Audio a = sine (440.0, 24000, 0.25f);
        e.run (a);
        double left = 0.0, right = 0.0;
        for (size_t i = 12000; i < 24000; ++i) { left += (double) a.l[i] * a.l[i]; right += (double) a.r[i] * a.r[i]; }
        const double db = 10.0 * std::log10 (left / right);                // cos (0.6 * 90 degrees): -4.6 dB
        expect (std::abs (db + 4.6) < 0.3, "Stereo: PAN 60 % to the right turns the left down by 4.6 dB and leaves the right", "left " + num (db) + " dB against the right");
    }

    // Lo-Fi, BITS 3: steps of a quarter (4 steps to full scale each way), so 0.4 comes out as 0.5
    {
        OneEffect e (Fx::Lofi);
        e.v[pid::LofiBits] = 3.0f; e.v[pid::LofiRate] = 48000.0f; e.v[pid::LofiJitter] = 0.0f; e.v[pid::LofiCrackle] = 0.0f;
        e.v[pid::LofiTone] = 1.0f; e.v[pid::LofiMix] = 1.0f;
        Audio a;
        a.l.assign (9600, 0.4f);
        a.r = a.l;
        e.run (a);
        expect (std::abs (a.l.back() - 0.5f) < 0.01f, "Lo-Fi: at BITS 3 a level of 0.4 comes out on the nearest quarter, 0.5", "it comes out as " + num (a.l.back()));
    }

    // the sub's square and pulse, on their own
    {
        constexpr int N = 72000;
        std::vector<float> l ((size_t) N), r ((size_t) N), raw ((size_t) N);
        const auto play = [&] (int shape, float hz)
        {
            SubOsc sub;
            sub.prepare (48000.0f);
            sub.noteOn();
            for (int pos = 0; pos < N; pos += 64) sub.render (l.data() + pos, r.data() + pos, raw.data() + pos, std::min (64, N - pos), shape, hz, 1.0f, 0.0f);
        };
        // (its edges are spread over two samples so that they do not fold back: with the
        // correction upside down a square folds back more than with none)
        play (SubShape::Square, 1244.5f);
        const double stray = strayTones (raw, 4800, 1244.5, 48000.0);
        expect (stray < -30.0, "the sub's square, at 1.2 kHz: little folds back between its harmonics", num (stray) + " dB against the harmonics");

        play (SubShape::Pulse, 100.0f);                                   // (480 samples a cycle)
        double mean = 0.0;
        for (int i = 4800; i < 4800 + 48000; ++i) mean += raw[(size_t) i];
        mean /= 48000.0;
        expect (std::abs (mean) < 0.02, "the sub's pulse sits around zero: no offset", "its mean is " + num (mean));
    }

    // a voice taken by a new note when VOICES are used up fades out over 4 ms: it is not cut off.
    // (The new note is played so softly that only the old one is heard.)
    {
        ParamValues p = held();
        p[pid::VelSens] = 1.0f;
        p[pid::PolyVoices] = 1.0f;
        auto e = plainSine (p);
        const Audio a = render (*e, { on (0, 93, 1.0f), on (9600, 60, 0.004f) }, 14400, 64);
        const float before = a.peak (9000, 9600), halfway = a.peak (9600 + 72, 9600 + 120), over = a.peak (9600 + 336, 9600 + 480);
        expect (before > 0.1f && halfway > 0.25f * before && halfway < 0.8f * before && over < 0.02f * before, "a voice a new note takes away fades out over 4 ms",
                "level " + num (before) + " before, " + num (halfway) + " 2 ms after and " + num (over) + " 8 ms after");
    }

    // master TUNE is in cents: +50 is a quarter tone up
    {
        ParamValues p = held();
        p[pid::MasterTune] = 50.0f;
        auto e = plainSine (p);
        const Audio a = render (*e, { on (0, 69) }, 28800);
        const double hz = frequencyOf (a.l, 4800, 28800, 48000.0), wanted = 440.0 * std::exp2 (50.0 / 1200.0);
        expect (std::abs (hz - wanted) < 0.5, "master TUNE +50 cents plays a quarter tone up", num (hz) + " Hz for " + num (wanted));
    }

    // Compressor: at the upper end of its 6 dB knee the gain is nearly what the ratio gives above
    // it. A steady level 2.9 dB over THRESHOLD at RATIO 4:1 comes out 2.18 dB down.
    {
        OneEffect e (Fx::Compressor);
        e.v[pid::CompThresh] = -18.0f; e.v[pid::CompRatio] = 4.0f; e.v[pid::CompMakeup] = 0.0f; e.v[pid::CompMix] = 1.0f;
        const float in = std::pow (10.0f, (-18.0f + 2.9f) / 20.0f);
        Audio a;
        a.l.assign (48000, in);
        a.r = a.l;
        e.run (a);
        const double db = 20.0 * std::log10 (a.l.back() / in);
        expect (std::abs (db + 2.18) < 0.2, "Compressor: a level 2.9 dB over THRESHOLD, inside the knee, at 4:1 is turned down by 2.2 dB", "by " + num (-db) + " dB");
    }

    // a route with a VIA source at rest does nothing (the wheel down: the route is closed)
    {
        ParamValues p = held();
        auto e = plainSine (p);
        ModMatrix m;
        m.add (ModSrc::Velocity, oscParam (0, OscP::Coarse), 0.5f, false, ModSrc::ModWheel);
        e->setModMatrix (m);
        const Audio a = render (*e, { on (0, 69) }, 28800);
        const double hz = frequencyOf (a.l, 4800, 28800, 48000.0);
        expect (std::abs (hz - 440.0) < 0.5, "a route VIA the mod wheel does nothing while the wheel is down", "velocity to pitch: " + num (hz) + " Hz for 440");
    }

    // a release starts from where the envelope is, not from full level
    {
        ParamValues p = held();
        p[envParam (0, EnvP::Decay)] = 0.05f; p[envParam (0, EnvP::Sustain)] = 0.25f; p[envParam (0, EnvP::Release)] = 0.5f;
        auto e = plainSine (p);
        const Audio a = render (*e, { on (0, 69), off (24000, 69) }, 28800);
        const float sustained = a.peak (19200, 24000), after = a.peak (24000, 24960);
        expect (sustained > 0.005f && after <= 1.05f * sustained, "let go at SUSTAIN 25 %, a note dies away from that level: it does not jump up first",
                "level " + num (sustained) + " held, up to " + num (after) + " in the 20 ms after the key came up");
    }

    // an LFO's DELAY: nothing from it until the delay is over
    {
        ParamValues p = held();
        p[lfoParam (0, LfoP::Mode)] = (float) LfoMode::Trigger;
        p[lfoParam (0, LfoP::Sync)] = 0.0f; p[lfoParam (0, LfoP::Rate)] = 5.0f;
        p[lfoParam (0, LfoP::Delay)] = 0.5f; p[lfoParam (0, LfoP::Fade)] = 0.0f;
        auto e = plainSine (p);
        ModMatrix m;
        m.add (ModSrc::Lfo1, oscParam (0, OscP::Coarse), 0.25f, true);
        e->setModMatrix (m);
        const Audio a = render (*e, { on (0, 69) }, 48000);
        const double early = frequencyOf (a.l, 2400, 21600, 48000.0);
        double lowest = 1.0e9, highest = 0.0;
        for (size_t from = 26400; from + 2400 <= 48000; from += 1200)
        {
            const double hz = frequencyOf (a.l, from, from + 2400, 48000.0);
            lowest = std::min (lowest, hz); highest = std::max (highest, hz);
        }
        expect (std::abs (early - 440.0) < 0.5 && highest > 1.2 * lowest, "an LFO on the pitch with DELAY 0.5 s leaves the note alone for that long, then moves it",
                num (early) + " Hz in the first 0.45 s; from " + num (lowest) + " to " + num (highest) + " Hz after the delay");
    }

    // the arpeggiator alone, the song stopped, 1/16 at 120 bpm: a step every 6000 samples
    {
        struct Played
        {
            std::vector<int> note, at;
            int now = 0;
            void noteOn (int, int n, float) noexcept { note.push_back (n); at.push_back (now); }
            void noteOff (int, int) noexcept {}
        };
        const auto play = [] (int mode, float swing)
        {
            Arp arp;
            arp.reset();
            Arp::Settings s;
            s.mode = mode;
            s.swing = swing;
            for (int d = 0; d < kNumDivisions; ++d)
                if (std::abs (divisionBeats (d) - 0.25) < 1.0e-9) s.division = d;
            arp.sync (s, 120.0, 48000.0, false, 0.0);
            for (const int key : { 60, 64, 67 }) arp.keyDown (key, 0.8f, 0);
            Played played;
            for (int pos = 0; pos < 50000;)
            {
                arp.sync (s, 120.0, 48000.0, false, 0.0);
                played.now = pos;
                arp.fireDue (played);
                const int n = arp.samplesToNextEvent();
                arp.advance (n);
                pos += n;
            }
            return played;
        };
        const auto list = [] (const std::vector<int>& v)
        {
            std::string text;
            for (const int x : v) text += (text.empty() ? "" : " ") + num (x);
            return text;
        };

        // Up/Down turns round on the top note: it does not go one past it (into the next octave)
        const Played upDown = play (ArpMode::UpDown, 0.0f);
        expect (upDown.note.size() >= 8 && std::vector<int> (upDown.note.begin(), upDown.note.begin() + 8) == std::vector<int> ({ 60, 64, 67, 64, 60, 64, 67, 64 }),
                "ARP Up/Down on C E G plays C E G E and round again", list (upDown.note));

        // SWING pushes every second step late: the off-beats, not the beats
        const Played swung = play (ArpMode::Up, 0.6f);
        expect (swung.at.size() >= 4 && swung.at[0] == 0 && std::abs (swung.at[1] - 7200) <= 1 && std::abs (swung.at[2] - 12000) <= 1 && std::abs (swung.at[3] - 19200) <= 1,
                "ARP SWING 60 % plays the second of each pair of steps a fifth of a step late (at 0, 7200, 12000, 19200 samples)", list (swung.at));
    }
}

void rack()
{
    // ---- the data ----
    expect (FxRack().isValid() && FxRack().count == kRackSlots, "a new sound's rack is full and valid");
    FxRack twice = FxRack::empty();
    twice.slot[0] = twice.slot[1] = Fx::Delay; twice.count = 2;
    FxRack tooMany = FxRack(); tooMany.count = kRackSlots + 1;
    FxRack unknown = FxRack::empty(); unknown.slot[0] = (uint8_t) Fx::Count; unknown.count = 1;
    expect (! twice.isValid() && ! tooMany.isValid() && ! unknown.isValid(), "a rack with an effect twice, more than eight or an unknown one is refused");
    for (int fx = 0; fx < Fx::Count; ++fx)
    {
        expect (fxFromId (fxId (fx)) == fx, "each effect is found by its saved id");
        for (int id = fxOnParam (fx); id < fxOnParam (fx) + fxParamCount (fx); ++id)
            expect (fxOfParam (id) == fx && paramInfo (id).group == paramInfo (fxOnParam (fx)).group,
                    "each effect's settings are one run of ids under its switch", paramInfo (id).id);
    }
    int counted = 0;
    for (int id = 0; id < kNumParams; ++id) counted += fxOfParam (id) >= 0 ? 1 : 0;
    int expected = 0;
    for (int fx = 0; fx < Fx::Count; ++fx) expected += fxParamCount (fx);
    expect (counted == expected, "no setting belongs to two effects");

    {
        // chosen by rank, kept in order
        const uint8_t order[] = { Fx::Reverb, Fx::Delay, Fx::Chorus, Fx::Eq };
        int rank[Fx::Count] {};
        rank[Fx::Eq] = 3; rank[Fx::Reverb] = 1; rank[Fx::Chorus] = 2;
        const FxRack r = FxRack::choose (order, 4, rank);
        expect (r.count == 3 && r.slot[0] == Fx::Reverb && r.slot[1] == Fx::Chorus && r.slot[2] == Fx::Eq,
                "choose keeps the ranked effects in the given order and leaves out those ranked 0");

        // holdingOn: what is on gets in, where the usual order puts it
        ParamValues v;
        for (int fx = 0; fx < Fx::Count; ++fx) v[fxOnParam (fx)] = 0.0f;
        v[fxOnParam (Fx::Hyper)] = 1.0f;
        const FxRack held = FxRack::holdingOn (FxRack(), v.v);
        expect (held.contains (Fx::Hyper) && held.count == kRackSlots && held.indexOf (Fx::Hyper) == held.indexOf (Fx::Filter) + 1,
                "an effect switched on is put into a full rack, in its usual place, in place of one that is off");
        expect (FxRack::holdingOn (held, v.v) == held, "and a rack that holds it is left as it is");

        // adding: one more effect, where holdingOn puts it; in a full rack in place of one that is
        // off, never of one that is on (the plug-in adds an effect switched on from outside the rack)
        expect (FxRack::adding (FxRack(), Fx::Hyper, v.v) == held && FxRack::adding (held, Fx::Hyper, v.v) == held,
                "adding an effect puts it where holdingOn does, and adding one already there changes nothing");
        ParamValues allOn = v;
        for (int i = 0; i < FxRack().count; ++i) allOn[fxOnParam (FxRack().slot[i])] = 1.0f;
        expect (FxRack::adding (FxRack(), Fx::Hyper, allOn.v) == FxRack(), "with every slot holding an effect that is on, there is no room");
        allOn[fxOnParam (Fx::Delay)] = 0.0f;
        const FxRack swapped = FxRack::adding (FxRack(), Fx::Hyper, allOn.v);
        bool kept = true;
        for (int i = 0; i < FxRack().count; ++i)
            kept = kept && (FxRack().slot[i] == Fx::Delay || swapped.contains (FxRack().slot[i]));
        expect (swapped.contains (Fx::Hyper) && ! swapped.contains (Fx::Delay) && kept && swapped.count == kRackSlots,
                "with one effect off, the new one takes its place and every effect that is on stays");
    }

    // ---- the sound ----
    auto engine = std::make_unique<Engine>();
    engine->prepare (48000.0);
    engine->setResources (resources());
    ParamValues p;
    p[oscParam (0, OscP::PhaseRand)] = 0.0f;
    p[fxOnParam (Fx::Reverb)] = 1.0f;
    p[fxOnParam (Fx::Distortion)] = 1.0f;
    p[pid::DistDrive] = 0.9f;
    p[pid::DistType] = (float) DistType::HardClip;

    const auto play = [&] (const FxRack& r, const ParamValues& values, int length = 24000)
    {
        engine->setFxRack (r);
        engine->params() = values;
        engine->reset();
        return render (*engine, { on (0, 57) }, length, 64);
    };
    FxRack noReverb = FxRack::empty();
    noReverb.slot[noReverb.count++] = Fx::Distortion;
    ParamValues reverbOff = p;
    reverbOff[fxOnParam (Fx::Reverb)] = 0.0f;
    const Audio out = play (noReverb, p), off = play (noReverb, reverbOff);
    // (the plug-in puts an effect that is switched on into the rack, where there is room: the
    // processor test effects-switched-on)
    expect (std::memcmp (out.l.data(), off.l.data(), sizeof (float) * out.l.size()) == 0 && out.rms() > 0.01,
            "the engine plays only the rack: an effect that is on but not in it does nothing there");

    // swapping the distortion for the EQ, then back, while a note plays: no jump bigger than the sound makes anyway
    const auto steepest = [] (const Audio& a, size_t from, size_t to)
    {
        float worst = 0.0f;
        for (size_t i = std::max<size_t> (from, 1); i < std::min (to, a.l.size()); ++i)
            worst = std::max ({ worst, std::abs (a.l[i] - a.l[i - 1]), std::abs (a.r[i] - a.r[i - 1]) });
        return worst;
    };
    FxRack withEq = FxRack::empty();
    withEq.slot[withEq.count++] = Fx::Eq;
    ParamValues loud = p;
    loud[oscParam (0, OscP::On)] = 0.0f;                 // a sine, whose own steps are small: a cut would stand out
    loud[pid::SubOn] = 1.0f;
    loud[pid::SubShape] = (float) SubShape::Sine;
    loud[pid::SubOctave] = 0.0f;
    loud[fxOnParam (Fx::Eq)] = 1.0f;
    loud[pid::EqMidGain] = 18.0f;
    loud[fxOnParam (Fx::Reverb)] = 0.0f;
    engine->setFxRack (noReverb);
    engine->params() = loud;
    engine->reset();
    Audio swapped;
    {
        const int total = 48000, swapAt = 64 * 188, backAt = 64 * 375;      // (where blocks begin)
        swapped.l.assign ((size_t) total, 0.0f);
        swapped.r.assign ((size_t) total, 0.0f);
        Event first = on (0, 57);
        for (int pos = 0; pos < total; pos += 64)
        {
            if (pos == swapAt) engine->setFxRack (withEq);
            if (pos == backAt) engine->setFxRack (noReverb);
            engine->process (swapped.l.data() + pos, swapped.r.data() + pos, 64, pos == 0 ? &first : nullptr, pos == 0 ? 1 : 0, {});
        }
        const float before = std::max (steepest (swapped, 4800, swapAt - 64), steepest (swapped, swapAt + 2000, backAt - 64));
        const float during = std::max (steepest (swapped, swapAt - 64, swapAt + 1500), steepest (swapped, backAt - 64, backAt + 1500));
        expect (swapped.finite() && during <= 1.25f * before, "swapping one effect for another fades: no click",
                "steepest step " + num (during) + " against " + num (before) + " before and after");
    }
    engine->setFxRack (FxRack());
}

void randomPatches (int patches)
{
    Random rnd;
    const auto& table = paramTable();

    for (double sr : { 44100.0, 96000.0 })
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare (sr);
        engine->setResources (resources());

        for (int n = 0; n < patches; ++n)
        {
            ParamValues p;
            for (int i = 0; i < kNumParams; ++i)
            {
                const ParamInfo& info = table[(size_t) i];
                const float norm = rnd.uni() < 0.15f ? (rnd.uni() < 0.5f ? 0.0f : 1.0f) : rnd.uni();
                p[i] = info.isDiscrete() ? std::round (info.toValue (norm)) : info.toValue (norm);
            }
            p[pid::LimiterOn] = 1.0f;
            p[pid::Oversample] = (float) rnd.below (2);
            p[pid::MasterVolume] = 0.0f;
            p[pid::AmpLevel] = 0.5f + 0.5f * rnd.uni();
            p[envParam (0, EnvP::Sustain)] = 0.3f + 0.7f * rnd.uni();
            p[oscParam (0, OscP::On)] = 1.0f;

            ModMatrix m;
            for (int k = 0; k < 12; ++k)
            {
                const int dest = rnd.below (kNumParams);
                if (table[(size_t) dest].isModulatable())
                    m.add (1 + rnd.below (ModSrc::Count - 1), dest, rnd.uni() * 2.0f - 1.0f, rnd.uni() < 0.5f, rnd.uni() < 0.3f ? 1 + rnd.below (ModSrc::Count - 1) : (int) ModSrc::None);
            }
            engine->setModMatrix (m);
            engine->setFxRack (randomRack (rnd));
            engine->params() = p;
            engine->reset();

            std::vector<Event> events;
            const int length = (int) (0.35 * sr);
            for (int k = 0; k < 5; ++k)
            {
                const int note = 24 + rnd.below (72), at = rnd.below (length / 2);
                events.push_back (on (at, note, 0.1f + 0.9f * rnd.uni()));
                events.push_back (off (at + 200 + rnd.below (length / 2), note));
            }
            Event bend; bend.type = Event::PitchBend; bend.offset = rnd.below (length); bend.value = rnd.uni() * 2.0f - 1.0f; events.push_back (bend);
            Event wheel; wheel.type = Event::Controller; wheel.number = 1; wheel.offset = rnd.below (length); wheel.value = rnd.uni(); events.push_back (wheel);

            Transport tr; tr.playing = rnd.uni() < 0.5f; tr.bpm = 60.0 + 140.0 * rnd.uni();
            const int tripsBefore = engine->display().guardTrips.load();
            const Audio a = render (*engine, events, length + (int) (0.15 * sr), 64 + rnd.below (512), tr);
            // (the output's safety net makes any output finite and quiet enough: what would show a
            // source going wrong is that the net had to step in)
            const int trips = engine->display().guardTrips.load() - tripsBefore;
            const bool ok = a.finite() && a.peak() <= 1.0f && trips == 0;
            expect (ok, "random patch stays finite and inside full scale without the safety net",
                    "patch " + num (n) + " at " + num (sr) + " Hz, peak " + num (a.peak()) + ", safety net " + num (trips) + " times");
            if (! ok) break;
        }
    }
}
} // namespace

int main (int argc, char** argv)
{
    const bool quick = argc > 1 && std::strcmp (argv[1], "--quick") == 0;

    underACommaLocale();
    parameterTable();
    parameterOrder();
    factoryContent();
    waveTools();
    importedTables();
    tuning();
    scala();
    heldNotesCarryOn();
    silenceAndRelease();
    blockSizes();
    oscDirect();
    voiceLimit();
    cleanWarpsAndFm();
    tableSwap();
    granularDensity();
    sequencers();
    macros();
    effectsFromTheStart();
    rack();
    newEffects();
    newEffectsGlide();
    filtersUnderFastModulation();
    filterTypeChange();
    effectsHoldTheirLevel();
    freezeAfterReset();
    newEffectsInTheEngine();
    plainControls();
    reverb();
    randomPatches (quick ? 40 : 250);

    std::printf ("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
