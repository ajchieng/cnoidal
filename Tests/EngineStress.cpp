// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - engine stress and regression cases. Plain C++ against the engine library, no JUCE.
//
// The first half plays random patches far harder than EngineTests does: sample rates from 8 to
// 384 kHz, blocks of 1 to 8192 samples, tempos from 0 to 5000, edits and resource swaps while
// notes sound, values far outside their ranges, missing wavetables and samples. The second half
// holds one case for each fault that was found and fixed, so that none of them comes back.
//
//   CnoidalEngineStress                  a short pass (what ctest runs)
//   CnoidalEngineStress --long           700 patches of each kind instead of 40
//   CnoidalEngineStress --seed 0x1234    another sequence of patches
//   CnoidalEngineStress --only <case>    one named case (the table is at the end of this file)
//
// Worth running under the sanitizers too (-DCNOIDAL_SANITIZE=address), and as Intel code under
// Rosetta: a number that is not a number converts to 0 on Apple silicon and to the most negative
// integer on Intel, so some faults only crash there. ctest does the Intel run where it can.

#include "Engine/Engine.h"
#include "Engine/Fft.h"
#include "Engine/Oscillator.h"
#include "Engine/TextureFactory.h"
#include "TestTime.h"
#include "Engine/WavetableFactory.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#if ! defined (_WIN32)
 #include <unistd.h>
#endif

using namespace cno;

namespace
{
int failures = 0, checks = 0;

void expect (bool ok, const std::string& what)
{
    ++checks;
    if (! ok)
    {
        ++failures;
        std::printf ("FAIL  %s\n", what.c_str());
        std::fflush (stdout);
    }
}

std::string num (double v) { char b[48]; std::snprintf (b, sizeof (b), "%.4g", v); return b; }

// A case that never returns (a frozen audio thread) ends the run here and not at ctest's time limit.
void deadline (unsigned seconds)
{
   #if ! defined (_WIN32)
    alarm (seconds);
   #else
    (void) seconds;
   #endif
}

struct Random
{
    uint32_t s;
    explicit Random (uint32_t seed) : s (seed ? seed : 1u) {}
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    int below (int n) { return std::min (n - 1, (int) (uni() * (float) n)); }
    bool chance (float p) { return uni() < p; }
};

// =============================================================================================
// Random patches
// =============================================================================================
std::shared_ptr<Resources> someResources (Random& rnd, bool allowHoles)
{
    auto res = std::make_shared<Resources>();
    for (int i = 0; i < kNumOscs; ++i)
    {
        if (! (allowHoles && rnd.chance (0.5f)))
            res->table[i] = buildFactoryTable (rnd.below (numFactoryTables()));
        if (! (allowHoles && rnd.chance (0.5f)))
            res->sample[i] = buildFactorySample (rnd.below (numFactorySamples()));
    }
    return res;
}

float pick (Random& rnd, const ParamInfo& info, bool hostile)
{
    if (hostile && rnd.chance (0.2f))
    {
        const float span = info.max - info.min;
        switch (rnd.below (5))
        {
            case 0:  return info.max + span * 10.0f;
            case 1:  return info.min - span * 10.0f;
            case 2:  return 1.0e9f;
            case 3:  return -1.0e9f;
            default: return info.max + 1.0f;
        }
    }
    const float norm = rnd.chance (0.3f) ? (rnd.chance (0.5f) ? 0.0f : 1.0f) : rnd.uni();
    const float v = info.toValue (norm);
    return info.isDiscrete() ? std::round (v) : v;
}

enum class Kind { inRange, noResources, hostile };

// inRange       legal values, odd sample rates, block sizes and tempos, edits while notes sound
// noResources   the same with no wavetables or samples loaded, or only some of them
// hostile       values far outside their ranges, as a damaged saved state might hand over
void randomPatches (Kind kind, int patches, uint32_t seed)
{
    const bool hostile = kind == Kind::hostile, holes = kind == Kind::noResources;
    const char* const name = hostile ? "hostile" : (holes ? "no resources" : "in range");
    static const double rates[] = { 8000.0, 11025.0, 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 384000.0 };
    static const int blocks[] = { 1, 2, 3, 7, 16, 17, 63, 64, 65, 256, 513, 1024, 4096, 8192 };
    static const double tempos[] = { 0.0, 1.0, 20.0, 60.0, 120.0, 174.0, 300.0, 999.0, 5000.0 };
    const auto& table = paramTable();

    Random rnd (seed);
    auto engine = std::make_unique<Engine>();
    std::vector<float> l (8192), r (8192);
    int failed = 0;

    for (int n = 0; n < patches && failed < 8; ++n)
    {
        const uint32_t patchSeed = rnd.s;
        const double wanted = rates[rnd.below ((int) (sizeof (rates) / sizeof (rates[0])))];
        if (n == 0 || rnd.chance (0.5f)) engine->prepare (wanted);         // sometimes keep the old rate and state
        const double rate = engine->sampleRate();

        if (! holes || rnd.chance (0.7f)) engine->setResources (someResources (rnd, holes));
        else                              engine->setResources (nullptr);

        ParamValues p;
        for (int i = 0; i < kNumParams; ++i) p[i] = pick (rnd, table[(size_t) i], hostile);
        for (int o = 0; o < kNumOscs; ++o) if (rnd.chance (0.7f)) p[oscParam (o, OscP::On)] = 1.0f;
        if (! hostile) p[pid::AmpLevel] = std::max (p[pid::AmpLevel], 0.3f);

        ModMatrix m;
        const int routes = rnd.below (kMaxModConnections + 1);
        for (int k = 0; k < routes; ++k)
        {
            const int dest = rnd.below (kNumParams);
            if (table[(size_t) dest].isModulatable())
                m.add (1 + rnd.below (ModSrc::Count - 1), dest, rnd.chance (0.3f) ? (rnd.chance (0.5f) ? 1.0f : -1.0f) : rnd.uni() * 2.0f - 1.0f,
                       rnd.chance (0.5f), rnd.chance (0.3f) ? 1 + rnd.below (ModSrc::Count - 1) : (int) ModSrc::None);
        }
        engine->setModMatrix (m);
        engine->params() = p;
        if (rnd.chance (0.5f)) engine->reset();

        Transport tr;
        tr.playing = rnd.chance (0.6f);
        tr.bpm = hostile && rnd.chance (0.1f) ? -120.0 : tempos[rnd.below (9)];
        tr.ppq = rnd.chance (0.2f) ? -8.0 : rnd.uni() * 1000.0;

        const int total = 6000 + rnd.below (30000);
        const int tripsBefore = engine->display().guardTrips.load();
        int pos = 0, held[16], numHeld = 0;
        bool bad = false, limiterAlways = true;
        float peak = 0.0f;

        while (pos < total && ! bad)
        {
            const int block = rnd.chance (0.3f) ? 1 + rnd.below (8192) : blocks[rnd.below ((int) (sizeof (blocks) / sizeof (blocks[0])))];
            const int numSamples = std::min (block, total - pos);

            std::vector<Event> events;
            const int numEvents = rnd.below (6);
            for (int k = 0; k < numEvents; ++k)
            {
                Event e;
                e.offset = rnd.below (numSamples);
                e.channel = (uint8_t) rnd.below (16);
                switch (rnd.below (10))
                {
                    case 0: case 1: case 2: case 3:
                        e.type = Event::NoteOn;
                        e.number = (uint8_t) (rnd.chance (0.2f) ? (rnd.chance (0.5f) ? 0 : 127) : rnd.below (128));
                        e.value = rnd.chance (0.1f) ? 0.0f : (rnd.chance (0.1f) ? 1.0f : rnd.uni());
                        if (numHeld < 16) held[numHeld++] = e.number;
                        break;
                    case 4: case 5:
                        e.type = Event::NoteOff;
                        e.number = (uint8_t) (numHeld > 0 && rnd.chance (0.8f) ? held[--numHeld] : rnd.below (128));
                        break;
                    case 6:
                        e.type = Event::PitchBend;
                        e.value = rnd.chance (0.3f) ? (rnd.chance (0.5f) ? -1.0f : 1.0f) : rnd.uni() * 2.0f - 1.0f;
                        break;
                    case 7:
                        e.type = rnd.chance (0.5f) ? Event::ChannelPressure : Event::PolyPressure;
                        e.number = (uint8_t) rnd.below (128);
                        e.value = rnd.uni();
                        break;
                    case 8:
                    {
                        static const int ccs[] = { 1, 64, 74, 7, 10, 11, 120, 123, 0, 127, 66 };
                        e.type = Event::Controller;
                        e.number = (uint8_t) ccs[rnd.below (11)];
                        e.value = rnd.chance (0.5f) ? (rnd.chance (0.5f) ? 0.0f : 1.0f) : rnd.uni();
                        break;
                    }
                    default:
                        e.type = rnd.chance (0.5f) ? Event::AllNotesOff : Event::AllSoundOff;
                        break;
                }
                events.push_back (e);
            }
            std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });

            // edits while notes sound: a handful of parameters, sometimes the whole patch
            if (rnd.chance (0.3f))
            {
                const int edits = rnd.chance (0.1f) ? kNumParams : 1 + rnd.below (6);
                for (int k = 0; k < edits; ++k)
                {
                    const int id = edits == kNumParams ? k : rnd.below (kNumParams);
                    engine->params()[id] = pick (rnd, table[(size_t) id], hostile);
                }
            }
            if (rnd.chance (0.05f)) engine->setResources (someResources (rnd, holes));
            if (rnd.chance (0.05f))
            {
                // a new rack: one to eight effects in a random order, put in and taken out while notes play
                uint8_t all[Fx::Count];
                for (int fx = 0; fx < Fx::Count; ++fx) all[fx] = (uint8_t) fx;
                for (int i = Fx::Count - 1; i > 0; --i) std::swap (all[i], all[rnd.below (i + 1)]);
                FxRack rack = FxRack::empty();
                rack.count = (uint8_t) (1 + rnd.below (kRackSlots));
                std::copy (all, all + rack.count, rack.slot);
                engine->setFxRack (rack);
            }
            if (rnd.chance (0.03f)) engine->requestPanic();
            if (rnd.chance (0.02f)) engine->requestReset();
            if (rnd.chance (0.05f)) { tr.ppq = rnd.uni() * 64.0; tr.playing = ! tr.playing; }
            if (rnd.chance (0.05f)) tr.bpm = tempos[rnd.below (9)];

            if (engine->params()[pid::LimiterOn] < 0.5f) limiterAlways = false;
            engine->process (l.data(), r.data(), numSamples, events.data(), (int) events.size(), tr);
            engine->collectGarbage();

            for (int i = 0; i < numSamples; ++i)
            {
                if (! std::isfinite (l[(size_t) i]) || ! std::isfinite (r[(size_t) i])) { bad = true; break; }
                peak = std::max ({ peak, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) });
            }
            if (tr.playing && tr.bpm > 0.0) tr.ppq += numSamples * tr.bpm / (60.0 * rate);
            pos += numSamples;
        }

        // With the limiter on for the whole patch, legal settings stay inside full scale. The
        // output's safety net makes anything finite and clamps it to +-64 before it gets here, so
        // what shows a source that went wrong (NaN, infinity, a blow-up) is how often the net had to
        // step in: never, for settings inside their ranges. Hostile values may need it; that is
        // what it is for.
        const int trips = engine->display().guardTrips.load() - tripsBefore;
        const bool tooLoud = ! hostile && limiterAlways && peak > 1.0f;
        const bool tripped = ! hostile && trips > 0;
        const bool ok = ! bad && ! tooLoud && ! tripped && peak <= 1.0e4f;
        char seedText[16];
        std::snprintf (seedText, sizeof (seedText), "0x%08x", patchSeed);
        expect (ok, std::string ("random patch (") + name + ") " + num (n) + ", seed " + seedText + ", at " + num (rate) + " Hz: "
                        + (bad ? "output not finite" : "peak " + num (peak)) + ", safety net " + num (trips) + " times");
        if (! ok)
        {
            ++failed;
            engine = std::make_unique<Engine>();
            engine->prepare (wanted);
        }
    }
}

// =============================================================================================
// Named cases
// =============================================================================================
std::shared_ptr<Resources> basicResources (const char* sample = nullptr)
{
    auto res = std::make_shared<Resources>();
    for (int i = 0; i < kNumOscs; ++i)
    {
        res->table[i] = buildFactoryTable (0);
        res->sample[i] = buildFactorySample (sample != nullptr ? findFactorySample (sample) : 0);
    }
    return res;
}

std::unique_ptr<Engine> makeEngine (const char* sample = nullptr, double rate = 48000.0)
{
    auto e = std::make_unique<Engine>();
    e->prepare (rate);
    e->setResources (basicResources (sample));
    return e;
}

Event event (Event::Type type, int number, float value = 0.8f, int offset = 0)
{
    Event e;
    e.type = type;
    e.number = (uint8_t) number;
    e.value = value;
    e.offset = offset;
    return e;
}

struct Heard
{
    double peak = 0.0;          // over the whole stretch
    double last = 0.0;          // of its last block
    bool finite = true;
    int voices = 0;             // the most that sounded at once
};

// Plays `blocks` blocks; the events go into the first one.
Heard play (Engine& e, int blocks, const Event* first = nullptr, int numFirst = 0, Transport* clock = nullptr, int block = 512)
{
    std::vector<float> l ((size_t) block), r ((size_t) block);
    Transport still;
    Transport& tr = clock != nullptr ? *clock : still;
    Heard h;
    for (int b = 0; b < blocks; ++b)
    {
        e.process (l.data(), r.data(), block, b == 0 ? first : nullptr, b == 0 ? numFirst : 0, tr);
        h.last = 0.0;
        for (int i = 0; i < block; ++i)
        {
            if (! std::isfinite (l[(size_t) i]) || ! std::isfinite (r[(size_t) i])) h.finite = false;
            h.last = std::max (h.last, (double) std::max (std::abs (l[(size_t) i]), std::abs (r[(size_t) i])));
        }
        h.peak = std::max (h.peak, h.last);
        h.voices = std::max (h.voices, e.display().activeVoices.load());
        if (tr.playing && std::isfinite (tr.ppq) && std::isfinite (tr.bpm))
            tr.ppq += block * tr.bpm / (60.0 * e.sampleRate());
    }
    return h;
}

const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

const char* badName (float v) { return std::isnan (v) ? "NaN" : (v > 0.0f ? "+infinity" : "-infinity"); }

// ---------------------------------------------------------------------------------------------
// A parameter that is not a number for a moment (a host or a damaged state can hand one over)
// must not break the sound for good: once the value is put right, notes play again.
void nonFiniteParameters()
{
    auto e = makeEngine();
    int reported = 0;
    for (int id = 0; id < kNumParams && reported < 10; ++id)
        for (float bad : { kNaN, kInf, -kInf })
        {
            ParamValues p;
            e->params() = p;
            e->requestReset();
            const Event on = event (Event::NoteOn, 60);
            const Heard before = play (*e, 12, &on, 1);

            e->params()[id] = bad;
            const Heard during = play (*e, 5);
            e->params()[id] = p[id];                                   // the value is put right

            const Event off = event (Event::NoteOff, 60), again = event (Event::NoteOn, 64);
            const Heard gap = play (*e, 4, &off, 1);
            const Heard after = play (*e, 20, &again, 1);

            const bool finite = before.finite && during.finite && gap.finite && after.finite;
            const bool back = after.peak > 0.3 * before.peak && before.peak > 1.0e-3;
            ++checks;
            if (! finite || ! back)
            {
                ++failures; ++reported;
                std::printf ("FAIL  %s as %s for five blocks: %s (level before %s, with a new note after it was put right %s)\n",
                             paramInfo (id).id.c_str(), badName (bad), finite ? "the sound does not come back" : "output not finite",
                             num (before.peak).c_str(), num (after.peak).c_str());
                e = makeEngine();
            }
        }

    // The value is stopped where it comes in: the safety net on the output is never needed.
    expect (e->display().guardTrips.load() == 0, "no parameter that is not a number gets as far as the output's safety net ("
                + num (e->display().guardTrips.load()) + " trips)");

    // ... and the text of one never becomes a value
    for (int id : { (int) pid::MasterVolume, filterParam (0, FltP::Cutoff), oscParam (0, OscP::Fine), (int) pid::AmpLevel })
        for (const char* text : { "nan", "NaN", "-nan", "inf", "-inf", "infinity", "1e999", "nan(1)" })
        {
            float out = 0.0f;
            const bool parsed = paramInfo (id).parse (text, out);
            expect (! parsed || std::isfinite (out), std::string ("typing \"") + text + "\" for " + paramInfo (id).id + " gives a value that is not a number");
        }
}

// A route whose amount is not a number must do nothing, on every destination.
void nonFiniteModulation()
{
    const auto& table = paramTable();
    ParamValues p;
    for (int i = 0; i < kNumParams; ++i)
        if (table[(size_t) i].type == PType::Bool && table[(size_t) i].id.find ("_on") != std::string::npos)
            p[i] = 1.0f;                                               // every module on, so every destination matters
    p[pid::ArpOn] = 0.0f;
    p[pid::MpeOn] = 0.0f;

    auto e = makeEngine();
    e->params() = p;
    const Event on = event (Event::NoteOn, 60);
    const double reference = play (*e, 20, &on, 1).peak;
    expect (reference > 1.0e-3, "the sound used to test routes is audible");

    int reported = 0, tested = 0;
    for (int dest = 0; dest < kNumParams && reported < 10; ++dest)
    {
        if (! table[(size_t) dest].isModulatable()) continue;
        for (float bad : { kNaN, kInf })
        {
            e->params() = p;
            ModMatrix m;
            m.add (ModSrc::Velocity, dest, bad, false);
            e->setModMatrix (m);
            e->requestReset();
            const Heard h = play (*e, 20, &on, 1);
            ++tested; ++checks;
            if (! h.finite || h.peak < 0.25 * reference)
            {
                ++failures; ++reported;
                std::printf ("FAIL  a route to %s with the amount %s: %s (peak %s against %s without the route)\n", table[(size_t) dest].id.c_str(),
                             badName (bad), h.finite ? "the sound is gone" : "output not finite", num (h.peak).c_str(), num (reference).c_str());
                e = makeEngine();
            }
        }
    }
    expect (tested > 100, "routes to more than a hundred destinations were tested");
    expect (e->display().guardTrips.load() == 0, "no route with such an amount gets as far as the output's safety net ("
                + num (e->display().guardTrips.load()) + " trips)");
}

// A host that hands over a tempo or a song position that is not a number must not stop the
// audio callback from returning, with the arpeggiator on (it counts samples to its next step).
void nonFiniteClock()
{
    const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    struct Clock { double ppq, bpm; const char* what; };
    for (const Clock c : { Clock { nan, 120.0, "position NaN" }, Clock { inf, 120.0, "position infinite" }, Clock { -inf, 120.0, "position -infinite" },
                           Clock { 4.0, nan, "tempo NaN" }, Clock { 4.0, inf, "tempo infinite" }, Clock { nan, nan, "position and tempo NaN" } })
    {
        std::printf ("  (clock: %s)\n", c.what);
        std::fflush (stdout);
        deadline (30);

        auto e = makeEngine();
        ParamValues p;
        p[pid::ArpOn] = 1.0f;
        p[lfoParam (0, LfoP::Sync)] = 1.0f;                            // a tempo-synced LFO reads the position too
        e->params() = p;

        Transport tr;
        tr.playing = true;
        tr.bpm = 120.0;
        const Event on = event (Event::NoteOn, 60);
        const Heard good = play (*e, 60, &on, 1, &tr);

        Transport broken = tr;
        broken.ppq = c.ppq;
        broken.bpm = c.bpm;
        const Heard during = play (*e, 20, nullptr, 0, &broken);       // a frozen callback never gets past this line

        const Heard after = play (*e, 60, nullptr, 0, &tr);            // the clock is sound again: the arpeggio goes on
        expect (good.finite && during.finite && after.finite, std::string ("output stays finite with the ") + c.what);
        expect (after.peak > 0.3 * good.peak && good.peak > 1.0e-3, std::string ("the arpeggio plays on after the ") + c.what
                    + " (peak " + num (after.peak) + " against " + num (good.peak) + ")");
        deadline (0);
    }
}

// Changing VOICE MODE while a key is held must not leave that note where no key-up can find it.
void voiceModeSwitch()
{
    static const char* const names[] = { "Poly", "Mono", "Legato" };
    for (int from = 0; from < VoiceMode::Count; ++from)
        for (int to = 0; to < VoiceMode::Count; ++to)
        {
            if (from == to) continue;
            auto e = makeEngine();
            ParamValues p;
            p[pid::VoiceMode] = (float) from;
            p[envParam (0, EnvP::Release)] = 0.01f;
            p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f;
            e->params() = p;

            const Event on = event (Event::NoteOn, 60), off = event (Event::NoteOff, 60);
            const Heard held = play (*e, 20, &on, 1);
            e->params()[pid::VoiceMode] = (float) to;
            play (*e, 4);
            const Heard after = play (*e, 100, &off, 1);               // one second after the key came up
            expect (held.peak > 1.0e-3 && after.last < 1.0e-3, std::string ("a key held across ") + names[from] + " -> " + names[to]
                        + " stops when it is let go (level " + num (after.last) + " a second later)");
        }
}

// MONO and LEGATO play on one voice. A key pressed in the last moment of the note before, as its
// release runs out, must still sound: the voice must not be retired with the new note on it.
void monoRetrigger()
{
    static const char* const names[] = { "Poly", "Mono", "Legato" };
    for (int mode : { (int) VoiceMode::Mono, (int) VoiceMode::Legato })
    {
        auto e = makeEngine();
        ParamValues p;
        p[pid::VoiceMode] = (float) mode;
        p[envParam (0, EnvP::Release)] = 0.01f;
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f;
        e->params() = p;

        const Event on = event (Event::NoteOn, 60), off = event (Event::NoteOff, 60), next = event (Event::NoteOn, 64);
        const Heard held = play (*e, 20, &on, 1);
        expect (held.last > 1.0e-3, std::string ("a held ") + names[mode] + " note sounds");

        // how many samples after the key-up the voice is retired
        play (*e, 1, &off, 1, nullptr, 1);
        int retired = 1;
        while (retired < 48000 && e->display().activeVoices.load() > 0) { play (*e, 1, nullptr, 0, nullptr, 1); ++retired; }
        expect (retired > 64 && retired < 48000, std::string ("the ") + names[mode] + " voice is retired after its release (" + num (retired) + " samples)");

        // ... and a new key at every sample around that moment
        int silent = 0, firstSilent = 0;
        for (int wait = std::max (1, retired - 80); wait <= retired + 32; ++wait)
        {
            e->requestReset();
            play (*e, 20, &on, 1);
            play (*e, 1, &off, 1, nullptr, wait);
            const Heard h = play (*e, 20, &next, 1);
            if (! h.finite || ! (h.last > 0.3 * held.last))
            {
                if (silent++ == 0) firstSilent = wait;
            }
        }
        expect (silent == 0, std::string (names[mode]) + ": a key pressed as the note before dies away sounds (silent for " + num (silent)
                    + " of 113 moments, the first " + num (firstSilent) + " samples after the key-up; the voice is retired after " + num (retired) + ")");
    }
}

// With the arpeggiator on, the pedal latches the keys; it must not also sustain every note the
// arpeggiator plays, or they pile up.
void arpWithPedal()
{
    for (int pedal = 0; pedal < 2; ++pedal)
    {
        auto e = makeEngine();
        ParamValues p;
        p[pid::ArpOn] = 1.0f;
        p[pid::ArpGate] = paramInfo (pid::ArpGate).toValue (0.3f);
        p[envParam (0, EnvP::Release)] = 0.01f;
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f;
        e->params() = p;

        Transport tr;
        tr.playing = true;
        tr.bpm = 120.0;
        Event events[5];
        int n = 0;
        if (pedal != 0) events[n++] = event (Event::Controller, 64, 1.0f);
        for (int note : { 48, 52, 55, 60 }) events[n++] = event (Event::NoteOn, note);

        play (*e, 1500, events, n, &tr, 64);                           // two seconds in
        const Heard h = play (*e, 750, nullptr, 0, &tr, 64);           // ... and the second after that
        expect (h.peak > 1.0e-3 && h.voices <= 2, std::string ("arpeggio of a four-note chord, pedal ") + (pedal != 0 ? "down" : "up")
                    + ": notes do not pile up (" + num (h.voices) + " voices at once)");
    }
}

// LOOP END stepped to a point behind the play position (an LFO or automation can do that): the
// loop crossfade must fade, not extrapolate.
void loopEndStep()
{
    for (int quality = 0; quality < 3; ++quality)
    {
        auto e = makeEngine ("Analog Strings");
        const int loopEnd = oscParam (0, OscP::SmpLoopEnd);
        ParamValues p;
        p[oscParam (0, OscP::Type)] = (float) OscType::Sample;
        p[oscParam (0, OscP::SmpLoop)] = (float) LoopMode::Forward;
        p[oscParam (0, OscP::SmpLoopStart)] = 0.25f;
        p[loopEnd] = 0.9f;
        p[oscParam (0, OscP::SmpXfade)] = 0.1f;
        p[oscParam (0, OscP::UniVoices)] = 1.0f;
        p[pid::Oversample] = (float) quality;
        p[pid::LimiterOn] = 0.0f;
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f; p[pid::ChorusOn] = 0.0f;
        p[lfoParam (0, LfoP::Type)] = (float) LfoType::Shape;
        p[lfoParam (0, LfoP::Sync)] = 0.0f;
        p[lfoParam (0, LfoP::Mode)] = (float) LfoMode::Trigger;
        p[lfoParam (0, LfoP::Smooth)] = 0.0f;
        p[lfoParam (0, LfoP::Rate)] = 1.0f / 7.6f;                     // the square steps 3.8 s into the note
        e->params() = p;

        LfoShapes shapes;
        LfoShape square;
        square.add (0.0f, 0.0f); square.add (0.5f, 0.0f); square.add (0.5f, 1.0f); square.add (1.0f, 1.0f);
        shapes.shape[0] = square;
        e->setLfoShapes (shapes);
        ModMatrix m;
        m.add (ModSrc::Lfo1, loopEnd, -0.4f, false);                   // 90 % -> 50 % when the LFO steps up
        e->setModMatrix (m);

        const Event on = event (Event::NoteOn, 60);
        play (*e, 375, &on, 1, nullptr, 64);                           // the first half second: the attack
        const Heard steady = play (*e, 2250, nullptr, 0, nullptr, 64); // 0.5 s to 3.5 s
        const Heard step = play (*e, 1125, nullptr, 0, nullptr, 64);   // 3.5 s to 5 s: the step is in here
        expect (steady.finite && step.finite && steady.peak > 1.0e-3 && step.peak <= 1.5 * steady.peak,
                "LOOP END stepping behind the play position at " + num (1 << quality) + "x: peak " + num (step.peak) + " against " + num (steady.peak) + " steady");
    }
}

// A sound file in floating point can hold any number at all. One with samples near the largest a
// float can be must not overflow the interpolation and reach the output as something that is not
// a number.
void overloudSample()
{
    const float huge = std::numeric_limits<float>::max();
    std::vector<float> left (24000), right (24000);
    for (size_t i = 0; i < left.size(); ++i)
    {
        left[i]  = (i % 7 < 3 ? huge : -huge) * (i % 5 == 0 ? 0.5f : 1.0f);
        right[i] = i % 11 == 0 ? kInf : (i % 13 == 0 ? kNaN : -left[i]);
    }
    const auto sample = SampleData::create ("Too loud", "test", 48000.0, left.data(), right.data(), (int) left.size());

    float most = 0.0f;
    bool finite = true;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < sample->numFrames; ++i)
        {
            const float v = sample->data (c)[i];
            if (! std::isfinite (v)) finite = false;
            most = std::max (most, std::abs (v));
        }
    expect (finite && most <= SampleData::kMaxLevel, "a sample with values up to " + num (huge) + " is stored within +/-"
                + num (SampleData::kMaxLevel) + " (largest stored " + num (most) + ")");

    for (int quality = 0; quality < 3; ++quality)
    {
        auto e = makeEngine();
        auto res = basicResources();
        res->sample[0] = sample;
        e->setResources (res);

        ParamValues p;
        p[oscParam (0, OscP::Type)] = (float) OscType::Sample;
        p[oscParam (0, OscP::SmpLoop)] = (float) LoopMode::Forward;
        p[oscParam (1, OscP::On)] = 1.0f;
        p[oscParam (1, OscP::XmodMode)] = (float) XmodMode::FM;        // ... and it modulates the next oscillator too
        p[oscParam (1, OscP::XmodSrc)] = (float) XmodSrc::OscA;
        p[oscParam (1, OscP::Xmod)] = 1.0f;
        p[pid::Oversample] = (float) quality;
        p[pid::LimiterOn] = 0.0f;
        e->params() = p;

        const Event on = event (Event::NoteOn, 67);
        const Heard h = play (*e, 60, &on, 1);
        expect (h.finite && e->display().guardTrips.load() == 0, "playing it at " + num (1 << quality) + "x: the output is finite and the safety net is not needed (peak "
                    + num (h.peak) + ", " + num (e->display().guardTrips.load()) + " trips)");
    }
}

// A song slower than 20 BPM: the arpeggiator keeps its time, and is not run as if at 20.
void slowTempo()
{
    for (double tempo : { 10.0, 5.0 })
    {
        auto e = makeEngine();
        ParamValues p;
        p[pid::ArpOn] = 1.0f;
        p[pid::ArpGate] = paramInfo (pid::ArpGate).toValue (0.3f);
        p[envParam (0, EnvP::Release)] = 0.01f;
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f;
        e->params() = p;
        Transport tr;
        tr.bpm = tempo;                                                 // stopped: the arpeggiator keeps its own time at the song's tempo
        const Event on = event (Event::NoteOn, 60);
        int notes = 0;
        bool sounding = false;
        std::vector<float> l (512), r (512);
        for (int b = 0; b < (int) (24.0 * 48000.0 / 512.0); ++b)          // 24 seconds
        {
            e->process (l.data(), r.data(), 512, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, tr);
            const bool now = e->display().activeVoices.load() > 0;
            if (now && ! sounding) ++notes;
            sounding = now;
        }
        const double beats = 24.0 * tempo / 60.0;
        const double expected = beats / divisionBeats ((int) std::lround (p[pid::ArpRate]));
        expect (std::abs ((double) notes - expected) <= 1.5, "the arpeggiator at " + num (tempo) + " BPM plays " + num (notes)
                    + " notes in 24 seconds (it should play about " + num (expected) + ")");
    }
}

// The host loops a region while the arpeggiator runs (Logic's cycle). After each jump back the
// arpeggiator finds the grid again, however short the loop: a loop of two steps or less used to
// leave it waiting for a step the loop never reached (a 1/2 arpeggio on a 1-bar loop played its
// two notes once, then nothing), and so did a loop shorter than a step, whose jump back was taken
// for waiting (a 4-bar arpeggio on a 1-bar loop). Hosts either split a block at the loop's end or
// give the next block the wrapped position; both are played. Each time round the loop plays the
// grid lines in it: one, for a loop shorter than a step.
void arpHostLoop()
{
    struct Loop { int division; double beats; const char* what; };
    const Loop loops[] = { { 5, 4.0, "1/2 on a 1-bar loop" }, { 8, 2.0, "1/4 on a 2-beat loop" }, { 3, 8.0, "1 bar on a 2-bar loop" },
                           { 14, 0.5, "1/16 on a half-beat loop" }, { 8, 4.0, "1/4 on a 1-bar loop" },
                           { 1, 4.0, "4 bars on a 1-bar loop" }, { 0, 4.0, "8 bars on a 1-bar loop" }, { 2, 2.0, "2 bars on a 2-beat loop" },
                           { 5, 0.5, "1/2 on a half-beat loop" } };
    constexpr double rate = 48000.0, bpm = 120.0;
    for (const auto& loop : loops)
        for (const bool split : { true, false })
        {
            auto e = makeEngine (nullptr, rate);
            ParamValues p;
            p[pid::ArpOn] = 1.0f;
            p[pid::ArpRate] = (float) loop.division;
            // (a note that outlasts the loop would run into the next time round, and not be counted)
            p[pid::ArpGate] = std::max (0.05f, std::min (paramInfo (pid::ArpGate).toValue (0.3f),
                                                         (float) (0.5 * loop.beats / divisionBeats (loop.division))));
            p[envParam (0, EnvP::Release)] = 0.005f;
            p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f;
            e->params() = p;

            const double samplesPerBeat = 60.0 / bpm * rate;
            const int passes = 6;
            std::vector<int> notes ((size_t) passes, 0);
            std::vector<float> l (512), r (512);
            Transport tr;
            tr.playing = true;
            tr.bpm = bpm;
            tr.ppq = 0.0;
            const Event on = event (Event::NoteOn, 60);
            bool first = true, sounding = false;
            int pass = 0;
            while (pass < passes)
            {
                int n = 512;
                const int toEnd = (int) std::ceil ((loop.beats - tr.ppq) * samplesPerBeat - 1.0e-6);
                if (split) n = std::max (1, std::min (n, toEnd));
                e->process (l.data(), r.data(), n, first ? &on : nullptr, first ? 1 : 0, tr);
                first = false;
                const bool now = e->display().activeVoices.load() > 0;
                if (now && ! sounding) ++notes[(size_t) pass];
                sounding = now;
                tr.ppq += n / samplesPerBeat;
                if (tr.ppq >= loop.beats - 1.0e-9)
                {
                    tr.ppq -= loop.beats;                               // the host jumps back to the loop's start
                    ++pass;
                }
            }
            const int expected = (int) std::ceil (loop.beats / divisionBeats (loop.division) - 1.0e-9);
            std::string counts;
            int total = 0;
            for (int k = 0; k < passes; ++k) { counts += (k > 0 ? " " : "") + num (notes[(size_t) k]); total += notes[(size_t) k]; }
            // split at the loop's end, every pass is whole; given the wrapped position a block late, a
            // note can fall either side of the line, but none goes missing
            bool ok = std::abs (total - expected * passes) <= 1;
            if (split)
                for (int k = 0; k < passes; ++k) ok = ok && notes[(size_t) k] == expected;
            else
                for (int k = 1; k < passes; ++k) ok = ok && std::abs (notes[(size_t) k] - expected) <= 1;
            expect (ok, std::string ("arpeggiator ") + loop.what + (split ? " (blocks split at the loop)" : " (blocks across the loop)")
                            + " plays " + num (expected) + " notes each time round: " + counts);
        }
}

// UNISON turned while a note sounds. Voices added to a Sample oscillator start a little apart, as
// at note-on (in step with voice 1 they played about 12 dB louder until the detune pulled them
// apart), and voices taken away fade out over a block on either kind of oscillator (stopped
// between two samples, they clicked).
void unisonChanges()
{
    std::vector<float> sine (96000);
    for (size_t i = 0; i < sine.size(); ++i)
        sine[i] = 0.5f * (float) std::sin (2.0 * 3.14159265358979 * 220.0 * (double) i / 48000.0);
    auto sampled = SampleData::create ("sine", "test:sine", 48000.0, sine.data(), nullptr, (int) sine.size());
    sampled->rootNote = 57.0f;
    sampled->loopable = true;
    auto res = std::make_shared<Resources>();
    for (int i = 0; i < kNumOscs; ++i) { res->table[i] = buildFactoryTable (findFactoryTable ("Sine")); res->sample[i] = sampled; }

    const auto setUp = [&] (int type, int voices)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setResources (res);
        ParamValues p;
        p[oscParam (0, OscP::Type)] = (float) type;
        p[oscParam (0, OscP::SmpLoop)] = (float) LoopMode::Forward;
        p[oscParam (0, OscP::SmpLoopStart)] = 0.1f;
        p[oscParam (0, OscP::SmpLoopEnd)] = 0.9f;
        p[oscParam (0, OscP::UniVoices)] = (float) voices;
        p[oscParam (0, OscP::UniDetune)] = 0.05f;
        p[oscParam (0, OscP::PhaseRand)] = 1.0f;                       // (voices in step would add up to about one voice)
        p[filterParam (0, FltP::On)] = 0.0f;
        p[pid::LimiterOn] = 0.0f;
        p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f; p[pid::ChorusOn] = 0.0f;
        e->params() = p;
        return e;
    };
    // a second of the note; UNISON goes to `after` voices half-way through
    const auto run = [] (Engine& e, int after)
    {
        std::vector<float> out, l (64), r (64);
        const Event on = event (Event::NoteOn, 57);
        for (int b = 0; b < 750; ++b)
        {
            if (b == 375 && after > 0) e.params()[oscParam (0, OscP::UniVoices)] = (float) after;
            e.process (l.data(), r.data(), 64, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, Transport{});
            out.insert (out.end(), l.begin(), l.end());
        }
        return out;
    };
    const auto peak = [] (const std::vector<float>& x, int from, int to)
    {
        float m = 0.0f;
        for (int i = from; i < to; ++i) m = std::max (m, std::abs (x[(size_t) i]));
        return m;
    };
    const auto jump = [] (const std::vector<float>& x, int from, int to)
    {
        float m = 0.0f;
        for (int i = std::max (1, from); i < to; ++i) m = std::max (m, std::abs (x[(size_t) i] - x[(size_t) i - 1]));
        return m;
    };
    constexpr int half = 375 * 64;

    {
        auto fromStart = setUp (OscType::Sample, 16), added = setUp (OscType::Sample, 1);
        const auto a = run (*fromStart, 0), b = run (*added, 16);
        const float atNoteOn = peak (a, half + 4800, 48000), later = peak (b, half + 4800, 48000);
        // (voices at random distances add up to about 4 times one voice, give or take what the
        // draw gives; in step, as they used to start, to 16 times: 4 times louder than that)
        expect (later <= 2.5f * atNoteOn, "Sample oscillator, UNISON 1 -> 16 during a note: peak " + num (later) + " against " + num (atNoteOn)
                    + " for 16 voices from the start");
    }
    for (const int type : { (int) OscType::Wavetable, (int) OscType::Sample })
    {
        auto e = setUp (type, 8);
        const auto x = run (*e, 1);
        // (one voice is louder than the eight were together: the steps it makes of its own count too)
        const float steady = std::max (jump (x, half - 9600, half), jump (x, half + 4800, half + 14400)), atChange = jump (x, half, half + 1024);
        expect (steady > 1.0e-4f && atChange <= 1.5f * steady, std::string (type == OscType::Sample ? "Sample" : "Wavetable") + " oscillator, UNISON 8 -> 1 during a note: largest step "
                    + num (atChange) + " at the change against " + num (steady) + " before and after it");
    }
}

// A route to a free-running LFO's rate: the LFO's speed follows it.
void freeLfoRoutes()
{
    const auto cyclesWith = [] (float macro)
    {
        auto e = makeEngine();
        ParamValues p;
        p[lfoParam (0, LfoP::Mode)] = (float) LfoMode::Free;
        p[lfoParam (0, LfoP::Sync)] = 0.0f;
        p[lfoParam (0, LfoP::Rate)] = 1.0f;
        p[pid::Macro1] = macro;
        e->params() = p;
        ModMatrix m;
        m.add (ModSrc::Macro1, lfoParam (0, LfoP::Rate), 0.5f, false);
        m.add (ModSrc::Lfo1, oscParam (0, OscP::Fine), 0.1f, true);    // (so that LFO 1 is in use)
        e->setModMatrix (m);
        const Event on = event (Event::NoteOn, 60);
        std::vector<float> l (512), r (512);
        Transport tr;
        int wraps = 0;
        float last = 0.0f;
        for (int b = 0; b < (int) (4.0 * 48000.0 / 512.0); ++b)
        {
            e->process (l.data(), r.data(), 512, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, tr);
            const float ph = e->display().lfoPhase[0].load();
            if (ph < last - 0.5f) ++wraps;
            last = ph;
        }
        return wraps;
    };
    const int still = cyclesWith (0.0f), moved = cyclesWith (1.0f);
    expect (still >= 3 && still <= 5 && moved > 3 * still, "a macro routed to a free LFO's rate speeds it up (" + num (still) + " cycles in 4 s with the macro at 0, "
                + num (moved) + " with it at 1)");

    // Synced to the tempo (a quarter note at 120 BPM, two cycles or steps a second) the route
    // works too, with the transport stopped and while it plays; and with the macro at 0 a playing
    // one stays locked to the song position.
    constexpr int kQuarter = 8;                                          // (divisionNames(): "1/4")
    const auto syncedWith = [] (float macro, bool playing, bool sequencer)
    {
        auto e = makeEngine();
        ParamValues p;
        if (sequencer)
        {
            p[seqParam (0, SeqP::Mode)] = (float) SeqMode::Free;
            p[seqParam (0, SeqP::Sync)] = 1.0f;
            p[seqParam (0, SeqP::Div)] = (float) kQuarter;
        }
        else
        {
            p[lfoParam (0, LfoP::Mode)] = (float) LfoMode::Free;
            p[lfoParam (0, LfoP::Sync)] = 1.0f;
            p[lfoParam (0, LfoP::Div)] = (float) kQuarter;
        }
        p[pid::Macro1] = macro;
        e->params() = p;
        ModMatrix m;
        m.add (ModSrc::Macro1, sequencer ? seqParam (0, SeqP::Rate) : lfoParam (0, LfoP::Rate), 0.5f, false);
        m.add (sequencer ? ModSrc::Seq1 : ModSrc::Lfo1, oscParam (0, OscP::Fine), 0.1f, true);
        e->setModMatrix (m);
        const Event on = event (Event::NoteOn, 60);
        std::vector<float> l (512), r (512);
        Transport tr;
        tr.bpm = 120.0;
        tr.playing = playing;
        int moves = 0, lastStep = -1;
        float last = 0.0f;
        bool locked = true;
        for (int b = 0; b < (int) (4.0 * 48000.0 / 512.0); ++b)
        {
            e->process (l.data(), r.data(), 512, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, tr);
            if (sequencer)
            {
                const int step = e->display().seqStep[0].load();
                if (step != lastStep && lastStep >= 0) ++moves;
                lastStep = step;
            }
            else
            {
                const float ph = e->display().lfoPhase[0].load();
                tr.ppq += 512.0 * 2.0 / 48000.0;                 // (the end of this block: where the song is now)
                double want = tr.ppq; want -= std::floor (want);
                const double off = std::abs ((double) ph - want);
                if (playing && ph != last && off > 0.01 && off < 0.99) locked = false;      // (the display is not new every block)
                if (ph < last - 0.5f) ++moves;
                last = ph;
                continue;
            }
            tr.ppq += 512.0 * 2.0 / 48000.0;
        }
        return std::make_pair (moves, locked);
    };
    for (bool sequencer : { false, true })
        for (bool playing : { false, true })
        {
            const auto [slow, locked] = syncedWith (0.0f, playing, sequencer);
            const auto fast = syncedWith (1.0f, playing, sequencer).first;
            const std::string what = std::string (sequencer ? "S1" : "LFO 1") + ", synced and free-running, transport " + (playing ? "playing" : "stopped");
            expect (slow >= 6 && slow <= 10 && fast > 3 * slow, "a macro routed to the rate of " + what + ", speeds it up (" + num (slow) + " "
                        + (sequencer ? "steps" : "cycles") + " in 4 s with the macro at 0, " + num (fast) + " with it at 1)");
            if (playing && ! sequencer)
                expect (locked, "and with the macro at 0, " + what + ", it keeps to the song position");
        }
}

// GLIDE only between overlapping notes: a key pressed twice and let go once is not still held, so
// the next note starts at its own pitch; and a note-off for a key that is not down is not a key
// let go of.
void heldKeys()
{
    const auto startPitch = [] (const std::vector<Event>& before)
    {
        auto e = makeEngine();
        ParamValues p;
        p[pid::GlideTime] = 0.5f;
        p[pid::GlideLegato] = 1.0f;
        e->params() = p;
        play (*e, 2, before.data(), (int) before.size());
        play (*e, 2);
        const Event next = event (Event::NoteOn, 72);
        play (*e, 1, &next, 1);
        return e->display().pitch.load();
    };
    const float twice = startPitch ({ event (Event::NoteOn, 48), event (Event::NoteOn, 48, 0.8f, 1), event (Event::NoteOff, 48, 0.0f, 2) });
    expect (std::abs (twice - 72.0f) < 0.5f, "a key pressed twice and let go once does not make the next note glide (it starts at " + num (twice) + ")");
    const float stray = startPitch ({ event (Event::NoteOn, 48), event (Event::NoteOff, 50, 0.0f, 1) });
    expect (stray < 60.0f, "with a key held, a note-off for another key that is not down does not stop the next note gliding (it starts at " + num (stray) + ")");
}

// The loudest tone in a signal that is not one of the harmonics of `f0`, against the loudest
// harmonic, in dB (Hann window, 32768 points).
double aliasDb (const std::vector<float>& x, double rate, double f0, double toleranceHz = 0.0)
{
    const int n = 32768;
    std::vector<std::complex<double>> a ((size_t) n);
    for (int i = 0; i < n; ++i)
        a[(size_t) i] = (double) x[x.size() - (size_t) n + (size_t) i] * (0.5 - 0.5 * std::cos (2.0 * kPi * i / (n - 1)));
    fft (a.data(), n, false);
    double harmonic = 1.0e-30, other = 1.0e-30;
    for (int b = 2; b < n / 2 - 2; ++b)
    {
        const double f = b * rate / n, mag = std::abs (a[(size_t) b]);
        const double k = f / f0;
        const bool isHarmonic = std::abs (k - std::round (k)) * f0 < std::max (toleranceHz, 4.0 * rate / n) && std::round (k) >= 1.0;
        (isHarmonic ? harmonic : other) = std::max (isHarmonic ? harmonic : other, mag);
    }
    return 20.0 * std::log10 (other / harmonic);
}

// The sub oscillator's triangle on a high note at QUALITY 1x: aliases are as far down as the other
// band-limited shapes keep theirs.
void subTriangleAliases()
{
    auto e = makeEngine();
    ParamValues p;
    p[oscParam (0, OscP::On)] = 0.0f;
    p[pid::SubOn] = 1.0f;
    p[pid::SubShape] = (float) SubShape::Triangle;
    p[pid::SubOctave] = 2.0f;
    p[pid::SubLevel] = 1.0f;
    p[pid::SubFilterBal] = 0.0f;
    p[pid::SubDirect] = 1.0f;
    p[pid::Oversample] = 0.0f;
    p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f; p[pid::ChorusOn] = 0.0f;
    p[pid::LimiterOn] = 0.0f;
    e->params() = p;
    const int note = 86;                                                // D6: the sub two octaves up is about 4.7 kHz
    const double f0 = 440.0 * std::pow (2.0, (note - 69) / 12.0) * 4.0;
    const Event on = event (Event::NoteOn, note);
    std::vector<float> l (512), r (512), out;
    Transport tr;
    for (int b = 0; b < 100; ++b)
    {
        e->process (l.data(), r.data(), 512, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, tr);
        out.insert (out.end(), l.begin(), l.end());
    }
    const double db = aliasDb (out, 48000.0, f0);
    expect (db < -45.0, "the sub's triangle at " + num (f0) + " Hz, QUALITY 1x: the loudest alias is " + num (db) + " dB against the loudest harmonic");
}

int ticksToCross (int frames, float framesPerTick)   { return std::max (16, (int) ((float) (frames - 1) / framesPerTick)); }

// A fast sweep of POSITION through a table of many frames, and a moving AM depth: played a
// control tick at a time (16 samples), each comes out as it does when it is played one sample at
// a time, with no jump where a tick begins.
void smoothMorphs()
{
    int best = 0, most = 0;
    for (int i = 0; i < numFactoryTables(); ++i)
        if (auto t = buildFactoryTable (i); t != nullptr && t->numFrames() > most) { most = t->numFrames(); best = i; }
    const auto table = buildFactoryTable (best);
    std::vector<float> modulator (48000);
    for (size_t i = 0; i < modulator.size(); ++i) modulator[i] = std::sin (2.0f * (float) kPi * 331.0f * (float) i / 48000.0f);

    // `Ring`: AM depth moves from 0 to 1 and back. Otherwise POSITION moves `framesPerTick` a tick,
    // from the first frame to the last and no further (`Down`: from the last to the first); with
    // `Glide` the level, pan and pitch move all the way too, and the left channel is measured
    // rather than the oscillator before its level and pan.
    enum Move { Up, Down, Glide, Ring };
    const auto play = [&] (int block, Move move, float framesPerTick = 0.3f)
    {
        const bool ring = move == Ring;
        WavetableOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (0.0f, 0.0f, 1u);
        std::vector<float> l (48000), r (48000), raw (48000), out;
        const int total = 16 * (ring ? 400 : ticksToCross (most, framesPerTick) + 20);
        for (int at = 0; at < total; at += block)
        {
            const float t = (float) (at + block) / (float) total;               // where this block ends
            const float swept = std::min (1.0f, (float) (at + block) / 16.0f * framesPerTick / (float) (most - 1));
            WavetableOsc::Settings s;
            s.table = table.get();
            s.freq = 110.0f;
            s.pos = ring ? 0.3f : move == Down ? 1.0f - swept : swept;
            if (move == Glide)
            {
                s.level = 0.2f + 0.8f * t;
                s.pan = -0.6f + 1.2f * t;
                s.freq = 110.0f * std::pow (1.5f, t);
            }
            if (ring)
            {
                s.xmodMode = XmodMode::AM;
                s.xmod = 0.5f - 0.5f * std::cos (2.0f * (float) kPi * 3.0f * t);
                s.xmodSignal = modulator.data() + at;
            }
            osc.render (l.data() + at, r.data() + at, raw.data() + at, block, s);
        }
        const auto& heard = move == Glide ? l : raw;
        return std::vector<float> (heard.begin(), heard.begin() + total);
    };
    const auto apart = [] (const std::vector<float>& a, const std::vector<float>& b)
    {
        double err = 0.0, sig = 0.0;
        for (size_t i = 0; i < a.size(); ++i) { err += ((double) a[i] - b[i]) * ((double) a[i] - b[i]); sig += (double) b[i] * b[i]; }
        return 10.0 * std::log10 ((err + 1.0e-30) / (sig + 1.0e-30));
    };
    // Each sweep ends on a whole frame, the last or the first, and stays there a while: the step
    // onto a whole frame from below was where tick-at-a-time playing went wrong.
    for (Move move : { Up, Down, Glide })
        for (float speed : { 0.3f, 2.5f })
        {
            const double sweep = apart (play (16, move, speed), play (1, move, speed));
            expect (sweep < (move == Glide ? -36.0 : -42.0), std::string ("POSITION swept ") + (move == Down ? "down" : "up") + " through a table of " + num (most) + " frames at " + num (speed) + " frames a tick"
                        + (move == Glide ? ", with level, pan and pitch moving too," : "") + " played a tick at a time against a sample at a time: " + num (sweep) + " dB apart");
        }
    const double ring = apart (play (16, Ring), play (1, Ring));
    expect (ring < -60.0, "AM depth moving, a tick at a time, against a sample at a time: " + num (ring) + " dB apart");
}

// Granular grains near the end of the sample are not cut off, backward grains are not dropped, and
// sample unison does not come out louder than one voice because its voices start in step.
void grainsAndUnisonStarts()
{
    // a smooth sample, one second of a sine: any grain cut short shows as a jump
    std::vector<float> sine (48000);
    for (size_t i = 0; i < sine.size(); ++i) sine[i] = 0.5f * std::sin (2.0f * (float) kPi * 220.0f * (float) i / 48000.0f);
    const auto smooth = SampleData::create ("Sine", "test", 48000.0, sine.data(), nullptr, (int) sine.size());

    // grains at the default position (half of them spray round to the end of the sample) against
    // grains in the middle, where none reaches the end: as loud, forwards and backwards
    const auto energyAt = [&] (float position, float reverse)
    {
        GranularOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (7u);
        GranularOsc::Settings g;
        g.sample = smooth.get();
        g.position = position;
        g.spray = 0.3f;
        g.size = 0.12f;
        g.density = 25.0f;
        g.reverse = reverse;
        std::vector<float> l (16), r (16), raw (16);
        double energy = 0.0;
        for (int b = 0; b < 48000 * 8 / 16; ++b)
        {
            osc.render (l.data(), r.data(), raw.data(), 16, g);
            for (float x : raw) energy += (double) x * x;
        }
        return energy;
    };
    const double middle = energyAt (0.5f, 0.0f);
    for (float reverse : { 0.0f, 1.0f })
    {
        const double atEnd = 10.0 * std::log10 (energyAt (0.0f, reverse) / middle);
        expect (std::abs (atEnd) < 1.0, std::string (reverse > 0.5f ? "Backward" : "Forward") + " grains at the default position, half of them near the end of the sample, are as loud as grains in its middle ("
                    + num (atEnd) + " dB): none is cut short or dropped");
    }

    // a one-shot sample with UNISON 16 against one voice: the attack is not much louder
    auto strings = basicResources ("Analog Strings");
    const auto attack = [&] (int voices)
    {
        SampleOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (3u);
        SampleOsc::Settings st;
        st.sample = strings->sample[0].get();
        st.loopMode = LoopMode::OneShot;
        st.voices = voices;
        st.detune = 0.1f;
        st.start = 0.3f;
        std::vector<float> l (16), r (16), raw (16);
        double first = 0.0, later = 0.0;
        for (int b = 0; b < 48000 / 16; ++b)
        {
            osc.render (l.data(), r.data(), raw.data(), 16, st);
            for (int i = 0; i < 16; ++i)
                (b * 16 + i < 480 ? first : later) = std::max (b * 16 + i < 480 ? first : later, (double) std::abs (l[(size_t) i]));
        }
        return std::make_pair (first, later);
    };
    const auto one = attack (1), many = attack (16);
    const double hotter = 20.0 * std::log10 (many.first / std::max (1.0e-9, one.first));
    expect (hotter < 4.0, "a sample with UNISON 16 is not much louder than with one voice as it starts (" + num (hotter) + " dB): its voices do not start in step");
}

// Loops over a seamless sample play all of it, frame after frame, at its own pitch and above it;
// and a loop that starts at the very beginning still fades into itself.
void seamlessLoops()
{
    const auto sineOf = [] (int frames, double hz, bool seamless)
    {
        std::vector<float> v ((size_t) frames);
        for (int i = 0; i < frames; ++i) v[(size_t) i] = 0.5f * (float) std::sin (2.0 * kPi * hz * i / 48000.0);
        return SampleData::create ("Sine", "test", 48000.0, v.data(), nullptr, frames, seamless);
    };
    const auto play = [] (const SampleData& smp, float ratio, float loopEnd, float xfade, int seconds)
    {
        SampleOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (1u);
        SampleOsc::Settings st;
        st.sample = &smp;
        st.ratio = ratio;
        st.loopMode = LoopMode::Forward;
        st.loopEnd = loopEnd;
        st.xfade = xfade;
        std::vector<float> l (16), r (16), raw (16), out;
        for (int b = 0; b < 48000 * seconds / 16; ++b)
        {
            osc.render (l.data(), r.data(), raw.data(), 16, st);
            out.insert (out.end(), raw.begin(), raw.end());
        }
        return out;
    };
    const auto largestStep = [] (const std::vector<float>& x, size_t from)
    {
        double step = 0.0;
        for (size_t i = from + 1; i < x.size(); ++i) step = std::max (step, (double) std::abs (x[i] - x[i - 1]));
        return step;
    };

    // 100 cycles of 1 kHz in 4800 frames: a seamless loop
    const auto loop = sineOf (4800, 1000.0, true);
    const double smoothStep = 2.0 * kPi * 1000.0 / 48000.0 * 0.5;
    const double whole = largestStep (play (*loop, 1.0f, 1.0f, 0.0f, 1), 0);
    expect (whole < 1.1 * smoothStep, "a loop over the whole of a seamless sample skips nothing at the seam (largest step " + num (whole)
                + ", the sine's own " + num (smoothStep) + ")");

    // two octaves up, where a reduced copy is read: no dip at the seam
    const auto up = play (*loop, 4.0f, 1.0f, 0.0f, 1);
    double lowest = 1.0e9, highest = 0.0;
    for (size_t at = 4800; at + 12 < up.size(); at += 3)                 // a quarter of a millisecond at a time
    {
        double e = 0.0;
        for (size_t i = at; i < at + 12; ++i) e += (double) up[i] * up[i];
        lowest = std::min (lowest, e); highest = std::max (highest, e);
    }
    const double dip = 10.0 * std::log10 (lowest / highest);
    expect (dip > -1.0, "the same loop two octaves up keeps its level at the seam (the quietest quarter millisecond is " + num (dip) + " dB under the loudest)");

    // a loop from the very start of a sample that is not seamless, with X-FADE up: it fades into itself
    const auto plain = sineOf (48000, 1000.5, false);                  // (the loop's end is a quarter cycle off its start)
    const auto faded = play (*plain, 1.0f, 0.5f, 0.5f, 2);
    const double seam = largestStep (faded, 24000 + 100);
    expect (seam < 1.5 * 2.0 * kPi * 1000.5 / 48000.0 * 0.5, "a loop starting at the very beginning, with X-FADE, has no click where it goes round (largest step " + num (seam) + ")");

    // ... and a loop over the whole of such a sample, LOOP START and LOOP END where they start out:
    // nothing before the start and nothing after the end to fade with
    const auto offset = sineOf (48000, 1000.25, false);                // (its end is a quarter cycle off its start)
    const auto all = play (*offset, 1.0f, 1.0f, 0.5f, 3);
    const double round = largestStep (all, 100);
    expect (round < 1.5 * 2.0 * kPi * 1000.25 / 48000.0 * 0.5, "a loop over the whole of a sample that is not seamless, with X-FADE, has no click where it goes round (largest step " + num (round) + ")");

    // The same in REVERSE, and the other loop modes: settings beyond what `play` sets, and a change
    // made part of the way in
    const auto playWith = [] (const SampleData& smp, SampleOsc::Settings st, double seconds,
                              double changeAt = -1.0, const std::function<void (SampleOsc::Settings&)>& change = {})
    {
        SampleOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (1u);
        st.sample = &smp;
        std::vector<float> l (16), r (16), raw (16), out;
        for (int b = 0; b < (int) (48000.0 * seconds) / 16; ++b)
        {
            if (change && b == (int) (48000.0 * changeAt) / 16) change (st);
            osc.render (l.data(), r.data(), raw.data(), 16, st);
            out.insert (out.end(), raw.begin(), raw.end());
        }
        return out;
    };
    const double ownStep = 2.0 * kPi * 1000.25 / 48000.0 * 0.5;

    // REVERSE with LOOP and X-FADE: the loop fades into itself going down, as it does going up
    {
        SampleOsc::Settings st;
        st.loopStart = 0.25f; st.loopEnd = 0.75f; st.xfade = 0.5f; st.reverse = true;
        const double down = largestStep (playWith (*offset, st, 3.0), 100);
        st.xfade = 0.0f;
        const double bare = largestStep (playWith (*offset, st, 3.0), 100);
        expect (down < 1.5 * ownStep && bare > 2.0 * ownStep, "a loop played in REVERSE, with X-FADE, has no click where it goes round (largest step " + num (down)
                    + ", without the fade " + num (bare) + ")");
    }
    // REVERSE over the whole of a seamless loop: no frame skipped at the seam
    {
        SampleOsc::Settings st;
        st.reverse = true;
        const double back = largestStep (playWith (*loop, st, 1.0), 0);
        expect (back < 1.1 * smoothStep, "a seamless loop played in REVERSE skips nothing at the seam (largest step " + num (back) + ")");
    }
    // LOOP START a little way in, plenty of sample after LOOP END: the fade is as long as X-FADE asks,
    // taken from after the end, not the few frames before the start
    {
        // (1 kHz, 48 frames a cycle, and a loop of 2498.25 cycles: its end is a quarter of a cycle
        // off its start, and a fade of 26 frames would begin on a peak)
        const auto longer = sineOf (5 * 48000, 1000.0, false);
        SampleOsc::Settings st;
        st.loopStart = 26.0f / (5.0f * 48000.0f - 1.0f); st.loopEnd = (26.0f + 48.0f * 2498.0f + 12.0f) / (5.0f * 48000.0f - 1.0f); st.xfade = 1.0f;
        const auto heard = playWith (*longer, st, 6.0);
        // (a fade of a few frames between two sines out of step has corners a sine has not: the
        // largest second difference shows them, where the largest step does not)
        double curve = 0.0;
        for (size_t i = 48000 * 3 + 2; i < heard.size(); ++i)
            curve = std::max (curve, (double) std::abs (heard[i] - 2.0f * heard[i - 1] + heard[i - 2]));
        const double ownCurve = std::pow (2.0 * kPi * 1000.0 / 48000.0, 2.0) * 0.5;
        expect (curve < 1.5 * ownCurve, "with LOOP START a few frames in, X-FADE still fades the loop into itself over as long as it asks (largest second difference "
                    + num (curve) + ", the sine's own " + num (ownCurve) + ")");
    }
    // Ping-pong: LOOP END moved back behind the play position, by more than the loop is long
    {
        const auto slow = sineOf (48000, 220.0, false);
        SampleOsc::Settings st;
        st.loopMode = LoopMode::PingPong; st.loopStart = 0.4f; st.loopEnd = 0.9f;
        const auto heard = playWith (*slow, st, 1.2, 0.77, [] (SampleOsc::Settings& s) { s.loopEnd = 0.5f; });
        const double own = 2.0 * kPi * 220.0 / 48000.0 * 0.5;
        // (the position has to move into the loop, so one jump is the least there can be: it used
        // to land outside the loop and bounce off its ends in the samples after, jump after jump)
        int jumps = 0;
        for (size_t i = 48000 / 2 + 1; i < heard.size(); ++i)
            jumps += std::abs (heard[i] - heard[i - 1]) > 3.0 * own ? 1 : 0;
        expect (jumps <= 1, "ping-pong: LOOP END moved back behind the play position folds it into the loop in one move ("
                    + num (jumps) + " jumps larger than the sine's own step)");
    }
}

// A note sliding across the point where a darker band-limited copy takes over (a sample above its
// root; a wavetable at QUALITY 1x): its brightness changes gradually there, not all at once.
// Measured as the largest change in high-frequency energy from one 10 ms window to the next.
double largestBrightnessStep (const std::vector<float>& x, size_t window = 480)
{
    std::vector<double> hf;
    for (size_t at = 0; at + window <= x.size(); at += window)
    {
        double e = 0.0;
        for (size_t i = at + 1; i < at + window; ++i) e += ((double) x[i] - x[i - 1]) * ((double) x[i] - x[i - 1]);
        hf.push_back (e);
    }
    double step = 0.0;
    for (size_t k = 1; k < hf.size(); ++k)
        step = std::max (step, std::abs (10.0 * std::log10 ((hf[k] + 1.0e-12) / (hf[k - 1] + 1.0e-12))));
    return step;
}

void gentleCopySwitches()
{
    // white noise: every frequency, so a copy that drops the top shows at once
    Random noise (99);
    std::vector<float> white (96000);
    for (auto& w : white) w = 0.3f * (2.0f * noise.uni() - 1.0f);
    const auto smp = SampleData::create ("Noise", "test", 48000.0, white.data(), nullptr, (int) white.size(), true);
    {
        SampleOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (1u);
        std::vector<float> l (16), r (16), raw (16), out;
        for (int b = 0; b < 48000 * 3 / 16; ++b)
        {
            SampleOsc::Settings st;
            st.sample = smp.get();
            st.ratio = 1.0f + 0.25f * (float) b / (float) (48000 * 3 / 16);           // up a quarter, across the switch at 1.1
            st.loopMode = LoopMode::Forward;
            osc.render (l.data(), r.data(), raw.data(), 16, st);
            out.insert (out.end(), raw.begin(), raw.end());
        }
        const double step = largestBrightnessStep (out);
        expect (step < 4.0, "a sample sliding up across the point where a darker copy takes over: its brightness moves at most " + num (step) + " dB in 10 ms");
    }
    {
        // a saw: every harmonic, so a copy that drops its top octave shows
        WavetableOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (0.0f, 0.0f, 1u);
        std::vector<float> saw ((size_t) Wavetable::kFrameSize);
        for (int i = 0; i < Wavetable::kFrameSize; ++i) saw[(size_t) i] = 1.0f - 2.0f * (float) i / (float) Wavetable::kFrameSize;
        const auto table = Wavetable::fromFrames ("Saw", saw.data(), 1, Wavetable::Normalize::None);
        std::vector<float> l (16), r (16), raw (16), out;
        for (int b = 0; b < 48000 * 3 / 16; ++b)
        {
            WavetableOsc::Settings st;
            st.table = table.get();
            st.freq = 40.0f * std::pow (2.0f, 1.2f * (float) b / (float) (48000 * 3 / 16));   // across a copy's switch point
            osc.render (l.data(), r.data(), raw.data(), 16, st);
            out.insert (out.end(), raw.begin(), raw.end());
        }
        const double step = largestBrightnessStep (out, 4800);
        expect (step < 2.0, "a wavetable sliding up at QUALITY 1x across the point where a darker copy takes over: its brightness moves at most " + num (step) + " dB in 100 ms");
    }
}

// Each noise type's level in the audible band (20 Hz to 20 kHz) at a QUALITY, in dB, and the
// frequency below which half that power lies (a measure of its colour). Played on its own, at
// 48 kHz, through no filter, with the limiter off.
std::pair<double, double> noiseLevel (int type, int quality, double rate = 48000.0)
{
    auto e = makeEngine (nullptr, rate);
    ParamValues p;
    p[oscParam (0, OscP::On)] = 0.0f;
    p[pid::NoiseOn] = 1.0f;
    p[pid::NoiseType] = (float) type;
    p[pid::NoiseLevel] = 1.0f;
    p[pid::NoiseColor] = 0.0f;
    p[pid::NoiseFilterBal] = 0.0f;
    p[pid::NoiseDirect] = 1.0f;
    p[pid::Oversample] = (float) quality;
    p[pid::ReverbOn] = 0.0f; p[pid::DelayOn] = 0.0f; p[pid::ChorusOn] = 0.0f; p[pid::LimiterOn] = 0.0f;
    e->params() = p;
    const Event on = event (Event::NoteOn, 60);
    std::vector<float> l (512), r (512), out;
    Transport tr;
    for (int b = 0; b < 200; ++b)
    {
        e->process (l.data(), r.data(), 512, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, tr);
        if (b > 30) out.insert (out.end(), l.begin(), l.end());
    }
    // average spectrum over windows of 4096
    const int n = 4096;
    std::vector<double> power ((size_t) n / 2, 0.0);
    int windows = 0;
    for (size_t at = 0; at + (size_t) n <= out.size(); at += (size_t) n / 2, ++windows)
    {
        std::vector<std::complex<double>> a ((size_t) n);
        for (int i = 0; i < n; ++i) a[(size_t) i] = (double) out[at + (size_t) i] * (0.5 - 0.5 * std::cos (2.0 * kPi * i / (n - 1)));
        fft (a.data(), n, false);
        for (int b = 0; b < n / 2; ++b) power[(size_t) b] += std::norm (a[(size_t) b]);
    }
    double total = 0.0;
    for (int b = 0; b < n / 2; ++b)
    {
        const double f = b * rate / n;
        if (f >= 20.0 && f <= 20000.0) total += power[(size_t) b];
    }
    double half = 0.0, median = 0.0;
    for (int b = 0; b < n / 2; ++b)
    {
        const double f = b * rate / n;
        if (f < 20.0 || f > 20000.0) continue;
        half += power[(size_t) b];
        if (half >= 0.5 * total) { median = f; break; }
    }
    return { 10.0 * std::log10 (total / (double) windows + 1.0e-30), median };
}

void noiseByQuality()
{
    static const char* const names[] = { "White", "Pink", "Brown", "Blue", "Crackle", "Digital" };
    // each type's level at 2x, the default QUALITY, as it was when noise was made at the engine's rate
    static const double atTwice[] = { 44.22, 42.50, 41.74, 37.97, 25.54, 47.90 };
    for (int type = 0; type < NoiseType::Count; ++type)
    {
        const auto a = noiseLevel (type, 0), b = noiseLevel (type, 1), c = noiseLevel (type, 2);
        const bool same = std::abs (a.first - b.first) < 0.3 && std::abs (c.first - b.first) < 0.3
                       && std::abs (a.second - b.second) <= 0.05 * b.second + 30.0 && std::abs (c.second - b.second) <= 0.05 * b.second + 30.0;
        expect (same, std::string (names[type]) + " noise has the same level and colour at every QUALITY (1x " + num (a.first) + " dB, " + num (a.second)
                    + " Hz; 2x " + num (b.first) + " dB, " + num (b.second) + " Hz; 4x " + num (c.first) + " dB, " + num (c.second) + " Hz)");
        expect (std::abs (b.first - atTwice[type]) < 0.2, std::string (names[type]) + " noise keeps its level at 2x (" + num (b.first) + " dB, was " + num (atTwice[type]) + ")");
    }
}

// Changing QUALITY, and switching the delay off, take no longer than an ordinary block: the
// megabytes of filter and delay memory they leave behind are cleared a piece at a time.
//
// The blocks are timed by the clock on the wall, which also counts every pause the system makes,
// so no single slow block decides. A clear comes at the same block after the change every time
// the same change is made; a pause comes anywhere. So each change is made four times, every
// block after it is taken at its quickest of the four, and the slowest of those is judged. (It
// used to be each round's slowest block, and the quickest of those over five rounds: with 400
// blocks to a round a busy machine can pause once in every round, and on a CI runner that came
// to 11 times an ordinary block with nothing wrong. And the first of the five rounds set QUALITY
// to what it already was, so its blocks held no change and were always the quickest: a clear at
// a change of QUALITY could not fail it.)
void noBigClears()
{
    auto e = makeEngine (nullptr, 192000.0);                            // (the delay's lines are biggest here)
    ParamValues p;
    p[pid::DelayOn] = 1.0f;
    p[filterParam (0, FltP::On)] = 1.0f;
    e->params() = p;
    const Event on = event (Event::NoteOn, 60);
    std::vector<float> l (64), r (64);
    Transport tr;
    const auto block = [&] (const Event* ev)
    {
        const auto start = std::chrono::steady_clock::now();
        e->process (l.data(), r.data(), 64, ev, ev != nullptr ? 1 : 0, tr);
        return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - start).count();
    };
    block (&on);
    std::vector<double> ordinary;
    for (int b = 0; b < 400; ++b) ordinary.push_back (block (nullptr));
    std::sort (ordinary.begin(), ordinary.end());
    const double typical = ordinary[ordinary.size() / 2];

    constexpr int kSettings = 3, kTakes = 4, kAfterQuality = 4, kAfterDelay = 400;
    std::vector<double> afterQuality ((size_t) (kSettings * kAfterQuality), 1.0e9);    // each block's quickest take, per QUALITY
    std::vector<double> afterDelay ((size_t) (kSettings * kAfterDelay), 1.0e9);
    for (int round = 0; round < kSettings * kTakes; ++round)
    {
        const int setting = round % kSettings;                                         // (from 2x to 1x first; it ends at 4x, as it always did)
        e->params()[pid::Oversample] = (float) setting;
        for (int b = 0; b < kAfterQuality; ++b)
        {
            double& quickest = afterQuality[(size_t) (setting * kAfterQuality + b)];
            quickest = std::min (quickest, block (nullptr));
        }
        e->params()[pid::DelayOn] = 0.0f;
        for (int b = 0; b < kAfterDelay; ++b)                                          // (the switch fades out over a few blocks)
        {
            double& quickest = afterDelay[(size_t) (setting * kAfterDelay + b)];
            quickest = std::min (quickest, block (nullptr));
        }
        e->params()[pid::DelayOn] = 1.0f;
        for (int b = 0; b < 8; ++b) block (nullptr);
    }
    const double quality = *std::max_element (afterQuality.begin(), afterQuality.end());
    const double delay = *std::max_element (afterDelay.begin(), afterDelay.end());
    expect (quality < cnoidal::test::timeLimit (10.0) * typical, "changing QUALITY takes " + num (quality) + " ms in the block where it happens, against " + num (typical) + " ms for an ordinary block");
    expect (delay < cnoidal::test::timeLimit (10.0) * typical, "switching the delay off takes at most " + num (delay) + " ms in a block, against " + num (typical) + " ms");

    // A reset (a host stopping, a bypass ending) with the delay and the reverb on: their lines are
    // forgotten, not cleared, so the block after it costs no more than any other, and nothing of
    // what was in them is heard
    //
    // It is judged against an ordinary block with both on, and five times that. (It was ten times
    // a block with the reverb off, which the reverb alone costs five of: on an idle Mac the block
    // after a reset took 0.023 to 0.037 ms against a limit near 0.03, and failed one run in six.
    // With the lines really cleared it takes 0.17 ms and more, eleven times a block with both on.)
    e->params()[pid::ReverbOn] = 1.0f;
    e->params()[pid::DelayMix] = 1.0f;
    std::vector<double> withBoth;
    for (int b = 0; b < 2000; ++b)
    {
        const double took = block (b == 0 ? &on : nullptr);
        if (b >= 1000) withBoth.push_back (took);
    }
    std::sort (withBoth.begin(), withBoth.end());
    const double typicalWithBoth = withBoth[withBoth.size() / 2];
    double afterReset = 1.0e9;
    float tail = 0.0f;
    for (int round = 0; round < 5; ++round)
    {
        e->requestReset();
        afterReset = std::min (afterReset, block (nullptr));
        for (int b = 0; b < 3000; ++b)                                // a second at 192 kHz: as far back as the delay reaches
        {
            block (nullptr);
            for (int i = 0; i < 64; ++i) tail = std::max ({ tail, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) });
        }
        for (int b = 0; b < 2000; ++b) block (b == 0 ? &on : nullptr);
    }
    expect (afterReset < cnoidal::test::timeLimit (5.0) * typicalWithBoth, "the block after a reset with the delay and the reverb on takes " + num (afterReset) + " ms, against " + num (typicalWithBoth) + " ms for an ordinary block with both on");
    expect (tail == 0.0f, "and nothing of what was in them comes back (" + num (tail) + ")");
}

// ---------------------------------------------------------------------------------------------
// The engine audit of 31 December, evening (E1 to E8).

struct Take
{
    std::vector<float> l, r;
    float peak (size_t from, size_t to) const
    {
        float m = 0.0f;
        for (size_t i = from; i < std::min (to, l.size()); ++i) m = std::max ({ m, std::abs (l[i]), std::abs (r[i]) });
        return m;
    }
    float step (size_t from, size_t to) const                       // the largest step from one sample to the next
    {
        float m = 0.0f;
        for (size_t i = std::max<size_t> (from, 1); i < std::min (to, l.size()); ++i)
            m = std::max ({ m, std::abs (l[i] - l[i - 1]), std::abs (r[i] - r[i - 1]) });
        return m;
    }
};

// Plays `total` samples in blocks of `block`; the events carry offsets from the start.
Take record (Engine& e, std::vector<Event> events, int total, int block = 64, Transport tr = {})
{
    Take t;
    t.l.assign ((size_t) total, 0.0f);
    t.r.assign ((size_t) total, 0.0f);
    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });
    size_t next = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        std::vector<Event> local;
        while (next < events.size() && events[next].offset < pos + n) { Event x = events[next++]; x.offset -= pos; local.push_back (x); }
        e.process (t.l.data() + pos, t.r.data() + pos, n, local.data(), (int) local.size(), tr);
        if (tr.playing) tr.ppq += n * tr.bpm / (60.0 * e.sampleRate());
    }
    return t;
}

// How far b is from a over [from, to), in dB of a's level there.
double differenceDb (const Take& a, const Take& b, size_t from, size_t to)
{
    double d = 0.0, s = 0.0;
    for (size_t i = from; i < std::min ({ to, a.l.size(), b.l.size() }); ++i)
    {
        d += (double) (a.l[i] - b.l[i]) * (a.l[i] - b.l[i]) + (double) (a.r[i] - b.r[i]) * (a.r[i] - b.r[i]);
        s += (double) a.l[i] * a.l[i] + (double) a.r[i] * a.r[i];
    }
    return 10.0 * std::log10 (std::max (d, 1.0e-30) / std::max (s, 1.0e-30));
}

// Osc A alone on a sine table, in step (no random phase), no filter, no effects, no limiter. (p
// is set so too.)
std::unique_ptr<Engine> sineEngine (ParamValues& p)
{
    auto e = std::make_unique<Engine>();
    e->prepare (48000.0);
    auto res = std::make_shared<Resources>();
    for (int i = 0; i < kNumOscs; ++i) { res->table[i] = buildFactoryTable (findFactoryTable ("Sine")); res->sample[i] = buildFactorySample (0); }
    e->setResources (res);
    e->setFxRack (FxRack::empty());
    p[pid::LimiterOn] = 0.0f;
    p[pid::VelSens] = 0.0f;
    for (int o = 0; o < kNumOscs; ++o) p[oscParam (o, OscP::PhaseRand)] = 0.0f;
    for (int f = 0; f < kNumFilters; ++f) p[filterParam (f, FltP::On)] = 0.0f;
    e->params() = p;
    return e;
}

// E1. A free LFO or sequencer routed to the rate of a free LFO: a render that begins with a reset
// comes out as one from a fresh engine, whatever was played before the reset. (The free
// modulators kept the output they had when the sound before stopped, and the route read it.)
void resetStartsModulatorsOver()
{
    for (const int source : { (int) ModSrc::Lfo1, (int) ModSrc::Seq1 })
    {
        ParamValues p;
        p[lfoParam (0, LfoP::Mode)] = (float) LfoMode::Free;
        p[lfoParam (0, LfoP::Sync)] = 0.0f;
        p[lfoParam (0, LfoP::Rate)] = 3.0f;
        p[seqParam (0, SeqP::Mode)] = (float) SeqMode::Free;
        p[seqParam (0, SeqP::Sync)] = 0.0f;
        p[seqParam (0, SeqP::Rate)] = 7.0f;
        p[lfoParam (1, LfoP::Mode)] = (float) LfoMode::Free;
        p[lfoParam (1, LfoP::Sync)] = 0.0f;
        p[lfoParam (1, LfoP::Rate)] = 2.0f;
        ModMatrix m;
        m.add (source, lfoParam (1, LfoP::Rate), 0.6f, true);
        m.add (ModSrc::Lfo2, oscParam (0, OscP::Fine), 0.5f, true);
        const std::vector<Event> note { event (Event::NoteOn, 57), event (Event::NoteOff, 57, 0.0f, 36000) };

        auto fresh = sineEngine (p);
        fresh->setModMatrix (m);
        const Take a = record (*fresh, note, 48000);

        for (const bool prepare : { false, true })
        {
            auto used = sineEngine (p);
            used->setModMatrix (m);
            record (*used, { event (Event::NoteOn, 64) }, 30000 + (prepare ? 7777 : 0));         // (left sounding on purpose)
            if (prepare) used->prepare (48000.0);
            else         used->requestReset();
            const Take b = record (*used, note, 48000);
            const bool same = std::memcmp (a.l.data(), b.l.data(), a.l.size() * sizeof (float)) == 0
                           && std::memcmp (a.r.data(), b.r.data(), a.r.size() * sizeof (float)) == 0;
            expect (same, std::string (source == ModSrc::Lfo1 ? "LFO 1" : "S1") + " (free) on the rate of LFO 2 (free): a render after "
                        + (prepare ? "prepare()" : "a reset") + " is the same as one from a fresh engine (differs by "
                        + num (differenceDb (a, b, 0, a.l.size())) + " dB)");
        }
    }
}

// E2. With the song playing, the notes that share the sequencers' dice must be together in the
// song, not only in the engine's time: a note at the start of a loop the host has gone round
// took the dice of the loop's last note when that was less than 30 ms before the loop's end.
void loopChordSeed()
{
    constexpr double sr = 48000.0, bpm = 120.0, loopBeats = 4.0;
    const int loopLength = (int) std::lround (loopBeats * 60.0 / bpm * sr);
    for (const double lastBeat : { 3.95, 3.98, 3.80 })               // (its last note ends before the loop does)
    {
        ParamValues p;
        p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f; p[envParam (0, EnvP::Release)] = 0.001f;
        // S1 in Trigger mode, in random order, fast and on the pitch: each note's dice show as its tune
        p[seqParam (0, SeqP::Mode)] = (float) SeqMode::Trigger;
        p[seqParam (0, SeqP::Dir)] = (float) SeqDir::Random;
        p[seqParam (0, SeqP::Sync)] = 0.0f;
        p[seqParam (0, SeqP::Rate)] = 40.0f;
        auto e = sineEngine (p);
        ModMatrix m;
        m.add (ModSrc::Seq1, oscParam (0, OscP::Coarse), 0.25f, true);
        e->setModMatrix (m);
        LfoShapes shapes;
        for (int i = 0; i < kMaxSeqSteps; ++i) shapes.seq[0].value[i] = -1.0f + 2.0f * (float) ((i * 7) % 16) / 15.0f;
        e->setLfoShapes (shapes);

        const int a = 0, b = (int) std::lround (lastBeat * 60.0 / bpm * sr), lengthA = 12000, lengthB = 400;
        std::vector<Take> firstNote;
        Transport tr;
        tr.bpm = bpm;
        tr.playing = true;
        for (int pass = 0; pass < 3; ++pass)
        {
            tr.ppq = 0.0;                                                // the host goes back to the loop's start
            const Take t = record (*e, { event (Event::NoteOn, 60, 0.8f, a), event (Event::NoteOff, 60, 0.0f, a + lengthA),
                                         event (Event::NoteOn, 67, 0.8f, b), event (Event::NoteOff, 67, 0.0f, b + lengthB) }, loopLength, 512, tr);
            Take first;
            first.l.assign (t.l.begin(), t.l.begin() + lengthA);
            first.r.assign (t.r.begin(), t.r.begin() + lengthA);
            firstNote.push_back (first);
        }
        for (int pass = 1; pass < 3; ++pass)
        {
            // (other dice play another tune, as loud: about 0 dB. What is left of the last note in
            // the output's DC filter, a few milliseconds before, is far below that.)
            const double d = differenceDb (firstNote[0], firstNote[(size_t) pass], 0, (size_t) lengthA);
            expect (d < -40.0, "the loop's last note " + num ((loopBeats - lastBeat) * 60000.0 / bpm) + " ms before its end: the note at its start plays the same in pass "
                        + num (pass + 1) + " as in pass 1 (differs by " + num (d) + " dB)");
        }
    }
}

// E3. A host's reset (stopping, a bypass) leaves the player's hands where they are: a pedal held
// down still sustains the notes after it, and a bend still bends them, as the wheel already did.
// Stop all notes still lets the pedal go.
void resetKeepsHands()
{
    ParamValues p;
    p[pid::BendUp] = 12.0f;
    p[envParam (0, EnvP::Release)] = 0.01f;
    auto e = sineEngine (p);
    Event pedal = event (Event::Controller, 64, 1.0f), bend = event (Event::PitchBend, 0, 1.0f);
    const Event both[] = { pedal, bend };
    play (*e, 4, both, 2);
    e->requestReset();
    const Event on = event (Event::NoteOn, 57), off = event (Event::NoteOff, 57);
    play (*e, 4, &on, 1);
    const float pitch = e->display().pitch.load();
    const Heard held = play (*e, 10, &off, 1);
    const Heard later = play (*e, 40);
    expect (std::abs (pitch - 69.0f) < 0.1f, "a bend held through a reset still bends the next note (it plays at " + num (pitch) + ", 57 bent up 12)");
    expect (later.last > 0.3 * held.peak && held.peak > 1.0e-3, "a pedal held through a reset still sustains the next note (" + num (later.last)
                + " half a second after its key came up, against " + num (held.peak) + ")");

    e->requestPanic();
    play (*e, 4);
    play (*e, 4, &on, 1);
    play (*e, 4, &off, 1);
    const Heard afterPanic = play (*e, 40);
    expect (afterPanic.last < 1.0e-4, "after Stop all notes the pedal no longer sustains (" + num (afterPanic.last) + ")");
}

// E4. An oscillator, the sub or a filter switched on or off while a note sounds fades in or out
// over a few milliseconds, as DIRECT and UNISON changes do (it stepped within one sample).
void onOffFades()
{
    struct Switch { const char* what; int id; float from, to; bool back; };
    const Switch switches[] = {
        { "Osc A ON on -> off",                  oscParam (0, OscP::On),    1.0f, 0.0f, false },
        { "Osc B ON off -> on (a sine too)",     oscParam (1, OscP::On),    0.0f, 1.0f, false },
        { "Osc B ON on -> off, and on 3 ms later", oscParam (1, OscP::On),  1.0f, 0.0f, true },
        { "Sub ON off -> on",                    pid::SubOn,                0.0f, 1.0f, false },
        { "Sub ON on -> off",                    pid::SubOn,                1.0f, 0.0f, false },
        { "Filter 1 ON off -> on (LP24 300 Hz)", filterParam (0, FltP::On), 0.0f, 1.0f, false },
        { "Filter 1 ON on -> off (LP24 300 Hz)", filterParam (0, FltP::On), 1.0f, 0.0f, false },
        { "Filter 1 ON on -> off, and on 3 ms later", filterParam (0, FltP::On), 1.0f, 0.0f, true },
    };
    for (const auto& s : switches)
    {
        float held = 0.0f, atSwitch = 0.0f;
        for (int trial = 0; trial < 8; ++trial)                       // the sine in several places at the switch
        {
            ParamValues p;
            p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Decay)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f;
            p[filterParam (0, FltP::Type)] = (float) FilterType::LP24;
            p[filterParam (0, FltP::Cutoff)] = 300.0f;
            auto e = sineEngine (p);
            e->params()[s.id] = s.from;                                 // (sineEngine switches the filters off)
            std::vector<float> l (64), r (64);
            Take t;
            const int at = 150 + trial * 3;
            for (int b = 0; b < at + 40; ++b)
            {
                if (b == at) e->params()[s.id] = s.to;
                if (s.back && b == at + 2) e->params()[s.id] = s.from;
                const Event on = event (Event::NoteOn, 57);
                e->process (l.data(), r.data(), 64, b == 0 ? &on : nullptr, b == 0 ? 1 : 0, Transport {});
                t.l.insert (t.l.end(), l.begin(), l.end());
                t.r.insert (t.r.end(), r.begin(), r.end());
            }
            // (a sine switched on next to the one held can add up to twice its steps, once it is in)
            const size_t from = (size_t) at * 64;
            held = std::max (held, t.step (from - 1500, from));
            atSwitch = std::max (atSwitch, t.step (from, from + (s.back ? 64 * 4 : 64)));
        }
        expect (held > 1.0e-4f && atSwitch <= 1.5f * held, std::string (s.what) + " while a note sounds: largest step " + num (atSwitch)
                    + " at the switch, against " + num (held) + " while it was held");
    }
}

// E5. MODE Mono restarts the envelopes on every note, the key it falls back to when the top one
// is let go included (it only slid back, so a plucked sound fell silent); Legato slides back.
void monoFallsBack()
{
    for (const int mode : { (int) VoiceMode::Mono, (int) VoiceMode::Legato })
    {
        ParamValues p;
        p[pid::VoiceMode] = (float) mode;
        p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Decay)] = 0.15f; p[envParam (0, EnvP::Sustain)] = 0.0f;
        p[envParam (0, EnvP::Release)] = 0.05f;
        auto e = sineEngine (p);
        const Take t = record (*e, { event (Event::NoteOn, 48, 0.8f, 0), event (Event::NoteOn, 50, 0.8f, 14400),
                                     event (Event::NoteOff, 50, 0.0f, 28800), event (Event::NoteOff, 48, 0.0f, 43200) }, 48000);
        const float first = t.peak (0, 2400), back = t.peak (28800, 31200);
        if (mode == VoiceMode::Mono)
            expect (back > 0.5f * first, "Mono: letting the top key go while another is held plays that key again from the start (level "
                        + num (back) + " against " + num (first) + " for the first note)");
        else
            expect (back < 0.01f * first, "Legato: letting the top key go while another is held slides back without starting again (level "
                        + num (back) + " against " + num (first) + ")");
    }
}

// E6. BLEND moves something at UNISON 2: it sets how far apart the pair sits, from the note itself
// (0 %, where it plays as with DETUNE at 0) through where DETUNE puts it (70 %, the default, as it
// always was: the factory sounds at UNISON 2 do not move) to a little further out. (Both copies
// counted as centre ones, so BLEND did nothing.)
void blendAtTwo()
{
    {
        const float detune = 0.5f, cents = 100.0f * std::pow (detune, 1.5f);
        UnisonLayout drawnIn, asSet, further;
        drawnIn.compute (2, detune, 0.0f);
        asSet.compute (2, detune, 0.7f);
        further.compute (2, detune, 1.0f);
        const float upper = 1200.0f * std::log2 (asSet.ratio[1]);
        expect (std::abs (upper - cents) < 1.0e-3f && drawnIn.ratio[0] == 1.0f && drawnIn.ratio[1] == 1.0f
                    && further.ratio[1] > asSet.ratio[1] && further.ratio[0] < asSet.ratio[0],
                "UNISON 2: the upper copy sits " + num (1200.0f * std::log2 (drawnIn.ratio[1])) + ", " + num (upper) + " and "
                    + num (1200.0f * std::log2 (further.ratio[1])) + " cents up at BLEND 0, 70 and 100 % (DETUNE puts it " + num (cents) + " up)");
    }

    const auto take = [] (float detune, float blend)
    {
        ParamValues p;
        p[oscParam (0, OscP::UniVoices)] = 2.0f;
        p[oscParam (0, OscP::UniDetune)] = detune;
        p[oscParam (0, OscP::UniBlend)] = blend;
        auto e = sineEngine (p);
        return record (*e, { event (Event::NoteOn, 57) }, 48000);
    };
    const Take wide = take (0.5f, 1.0f), drawnIn = take (0.5f, 0.0f), onTheNote = take (0.0f, 1.0f), between = take (0.5f, 0.5f);
    const double moved = differenceDb (wide, drawnIn, 4800, 48000);
    expect (moved > -10.0, "UNISON 2: BLEND 0 % sounds different from 100 % (differs by " + num (moved) + " dB)");
    expect (differenceDb (onTheNote, drawnIn, 0, 48000) < -100.0, "UNISON 2, BLEND 0 %: the pair plays on the note, as with DETUNE at 0 (differs by "
                + num (differenceDb (onTheNote, drawnIn, 0, 48000)) + " dB)");
    expect (differenceDb (wide, between, 4800, 48000) > -10.0 && differenceDb (drawnIn, between, 4800, 48000) > -10.0,
            "UNISON 2, BLEND 50 % is between the two");
}

// E7. A note keeps the same time whatever sample of a control tick it starts on: its first step
// covers what is left of the tick. (A whole tick's step put its envelopes up to a tick ahead,
// and a sound with no attack started within one sample when the note fell at the end of a tick.)
void noteStartInTick()
{
    for (const float attack : { 0.002f, 0.0f })
    {
        Take reference;
        double worst = -400.0;
        int worstAt = 0;
        float sharpest = 0.0f;
        int sharpestAt = 0;
        for (int offset = 0; offset < kControlBlock; ++offset)
        {
            ParamValues p;
            p[envParam (0, EnvP::Attack)] = attack; p[envParam (0, EnvP::Decay)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f;
            p[oscParam (0, OscP::Phase)] = 0.25f;                       // (the sine starts at its peak)
            if (attack <= 0.0f) p[pid::Oversample] = 0.0f;              // (at 1x: no decimation filter to soften the onset)
            auto e = sineEngine (p);
            const int at = 100 * kControlBlock + offset;               // (a reset starts the ticks at the first sample)
            const Take t = record (*e, { event (Event::NoteOn, 57, 0.8f, at) }, at + 4800);
            Take note;
            note.l.assign (t.l.begin() + at, t.l.end());
            note.r.assign (t.r.begin() + at, t.r.end());
            if (offset == 0) reference = note;
            const double d = differenceDb (reference, note, 0, 4800);
            if (d > worst) { worst = d; worstAt = offset; }
            const float first = note.step (0, 32) / std::max (1.0e-9f, note.peak (0, 400));
            if (first > sharpest) { sharpest = first; sharpestAt = offset; }
        }
        if (attack > 0.0f)
            expect (worst < -45.0, "ATTACK 2 ms: a note sounds the same on every sample of a control tick (differs by up to " + num (worst)
                        + " dB, " + num (worstAt) + " samples in)");
        else
            expect (sharpest < 0.35f, "ATTACK 0: no note reaches its level in a single sample, wherever in a control tick it starts (its largest step is "
                        + num (sharpest) + " of its peak, " + num (sharpestAt) + " samples in)");
    }
}

// E8. More notes stolen at once than there are spare voices: a voice taken over while it still
// sounds fades out (it was cut off between two samples, which clicked). And the sound still does
// not depend on the host's block size.
void manySteals()
{
    for (const int chord : { 8, 12, 32, 48 })
    {
        ParamValues p;
        p[pid::PolyVoices] = 32.0f;
        // (the new notes come in slowly and low, so that their own steps stay small beside the
        // ones a voice cut off would make)
        p[envParam (0, EnvP::Attack)] = 0.02f; p[envParam (0, EnvP::Decay)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f;
        p[envParam (0, EnvP::Release)] = 1.0f;
        p[oscParam (0, OscP::Level)] = 0.3f;
        std::vector<Event> events { event (Event::Controller, 64, 1.0f) };
        for (int k = 0; k < 32; ++k) { events.push_back (event (Event::NoteOn, 40 + k, 0.8f, k * 480)); events.push_back (event (Event::NoteOff, 40 + k, 0.0f, k * 480 + 200)); }
        const int at = 32 * 480 + 4800, later = at + 96;
        for (int k = 0; k < std::min (chord, 32); ++k) events.push_back (event (Event::NoteOn, 39 - k, 0.8f, at));
        for (int k = 32; k < chord; ++k) events.push_back (event (Event::NoteOn, 40 + k, 0.8f, later));     // (a second chord 2 ms later)
        auto e = sineEngine (p);
        e->params()[oscParam (0, OscP::PhaseRand)] = 1.0f;
        const Take t = record (*e, events, at + 9600, 64);
        const float before = t.step ((size_t) at - 2000, (size_t) at);
        const float after = std::max (t.step ((size_t) at, (size_t) at + 32), chord > 32 ? t.step ((size_t) later, (size_t) later + 32) : 0.0f);
        expect (after <= 1.5f * before, "32 notes held by the pedal, then " + std::string (chord > 32 ? "a 32-note chord on one sample and one of " + num (chord - 32) + " notes 2 ms later"
                                                                                                    : "a " + num (chord) + "-note chord on one sample")
                    + ": largest step " + num (after) + " against " + num (before) + " before it");

        if (chord == 48)
            for (const int block : { 1, 17, 4096 })
            {
                auto again = sineEngine (p);
                again->params()[oscParam (0, OscP::PhaseRand)] = 1.0f;
                const Take u = record (*again, events, at + 9600, block);
                double worst = 0.0;
                for (size_t i = 0; i < t.l.size(); ++i) worst = std::max ({ worst, (double) std::abs (t.l[i] - u.l[i]), (double) std::abs (t.r[i] - u.r[i]) });
                expect (worst <= 1.0e-6 * t.peak (0, t.l.size()), "and the same in blocks of " + num (block) + " (differs by " + num (worst) + ")");
            }
    }
}

// ---------------------------------------------------------------------------------------------
// The audit of 1 January (NE2, NE3, NE4, NE6, NE8).

// A wavetable or a sample that nobody but the set it is put in owns, and that tells when the
// engine lets go of it. (Every other test swaps in tables and samples that something else still
// owns: a pointer a voice has kept into a set that was let go then reads memory that is alive,
// and nothing shows.) Under the address sanitizer it is freed, and the sanitizer reports any
// later read of it. In a plain build its memory is kept and its audio overwritten with a number
// that is not one, so a voice still playing from it puts that into the output, where the
// engine's safety net counts it.
#if defined (__SANITIZE_ADDRESS__)
 #define CNOIDAL_STRESS_FREES 1
#elif defined (__has_feature)
 #if __has_feature (address_sanitizer)
  #define CNOIDAL_STRESS_FREES 1
 #endif
#endif
#ifndef CNOIDAL_STRESS_FREES
 #define CNOIDAL_STRESS_FREES 0
#endif

struct LetGo
{
    int count = 0;                                      // tables and samples the engine has let go of
    std::vector<std::shared_ptr<const void>> kept;      // ... and their memory (plain build)
};

template <typename T, typename Spoil>
std::shared_ptr<const T> ownedByItsSet (std::shared_ptr<T> made, LetGo& letGo, Spoil spoil)
{
    T* const raw = made.get();
    return std::shared_ptr<const T> (raw, [made, &letGo, spoil] (const T*) mutable
    {
        ++letGo.count;
        if (! CNOIDAL_STRESS_FREES)
        {
            spoil (*made);
            letGo.kept.push_back (std::move (made));
        }
        made.reset();
    });
}

std::shared_ptr<Resources> setNobodyElseOwns (int seed, LetGo& letGo)
{
    const auto spoilTable = [] (Wavetable& t)
    {
        for (int m = 0; m < Wavetable::kNumMips; ++m)
        {
            auto& data = const_cast<std::vector<float>&> (t.mip (m).data);
            std::fill (data.begin(), data.end(), kNaN);
        }
    };
    const auto spoilSample = [] (SampleData& d)
    {
        for (auto& mip : d.ch)
            for (auto& channel : mip) std::fill (channel.begin(), channel.end(), kNaN);
    };
    auto res = std::make_shared<Resources>();
    for (int o = 0; o < kNumOscs; ++o)
    {
        std::vector<float> frame ((size_t) Wavetable::kFrameSize), audio (4800);
        for (size_t i = 0; i < frame.size(); ++i)
            frame[i] = std::sin (kTwoPiF * (float) ((seed + o) % 5 + 1) * (float) i / (float) Wavetable::kFrameSize);
        for (size_t i = 0; i < audio.size(); ++i)
            audio[i] = 0.5f * std::sin (0.02f * (float) ((seed + o) % 7 + 1) * (float) i);
        res->table[o] = ownedByItsSet (Wavetable::fromFrames ("own", frame.data(), 1), letGo, spoilTable);
        res->sample[o] = ownedByItsSet (SampleData::create ("own", "own", 48000.0, audio.data(), nullptr, (int) audio.size(), true), letGo, spoilSample);
    }
    return res;
}

// NE8. New wavetables or samples arrive, and the set before them is freed, which another thread may
// do from the moment the audio thread has taken the new one: no voice may play from it after
// that. (A voice kept its pointers into the old set until its next control tick. A block of no
// samples runs none, and a note in it that took a sounding voice over rendered that voice's fade
// from the old set: a use after free.)
void swappedSetsAreLetGo()
{
    LetGo letGo;
    // Osc A a wavetable, B a sample, C granular, all on; 32 notes at once, a long release
    const auto engine = []
    {
        auto e = std::make_unique<Engine>();
        e->prepare (48000.0);
        e->setFxRack (FxRack::empty());
        ParamValues p;
        p[pid::LimiterOn] = 0.0f;
        p[pid::PolyVoices] = 32.0f;
        p[envParam (0, EnvP::Release)] = 2.0f;
        for (int f = 0; f < kNumFilters; ++f) p[filterParam (f, FltP::On)] = 0.0f;
        for (int o = 0; o < kNumOscs; ++o) { p[oscParam (o, OscP::On)] = 1.0f; p[oscParam (o, OscP::Level)] = 0.2f; }
        p[oscParam (0, OscP::Type)] = (float) OscType::Wavetable;
        p[oscParam (1, OscP::Type)] = (float) OscType::Sample;
        p[oscParam (2, OscP::Type)] = (float) OscType::Granular;
        e->params() = p;
        return e;
    };
    std::vector<float> l (256), r (256);
    bool finite = true;
    const auto run = [&] (Engine& e, int samples, const std::vector<Event>& events = {})
    {
        e.process (l.data(), r.data(), samples, events.data(), (int) events.size(), Transport {});
        for (int i = 0; i < samples; ++i) finite = finite && std::isfinite (l[(size_t) i]) && std::isfinite (r[(size_t) i]);
    };

    // All 32 notes sounding on the first set; the next set arrives and is taken in a block of no
    // samples; the first is freed; then twelve notes in another block of no samples: eight find
    // a spare voice, and the ninth takes over one that is still fading.
    {
        auto e = engine();
        e->setResources (setNobodyElseOwns (1, letGo));
        std::vector<Event> chord, more;
        for (int k = 0; k < 32; ++k) chord.push_back (event (Event::NoteOn, 30 + k));
        for (int k = 0; k < 12; ++k) more.push_back (event (Event::NoteOn, 70 + k));
        run (*e, 64, chord);
        for (int b = 0; b < 75; ++b) run (*e, 64);
        const int sounding = e->display().activeVoices.load(), before = letGo.count;
        e->setResources (setNobodyElseOwns (2, letGo));
        run (*e, 0);
        e->collectGarbage();
        expect (sounding == 32 && letGo.count == before + 2 * kNumOscs, "(with " + num (sounding) + " notes sounding on a set of tables and samples, the next set is taken in a block of no samples and the first is freed: "
                    + num (letGo.count - before) + " of its " + num (2 * kNumOscs) + " tables and samples)");
        run (*e, 0, more);
        for (int b = 0; b < 75; ++b) run (*e, 64);
        expect (finite && e->display().guardTrips.load() == 0, "notes in a block of no samples that take voices over, after new tables and samples have replaced the ones those voices played: nothing is played from the old ones, which are gone ("
                    + std::string (finite ? "" : "output not finite, ") + "safety net " + num (e->display().guardTrips.load()) + " times)");
    }

    // The same all the time: ordinary playing in blocks of 0 to 256 samples, some with many notes,
    // the switches that start voices again, a new set every few blocks, and the old one freed
    // straight after each block.
    {
        Random rnd (0x51EDu);
        auto e = engine();
        e->setResources (setNobodyElseOwns (3, letGo));
        finite = true;
        int sets = 0, empty = 0;
        for (int b = 0; b < 1200; ++b)
        {
            if (rnd.chance (0.1f)) { e->setResources (setNobodyElseOwns (10 + b, letGo)); ++sets; }
            if (rnd.chance (0.05f)) e->params()[oscParam (rnd.below (kNumOscs), OscP::On)] = rnd.chance (0.5f) ? 1.0f : 0.0f;
            if (rnd.chance (0.05f)) e->params()[oscParam (rnd.below (kNumOscs), OscP::Type)] = (float) rnd.below (OscType::Count);
            if (rnd.chance (0.02f)) e->params()[pid::VoiceMode] = (float) rnd.below (VoiceMode::Count);
            if (rnd.chance (0.02f)) e->params()[pid::Oversample] = (float) rnd.below (3);
            if (rnd.chance (0.02f)) e->params()[pid::ArpOn] = rnd.chance (0.5f) ? 1.0f : 0.0f;
            int n = 1 + rnd.below (256);
            if (rnd.chance (0.2f)) { n = 0; ++empty; }
            std::vector<Event> events;
            const int many = rnd.chance (0.1f) ? 8 + rnd.below (40) : rnd.below (4);
            for (int k = 0; k < many; ++k)
            {
                const float kind = rnd.uni();
                const int at = n > 0 ? rnd.below (n) : 0;
                if (kind < 0.6f)       events.push_back (event (Event::NoteOn, 24 + rnd.below (72), 0.3f + 0.7f * rnd.uni(), at));
                else if (kind < 0.9f)  events.push_back (event (Event::NoteOff, 24 + rnd.below (72), 0.0f, at));
                else                   events.push_back (event (Event::Controller, 64, rnd.chance (0.5f) ? 1.0f : 0.0f, at));
            }
            std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& c) { return a.offset < c.offset; });
            run (*e, n, events);
            e->collectGarbage();
        }
        expect (sets > 60 && empty > 120 && finite && e->display().guardTrips.load() == 0,
                "1200 blocks of playing, " + num (empty) + " of them of no samples, with " + num (sets) + " new sets of tables and samples, each old one freed straight after the block: nothing is played from a set that is gone ("
                    + std::string (finite ? "" : "output not finite, ") + "safety net " + num (e->display().guardTrips.load()) + " times)");
    }
}

// NE2. The arpeggiator's steps fall on the same samples at any host block size, also where the
// grid lines land exactly on samples (120 bpm at 48 kHz: every step). (The wait for a step came
// out a hair under or over a whole number of samples by where the blocks had cut the count, and
// the step then fell a sample later at one block size than at another.)
void arpStepByBlockSize()
{
    constexpr int total = 30000;
    const auto take = [] (int block)
    {
        ParamValues p;
        p[pid::ArpOn] = 1.0f;
        for (int d = 0; d < kNumDivisions; ++d)
            if (std::abs (divisionBeats (d) - 0.25) < 1.0e-9) p[pid::ArpRate] = (float) d;      // 1/16: a step every 6000 samples
        p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Release)] = 0.01f;
        auto e = sineEngine (p);
        const Event chord[] = { event (Event::NoteOn, 48), event (Event::NoteOn, 55), event (Event::NoteOn, 60) };
        Take t;
        t.l.assign ((size_t) total, 0.0f);
        t.r.assign ((size_t) total, 0.0f);
        Transport tr;
        tr.bpm = 120.0;
        tr.playing = true;
        for (int pos = 0; pos < total; pos += block)
        {
            tr.ppq = (double) pos * tr.bpm / (60.0 * 48000.0);          // (where the sample count puts the song: the same number at any block size)
            e->process (t.l.data() + pos, t.r.data() + pos, std::min (block, total - pos), pos == 0 ? chord : nullptr, pos == 0 ? 3 : 0, tr);
        }
        return t;
    };
    const Take reference = take (64);
    expect (reference.peak (0, (size_t) total) > 1.0e-3f, "(the arpeggio used to test block sizes is audible)");
    for (const int block : { 1, 7, 16, 512, 4096 })
    {
        const Take other = take (block);
        double worst = 0.0;
        size_t first = 0;
        for (size_t i = 0; i < reference.l.size(); ++i)
        {
            const double d = std::max (std::abs ((double) reference.l[i] - other.l[i]), std::abs ((double) reference.r[i] - other.r[i]));
            if (d > 0.0 && worst == 0.0) first = i;
            worst = std::max (worst, d);
        }
        expect (worst <= 1.0e-6 * reference.peak (0, (size_t) total), "ARP 1/16 at 120 bpm from bar 1, 48 kHz: the same in blocks of " + num (block) + " as in blocks of 64 (differs by "
                    + num (worst) + ", first at sample " + num ((double) first) + ")");
    }
}

// NE3. QUALITY changed while a chord is held: the notes start again on the same sample at any host
// block size. (The switch was made at the start of whichever host block came first after the
// fade, so in blocks of 1 or 7 the notes came back up to 15 samples earlier than in blocks of 64.)
void qualitySwitchByBlockSize()
{
    constexpr int total = 14400, changeAt = 9001;
    const auto take = [] (int block)
    {
        ParamValues p;
        p[pid::Oversample] = 1.0f;                                      // 2x
        auto e = sineEngine (p);
        const Event chord[] = { event (Event::NoteOn, 48), event (Event::NoteOn, 55), event (Event::NoteOn, 60) };
        Take t;
        t.l.assign ((size_t) total, 0.0f);
        t.r.assign ((size_t) total, 0.0f);
        for (int pos = 0; pos < total;)
        {
            if (pos == changeAt) e->params()[pid::Oversample] = 2.0f;   // 4x
            int n = std::min (block, total - pos);
            if (pos < changeAt) n = std::min (n, changeAt - pos);       // (the host changes a value between two blocks)
            e->process (t.l.data() + pos, t.r.data() + pos, n, pos == 0 ? chord : nullptr, pos == 0 ? 3 : 0, Transport {});
            pos += n;
        }
        return t;
    };
    const Take reference = take (64);
    expect (reference.peak ((size_t) changeAt + 2400, (size_t) total) > 1.0e-3f, "(the chord held across the QUALITY change sounds on after it)");
    for (const int block : { 1, 7, 16, 512 })
    {
        const Take other = take (block);
        double worst = 0.0;
        size_t first = 0;
        for (size_t i = 0; i < reference.l.size(); ++i)
        {
            const double d = std::max (std::abs ((double) reference.l[i] - other.l[i]), std::abs ((double) reference.r[i] - other.r[i]));
            if (d > 0.0 && worst == 0.0) first = i;
            worst = std::max (worst, d);
        }
        expect (worst <= 1.0e-6 * reference.peak (0, (size_t) total), "QUALITY 2x to 4x with a chord held: the same in blocks of " + num (block) + " as in blocks of 64 (differs by "
                    + num (worst) + ", first at sample " + num ((double) first) + ")");
    }
}

// NE4. Granular SCAN at a slow speed through a long sample moves as far as it should. (Its place
// was kept in a float: a step smaller than a float near 1 can hold was lost, so a slow SCAN through
// a minute of audio stood still, in reverse at once and forward from halfway on.)
void slowScan()
{
    constexpr int frames = 60 * 48000;
    std::vector<float> audio ((size_t) frames);
    for (size_t i = 0; i < audio.size(); ++i) audio[i] = 0.5f * std::sin (0.02f * (float) (i % 100000));
    const SamplePtr sample = SampleData::create ("a minute", "a minute", 48000.0, audio.data(), nullptr, frames);

    for (const bool forward : { false, true })
    {
        GranularOsc osc;
        osc.prepare (48000.0f);
        osc.noteOn (1u);
        GranularOsc::Settings s;
        s.sample = sample.get();
        s.position = 0.0f;                                              // (so the place it shows is the scan itself)
        s.spray = 0.0f;
        s.density = 2.0f;
        float l[kControlBlock], r[kControlBlock], raw[kControlBlock];
        const auto play = [&] (double seconds)
        {
            for (int tick = 0; tick < (int) (seconds * 48000.0 / kControlBlock); ++tick) osc.render (l, r, raw, kControlBlock, s);
        };
        if (forward)
        {
            s.speed = 2.0f;                                             // into the upper half of the sample first
            play (18.5);
        }
        const double from = osc.displayPosition();
        s.speed = forward ? 0.005f : -0.005f;
        play (20.0);
        double moved = (double) osc.displayPosition() - from;
        if (moved > 0.5) moved -= 1.0;
        if (moved < -0.5) moved += 1.0;
        const double should = (double) s.speed * 20.0 / 60.0;
        expect (std::abs (moved - should) < 0.02 * std::abs (should), std::string ("granular SCAN at ") + (forward ? "+" : "-") + "0.005x through a minute of audio, from "
                    + num (from) + " of the way in: after 20 s it has moved " + num (moved) + " of the sample, for " + num (should));
    }
}

// NE6. MODE changed while keys are held: they go on in the new mode, as they do across a QUALITY or
// an ARP switch. (Every note was let go, and the keys stayed silent until pressed again.)
void modeKeepsHeldKeys()
{
    static const char* const names[] = { "Poly", "Mono", "Legato" };
    const int keys[] = { 48, 55, 60 };                                  // pressed in this order
    for (int from = 0; from < VoiceMode::Count; ++from)
        for (int to = 0; to < VoiceMode::Count; ++to)
        {
            if (from == to) continue;
            const std::string what = std::string ("three keys held across ") + names[from] + " -> " + names[to] + ": ";
            ParamValues p;
            p[pid::VoiceMode] = (float) from;
            p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Decay)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f;
            p[envParam (0, EnvP::Release)] = 0.01f;
            auto e = sineEngine (p);
            std::vector<Event> down;
            for (int k = 0; k < 3; ++k) down.push_back (event (Event::NoteOn, keys[k], 0.8f, k * 2400));
            const Take before = record (*e, down, 24000);
            const int voicesBefore = e->display().activeVoices.load();
            e->params()[pid::VoiceMode] = (float) to;
            const Take after = record (*e, {}, 24000);
            const int voicesAfter = e->display().activeVoices.load();
            const float levelBefore = before.peak (19200, 24000), levelAfter = after.peak (19200, 24000);

            if (from != VoiceMode::Poly && to != VoiceMode::Poly)
            {
                // one voice and the same keys behind it in both: the note is not touched
                auto same = sineEngine (p);
                record (*same, down, 24000);
                const Take untouched = record (*same, {}, 24000);
                const bool identical = std::memcmp (after.l.data(), untouched.l.data(), after.l.size() * sizeof (float)) == 0
                                    && std::memcmp (after.r.data(), untouched.r.data(), after.r.size() * sizeof (float)) == 0;
                expect (identical && levelAfter > 1.0e-3f, what + "the note plays on as if nothing had changed (level " + num (levelAfter) + " after, " + num (levelBefore) + " before)");
            }
            else
            {
                const int wanted = to == VoiceMode::Poly ? 3 : 1;
                expect (voicesBefore == (from == VoiceMode::Poly ? 3 : 1) && voicesAfter == wanted && levelAfter > 0.2f * levelBefore && levelBefore > 1.0e-3f,
                        what + (to == VoiceMode::Poly ? "all three sound" : "the newest sounds on") + " (" + num (voicesAfter) + " voices and level " + num (levelAfter)
                            + " half a second after, " + num (voicesBefore) + " and " + num (levelBefore) + " before)");
            }

            // and the keys still answer as the new mode has it: let go newest first, Mono and Legato
            // fall back to the key before, and with the last key up nothing sounds on
            int heard = 0;
            for (int k = 2; k >= 0; --k)
            {
                const Take t = record (*e, { event (Event::NoteOff, keys[k]) }, 9600);
                if (k > 0 && t.peak (7200, 9600) > 1.0e-3f) ++heard;
                if (k == 0)
                    expect (heard == 2 && t.peak (7200, 9600) < 1.0e-4f && e->display().activeVoices.load() == 0,
                            what + "letting the keys go one by one, a note sounds until the last is up, then nothing (" + num (heard) + " of 2 times, then level "
                                + num (t.peak (7200, 9600)) + " and " + num (e->display().activeVoices.load()) + " voices)");
            }
        }
}

// =============================================================================================
// A case whose `pending` names a step is a fault that is known and not fixed yet: it is listed and
// not run. The commit that fixes the fault clears the field, and the case runs from then on.
// NE9 (audit 2027-01-02, 9). With the arpeggiator on, the pedal latches the keys. The engine
// read the pedal into the arpeggiator once per chunk, so a key let go a sample after the pedal
// went down was latched when a host block ended between the two (100-sample blocks) and dropped
// when both fell in one (256): the same song played on or fell silent by the host's buffer size.
// The pedal let go, and controllers reset, now count from their own sample too. With HOLD on, the
// pedal changes nothing. Every timeline comes out the same at every block size.
void pedalLatchByBlockSize()
{
    constexpr int total = 36000;
    struct Timeline { const char* what; std::vector<Event> events; bool playsOnAtEnd; };
    const auto at = [] (Event::Type type, int number, float value, int offset) { return event (type, number, value, offset); };
    const Timeline timelines[] = {
        { "the pedal down a sample before the key is let go",
          { at (Event::NoteOn, 60, 0.9f, 0), at (Event::Controller, 64, 1.0f, 2099), at (Event::NoteOff, 60, 0.0f, 2100) }, true },
        // (three keys, one of them latched, so that whether the latched key is still there decides
        // which key a step plays; begun 5 samples into a control tick, so that with the song
        // stopped every step falls inside a tick, a sample after the pedal or the reset)
        { "the pedal let go a sample before a step",
          { at (Event::NoteOn, 60, 0.9f, 5), at (Event::NoteOn, 64, 0.9f, 5), at (Event::NoteOn, 67, 0.9f, 5), at (Event::Controller, 64, 1.0f, 105),
            at (Event::NoteOff, 60, 0.0f, 205), at (Event::Controller, 64, 0.0f, 6004), at (Event::NoteOff, 64, 0.0f, 24005), at (Event::NoteOff, 67, 0.0f, 24005) }, false },
        { "controllers reset a sample before a step",
          { at (Event::NoteOn, 60, 0.9f, 5), at (Event::NoteOn, 64, 0.9f, 5), at (Event::NoteOn, 67, 0.9f, 5), at (Event::Controller, 64, 1.0f, 105),
            at (Event::NoteOff, 60, 0.0f, 205), at (Event::Controller, 121, 0.0f, 18004), at (Event::NoteOff, 64, 0.0f, 24005), at (Event::NoteOff, 67, 0.0f, 24005) }, false },
    };
    for (const bool songPlays : { true, false })
    for (const bool hold : { false, true })
        for (const auto& timeline : timelines)
        {
            const auto take = [&] (int block)
            {
                ParamValues p;
                p[pid::ArpOn] = 1.0f;
                p[pid::ArpHold] = hold ? 1.0f : 0.0f;
                for (int d = 0; d < kNumDivisions; ++d)
                    if (std::abs (divisionBeats (d) - 0.25) < 1.0e-9) p[pid::ArpRate] = (float) d;      // 1/16: a step every 6000 samples
                p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Release)] = 0.01f;
                auto e = sineEngine (p);
                Take t;
                t.l.assign ((size_t) total, 0.0f);
                t.r.assign ((size_t) total, 0.0f);
                Transport tr;
                tr.bpm = 120.0;
                tr.playing = songPlays;
                size_t next = 0;
                for (int pos = 0; pos < total; pos += block)
                {
                    const int n = std::min (block, total - pos);
                    std::vector<Event> local;
                    while (next < timeline.events.size() && timeline.events[next].offset < pos + n)
                    {
                        Event x = timeline.events[next++];
                        x.offset -= pos;
                        local.push_back (x);
                    }
                    tr.ppq = (double) pos * tr.bpm / (60.0 * 48000.0);      // (the same number at any block size)
                    e->process (t.l.data() + pos, t.r.data() + pos, n, local.data(), (int) local.size(), tr);
                }
                return t;
            };
            const std::string what = std::string (timeline.what) + (hold ? ", HOLD on" : ", HOLD off") + (songPlays ? ", the song playing" : ", the song stopped");
            const Take reference = take (64);
            const float late = reference.peak ((size_t) total - 6000, (size_t) total);
            const bool playsOn = timeline.playsOnAtEnd || hold;
            expect (playsOn ? late > 1.0e-3f : late < 1.0e-4f, what + ": the arpeggio " + (playsOn ? "plays on" : "has stopped") + " at the end (level " + num (late) + ")");
            for (const int block : { 1, 7, 100, 256, 512 })
            {
                const Take other = take (block);
                double worst = 0.0;
                size_t first = 0;
                for (size_t i = 0; i < reference.l.size(); ++i)
                {
                    const double d = std::max (std::abs ((double) reference.l[i] - other.l[i]), std::abs ((double) reference.r[i] - other.r[i]));
                    if (d > 0.0 && worst == 0.0) first = i;
                    worst = std::max (worst, d);
                }
                expect (worst <= 1.0e-6 * std::max (1.0e-3f, reference.peak (0, (size_t) total)),
                        what + ": the same in blocks of " + num (block) + " as in blocks of 64 (differs by " + num (worst) + ", first at sample " + num ((double) first) + ")");
            }
        }
}

// NE10 (audit 2027-01-02, 10). MPE: the same pitch held on two member channels is two keys, in
// Mono, Legato and Arp as in Poly. Letting go of one (either first) left Mono, Legato and the
// arpeggiator silent while the other hand still held its note. Each key keeps its own bend, the
// pedal holds the note once both are let go, and without MPE the same pitch on two channels is
// still the one key it always was.
void mpeSamePitch()
{
    // the frequency over a stretch of a sine, from the times it rises through zero (placed between
    // samples by where the line between them crosses)
    const auto hertz = [] (const Take& t, size_t from, size_t to)
    {
        double first = -1.0, last = -1.0;
        int rises = 0;
        for (size_t i = from + 1; i < to; ++i)
            if (t.l[i - 1] < 0.0f && t.l[i] >= 0.0f)
            {
                const double when = (double) (i - 1) + (double) (-t.l[i - 1] / (t.l[i] - t.l[i - 1]));
                if (first < 0.0) first = when;
                last = when;
                ++rises;
            }
        return rises > 1 ? (double) (rises - 1) * 48000.0 / (last - first) : 0.0;
    };
    const auto on = [] (int channel, int offset) { Event e = event (Event::NoteOn, 60, 0.9f, offset); e.channel = (uint8_t) channel; return e; };
    const auto off = [] (int channel, int offset) { Event e = event (Event::NoteOff, 60, 0.0f, offset); e.channel = (uint8_t) channel; return e; };
    const auto bend = [] (int channel, float value, int offset) { Event e = event (Event::PitchBend, 0, value, offset); e.channel = (uint8_t) channel; return e; };
    const auto pedal = [] (float value, int offset) { Event e = event (Event::Controller, 64, value, offset); e.channel = 0; return e; };
    enum Mode { poly, mono, legato, arp };
    const char* const names[] = { "Poly", "Mono", "Legato", "Arp" };
    const auto engineFor = [] (int mode, bool mpe)
    {
        ParamValues p;
        p[pid::MpeOn] = mpe ? 1.0f : 0.0f;
        p[pid::VoiceMode] = (float) (mode == mono ? VoiceMode::Mono : mode == legato ? VoiceMode::Legato : VoiceMode::Poly);
        p[pid::ArpOn] = mode == arp ? 1.0f : 0.0f;
        p[pid::ArpGate] = 1.0f;                                          // (legato steps: the arpeggio sounds without gaps)
        p[envParam (0, EnvP::Attack)] = 0.0f; p[envParam (0, EnvP::Sustain)] = 1.0f; p[envParam (0, EnvP::Release)] = 0.02f;
        p[pid::GlideTime] = 0.0f;
        return sineEngine (p);
    };
    constexpr int total = 48000;
    for (int mode = poly; mode <= arp; ++mode)
        for (const bool secondFirst : { false, true })
        {
            const std::string what = std::string ("MPE, ") + names[mode] + ", the same pitch on channels 2 and 3, channel " + (secondFirst ? "3" : "2") + " let go first";
            auto e = engineFor (mode, true);
            const Take t = record (*e, { on (1, 0), on (2, 4800), off (secondFirst ? 2 : 1, 9600), off (secondFirst ? 1 : 2, 28800) }, total);
            const float held = t.peak (14400, 26400), after = t.peak (40000, total);
            expect (held > 0.05f && after < 1.0e-4f, what + ": the other hand's note sounds on until it too is let go (level " + num (held) + " while held, "
                                                          + num (after) + " after)");

            auto plain = engineFor (mode, false);
            const Take u = record (*plain, { on (1, 0), on (2, 4800), off (secondFirst ? 2 : 1, 9600), off (secondFirst ? 1 : 2, 28800) }, total);
            expect (u.peak (14400, 26400) < 1.0e-3f, std::string ("without MPE, ") + names[mode] + ": the same pitch on two channels is still one key, let go by either (level "
                                                          + num (u.peak (14400, 26400)) + ")");
        }

    for (const int mode : { (int) mono, (int) legato })
    {
        // each key's own bend: the one sounding is bent, the other's bend waits until it is sounded
        auto e = engineFor (mode, true);
        const Take t = record (*e, { on (1, 0), on (2, 4800), bend (1, 0.05f, 9600), off (2, 24000) }, 38400);
        const double plainHz = hertz (t, 4800 + 1200, 9600), otherBent = hertz (t, 9600 + 1200, 24000), fallenBack = hertz (t, 24000 + 2400, 38400);
        expect (std::abs (otherBent / plainHz - 1.0) < 0.005 && fallenBack / plainHz > 1.05,
                std::string ("MPE, ") + names[mode] + ": a bend on the key not sounding leaves the note alone, and is heard once the note falls back to that key ("
                    + num (plainHz) + " Hz, " + num (otherBent) + " Hz, " + num (fallenBack) + " Hz)");

        // the pedal: both let go with it down, the note goes on; the pedal up ends it
        auto f = engineFor (mode, true);
        const Take u = record (*f, { on (1, 0), on (2, 4800), pedal (1.0f, 6000), off (2, 9600), off (1, 14400), pedal (0.0f, 28800) }, 43200);
        expect (u.peak (19200, 27600) > 0.05f && u.peak (36000, 43200) < 1.0e-4f,
                std::string ("MPE, ") + names[mode] + ": both keys let go with the pedal down, the note is held; the pedal up ends it (level "
                    + num (u.peak (19200, 27600)) + ", then " + num (u.peak (36000, 43200)) + ")");
    }
}

struct Case
{
    const char* name;
    void (*run)();
    const char* pending;
};

const Case cases[] = {
    { "non-finite-parameters", nonFiniteParameters, nullptr },
    { "non-finite-modulation", nonFiniteModulation, nullptr },
    { "non-finite-clock",      nonFiniteClock,      nullptr },
    { "voice-mode-switch",     voiceModeSwitch,     nullptr },
    { "mono-retrigger",        monoRetrigger,       nullptr },
    { "arp-with-pedal",        arpWithPedal,        nullptr },
    { "loop-end-step",         loopEndStep,         nullptr },
    { "overloud-sample",       overloudSample,      nullptr },
    { "slow-tempo",            slowTempo,           nullptr },
    { "arp-host-loop",         arpHostLoop,         nullptr },
    { "unison-changes",        unisonChanges,       nullptr },
    { "free-lfo-routes",       freeLfoRoutes,       nullptr },
    { "held-keys",             heldKeys,            nullptr },
    { "sub-triangle-aliases",  subTriangleAliases,  nullptr },
    { "smooth-morphs",         smoothMorphs,        nullptr },
    { "grains-and-unison",     grainsAndUnisonStarts, nullptr },
    { "seamless-loops",        seamlessLoops,       nullptr },
    { "gentle-copy-switches",  gentleCopySwitches,  nullptr },
    { "noise-by-quality",      noiseByQuality,      nullptr },
    { "no-big-clears",         noBigClears,         nullptr },
    { "reset-starts-modulators-over", resetStartsModulatorsOver, nullptr },
    { "loop-chord-seed",       loopChordSeed,       nullptr },
    { "reset-keeps-hands",     resetKeepsHands,     nullptr },
    { "on-off-fades",          onOffFades,          nullptr },
    { "mono-falls-back",       monoFallsBack,       nullptr },
    { "blend-at-two",          blendAtTwo,          nullptr },
    { "note-start-in-tick",    noteStartInTick,     nullptr },
    { "many-steals",           manySteals,          nullptr },
    { "swapped-sets-are-let-go", swappedSetsAreLetGo, nullptr },
    { "arp-step-by-block-size", arpStepByBlockSize, nullptr },
    { "quality-switch-by-block-size", qualitySwitchByBlockSize, nullptr },
    { "slow-scan",             slowScan,            nullptr },
    { "mode-keeps-held-keys",  modeKeepsHeldKeys,   nullptr },
    { "pedal-latch-by-block-size", pedalLatchByBlockSize, nullptr },
    { "mpe-same-pitch",        mpeSamePitch,        nullptr },
};
} // namespace

int main (int argc, char** argv)
{
    int patches = 40;
    uint32_t seed = 0xC0FFEEu;
    const char* only = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp (argv[i], "--long") == 0)                       patches = 700;
        else if (std::strcmp (argv[i], "--seed") == 0 && i + 1 < argc)  seed = (uint32_t) std::strtoul (argv[++i], nullptr, 0);
        else if (std::strcmp (argv[i], "--only") == 0 && i + 1 < argc)  only = argv[++i];
        else
        {
            std::printf ("usage: CnoidalEngineStress [--long] [--seed N] [--only <case>]\n");
            return 2;
        }
    }

    if (only == nullptr)
    {
        randomPatches (Kind::inRange, patches, seed);
        randomPatches (Kind::noResources, patches, seed ^ 0x9E3779B9u);
        randomPatches (Kind::hostile, patches, seed ^ 0x7F4A7C15u);
        std::printf ("%d random patches of each kind\n", patches);
    }

    int pending = 0;
    bool found = only == nullptr;
    for (const auto& c : cases)
    {
        if (only != nullptr && std::strcmp (only, c.name) != 0) continue;
        found = true;
        if (c.pending != nullptr && only == nullptr)
        {
            ++pending;
            std::printf ("PENDING  %s (a known fault, fixed in %s)\n", c.name, c.pending);
            continue;
        }
        std::printf ("%s\n", c.name);
        std::fflush (stdout);
        c.run();
    }
    if (! found)
    {
        std::printf ("no case called %s\n", only);
        return 2;
    }

    std::printf ("%d checks, %d failed, %d cases pending\n", checks, failures, pending);
    return failures == 0 ? 0 : 1;
}
