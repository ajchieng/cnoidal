// Cnoidal - what the plug-in does with input it did not write: damaged and hostile saved states
// and presets, audio files whose headers lie, a host clock that is not a number, a process file
// left behind by something else. Built into CnoidalTool, because it needs the whole plug-in:
//
//   CnoidalTool processor                 a short pass (what ctest runs)
//   CnoidalTool processor --long          5,000 damaged states and 2,000 damaged binary states
//   CnoidalTool processor --seed 0x1234   another sequence of damaged states
//   CnoidalTool processor --only <case>   one named case (the table is at the end of this file)
//
// Nothing here opens a window. Worth running under the sanitizers too (-DCNOIDAL_SANITIZE=address).

#include "Assist/ModelServer.h"
#include "Plugin/Library.h"
#include "Plugin/PluginProcessor.h"
#include "UI/Theme.h"

#include <functional>
#include <iostream>

#if JUCE_MAC || JUCE_LINUX || JUCE_BSD
 #include <signal.h>
 #include <spawn.h>
 #include <sys/wait.h>
 #include <unistd.h>
 extern char** environ;
#endif

namespace cnoidal
{
int processorTests (const juce::StringArray& args);             // called from Tools/CnoidalTool.cpp

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 512;

// Faults that are known and not fixed yet. The commit that fixes one sets its line to false, and
// the checks it guards run from then on.
constexpr bool kPendingNonFinite = true;        // step 1.2 of the audit fix plan: numbers that are not numbers
constexpr bool kPendingDeepJson  = true;        // step 1.8: deeply nested or huge JSON

int failures = 0, checks = 0;

void expect (bool ok, const juce::String& what)
{
    ++checks;
    if (! ok)
    {
        ++failures;
        std::cout << "FAIL  " << what << std::endl;
    }
}

// A case that never returns ends the run here and not at ctest's time limit.
void deadline (unsigned seconds)
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    alarm (seconds);
   #else
    juce::ignoreUnused (seconds);
   #endif
}

struct Random
{
    uint32_t s;
    explicit Random (uint32_t seed) : s (seed ? seed : 1u) {}
    uint32_t u32() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (u32() >> 8) * (1.0f / 16777216.0f); }
    int below (int n) { return n <= 1 ? 0 : std::min (n - 1, (int) (uni() * (float) n)); }
    bool chance (float p) { return uni() < p; }
};

// A host's clock, as the test sets it.
struct Clock : public juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setIsPlaying (playing);
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        return info;
    }

    bool playing = false;
    double ppq = 0.0, bpm = 120.0;
};

struct Rig
{
    Rig()
    {
        proc.setPlayConfigDetails (0, 2, kRate, kBlock);
        proc.prepareToPlay (kRate, kBlock);
        buffer.setSize (2, kBlock);
    }
    ~Rig() { proc.releaseResources(); }

    // One block. Returns its peak, or -1 if a sample was not finite.
    float block (juce::MidiBuffer& midi)
    {
        buffer.clear();
        proc.processBlock (buffer, midi);
        midi.clear();
        if (clock.playing && std::isfinite (clock.ppq) && std::isfinite (clock.bpm))
            clock.ppq += kBlock * clock.bpm / (60.0 * kRate);

        float peak = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < kBlock; ++i)
            {
                const float v = buffer.getReadPointer (c)[i];
                if (! std::isfinite (v)) return -1.0f;
                peak = std::max (peak, std::abs (v));
            }
        return peak;
    }

    // `blocks` blocks with nothing new in them. Returns the highest peak, or -1.
    float run (int blocks)
    {
        juce::MidiBuffer midi;
        float peak = 0.0f;
        for (int b = 0; b < blocks; ++b)
        {
            const float p = block (midi);
            if (p < 0.0f) return -1.0f;
            peak = std::max (peak, p);
        }
        return peak;
    }

    // Plays two notes for a few blocks. Returns what went wrong, or nothing.
    juce::String play()
    {
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        midi.addEvent (juce::MidiMessage::noteOn (1, 31, 1.0f), 7);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 127), 9);
        lastPeak = 0.0f;
        for (int b = 0; b < 8; ++b)
        {
            const float p = block (midi);
            if (p < 0.0f) return "output is not finite (block " + juce::String (b) + ")";
            lastPeak = std::max (lastPeak, p);
            if (b == 5) midi.addEvent (juce::MidiMessage::noteOff (1, 60), 3);
        }
        juce::MidiBuffer off;
        off.addEvent (juce::MidiMessage::noteOff (1, 31), 0);
        if (block (off) < 0.0f) return "output is not finite";

        // the values the host and the panel would read
        for (int i = 0; i < cno::kNumParams; ++i)
            if (! std::isfinite (proc.value (i)) || ! std::isfinite (proc.param (i).getValue()))
                return "parameter " + juce::String (cno::paramInfo (i).id) + " is not finite";
        if (! std::isfinite (proc.uiScale.load())) return "the window scale is not finite";
        if (lastPeak > 8.0f) return "output peak " + juce::String (lastPeak);

        if (! kPendingNonFinite)
        {
            const Patch patch = proc.patch();
            for (int i = 0; i < patch.matrix.count; ++i)
                if (! std::isfinite (patch.matrix.c[i].amount)) return "a modulation amount is not finite";
            for (const auto& shape : patch.lfos.shape)
                for (int i = 0; i < shape.numPoints; ++i)
                    if (! std::isfinite (shape.x[i]) || ! std::isfinite (shape.y[i]) || ! std::isfinite (shape.curve[i]))
                        return "an LFO point is not finite";
        }
        return {};
    }

    CnoidalProcessor proc;
    juce::AudioBuffer<float> buffer;
    Clock clock;
    float lastPeak = 0.0f;
};

juce::var object() { return juce::var (new juce::DynamicObject()); }

juce::String goodJson (Rig& rig, int preset)
{
    if (preset >= 0 && preset < rig.proc.presets.presets().size())
        rig.proc.loadPreset (preset);
    return juce::JSON::toString (rig.proc.stateToVar (true), true);
}

// The text as a session state, then what the plug-in saves from it loaded again, then as a preset.
void feedText (Rig& rig, const juce::String& what, const juce::String& json, bool alsoAsPreset)
{
    const auto failed = [&] (const juce::String& how, const juce::String& problem)
    {
        expect (false, what + " (" + how + "): " + problem + "\n      input: " + json.substring (0, 300));
    };

    rig.proc.setStateInformation (json.toRawUTF8(), (int) json.getNumBytesAsUTF8());
    juce::String problem = rig.play();
    if (problem.isNotEmpty()) { failed ("as session state", problem); rig.proc.reset(); }

    juce::MemoryBlock again;
    rig.proc.getStateInformation (again);
    rig.proc.setStateInformation (again.getData(), (int) again.getSize());
    problem = rig.play();
    if (problem.isNotEmpty()) failed ("saved and loaded again", problem);

    if (alsoAsPreset)
    {
        juce::var parsed;
        if (juce::JSON::parse (json, parsed).wasOk())
        {
            rig.proc.applyState (parsed, true);
            problem = rig.play();
            if (problem.isNotEmpty()) failed ("as preset", problem);
        }
    }
    ++checks;
}

// ---------------------------------------------------------------------------------------------
// A fixed list of hand-made bad states.
void damagedStates()
{
    Rig rig;
    const juce::String base = goodJson (rig, 3);

    const auto withEdit = [&] (const juce::String& what, const std::function<void (juce::var&)>& edit)
    {
        juce::var v;
        juce::JSON::parse (base, v);
        edit (v);
        feedText (rig, what, juce::JSON::toString (v, true), true);
    };
    const auto obj = [] (juce::var& v) { return v.getDynamicObject(); };
    const auto routesToEverything = [&] (const juce::var& amount, bool fromLfos)
    {
        juce::Array<juce::var> mods;
        for (int i = 0; i < cno::kNumParams && mods.size() < 30; ++i)
            if (cno::paramInfo (i).isModulatable())
            {
                juce::var m = object();
                obj (m)->setProperty ("src", fromLfos ? "lfo" + juce::String (1 + i % 4) : juce::String (i % 2 ? "env1" : "velocity"));
                obj (m)->setProperty ("dst", juce::String (cno::paramInfo (i).id));
                obj (m)->setProperty ("amt", amount);
                mods.add (m);
            }
        return mods;
    };

    // numbers given as text: "nan" and "inf" read as numbers when a string is converted
    if (! kPendingNonFinite)
        for (const char* bad : { "nan", "inf", "-inf", "1e999", "-nan" })
        {
            const juce::String b (bad);
            withEdit ("modulation amounts \"" + b + "\"", [&] (juce::var& v) { obj (v)->setProperty ("mod", routesToEverything (b, false)); });
            withEdit ("LFO point heights \"" + b + "\"", [&] (juce::var& v)
            {
                juce::Array<juce::var> lfos;
                for (int l = 0; l < cno::kNumLfos; ++l)
                {
                    juce::Array<juce::var> points;
                    for (double x : { 0.0, 0.5, 1.0 }) { juce::Array<juce::var> p; p.add (x); p.add (b); p.add (b); points.add (p); }
                    lfos.add (points);
                }
                obj (v)->setProperty ("lfo", lfos);
                obj (v)->setProperty ("mod", routesToEverything (1.0, true));
            });
            withEdit ("LFO point positions \"" + b + "\"", [&] (juce::var& v)
            {
                juce::Array<juce::var> lfos;
                for (int l = 0; l < cno::kNumLfos; ++l)
                {
                    juce::Array<juce::var> points;
                    for (int k = 0; k < 4; ++k) { juce::Array<juce::var> p; p.add (b); p.add (0.5 * k); p.add (0.0); points.add (p); }
                    lfos.add (points);
                }
                obj (v)->setProperty ("lfo", lfos);
                obj (v)->setProperty ("mod", routesToEverything (1.0, true));
            });
            withEdit ("every parameter \"" + b + "\"", [&] (juce::var& v)
            {
                auto* params = v["params"].getDynamicObject();
                for (auto& p : params->getProperties()) params->setProperty (p.name, b);
            });
            withEdit ("session numbers \"" + b + "\"", [&] (juce::var& v)
            {
                if (auto* s = v["session"].getDynamicObject()) { s->setProperty ("uiScale", b); s->setProperty ("uiTab", b); s->setProperty ("uiOpenOsc", b); }
            });
        }

    // numbers far out of range
    for (double bad : { 1.0e39, -1.0e39, 1.0e308, -1.0e308, 2147483648.0, -2147483649.0, 1.0e-320 })
    {
        const juce::String name (bad);
        withEdit ("every parameter " + name, [&] (juce::var& v)
        {
            auto* params = v["params"].getDynamicObject();
            for (auto& p : params->getProperties()) params->setProperty (p.name, bad);
        });
        withEdit ("modulation amounts " + name, [&] (juce::var& v) { obj (v)->setProperty ("mod", routesToEverything (bad, false)); });
        withEdit ("format version " + name, [&] (juce::var& v) { obj (v)->setProperty ("cnoidal", bad); });
        withEdit ("session numbers " + name, [&] (juce::var& v)
        {
            if (auto* s = v["session"].getDynamicObject()) { s->setProperty ("uiScale", bad); s->setProperty ("uiTab", bad); s->setProperty ("uiOpenOsc", bad); }
        });
    }

    // wavetables carried inside the patch
    const auto tableCase = [&] (const juce::String& what, const juce::var& frames, const juce::String& data)
    {
        withEdit (what, [&] (juce::var& v)
        {
            juce::var tables = object(), t = object();
            obj (t)->setProperty ("frames", frames);
            obj (t)->setProperty ("data", data);
            obj (tables)->setProperty ("mine", t);
            obj (v)->setProperty ("tables", tables);
            juce::Array<juce::var> oscs;
            for (int o = 0; o < cno::kNumOscs; ++o)
            {
                juce::var e = object();
                obj (e)->setProperty ("table", "user:mine");
                obj (e)->setProperty ("sample", "factory:Felt Piano");
                oscs.add (e);
            }
            obj (v)->setProperty ("osc", oscs);
        });
    };
    juce::MemoryBlock oneFrame ((size_t) cno::Wavetable::kFrameSize * 2, true);
    juce::MemoryBlock loud ((size_t) cno::Wavetable::kFrameSize * 2);
    loud.fillWith (0x80);                                             // every sample far negative: pure DC
    const juce::String okData = juce::Base64::toBase64 (oneFrame.getData(), oneFrame.getSize());
    tableCase ("user table, silent frame", 1, okData);
    tableCase ("user table, DC frame", 1, juce::Base64::toBase64 (loud.getData(), loud.getSize()));
    tableCase ("user table, frames = 2^31-1", 2147483647, okData);
    tableCase ("user table, frames = -5", -5, okData);
    tableCase ("user table, frames = 0", 0, okData);
    tableCase ("user table, frames \"nan\"", "nan", okData);
    tableCase ("user table, data too short", 4, okData);
    tableCase ("user table, data not base64", 1, "!!!! not base64 !!!!");
    tableCase ("user table, data empty", 1, "");

    // references to things that are not there
    for (const char* ref : { "", "factory:", "factory:No Such Table", "user:", "user:missing", "file:", "file:relative/path.wav",
                             "file:/nonexistent/folder/x.wav", "file:/dev/null", "file:/etc/hosts", "file:/", "garbage", "factory:../../x" })
        withEdit (juce::String ("oscillator sources \"") + ref + "\"", [&] (juce::var& v)
        {
            juce::Array<juce::var> oscs;
            for (int o = 0; o < cno::kNumOscs; ++o)
            {
                juce::var e = object();
                obj (e)->setProperty ("table", ref);
                obj (e)->setProperty ("sample", ref);
                oscs.add (e);
            }
            obj (v)->setProperty ("osc", oscs);
            for (int o = 0; o < cno::kNumOscs; ++o)
            {
                v["params"].getDynamicObject()->setProperty (juce::Identifier (cno::paramInfo (cno::oscParam (o, cno::OscP::Type)).id), "Sample");
                v["params"].getDynamicObject()->setProperty (juce::Identifier (cno::paramInfo (cno::oscParam (o, cno::OscP::On)).id), true);
            }
        });

    // wrong shapes
    for (const char* key : { "params", "mod", "lfo", "fx", "osc", "macros", "tables", "session", "name", "cnoidal" })
        for (int kind = 0; kind < 6; ++kind)
            withEdit (juce::String ("\"") + key + "\" replaced, kind " + juce::String (kind), [&] (juce::var& v)
            {
                juce::var r;
                switch (kind)
                {
                    case 0:  r = juce::var(); break;
                    case 1:  r = 12345; break;
                    case 2:  r = "text"; break;
                    case 3:  r = juce::Array<juce::var>(); break;
                    case 4:  r = object(); break;
                    default:
                    {
                        juce::Array<juce::var> a;
                        for (int i = 0; i < 5000; ++i) a.add (juce::var (juce::Array<juce::var> { juce::var ("x"), juce::var (i), juce::var() }));
                        r = a;
                        break;
                    }
                }
                obj (v)->setProperty (key, r);
            });

    withEdit ("5000 modulation routes", [&] (juce::var& v)
    {
        juce::Array<juce::var> mods;
        for (int i = 0; i < 5000; ++i)
        {
            juce::var m = object();
            obj (m)->setProperty ("src", juce::String (cno::modSourceId (1 + i % (cno::ModSrc::Count - 1))));
            obj (m)->setProperty ("dst", juce::String (cno::paramInfo (i % cno::kNumParams).id));
            obj (m)->setProperty ("amt", (i % 3) - 1.0);
            obj (m)->setProperty ("via", juce::String (cno::modSourceId (i % cno::ModSrc::Count)));
            mods.add (m);
        }
        obj (v)->setProperty ("mod", mods);
    });
    withEdit ("LFOs with 5000 points", [&] (juce::var& v)
    {
        juce::Array<juce::var> lfos;
        for (int l = 0; l < 9; ++l)
        {
            juce::Array<juce::var> points;
            for (int k = 0; k < 5000; ++k) { juce::Array<juce::var> p; p.add (k / 5000.0); p.add ((k % 2) * 1.0); p.add ((k % 3) - 1.0); points.add (p); }
            lfos.add (points);
        }
        obj (v)->setProperty ("lfo", lfos);
    });
    withEdit ("LFO points all at x = 1", [&] (juce::var& v)
    {
        juce::Array<juce::var> lfos;
        for (int l = 0; l < cno::kNumLfos; ++l)
        {
            juce::Array<juce::var> points;
            for (int k = 0; k < 6; ++k) { juce::Array<juce::var> p; p.add (1.0); p.add ((k % 2) * 1.0); p.add (0.0); points.add (p); }
            lfos.add (points);
        }
        obj (v)->setProperty ("lfo", lfos);
    });
    withEdit ("names 200,000 characters long", [&] (juce::var& v)
    {
        const juce::String big = juce::String::repeatedString ("A/../", 40000);
        for (const char* key : { "name", "author", "category", "notes" }) obj (v)->setProperty (key, big);
        juce::Array<juce::var> macros;
        for (int i = 0; i < 9; ++i) macros.add (big);
        obj (v)->setProperty ("macros", macros);
    });

    // not JSON at all, or not ours
    for (const char* text : { "", " ", "{", "[]", "null", "42", "\"x\"", "{\"cnoidal\":1}", "{\"soliton\":1}", "{\"cnoidal\":2}", "{\"cnoidal\":\"nan\"}",
                              "{\"cnoidal\":1,\"params\":{\"master.volume\":{\"a\":[1,2,3]}}}" })
        feedText (rig, juce::String ("raw text ") + juce::String (text).quoted(), text, true);

    if (! kPendingDeepJson)
    {
        feedText (rig, "100,000 nested lists", juce::String::repeatedString ("[", 100000), false);
        feedText (rig, "100,000 nested objects", juce::String::repeatedString ("{\"a\":", 100000), false);
    }
}

// ---------------------------------------------------------------------------------------------
void collect (juce::var& v, std::vector<juce::var*>& out)
{
    out.push_back (&v);
    if (auto* a = v.getArray())
        for (auto& e : *a) collect (e, out);
    else if (auto* o = v.getDynamicObject())
        for (auto& p : o->getProperties()) collect (const_cast<juce::var&> (p.value), out);
}

juce::var nasty (Random& rnd)
{
    switch (rnd.below (kPendingNonFinite ? 18 : 22))
    {
        case 0:  return 1.0e39;
        case 1:  return -1.0e39;
        case 2:  return 1.0e308;
        case 3:  return 2147483648.0;
        case 4:  return -1;
        case 5:  return 0;
        case 6:  return juce::var();
        case 7:  return true;
        case 8:  return juce::String::repeatedString ("x", 1 + rnd.below (5000));
        case 9:  return "";
        case 10: return juce::Array<juce::var>();
        case 11: return object();
        case 12: return "file:/nonexistent/a.wav";
        case 13: return "user:nothing";
        case 14: return (juce::int64) 9007199254740993LL;
        case 15: return 1.0e-320;
        case 16: return "Sample";
        case 17: return (double) rnd.uni() * 2000.0 - 1000.0;
        case 18: return "nan";
        case 19: return "inf";
        case 20: return "-inf";
        default: return "1e999";
    }
}

// Good states with a few values, lists or whole branches replaced at random.
void randomStates (int count, uint32_t seed)
{
    Rig rig;
    Random rnd (seed);
    const int numPresets = rig.proc.presets.presets().size();
    std::vector<juce::String> bases;
    for (int i = 0; i < 12; ++i) bases.push_back (goodJson (rig, rnd.below (std::max (1, numPresets))));

    const int before = failures;
    for (int n = 0; n < count && failures - before < 20; ++n)
    {
        const uint32_t caseSeed = rnd.s;
        juce::var v;
        juce::JSON::parse (bases[(size_t) rnd.below ((int) bases.size())], v);
        const int edits = 1 + rnd.below (rnd.chance (0.2f) ? 60 : 6);
        for (int e = 0; e < edits; ++e)
        {
            std::vector<juce::var*> nodes;                      // found afresh each time: replacing a container frees its children
            collect (v, nodes);
            if (nodes.size() < 2) break;
            *nodes[(size_t) (1 + rnd.below ((int) nodes.size() - 1))] = nasty (rnd);
        }
        feedText (rig, "damaged state, seed 0x" + juce::String::toHexString ((int) caseSeed), juce::JSON::toString (v, true), rnd.chance (0.5f));
    }
}

// The binary (compressed) state a host stores, cut short, with bits flipped, or as noise.
void randomBytes (int count, uint32_t seed)
{
    Rig rig;
    Random rnd (seed);
    rig.proc.loadPreset (5);
    juce::MemoryBlock good;
    rig.proc.getStateInformation (good);

    for (int n = 0; n < count; ++n)
    {
        juce::MemoryBlock bad (good);
        auto* bytes = static_cast<juce::uint8*> (bad.getData());
        size_t size = bad.getSize();
        switch (rnd.below (5))
        {
            case 0:  size = (size_t) rnd.below ((int) size); break;                                              // cut short
            case 1:  for (int k = 0; k < 1 + rnd.below (20); ++k) bytes[rnd.below ((int) size)] ^= (juce::uint8) (1u << rnd.below (8)); break;
            case 2:  for (size_t i = 8; i < size; ++i) bytes[i] = (juce::uint8) rnd.u32(); break;               // right header, noise after it
            case 3:  for (int k = 0; k < 40; ++k) bytes[8 + rnd.below ((int) size - 8)] = (juce::uint8) rnd.u32(); break;
            default: for (size_t i = 0; i < size; ++i) bytes[i] = (juce::uint8) rnd.u32(); break;
        }
        rig.proc.setStateInformation (bytes, (int) size);
        const juce::String problem = rig.play();
        expect (problem.isEmpty(), "damaged binary state " + juce::String (n) + " (seed 0x" + juce::String::toHexString ((int) seed) + "): " + problem);
    }
}

// ---------------------------------------------------------------------------------------------
// One route at a time with the amount given as the text "nan", to every destination: the route
// must not arrive as a number that is not one, and the sound must still be there.
void nonFiniteRoutes()
{
    Rig rig;
    const juce::String base = goodJson (rig, -1);
    expect (rig.play().isEmpty() && rig.lastPeak > 1.0e-3f, "the sound used to test routes is audible");
    const float reference = rig.lastPeak;

    int reported = 0;
    for (int i = 0; i < cno::kNumParams && reported < 10; ++i)
    {
        const auto& info = cno::paramInfo (i);
        if (! info.isModulatable()) continue;

        juce::var v;
        juce::JSON::parse (base, v);
        juce::Array<juce::var> mods;
        juce::var m = object();
        m.getDynamicObject()->setProperty ("src", "velocity");
        m.getDynamicObject()->setProperty ("dst", juce::String (info.id));
        m.getDynamicObject()->setProperty ("amt", "nan");
        mods.add (m);
        v.getDynamicObject()->setProperty ("mod", mods);

        const juce::String json = juce::JSON::toString (v, true);
        rig.proc.setStateInformation (json.toRawUTF8(), (int) json.getNumBytesAsUTF8());
        const juce::String problem = rig.play();
        ++checks;
        if (problem.isNotEmpty() || rig.lastPeak < 0.25f * reference)
        {
            ++failures; ++reported;
            std::cout << "FAIL  a route to " << info.id << " with the amount \"nan\": "
                      << (problem.isNotEmpty() ? problem : "the sound is gone (peak " + juce::String (rig.lastPeak) + ")") << std::endl;
            rig.proc.reset();
        }
    }
}

// What the value box on a control does with the text "nan" (Source/UI/Widgets.cpp), and what a
// host could do by handing the parameter such a value directly.
void typedNotANumber()
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (int id : { (int) cno::pid::MasterVolume, cno::oscParam (0, cno::OscP::Level), cno::filterParam (0, cno::FltP::Cutoff), (int) cno::pid::AmpLevel })
    {
        Rig rig;
        const auto& info = cno::paramInfo (id);
        juce::ParameterAttachment attachment (rig.proc.param (id), [] (float) {});
        expect (rig.play().isEmpty() && rig.lastPeak > 1.0e-3f, juce::String (info.id) + ": the Init sound is audible");
        const float before = rig.lastPeak;

        float typed = rig.proc.value (id);
        expect (! info.parse ("nan", typed), juce::String (info.id) + ": the text \"nan\" is refused");

        attachment.setValueAsCompleteGesture (nan);                             // a host, or a control that did not refuse
        expect (std::isfinite (rig.proc.value (id)), juce::String (info.id) + ": the parameter never holds a value that is not a number");
        const juce::String during = rig.play();

        attachment.setValueAsCompleteGesture (info.def);                        // a real number again
        rig.play();
        const juce::String after = rig.play();
        expect (during.isEmpty() && after.isEmpty() && rig.lastPeak > 0.3f * before,
                juce::String (info.id) + ": the sound is back once a real value follows one that was not a number (peak "
                    + juce::String (rig.lastPeak) + " against " + juce::String (before) + ")");
    }
}

// The host's own clock handing over a position or tempo that is not a number, arpeggiator on.
void nonFiniteTransport()
{
    const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    struct Broken { double ppq, bpm; const char* what; };
    for (const Broken c : { Broken { nan, 120.0, "position NaN" }, Broken { inf, 120.0, "position infinite" },
                            Broken { 8.0, nan, "tempo NaN" }, Broken { 8.0, inf, "tempo infinite" } })
    {
        deadline (30);
        Rig rig;
        rig.proc.setPlayHead (&rig.clock);
        rig.proc.setValue (cno::pid::ArpOn, 1.0f);
        rig.clock.playing = true;

        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        float good = rig.block (midi);
        good = std::max (good, rig.run (60));

        const double ppq = rig.clock.ppq;
        rig.clock.ppq = c.ppq;
        rig.clock.bpm = c.bpm;
        const float during = rig.run (20);                                      // a frozen callback never gets past this line

        rig.clock.ppq = ppq;
        rig.clock.bpm = 120.0;
        const float after = rig.run (60);
        expect (good > 1.0e-3f && during >= 0.0f && after > 0.3f * good,
                juce::String ("the arpeggio survives a host clock with the ") + c.what + " (peaks " + juce::String (good) + ", " + juce::String (during) + ", " + juce::String (after) + ")");
        rig.proc.setPlayHead (nullptr);
        deadline (0);
    }
}

// ---------------------------------------------------------------------------------------------
void writeWav (const juce::File& f, juce::uint32 rate, juce::uint16 channels, juce::uint16 bits, juce::uint32 dataLength, int realBytes)
{
    juce::MemoryOutputStream out;
    const juce::uint16 frame = (juce::uint16) (channels * bits / 8);
    out.write ("RIFF", 4); out.writeInt ((int) (36 + dataLength)); out.write ("WAVE", 4);
    out.write ("fmt ", 4); out.writeInt (16); out.writeShort (1); out.writeShort ((short) channels);
    out.writeInt ((int) rate); out.writeInt ((int) (rate * frame)); out.writeShort ((short) frame); out.writeShort ((short) bits);
    out.write ("data", 4); out.writeInt ((int) dataLength);
    for (int i = 0; i < realBytes; ++i) out.writeByte ((char) (i * 37));
    f.replaceWithData (out.getData(), out.getDataSize());
}

// WAV files whose headers claim far more audio than the file holds, or an impossible sample rate.
// None may make the synth reserve memory for audio that is not there.
void lyingWavHeaders()
{
    const juce::File folder = Library::userRoot().getChildFile ("Lying headers");
    folder.createDirectory();
    struct Wav { const char* name; juce::uint32 rate; juce::uint16 channels, bits; juce::uint32 length; int real; bool mustLoad; };
    const Wav cases[] = {
        { "honest.wav",                  48000u,      1, 16, 2000u,       2000, true },
        { "claims 2 GB at 48 kHz.wav",   48000u,      1, 8,  0x7fffffffu, 64,   false },
        { "claims 3 GB at 48 kHz.wav",   48000u,      1, 8,  0xc0000000u, 64,   false },
        { "rate 1 Hz.wav",               1u,          1, 16, 2000u,       2000, false },
        { "rate max, small.wav",         0xffffffffu, 1, 8,  4000u,       4000, false },
        { "rate max, claims 300 MB.wav", 0xffffffffu, 1, 8,  300000000u,  64,   false },
        { "rate max, claims 2 GB.wav",   0xffffffffu, 1, 8,  0x7fffffffu, 64,   false },
        { "rate max, claims 4 GB.wav",   0xffffffffu, 1, 8,  0xffffffffu, 64,   false },
    };
    for (const auto& c : cases)
    {
        const juce::File f = folder.getChildFile (c.name);
        writeWav (f, c.rate, c.channels, c.bits, c.length, c.real);

        juce::String error;
        const double start = juce::Time::getMillisecondCounterHiRes();
        const auto sample = Library::instance().sampleFromFile (f, error);
        const double ms = juce::Time::getMillisecondCounterHiRes() - start;

        const juce::int64 canHold = f.getSize() / juce::jmax (1, c.channels * c.bits / 8);
        const juce::String loaded = sample != nullptr ? juce::String (sample->numFrames) + " frames at " + juce::String (sample->sampleRate) + " Hz"
                                                      : "refused (" + error + ")";
        if (c.mustLoad)
            expect (sample != nullptr && sample->numFrames == c.real / (c.channels * c.bits / 8), juce::String (c.name) + " loads whole: " + loaded);
        else
            expect (sample == nullptr || ((juce::int64) sample->numFrames <= canHold && sample->sampleRate >= 1000.0 && sample->sampleRate <= 768000.0),
                    juce::String (c.name) + " is refused, or loads no more than the file holds: " + loaded);
        expect (ms < 2000.0, juce::String (c.name) + " is dealt with quickly (" + juce::String (ms, 0) + " ms)");
    }
}

// ---------------------------------------------------------------------------------------------
// A process file left behind whose number now belongs to some other program: STOP must leave that
// program alone, and the model must not be shown as "loading".
void stalePidFile()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    const juce::File folder = Library::userRoot().getChildFile ("Stale process file");
    folder.createDirectory();

    pid_t bystander = 0;
    char program[] = "/bin/sleep", seconds[] = "300";
    char* arguments[] = { program, seconds, nullptr };
    if (posix_spawn (&bystander, program, nullptr, nullptr, arguments, environ) != 0 || bystander <= 1)
    {
        expect (false, "a bystander process could be started for the test");
        return;
    }

    assist::ModelServer::Config config;
    config.program = folder.getChildFile ("llama-server");
    config.program.replaceWithText ("not a program");
    config.model = folder.getChildFile ("model.gguf");
    config.model.replaceWithText ("not a model");
    config.pidFile = folder.getChildFile ("server.pid");
    config.logFile = folder.getChildFile ("server.log");
    config.port = 47641;                                                        // nothing listens here
    config.pidFile.replaceWithText (juce::String ((int) bystander) + "\n");

    assist::ModelServer server (config);
    const auto status = server.check();
    expect (status.state != assist::ModelServer::State::loading && ! status.canStop,
            "a process file naming another program is not taken for the model (state " + juce::String ((int) status.state) + ")");
    server.stop();

    juce::Thread::sleep (300);
    int result = 0;
    const bool alive = ::waitpid (bystander, &result, WNOHANG) == 0;
    expect (alive, "STOP leaves a program alone that is not the model");
    if (alive)
    {
        ::kill (bystander, SIGKILL);
        ::waitpid (bystander, &result, 0);
    }
   #endif
}

// A session saved with the window at some size opens at that size (or at the largest that fits
// the screen), and opening it does not change what was saved. The editor is made but never put
// on the desktop, so nothing shows.
void editorOpensAtSavedSize()
{
    float fits = 2.0f;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        fits = juce::jmax (0.7f, juce::jmin ((float) display->userBounds.getWidth() / (float) kEditorWidth,
                                             (float) display->userBounds.getHeight() / (float) kEditorHeight));

    for (float saved : { 0.7f, 1.0f, 1.25f, 2.0f })
    {
        Rig rig;
        rig.proc.uiScale.store (saved);
        std::unique_ptr<juce::AudioProcessorEditor> editor (rig.proc.createEditor());
        const float wanted = juce::jmin (saved, fits);
        expect (editor != nullptr && std::abs (editor->getWidth() - juce::roundToInt ((float) kEditorWidth * wanted)) <= 2,
                "a window saved at " + juce::String (saved, 2) + "x opens at " + juce::String (wanted, 2) + "x (it is "
                    + juce::String (editor != nullptr ? editor->getWidth() : 0) + " wide)");
        expect (std::abs (rig.proc.uiScale.load() - saved) < 0.005f,
                "opening the window leaves the saved size of " + juce::String (saved, 2) + "x alone (now " + juce::String (rig.proc.uiScale.load(), 2) + "x)");
    }
}

// Bypass that begins while a long reverb is ringing: when the bypass ends, the old tail is gone.
void bypassClearsTails()
{
    Rig rig;
    rig.proc.setValue (cno::pid::ReverbOn, 1.0f);
    rig.proc.setValue (cno::pid::ReverbMix, cno::paramInfo (cno::pid::ReverbMix).max);
    rig.proc.setValue (cno::pid::ReverbDecay, cno::paramInfo (cno::pid::ReverbDecay).max);

    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
    float playing = rig.block (midi);
    playing = std::max (playing, rig.run (50));

    for (int b = 0; b < 20; ++b)
    {
        rig.buffer.clear();
        rig.proc.processBlockBypassed (rig.buffer, midi);
    }
    const float back = rig.run (47);                                            // the first half second after the bypass
    expect (playing > 1.0e-3f && back >= 0.0f && back < 3.0e-3f, "after a bypass that began mid-note the old reverb tail is gone (peak " + juce::String (back) + ")");
}

// =============================================================================================
// A case whose `pending` names a step is a fault that is known and not fixed yet: it is listed and
// not run. The commit that fixes the fault clears the field, and the case runs from then on.
struct Case
{
    const char* name;
    void (*run)();
    const char* pending;
};

const Case cases[] = {
    { "damaged-states",        damagedStates,          nullptr },
    { "non-finite-routes",     nonFiniteRoutes,        "step 1.2 of the audit fix plan" },
    { "typed-not-a-number",    typedNotANumber,        "step 1.2 of the audit fix plan" },
    { "non-finite-transport",  nonFiniteTransport,     "step 1.2 of the audit fix plan" },
    { "stale-pid-file",        stalePidFile,           "step 1.5 of the audit fix plan" },
    { "editor-saved-size",     editorOpensAtSavedSize, "step 1.6 of the audit fix plan" },
    { "lying-wav-headers",     lyingWavHeaders,        "step 1.7 of the audit fix plan" },
    { "bypass-clears-tails",   bypassClearsTails,      "step 1.9 of the audit fix plan" },
};
} // namespace

int processorTests (const juce::StringArray& args)
{
    const bool longRun = args.contains ("--long");
    const int seedAt = args.indexOf ("--seed"), onlyAt = args.indexOf ("--only");
    const uint32_t seed = seedAt >= 0 ? (uint32_t) args[seedAt + 1].getHexValue64() : 0x5EEDu;
    const juce::String only = onlyAt >= 0 ? args[onlyAt + 1] : juce::String();

    if (only.isEmpty())
    {
        const int states = longRun ? 5000 : 150, binary = longRun ? 2000 : 150;
        randomStates (states, seed);
        randomBytes (binary, seed ^ 0x9E3779B9u);
        std::cout << states << " damaged states and " << binary << " damaged binary states" << std::endl;
    }

    int pending = 0;
    bool found = only.isEmpty();
    for (const auto& c : cases)
    {
        if (only.isNotEmpty() && only != c.name) continue;
        found = true;
        if (c.pending != nullptr && only.isEmpty())
        {
            ++pending;
            std::cout << "PENDING  " << c.name << " (a known fault, fixed in " << c.pending << ")" << std::endl;
            continue;
        }
        std::cout << c.name << std::endl;
        c.run();
    }
    if (! found)
    {
        std::cout << "no case called " << only << std::endl;
        return 2;
    }

    std::cout << checks << " checks, " << failures << " failed, " << pending << " cases pending" << std::endl;
    return failures == 0 ? 0 : 1;
}

} // namespace cnoidal
