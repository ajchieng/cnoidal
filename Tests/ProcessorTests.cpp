// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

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
#include "Assist/Session.h"
#include "Assist/SoundSpec.h"
#include "Engine/Scala.h"
#include "Engine/WavetableFactory.h"
#include "Plugin/Controllers.h"
#include "Plugin/FactoryBank.h"
#include "Plugin/Library.h"
#include "Plugin/PluginProcessor.h"
#include "Plugin/SafeJson.h"
#include "Plugin/Settings.h"
#include "UI/Displays.h"
#include "UI/Theme.h"
#include "TestTime.h"

#include <clocale>
#include <cstring>
#include <functional>
#include <thread>
#include <iostream>

#if JUCE_MAC || JUCE_LINUX || JUCE_BSD
 #include <fcntl.h>
 #include <signal.h>
 #include <sys/file.h>
 #include <sys/resource.h>
 #include <spawn.h>
 #include <sys/stat.h>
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
constexpr bool kPendingNonFinite = false;       // (fixed in step 1.2 of the audit fix plan: numbers that are not numbers)
constexpr bool kPendingDeepJson  = false;       // (fixed in step 1.8: deeply nested or huge JSON)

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

// A folder of this run's own, for files a case writes outside the user folder. A fixed name
// straight in the temporary folder is shared by every copy of this program running at the same
// time (ctest in another build folder or another checkout), and they overwrite or delete each
// other's files: a thread-sanitizer run failed "the same file again is the same sample" that way
// while other suites were running. Removed when the run ends.
const juce::File& runTemp()
{
    static const juce::File dir = []
    {
        juce::String name = "cnoidal-processor-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64());
       #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
        name << "-" << (int) getpid();
       #endif
        const juce::File d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
        d.createDirectory();
        return d;
    }();
    return dir;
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
            for (const auto& pattern : patch.lfos.seq)
                for (int i = 0; i < cno::kMaxSeqSteps; ++i)
                    if (! std::isfinite (pattern.value[i]) || ! std::isfinite (pattern.chance[i]))
                        return "a sequencer step is not finite";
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
// The effects rack: read from sounds saved before it existed, saved and read again, and changed
// as one undo step that switches effects on and off as they come and go.
void effectsRack()
{
    namespace Fx = cno::Fx;
    const auto ids = [] (const cno::FxRack& r)
    {
        juce::StringArray a;
        for (int i = 0; i < r.count; ++i) a.add (cno::fxId (r.slot[i]));
        return a.joinIntoString (",");
    };
    const auto read = [] (const juce::String& json, Patch& patch, cno::ParamValues& values)
    {
        juce::String error;
        return Patch::fromVar (juce::JSON::parse (json), patch, values.v, error);
    };

    Patch patch;
    cno::ParamValues values;

    // from before the rack: what is on, then what was set, then a new sound's rack, in the saved order
    expect (read (R"({"cnoidal": 1, "params": {"hyper_on": true, "delay_on": true, "flanger_mix": 0.9},
                      "fx": ["reverb", "delay", "hyper", "flanger", "multiband", "distortion", "filter", "chorus", "phaser", "eq", "compressor"]})",
                  patch, values)
                && ids (patch.fxRack) == "reverb,delay,hyper,flanger,distortion,filter,chorus,phaser",
            "an old sound's rack holds what is on and what was set, in its order: " + ids (patch.fxRack));
    {
        const juce::var written = patch.toVar (values.v);
        juce::StringArray order;
        for (const auto& f : *written["fx"].getArray()) order.add (f.toString());
        expect (order.joinIntoString (",") == "reverb,delay,hyper,flanger,multiband,distortion,filter,chorus,phaser,eq,compressor",
                "and it is saved again in the order it came with, for older builds: " + order.joinIntoString (","));
    }

    // nine effects on: eight fit
    expect (read (R"({"cnoidal": 1, "params": {"dist_on": true, "fxf_on": true, "hyper_on": true, "chorus_on": true, "flanger_on": true,
                      "phaser_on": true, "delay_on": true, "reverb_on": true, "eq_on": true}})", patch, values)
                && patch.fxRack.isValid() && patch.fxRack.count == cno::kRackSlots && ! patch.fxRack.contains (Fx::Eq),
            "an old sound with nine effects on keeps the first eight: " + ids (patch.fxRack));

    // the rack itself: unknown, repeated and surplus effects are left out
    expect (read (R"({"cnoidal": 1, "rack": ["eq", "warp-drive", "eq", "delay", "reverb", "chorus", "phaser", "flanger", "hyper", "filter", "distortion", "multiband"]})",
                  patch, values)
                && ids (patch.fxRack) == "eq,delay,reverb,chorus,phaser,flanger,hyper,filter",
            "a saved rack is read as saved, without unknown, repeated or surplus effects: " + ids (patch.fxRack));
    expect (read (R"({"cnoidal": 1, "rack": ["eq"], "params": {"delay_on": true}})", patch, values) && ids (patch.fxRack) == "delay,eq",
            "an effect that is on joins a saved rack that lacks it, where the usual order puts it: " + ids (patch.fxRack));
    expect (read (R"({"cnoidal": 1, "rack": []})", patch, values) && patch.fxRack.count == 0, "an empty rack stays empty");
    {
        Patch back;
        cno::ParamValues backValues;
        read (R"({"cnoidal": 1, "rack": ["multiband", "reverb"], "params": {"reverb_on": true}})", patch, values);
        juce::String error;
        expect (Patch::fromVar (patch.toVar (values.v), back, backValues.v, error) && back.fxRack == patch.fxRack && back.sameAs (patch),
                "a rack comes back from a save as it was: " + ids (back.fxRack));
    }

    // in the plug-in: swapping is one step that also switches the two effects, and undo takes it all back
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const auto before = rig.proc.patch().fxRack;
    rig.proc.endUndoGroup();
    cno::FxRack swapped = before;
    swapped.slot[before.indexOf (Fx::Distortion)] = Fx::Hyper;
    rig.proc.setValue (cno::pid::DistOn, 1.0f);
    rig.proc.endUndoGroup();
    rig.proc.setFxRack (swapped, "Swap Distortion for Hyper");
    expect (rig.proc.patch().fxRack == swapped && rig.proc.value (cno::pid::DistOn) < 0.5f && rig.proc.value (cno::pid::HyperOn) > 0.5f,
            "a swap puts the new effect in, switched on, and the old one out, switched off");
    expect (rig.proc.undoName() == "Swap Distortion for Hyper" && rig.proc.undo()
                && rig.proc.patch().fxRack == before && rig.proc.value (cno::pid::DistOn) > 0.5f && rig.proc.value (cno::pid::HyperOn) < 0.5f,
            "undo takes the swap back whole: the rack and both switches");
    expect (rig.proc.redo() && rig.proc.patch().fxRack == swapped && rig.proc.value (cno::pid::HyperOn) > 0.5f, "and redo puts it back");

    cno::FxRack moved = swapped;
    std::swap (moved.slot[0], moved.slot[1]);
    const float hyperWas = rig.proc.value (cno::pid::HyperOn), filterWas = rig.proc.value (cno::pid::FxfOn);
    rig.proc.setFxRack (moved, "Move Filter");
    expect (rig.proc.patch().fxRack == moved && juce::exactlyEqual (rig.proc.value (cno::pid::HyperOn), hyperWas)
                && juce::exactlyEqual (rig.proc.value (cno::pid::FxfOn), filterWas),
            "moving an effect switches nothing");

    cno::FxRack tooBig = moved;
    tooBig.count = cno::kRackSlots + 1;
    rig.proc.setFxRack (tooBig);
    expect (rig.proc.patch().fxRack == moved, "a rack of more than eight is refused");

    juce::MemoryBlock saved;
    rig.proc.getStateInformation (saved);
    Rig other;
    other.proc.setStateInformation (saved.getData(), (int) saved.getSize());
    expect (other.proc.patch().fxRack == moved, "a project saved with a rack opens with it: " + ids (other.proc.patch().fxRack));
    expect (rig.play().isEmpty(), "and plays");

    // an effect moved ahead of others: builds before the rack (1.2) play the effects that are on in
    // the order "fx" gives, so there the rack's effects come in the rack's order
    {
        cno::FxRack ahead = moved;
        int lastOld = -1;
        for (int i = 0; i < ahead.count; ++i)
            if (ahead.slot[i] < cno::kFxLegacy) lastOld = i;
        if (lastOld > 0)
            std::rotate (ahead.slot, ahead.slot + lastOld, ahead.slot + lastOld + 1);  // (to the front)
        rig.proc.setFxRack (ahead, "Move Effect");
        const juce::var saved12 = rig.proc.stateToVar (true);
        juce::StringArray fx, members, inFx;
        if (auto* list = saved12["fx"].getArray())
            for (const auto& f : *list) fx.add (f.toString());
        for (int i = 0; i < ahead.count; ++i)
            if (ahead.slot[i] < cno::kFxLegacy) members.add (cno::fxId (ahead.slot[i]));
        for (const auto& f : fx)
            if (members.contains (f)) inFx.add (f);
        juce::StringArray once (fx);
        once.removeDuplicates (false);
        expect (lastOld > 0 && rig.proc.patch().fxRack == ahead && fx.size() == cno::kFxLegacy && once.size() == fx.size() && inFx == members,
                "an effect moved is saved for builds before the rack in its new place: rack " + ids (ahead) + ", for them " + fx.joinIntoString (","));
    }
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
            withEdit ("sequencer steps \"" + b + "\"", [&] (juce::var& v)
            {
                juce::Array<juce::var> seqs;
                for (int q = 0; q < cno::kNumSeqs; ++q)
                {
                    juce::Array<juce::var> values, chances, slides;
                    for (int i = 0; i < 8; ++i) { values.add (b); chances.add (b); }
                    slides.add (b);
                    juce::var entry = object();
                    obj (entry)->setProperty ("v", values);
                    obj (entry)->setProperty ("c", chances);
                    obj (entry)->setProperty ("s", slides);
                    seqs.add (entry);
                }
                obj (v)->setProperty ("seq", seqs);
                juce::Array<juce::var> mods;
                for (int i = 0; i < cno::kNumParams && mods.size() < 30; ++i)
                    if (cno::paramInfo (i).isModulatable())
                    {
                        juce::var m = object();
                        obj (m)->setProperty ("src", i % 2 ? "seq1" : "seq2");
                        obj (m)->setProperty ("dst", juce::String (cno::paramInfo (i).id));
                        obj (m)->setProperty ("amt", 1.0);
                        mods.add (m);
                    }
                obj (v)->setProperty ("mod", mods);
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

// A step pattern handed to the processor with values out of range or not numbers is held to what
// a saved one may hold, as one read from a file is.
void patternsHeldInRange()
{
    Rig rig;
    cno::SeqPattern pattern = cno::SeqPattern::blank();
    pattern.value[0] = std::numeric_limits<float>::quiet_NaN();
    pattern.value[1] = 7.0f;
    pattern.chance[2] = -3.0f;
    pattern.chance[3] = std::numeric_limits<float>::infinity();
    rig.proc.setSeqPattern (0, pattern);
    const auto& kept = rig.proc.patch().lfos.seq[0];
    expect (kept.value[0] == 0.0f && kept.value[1] == 1.0f && kept.chance[2] == 0.0f && kept.chance[3] == 1.0f,
            "a step pattern with values that are not numbers or out of range is held to what a saved one may hold");
}

void writeWav (const juce::File& f, juce::uint32 rate, juce::uint16 channels, juce::uint16 bits, juce::uint32 dataLength, int realBytes);

// A sound file far longer than what is used of it: what is kept in the samples folder is what is
// used (the first 90 seconds), not a copy of the whole file. The same file again is the same sample.
void bigSampleKeptInPart()
{
    Rig rig;
    const juce::File source = runTemp().getChildFile ("Long Take.wav");
    const juce::int64 rate = 48000, seconds = 175;
    writeWav (source, (juce::uint32) rate, 2, 16, (juce::uint32) (rate * seconds * 4), (int) (rate * seconds * 4));
    expect (source.getSize() > Library::kMaxCopyBytes, "(a file bigger than is copied whole)");

    deadline (60);
    const double start = juce::Time::getMillisecondCounterHiRes();
    const juce::String error = rig.proc.importSample (0, source);
    const double ms = juce::Time::getMillisecondCounterHiRes() - start;
    deadline (0);
    juce::String why;
    const juce::File kept = Library::sampleFile (rig.proc.patch().osc[0].sample, why);
    expect (error.isEmpty() && kept.getFileName() == "Long Take.wav" && kept.isAChildOf (Library::sampleDir()),
            "a long file is kept in the samples folder under its own name (" + error + why + ")");
    expect (kept.getSize() < source.getSize(), "as only the part that is used (" + juce::String (kept.getSize() >> 20) + " MB of "
                                                + juce::String (source.getSize() >> 20) + " MB, in " + juce::String (ms, 0) + " ms)");
    juce::String readError;
    const auto back = Library::instance().sampleFromFile (kept, readError);
    expect (back != nullptr && back->numFrames == (int) (Library::kMaxSampleSeconds * (double) rate) && back->numChannels == 2,
            "which is the first 90 seconds, in stereo");

    expect (rig.proc.importSample (1, source).isEmpty() && rig.proc.patch().osc[1].sample == rig.proc.patch().osc[0].sample
             && ! Library::sampleDir().getChildFile ("Long Take 2.wav").exists(), "the same file again is the same sample, not a second copy");
    source.deleteFile();
    kept.deleteFile();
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
        // (a frame larger than JUCE's reader takes at a time: the read used never to return)
        { "claims 3000 channels.wav",    48000u,      3000, 16, 12000u,   12000, false },
        { "claims 65 channels.wav",      48000u,      65, 16, 2600u,      2600, false },
    };
    for (const auto& c : cases)
    {
        const juce::File f = folder.getChildFile (c.name);
        writeWav (f, c.rate, c.channels, c.bits, c.length, c.real);

        juce::String error;
        deadline (30);
        const double start = juce::Time::getMillisecondCounterHiRes();
        const auto sample = Library::instance().sampleFromFile (f, error);
        const double ms = juce::Time::getMillisecondCounterHiRes() - start;
        if (c.channels > 64)
        {
            juce::String tableError;
            expect (sample == nullptr && Library::instance().tableFromFile (f, tableError) == nullptr && tableError.isNotEmpty(),
                    juce::String (c.name) + " is refused as a sample and as a wavetable");
        }
        deadline (0);

        const juce::int64 canHold = f.getSize() / juce::jmax (1, c.channels * c.bits / 8);
        const juce::String loaded = sample != nullptr ? juce::String (sample->numFrames) + " frames at " + juce::String (sample->sampleRate) + " Hz"
                                                      : "refused (" + error + ")";
        if (c.mustLoad)
            expect (sample != nullptr && sample->numFrames == c.real / (c.channels * c.bits / 8), juce::String (c.name) + " loads whole: " + loaded);
        else
            expect (sample == nullptr || ((juce::int64) sample->numFrames <= canHold && sample->sampleRate >= 1000.0 && sample->sampleRate <= 768000.0),
                    juce::String (c.name) + " is refused, or loads no more than the file holds: " + loaded);
        expect (ms < test::timeLimit (2000.0), juce::String (c.name) + " is dealt with quickly (" + juce::String (ms, 0) + " ms)");
    }

    // A depth JUCE's WAV reader does not turn into numbers (12 and 20 bits are seen in the wild):
    // up to JUCE 8.0.13 it reported success and left whatever was in memory, which played as noise.
    // Now JUCE's reader refuses such a file, and where the system has a reader of its own (Core
    // Audio on macOS) that one may read it instead. Either way it is refused with a reason, or read
    // as what the file holds: the same audio from two copies of the file, which memory left as it
    // was would not give.
    for (const int bits : { 12, 20 })
    {
        const juce::File f = folder.getChildFile (juce::String (bits) + "-bit.wav"), copy = folder.getChildFile (juce::String (bits) + "-bit copy.wav");
        writeWav (f, 48000u, 1, (juce::uint16) bits, 6000u, 6000);
        f.copyFileTo (copy);
        juce::String error, copyError, tableError;
        const auto sample = Library::instance().sampleFromFile (f, error);
        const auto again = Library::instance().sampleFromFile (copy, copyError);
        const auto table = Library::instance().tableFromFile (f, tableError);
        bool sameAudio = sample != nullptr && again != nullptr && sample != again && sample->numFrames == again->numFrames
                      && sample->numFrames > 0 && sample->numFrames <= 6000;
        for (int i = 0; sameAudio && i < sample->numFrames; ++i)
            sameAudio = std::isfinite (sample->data (0)[i]) && juce::exactlyEqual (sample->data (0)[i], again->data (0)[i]);
        const juce::String what = sample == nullptr ? "refused: " + error : "read, " + juce::String (sample->numFrames) + " frames";
        expect ((sample == nullptr && again == nullptr && error.isNotEmpty()) || sameAudio,
                juce::String (bits) + "-bit audio is refused as a sample with the reason, or read as what the file holds (" + what + ")");
        expect (table != nullptr || tableError.isNotEmpty(), juce::String (bits) + "-bit audio as a wavetable: read, or refused with the reason (" + tableError + ")");
    }
}

// ---------------------------------------------------------------------------------------------
// Text nested without end, or far longer than any sound could be, at every place the plug-in reads
// text it did not write: a project's state, a preset file, a reply from the model, the clipboard.
// JUCE's JSON reader has no limit of its own on either, so each is turned away before it gets
// that far.
void untrustedJson()
{
    const auto repeated = [] (const char* text, int times) { return juce::String::repeatedString (text, times); };
    const auto timed = [] (const juce::String& what, const std::function<void()>& work)
    {
        const double start = juce::Time::getMillisecondCounterHiRes();
        work();
        const double ms = juce::Time::getMillisecondCounterHiRes() - start;
        expect (ms < test::timeLimit (5000.0), what + " is dealt with quickly (" + juce::String (ms, 0) + " ms)");
    };

    // ---- the reader itself
    juce::var v;
    expect (parseJson (repeated ("[", kMaxJsonDepth) + repeated ("]", kMaxJsonDepth), v, kMaxPresetBytes).wasOk(), juce::String (kMaxJsonDepth) + " levels of nesting are read");
    expect (parseJson (repeated ("[", kMaxJsonDepth + 1) + repeated ("]", kMaxJsonDepth + 1), v, kMaxPresetBytes).failed(), "one level more is refused");
    expect (parseJson ("{\"name\":\"" + repeated ("[{", 500) + "\"}", v, kMaxPresetBytes).wasOk() && v["name"].toString().length() == 1000,
            "brackets inside a name are not nesting");
    expect (parseJson ("[\"a\\\"" + repeated ("[", 500) + "\"]", v, kMaxPresetBytes).wasOk() && v[0].toString().length() == 502,
            "a quote after a backslash does not end a name");
    expect (parseJson ("['\"'," + repeated ("[", 100000), v, kMaxPresetBytes).failed(), "nesting after a text in single quotes that holds a double quote is still counted");
    expect (parseJson ("[\"\\\\\"," + repeated ("[", 100000), v, kMaxPresetBytes).failed(), "nesting after a name that ends in a backslash is still counted");
    expect (parseJson ("[1, 2, 3]" + repeated (" ", 2000), v, 1000).failed() && parseJson ("[1, 2, 3]" + repeated (" ", 900), v, 1000).wasOk(),
            "a text longer than its limit is refused, a shorter one is read");
    expect (parseJson ("[" + repeated ("[],", kMaxJsonValues) + "[]]", v, kMaxPresetBytes).failed()
             && parseJson ("[" + repeated ("[],", 1000) + "[]]", v, kMaxPresetBytes).wasOk(),
            juce::String (kMaxJsonValues) + " values are refused, a thousand are read");
    expect (parseJson ("[\"" + repeated ("[],", kMaxJsonValues) + "\"]", v, kMaxPresetBytes).wasOk(), "commas and brackets inside a name are not values");
    expect (parseJson ("[-5, - 2, 1e-3, \"-x\"]", v, kMaxPresetBytes).wasOk() && juce::exactlyEqual ((double) v[1], -2.0)
             && parseJson ("[-x]", v, kMaxPresetBytes).failed() && parseJson ("{\"a\": - }", v, kMaxPresetBytes).failed(),
            "a minus sign starts a number, or the text is refused (JUCE's reader took what followed it for digits)");

    // ---- a project's state
    Rig rig;
    const int knob = cno::pid::MasterVolume;
    const float low = cno::paramInfo (knob).toValue (0.2f), high = cno::paramInfo (knob).toValue (0.8f);
    rig.proc.setValue (knob, low);
    const juce::String lowState = juce::JSON::toString (rig.proc.stateToVar (true), true);
    juce::MemoryBlock saved;
    rig.proc.getStateInformation (saved);

    const auto packed = [&saved] (const juce::String& text)             // as the plug-in packs its own state
    {
        juce::MemoryOutputStream out;
        out.write (saved.getData(), 8);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (text.toRawUTF8(), text.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };
    const auto feed = [&rig] (const juce::MemoryBlock& state) { rig.proc.setStateInformation (state.getData(), (int) state.getSize()); };
    const auto isAt = [&rig] (float value) { return std::abs (rig.proc.value (knob) - value) < 1.0e-4f; };

    rig.proc.setValue (knob, high);
    feed (packed (lowState));
    expect (isAt (low), "a packed state made here is read (so the next checks can tell a state that was refused)");

    for (const char* opening : { "[", "{\"a\":" })
    {
        const juce::String deep = repeated (opening, 100000);
        timed (juce::String ("a packed state of 100,000 nested ") + (opening[0] == '[' ? "lists" : "objects"), [&] { feed (packed (deep)); });
        const juce::String problem = rig.play();
        expect (problem.isEmpty(), "the synth plays on after it: " + problem);
    }

    // far more text than any state has: 70 MB that packs into 70 KB
    {
        const juce::String padded = repeated (" ", 70 * 1024 * 1024) + lowState;
        const juce::MemoryBlock small = packed (padded);
        expect (small.getSize() < 1024 * 1024, "70 MB of state packs into " + juce::String ((int) small.getSize() / 1024) + " KB");

        rig.proc.setValue (knob, high);
        timed ("a packed state that unpacks to 70 MB", [&] { feed (small); });
        expect (isAt (high), "... and it is refused: nothing in the synth changes");

        timed ("a plain-text state of 70 MB", [&] { rig.proc.setStateInformation (padded.toRawUTF8(), (int) padded.getNumBytesAsUTF8()); });
        expect (isAt (high), "... and it is refused too");
    }

    // a state well within the length, but of millions of empty lists: each became a value in memory
    {
        const juce::String many = "{\"cnoidal\":1,\"x\":[" + repeated ("[],", 4 * 1024 * 1024) + "[]]}";
        rig.proc.setValue (knob, high);
        timed ("a packed state of four million empty lists (" + juce::String ((int) packed (many).getSize() / 1024) + " KB)", [&] { feed (packed (many)); });
        expect (isAt (high), "... is refused before it is read");
    }

    // ---- preset files
    const juce::File folder = Library::userRoot().getChildFile ("Untrusted text");
    folder.createDirectory();
    const juce::File deepFile = folder.getChildFile ("Deep" + PresetManager::fileExtension()), longFile = folder.getChildFile ("Long" + PresetManager::fileExtension());
    deepFile.replaceWithText (repeated ("[", 100000));
    longFile.replaceWithText (repeated (" ", 33 * 1024 * 1024) + lowState);

    rig.proc.setValue (knob, high);
    juce::String error;
    timed ("a preset file of 100,000 nested lists", [&] { error = rig.proc.loadPresetFile (deepFile); });
    expect (error.isNotEmpty() && isAt (high), "... and it is refused with a message (" + error + ")");
    timed ("a preset file of 33 MB", [&] { error = rig.proc.loadPresetFile (longFile); });
    expect (error.containsIgnoreCase ("too large") && isAt (high), "... and it is refused with a message (" + error + ")");

    for (const juce::File& f : { deepFile, longFile })                  // ... and the same two found in the preset folder
    {
        PresetInfo info;
        info.name = f.getFileNameWithoutExtension();
        info.factory = false;
        info.file = f;
        error.clear();
        const juce::var loaded = rig.proc.presets.load (info, error);
        expect (loaded.isVoid() && error.isNotEmpty(), "the preset list refuses " + f.getFileName() + " (" + error + ")");
    }
    longFile.deleteFile();

    // ---- a reply from the model
    {
        const juce::String deep = "{\"plan\":" + repeated ("[", 100000);
        assist::Sound sound;
        assist::ApplyReport report;
        bool applied = true;
        timed ("a reply of 100,000 nested lists", [&] { applied = assist::applyReply (deep, sound, report, error); });
        expect (! applied, "... and it is not taken for a sound");
        expect (assist::parseChoice (deep).isEmpty(), "... nor for the choice of a starting point");
    }

    // ---- the clipboard: a right-click on any module reads whatever text is there, to offer Paste
    {
        using M = CnoidalProcessor::Module;
        const juce::String clip = rig.proc.copyModule (M::Filter, 0);
        M kind = M::Osc;
        int index = -1;
        expect (CnoidalProcessor::readModuleClip (clip, kind, index) && kind == M::Filter && index == 0,
                "a module copied here is read from the clipboard (so the next checks can tell a clip that was refused)");

        const auto refused = [&] (const juce::String& what, const juce::String& text)
        {
            bool read = true;
            timed (what, [&] { read = CnoidalProcessor::readModuleClip (text, kind, index); });
            expect (! read, "... and it is not taken for a module");
            const int steps = rig.proc.historyVersion();
            timed (what + ", pasted", [&] { error = rig.proc.pasteModule (M::Filter, 1, text); });
            expect (error.isNotEmpty() && rig.proc.historyVersion() == steps, "... and pasting it is refused with a message (" + error + ")");
        };
        refused ("a clip of 100,000 nested lists", "{\"cnoidal\":1,\"module\":" + repeated ("[", 100000));
        refused ("a clip of 100,000 nested objects", "{\"cnoidal\":1,\"module\":" + repeated ("{\"a\":", 100000));
        refused ("a clip longer than any preset", clip + repeated (" ", (int) kMaxPresetBytes));
        expect (rig.proc.pasteModule (M::Filter, 1, clip).isEmpty(), "a module copied here still pastes after them");
    }

    // ---- wavetables nobody plays: a file can carry hundreds, and none is unpacked
    {
        Patch patch;
        cno::ParamValues values;
        patch.userTables["Played"] = cno::buildFactoryTable (0);
        patch.osc[0].table = "user:Played";
        juce::var state = patch.toVar (values.v);
        const juce::var one = state["tables"]["Played"];
        expect (one.isObject(), "a patch saves the wavetable it plays");
        if (auto* tables = state["tables"].getDynamicObject())
            for (int i = 0; i < 300; ++i)
                tables->setProperty ("Spare " + juce::String (i), one);

        Patch read;
        cno::ParamValues readValues;
        bool ok = false;
        timed ("a patch with 300 wavetables nothing plays", [&] { ok = Patch::fromVar (state, read, readValues.v, error); });
        expect (ok && read.userTables.size() == 1 && read.userTables.count ("Played") == 1,
                "... and only the one an oscillator plays is unpacked (" + juce::String ((int) read.userTables.size()) + " were)");
    }
}

// ---------------------------------------------------------------------------------------------
// The model's server is a separate program, known by a small file that names its process. These
// cases are about telling that process from any other.
#if JUCE_MAC || JUCE_LINUX
struct Bystander                                        // some other program of the user's: /bin/sleep
{
    explicit Bystander (const char* secondsText = "300")
    {
        char program[] = "/bin/sleep";
        juce::String text (secondsText);
        char* arguments[] = { program, const_cast<char*> (text.toRawUTF8()), nullptr };
        if (posix_spawn (&pid, program, nullptr, nullptr, arguments, environ) != 0)
            pid = 0;
    }
    ~Bystander()
    {
        if (pid > 1 && alive()) { ::kill (pid, SIGKILL); int result = 0; ::waitpid (pid, &result, 0); }
    }
    bool alive()                                        // (collects it, if it has ended)
    {
        int result = 0;
        if (pid > 1 && ! ended && ::waitpid (pid, &result, WNOHANG) != 0) ended = true;
        return pid > 1 && ! ended;
    }
    pid_t pid = 0;
    bool ended = false;
};

assist::ModelServer::Config serverIn (const juce::File& folder, const juce::String& program = "exec sleep 300")
{
    folder.createDirectory();
    assist::ModelServer::Config config;
    config.program = folder.getChildFile ("llama-server");          // found under this name by the script too
    config.program.replaceWithText ("#!/bin/sh\ncase \"$1\" in --version) echo \"version: 1.2.0 (build 13368, commit 0)\"; exit 0 ;; esac\n" + program + "\n", false, false, "\n");
    config.program.setExecutePermission (true);
    config.model = folder.getChildFile ("model.gguf");
    config.model.replaceWithText ("not a model");
    config.pidFile = folder.getChildFile ("Run").getChildFile ("cnoidal-ai-server.pid");
    config.logFile = folder.getChildFile ("Run").getChildFile ("cnoidal-ai-server.log");
    config.port = 47641;                                            // nothing listens here
    return config;
}

int permissions (const juce::File& f)
{
    struct stat info;
    return ::lstat (f.getFullPathName().toRawUTF8(), &info) == 0 ? (int) (info.st_mode & 0777) : -1;
}
#endif

// A process file left behind whose number now belongs to some other program: STOP must leave that
// program alone, and the model must not be shown as "loading".
void stalePidFile()
{
    if (! assist::ModelServer::canStart())
    {
        std::cout << "SKIP  stale-pid-file: this system cannot start the model's program" << std::endl;
        return;
    }
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Stale process file");
    const auto config = serverIn (folder);
    config.pidFile.getParentDirectory().createDirectory();

    Bystander bystander;
    if (bystander.pid <= 1)
    {
        expect (false, "a bystander process could be started for the test");
        return;
    }
    const juce::String number ((int) bystander.pid);
    const juce::String truth = assist::ModelServer::recordFor ((int) bystander.pid, 900);
    const juce::int64 began = truth.fromFirstOccurrenceOf ("started ", false, false).upToFirstOccurrenceOf ("\n", false, false).getLargeIntValue();
    expect (truth.startsWith (number + "\n") && began > 1700000000, "the record of a running process holds its number and when it began");

    struct Left { const char* what; juce::String text; };
    const Left files[] = {
        { "the number alone (as older versions wrote it)", number + "\n" },
        { "the number and another start time", number + "\nstarted " + juce::String (began - 3600) + "\nidle 900\n" },
        { "the number and a start time that is not a number", number + "\nstarted yesterday\n" },
        { "the number twice over and nothing else", number + " " + number + "\n" },
        { "a number that is not one", "-" + number + "\nstarted " + juce::String (began) + "\n" },
    };
    for (const auto& f : files)
    {
        config.pidFile.replaceWithText (f.text, false, false, "\n");
        assist::ModelServer server (config);
        const auto status = server.check();
        expect (status.state == State::stopped && ! status.canStop && status.pid == 0,
                juce::String ("a process file with ") + f.what + ", naming another program, is not taken for the model (state " + juce::String ((int) status.state) + ")");
        expect (! config.pidFile.existsAsFile(), "... and the file is cleared away");

        config.pidFile.replaceWithText (f.text, false, false, "\n");
        const juce::String error = server.stop();
        juce::Thread::sleep (150);
        expect (bystander.alive(), "... and STOP leaves that program alone" + (error.isEmpty() ? juce::String() : " (" + error + ")"));
    }

    // the one record that does describe it is believed: this is what tells the cases above apart
    {
        config.pidFile.replaceWithText (truth, false, false, "\n");
        assist::ModelServer server (config);
        const auto status = server.check();
        expect (status.state == State::loading && status.canStop && status.pid == (int) bystander.pid && status.idleSeconds == 900,
                "a process file with the number and the right start time is believed");
        config.pidFile.deleteFile();
    }

    // A server that has ended but has not been collected by the program that started it still
    // has its number and its start time. It is not running, and must not count as loading.
    {
        const juce::File note = folder.getChildFile ("child.txt");
        note.deleteFile();
        pid_t parent = 0;
        const juce::String line = "sleep 1 & echo $! > '" + note.getFullPathName() + "'; exec sleep 300";
        char shell[] = "/bin/sh", flag[] = "-c";
        char* arguments[] = { shell, flag, const_cast<char*> (line.toRawUTF8()), nullptr };
        if (posix_spawn (&parent, shell, nullptr, nullptr, arguments, environ) == 0 && parent > 1)
        {
            for (int waited = 0; waited < 2000 && note.getSize() < 2; waited += 20) juce::Thread::sleep (20);
            const int child = note.loadFileAsString().trim().getIntValue();
            const juce::String record = assist::ModelServer::recordFor (child, 900);
            expect (child > 1 && record.isNotEmpty(), "a short-lived process could be started under another program");
            config.pidFile.replaceWithText (record, false, false, "\n");

            assist::ModelServer server (config);
            expect (server.check().state == State::loading, "while it runs it is taken for the model");
            juce::Thread::sleep (1500);                                 // it has ended; its parent never collects it
            config.pidFile.replaceWithText (record, false, false, "\n");
            const auto status = server.check();
            expect (status.state != State::loading && ! status.canStop, "once it has ended, waiting to be collected, it no longer is (state " + juce::String ((int) status.state) + ")");
            expect (assist::ModelServer::recordFor (child, 900).isEmpty(), "... and no record can be made of it");

            int result = 0;
            ::kill (parent, SIGKILL);
            ::waitpid (parent, &result, 0);
        }
        else
            expect (false, "a program could be started for the test");
    }
    folder.deleteRecursively();
   #endif
}

// START keeps the process file and the log where only this user can reach them, writes down which
// process the server is, and agrees with scripts/ai-server.sh about all of it.
void serverFiles()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    if (! assist::ModelServer::canStart())
        return;
    const juce::File folder = Library::userRoot().getChildFile ("Server files");
    folder.deleteRecursively();
    const auto config = serverIn (folder);
    const juce::File run = config.pidFile.getParentDirectory();

    // what the script says and does, given the same folder, port and stand-in program
    const auto script = [&] (const char* verb, juce::ChildProcess* keep = nullptr)
    {
        juce::StringArray line { "/usr/bin/env", "CNOIDAL_AI_RUN_DIR=" + run.getFullPathName(), "CNOIDAL_AI_PORT=" + juce::String (config.port),
                                 "CNOIDAL_AI_MODEL=" + config.model.getFullPathName(), "PATH=" + folder.getFullPathName() + ":/usr/bin:/bin",
                                 "/bin/bash", juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("scripts/ai-server.sh").getFullPathName(), verb };
        juce::ChildProcess own;
        juce::ChildProcess& process = keep != nullptr ? *keep : own;
        if (! process.start (line))
            return juce::String ("(the script could not be run)");
        return keep != nullptr ? juce::String() : process.readAllProcessOutput().trim();
    };

    // ---- START from the plug-in
    {
        run.createDirectory();
        ::chmod (run.getFullPathName().toRawUTF8(), 0755);              // as a folder made by anything else would be
        assist::ModelServer server (config);
        const juce::String error = server.start();
        const auto status = server.check();
        expect (error.isEmpty() && status.state == State::loading && status.canStop && status.pid > 1 && status.idleSeconds == config.idleSeconds,
                "START runs the stand-in" + (error.isEmpty() ? juce::String() : " (" + error + ")"));
        expect (permissions (run) == 0700, "the folder with the process file is closed to everybody else (mode " + juce::String::toHexString (permissions (run)) + " hex)");
        expect (permissions (config.pidFile) == 0600 && permissions (config.logFile) == 0600, "... and so are the process file and the log");
        expect (config.pidFile.loadFileAsString() == assist::ModelServer::recordFor (status.pid, config.idleSeconds, status.port, "cnoidal") && status.port == config.port,
                "the process file says which process it is, when it began and where it listens");
        expect (permissions (config.keyFile()) == 0600 && config.keyFile().loadFileAsString().trim().length() == 48,
                "beside it is the key the server asks for, closed to everybody else");

        const juce::String said = script ("status");
        expect (said.contains ("Running (process " + juce::String (status.pid) + ")"), "the script takes the server START began for the server (it says: " + said + ")");
        const juce::String stopped = script ("stop");
        expect (stopped.contains ("Stopped (process " + juce::String (status.pid) + ")") && ! config.pidFile.existsAsFile(), "... and stops it (it says: " + stopped + ")");
        expect (server.check().state == State::stopped, "... after which the plug-in sees it as stopped");
    }

    // ---- started by the script, stopped from the plug-in
    {
        juce::ChildProcess starting;
        script ("start", &starting);
        for (int waited = 0; waited < 5000 && ! config.pidFile.existsAsFile(); waited += 50) juce::Thread::sleep (50);
        assist::ModelServer server (config);
        const auto status = server.check();
        expect (status.state == State::loading && status.canStop && status.pid > 1 && status.idleSeconds == 900,
                "the plug-in takes a server the script began for the server (state " + juce::String ((int) status.state) + ")");
        // The script makes the log before it starts the server and writes the process file after,
        // so the log is there as soon as the process file is. (It was once left to the server's
        // forked child, and a busy machine found the process file with no log yet.)
        const auto mode = [] (const juce::File& f) { const int m = permissions (f); return m < 0 ? juce::String ("missing") : juce::String::formatted ("%o", m); };
        expect (permissions (config.pidFile) == 0600 && permissions (config.logFile) == 0600,
                "the script keeps its files closed to everybody else too (process file " + mode (config.pidFile) + ", log " + mode (config.logFile) + ")");
        const juce::String error = server.stop();
        expect (error.isEmpty() && server.check().state == State::stopped && ! config.pidFile.existsAsFile(), "... and STOP ends it" + (error.isEmpty() ? juce::String() : " (" + error + ")"));
        starting.waitForProcessToFinish (5000);
        const juce::String said = starting.readAllProcessOutput();
        expect (! starting.isRunning() && said.contains ("failed") && ! said.contains ("ready"), "... which the script, still waiting for it, reports as a failure and not as ready");
        starting.kill();
    }

    // ---- a process file naming another program: the script leaves it alone as well
    {
        Bystander bystander;
        config.pidFile.replaceWithText (juce::String ((int) bystander.pid) + "\n", false, false, "\n");
        juce::String said = script ("status");
        expect (said.contains ("Not running"), "the script does not take another program for the server (it says: " + said + ")");
        said = script ("stop");
        juce::Thread::sleep (150);
        expect (bystander.alive() && said.contains ("Not running"), "... and its stop leaves that program alone (it says: " + said + ")");

        const juce::String truth = assist::ModelServer::recordFor ((int) bystander.pid, 900);
        const juce::int64 began = truth.fromFirstOccurrenceOf ("started ", false, false).upToFirstOccurrenceOf ("\n", false, false).getLargeIntValue();
        config.pidFile.replaceWithText (juce::String ((int) bystander.pid) + "\nstarted " + juce::String (began + 86400) + "\n", false, false, "\n");
        said = script ("stop");
        juce::Thread::sleep (150);
        expect (bystander.alive() && said.contains ("Not running"), "... also when the file gives a start time that is not its own (it says: " + said + ")");
    }

    // ---- the log is not written through a link somebody put in its place
    {
        const juce::File precious = folder.getChildFile ("precious.txt");
        precious.replaceWithText ("do not overwrite");
        config.logFile.deleteFile();
        const bool linked = ::symlink (precious.getFullPathName().toRawUTF8(), config.logFile.getFullPathName().toRawUTF8()) == 0;
        assist::ModelServer server (config);
        const juce::String error = server.start();
        juce::Thread::sleep (200);
        expect (linked && precious.loadFileAsString() == "do not overwrite", "START does not write the log through a link to another file");
       #if JUCE_MAC
        expect (error.isNotEmpty() && server.check().state != State::loading, "... it refuses to start (" + error + ")");
       #endif
        server.stop();
        ::unlink (config.logFile.getFullPathName().toRawUTF8());
    }

    // ---- nor is anything started when the folder is not one that can be made private
    {
        auto elsewhere = config;
        const juce::File target = folder.getChildFile ("Real folder");
        target.createDirectory();
        const juce::File link = folder.getChildFile ("Linked folder");
        const bool linked = ::symlink (target.getFullPathName().toRawUTF8(), link.getFullPathName().toRawUTF8()) == 0;
        elsewhere.pidFile = link.getChildFile ("cnoidal-ai-server.pid");
        elsewhere.logFile = link.getChildFile ("cnoidal-ai-server.log");
        assist::ModelServer server (elsewhere);
        const juce::String error = server.start();
        expect (linked && error.isNotEmpty() && target.getNumberOfChildFiles (juce::File::findFiles) == 0, "START refuses a folder that is a link to somewhere else (" + error + ")");
        server.stop();
    }
    folder.deleteRecursively();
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

// ---------------------------------------------------------------------------------------------
// What the host hears about: gestures, and changes to the sound that are not parameters.
struct HostEar : public juce::AudioProcessorListener
{
    explicit HostEar (juce::AudioProcessor& p) : proc (p)   { proc.addListener (this); }
    ~HostEar() override                                    { proc.removeListener (this); }

    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& d) override
    {
        if (d.nonParameterStateChanged) ++stateChanges;
        if (d.programChanged)
        {
            ++programChanges;
            programNameHeard = proc.getProgramName (proc.getCurrentProgram());
        }
    }
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override   { ++begins; deepest = juce::jmax (deepest, ++depth); }
    void audioProcessorParameterChangeGestureEnd (juce::AudioProcessor*, int) override     { ++ends; --depth; }

    juce::AudioProcessor& proc;
    int begins = 0, ends = 0, stateChanges = 0, programChanges = 0;
    int depth = 0, deepest = 0;                         // gestures open at once
    juce::String programNameHeard;                      // the program's name when the host was told it changed
};

// Copying A to B changes the project (it holds both sides) and nothing that plays: the host is
// told, as it is of the undo. Only the window's own broadcaster heard of it, so a host relying on
// the notice could close the project without asking to save the copy.
void copyToOtherSideTellsHost()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
    rig.proc.switchCompare();                                         // (B, a copy of A)
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));      // (B is now Init; A is Acid Arp)
    rig.proc.switchCompare();                                         // (A playing)
    std::vector<float> playing;
    for (int i = 0; i < cno::kNumParams; ++i)
        playing.push_back (rig.proc.value (i));

    juce::MemoryBlock before, after, undone;
    rig.proc.getStateInformation (before);
    HostEar ear (rig.proc);
    rig.proc.copyToOtherSide();
    rig.proc.getStateInformation (after);
    bool samePlaying = true;
    for (int i = 0; i < cno::kNumParams; ++i)
        samePlaying = samePlaying && juce::exactlyEqual (playing[(size_t) i], rig.proc.value (i));
    expect (after != before && rig.proc.otherSoundName() == "Acid Arp" && samePlaying && ear.stateChanges == 1,
            "copying A to B changes what is saved and nothing that plays, and the host is told once (" + juce::String (ear.stateChanges) + " times)");

    ear.stateChanges = 0;
    expect (rig.proc.undo() && rig.proc.otherSoundName() == "Init" && ear.stateChanges >= 1, "and undoing it tells the host too");
    rig.proc.getStateInformation (undone);
    juce::MemoryBlock redone;
    ear.stateChanges = 0;
    expect (rig.proc.redo() && rig.proc.otherSoundName() == "Acid Arp" && ear.stateChanges >= 1, "and so does redoing it");
    rig.proc.getStateInformation (redone);
    expect (redone == after && undone != after, "the saved project follows: the copy, back, and the copy again");
}

// A learned controller while the song plays is most likely recorded data being played back: it
// moves its parameter, and adds no undo steps, opens no gestures and does not make the sound
// "modified". Stopped, it is someone's hand. Host automation never counts as editing.
void controllersAndAutomation()
{
    Rig rig;
    rig.proc.setPlayHead (&rig.clock);
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int id = cno::filterParam (0, cno::FltP::Cutoff);
    const int cc = 22;
    juce::MidiBuffer midi;
    const auto turn = [&] (int value)
    {
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, value), 0);
        rig.block (midi);
        rig.proc.serviceControllers();
    };
    rig.proc.learnController (id);
    turn (64);
    expect (ControllerMap::shared().paramFor (cc) == id, "(the controller is learned)");
    rig.proc.endUndoGroup();
    juce::Thread::sleep (450);                                  // (any gesture from the learning has come to rest)
    rig.proc.serviceControllers();

    // played back: the song is running
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    HostEar ear (rig.proc);
    const int historyBefore = rig.proc.historyVersion();
    rig.clock.playing = true;
    for (int v = 0; v < 120; v += 10)
        turn (v);
    juce::Thread::sleep (450);
    rig.proc.serviceControllers();
    expect (std::abs (rig.proc.param (id).getValue() - rig.proc.param (id).convertTo0to1 (cno::paramInfo (id).toValue (110.0f / 127.0f))) < 0.01f,
            "a learned controller moves its parameter while the song plays");
    expect (ear.begins == 0 && ear.ends == 0 && rig.proc.historyVersion() == historyBefore && ! rig.proc.isModified(),
            "... and adds no undo step, opens no gesture for the host to record, and does not count as editing the sound ("
                + juce::String (ear.begins) + " gestures, " + juce::String (rig.proc.historyVersion() - historyBefore) + " history changes)");

    // by hand: the song is stopped
    rig.clock.playing = false;
    turn (20);
    turn (30);
    juce::Thread::sleep (450);
    rig.proc.serviceControllers();
    expect (ear.begins == 1 && ear.ends == 1 && rig.proc.historyVersion() > historyBefore && rig.proc.isModified(),
            "with the song stopped, the same move is one gesture and one undo step, and the sound counts as edited");

    // the panel holds the parameter's gesture while the controller moves it: one gesture, not two nested
    rig.proc.endUndoGroup();
    const int begins = ear.begins, ends = ear.ends;
    rig.proc.param (id).beginChangeGesture();
    turn (90);
    rig.proc.param (id).endChangeGesture();
    juce::Thread::sleep (450);
    rig.proc.serviceControllers();
    expect (ear.begins == begins + 1 && ear.ends == ends + 1, "a controller moving a parameter whose gesture the panel holds opens no second gesture ("
                + juce::String (ear.begins - begins) + " begun, " + juce::String (ear.ends - ends) + " ended)");

    // ... and the other way round: the panel takes hold of a parameter a controller has only just
    // moved. The controller's gesture ends first; the two are not nested, and the panel's move is
    // its own step for undo.
    {
        rig.proc.endUndoGroup();
        const int b = ear.begins, e = ear.ends;
        ear.deepest = ear.depth = 0;
        turn (40);                                                  // (its gesture stays open a moment)
        rig.proc.param (id).beginChangeGesture();
        rig.proc.param (id).setValueNotifyingHost (0.2f);
        rig.proc.param (id).endChangeGesture();
        juce::Thread::sleep (450);
        rig.proc.serviceControllers();
        expect (ear.begins == b + 2 && ear.ends == e + 2 && ear.deepest == 1,
                "a panel gesture right after a controller's move: the controller's gesture ends before the panel's begins ("
                    + juce::String (ear.deepest) + " open at once)");
        expect (std::abs (rig.proc.value (id) - rig.proc.param (id).convertFrom0to1 (0.2f)) < 1.0f && rig.proc.undoName() == juce::String (cno::paramInfo (id).name),
                "and the panel's move is the step undo takes back (\"" + rig.proc.undoName() + "\")");
    }

    // A controller value not yet passed on when the host restores a state belongs to the sound
    // that was there: the restored value stands, now and after the next tick
    {
        rig.proc.setValue (id, cno::paramInfo (id).toValue (0.25f));
        juce::MemoryBlock state;
        rig.proc.getStateInformation (state);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 127), 0);
        rig.block (midi);                                           // (heard, not passed on yet)
        midi.clear();
        rig.proc.setStateInformation (state.getData(), (int) state.getSize());
        juce::MemoryBlock again;
        rig.proc.getStateInformation (again);
        rig.proc.serviceControllers();
        const float after = rig.proc.value (id);
        expect (again == state && std::abs (after - cno::paramInfo (id).toValue (0.25f)) < 1.0f,
                "a controller move not yet passed on when the host restores its state is let go (the value after: " + juce::String (after) + ")");
    }

    // automation: the host moves a parameter, with no gesture
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int level = (int) cno::pid::AmpLevel;
    for (float x : { 0.2f, 0.5f, 0.8f })
        rig.proc.param (level).setValueNotifyingHost (x);
    rig.block (midi);
    expect (! rig.proc.isModified(), "host automation does not count as editing the sound");
    ControllerMap::shared().forget (id);
}

// Where nothing services the controllers (an offline render, a host with no window), the value a
// learned controller set is held: until automation or a restored state moves the parameter.
void controllerHoldLetsGo()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int id = cno::filterParam (0, cno::FltP::Cutoff);
    const int cc = 23;
    juce::MidiBuffer midi;
    rig.proc.learnController (id);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 64), 0);
    rig.block (midi);
    rig.proc.serviceControllers();
    expect (ControllerMap::shared().paramFor (cc) == id, "(the controller is learned)");

    const float top = cno::paramInfo (id).max;
    midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 127), 0);
    rig.block (midi);
    rig.run (20);                                                       // nothing services the controllers
    expect (std::abs (rig.proc.engine().params().v[id] - top) < 1.0f, "with nothing servicing the controllers, the controller's value holds");

    const float low = cno::paramInfo (id).toValue (0.2f);
    rig.proc.param (id).setValueNotifyingHost (rig.proc.param (id).convertTo0to1 (low));     // automation
    rig.run (2);
    expect (std::abs (rig.proc.engine().params().v[id] - low) < 1.0f, "until automation moves the parameter: then the automation is heard ("
                + juce::String (rig.proc.engine().params().v[id], 1) + " Hz, automation says " + juce::String (low, 1) + ")");
    ControllerMap::shared().forget (id);
}

// A learned controller's value waits for the message thread to pass it on. Automation that comes
// meanwhile is newer: the engine played it, but the value waiting was still taken as the sound's,
// saved with the project and then passed on at the next tick, over the automation (and so heard
// again in the next block). A move of the controller after the automation is newer still, and wins.
void controllerOvertakenByAutomation()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int id = cno::filterParam (0, cno::FltP::Cutoff);
    const int cc = 22;
    const auto& info = cno::paramInfo (id);
    const juce::String key (info.id);
    juce::MidiBuffer midi;
    rig.proc.learnController (id);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 64), 0);
    rig.block (midi);
    rig.proc.serviceControllers();
    expect (ControllerMap::shared().paramFor (cc) == id, "(the controller is learned)");
    juce::Thread::sleep (450);
    rig.proc.serviceControllers();                                    // (its gesture comes to rest)

    const float heard = info.toValue (20.0f / 127.0f), automated = rig.proc.param (id).convertFrom0to1 (0.8f);
    const auto engine = [&] { return rig.proc.engine().params().v[id]; };
    const auto saved = [&] { return (float) (double) rig.proc.stateToVar (true)["params"].getProperty (juce::Identifier (key), 0.0); };
    const auto near = [] (float a, float b) { return std::abs (a - b) <= std::max (1.0f, std::abs (b) * 1.0e-3f); };

    for (const bool blockBetween : { true, false })
    {
        const juce::String when = blockBetween ? " (a block played between)" : " (no block between: a host saving at once)";
        rig.proc.param (id).setValueNotifyingHost (0.1f);             // (somewhere else first)
        rig.block (midi);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 20), 0);
        rig.block (midi);                                             // the controller: heard, not passed on yet
        expect (near (engine(), heard), "(the controller is heard at once: " + juce::String (engine()) + " Hz)");

        rig.proc.param (id).setValueNotifyingHost (0.8f);             // automation, newer
        if (blockBetween)
        {
            rig.block (midi);
            expect (near (engine(), automated), "the engine plays the automation that came after the controller" + when);
        }
        expect (near (saved(), automated), "a state saved now holds the automation, not the older controller value" + when
                                               + " (" + juce::String (saved()) + " Hz)");
        rig.proc.serviceControllers();
        rig.block (midi);
        expect (near (rig.proc.value (id), automated) && near (engine(), automated),
                "the next tick does not put the older controller value over the automation, and the next block plays the automation" + when
                    + " (parameter " + juce::String (rig.proc.value (id)) + " Hz, engine " + juce::String (engine()) + " Hz)");

        // a later move of the controller is newer than the automation: it wins everywhere
        const float later = info.toValue (100.0f / 127.0f);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 100), 0);
        rig.block (midi);
        const float savedLater = saved();
        rig.proc.serviceControllers();
        rig.block (midi);
        expect (near (savedLater, later) && near (rig.proc.value (id), later) && near (engine(), later),
                "a controller moved after the automation wins, in a saved state, at the tick and in the engine" + when
                    + " (saved " + juce::String (savedLater) + ", parameter " + juce::String (rig.proc.value (id)) + ", engine " + juce::String (engine()) + ")");
        juce::Thread::sleep (450);
        rig.proc.serviceControllers();
    }
    ControllerMap::shared().forget (id);
}

// ---- ASK and the sound in the synth (a scripted model: no model has to be running) ----------------
namespace askrig
{
    // The changes the scripted model makes: a pad that opens slowly, called Slow Harbour.
    const char* const kPad =
        "{\"plan\": \"Slowed the attack to two seconds, lowered the filter so the sound opens as it swells, and lengthened the hall.\", "
        "\"name\": \"Slow Harbour\", \"category\": \"Pad\", "
        "\"notes\": \"A warm pad that opens over two seconds. M1 tone, M2 ensemble, M3 phaser, M4 hall.\", "
        "\"set\": {\"env1_attack\": 2.0, \"env1_release\": 2.2, \"flt2_cutoff\": 1600.0, \"reverb_decay\": 4.5, \"reverb_mix\": 0.3, \"oscB_level\": 0.55, \"env2_attack\": 2.5}, "
        "\"mod\": [{\"src\": \"env2\", \"dst\": \"flt2_cutoff\", \"amt\": 0.35}]}";

    assist::Session& scripted (Rig& rig, std::vector<juce::String> replies, int delayMs)
    {
        auto& session = rig.proc.assistSession();
        auto script = std::make_unique<assist::ScriptedClient>();
        script->replies = std::move (replies);
        script->delayMs = delayMs;
        session.useForTests (std::move (script), assist::ModelServer::Config{});
        return session;
    }

    assist::Sound inTheSynth (Rig& rig)
    {
        assist::Sound sound;
        juce::String why;
        assist::Sound::fromVar (rig.proc.stateToVar (false), sound, why);
        return sound;
    }

    // The conversation's lines, for a check that fails.
    juce::String said (const assist::Session& session)
    {
        juce::StringArray lines;
        for (const auto& e : session.view().log)
            lines.add (e.text.substring (0, 120));
        return lines.joinIntoString (" | ");
    }

    bool drain (assist::Session& session, double ms = 120000.0)
    {
        const double start = juce::Time::getMillisecondCounterHiRes();
        while (! session.isIdle() && juce::Time::getMillisecondCounterHiRes() - start < test::timeLimit (ms))
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        for (int i = 0; i < 5; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);       // (whatever it posted last)
        return session.isIdle();
    }
}

// A control held and moved while ASK works is an edit from that move on, before the mouse is let
// go: the answer (and, for a new sound, the starting sound) is held for the player to choose, not
// put over the move. The undo step the move records is the move, one step, once the mouse is let
// go. A press that moves nothing holds nothing back, and is no step.
void askWaitsForHeldControl()
{
    using namespace askrig;
    const int level = cno::pid::AmpLevel;
    for (const bool newSound : { false, true })
    {
        const juce::String what = newSound ? "a new sound" : "a change to the sound";
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        rig.proc.endUndoGroup();
        // (a reply or two more than the request takes: it may ask again to check or repair its sound)
        auto& session = newSound ? scripted (rig, { "{\"start\": \"Init\"}", kPad, kPad, kPad }, 400) : scripted (rig, { kPad, kPad, kPad }, 400);
        auto& knob = rig.proc.param (level);
        const float original = knob.getValue();
        const juce::String undoBefore = rig.proc.undoName();
        expect (session.ask ("warm pad that opens slowly", newSound ? assist::Session::Mode::newSound : assist::Session::Mode::changeSound, inTheSynth (rig)),
                "(" + what + ": the request is taken)");
        knob.beginChangeGesture();
        knob.setValueNotifyingHost (0.242f);                           // held, and moved
        const bool idle = drain (session);
        expect (idle && session.view().held && rig.proc.currentPatchName() == "Acid Arp" && std::abs (knob.getValue() - 0.242f) < 1.0e-4f,
                what + ": with a control held and moved, the answer is held, not loaded over the move (held " + juce::String ((int) session.view().held)
                    + ", playing " + rig.proc.currentPatchName() + ", level " + juce::String (knob.getValue(), 3) + "; " + said (session) + ")");
        knob.endChangeGesture();
        expect (rig.proc.undoName() == juce::String (cno::paramInfo (level).name) && rig.proc.undo()
                    && std::abs (knob.getValue() - original) < 1.0e-4f && rig.proc.undoName() == undoBefore,
                what + ": letting go records the move as one step, which one undo takes back");
        session.loadHeld();
        expect (rig.proc.currentPatchName() == "Slow Harbour", what + ": and LOAD IT then puts the answer in");
    }

    // a press that moves nothing
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        auto& session = scripted (rig, { kPad, kPad, kPad }, 200);
        auto& knob = rig.proc.param (level);
        session.ask ("warm pad that opens slowly", assist::Session::Mode::changeSound, inTheSynth (rig));
        knob.beginChangeGesture();
        const bool idle = drain (session);
        const juce::String step = rig.proc.undoName();
        knob.endChangeGesture();
        expect (idle && ! session.view().held && rig.proc.currentPatchName() == "Slow Harbour",
                "a control pressed and not moved holds nothing back: the answer is loaded");
        expect (rig.proc.undoName() == step && step.startsWith ("Ask"), "and letting go of it adds no step (\"" + rig.proc.undoName() + "\")");
    }
}

// CANCEL before a new sound's starting sound has gone into the synth: it does not go in, then or
// later. (It was handed to the message thread after CANCEL had returned and put in, while the
// conversation said the synth had been left as it was.) The request's thread is held at fixed
// points, not raced against a clock: while it reads the factory sounds, and with the starting sound
// chosen and about to be handed over. A starting sound already playing stays, as the manual says;
// another candidate chosen on the way takes the place of the one given up; and the next request
// works as usual.
void askCancelBeforeStart()
{
    using namespace askrig;
    struct Pause
    {
        juce::String at;
        std::atomic<bool> armed { true };
        juce::WaitableEvent arrived, release;
        void operator() (const juce::String& point)
        {
            if (point == at && armed.exchange (false))
            {
                arrived.signal();
                release.wait (600000);
            }
        }
    };
    const std::vector<juce::String> replies { "{\"start\": \"Init\"}", kPad, kPad, kPad, "{\"start\": \"Init\"}", kPad, kPad, kPad };
    const auto lastLine = [] (assist::Session& session) { const auto v = session.view(); return v.log.empty() ? juce::String() : v.log.back().text; };

    for (const char* point : { "prepare", "start" })
    {
        const juce::String where = juce::String ("CANCEL with the request held at \"") + point + "\"";
        Pause pause;
        pause.at = point;
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        rig.proc.endUndoGroup();
        const juce::String undoBefore = rig.proc.undoName();
        auto& session = scripted (rig, replies, 50);
        session.pauseForTests = [&pause] (const juce::String& at) { pause (at); };
        expect (session.ask ("warm pad", assist::Session::Mode::newSound, inTheSynth (rig)), "(" + where + ": the request is taken)");
        const bool there = pause.arrived.wait ((int) test::timeLimit (120000.0));
        const bool busy = session.view().busy;
        session.cancel();
        const juce::String upon = rig.proc.currentPatchName();
        pause.release.signal();
        const bool idle = drain (session);
        expect (there && busy && idle && upon == "Acid Arp" && rig.proc.currentPatchName() == "Acid Arp" && rig.proc.undoName() == undoBefore
                    && lastLine (session).contains ("left as it is"),
                where + ": the sound in the synth and its undo steps are as they were, once everything the request left has been handled (playing "
                    + rig.proc.currentPatchName() + ", undo \"" + rig.proc.undoName() + "\"; " + said (session) + ")");

        // and the next request goes through as usual
        session.pauseForTests = nullptr;
        expect (session.ask ("warm pad", assist::Session::Mode::newSound, inTheSynth (rig)) && drain (session) && rig.proc.currentPatchName() == "Slow Harbour"
                    && rig.proc.undo() && rig.proc.currentPatchName() == "Acid Arp",
                where + ": a request after it is made and loaded as one step (" + said (session) + ")");
    }

    // CANCEL after the starting sound went in: it stays, and the conversation says so
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        rig.proc.endUndoGroup();
        auto& session = scripted (rig, replies, 700);
        session.ask ("warm pad", assist::Session::Mode::newSound, inTheSynth (rig));
        const double start = juce::Time::getMillisecondCounterHiRes();
        while (rig.proc.currentPatchName() != "Init" && ! session.isIdle() && juce::Time::getMillisecondCounterHiRes() - start < test::timeLimit (120000.0))
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
        const bool started = rig.proc.currentPatchName() == "Init" && session.view().busy;
        session.cancel();
        const bool idle = drain (session);
        expect (started && idle && rig.proc.currentPatchName() == "Init" && lastLine (session).contains ("stays")
                    && rig.proc.undo() && rig.proc.currentPatchName() == "Acid Arp",
                "CANCEL after the starting sound went in leaves it playing, says so, and undo goes back to the sound from before (" + said (session) + ")");
    }

    // another candidate chosen while the model's pick is about to go in: the pick never goes in
    {
        Pause pause;
        pause.at = "start";
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        rig.proc.endUndoGroup();
        auto& session = scripted (rig, replies, 50);
        session.pauseForTests = [&pause] (const juce::String& at) { pause (at); };
        session.ask ("warm pad", assist::Session::Mode::newSound, inTheSynth (rig));
        const bool there = pause.arrived.wait ((int) test::timeLimit (120000.0));
        juce::String other;
        for (const auto& c : session.view().candidates)
            if (c.name != "Init" && other.isEmpty())
                other = c.name;
        const bool switched = other.isNotEmpty() && session.tryCandidate (other);
        pause.release.signal();
        juce::StringArray seen;
        const double start = juce::Time::getMillisecondCounterHiRes();
        while (! session.isIdle() && juce::Time::getMillisecondCounterHiRes() - start < test::timeLimit (120000.0))
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
            seen.addIfNotAlreadyThere (rig.proc.currentPatchName());
        }
        drain (session);
        seen.addIfNotAlreadyThere (rig.proc.currentPatchName());
        expect (there && switched && ! seen.contains ("Init") && seen.contains (other) && rig.proc.currentPatchName() == "Slow Harbour"
                    && rig.proc.undo() && rig.proc.currentPatchName() == "Acid Arp",
                "another candidate chosen as the pick was about to go in: the pick never plays, the candidate does, and the answer made from it is one step ("
                    + seen.joinIntoString (", ") + "; " + said (session) + ")");
    }
}

// A block of no samples (a host's flush) that carries a note-off: the note stops.
void emptyBlockMidi()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
    const float playing = juce::jmax (rig.block (midi), rig.run (10));

    juce::AudioBuffer<float> nothing (2, 0);
    juce::MidiBuffer off;
    off.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
    rig.proc.processBlock (nothing, off);

    rig.run (200);                                                      // two seconds
    const float after = rig.run (5);
    expect (playing > 1.0e-3f && after < 1.0e-4f, "a note-off in a block of no samples stops the note (level " + juce::String (after) + " two seconds later)");
}

// More events in one block than the processor's list holds (4096). It kept 512 places for events
// that stop notes and then dropped everything: a note-off after 4096 others never came, and its
// note played on for good. A full list is now played up to where the next event falls and started
// again, so nothing that stops a note is lost: a note-off, the pedal let go, All Notes Off, an
// on-screen key let go, in a block of samples or of none. What else floods in is still cut off at
// a limit, and a note played after the flood still plays.
void eventFlood()
{
    const auto stopped = [] (Rig& rig)
    {
        rig.run (400);                                                  // four seconds and more: any release has ended
        return rig.proc.engine().display().activeVoices.load() == 0 && rig.run (2) < 1.0e-4f;
    };
    for (const int count : { 4095, 4096, 10000 })
    {
        const juce::String before = juce::String (count) + " note-offs for another key ";
        const auto flood = [count] (juce::MidiBuffer& midi, int at)
        {
            for (int j = 0; j < count; ++j)
                midi.addEvent (juce::MidiMessage::noteOff (1, 61), at);
        };

        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            rig.block (midi);
            flood (midi, 0);
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 1);
            rig.block (midi);
            expect (stopped (rig), before + "and then the note's own: the note stops");
        }
        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
            rig.block (midi);
            flood (midi, 0);
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 1);
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 2);
            rig.block (midi);
            expect (stopped (rig), before + "and the note's own with the pedal down, then the pedal let go: the note stops");
        }
        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            rig.block (midi);
            flood (midi, 0);
            midi.addEvent (juce::MidiMessage::allNotesOff (1), 3);
            rig.block (midi);
            expect (stopped (rig), before + "and then All Notes Off: the note stops");
        }
        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            rig.block (midi);
            juce::AudioBuffer<float> nothing (2, 0);
            flood (midi, 0);
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            rig.proc.processBlock (nothing, midi);
            midi.clear();
            expect (stopped (rig), before + "and the note's own, in a block of no samples: the note stops");
        }
        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            rig.proc.keyboardState.noteOn (CnoidalProcessor::kClickChannel, 60, 0.9f);
            rig.block (midi);
            rig.proc.keyboardState.noteOff (CnoidalProcessor::kClickChannel, 60, 0.0f);
            flood (midi, 0);
            rig.block (midi);
            expect (stopped (rig), before + "from the host, with a key of the on-screen keyboard let go: its note stops");
        }
        {
            Rig rig;
            rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
            juce::MidiBuffer midi;
            flood (midi, 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 64, 0.9f), 5);
            const float peak = juce::jmax (rig.block (midi), rig.run (4));
            expect (peak > 1.0e-3f, before + "and then a note: the note plays (level " + juce::String (peak) + ")");
        }
    }

    // bypassed: the pedal let go after a flood of bends still reaches the engine, so the notes
    // after the bypass are not held by a pedal nobody is pressing
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        rig.block (midi);
        for (int j = 0; j < 5000; ++j)
            midi.addEvent (juce::MidiMessage::pitchWheel (1, 8192), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 1);
        rig.proc.processBlockBypassed (rig.buffer, midi);
        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
        rig.block (midi);
        midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        rig.block (midi);
        expect (stopped (rig), "bypassed, the pedal let go after 5000 bends is heard: a note after the bypass stops when its key is let go");
    }
}

// The on-screen keyboard: its notes are played, the host's notes are shown on it and not played a
// second time, and the audio thread never waits for it.
void onScreenKeyboard()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::MidiBuffer midi;

    rig.proc.keyboardState.noteOn (1, 60, 0.8f);                       // a click on the keyboard
    const float clicked = juce::jmax (rig.block (midi), rig.run (5));
    rig.proc.keyboardState.noteOff (1, 60, 0.0f);
    rig.run (200);
    expect (clicked > 1.0e-3f && rig.run (5) < 1.0e-4f, "a note clicked on the keyboard plays, and stops when it is let go");

    midi.addEvent (juce::MidiMessage::noteOn (1, 64, 0.8f), 0);         // a note the host plays
    rig.block (midi);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (150);    // (the keyboard is shown it on the message thread)
    rig.run (5);
    expect (rig.proc.keyboardState.isNoteOnForChannels (0xffff, 64) && rig.proc.engine().display().activeVoices.load() == 1,
            "a note the host plays is shown on the keyboard, and is not played a second time ("
                + juce::String (rig.proc.engine().display().activeVoices.load()) + " voices)");
    midi.addEvent (juce::MidiMessage::noteOff (1, 64), 0);
    rig.block (midi);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (150);
    expect (! rig.proc.keyboardState.isNoteOnForChannels (0xffff, 64), "... and taken off it when it ends");

    // A key held with the mouse while the host plays and lets go of the same note: letting go of
    // the mouse still ends the clicked note (the host's note-off used to clear the key, and with
    // MPE on the clicked note then hung)
    rig.proc.setValue (cno::pid::MpeOn, 1.0f);
    rig.run (2);
    rig.proc.keyboardState.noteOn (CnoidalProcessor::kClickChannel, 62, 0.8f);
    rig.run (5);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (2, 62, 0.8f), 0);
    rig.block (midi);
    midi.clear();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (150);
    midi.addEvent (juce::MidiMessage::noteOff (2, 62), 0);
    rig.block (midi);
    midi.clear();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (150);
    rig.proc.keyboardState.noteOff (CnoidalProcessor::kClickChannel, 62, 0.0f);
    rig.run (200);
    const float hung = rig.run (5);
    expect (hung < 1.0e-4f, "a key held with the mouse while the host plays the same note still ends when it is let go (level "
                                + juce::String (hung) + " two seconds later)");

    // and one still held when the window closes is let go
    rig.proc.keyboardState.noteOn (CnoidalProcessor::kClickChannel, 65, 0.8f);
    const float held = juce::jmax (rig.run (1), rig.run (5));
    rig.proc.releaseClickedKeys();
    rig.run (200);
    const float left = rig.run (5);
    expect (held > 1.0e-3f && left < 1.0e-4f, "a key still held when the keyboard goes away is let go (level " + juce::String (left) + ")");
    rig.proc.setValue (cno::pid::MpeOn, 0.0f);

    // something holds the keyboard for a third of a second (it does while it hands out a click)
    struct Slow : public juce::MidiKeyboardState::Listener
    {
        void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override   { juce::Thread::sleep (300); }
        void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override  {}
    } slow;
    rig.proc.keyboardState.addListener (&slow);
    std::thread clicker ([&rig] { rig.proc.keyboardState.noteOn (1, 67, 0.5f); });
    juce::Thread::sleep (50);
    const double start = juce::Time::getMillisecondCounterHiRes();
    rig.block (midi);
    const double took = juce::Time::getMillisecondCounterHiRes() - start;
    clicker.join();
    rig.proc.keyboardState.removeListener (&slow);
    rig.proc.keyboardState.allNotesOff (1);
    expect (took < test::timeLimit (100.0), "the audio thread does not wait while the keyboard is busy (a block took " + juce::String (juce::roundToInt (took)) + " ms)");
}

// A preset lying loose in the preset folder is listed as User / its name, and so is one saved as
// User / that name: the one saved is the one listed and loaded.
void looseUserPreset()
{
    Rig rig;
    const juce::File loose = Library::presetDir().getChildFile ("Loose Twin" + PresetManager::fileExtension());
    rig.proc.setValue (cno::pid::MasterVolume, cno::paramInfo (cno::pid::MasterVolume).toValue (0.2f));
    expect (rig.proc.saveUserPreset ("Loose Twin", "User", "me").isEmpty(), "(a preset is saved)");
    const juce::File saved = Library::presetDir().getChildFile ("User").getChildFile (loose.getFileName());
    expect (saved.moveFileTo (loose), "(and moved loose into the preset folder)");

    rig.proc.setValue (cno::pid::MasterVolume, cno::paramInfo (cno::pid::MasterVolume).toValue (0.8f));
    expect (rig.proc.saveUserPreset ("Loose Twin", "User", "me").isEmpty() && saved.existsAsFile(), "a preset of the same name is saved as User / Loose Twin");
    rig.proc.presets.rescan();
    int listed = 0;
    for (const auto& p : rig.proc.presets.presets())
        listed += (p.name == "Loose Twin") ? 1 : 0;
    const int at = rig.proc.presets.indexOf ("Loose Twin", "User");
    expect (listed == 1 && at >= 0 && rig.proc.presets.presets()[at].file == saved, "and it is the one listed, not the loose one");
    rig.proc.setValue (cno::pid::MasterVolume, 0.0f);
    rig.proc.loadPreset (at);
    expect (std::abs (rig.proc.value (cno::pid::MasterVolume) - cno::paramInfo (cno::pid::MasterVolume).toValue (0.8f)) < 1.0e-3f, "and the one loaded");
    loose.deleteFile();
    saved.deleteFile();
    rig.proc.presets.rescan();

    // A category typed with other capitals than its folder: the sound is saved into the folder,
    // spelled as the folder is, and is found in the list as the preset it was saved as
    {
        const juce::File pads = Library::presetDir().getChildFile ("pads");
        expect (rig.proc.saveUserPreset ("First", "pads", "").isEmpty(), "(a preset in the category \"pads\")");
        expect (rig.proc.saveUserPreset ("Second", "Pads", "").isEmpty(), "(and one saved as \"Pads\")");
        const int here = rig.proc.currentPresetIndex();
        int folders = 0;
        for (const auto& entry : juce::RangedDirectoryIterator (Library::presetDir(), false, "*", juce::File::findDirectories))
            folders += entry.getFile().getFileName().equalsIgnoreCase ("pads") ? 1 : 0;
        expect (here >= 0 && rig.proc.patch().category == "pads" && folders == 1,
                "a sound saved in \"Pads\" with a folder \"pads\" there goes into it and is the preset it was saved as (index "
                    + juce::String (here) + ", category \"" + rig.proc.patch().category + "\")");
        expect (rig.proc.presets.indexOf ("Second", "Pads", true) == here, "and a sound that says \"Pads\" (a project from before) finds it too");
        pads.deleteRecursively();
        rig.proc.presets.rescan();
    }

    // The browser reads the folder again only when something has come or gone there
    {
        const int before = rig.proc.presets.revision();
        rig.proc.presets.rescanIfChanged();
        expect (rig.proc.presets.revision() == before, "the preset folder is not read again when nothing in it has changed");
        juce::Thread::sleep (20);           // (a folder's time is to the millisecond or so)
        const juce::File dropped = Library::presetDir().getChildFile ("User").getChildFile ("Dropped In" + PresetManager::fileExtension());
        dropped.getParentDirectory().createDirectory();
        juce::Thread::sleep (20);
        rig.proc.presets.rescanIfChanged();
        const int afterFolder = rig.proc.presets.revision();
        expect (dropped.replaceWithText (juce::JSON::toString (rig.proc.stateToVar (false), true)), "(a preset copied into the User folder)");
        juce::Thread::sleep (20);
        rig.proc.presets.rescanIfChanged();
        expect (rig.proc.presets.revision() > afterFolder && rig.proc.presets.indexOf ("Dropped In", "User") >= 0,
                "and is read again when a preset has been put there from outside");
        dropped.deleteFile();
        rig.proc.presets.rescan();
    }
}

// A host that lets go of the plug-in on a thread of its own, while the message thread is busy
// with the plug-in's timer and its controllers. (Run under the address sanitizer to see a member
// used after it has gone.)
void destroyedOffTheMessageThread()
{
    int ok = 0;
    for (int round = 0; round < 12; ++round)
    {
        auto rig = std::make_unique<Rig>();
        const int id = cno::filterParam (0, cno::FltP::Cutoff);
        rig->proc.learnController (id);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 24, 10), 0);
        rig->block (midi);
        rig->proc.serviceControllers();
        for (int b = 0; b < 4; ++b)                                     // controllers waiting for the timer
        {
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 24, 20 + b * 20), 0);
            rig->block (midi);
        }
        std::atomic<bool> gone { false };
        std::thread host ([&] { juce::Thread::sleep (5 + round); rig.reset(); gone.store (true); });
        for (int waited = 0; waited < 5000 && ! gone.load(); waited += 1)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (1);      // the timer goes on firing meanwhile
        host.join();
        ok += gone.load() ? 1 : 0;
    }
    ControllerMap::shared().forget (cno::filterParam (0, cno::FltP::Cutoff));
    expect (ok == 12, "a plug-in let go of on another thread, while its timer runs, goes cleanly (" + juce::String (ok) + " of 12)");

    // A host whose message thread handles no messages meanwhile: it waits for the very thread that
    // lets go of the plug-in. The plug-in used to wait for the message thread for ever.
    {
        auto rig = std::make_unique<Rig>();
        rig->run (4);
        deadline (30);
        const double start = juce::Time::getMillisecondCounterHiRes();
        std::thread host ([&] { rig.reset(); });
        host.join();
        const double ms = juce::Time::getMillisecondCounterHiRes() - start;
        deadline (0);
        expect (ms < test::timeLimit (4000.0), "a plug-in let go of while the message thread waits for that thread goes, without it (" + juce::String (ms, 0) + " ms)");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);         // (the message it left, too late, ends at once)
    }
}

// The same, while the message thread is reading a long sample into the plug-in: the plug-in waits
// for the reading to end. It used to wait two seconds for the message thread, then take away what
// the reading still used (a use after free: the reading went on into setOscSample's beginEdit).
// The reading is held here past those two seconds, and if the plug-in goes meanwhile the reading
// is ended by an exception, so that without the wait this fails instead of using what has gone.
struct GoneUnderneath {};
void destroyedDuringLongCall()
{
    const juce::File source = runTemp().getChildFile ("Being Read.wav");
    writeWav (source, 48000, 1, 16, 48000 * 2, 48000 * 2);
    struct Shared
    {
        Rig* rig = new Rig();
        std::atomic<bool> gone { false };
        std::thread host;
    };
    const auto shared = std::make_shared<Shared>();
    shared->rig->proc.whileImportingForTests = [shared]
    {
        const auto s = shared;                      // (the copy this lambda holds goes with the plug-in, if it goes too soon)
        s->host = std::thread ([s] { delete s->rig; s->gone.store (true); });
        const double until = juce::Time::getMillisecondCounterHiRes() + test::timeLimit (3000.0);
        while (juce::Time::getMillisecondCounterHiRes() < until)
        {
            if (s->gone.load())
                throw GoneUnderneath();
            juce::Thread::sleep (10);
        }
    };

    deadline (120);
    bool returned = false, goneFirst = false;
    juce::String error;
    try
    {
        error = shared->rig->proc.importSample (0, source);
        returned = true;
        goneFirst = shared->gone.load();
    }
    catch (const GoneUnderneath&)
    {
        goneFirst = true;
    }
    for (int waited = 0; waited < 20000 && ! shared->gone.load(); waited += 1)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (1);      // (the plug-in then holds the message thread while it goes)
    if (shared->host.joinable())
        shared->host.join();
    deadline (0);
    const bool gone = shared->gone.load();
    expect (returned && ! goneFirst && gone,
            "a plug-in let go of on another thread while the message thread reads a long sample into it waits for the reading to end ("
            + juce::String (returned ? "returned: " + error : juce::String ("ended by the plug-in going")) + ")");
    source.deleteFile();
    Library::sampleDir().getChildFile (source.getFileName()).deleteFile();     // (the copy the import kept: sample-paths counts what is there)
}

// A disk that fills up while a preset or the settings are written: the file that was there stays
// whole, and a preset save that fails changes nothing. (The process's file size limit stands in
// for the full disk: writing past it fails, as writing to a full disk does.)
void fullDisk()
{
   #if JUCE_MAC || JUCE_LINUX
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::File folder = Library::presetDir().getChildFile ("Disk");
    expect (rig.proc.saveUserPreset ("Disk Test", "Disk", "me").isEmpty(), "(a preset is saved)");
    const juce::File preset = folder.getChildFile ("Disk Test" + PresetManager::fileExtension());
    const juce::String good = preset.loadFileAsString();
    settings::setWindowScale (1.25f);
    const juce::String goodSettings = settings::file().loadFileAsString();

    struct rlimit before {};
    ::getrlimit (RLIMIT_FSIZE, &before);
    const auto oldSignal = ::signal (SIGXFSZ, SIG_IGN);
    struct rlimit small = before;
    small.rlim_cur = 16;                                                // bytes: less than a preset or the settings file
    ::setrlimit (RLIMIT_FSIZE, &small);

    rig.proc.setValue (cno::pid::AmpLevel, 0.3f);
    const juce::String sameName = rig.proc.saveUserPreset ("Disk Test", "Disk", "me");
    const juce::String newName = rig.proc.saveUserPreset ("Disk Test Renamed", "Disk", "someone else");
    settings::setWindowScale (1.5f);

    ::setrlimit (RLIMIT_FSIZE, &before);
    ::signal (SIGXFSZ, oldSignal);

    expect (sameName.isNotEmpty() && preset.loadFileAsString() == good, "a preset written over a full disk fails, and the preset that was there is left whole ("
                + juce::String ((int) preset.getSize()) + " of " + juce::String (good.length()) + " bytes)");
    expect (newName.isNotEmpty() && rig.proc.currentPatchName() == "Disk Test" && rig.proc.patch().author == "me"
                && ! folder.getChildFile ("Disk Test Renamed" + PresetManager::fileExtension()).existsAsFile(),
            "a save under a new name that fails leaves the sound with its old name (" + rig.proc.currentPatchName() + ")");
    expect (settings::file().loadFileAsString() == goodSettings && std::abs (settings::windowScale() - 1.25f) < 0.001f,
            "the settings file written over a full disk is left as it was, every setting in it");
    folder.deleteRecursively();
   #endif
}

// Clicks on the on-screen keyboard while the host plays nothing are not played in a heap when it
// starts again, and however many there are, none leaves a note sounding.
void clicksWhileIdle()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::MidiBuffer midi;
    for (int i = 0; i < 200; ++i)
    {
        rig.proc.keyboardState.noteOn (CnoidalProcessor::kClickChannel, 40 + i % 40, 0.8f);
        rig.proc.keyboardState.noteOff (CnoidalProcessor::kClickChannel, 40 + i % 40, 0.0f);
    }
    juce::Thread::sleep (CnoidalProcessor::kStaleClickMs + 100);
    const float burst = juce::jmax (rig.block (midi), rig.run (5));
    rig.run (200);
    const float left = rig.run (5);
    expect (burst < 1.0e-3f && left < 1.0e-4f, "200 clicks while nothing was played: none is played all at once later, and none is left sounding (peak "
                + juce::String (burst) + ", then " + juce::String (left) + ")");

    // and with the host playing, a queue that overflows never loses a note-off
    for (int i = 0; i < 300; ++i)
        rig.proc.keyboardState.noteOn (CnoidalProcessor::kClickChannel, 30 + i % 90, 0.5f);
    rig.proc.releaseClickedKeys();
    rig.run (5);
    rig.run (200);
    const float hung = rig.run (5);
    expect (hung < 1.0e-4f, "keys held and let go faster than the queue is read leave nothing sounding (" + juce::String (hung) + ")");
}

// A sound's values come back from a save and a load as they were saved: a project not touched is
// saved back the same, and 2000 Hz is not 2000.00012
void valuesStayPut()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int cutoff = cno::filterParam (0, cno::FltP::Cutoff);
    rig.proc.setValue (cutoff, 2000.0f);
    juce::MemoryBlock first, second, third;
    rig.proc.getStateInformation (first);
    rig.proc.setStateInformation (first.getData(), (int) first.getSize());
    rig.proc.getStateInformation (second);
    rig.proc.setStateInformation (second.getData(), (int) second.getSize());
    rig.proc.getStateInformation (third);
    expect (juce::exactlyEqual (rig.proc.value (cutoff), 2000.0f), "2000 Hz saved is 2000 Hz loaded (" + juce::String (rig.proc.value (cutoff), 6) + ")");
    expect (first == second && second == third, "a state saved, loaded and saved again is the same, byte for byte");
}

// The host is told of a sound's new name when it is saved, and of a loaded preset only once it has
// the name it is loaded as; and a preset still loading in the background does not land on top of
// a state the host has put back meanwhile.
void presetNamesForTheHost()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    HostEar ear (rig.proc);

    const int told = ear.programChanges;
    expect (rig.proc.saveUserPreset ("Told Name", "Host", "").isEmpty() && ear.programChanges > told && ear.programNameHeard == "Told Name",
            "a save that names the sound tells the host the program's name may have changed (\"" + ear.programNameHeard + "\")");

    juce::var inside = rig.proc.stateToVar (false);
    inside.getDynamicObject()->setProperty ("name", "Inner Name");
    const juce::File outer = runTemp().getChildFile ("Outer Name.cnopreset");
    outer.replaceWithText (juce::JSON::toString (inside, true));
    expect (rig.proc.loadPresetFile (outer).isEmpty() && ear.programNameHeard == "Outer Name" && rig.proc.currentPatchName() == "Outer Name",
            "a preset file loaded is named after the file by the time the host is told (\"" + ear.programNameHeard + "\")");
    outer.deleteFile();

    // the host puts its state back while a preset is still on its way
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::MemoryBlock hostState;
    rig.proc.getStateInformation (hostState);
    const int other = rig.proc.presets.indexOf ("Told Name", "Host", true);
    juce::String result = "(not yet)";
    rig.proc.loadPresetSoon (other, [&result] (const juce::String& error) { result = error; });
    rig.proc.setStateInformation (hostState.getData(), (int) hostState.getSize());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (500);
    expect (rig.proc.currentPatchName() == "Init" && rig.proc.presetBeingLoaded() < 0,
            "a preset still loading when the host restores its state does not land on top of it (\"" + rig.proc.currentPatchName() + "\")");
    Library::presetDir().getChildFile ("Host").deleteRecursively();
    rig.proc.presets.rescan();
}

// Sound files whose names a sound cannot hold (':' or '\\', legal on a Mac), and links: what is
// kept in the samples folder can be used
void sampleNamesKept()
{
   #if JUCE_MAC || JUCE_LINUX
    Rig rig;
    const juce::File dir = runTemp().getChildFile ("cnoidal-names");
    dir.createDirectory();
    const juce::File colon = dir.getChildFile ("Kick 12:8.wav");
    writeWav (colon, 48000, 1, 16, 48000 * 2, 48000 * 2);
    const juce::String error = rig.proc.importSample (0, colon);
    const juce::File kept = Library::sampleDir().getChildFile ("Kick 12-8.wav");
    expect (error.isEmpty() && rig.proc.missingSample (0).isEmpty() && kept.existsAsFile(),
            "a sound file named \"Kick 12:8\" is kept as \"Kick 12-8\" and used (" + error + ")");

    const juce::File real = dir.getChildFile ("Real.wav");
    writeWav (real, 48000, 1, 16, 48000 * 2, 48000 * 2);
    const juce::File link = dir.getChildFile ("Linked.wav");
    real.createSymbolicLink (link, true);
    const juce::String linkError = rig.proc.importSample (1, link);
    const juce::File keptLink = Library::sampleDir().getChildFile ("Linked.wav");
    expect (linkError.isEmpty() && keptLink.existsAsFile() && ! keptLink.isSymbolicLink(),
            "a link to a sound file is kept as a copy of the file, not of the link");
    dir.deleteRecursively();
    Library::sampleDir().deleteRecursively();
   #endif
}

// A settings file that cannot be read (a comma missing after a change by hand): a change of one
// setting does not write over it, every other setting lost; it is moved aside first.
void damagedSettingsKept()
{
    const juce::File f = settings::file();
    const juce::File aside = f.getSiblingFile ("Settings.damaged.json");
    const juce::String before = f.existsAsFile() ? f.loadFileAsString() : juce::String();
    const juce::String damaged = "{ \"windowScale\": 1.2, \"author\": \"Me\" \"controllers\": { \"26\": \"macro1\" } }";
    f.getParentDirectory().createDirectory();
    aside.deleteFile();
    f.replaceWithText (damaged);

    settings::setNightChart (true);
    expect (aside.loadFileAsString() == damaged && settings::nightChart(),
            "a settings file that cannot be read is moved aside, as it was, before a setting is written (\"" + aside.loadFileAsString().substring (0, 40) + "\")");

    aside.deleteFile();
    if (before.isNotEmpty()) f.replaceWithText (before); else f.deleteFile();
}

// The Save dialog and the save work out where a preset goes the same way (PresetManager::
// destination), and the save replaces only the preset the dialog said it would. A category of
// three spaces looked to the dialog like the top folder, where nothing was, while the save went
// into User and wrote over User / Twin without a word.
void presetReplaceNeedsAgreement()
{
    Rig rig;
    const juce::File user = Library::presetDir().getChildFile ("User");
    const juce::File twin = user.getChildFile ("Twin" + PresetManager::fileExtension());
    expect (rig.proc.saveUserPreset ("Twin", "User", "one").isEmpty() && twin.existsAsFile(), "(User / Twin is saved, by \"one\")");
    const juce::String original = twin.loadFileAsString();

    // every spelling of the category that cleans to nothing, or differs only in capitals and
    // spaces, is that same file, there already
    for (const char* category : { "   ", "...", "/", " . ", "user", "USER", "  User  ", "" })
    {
        const auto where = PresetManager::destination ("  Twin ", category);
        expect (where.error.isEmpty() && where.file == twin && where.exists && where.category == "User" && where.name == "Twin",
                "the category \"" + juce::String (category) + "\" goes to User / Twin, there already (it goes to "
                    + where.file.getFullPathName().fromLastOccurrenceOf (Library::presetDir().getFileName(), false, false) + ")");
    }

    // a save told of no preset to replace leaves the one there as it is, byte for byte
    const juce::File none;
    juce::String error = rig.proc.saveUserPreset ("Twin", "   ", "two", &none);
    expect (error.isNotEmpty() && twin.loadFileAsString() == original,
            "a save that was not told it replaces User / Twin leaves it as it was (\"" + error + "\")");
    error = rig.proc.saveUserPreset ("Twin", "user", "two", &none);
    expect (error.isNotEmpty() && twin.loadFileAsString() == original, "the same with the category \"user\"");

    // ... and replaces it once told that it does
    const auto where = PresetManager::destination ("Twin", "   ");
    error = rig.proc.saveUserPreset ("Twin", "   ", "two", &where.file);
    expect (error.isEmpty() && twin.loadFileAsString() != original && rig.proc.patch().author == "two" && rig.proc.patch().category == "User",
            "told that it replaces User / Twin, the save does (" + error + ")");

    // A preset that comes after the dialog looked (saved from another window): not replaced
    const auto fresh = PresetManager::destination ("Fresh", "User");
    expect (! fresh.exists, "(User / Fresh is not there when the dialog looks)");
    const juce::String theirs = "{\"cnoidal\": 1, \"name\": \"Fresh\", \"author\": \"another window\"}";
    fresh.file.replaceWithText (theirs);
    const juce::File agreedNone = fresh.exists ? fresh.file : juce::File();
    error = rig.proc.saveUserPreset ("Fresh", "User", "me", &agreedNone);
    expect (error.isNotEmpty() && fresh.file.loadFileAsString() == theirs,
            "a preset that came after the dialog looked is not written over (\"" + error + "\")");
    const auto now = PresetManager::destination ("Fresh", "User");
    error = rig.proc.saveUserPreset ("Fresh", "User", "me", now.exists ? &now.file : &agreedNone);
    expect (error.isEmpty() && fresh.file.loadFileAsString() != theirs, "and is, once the dialog has said so (" + error + ")");

    // Without the dialog (the tools, a script), a preset there is replaced as before
    error = rig.proc.saveUserPreset ("Twin", "User", "three");
    expect (error.isEmpty() && rig.proc.patch().author == "three", "saving with no dialog replaces as it always has");

    user.deleteRecursively();
    rig.proc.presets.rescan();
}

// The browser's SHOW FILE and DELETE act on the list's entry for the sound playing. That entry was
// looked up by name and category: an imported "Twin", a sound from ASK called "Twin", or the sound
// of a user preset whose file had gone, each found the user's own Twin, and a confirmed DELETE
// went to that file. The entry now follows where the sound came from.
void presetIdentityByOrigin()
{
    Rig rig;
    const juce::File user = Library::presetDir().getChildFile ("User");
    const juce::File twin = user.getChildFile ("Twin" + PresetManager::fileExtension());
    const auto entryFile = [&rig]
    {
        const int i = rig.proc.currentPresetIndex();
        const auto& all = rig.proc.presets.presets();
        return juce::isPositiveAndBelow (i, all.size()) && ! all.getReference (i).factory ? all.getReference (i).file : juce::File();
    };
    rig.proc.setPatchInfo ("one", "");
    expect (rig.proc.saveUserPreset ("Twin", "User", "one").isEmpty() && entryFile() == twin, "(the user's own User / Twin, saved: its entry is that file)");

    // a file of the same name and category from elsewhere, by someone else
    const juce::File elsewhere = Library::presetDir().getParentDirectory().getChildFile ("Elsewhere");
    elsewhere.createDirectory();
    juce::var theirs = rig.proc.stateToVar (false);
    theirs.getDynamicObject()->setProperty ("author", "two");
    const juce::File external = elsewhere.getChildFile ("User").getChildFile ("Twin" + PresetManager::fileExtension());
    external.getParentDirectory().createDirectory();
    external.replaceWithText (juce::JSON::toString (theirs, true));
    expect (rig.proc.loadPresetFile (external).isEmpty() && rig.proc.patch().author == "two" && rig.proc.currentPatchName() == "Twin",
            "(the other Twin, from elsewhere, plays)");
    expect (rig.proc.currentPresetIndex() < 0 && entryFile() == juce::File(),
            "an imported namesake of a user preset is no entry of the list: SHOW FILE and DELETE have nothing to act on (index "
                + juce::String (rig.proc.currentPresetIndex()) + ", " + entryFile().getFullPathName() + ")");
    {
        juce::MemoryBlock state;
        rig.proc.getStateInformation (state);
        Rig reopened;
        reopened.proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (reopened.proc.currentPresetIndex() < 0, "and not once the project is opened again either");
    }
    expect (rig.proc.undo() && entryFile() == twin, "undo back to the user's own Twin finds its file again");
    expect (rig.proc.redo() && rig.proc.currentPresetIndex() < 0, "and redo goes back to the import, which is no entry");

    // a sound from ASK with the same name and category
    rig.proc.loadSound (theirs, "Ask: twin");
    expect (rig.proc.currentPresetIndex() < 0, "a sound from ASK named like a user preset is no entry of the list");

    // A/B: each side keeps where it came from
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Twin", "User", true));
    expect (entryFile() == twin, "(the user's Twin loaded from the list)");
    rig.proc.switchCompare();
    rig.proc.loadPresetFile (external);
    expect (rig.proc.currentPresetIndex() < 0, "(B: the import)");
    rig.proc.switchCompare();
    expect (entryFile() == twin, "switching back to A finds the user's file again");

    // a user preset with the name and category of a factory sound: each is its own entry, also
    // after the list is read again
    const int factoryAt = rig.proc.presets.indexOf ("Acid Arp", {});
    const juce::String factoryCategory = rig.proc.presets.presets()[factoryAt].category;
    rig.proc.loadPreset (factoryAt);
    expect (rig.proc.saveUserPreset ("Acid Arp", factoryCategory, "me").isEmpty(), "(a user preset called Acid Arp, in the factory sound's category)");
    const juce::File copy = Library::presetDir().getChildFile (factoryCategory).getChildFile ("Acid Arp" + PresetManager::fileExtension());
    rig.proc.presets.rescan();
    expect (entryFile() == copy, "the copy saved is its own file");
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", factoryCategory, false));
    rig.proc.presets.rescan();
    const int nowAt = rig.proc.currentPresetIndex();
    expect (juce::isPositiveAndBelow (nowAt, rig.proc.presets.presets().size()) && rig.proc.presets.presets()[nowAt].factory,
            "the factory sound of the same name is the factory entry, after the list is read again");

    // a user preset whose file has gone: no entry, not the preset now listed in its place
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Twin", "User", true));
    expect (entryFile() == twin, "(the user's Twin again)");
    const juce::File loose = Library::presetDir().getChildFile ("Twin" + PresetManager::fileExtension());
    twin.moveFileTo (loose);                                          // (the Finder: moved up out of User)
    rig.proc.presets.rescan();
    const int stillAt = rig.proc.presets.indexOf ("Twin", "User", true);
    expect (stillAt >= 0 && rig.proc.presets.presets()[stillAt].file == loose && rig.proc.currentPresetIndex() < 0 && entryFile() == juce::File(),
            "a user preset whose file has gone is no entry, though another file is now listed as User / Twin");

    loose.deleteFile();
    copy.getParentDirectory().deleteRecursively();
    user.deleteRecursively();
    elsewhere.deleteRecursively();
    rig.proc.presets.rescan();
}

// Names and categories that would lead out of the preset folder, hide the file or are refused by
// Windows: the preset is saved inside the preset folder all the same, or refused.
void presetNamesStayInside()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::File root = Library::presetDir();
    struct Case { juce::String name, category; };
    const Case cases[] = {
        { "Home",          "~" },            { "Up",           ".." },          { "Up Twice",     "../.." },
        { "Sideways",      "a/../../b" },    { "Hidden",       ".hidden" },     { "Control",      juce::String ("A") + juce::juce_wchar (1) + "B" },
        { "~Tilde",        "Tests" },        { "..",           "Tests" },       { "CON",          "Tests" },
        { "Trailing...",   "Tests. " },      { "Spaces   ",    "  Tests" },
    };
    int inside = 0, refusedCleanly = 0;
    for (const auto& c : cases)
    {
        const juce::String error = rig.proc.saveUserPreset (c.name, c.category, "me");
        if (error.isNotEmpty()) { ++refusedCleanly; continue; }
        // where did it go?
        bool found = false;
        for (const auto& f : root.findChildFiles (juce::File::findFiles, true, "*" + PresetManager::fileExtension()))
            if (f.getLastModificationTime() > juce::Time::getCurrentTime() - juce::RelativeTime::seconds (5)
                 && f.getParentDirectory().getParentDirectory() == root && ! f.getFileName().startsWithChar ('.')
                 && ! f.getParentDirectory().getFileName().startsWithChar ('.'))
                found = true;
        inside += found ? 1 : 0;
        for (const auto& f : root.findChildFiles (juce::File::findFiles, true, "*" + PresetManager::fileExtension()))
            f.deleteFile();
    }
    const bool nothingOutside = root.getParentDirectory().findChildFiles (juce::File::findFiles, false, "*" + PresetManager::fileExtension()).isEmpty()
                             && ! juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Home" + PresetManager::fileExtension()).exists();
    expect (inside + refusedCleanly == (int) std::size (cases) && nothingOutside,
            "names and categories that would lead out of the preset folder or hide the file are saved inside it, one folder down, or refused ("
                + juce::String (inside) + " saved inside, " + juce::String (refusedCleanly) + " refused)");
    expect (PresetManager::legalName ("~/../x") == "x" && PresetManager::legalName ("COM1") == "COM1 Preset" && PresetManager::legalName ("a\tb\nc") == "abc",
            "the name cleaner takes off what would lead elsewhere (\"" + PresetManager::legalName ("~/../x") + "\")");
}

// A host that saves on a thread of its own while presets are loading: every saved state holds one
// sound, never the parameters of one with the patch of another.
void saveDuringLoad()
{
    Rig rig;
    const int a = rig.proc.presets.indexOf ("Init", {});
    int b = -1;
    juce::var stateA, stateB;
    rig.proc.loadPreset (a);
    stateA = rig.proc.stateToVar (false);
    // a second preset whose parameters differ from Init's in many places
    for (int i = 0; i < rig.proc.presets.presets().size() && b < 0; ++i)
        if (i != a && rig.proc.presets.presets().getReference (i).category == "Pad")
            b = i;
    rig.proc.loadPreset (b);
    stateB = rig.proc.stateToVar (false);
    const juce::String nameA = stateA["name"].toString(), nameB = stateB["name"].toString();

    const auto belongs = [&] (const juce::var& v)
    {
        const juce::var& want = v["name"].toString() == nameA ? stateA : stateB;
        if (v["name"].toString() != nameA && v["name"].toString() != nameB) return false;
        auto* got = v["params"].getDynamicObject();
        auto* expected = want["params"].getDynamicObject();
        if (got == nullptr || expected == nullptr) return false;
        for (const auto& p : expected->getProperties())
            if (got->getProperty (p.name) != p.value) return false;
        return true;
    };

    std::atomic<bool> stop { false };
    std::atomic<int> saved { 0 }, torn { 0 };
    std::thread host ([&]
    {
        while (! stop.load())
        {
            juce::MemoryBlock block;
            rig.proc.getStateInformation (block);
            juce::MemoryInputStream in (static_cast<const char*> (block.getData()) + 8, block.getSize() - 8, false);
            juce::GZIPDecompressorInputStream unzip (in);
            const juce::var v = juce::JSON::parse (unzip.readEntireStreamAsString());
            ++saved;
            if (! belongs (v)) ++torn;
        }
    });
    for (int i = 0; i < 60; ++i)
        rig.proc.loadPreset (i % 2 == 0 ? a : b);
    stop.store (true);
    host.join();
    expect (saved.load() > 20 && torn.load() == 0, "states saved on another thread while presets load each hold one whole sound ("
                + juce::String (torn.load()) + " of " + juce::String (saved.load()) + " were mixed)");
}

// Loading a preset tells the host that the sound and its name changed. Restoring the host's own
// saved state does not: VST3 and CLAP hosts would mark every project as changed the moment it opens.
void hostToldOfLoads()
{
    Rig rig;
    HostEar ear (rig.proc);
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    expect (ear.stateChanges >= 1 && ear.programChanges >= 1, "loading a preset tells the host that the sound and its name changed ("
                + juce::String (ear.stateChanges) + " state changes, " + juce::String (ear.programChanges) + " program changes)");

    rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
    juce::MemoryBlock saved;
    rig.proc.getStateInformation (saved);
    Rig other;
    HostEar otherEar (other.proc);
    other.proc.setStateInformation (saved.getData(), (int) saved.getSize());
    expect (other.proc.currentPatchName() == "Acid Arp" && otherEar.stateChanges == 0 && otherEar.programChanges == 0,
            "restoring a saved project tells the host of no change of its own ("
                + juce::String (otherEar.stateChanges) + " state changes, " + juce::String (otherEar.programChanges) + " program changes)");
}

// A project saved by a newer version: its sound is not replaced by whatever this version had,
// saving hands it back unchanged, and only an edit here makes it this version's sound.
void newerStateKept()
{
    const auto pack = [] (const juce::String& json, int headerVersion)
    {
        juce::MemoryOutputStream out;
        out.write ("CNOI", 4);
        out.writeInt (headerVersion);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };

    for (int kind = 0; kind < 2; ++kind)
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        juce::var v = rig.proc.stateToVar (true);
        v.getDynamicObject()->setProperty ("name", "From The Future");
        if (kind == 0) v.getDynamicObject()->setProperty ("cnoidal", 7);              // a newer preset format
        const juce::MemoryBlock future = pack (juce::JSON::toString (v, true), kind == 0 ? 1 : 9);
        const juce::String what = kind == 0 ? "a state in a newer format" : "a state with a newer header";

        rig.proc.setStateInformation (future.getData(), (int) future.getSize());
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        expect (saved == future && rig.proc.stateNotice().isNotEmpty(), what + " is saved back exactly as it came, and the window has a notice to show");

        rig.proc.setValue (cno::pid::AmpLevel, 0.4f);                                 // an edit here
        rig.proc.getStateInformation (saved);
        expect (saved != future && rig.proc.stateNotice().isEmpty(), "... until something is changed here: then this version's sound is saved");
    }

    // A newer header over something this version cannot unpack or parse at all (the very case a
    // newer header is for): kept just the same, and the sound here is left alone
    for (int kind = 0; kind < 2; ++kind)
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        const juce::String before = rig.proc.currentPatchName();
        juce::MemoryBlock future;
        if (kind == 0)
            future = pack ("this is { not JSON", 9);
        else
        {
            juce::MemoryOutputStream raw;
            raw.write ("CNOI", 4);
            raw.writeInt (9);
            const char other[] = "\x01\x02 some other packing entirely";
            raw.write (other, sizeof (other) - 1);
            future = raw.getMemoryBlock();
        }
        rig.proc.setStateInformation (future.getData(), (int) future.getSize());
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        expect (saved == future && rig.proc.stateNotice().isNotEmpty() && rig.proc.currentPatchName() == before,
                juce::String (kind == 0 ? "a newer header over text that is not JSON" : "a newer header over another packing")
                    + " is kept and saved back as it came");
    }
}

// A project or preset from a later version in the same format, holding what this one does not
// know (new controls, choices, routes, effects, keys, more macros): what is known plays, the
// original is what saving hands back until something is changed here, and the player is told.
// A later version that says this one cannot read its data at all ("reader") is kept unread. And
// nothing this version writes is taken for a later version's.
void newerPartsKept()
{
    const auto pack = [] (const juce::var& v)
    {
        const juce::String json = juce::JSON::toString (v, true);
        juce::MemoryOutputStream out;
        out.write ("CNOI", 4);
        out.writeInt (1);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };
    const auto setKey = [] (const juce::var& v, const char* key, const juce::var& value) { v.getDynamicObject()->setProperty (key, value); };
    const auto withParam = [&] (juce::var v, const char* id, const juce::var& value) { setKey (v["params"], id, value); return v; };
    const auto withRoute = [&] (juce::var v, const char* src, const char* dst, const char* via)
    {
        juce::var m (new juce::DynamicObject());
        setKey (m, "src", src); setKey (m, "dst", dst); setKey (m, "amt", 0.5);
        if (via != nullptr) setKey (m, "via", via);
        v["mod"].getArray()->add (m);
        return v;
    };
    const auto longer = [&] (juce::var v, const char* key)
    {
        auto* a = v[key].getArray();
        a->add (a->getLast().isObject() ? juce::JSON::parse (juce::JSON::toString (a->getLast())) : a->getLast());
        return v;
    };

    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::var base = rig.proc.stateToVar (true);
    setKey (base, "name", "Partly Known");
    if (! base["seq"].isArray())                                      // (Init's patterns are the default, so not written)
    {
        juce::Array<juce::var> seq;
        for (int q = 0; q < cno::kNumSeqs; ++q)
        {
            juce::var pattern (new juce::DynamicObject());
            juce::Array<juce::var> steps;
            for (int i = 0; i < cno::kMaxSeqSteps; ++i) steps.add (0.0);
            setKey (pattern, "v", steps);
            seq.add (pattern);
        }
        setKey (base, "seq", seq);
    }
    expect (Patch::unknownParts (base).isEmpty(), "this version's own state holds nothing unknown");

    struct Variant { const char* what; juce::var data; };
    juce::var seqLonger = juce::JSON::parse (juce::JSON::toString (base));
    seqLonger["seq"].getArray()->getReference (0)["v"].getArray()->add (0.5);
    juce::var withRack = juce::JSON::parse (juce::JSON::toString (base));
    setKey (withRack, "later", juce::Array<juce::var> { "one", "two" });
    juce::var withFx = juce::JSON::parse (juce::JSON::toString (base));
    withFx["fx"].getArray()->add ("later_effect");
    const Variant variants[] = {
        { "a new key",                       withRack },
        { "a new control",                   withParam (juce::JSON::parse (juce::JSON::toString (base)), "macro9", 0.7) },
        { "a new choice",                    withParam (juce::JSON::parse (juce::JSON::toString (base)), "flt1_type", "Formant 9") },
        { "a route from a new source",       withRoute (juce::JSON::parse (juce::JSON::toString (base)), "macro9", "flt1_cutoff", nullptr) },
        { "a route through a new source",    withRoute (juce::JSON::parse (juce::JSON::toString (base)), "lfo1", "flt1_cutoff", "macro10") },
        { "a route to a new control",        withRoute (juce::JSON::parse (juce::JSON::toString (base)), "lfo1", "later_effect_size", nullptr) },
        { "a new effect",                    withFx },
        { "more macros",                     longer (juce::JSON::parse (juce::JSON::toString (base)), "macros") },
        { "more oscillators",                longer (juce::JSON::parse (juce::JSON::toString (base)), "osc") },
        { "more LFOs",                       longer (juce::JSON::parse (juce::JSON::toString (base)), "lfo") },
        { "more sequencer steps",            seqLonger },
    };
    for (const auto& v : variants)
    {
        expect (! Patch::unknownParts (v.data).isEmpty(), juce::String ("a state with ") + v.what + " is seen to hold something unknown");

        Rig r;
        r.proc.loadPreset (r.proc.presets.indexOf ("Acid Arp", {}));
        const juce::MemoryBlock future = pack (v.data);
        r.proc.setStateInformation (future.getData(), (int) future.getSize());
        for (int i = 0; i < 5; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);    // whatever follows a load on its own
        juce::MemoryBlock saved;
        r.proc.getStateInformation (saved);
        expect (r.proc.currentPatchName() == "Partly Known" && saved == future && r.proc.stateNotice().isNotEmpty(),
                juce::String ("a state with ") + v.what + " plays what is known, is saved back as it came, and has a notice to show");

        r.proc.setValue (cno::pid::AmpLevel, 0.4f);                                // an edit here
        r.proc.getStateInformation (saved);
        expect (saved != future && r.proc.stateNotice().isEmpty(), "... until something is changed here");
    }

    // a later version that says this one cannot read it: not played, kept as it came
    {
        juce::var unreadable = juce::JSON::parse (juce::JSON::toString (base));
        setKey (unreadable, "reader", 2);
        const juce::MemoryBlock future = pack (unreadable);
        Rig r;
        r.proc.loadPreset (r.proc.presets.indexOf ("Acid Arp", {}));
        r.proc.setStateInformation (future.getData(), (int) future.getSize());
        juce::MemoryBlock saved;
        r.proc.getStateInformation (saved);
        expect (r.proc.currentPatchName() == "Acid Arp" && saved == future && r.proc.stateNotice().isNotEmpty(),
                "a state whose \"reader\" is newer is not played, and is saved back as it came");
        juce::var stillRead = juce::JSON::parse (juce::JSON::toString (base));
        setKey (stillRead, "reader", 1);
        expect (Patch::unknownParts (stillRead).isEmpty() && ! Patch::needsNewerReader (stillRead), "\"reader\": 1 is this version's own");
    }

    // presets: what is known loads, and the window is told; a newer "reader" is refused
    {
        const juce::File folder = Library::presetDir().getParentDirectory().getChildFile ("Newer Parts");
        folder.deleteRecursively();
        folder.createDirectory();
        juce::var preset = withParam (juce::JSON::parse (juce::JSON::toString (base)), "macro9", 0.7);
        preset.getDynamicObject()->removeProperty ("session");
        const juce::File file = folder.getChildFile ("From Later" + PresetManager::fileExtension());
        file.replaceWithText (juce::JSON::toString (preset, true));
        Rig r;
        const int before = r.proc.loadNoticeCount();
        const juce::String error = r.proc.loadPresetFile (file);
        expect (error.isEmpty() && r.proc.currentPatchName() == "From Later" && r.proc.loadNoticeCount() == before + 1
                    && r.proc.loadNotice().isNotEmpty(),
                "a preset with a new control loads, and the window has a notice to show (" + error + ")");
        r.proc.loadPreset (r.proc.presets.indexOf ("Init", {}));
        expect (r.proc.loadNoticeCount() == before + 1, "a factory preset brings no notice");

        setKey (preset, "reader", 2);
        file.replaceWithText (juce::JSON::toString (preset, true));
        expect (r.proc.loadPresetFile (file).isNotEmpty() && r.proc.currentPatchName() == "Init", "a preset whose \"reader\" is newer is refused");
        folder.deleteRecursively();
    }

    // every factory sound, as a preset and as a session, holds nothing unknown
    Rig all;
    int flagged = 0;
    juce::String first;
    for (int i = 0; i < all.proc.presets.presets().size(); ++i)
    {
        if (! all.proc.presets.presets().getReference (i).factory)
            continue;
        all.proc.loadPreset (i);
        for (const bool session : { false, true })
            if (const auto unknown = Patch::unknownParts (all.proc.stateToVar (session)); ! unknown.isEmpty())
            {
                if (flagged++ == 0)
                    first = all.proc.currentPatchName() + ": " + unknown.joinIntoString (", ");
            }
    }
    expect (flagged == 0, "no factory sound is taken for a newer version's (" + juce::String (flagged) + "; " + first + ")");
}

// The same for the parts that were not looked at: the other side of A/B (a whole sound, in
// "session") and the rack (only the older "fx" list was). A new control on the other side was
// rebuilt away, a side that needed a newer reader was dropped whole, and a new effect in the rack
// alone was left out, each without a word, and the next save wrote the project without it. With
// either side playing, as the packed state a host saves and as plain text.
void newerPartsElsewhereKept()
{
    const auto packed = [] (const juce::var& v, bool binary)
    {
        const juce::String json = juce::JSON::toString (v, true);
        juce::MemoryOutputStream out;
        if (! binary)
        {
            out.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
            return out.getMemoryBlock();
        }
        out.write ("CNOI", 4);
        out.writeInt (1);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };
    const auto copyOf = [] (const juce::var& v) { return juce::JSON::parse (juce::JSON::toString (v)); };

    // a project with both sides: "Playing Side" (Init) plays, "Other Side" (Acid Arp) is kept
    juce::var base;
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
        rig.proc.copyToOtherSide();
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        base = rig.proc.stateToVar (true);
        base.getDynamicObject()->setProperty ("name", "Playing Side");
        base["session"]["compare"]["other"].getDynamicObject()->setProperty ("name", "Other Side");
    }
    expect (Patch::unknownParts (base).isEmpty() && Patch::unknownParts (base["session"]["compare"]["other"]).isEmpty()
                && base["rack"].isArray() && base["session"]["compare"]["other"]["rack"].isArray(),
            "(a project with two sides, each with a rack, and nothing unknown in either)");

    struct Variant { const char* what; std::function<void (juce::var&)> change; bool otherPlays; };
    const Variant variants[] = {
        { "a new control on the side playing",          [] (juce::var& v) { v["params"].getDynamicObject()->setProperty ("future_control", 2); }, true },
        { "a new control on the other side alone",      [] (juce::var& v) { v["session"]["compare"]["other"]["params"].getDynamicObject()->setProperty ("future_control", 2); }, true },
        { "a new key on the other side alone",          [] (juce::var& v) { v["session"]["compare"]["other"].getDynamicObject()->setProperty ("future_control", 2); }, true },
        { "another side that needs a newer reader",     [] (juce::var& v) { v["session"]["compare"]["other"].getDynamicObject()->setProperty ("reader", 2); }, false },
        { "a new effect in the rack alone",             [] (juce::var& v) { v["rack"].getArray()->set (0, "future_effect"); }, true },
        { "a ninth effect slot in the rack",            [] (juce::var& v)
                                                        {
                                                            auto* r = v["rack"].getArray();     // (effects this version has, one slot more than it has)
                                                            for (int fx = 0; fx < cno::Fx::Count && r->size() <= cno::kRackSlots; ++fx)
                                                                if (! r->contains (juce::var (cno::fxId (fx))))
                                                                    r->add (cno::fxId (fx));
                                                        }, true },
        { "a new effect in the other side's rack",      [] (juce::var& v) { v["session"]["compare"]["other"]["rack"].getArray()->set (0, "future_effect"); }, true },
    };
    for (const auto& variant : variants)
        for (const bool playingB : { false, true })
            for (const bool binary : { true, false })
            {
                juce::var data = copyOf (base);
                data["session"]["compare"].getDynamicObject()->setProperty ("playing", playingB ? "B" : "A");
                variant.change (data);
                const juce::MemoryBlock future = packed (data, binary);
                const juce::String what = juce::String ("a project with ") + variant.what + (playingB ? ", B playing, " : ", A playing, ")
                                        + (binary ? "as the host saves it" : "as plain text");

                Rig r;
                r.proc.loadPreset (r.proc.presets.indexOf ("Init", {}));
                r.proc.setStateInformation (future.getData(), (int) future.getSize());
                for (int i = 0; i < 5; ++i)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
                juce::MemoryBlock saved;
                r.proc.getStateInformation (saved);
                // (with no other side to switch to, the one playing is shown as A, as before)
                const bool sidesRight = r.proc.currentPatchName() == "Playing Side" && r.proc.compareSlot() == (playingB && variant.otherPlays ? 1 : 0)
                                     && r.proc.hasOtherSound() == variant.otherPlays
                                     && (! variant.otherPlays || r.proc.otherSoundName() == "Other Side");
                expect (sidesRight && saved == future && r.proc.stateNotice().isNotEmpty(),
                        what + ": the side this version can read plays, the project is saved back as it came, and there is a notice ("
                            + r.proc.currentPatchName() + ", other " + r.proc.otherSoundName() + ", same bytes " + juce::String ((int) (saved == future)) + ")");

                // saved and opened again, still: nothing lost on the way
                Rig again;
                again.proc.setStateInformation (saved.getData(), (int) saved.getSize());
                juce::MemoryBlock twice;
                again.proc.getStateInformation (twice);
                expect (twice == future && again.proc.stateNotice().isNotEmpty(), what + ": opened again and saved, it is still as it came");

                // the first change made here is the player's: from then on this version's sound is saved
                r.proc.setValue (cno::pid::AmpLevel, 0.4f);
                r.proc.getStateInformation (saved);
                Rig after;
                after.proc.setStateInformation (saved.getData(), (int) saved.getSize());
                expect (saved != future && r.proc.stateNotice().isEmpty() && after.proc.stateNotice().isEmpty()
                            && std::abs (after.proc.value (cno::pid::AmpLevel) - 0.4f) < 1.0e-3f,
                        what + ": after a change here the sound as it is here is saved, and reads back without a notice");
            }

    // a preset with a new effect in its rack alone says, as it loads, that saving over it loses it
    {
        const juce::File folder = Library::presetDir().getParentDirectory().getChildFile ("Newer Rack");
        folder.deleteRecursively();
        folder.createDirectory();
        juce::var preset = copyOf (base);
        preset.getDynamicObject()->removeProperty ("session");
        preset["rack"].getArray()->set (0, "future_effect");
        const juce::File file = folder.getChildFile ("Later Rack" + PresetManager::fileExtension());
        file.replaceWithText (juce::JSON::toString (preset, true));
        Rig r;
        const int before = r.proc.loadNoticeCount();
        const juce::String error = r.proc.loadPresetFile (file);
        expect (error.isEmpty() && r.proc.loadNoticeCount() == before + 1 && r.proc.loadNotice().contains ("newer version"),
                "a preset with a new effect in its rack loads, and the window is told that saving over it would lose it (" + r.proc.loadNotice() + ")");
        folder.deleteRecursively();
    }
}

// A tuning chosen in a project from a later version (one kept to be saved back as it came) is a
// change of the player's like any other: it is saved. It is no step of undo, and what decided
// whether to save the original counted only undo steps and whole sounds: the scale was played,
// the sound marked changed, and the save handed back the old bytes, without it.
void tuningKeptInNewerProject()
{
    const auto pack = [] (const juce::var& v)
    {
        const juce::String json = juce::JSON::toString (v, true);
        juce::MemoryOutputStream out;
        out.write ("CNOI", 4);
        out.writeInt (1);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };
    const juce::String seven = "Seven\n 7\n200.0\n400.0\n500.0\n700.0\n900.0\n1100.0\n2/1\n";
    const juce::String whiteKeys = "! white keys\n12\n0\n127\n60\n69\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n";

    juce::var plainProject, tunedProject;
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        plainProject = rig.proc.stateToVar (true);
        expect (rig.proc.setScale (seven, "Seven").isEmpty() && rig.proc.setKeyMap (whiteKeys, "White keys").isEmpty(), "(a scale and a mapping)");
        tunedProject = rig.proc.stateToVar (true);
    }
    for (auto* v : { &plainProject, &tunedProject })
    {
        v->getDynamicObject()->setProperty ("future_control", 2);          // a later version's: kept as it came
        (*v)["session"].getDynamicObject()->setProperty ("modified", false);  // (as saved untouched)
    }

    struct Step { const char* what; bool fromTuned; std::function<juce::String (CnoidalProcessor&)> change;
                  std::function<bool (CnoidalProcessor&)> reopened; };
    const Step steps[] = {
        { "a scale chosen",        false, [&] (CnoidalProcessor& p) { return p.setScale (seven, "NewScale"); },
                                          [] (CnoidalProcessor& p) { return p.scaleName() == "NewScale"; } },
        { "a mapping chosen",      true,  [&] (CnoidalProcessor& p) { return p.setKeyMap ("! all\n0\n0\n127\n60\n69\n440.0\n7\n", "All Keys"); },
                                          [] (CnoidalProcessor& p) { return p.keyMapName() == "All Keys" && p.scaleName() == "Seven"; } },
        { "the scale reset",       true,  [] (CnoidalProcessor& p) { p.resetScale(); return juce::String(); },
                                          [] (CnoidalProcessor& p) { return p.scaleName().isEmpty(); } },
        { "the mapping reset",     true,  [] (CnoidalProcessor& p) { p.resetKeyMap(); return juce::String(); },
                                          [] (CnoidalProcessor& p) { return p.keyMapName().isEmpty() && p.scaleName() == "Seven"; } },
    };
    for (const auto& step : steps)
    {
        const juce::MemoryBlock future = pack (step.fromTuned ? tunedProject : plainProject);
        Rig rig;
        rig.proc.setStateInformation (future.getData(), (int) future.getSize());
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        expect (saved == future && rig.proc.stateNotice().isNotEmpty() && ! rig.proc.isModified(),
                juce::String ("(") + step.what + ": the project, untouched, is saved back as it came, unchanged)");

        const juce::String error = step.change (rig.proc);
        rig.proc.getStateInformation (saved);
        Rig again;
        again.proc.setStateInformation (saved.getData(), (int) saved.getSize());
        expect (error.isEmpty() && rig.proc.isModified() && saved != future && rig.proc.stateNotice().isEmpty() && step.reopened (again.proc),
                juce::String (step.what) + " in a later version's project is marked changed and saved, and is there when the project is opened again ("
                    + error + ", same bytes " + juce::String ((int) (saved == future)) + ", scale \"" + again.proc.scaleName()
                    + "\", mapping \"" + again.proc.keyMapName() + "\")");
    }
}

// A preset, the settings or a sample that is not a plain file: a pipe nobody writes to, a link to a
// device that never ends. Their size reads as 0, so the size limits never stopped them: the pipe
// held whatever read it for good (the preset loader, or the message thread for a preset dropped on
// the window), and /dev/zero filled memory at about 3 GB a second. Now neither is listed or read.
void specialFiles()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    Rig rig;
    const juce::File folder = Library::presetDir().getChildFile ("Special");
    folder.deleteRecursively();
    folder.createDirectory();
    Library::sampleDir().createDirectory();
    const juce::File pipe = folder.getChildFile ("Pipe" + PresetManager::fileExtension());
    const juce::File samplePipe = Library::sampleDir().getChildFile ("Pipe.wav");
    const juce::File sclPipe = folder.getChildFile ("Pipe.scl");
    const juce::File settingsFile = settings::file();
    const juce::String settingsBefore = settingsFile.existsAsFile() ? settingsFile.loadFileAsString() : juce::String();
    settingsFile.getParentDirectory().createDirectory();
    settingsFile.deleteFile();
    for (const juce::File& f : { pipe, samplePipe, settingsFile, sclPipe })
        ::mkfifo (f.getFullPathName().toRawUTF8(), 0600);

    // How long a call took, with a pipe it may wait on let go after two seconds (opened for
    // writing and closed, which ends the reader's wait): a call that waits fails the check, and
    // does not hang the run.
    const auto timed = [] (const juce::File& fifo, const std::function<void()>& call)
    {
        std::atomic<bool> done { false };
        std::thread watchdog ([&]
        {
            for (int waited = 0; waited < 2000 && ! done.load(); waited += 10)
                juce::Thread::sleep (10);
            while (! done.load())
            {
                const int handle = ::open (fifo.getFullPathName().toRawUTF8(), O_WRONLY | O_NONBLOCK);
                if (handle >= 0)
                    ::close (handle);
                juce::Thread::sleep (10);
            }
        });
        const double start = juce::Time::getMillisecondCounterHiRes();
        call();
        const double ms = juce::Time::getMillisecondCounterHiRes() - start;
        done.store (true);
        watchdog.join();
        return ms;
    };
    const double quick = test::timeLimit (1000.0);
    bool pipesRefused = true;
    const auto check = [&] (bool ok, double ms, const juce::String& what)
    {
        expect (ok && ms < quick, what + " (" + juce::String (ms, 0) + " ms)");
        pipesRefused = pipesRefused && ok && ms < quick;
    };

    rig.proc.presets.rescan();
    check (rig.proc.presets.indexOf ("Pipe", "Special") < 0, 0.0, "a pipe named like a preset is not listed");

    juce::String error;
    double ms = timed (pipe, [&] { error = rig.proc.loadPresetFile (pipe); });
    check (error.isNotEmpty(), ms, "a pipe dropped on the window as a preset is refused at once: " + error);

    PresetInfo info;
    info.factory = false;
    info.name = "Pipe";
    info.category = "Special";
    info.file = pipe;
    juce::var loaded;
    ms = timed (pipe, [&] { error = {}; loaded = rig.proc.presets.load (info, error); });
    check (loaded.isVoid() && error.isNotEmpty(), ms, "the preset loader refuses it at once: " + error);

    cno::SamplePtr sample;
    ms = timed (samplePipe, [&] { error = {}; sample = Library::instance().sampleFromFile (samplePipe, error); });
    check (sample == nullptr && error.isNotEmpty(), ms, "so does the sample reader: " + error);

    float scale = 0.0f;
    ms = timed (settingsFile, [&] { scale = settings::windowScale(); });
    check (std::isfinite (scale) && scale > 0.0f, ms, "and a settings file that is a pipe reads as no settings");

    ms = timed (sclPipe, [&] { error = rig.proc.loadTuningFile (sclPipe); });
    check (error.isNotEmpty() && rig.proc.scaleName().isEmpty(), ms, "a pipe chosen as a Scala scale is refused at once: " + error);

    // A link to a device that never ends, tried only once the pipes have been refused: without
    // that, reading it runs the computer out of memory.
    if (pipesRefused)
    {
        const juce::File endless = folder.getChildFile ("Endless" + PresetManager::fileExtension());
        const juce::File endlessSample = Library::sampleDir().getChildFile ("Endless.wav");
        ::symlink ("/dev/zero", endless.getFullPathName().toRawUTF8());
        ::symlink ("/dev/zero", endlessSample.getFullPathName().toRawUTF8());
        rig.proc.presets.rescan();
        expect (rig.proc.presets.indexOf ("Endless", "Special") < 0, "a link to /dev/zero named like a preset is not listed");
        error = rig.proc.loadPresetFile (endless);
        expect (error.isNotEmpty(), "nor read when dropped on the window: " + error);
        info.name = "Endless";
        info.file = endless;
        error = {};
        expect (rig.proc.presets.load (info, error).isVoid() && error.isNotEmpty(), "nor by the preset loader: " + error);
        error = {};
        expect (Library::instance().sampleFromFile (endlessSample, error) == nullptr, "nor as a sample: " + error);
        endlessSample.deleteFile();
        for (const char* type : { "scl", "kbm" })
        {
            const juce::File endlessTuning = folder.getChildFile ("Endless." + juce::String (type));
            ::symlink ("/dev/zero", endlessTuning.getFullPathName().toRawUTF8());
            error = rig.proc.loadTuningFile (endlessTuning);
            expect (error.isNotEmpty() && rig.proc.scaleName().isEmpty() && rig.proc.keyMapName().isEmpty(),
                    "nor as a ." + juce::String (type) + " tuning file: " + error);
        }
    }

    samplePipe.deleteFile();
    settingsFile.deleteFile();
    if (settingsBefore.isNotEmpty())
        settingsFile.replaceWithText (settingsBefore);
    folder.deleteRecursively();
    rig.proc.presets.rescan();
   #endif
}

// Import wavetable... in the window. The file used to be copied into the Wavetables folder first,
// on the message thread, whatever it was: a file of gigabytes stopped the host while it copied, a
// pipe with a wave file's name stopped it for good, and a file that was then refused stayed in the
// folder, offered in the list and failing each time. Now it is checked and read first, on a thread
// of its own, and only a file that was taken is kept.
void wavetableImport()
{
    Rig rig;
    const juce::File outside = runTemp().getChildFile ("Wavetable import");
    outside.createDirectory();
    const juce::File folder = Library::wavetableDir();
    folder.deleteRecursively();
    const auto listed = [&]                                     // hidden files too (a copy on its way)
    {
        juce::StringArray names;
        for (const auto& f : folder.findChildFiles (juce::File::findFilesAndDirectories, false))
            names.add (f.getFileName());
        names.sort (true);
        return names.joinIntoString (", ");
    };
    const auto msSince = [] (double start) { return juce::Time::getMillisecondCounterHiRes() - start; };

    // a table from outside the folder: taken, and kept there as it was
    const juce::File good = outside.getChildFile ("Eight Cycles.wav");
    writeWav (good, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);
    auto imported = Library::instance().importTableFile (good);
    expect (imported.table != nullptr && imported.table->numFrames() == 8 && imported.error.isEmpty(),
            "a file of eight 2048-sample cycles is taken as a wavetable of eight frames: " + imported.error);
    expect (imported.kept == folder.getChildFile ("Eight Cycles.wav") && imported.kept.hasIdenticalContentTo (good) && listed() == "Eight Cycles.wav",
            "and a copy is kept in the Wavetables folder, with nothing else there: " + listed());
    imported = Library::instance().importTableFile (good);
    expect (imported.table != nullptr && imported.kept == juce::File() && listed() == "Eight Cycles.wav",
            "the same file again is taken, and not copied a second time: " + listed());

    // refused at once, each with a reason, and nothing left in the folder
    const juce::File junk = outside.getChildFile ("Not Audio.wav");
    junk.replaceWithText ("this is not audio");
    const juce::File huge = outside.getChildFile ("Huge.wav");
    writeWav (huge, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);
    {
        juce::FileOutputStream out (huge);                      // (a file with a hole: no time or disk to write it)
        out.setPosition (Library::kMaxTableFileBytes);
        out.writeByte (0);
    }
    const juce::File directory = outside.getChildFile ("Folder.wav");
    directory.createDirectory();
    for (const juce::File& f : { junk, huge, directory, outside.getChildFile ("Missing.wav") })
    {
        const double start = juce::Time::getMillisecondCounterHiRes();
        imported = Library::instance().importTableFile (f);
        const double ms = msSince (start);
        expect (imported.table == nullptr && imported.error.isNotEmpty() && imported.kept == juce::File() && listed() == "Eight Cycles.wav"
                 && ms < test::timeLimit (500.0),
                f.getFileName() + " is refused at once, and leaves nothing in the folder: " + imported.error + " (" + juce::String (ms, 0) + " ms)");
        if (f == huge)
            expect (huge.getSize() > Library::kMaxTableFileBytes && imported.error.contains ("too large"),
                    "one over " + juce::String (Library::kMaxTableFileBytes / (1024 * 1024)) + " MB is refused for its size, before it is read");
    }

   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    {
        // a pipe nobody writes to, with a wave file's name: let go after two seconds (opened for
        // writing and closed) if the import waits on it, so that a wait fails the check and does
        // not hang the run
        const juce::File pipe = outside.getChildFile ("Pipe.wav");
        ::mkfifo (pipe.getFullPathName().toRawUTF8(), 0600);
        std::atomic<bool> done { false };
        std::thread watchdog ([&]
        {
            for (int waited = 0; waited < 2000 && ! done.load(); waited += 10)
                juce::Thread::sleep (10);
            while (! done.load())
            {
                const int handle = ::open (pipe.getFullPathName().toRawUTF8(), O_WRONLY | O_NONBLOCK);
                if (handle >= 0)
                    ::close (handle);
                juce::Thread::sleep (10);
            }
        });
        const double start = juce::Time::getMillisecondCounterHiRes();
        imported = Library::instance().importTableFile (pipe);
        const double ms = msSince (start);
        done.store (true);
        watchdog.join();
        expect (imported.table == nullptr && imported.error.isNotEmpty() && listed() == "Eight Cycles.wav" && ms < test::timeLimit (1000.0),
                "a pipe with a wave file's name is refused at once, and nothing of it is kept: " + imported.error + " (" + juce::String (ms, 0) + " ms)");
        pipe.deleteFile();
    }
   #endif

    // as the window imports: on another thread, the oscillator getting the table once it is read
    folder.deleteRecursively();
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const auto importSoon = [&] (const juce::File& f, double& askedMs)
    {
        juce::String result = "(not yet)";
        const double start = juce::Time::getMillisecondCounterHiRes();
        rig.proc.importWavetableSoon (0, f, [&result] (const juce::String& error) { result = error; });
        askedMs = msSince (start);
        for (int waited = 0; waited < 10000 && result == "(not yet)"; waited += 10)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        return result;
    };
    double asked = 0.0;
    juce::String result = importSoon (good, asked);
    expect (result.isEmpty() && asked < test::timeLimit (20.0) && rig.proc.patch().osc[0].table == "user:Eight Cycles"
             && listed() == "Eight Cycles.wav",
            "a wavetable imported from the window is read and kept on another thread (the window waited " + juce::String (asked, 1)
                + " ms), and the oscillator plays it: " + rig.proc.patch().osc[0].table + "; " + result);
    expect (rig.proc.undoName() == "Osc A Wavetable" && rig.proc.undo() && rig.proc.patch().osc[0].table != "user:Eight Cycles",
            "and it is one step of undo (" + rig.proc.undoName() + ")");
    result = importSoon (huge, asked);
    expect (result.contains ("too large") && rig.proc.patch().osc[0].table != "user:Eight Cycles" && listed() == "Eight Cycles.wav",
            "a file the window imports that is refused says why, and changes nothing: " + result);

    folder.deleteRecursively();
    outside.deleteRecursively();
}

// The preset folder is read one category folder deep and no further: two links that loop back
// (a -> ., b -> .) used to make the scan walk an ever-growing tree; a preset deeper down is not listed.
void presetScanStaysShallow()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    Rig rig;
    const juce::File root = Library::presetDir();
    const juce::File loops = root.getChildFile ("Loops");
    loops.createDirectory();
    ::symlink (".", loops.getChildFile ("a").getFullPathName().toRawUTF8());
    ::symlink (".", loops.getChildFile ("b").getFullPathName().toRawUTF8());
    const juce::String text = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Assets/Presets/Templates - Init.cnopreset").loadFileAsString();
    root.getChildFile ("Shallow/Shown.cnopreset").create();
    root.getChildFile ("Shallow/Shown.cnopreset").replaceWithText (text);
    root.getChildFile ("Shallow/Deeper/Hidden.cnopreset").create();
    root.getChildFile ("Shallow/Deeper/Hidden.cnopreset").replaceWithText (text);

    std::atomic<bool> finished { false };
    std::thread scan ([&] { rig.proc.presets.rescan(); finished.store (true); });
    for (int i = 0; i < 1000 && ! finished.load(); ++i)
        juce::Thread::sleep (10);
    if (! finished.load())
    {
        std::cout << "FAIL  the preset scan had not finished after 10 seconds (two links looping back in the preset folder)" << std::endl;
        std::_Exit (1);                                                     // (the scan cannot be stopped)
    }
    scan.join();
    expect (rig.proc.presets.indexOf ("Shown", "Shallow") >= 0 && rig.proc.presets.indexOf ("Hidden", "Deeper") < 0
                && rig.proc.presets.indexOf ("Hidden", "Shallow") < 0,
            "the preset folder is read one category folder deep, and two links looping back do not hold it up");
    loops.getChildFile ("a").deleteFile();
    loops.getChildFile ("b").deleteFile();
    loops.deleteRecursively();
    root.getChildFile ("Shallow").deleteRecursively();
    rig.proc.presets.rescan();
   #else
    std::cout << "SKIP  preset-scan-shallow: needs symbolic links" << std::endl;
   #endif
}

// The settings folder cannot be written (a full disk, a host that may not write there): a controller
// learned or forgotten still takes effect for as long as the program runs, instead of the old file
// being read straight back over it.
void controllersWithoutSettingsFile()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    Rig rig;
    auto& map = ControllerMap::shared();
    const int a = cno::filterParam (0, cno::FltP::Cutoff), b = cno::filterParam (0, cno::FltP::Res);
    map.forgetAll();
    map.assign (40, a);                                                     // the file exists and holds 40
    const juce::File folder = settings::file().getParentDirectory();
    struct stat was {};
    const bool canTry = settings::file().existsAsFile() && ::stat (folder.getFullPathName().toRawUTF8(), &was) == 0
                        && ::chmod (folder.getFullPathName().toRawUTF8(), 0555) == 0;
    map.assign (41, b);
    const bool learned = map.paramFor (41) == b;
    map.forget (a);
    const bool forgotten = map.paramFor (40) < 0 && map.paramFor (41) == b;
    if (canTry)
        ::chmod (folder.getFullPathName().toRawUTF8(), was.st_mode & 07777);
    expect (canTry && learned && forgotten, "with the settings folder not writable, a controller learned or forgotten still takes effect");
    map.forgetAll();
   #else
    std::cout << "SKIP  controllers-without-file: needs POSIX file permissions" << std::endl;
   #endif
}

// Two programs using the same settings file (a host and the standalone application): an assignment
// made in one is not wiped out by the other's next one, and the other picks it up.
void settingsFromTwoPrograms()
{
    Rig rig;
    auto& map = ControllerMap::shared();
    const int mine = cno::filterParam (0, cno::FltP::Res), theirs = cno::filterParam (1, cno::FltP::Cutoff);
    map.forget (mine);
    map.forget (theirs);

    // the other program assigns controller 30, writing the file itself
    {
        juce::var all = juce::JSON::parse (settings::file().loadFileAsString());
        if (! all.isObject()) all = juce::var (new juce::DynamicObject());
        auto* controllers = all.getProperty ("controllers", {}).getDynamicObject();
        juce::var fresh (controllers != nullptr ? controllers->clone().release() : new juce::DynamicObject());
        fresh.getDynamicObject()->setProperty ("30", juce::String (cno::paramInfo (theirs).id));
        all.getDynamicObject()->setProperty ("controllers", fresh);
        juce::Thread::sleep (20);                                          // (a different modification time)
        settings::file().replaceWithText (juce::JSON::toString (all, false));
    }

    // this one learns controller 31
    rig.proc.learnController (mine);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 31, 64), 0);
    rig.block (midi);
    rig.proc.serviceControllers();

    const auto file = settings::controllers();
    expect (file.count (30) == 1 && file.count (31) == 1, "an assignment another program wrote is kept when this one learns another ("
                + juce::String ((int) file.size()) + " in the file)");
    juce::Thread::sleep (1100);
    rig.proc.serviceControllers();                                          // (it looks at the file once a second)
    expect (map.paramFor (30) == theirs && map.paramFor (31) == mine, "... and this program follows it too");
    map.forget (mine);
    map.forget (theirs);
}

// A setting is written only holding the lock beside the settings file. A lock that could not be
// opened, or that another program held past the wait, was written through anyway (over that
// program's change), and the wait for it had no end. Now: not written, within a bounded time, and
// the other settings in the file stay as they were.
void settingsLockHonoured()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    const juce::File f = settings::file();
    const juce::File lockFile = f.getSiblingFile ("Settings.lock");
    const juce::String before = f.existsAsFile() ? f.loadFileAsString() : juce::String();
    f.getParentDirectory().createDirectory();
    f.replaceWithText ("{\"author\": \"Before\", \"nightChart\": true, \"windowScale\": 1.3}");
    const auto authorOnDisk = [&f] { return juce::JSON::parse (f.loadFileAsString())["author"].toString(); };
    const auto othersKept = [&f] { const auto v = juce::JSON::parse (f.loadFileAsString()); return (bool) v["nightChart"] && std::abs ((double) v["windowScale"] - 1.3) < 1.0e-9; };
    const auto holdLock = [&lockFile]
    {
        const int fd = ::open (lockFile.getFullPathName().toRawUTF8(), O_RDWR | O_CREAT, 0600);
        return fd >= 0 && ::flock (fd, LOCK_EX) == 0 ? fd : -1;
    };

    // another program holds the lock throughout: nothing is written, and the wait ends
    {
        const int other = holdLock();
        const double start = juce::Time::getMillisecondCounterHiRes();
        settings::setAuthor ("During");
        const double waited = juce::Time::getMillisecondCounterHiRes() - start;
        expect (other >= 0 && authorOnDisk() == "Before" && othersKept() && waited < test::timeLimit (5000.0 + 4000.0),
                "with another program holding the settings lock, a setting is not written over its change, and the wait ends ("
                    + juce::String (waited / 1000.0, 1) + " s, author \"" + authorOnDisk() + "\")");
        if (other >= 0) ::close (other);
    }

    // ... and lets it go a moment later: the setting is written then
    {
        const int other = holdLock();
        std::thread letGo ([other] { juce::Thread::sleep (300); if (other >= 0) ::close (other); });
        settings::setAuthor ("After");
        letGo.join();
        expect (authorOnDisk() == "After" && othersKept(), "with the lock let go a moment later, the setting is written, and the other settings stay");
    }

    // a lock that cannot be opened at all: nothing is written
    {
        lockFile.deleteFile();
        const juce::File nowhere = f.getSiblingFile ("no such folder").getChildFile ("Settings.lock");
        expect (juce::File::createSymbolicLink (lockFile, nowhere.getFullPathName(), true), "(the settings lock is a link to nowhere)");
        settings::setAuthor ("Unlocked");
        const bool mapWritten = settings::updateControllers ([] (std::map<int, juce::String>& m) { m[20] = "macro1"; });
        expect (authorOnDisk() == "After" && ! mapWritten && othersKept() && settings::controllers().count (20) == 0,
                "a settings lock that cannot be opened: nothing is written (author \"" + authorOnDisk() + "\")");
        lockFile.deleteFile();
        settings::setAuthor ("Again");
        expect (authorOnDisk() == "Again", "and once it can be, settings are written again");
    }

    lockFile.deleteFile();
    if (before.isNotEmpty()) f.replaceWithText (before); else f.deleteFile();
   #endif
}

// Samples come from the user's samples folder and nowhere else: a file imported from elsewhere is
// copied there and named by where it is in it, and a sound naming any other place finds nothing.
void samplePaths()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Basic Sampler", "Templates"));
    const juce::File outside = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cnoidal-outside-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt()));
    outside.createDirectory();
    const juce::File wav = outside.getChildFile ("Outside Pad C3.wav");
    writeWav (wav, 48000u, 1, 16, 96000u, 96000);

    // imported from elsewhere: copied in, and named by where it is in the samples folder
    expect (rig.proc.importSample (0, wav).isEmpty(), "(a sample from outside the samples folder is imported)");
    const juce::String reference = rig.proc.patch().osc[0].sample;
    const juce::File kept = Library::sampleDir().getChildFile (wav.getFileName());
    const juce::String saved = juce::JSON::toString (rig.proc.stateToVar (true), true);
    expect (reference == "sample:" + wav.getFileName() && kept.hasIdenticalContentTo (wav) && ! saved.contains (outside.getFullPathName())
                && ! saved.contains (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName()),
            "a sample from elsewhere is copied into the samples folder, and the sound names it there, with no full path anywhere (" + reference + ")");
    expect (rig.proc.importSample (0, wav).isEmpty() && Library::sampleDir().findChildFiles (juce::File::findFiles, false).size() == 1,
            "importing the same file again uses the same copy");
    outside.getChildFile ("other").createDirectory();
    writeWav (outside.getChildFile ("other").getChildFile (wav.getFileName()), 48000u, 1, 16, 48000u, 48000);
    expect (rig.proc.importSample (1, outside.getChildFile ("other").getChildFile (wav.getFileName())).isEmpty()
                && rig.proc.patch().osc[1].sample == "sample:Outside Pad C3 2.wav",
            "a different file of the same name gets a name of its own (" + rig.proc.patch().osc[1].sample + ")");

    // a sound that names any other place
    const auto named = [&] (const juce::String& ref)
    {
        juce::var v = rig.proc.stateToVar (false);
        if (auto* oscs = v["osc"].getArray())
            oscs->getReference (0).getDynamicObject()->setProperty ("sample", ref);
        rig.proc.applyState (v, true);
        return rig.proc.missingSample (0);
    };
    for (const juce::String& ref : { "file:" + wav.getFullPathName(), juce::String ("sample:../../x.wav"), juce::String ("sample:/etc/hosts"),
                                     juce::String ("sample:~/x.wav"), juce::String ("sample:a/../../x.wav"), juce::String ("file:~/x.wav") })
        expect (named (ref).isNotEmpty(), "a sound naming a sample outside the samples folder finds nothing there: " + ref);
    expect (named ("file:" + kept.getFullPathName()).isEmpty(), "an older sound naming a file in the samples folder by its full path still finds it");
    expect (named ("sample:" + wav.getFileName()).isEmpty(), "and a sound naming it by its place in the folder finds it");

    // found again: the missing one is imported, and with it the sound is whole
    named ("file:" + wav.getFullPathName());
    expect (rig.proc.importSample (0, wav).isEmpty() && rig.proc.missingSample (0).isEmpty(), "a missing sample is found again by importing it");

    outside.deleteRecursively();
    Library::sampleDir().deleteRecursively();
}

// Presets and the files they name, without the window waiting: the user folder is read the first
// time the list is wanted, not when the plug-in is made; only a category's folder is looked in;
// and a preset loaded from the window has its sample files read on another thread first.
void presetLoading()
{
    const juce::File root = Library::presetDir();
    root.getChildFile ("Later").createDirectory();
    {
        CnoidalProcessor proc;                                          // made first ...
        root.getChildFile ("Later").getChildFile ("Made Later" + PresetManager::fileExtension()).replaceWithText ("{}");
        root.getChildFile ("Later").getChildFile ("Deeper").createDirectory();
        root.getChildFile ("Later").getChildFile ("Deeper").getChildFile ("Too Deep" + PresetManager::fileExtension()).replaceWithText ("{}");
        expect (proc.presets.indexOf ("Made Later", "Later", true) >= 0, "the user folder is read when the list is first wanted, not when the plug-in is made");
        expect (proc.presets.indexOf ("Too Deep", {}, true) < 0, "only a category's own folder is looked in");
    }
    root.getChildFile ("Later").deleteRecursively();

    // a preset with a long sample of the user's own
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Basic Sampler", "Templates"));
    const juce::File wav = runTemp().getChildFile ("cnoidal-long-sample.wav");
    {
        juce::AudioBuffer<float> audio (2, 48000 * 60);
        for (int i = 0; i < audio.getNumSamples(); ++i) audio.setSample (0, i, std::sin ((float) i * 0.05f) * 0.5f), audio.setSample (1, i, audio.getSample (0, i));
        juce::WavAudioFormat format;
        wav.deleteFile();
        std::unique_ptr<juce::OutputStream> out (wav.createOutputStream());
        if (auto writer = format.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
            writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    }
    expect (rig.proc.importSample (0, wav).isEmpty() && rig.proc.saveUserPreset ("Long Sample", "Loading", "").isEmpty(), "(a preset with a long sample of the user's own)");
    const int index = rig.proc.presets.indexOf ("Long Sample", "Loading", true);
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));

    // nothing holds the sample now: loading the preset reads it from disk
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    const double start = juce::Time::getMillisecondCounterHiRes();
    juce::String result = "(not yet)";
    rig.proc.loadPresetSoon (index, [&result] (const juce::String& error) { result = error; });
    const double asked = juce::Time::getMillisecondCounterHiRes() - start;
    const bool notYet = rig.proc.currentPatchName() == "Init";
    for (int waited = 0; waited < 10000 && result == "(not yet)"; waited += 10)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    const double done = juce::Time::getMillisecondCounterHiRes() - start;
    expect (asked < test::timeLimit (20.0) && notYet && result.isEmpty() && rig.proc.currentPatchName() == "Long Sample" && rig.proc.missingSample (0).isEmpty(),
            "a preset loaded from the window reads its sample on another thread: the window waited " + juce::String (asked, 1) + " ms of the "
                + juce::String (juce::roundToInt (done)) + " the load took");

    juce::File (wav).deleteFile();
    root.getChildFile ("Loading").deleteRecursively();
    Library::sampleDir().deleteRecursively();

    // The preset arrows and a preset that cannot be loaded: the arrow says why, and the next press
    // goes on past it (it used to try the same file for ever, saying nothing).
    {
        for (const char* name : { "Step A", "Step B", "Step C" })
            expect (rig.proc.saveUserPreset (name, "Stepping", "").isEmpty(), juce::String ("(a user preset ") + name + ")");
        const int a = rig.proc.presets.indexOf ("Step A", "Stepping", true), b = rig.proc.presets.indexOf ("Step B", "Stepping", true),
                  c = rig.proc.presets.indexOf ("Step C", "Stepping", true);
        expect (a >= 0 && b == a + 1 && c == b + 1, "(three presets side by side in the list)");
        if (b > 0)
            rig.proc.presets.presets().getReference (b).file.replaceWithText ("{ \"this is\": \"not a preset\" ");
        rig.proc.loadPreset (a);

        const auto step = [&rig] (int direction)
        {
            juce::String said = "(not yet)";
            rig.proc.stepPresetSoon (direction, [&said] (const juce::String& error) { said = error; });
            for (int waited = 0; waited < 5000 && said == "(not yet)"; waited += 10)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            return said;
        };
        const juce::String first = step (1);
        expect (first.isNotEmpty() && rig.proc.currentPatchName() == "Step A", "the arrow onto a preset that cannot be loaded says so, and the sound stays (" + first + ")");
        const juce::String second = step (1);
        expect (second.isEmpty() && rig.proc.currentPatchName() == "Step C", "and the next press goes on past it (" + rig.proc.currentPatchName() + ")");
        step (-1);
        const juce::String back = step (-1);
        expect (back.isEmpty() && rig.proc.currentPatchName() == "Step A", "the same going back (" + rig.proc.currentPatchName() + ")");
        rig.proc.loadPreset (c);
        step (-1);
        rig.proc.loadPreset (c);                                    // something else loaded meanwhile: the next step starts from it again
        step (1);
        expect (rig.proc.currentPresetIndex() == (c + 1) % rig.proc.presets.presets().size(), "a preset loaded meanwhile is where the next step starts from");
        root.getChildFile ("Stepping").deleteRecursively();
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

// The sustain pedal across a bypass: held down when the bypass begins, it still sustains the notes
// after it (the engine's reset keeps it, as the player's foot has not moved); let go while the
// bypass lasts, it no longer does (what it does meanwhile still reaches the engine).
void bypassFollowsPedal()
{
    // (held; let go; let go by "reset all controllers", controller 121, which some hosts and keyboards send instead)
    for (const int how : { 0, 1, 2 })
    {
        const bool letGo = how != 0;
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        rig.proc.setValue (cno::envParam (0, cno::EnvP::Release), 0.01f);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        rig.block (midi);
        for (int b = 0; b < 10; ++b)
        {
            juce::MidiBuffer during;
            if (letGo && b == 5) during.addEvent (juce::MidiMessage::controllerEvent (1, how == 1 ? 64 : 121, 0), 3);
            rig.buffer.clear();
            rig.proc.processBlockBypassed (rig.buffer, during);
        }
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        const float playing = juce::jmax (rig.block (midi), rig.run (10));
        midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        rig.block (midi);
        rig.run (200);                                                          // two seconds
        const float after = rig.run (5);
        if (letGo)
            expect (playing > 1.0e-3f && after < 1.0e-4f, juce::String (how == 1 ? "a pedal let go during a bypass" : "a pedal let go during a bypass by controller 121")
                        + " no longer sustains the notes after it (level " + juce::String (after) + ")");
        else
            expect (playing > 1.0e-3f && after > 0.3f * playing, "a pedal held down through a bypass still sustains the notes after it (level " + juce::String (after)
                        + " two seconds after the key came up, against " + juce::String (playing) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
// An effect switched on from outside the rack (by the host's automation, a learned controller)
// joins the rack where the usual order puts it, if there is room. In 1.2 every effect was always
// there: a 1.2 project whose automation switches on Hyper, Flanger or Multiband keeps them, and
// sounds the same after it is saved and opened again. (They used to stay out of the rack, and
// silent, until the project was saved and opened again.)
void switchedOnJoinsRack()
{
    namespace Fx = cno::Fx;
    const auto ids = [] (const cno::FxRack& r)
    {
        juce::StringArray a;
        for (int i = 0; i < r.count; ++i) a.add (cno::fxId (r.slot[i]));
        return a.joinIntoString (",");
    };
    const auto open = [] (Rig& rig, const juce::String& json) { rig.proc.setStateInformation (json.toRawUTF8(), (int) json.getNumBytesAsUTF8()); };
    const int switches[] = { cno::pid::HyperOn, cno::pid::FlangerOn, cno::pid::MbOn };
    const auto automate = [&] (Rig& rig, bool on)
    {
        for (const int id : switches) rig.proc.param (id).setValueNotifyingHost (on ? 1.0f : 0.0f);
    };
    // a note from a reset, the left side of 40 blocks
    const auto listen = [] (Rig& rig)
    {
        rig.proc.reset();
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
        std::vector<float> out;
        for (int b = 0; b < 40; ++b)
        {
            rig.block (midi);
            out.insert (out.end(), rig.buffer.getReadPointer (0), rig.buffer.getReadPointer (0) + kBlock);
        }
        return out;
    };
    const auto differ = [] (const std::vector<float>& a, const std::vector<float>& b)
    {
        double d = 0.0, s = 0.0;
        for (size_t i = 0; i < a.size(); ++i) { d += (a[i] - b[i]) * (a[i] - b[i]); s += b[i] * b[i]; }
        return s > 0.0 ? std::sqrt (d / s) : 0.0;
    };

    // a project as 1.2 saved it: no "rack", the old "fx" order; Distortion and Reverb on, Hyper,
    // Flanger and Multiband off and untouched
    juce::String old;
    {
        Rig maker;
        maker.proc.loadPreset (maker.proc.presets.indexOf ("Init", {}));
        maker.proc.setValue (cno::pid::DistOn, 1.0f);
        maker.proc.setValue (cno::pid::ReverbOn, 1.0f);
        juce::var state = maker.proc.stateToVar (true);
        state.getDynamicObject()->removeProperty ("rack");
        old = juce::JSON::toString (state);
    }

    Rig first;
    open (first, old);
    const cno::FxRack opened = first.proc.patch().fxRack;
    expect (! opened.contains (Fx::Hyper) && ! opened.contains (Fx::Flanger) && ! opened.contains (Fx::Multiband),
            "(a 1.2 project opens with a rack that lacks Hyper, Flanger and Multiband: " + ids (opened) + ")");
    first.proc.endUndoGroup();
    const juce::String undoBefore = first.proc.undoName();
    const int historyBefore = first.proc.historyVersion();
    const bool modifiedBefore = first.proc.isModified();

    automate (first, true);
    const auto unheard = listen (first);
    first.proc.putSwitchedOnEffectsInRack();
    const cno::FxRack joined = first.proc.patch().fxRack;
    expect (ids (joined) == "distortion,filter,hyper,chorus,flanger,phaser,reverb,multiband",
            "effects switched on by automation join the rack in the usual order, in place of effects that are off: " + ids (joined));
    expect (first.proc.undoName() == undoBefore && first.proc.historyVersion() == historyBefore && first.proc.isModified() == modifiedBefore,
            "and that is no step for undo, nor an edit of the sound");
    const auto heard = listen (first);
    expect (differ (heard, unheard) > 0.05, "and they are heard: " + juce::String (differ (heard, unheard)) + " of the sound changes");

    // saved where the song has the switches off again, or on, and opened again: the same rack,
    // and the same automation plays the same sound, to the bit
    for (const bool onWhenSaved : { false, true })
    {
        automate (first, onWhenSaved);
        juce::MemoryBlock saved;
        first.proc.getStateInformation (saved);
        Rig before, after;
        open (before, old);
        after.proc.setStateInformation (saved.getData(), (int) saved.getSize());
        expect (after.proc.patch().fxRack == joined, juce::String ("a project saved after that, with the switches ") + (onWhenSaved ? "on" : "off")
                    + ", opens with the same rack: " + ids (after.proc.patch().fxRack));
        for (Rig* r : { &before, &after })
        {
            automate (*r, true);
            r->proc.putSwitchedOnEffectsInRack();
        }
        const auto a = listen (before), b = listen (after);
        expect (a == b && differ (a, unheard) > 0.05, juce::String ("a 1.2 project automating Hyper, Flanger and Multiband sounds the same before and after a save (switches ")
                    + (onWhenSaved ? "on" : "off") + " when saved): " + juce::String (differ (a, b)) + " apart");
    }

    // a learned controller does the same
    {
        Rig rig;
        open (rig, old);
        rig.proc.setPlayHead (&rig.clock);
        rig.clock.playing = true;
        const int cc = 23;
        juce::MidiBuffer midi;
        const auto turn = [&] (int value)
        {
            midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, value), 0);
            rig.block (midi);
            rig.proc.serviceControllers();
            rig.proc.putSwitchedOnEffectsInRack();
        };
        rig.proc.learnController (cno::pid::FlangerOn);
        turn (0);
        turn (127);
        expect (ControllerMap::shared().paramFor (cc) == cno::pid::FlangerOn && rig.proc.value (cno::pid::FlangerOn) > 0.5f
                    && rig.proc.patch().fxRack.contains (Fx::Flanger),
                "an effect switched on by a learned controller joins the rack: " + ids (rig.proc.patch().fxRack));
        ControllerMap::shared().forget (cno::pid::FlangerOn);
    }

    // no room: eight effects on keep their places, and the ninth stays out
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        const cno::FxRack full = rig.proc.patch().fxRack;
        for (int i = 0; i < full.count; ++i) rig.proc.setValue (cno::fxOnParam (full.slot[i]), 1.0f);
        rig.proc.param (cno::pid::HyperOn).setValueNotifyingHost (1.0f);
        rig.proc.putSwitchedOnEffectsInRack();
        expect (full.count == cno::kRackSlots && rig.proc.patch().fxRack == full,
                "with eight effects on, one more switched on takes no one's place: " + ids (rig.proc.patch().fxRack));
    }
}

// ---------------------------------------------------------------------------------------------
// Text within every limit on length, depth and values, but holding a great many names in its
// objects: JUCE's reader takes time that grows with the square of their number (it looks each one
// up among those the object holds, and keeps every new one in one sorted list for the process).
// A preset of 2.6 MB of made-up parameter names took 26 seconds, with the host stopped; the same
// as a project took as long on the host's loading thread, and as clipboard text on every
// right-click of a module. Each is now refused before JUCE reads it.
void namesInJson()
{
    const auto msSince = [] (double start) { return juce::Time::getMillisecondCounterHiRes() - start; };
    const auto quickly = [&] (const juce::String& what, const std::function<void()>& work)
    {
        const double start = juce::Time::getMillisecondCounterHiRes();
        work();
        const double ms = msSince (start);
        expect (ms < test::timeLimit (1000.0), what + " is dealt with at once (" + juce::String (ms, 0) + " ms)");
    };
    // `count` names "k0", "k1" ... (or counting down), as the members of one object
    const auto names = [] (int count, bool down, int from = 0)
    {
        juce::MemoryOutputStream out;
        for (int i = 0; i < count; ++i)
            out << (i > 0 ? "," : "") << "\"k" << (down ? from + count - 1 - i : from + i) << "\":0";
        return out.toString();
    };

    // ---- the reader itself
    juce::var v;
    // the most that is read, every name new and counting down (the slowest order for JUCE's list;
    // first, while that list holds no names from the checks below)
    {
        juce::String most = "[";
        const int objects = kMaxJsonMembers / kMaxJsonObjectMembers;
        for (int o = 0; o < objects; ++o)
            most << (o > 0 ? "," : "") << "{" << names (kMaxJsonObjectMembers, true, 900000 - (o + 1) * kMaxJsonObjectMembers) << "}";
        most << "]";
        const double start = juce::Time::getMillisecondCounterHiRes();
        const bool read = parseJson (most, v, kMaxPresetBytes).wasOk();
        const double ms = msSince (start);
        std::cout << "  (" << kMaxJsonMembers << " new names, counting down, read in " << juce::String (ms, 0) << " ms)" << std::endl;
        expect (read && ms < test::timeLimit (3000.0), "the most names that are read, each new, are read in a moment ("
                    + juce::String (ms, 0) + " ms)");
    }

    expect (parseJson ("{" + names (kMaxJsonObjectMembers, false) + "}", v, kMaxPresetBytes).wasOk()
             && v.getDynamicObject() != nullptr && v.getDynamicObject()->getProperties().size() == kMaxJsonObjectMembers,
            juce::String (kMaxJsonObjectMembers) + " names in one object are read");
    expect (parseJson ("{" + names (kMaxJsonObjectMembers + 1, false) + "}", v, kMaxPresetBytes).failed(), "one more is refused");
    {
        juce::String within = "[", beyond;
        const int per = 4000, objects = kMaxJsonMembers / per;
        for (int o = 0; o < objects; ++o)
            within << (o > 0 ? "," : "") << "{" << names (per, false, o * per) << "}";
        beyond = within + ",{" + names (per, false, objects * per) + "}]";
        within << "]";
        expect (parseJson (within, v, kMaxPresetBytes).wasOk(), juce::String (objects * per) + " names in all are read");
        expect (parseJson (beyond, v, kMaxPresetBytes).failed(), juce::String ((objects + 1) * per) + " are refused");
    }
    expect (parseJson ("{\"name\":\"" + juce::String::repeatedString ("\"a\":1,", 10000).replace ("\"", "'") + "\"}", v, kMaxPresetBytes).wasOk(),
            "colons inside a name are not names");

    // ---- a preset stuffed with 198,000 names among its parameters, and the same as a project,
    // as a preset found in the list, and as a clip
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int knob = cno::pid::MasterVolume;
    const float low = cno::paramInfo (knob).toValue (0.2f), high = cno::paramInfo (knob).toValue (0.8f);
    rig.proc.setValue (knob, low);
    const juce::String plain = juce::JSON::toString (rig.proc.stateToVar (false), true);
    const int params = plain.indexOf ("\"params\"");
    const int open = plain.indexOfChar (params, '{');
    expect (params > 0 && open > params, "(a preset has its parameters in an object)");
    const juce::String stuffed = plain.substring (0, open + 1) + names (198000, false) + "," + plain.substring (open + 1);
    expect (stuffed.getNumBytesAsUTF8() < kMaxPresetBytes && jsonShape (stuffed, { kMaxJsonDepth, kMaxJsonValues, 1 << 30, 1 << 30 }) == JsonShape::fine,
            "(the stuffed preset, " + juce::String ((int) stuffed.getNumBytesAsUTF8() / 1024) + " KB, is within every other limit)");
    const auto isAt = [&rig] (float value) { return std::abs (rig.proc.value (knob) - value) < 1.0e-4f; };

    const juce::File folder = Library::presetDir().getChildFile ("Stuffed");
    folder.createDirectory();
    const juce::File file = folder.getChildFile ("Many Names" + PresetManager::fileExtension());
    file.replaceWithText (stuffed);
    rig.proc.setValue (knob, high);
    juce::String error;
    quickly ("a preset file of 198,000 names", [&] { error = rig.proc.loadPresetFile (file); });
    expect (error.isNotEmpty() && isAt (high), "... and it is refused with a message (" + error + ")");

    PresetInfo info;
    info.name = "Many Names";
    info.category = "Stuffed";
    info.factory = false;
    info.file = file;
    juce::var loaded;
    quickly ("the same preset clicked in the list", [&] { error.clear(); loaded = rig.proc.presets.load (info, error); });
    expect (loaded.isVoid() && error.isNotEmpty(), "... and the list refuses it (" + error + ")");

    juce::MemoryBlock saved;
    rig.proc.getStateInformation (saved);
    juce::MemoryOutputStream packed;
    packed.write (saved.getData(), 8);                                  // (the plug-in's own header, then the text packed)
    {
        juce::GZIPCompressorOutputStream zip (packed, 6);
        zip.write (stuffed.toRawUTF8(), stuffed.getNumBytesAsUTF8());
    }
    packed.flush();
    rig.proc.setValue (knob, high);
    quickly ("a project of the same (" + juce::String ((int) packed.getDataSize() / 1024) + " KB packed)",
             [&] { rig.proc.setStateInformation (packed.getData(), (int) packed.getDataSize()); });
    expect (isAt (high), "... and it is refused: nothing in the synth changes");

    // a web page can put such text on the clipboard, and every right-click of a module reads it
    {
        using M = CnoidalProcessor::Module;
        const juce::String clip = rig.proc.copyModule (M::Filter, 0);
        const juce::String stuffedClip = "{" + names (198000, false) + "," + clip.trimStart().substring (1);
        M kind = M::Osc;
        int index = -1;
        bool read = true;
        quickly ("a clip of 198,000 names, at a right-click", [&] { read = CnoidalProcessor::readModuleClip (stuffedClip, kind, index); });
        expect (! read, "... and it is not taken for a module");
        const int steps = rig.proc.historyVersion();
        quickly ("the same clip, pasted", [&] { error = rig.proc.pasteModule (M::Filter, 1, stuffedClip); });
        expect (error.isNotEmpty() && rig.proc.historyVersion() == steps, "... and pasting it is refused (" + error + ")");
    }

    // 16,000 small objects of ten names each, every name new and counting down: JUCE's list of
    // names alone took seconds
    {
        juce::MemoryOutputStream out;
        out << "{\"cnoidal\":1,\"x\":[";
        for (int o = 0; o < 16000; ++o)
        {
            out << (o > 0 ? ",{" : "{");
            for (int k = 0; k < 10; ++k)
                out << (k > 0 ? "," : "") << "\"n" << (999999 - o * 10 - k) << "\":0";
            out << "}";
        }
        out << "]}";
        const juce::String many = out.toString();
        expect (jsonShape (many, { kMaxJsonDepth, kMaxJsonValues, 1 << 30, 1 << 30 }) == JsonShape::fine,
                "(160,000 names in small objects are within every other limit)");
        rig.proc.setValue (knob, high);
        quickly ("a state of 160,000 new names in small objects", [&] { rig.proc.setStateInformation (many.toRawUTF8(), (int) many.getNumBytesAsUTF8()); });
        expect (isAt (high), "... and it is refused");
    }
    expect (rig.play().isEmpty(), "the synth plays on after them");
    folder.deleteRecursively();
    rig.proc.presets.rescan();
}

// The factory bank's index is read through the same reader and holds ten names for every preset:
// it has limits of its own, so that a bank of thousands of presets does not come up empty.
void factoryBankRoom()
{
    Rig rig;
    int factory = 0;
    for (const auto& p : rig.proc.presets.presets())
        factory += p.factory ? 1 : 0;
    expect (factory >= 500, "the factory bank opens with all its presets (" + juce::String (factory) + ")");

    std::vector<std::pair<FactoryBank::Entry, juce::var>> presets;
    const int count = 4000;                                             // eight times the bank there is
    for (int i = 0; i < count; ++i)
    {
        FactoryBank::Entry e;
        e.name = "Sound " + juce::String (i);
        e.category = "Pad";
        e.pack = "Test";
        e.author = "Test";
        e.notes = "A test sound.";
        e.tags = { "warm", "wide" };
        e.shape.assign ((size_t) FactoryBank::kShapePoints, 0.5f);
        juce::var data = object();
        data.getDynamicObject()->setProperty ("name", e.name);
        presets.emplace_back (std::move (e), data);
    }
    const juce::MemoryBlock bytes = FactoryBank::write (presets);
    FactoryBank bank;
    const bool opened = bank.open (bytes.getData(), bytes.getSize());
    expect (opened && bank.size() == count && bank.entry (count - 1).name == "Sound " + juce::String (count - 1)
             && bank.text (count - 1).contains ("Sound " + juce::String (count - 1)),
            "a bank of " + juce::String (count) + " presets (" + juce::String (count * 10) + " names in its index) opens with all of them ("
                + juce::String (bank.size()) + ")");
}

// "Import wavetable..." reads the file on another thread and puts the table in afterwards: it went
// into whatever sound was there by then. Now it goes in only if the sound, and the oscillator's
// table, are still those it was asked for; otherwise the user is told, and the copy is kept.
void wavetableImportLate()
{
    Rig rig;
    const juce::File outside = runTemp().getChildFile ("Late import");
    outside.createDirectory();
    const juce::File folder = Library::wavetableDir();
    folder.deleteRecursively();
    const juce::File good = outside.getChildFile ("Late Table.wav"), second = outside.getChildFile ("Second Table.wav");
    writeWav (good, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);
    writeWav (second, 48000u, 1, 16, 4u * 2048u * 2u, 4 * 2048 * 2);

    const auto table = [&rig] { return rig.proc.patch().osc[0].table; };
    const auto wait = [] (const juce::String& result)
    {
        for (int waited = 0; waited < 10000 && result == "(not yet)"; waited += 10)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    };
    const juce::String factoryTable = "factory:" + juce::String (cno::factoryTableInfo (1).name);

    struct Change { const char* what; std::function<void()> make; };
    juce::MemoryBlock state;
    const Change changes[] = {
        { "another table picked for the oscillator", [&] { rig.proc.setOscTable (0, factoryTable); } },
        { "a preset loaded",                         [&] { rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {})); } },
        { "a switch to B",                           [&] { rig.proc.switchCompare(); } },
        { "New sound",                               [&] { rig.proc.initPatch(); } },
        { "a state the host restored",               [&] { rig.proc.setStateInformation (state.getData(), (int) state.getSize()); } },
    };
    for (const auto& change : changes)
    {
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        if (rig.proc.compareSlot() != 0)
            rig.proc.switchCompare();
        rig.proc.getStateInformation (state);
        juce::String result = "(not yet)";
        rig.proc.importWavetableSoon (0, good, [&result] (const juce::String& error) { result = error; });
        change.make();                                                  // (before the read is back: it comes on the message thread)
        const juce::String expected = table();
        const int side = rig.proc.compareSlot();
        wait (result);
        expect (table() == expected && table() != "user:Late Table" && rig.proc.compareSlot() == side,
                juce::String ("an import asked for before ") + change.what + " is not put in after it (osc A plays " + table() + ")");
        expect (result.contains ("changed") && result.contains ("Source > User") && folder.getChildFile ("Late Table.wav").existsAsFile(),
                "... the user is told so, and the file is kept in the Wavetables folder: " + result);
        if (rig.proc.compareSlot() != 0)
        {
            rig.proc.switchCompare();
            expect (table() != "user:Late Table", "... nor put into side A (osc A plays " + table() + ")");
        }
    }

    // two imports into the same oscillator, one after the other: the second is the one put in
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::String first = "(not yet)", then = "(not yet)";
    rig.proc.importWavetableSoon (0, good, [&first] (const juce::String& error) { first = error; });
    rig.proc.importWavetableSoon (0, second, [&then] (const juce::String& error) { then = error; });
    wait (first);
    wait (then);
    expect (first.isEmpty() && then.isEmpty() && table() == "user:Second Table",
            "of two imports into one oscillator asked for one after the other, the second is put in (" + table() + "; " + first + "; " + then + ")");

    // and with nothing changed meanwhile, the import is put in
    juce::String result = "(not yet)";
    rig.proc.importWavetableSoon (0, good, [&result] (const juce::String& error) { result = error; });
    wait (result);
    expect (result.isEmpty() && table() == "user:Late Table", "with nothing changed meanwhile, the import is put in (" + table() + "; " + result + ")");

    folder.deleteRecursively();
    outside.deleteRecursively();
}

// A wavetable file dropped on an oscillator (and one picked under Source > User) went another way
// from Import wavetable...: read and built on the message thread, with no limit on its size, and
// not kept in the Wavetables folder. Now it goes the same way.
void wavetableDrop()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    for (int o = 0; o < cno::kNumOscs; ++o)
        rig.proc.setValue (cno::oscParam (o, cno::OscP::Type), (float) cno::OscType::Wavetable);
    const juce::File outside = runTemp().getChildFile ("Dropped");
    outside.createDirectory();
    const juce::File folder = Library::wavetableDir();
    folder.deleteRecursively();
    const juce::File good = outside.getChildFile ("Dropped Table.wav"), huge = outside.getChildFile ("Dropped Huge.wav"),
                     marker = outside.getChildFile ("Marker.wav");
    writeWav (good, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);
    writeWav (marker, 48000u, 1, 16, 2u * 2048u * 2u, 2 * 2048 * 2);
    writeWav (huge, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);
    {
        juce::FileOutputStream out (huge);                              // (a file with a hole: no time or disk to write it)
        out.setPosition (Library::kMaxTableFileBytes + 8 * 1024 * 1024);
        out.writeByte (0);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (rig.proc.createEditor());
    std::function<OscDisplay* (juce::Component&)> findDisplay = [&] (juce::Component& c) -> OscDisplay*
    {
        if (auto* d = dynamic_cast<OscDisplay*> (&c)) return d;
        for (auto* child : c.getChildren())
            if (auto* d = findDisplay (*child)) return d;
        return nullptr;
    };
    OscDisplay* display = editor != nullptr ? findDisplay (*editor) : nullptr;
    expect (display != nullptr, "(the window has an oscillator's picture)");
    if (display == nullptr)
        return;
    const auto playing = [&rig] (const juce::String& reference)
    {
        const Patch p = rig.proc.patch();
        int n = 0;
        for (int o = 0; o < cno::kNumOscs; ++o) n += p.osc[o].table == reference ? 1 : 0;
        return n;
    };
    const auto settle = [&] (const juce::String& reference)
    {
        for (int waited = 0; waited < 10000 && playing (reference) == 0; waited += 10)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    };

    display->filesDropped ({ good.getFullPathName() }, 10, 10);
    expect (playing ("user:Dropped Table") == 0, "a dropped wavetable is not read on the message thread: the drop returns before the table is in");
    settle ("user:Dropped Table");
    expect (playing ("user:Dropped Table") == 1 && folder.getChildFile ("Dropped Table.wav").hasIdenticalContentTo (good),
            "it is put in a moment later, and kept in the Wavetables folder, as an imported one is");

    // one over the limit, then one to mark when the first has been dealt with (one thread does both, in turn)
    juce::String done = "(not yet)";
    display->filesDropped ({ huge.getFullPathName() }, 10, 10);
    rig.proc.importWavetableSoon (cno::kNumOscs - 1, marker, [&done] (const juce::String& error) { done = error; });
    for (int waited = 0; waited < 10000 && done == "(not yet)"; waited += 10)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    expect (done.isEmpty() && playing ("user:Dropped Huge") == 0 && ! folder.getChildFile ("Dropped Huge.wav").exists(),
            "a dropped file over " + juce::String (Library::kMaxTableFileBytes / (1024 * 1024)) + " MB is refused, as Import refuses it, and not kept");

    editor.reset();
    folder.deleteRecursively();
    outside.deleteRecursively();
}

// A learned controller that moves while the message thread is passing its previous value on to
// the parameter: the audio thread took that write for automation and let go of the newer value,
// and the older one played until the next tick (33 ms; a learned filter type or wave stepped back).
// The window is the host's own answer to the start of the controller's gesture, which is when the
// second value comes here.
void controllerWriteBack()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    juce::uint32 now = 1000;
    rig.proc.setClockForTests ([&now] { return now; });
    const int id = cno::filterParam (0, cno::FltP::Cutoff);
    const int cc = 24;
    juce::MidiBuffer midi;
    const auto send = [&] (int value)
    {
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, value), 0);
        rig.block (midi);
    };
    const auto settle = [&]                                             // everything passed on, and the gesture closed
    {
        rig.proc.serviceControllers();
        now += 1000;
        rig.proc.serviceControllers();
        rig.run (1);
    };
    const auto heard = [&] { return rig.proc.engine().params().v[id]; };
    const auto at = [&] (int value) { return cno::paramInfo (id).toValue ((float) value / 127.0f); };
    const auto automate = [&] (float value) { rig.proc.param (id).setValueNotifyingHost (rig.proc.param (id).convertTo0to1 (value)); };

    rig.proc.learnController (id);
    send (64);
    rig.proc.serviceControllers();
    expect (ControllerMap::shared().paramFor (cc) == id, "(the controller is learned)");
    send (64);
    settle();

    // the host, told that the controller's gesture begins, takes long enough for a block to run,
    // and the controller moves again in it
    struct SlowHost : public juce::AudioProcessorListener
    {
        std::function<void()> duringBegin;
        void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
        void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {}
        void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override
        {
            if (auto f = std::exchange (duringBegin, {})) f();
        }
    } host;
    const auto moveTwice = [&] (int first, int second)
    {
        rig.proc.addListener (&host);
        send (first);                                                   // passed on at the next tick ...
        host.duringBegin = [&send, second] { send (second); };          // ... during which the controller moves again
        rig.proc.serviceControllers();
        rig.proc.removeListener (&host);
        host.duringBegin = {};
    };

    moveTwice (40, 100);
    rig.run (1);
    expect (std::abs (heard() - at (100)) < 1.0f, "a controller value that comes while the one before it is being passed on is heard, not the one before ("
                + juce::String (heard(), 1) + " Hz; the controller's last value is " + juce::String (at (100), 1) + ", the one before "
                + juce::String (at (40), 1) + ")");
    rig.proc.serviceControllers();
    rig.run (1);
    expect (std::abs (heard() - at (100)) < 1.0f && std::abs (rig.proc.value (id) - at (100)) < 1.0f, "and after the next tick it is the parameter's value");
    settle();

    // the hold still gives way to automation: with nothing passed on since the controller moved
    // (an offline render), and when what was passed on has since been moved by automation
    send (20);
    const float low = cno::paramInfo (id).toValue (0.6f), lower = cno::paramInfo (id).toValue (0.3f);
    automate (low);
    rig.run (1);
    expect (std::abs (heard() - low) < 1.0f, "automation that moves a parameter a controller holds is heard (" + juce::String (heard(), 1)
                + " Hz, automation says " + juce::String (low, 1) + ")");
    settle();
    moveTwice (40, 100);
    automate (lower);
    rig.run (1);
    expect (std::abs (heard() - lower) < 1.0f, "so is automation right after an earlier value was passed on (" + juce::String (heard(), 1)
                + " Hz, automation says " + juce::String (lower, 1) + ")");
    settle();
    rig.proc.setClockForTests ({});
    ControllerMap::shared().forget (id);
}

// Saving over a file that is a link (a preset kept in a synced folder and linked into the presets
// folder, a settings file linked from elsewhere) replaced the link with a plain file: the save
// said it had worked, the file it pointed to kept the old text, and the link was gone.
void linkedFilesWrittenThrough()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    const juce::File root = runTemp().getChildFile ("Links");
    const juce::File synced = root.getChildFile ("Synced"), here = root.getChildFile ("Here");
    synced.createDirectory();
    here.createDirectory();
    const juce::File real = synced.getChildFile ("Mine.txt"), link = here.getChildFile ("Mine.txt"), second = here.getChildFile ("Link to link.txt");
    real.replaceWithText ("old");
    ::symlink ("../Synced/Mine.txt", link.getFullPathName().toRawUTF8());          // relative
    ::symlink (link.getFullPathName().toRawUTF8(), second.getFullPathName().toRawUTF8());    // to the first link, by its full path
    const auto names = [] (const juce::File& dir)
    {
        juce::StringArray n;
        for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*", juce::File::FollowSymlinks::no))
            n.add (f.getFileName());
        n.sort (true);
        return n.joinIntoString (", ");
    };

    expect (replaceFileSafely (link, juce::String ("new")) && link.isSymbolicLink() && real.loadFileAsString() == "new",
            "a file written through a link stays a link, and the file it points to gets the new text (it holds \"" + real.loadFileAsString() + "\")");
    expect (replaceFileSafely (second, juce::String ("newer")) && second.isSymbolicLink() && link.isSymbolicLink() && real.loadFileAsString() == "newer",
            "so does one written through a link to a link");
    expect (names (synced) == "Mine.txt" && names (here) == "Link to link.txt, Mine.txt", "and nothing else is left in either folder: " + names (synced) + " | " + names (here));

    const juce::File a = here.getChildFile ("a.txt"), b = here.getChildFile ("b.txt");
    ::symlink ("b.txt", a.getFullPathName().toRawUTF8());
    ::symlink ("a.txt", b.getFullPathName().toRawUTF8());
    expect (! replaceFileSafely (a, juce::String ("loop")) && a.isSymbolicLink() && b.isSymbolicLink(), "two links that point at each other are not written");

    // a user preset that is a link: saved over, the preset it points to is the one saved
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::File category = Library::presetDir().getChildFile ("Linked");
    category.createDirectory();
    const juce::File kept = synced.getChildFile ("Kept Sound" + PresetManager::fileExtension()), linked = category.getChildFile ("Kept Sound" + PresetManager::fileExtension());
    kept.replaceWithText (juce::JSON::toString (rig.proc.stateToVar (false), true));
    ::symlink (kept.getFullPathName().toRawUTF8(), linked.getFullPathName().toRawUTF8());
    rig.proc.setValue (cno::pid::MasterVolume, cno::paramInfo (cno::pid::MasterVolume).toValue (0.3f));
    const juce::String error = rig.proc.saveUserPreset ("Kept Sound", "Linked", "");
    juce::var saved;
    const bool read = parseJsonFile (kept, saved, kMaxPresetBytes).wasOk();
    expect (error.isEmpty() && linked.isSymbolicLink() && read
             && std::abs ((float) (double) saved["params"]["master_volume"] - cno::paramInfo (cno::pid::MasterVolume).toValue (0.3f)) < 0.01f,
            "a user preset that is a link, saved over, stays a link and the preset it points to is saved (" + error + ")");
    category.deleteRecursively();
    rig.proc.presets.rescan();
    root.deleteRecursively();
   #endif
}

// macOS finds a folder by either of Unicode's spellings of an accented letter (one character, or
// the letter with the accent after it), and JUCE lists every name there in the first. A sound
// saved with a category or a name typed or pasted in the second went into that folder, or over
// that file, and was then not found as the preset it was saved as: the browser lost its place.
void accentSpellings()
{
    const juce::String composed = juce::String::fromUTF8 ("Ambi\xc3\xa9nce"), decomposed = juce::String::fromUTF8 ("Ambie\xcc\x81nce");
    const juce::String cafe = juce::String::fromUTF8 ("Caf\xc3\xa9"), cafeApart = juce::String::fromUTF8 ("Cafe\xcc\x81");
    const juce::File root = Library::presetDir();
    const juce::File folder = root.getChildFile (composed);
    folder.createDirectory();
    if (! root.getChildFile (decomposed).isDirectory())
    {
        std::cout << "  (this file system keeps the two spellings apart: nothing to check)" << std::endl;
        folder.deleteRecursively();
        return;
    }

    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::String text = juce::JSON::toString (rig.proc.stateToVar (false), true);
    folder.getChildFile (cafe + PresetManager::fileExtension()).replaceWithText (text);
    rig.proc.presets.rescan();

    juce::String error = rig.proc.saveUserPreset ("Night Air", decomposed, "");
    int at = rig.proc.currentPresetIndex();
    expect (error.isEmpty() && at >= 0 && rig.proc.presets.presets()[at].name == "Night Air",
            "a sound saved with its category's accent spelled the other way is found as the preset it was saved as (" + error + ")");

    error = rig.proc.saveUserPreset (cafeApart, decomposed, "");
    at = rig.proc.currentPresetIndex();
    expect (error.isEmpty() && at >= 0 && rig.proc.presets.presets()[at].file.getParentDirectory() == folder,
            "so is one saved over a preset whose name is spelled the other way (" + error + ")");
    expect (rig.proc.presets.indexOf (cafeApart, decomposed, true) >= 0 && rig.proc.presets.indexOf (cafe, composed, true) >= 0,
            "and the list finds it by either spelling");
    folder.deleteRecursively();
    rig.proc.presets.rescan();
}

// A host that sets a C locale where the decimal mark is a comma (GTK and Qt programs on Linux do):
// values were shown as "2,50 kHz", which then read back as 20 Hz, and a value box left as it was
// said "is not a value" on Return.
void commaLocale()
{
    const char* was = std::setlocale (LC_NUMERIC, nullptr);
    const std::string before = was != nullptr ? was : "C";
    const char* got = nullptr;
    for (const char* name : { "de_DE.UTF-8", "de_DE.utf8", "de_DE", "German_Germany.1252", "de-DE" })
        if ((got = std::setlocale (LC_NUMERIC, name)) != nullptr)
            break;
    char half[16];
    std::snprintf (half, sizeof (half), "%.1f", 0.5);
    if (got == nullptr || std::strchr (half, ',') == nullptr)
    {
        std::cout << "  (no locale with a decimal comma here: nothing to check)" << std::endl;
        std::setlocale (LC_NUMERIC, before.c_str());
        return;
    }
    const std::string commaLocaleName = got;                           // (setlocale's own text changes with the next call)

    // every value is shown, and read back, as it is with the C locale
    const auto everyValue = []
    {
        std::vector<std::pair<std::string, float>> out;
        for (int id = 0; id < cno::kNumParams; ++id)
        {
            const auto& info = cno::paramInfo (id);
            if (info.type == cno::PType::Float || info.type == cno::PType::Int)
                for (const float norm : { 0.0f, 0.13f, 0.5f, 0.77f, 1.0f })
                {
                    const std::string shown = info.format (info.toValue (norm));
                    float back = -12345.0f;
                    if (! info.parse (shown, back, true))
                        back = -12345.0f;
                    out.emplace_back (shown, back);
                }
        }
        return out;
    };
    const auto comma = everyValue();
    std::setlocale (LC_NUMERIC, "C");
    const auto plain = everyValue();
    std::setlocale (LC_NUMERIC, commaLocaleName.c_str());
    int wrong = 0;
    juce::String first;
    for (size_t i = 0; i < plain.size() && i < comma.size(); ++i)
        if (comma[i].first != plain[i].first || ! juce::exactlyEqual (comma[i].second, plain[i].second) || juce::exactlyEqual (comma[i].second, -12345.0f))
            if (wrong++ == 0)
                first = "\"" + juce::String (comma[i].first) + "\" read back as " + juce::String (comma[i].second) + ", with the C locale \""
                      + juce::String (plain[i].first) + "\" and " + juce::String (plain[i].second);
    expect (plain.size() == comma.size() && wrong == 0, "with a comma locale, every value is shown and typed back as with the C locale ("
                + juce::String (wrong) + " not; " + first + ")");

    Rig rig;
    auto& cutoff = rig.proc.param (cno::filterParam (0, cno::FltP::Cutoff));
    const float norm = cutoff.convertTo0to1 (2500.0f);
    const juce::String text = cutoff.getText (norm, 64);
    const float back = cutoff.convertFrom0to1 (cutoff.getValueForText (text));
    expect (text == "2.50 kHz" && std::abs (back - 2500.0f) < 1.0f, "the host is given \"" + text + "\" for 2500 Hz, and it reads back as " + juce::String (back));
    for (const char* typed : { "2.5k", "2,5k", "1.5 kHz", "1,5 kHz" })
    {
        float v = 0.0f;
        const bool ok = cno::paramInfo (cno::filterParam (0, cno::FltP::Cutoff)).parse (typed, v, true);
        expect (ok && (std::abs (v - 2500.0f) < 1.0f || std::abs (v - 1500.0f) < 1.0f), juce::String ("\"") + typed + "\" is typed in (" + juce::String (v) + ")");
    }

    // a Scala scale's steps in cents, which are written with a point (strtod stopped at it)
    {
        cno::Scale scale;
        std::string error;
        const bool read = cno::parseScale ("just\n3\n386.3137\n701.955\n2/1\n", scale, error);
        expect (read && scale.cents.size() == 3 && std::abs (scale.cents[0] - 386.3137) < 1.0e-6 && std::abs (scale.cents[1] - 701.955) < 1.0e-6,
                "a Scala scale's steps in cents are read with their point (" + juce::String (read ? juce::String (scale.cents.empty() ? 0.0 : scale.cents[0]) : juce::String (error)) + ")");
    }
    std::setlocale (LC_NUMERIC, before.c_str());
}

// VST3 hosts are given the parameters in the order of the processor's tree of groups, flattened
// (what JUCE's VST3 wrapper lists), not in the table's order: it already differs at indexes 3 to
// 13. A host that lists them, or keeps them, by that index would find them moved if one went to
// another group or a new one were put in among them; the table's own frozen order (EngineTests)
// does not see that. So that order is frozen here: the ids of the parameters of the releases
// that have shipped, in the order the hosts get them, hashed, and every later one after them.
void vst3ParameterOrder()
{
    CnoidalProcessor proc;
    const auto& list = proc.getParameters();
    constexpr int kShipped = 2;                                         // the releases that have shipped (ParamInfo::since)
    uint64_t hash = 0xcbf29ce484222325ull;
    int shipped = 0, known = 0, index = 0, firstLater = -1, laterBefore = -1;
    for (auto* p : list)
    {
        const auto* ranged = dynamic_cast<const juce::RangedAudioParameter*> (p);
        const int id = ranged != nullptr ? cno::findParam (ranged->getParameterID().toStdString()) : -1;
        if (id >= 0)
        {
            ++known;
            if (cno::paramInfo (id).since <= kShipped)
            {
                ++shipped;
                if (firstLater >= 0 && laterBefore < 0) laterBefore = index;
                for (const char c : cno::paramInfo (id).id + "\n")
                    hash = (hash ^ (uint64_t) (unsigned char) c) * 0x100000001b3ull;
            }
            else if (firstLater < 0)
                firstLater = index;
        }
        ++index;
    }
    char hex[32];
    std::snprintf (hex, sizeof (hex), "%016llx", (unsigned long long) hash);
    expect (list.size() == cno::kNumParams && known == cno::kNumParams, "every parameter is given to the host once (" + juce::String (list.size()) + ")");
    expect (shipped == 439 && hash == 0xf85508ded16e2479ull, "the parameters of the releases that have shipped keep the order VST3 hosts get them in ("
                + juce::String (shipped) + " of them, " + juce::String (hex) + ")");
    expect (laterBefore < 0, "a parameter added since comes after all of them (one comes before index " + juce::String (laterBefore) + ")");
}

// A host may restore the plug-in's state on a thread of its own while the player lets go of a knob,
// clicks A/B, or a learned controller comes to rest. JUCE tells of a gesture's end while it holds
// that parameter's lock, and recording the edit there waited for the lock a restore holds while it
// sets every parameter, that one among them: each waited for the other for ever, and the host with
// them. (Such a wait cannot be ended from inside. When either side has not moved for five seconds
// the run stops here and says so, instead of at ctest's time limit.)
void gesturesDuringRestore()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    // a project with both sides of A/B, each with a wavetable of its own: a restore puts both in
    // place, and recording an edit reads which tables the two sides hold
    std::vector<float> cycle ((size_t) cno::Wavetable::kFrameSize);
    for (size_t i = 0; i < cycle.size(); ++i)
        cycle[i] = std::sin ((float) i * juce::MathConstants<float>::twoPi / (float) cycle.size());
    rig.proc.applyUserTable (0, "Side A", cno::Wavetable::fromFrames ("Side A", cycle.data(), 1, cno::Wavetable::Normalize::None));
    rig.proc.switchCompare();
    rig.proc.applyUserTable (1, "Side B", cno::Wavetable::fromFrames ("Side B", cycle.data(), 1, cno::Wavetable::Normalize::None));
    juce::MemoryBlock state;
    rig.proc.getStateInformation (state);

    const int knob = cno::filterParam (0, cno::FltP::Cutoff), learned = cno::pid::MasterVolume, cc = 25;
    ControllerMap::shared().assign (cc, learned);

    std::atomic<bool> stop { false }, done { false };
    std::atomic<int> restores { 0 }, moves { 0 };
    std::thread host ([&]
    {
        while (! stop.load())
        {
            rig.proc.setStateInformation (state.getData(), (int) state.getSize());
            ++restores;
        }
    });
    std::thread watchdog ([&]
    {
        const double limit = test::timeLimit (5000.0);
        int seenRestores = -1, seenMoves = -1;
        double restored = juce::Time::getMillisecondCounterHiRes(), moved = restored;
        bool stopping = false;
        while (! done.load())
        {
            juce::Thread::sleep (20);
            const double now = juce::Time::getMillisecondCounterHiRes();
            if (const int r = restores.load(); r != seenRestores) { seenRestores = r; restored = now; }
            if (const int m = moves.load(); m != seenMoves)       { seenMoves = m; moved = now; }
            if (stop.load() && ! stopping)                        { stopping = true; restored = now; }    // (the last restore is waited for)
            if (now - restored > limit || (! stopping && now - moved > limit))
            {
                expect (false, "a state restored on another thread while knobs are let go and A/B is clicked: the two threads wait for each other (after "
                                   + juce::String (seenRestores) + " restores and " + juce::String (seenMoves) + " moves, nothing more for "
                                   + juce::String (juce::roundToInt (limit / 1000.0)) + " s)");
                std::cout << checks << " checks, " << failures << " failed; the run ends here, as threads that wait for each other cannot be stopped" << std::endl;
                std::_Exit (1);
            }
        }
    });

    const auto& info = cno::paramInfo (knob);
    juce::MidiBuffer midi;
    int switches = 0;
    const double until = juce::Time::getMillisecondCounterHiRes() + 3000.0;
    for (int i = 0; juce::Time::getMillisecondCounterHiRes() < until; ++i)
    {
        rig.proc.setValue (knob, info.toValue (i % 2 == 0 ? 0.3f : 0.7f));         // a knob turned and let go
        if (i % 16 == 0)
        {
            // a learned controller has moved and its gesture is still open: a click on A/B ends it
            midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 20 + (i / 16) % 100), 0);
            rig.block (midi);
            rig.proc.serviceControllers();
            switches += rig.proc.switchCompare() ? 1 : 0;
        }
        ++moves;
    }
    stop.store (true);
    host.join();
    done.store (true);
    watchdog.join();
    ControllerMap::shared().forget (learned);

    std::cout << "  (" << restores.load() << " restores on another thread during " << moves.load() << " moves of a knob and " << switches << " clicks on A/B)" << std::endl;
    expect (restores.load() >= 10 && moves.load() >= 100 && switches >= 5,
            "a state restored on another thread while knobs are let go, a learned controller moves and A/B is clicked: neither waits for the other ("
                + juce::String (restores.load()) + " restores, " + juce::String (moves.load()) + " moves, " + juce::String (switches) + " switches)");
    rig.proc.setStateInformation (state.getData(), (int) state.getSize());
    const juce::String problem = rig.play();
    expect (problem.isEmpty() && rig.proc.hasOtherSound() && rig.proc.patch().userTables.count ("Side B") == 1,
            "... and the project restored last is whole, both sides and their wavetables (" + problem + ")");
}

// A link in the presets folder to a file that is not a preset, or to no file at all, is not
// written through. (Every link was, since links were first followed: a preset pack holding such
// a link had the player's own Save write a file of the pack maker's choosing wherever the link
// pointed, and make it if it was not there.) The same for a wavetable saved from the editor.
void linksToElsewhereNotWritten()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    const juce::File outside = runTemp().getChildFile ("Outside"), here = runTemp().getChildFile ("Links here");
    outside.createDirectory();
    here.createDirectory();
    const juce::File absent = outside.getChildFile (".zshenv"), other = outside.getChildFile ("notes.txt");
    other.replaceWithText ("keep me");
    const auto link = [] (const juce::File& to, const juce::File& at) { ::symlink (to.getFullPathName().toRawUTF8(), at.getFullPathName().toRawUTF8()); };
    const auto left = [&]
    {
        juce::StringArray n;
        for (const auto& f : outside.findChildFiles (juce::File::findFilesAndDirectories, false, "*", juce::File::FollowSymlinks::no))
            n.add (f.getFileName());
        n.sort (true);
        return n.joinIntoString (", ");
    };

    const juce::File dangling = here.getChildFile ("dangling.txt");
    link (absent, dangling);
    expect (! replaceFileSafely (dangling, juce::String ("made")) && ! absent.exists() && dangling.isSymbolicLink(),
            juce::String ("a link to a file that is not there is not written through (the file it names ") + (absent.exists() ? "was made)" : "is still not there)"));
    absent.deleteFile();

    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::File category = Library::presetDir().getChildFile ("Pack");
    category.createDirectory();
    const juce::File toNothing = category.getChildFile ("Warm Pad" + PresetManager::fileExtension()), toOther = category.getChildFile ("Lead One" + PresetManager::fileExtension());
    link (absent, toNothing);
    link (other, toOther);
    juce::String error = rig.proc.saveUserPreset ("Warm Pad", "Pack", "");
    expect (error.isNotEmpty() && ! absent.exists() && toNothing.isSymbolicLink() && rig.proc.currentPatchName() == "Init",
            juce::String ("a preset saved over a link to nothing is not written: the file the link names ") + (absent.exists() ? "was made" : "is not made")
                + ", and the player is told (" + error + ")");
    absent.deleteFile();
    error = rig.proc.saveUserPreset ("Lead One", "Pack", "");
    expect (error.isNotEmpty() && other.loadFileAsString() == "keep me" && toOther.isSymbolicLink(),
            "one saved over a link to a file that is not a preset leaves that file as it was (it now starts \"" + other.loadFileAsString().substring (0, 24) + "\"; " + error + ")");
    other.replaceWithText ("keep me");

    // a wavetable saved from the editor: only through a link to a WAV file that is there
    const TableDraft draft;
    const juce::File tables = Library::wavetableDir();
    tables.createDirectory();
    const juce::File wavToNothing = tables.getChildFile ("Pack Table.wav"), wavToOther = tables.getChildFile ("Pack Table 2.wav"),
                     realWav = outside.getChildFile ("Mine.wav"), wavToWav = tables.getChildFile ("Mine.wav");
    link (absent, wavToNothing);
    link (other, wavToOther);
    realWav.replaceWithData ("RIFF\0\0\0\0WAVE", 12);                    // (the start of any WAV file)
    link (realWav, wavToWav);
    expect (draft.writeWav (wavToNothing).isNotEmpty() && ! absent.exists(),
            juce::String ("a wavetable saved over a link to nothing is not written (the file the link names ") + (absent.exists() ? "was made)" : "is not made)"));
    expect (draft.writeWav (wavToOther).isNotEmpty() && other.loadFileAsString() == "keep me",
            "nor over a link to a file that is not a WAV file (it now starts \"" + other.loadFileAsString().substring (0, 4) + "\")");
    expect (draft.writeWav (wavToWav).isEmpty() && wavToWav.isSymbolicLink() && realWav.getSize() > 2048,
            "one saved over a link to a WAV file is still written through (" + juce::String (realWav.getSize()) + " bytes)");
    expect (left() == "Mine.wav, notes.txt", "nothing else is left where the links point: " + left());

    for (const juce::File& f : { wavToNothing, wavToOther, wavToWav })
        f.deleteFile();
    category.deleteRecursively();
    rig.proc.presets.rescan();
    outside.deleteRecursively();
    here.deleteRecursively();
   #endif
}

// Text in a state or a preset from somewhere else is held to what the window's boxes take. A name
// of 100,000 characters (a state of 3 KB, packed) cost the host's window seconds of work each time
// it was drawn, and notes of that length as long again when the window opened.
void longTextHeld()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    rig.proc.switchCompare();                                           // (so that the state holds the other side too)
    const juce::String longText = juce::String::repeatedString ("long text ", 10000);
    const juce::String scl = "! held.scl\nfive equal steps\n 5\n!\n 240.0\n 480.0\n 720.0\n 960.0\n 2/1\n";
    const auto fill = [&] (const juce::var& sound, const juce::String& text)
    {
        auto* o = sound.getDynamicObject();
        for (const char* key : { "name", "author", "category", "notes" })
            o->setProperty (key, text);
        juce::var tuning = object();
        tuning.getDynamicObject()->setProperty ("scale", scl);
        tuning.getDynamicObject()->setProperty ("scaleName", text);
        o->setProperty ("tuning", tuning);
    };
    const auto lengths = [&]
    {
        const Patch p = rig.proc.patch();
        return "name " + juce::String (p.name.length()) + ", category " + juce::String (p.category.length()) + ", author " + juce::String (p.author.length())
             + ", notes " + juce::String (p.notes.length()) + ", the other side's name " + juce::String (rig.proc.otherSoundName().length())
             + ", scale name " + juce::String (rig.proc.scaleName().length());
    };
    const auto held = [&]
    {
        const Patch p = rig.proc.patch();
        return p.name.length() <= 64 && p.category.length() <= 64 && p.author.length() <= 64 && p.notes.length() <= 2000
            && rig.proc.otherSoundName().length() <= 64 && rig.proc.scaleName().length() <= 64;
    };

    juce::var state = rig.proc.stateToVar (true);
    fill (state, longText);
    fill (state["session"]["compare"]["other"], longText);
    juce::String json = juce::JSON::toString (state, true);
    rig.proc.setStateInformation (json.toRawUTF8(), (int) json.getNumBytesAsUTF8());
    expect (rig.proc.patch().name.startsWith ("long text") && rig.proc.scaleName().isNotEmpty() && held(),
            "text of 100,000 characters in a project's state is held to what the boxes take, 64 and 2,000 (" + lengths() + ")");

    juce::var preset = rig.proc.stateToVar (false);
    fill (preset, longText);
    rig.proc.applyState (preset, true);
    expect (held(), "and in a sound loaded as a preset (" + lengths() + ")");

    // text the boxes take is kept whole
    const juce::String name = juce::String::repeatedString ("n", 64), notes = juce::String::repeatedString ("0123456789", 200);
    state = rig.proc.stateToVar (true);
    fill (state, name);
    state.getDynamicObject()->setProperty ("notes", notes);
    json = juce::JSON::toString (state, true);
    rig.proc.setStateInformation (json.toRawUTF8(), (int) json.getNumBytesAsUTF8());
    expect (rig.proc.patch().name == name && rig.proc.patch().author == name && rig.proc.patch().category == name && rig.proc.patch().notes == notes,
            "a name of 64 characters and notes of 2,000 come back whole (" + lengths() + ")");

    // a wavetable or a sample named at such a length is no name a sound can have: the usual one plays
    juce::var named = rig.proc.stateToVar (false);
    if (auto* oscs = named["osc"].getArray())
    {
        oscs->getReference (0).getDynamicObject()->setProperty ("table", "user:" + longText);
        oscs->getReference (0).getDynamicObject()->setProperty ("sample", "sample:" + longText);
    }
    rig.proc.applyState (named, true);
    expect (rig.proc.patch().osc[0].table.length() <= 1024 && rig.proc.patch().osc[0].sample.length() <= 1024,
            "nor does a sound keep a wavetable or sample named at that length (" + juce::String (rig.proc.patch().osc[0].table.length()) + " and "
                + juce::String (rig.proc.patch().osc[0].sample.length()) + " characters)");

    // A preset whose file or category folder has a longer name (a pack's, or one renamed in the
    // Finder) is listed as the sound loaded from it is named, and that is the name it is read back
    // with: once the project is saved and opened again, it is still that preset in the list. (It
    // was listed and loaded whole, read back cut to 64, and no longer found.)
    {
        const juce::String fileName = juce::String::repeatedString ("A long preset name ", 4).trim(),          // 75 characters
                           folderName = juce::String::repeatedString ("A long category ", 5).trim();           // 79
        const juce::File folder = Library::presetDir().getChildFile (folderName), file = folder.getChildFile (fileName + PresetManager::fileExtension());
        Rig listing;
        auto& proc = listing.proc;
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        folder.createDirectory();
        file.replaceWithText (juce::JSON::toString (proc.stateToVar (false)));
        proc.presets.rescan();
        int index = -1;
        for (int i = 0; i < proc.presets.presets().size(); ++i)
            if (proc.presets.presets().getReference (i).file == file)
                index = i;
        const PresetInfo listed = index >= 0 ? proc.presets.presets().getReference (index) : PresetInfo();
        const auto where = [&] (CnoidalProcessor& p)
        {
            return "it is called " + juce::String (p.currentPatchName().length()) + " characters in " + juce::String (p.patch().category.length())
                 + ", the list says " + juce::String (listed.name.length()) + " in " + juce::String (listed.category.length()) + ", index "
                 + juce::String (p.currentPresetIndex()) + " of " + juce::String (index);
        };
        expect (index >= 0 && proc.loadPreset (index).isEmpty() && proc.currentPresetIndex() == index && proc.currentPatchName() == listed.name
                 && proc.patch().category == listed.category && listed.name.length() <= 64 && listed.category.length() <= 64,
                "a preset whose file and folder are named longer than 64 characters loads as the browser lists it, held to 64 (" + where (proc) + ")");
        juce::MemoryBlock project;
        proc.getStateInformation (project);
        {
            Rig reopened;
            reopened.proc.setStateInformation (project.getData(), (int) project.getSize());
            expect (reopened.proc.currentPresetIndex() == index && ! reopened.proc.isModified(),
                    "and is still that preset once the project is saved and opened again (" + where (reopened.proc) + ")");
        }
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        expect (proc.loadPresetFile (file).isEmpty() && proc.currentPresetIndex() == index,
                "and so is that file opened as a file (" + where (proc) + ")");
        folder.deleteRecursively();
        proc.presets.rescan();
    }
}

// "Find <missing sample>..." puts the file back under the sound that was made with it, so the
// sound's root note and loop stay as they are. (They were set to the file's own, as for a new
// sample: a sound whose sample had gone missing came back at the wrong pitch, without its loop.)
void foundSampleKeepsRootAndLoop()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Basic Sampler", "Templates"));
    const juce::File outside = runTemp().getChildFile ("Found");
    outside.createDirectory();
    const juce::File wav = outside.getChildFile ("Loop Bed.wav"), another = outside.getChildFile ("Another.wav");
    writeWav (wav, 48000u, 1, 16, 96000u, 96000);
    writeWav (another, 48000u, 1, 16, 48000u, 48000);

    const int root = cno::oscParam (0, cno::OscP::SmpRoot), loop = cno::oscParam (0, cno::OscP::SmpLoop),
              start = cno::oscParam (0, cno::OscP::SmpLoopStart), end = cno::oscParam (0, cno::OscP::SmpLoopEnd);
    const auto settings = [&]
    {
        return "ROOT " + juce::String (rig.proc.value (root)) + ", LOOP " + toJuce (cno::paramInfo (loop).format (rig.proc.value (loop)))
             + ", " + juce::String (rig.proc.value (start)) + " to " + juce::String (rig.proc.value (end));
    };

    // the maker's sound: a sample, with a root note and a loop of the maker's choosing ...
    expect (rig.proc.importSample (0, another).isEmpty(), "(a sample is imported)");
    const juce::String fileOwn = settings();
    rig.proc.setValue (root, 43.0f);
    rig.proc.setValue (loop, (float) cno::LoopMode::PingPong);
    rig.proc.setValue (start, 0.25f);
    rig.proc.setValue (end, 0.5f);
    const juce::String made = settings();
    // ... as the player gets it, without the file
    juce::var sound = rig.proc.stateToVar (false);
    if (auto* oscs = sound["osc"].getArray())
        oscs->getReference (0).getDynamicObject()->setProperty ("sample", "sample:Loop Bed.wav");
    rig.proc.applyState (sound, true);
    expect (rig.proc.missingSample (0) == "Loop Bed.wav" && settings() == made, "(the sound is loaded with its sample missing: " + settings() + ")");

    expect (rig.proc.importSample (0, wav).isEmpty() && rig.proc.missingSample (0).isEmpty() && settings() == made,
            "the missing sample found again leaves the sound's root note and loop as they were (" + made + "; now " + settings() + ")");

    // a file of another name is a new sample, played the way it was made to be played
    if (auto* oscs = sound["osc"].getArray())
        oscs->getReference (0).getDynamicObject()->setProperty ("sample", "sample:Gone.wav");
    rig.proc.applyState (sound, true);
    expect (rig.proc.missingSample (0) == "Gone.wav" && rig.proc.importSample (0, another).isEmpty() && rig.proc.missingSample (0).isEmpty() && settings() == fileOwn,
            "a file of another name put in a missing sample's place is a new sample, with its own root note and loop (" + settings() + ")");

    outside.deleteRecursively();
    Library::sampleDir().deleteRecursively();
}

// Text with half of a surrogate pair in it (Windows hands a typed emoji to a text box as its two
// halves, one character each) was written into the state as bytes that are not UTF-8, and the
// state was then refused as not text Cnoidal wrote: the project opened on Init, without a word.
void surrogatesInText()
{
    const juce::String high = juce::String::charToString ((juce::juce_wchar) 0xD83C), low = juce::String::charToString ((juce::juce_wchar) 0xDFB9);
    const juce::String piano = juce::String::charToString ((juce::juce_wchar) 0x1F3B9);
    const int cutoff = cno::filterParam (0, cno::FltP::Cutoff);
    const auto pack = [] (const std::string& json)
    {
        juce::MemoryOutputStream out;
        out.write ("CNOI", 4);
        out.writeInt (1);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.data(), json.size());
        }
        out.flush();
        return out.getMemoryBlock();
    };

    struct Text { const char* what; juce::String typed, kept; };
    const Text texts[] = { { "half a pair", "x" + high + "y", "xy" },
                           { "both halves, as two characters", "x" + high + low + "y", "x" + piano + "y" },
                           { "the halves the wrong way round", "x" + low + high + "y", "xy" } };
    for (const Text& t : texts)
    {
        // typed here: the text is put right as it comes in, and the project opens again
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        rig.proc.setValue (cutoff, 432.0f);
        rig.proc.setPatchInfo ("An Author", t.typed);
        rig.proc.setMacroName (0, t.typed);
        expect (rig.proc.patch().notes == t.kept && rig.proc.patch().macroName[0] == t.kept,
                juce::String (t.what) + ", typed into the notes and a macro's name: the pair is joined and a half on its own left out");
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        Rig again;
        again.proc.setStateInformation (saved.getData(), (int) saved.getSize());
        expect (std::abs (again.proc.value (cutoff) - 432.0f) < 0.5f && again.proc.patch().notes == t.kept,
                juce::String (t.what) + " in the notes: the project opens again (cutoff " + juce::String (again.proc.value (cutoff), 0)
                    + " of 432, notes " + (again.proc.patch().notes == t.kept ? "right" : "wrong") + ")");

        // in a project saved before that: read, with the text put right, packed and as plain text
        rig.proc.setPatchInfo ("An Author", "x-MARK-y");
        std::string json = juce::JSON::toString (rig.proc.stateToVar (true), true).toStdString();
        const std::string bytes = t.typed.substring (1, t.typed.length() - 1).toStdString();
        json.replace (json.find ("MARK"), 4, bytes);
        const juce::String kept = "x-" + t.kept.substring (1, t.kept.length() - 1) + "-y";
        const juce::MemoryBlock packed = pack (json);
        Rig older, plain;
        older.proc.setStateInformation (packed.getData(), (int) packed.getSize());
        plain.proc.setStateInformation (json.data(), (int) json.size());
        expect (std::abs (older.proc.value (cutoff) - 432.0f) < 0.5f && older.proc.patch().notes == kept
                 && std::abs (plain.proc.value (cutoff) - 432.0f) < 0.5f && plain.proc.patch().notes == kept,
                juce::String (t.what) + " in a state saved with it: read, the text put right (cutoff " + juce::String (older.proc.value (cutoff), 0)
                    + " and " + juce::String (plain.proc.value (cutoff), 0) + " of 432)");
    }

    // bytes that are not text at all are still refused
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    rig.proc.setValue (cutoff, 432.0f);
    rig.proc.setPatchInfo ("An Author", "x-MARK-y");
    std::string json = juce::JSON::toString (rig.proc.stateToVar (true), true).toStdString();
    json.replace (json.find ("MARK"), 4, "\xff\xfe\xed\xa0");
    const juce::MemoryBlock packed = pack (json);
    Rig other;
    other.proc.setStateInformation (packed.getData(), (int) packed.getSize());
    expect (std::abs (other.proc.value (cutoff) - 432.0f) > 100.0f, "a state with bytes that are no text at all is still not read");
}

// A state with Cnoidal's mark that this version cannot read (damaged, cut short, over one of its
// limits) was dropped without a word: the instance stayed on Init, and the host's next save wrote
// that over the project's sound for good. It is kept and handed back as a newer version's is,
// until something is changed here, and the window has a notice to show.
void refusedStateKept()
{
    const auto pack = [] (const juce::String& json)
    {
        juce::MemoryOutputStream out;
        out.write ("CNOI", 4);
        out.writeInt (1);
        {
            juce::GZIPCompressorOutputStream zip (out, 6);
            zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
        }
        out.flush();
        return out.getMemoryBlock();
    };

    Rig source;
    source.proc.loadPreset (source.proc.presets.indexOf ("Acid Arp", {}));
    juce::MemoryBlock good;
    source.proc.getStateInformation (good);

    juce::var many = source.proc.stateToVar (true);
    {
        auto* later = new juce::DynamicObject();
        for (int i = 0; i < kMaxJsonMembers + 1000; ++i)
            later->setProperty (juce::Identifier ("k" + juce::String (i)), i);
        many.getDynamicObject()->setProperty ("later", juce::var (later));
    }
    juce::MemoryBlock cutShort (good.getData(), good.getSize() - 40), flipped (good);
    static_cast<juce::uint8*> (flipped.getData())[8] ^= 0x55;                   // (the first byte of the packing)

    struct State { const char* what; juce::MemoryBlock bytes; };
    const State states[] = { { "a state with more names than this version reads", pack (juce::JSON::toString (many, true)) },
                             { "a state cut short", cutShort },
                             { "a state with a damaged byte", flipped },
                             { "a state that is not a sound", pack ("{ \"something\": \"else\" }") } };
    for (const State& s : states)
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        rig.proc.setStateInformation (s.bytes.getData(), (int) s.bytes.getSize());
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        expect (rig.proc.currentPatchName() == "Init" && saved == s.bytes && rig.proc.stateNotice().isNotEmpty(),
                juce::String (s.what) + " is not read, is saved back exactly as it came, and the window has a notice to show ("
                    + (saved == s.bytes ? juce::String ("saved back") : "the next save writes " + juce::String ((int) saved.getSize()) + " bytes of the sound here")
                    + ", notice \"" + rig.proc.stateNotice().substring (0, 40) + "\")");
        rig.proc.setValue (cno::pid::AmpLevel, 0.4f);                           // an edit here
        rig.proc.getStateInformation (saved);
        expect (saved != s.bytes && rig.proc.stateNotice().isEmpty(), "... until something is changed here: then this sound is saved");
    }

    // what does not carry Cnoidal's mark is not Cnoidal's to keep
    const char noise[] = "\x01\x02\x03 nothing of ours at all, of some length, handed over by the host";
    for (const juce::String& text : { juce::String (noise), juce::String ("this is { not JSON") })
    {
        Rig rig;
        rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
        rig.proc.setStateInformation (text.toRawUTF8(), (int) text.getNumBytesAsUTF8());
        juce::MemoryBlock saved;
        rig.proc.getStateInformation (saved);
        expect (rig.proc.stateNotice().isEmpty() && saved.getSize() > 8 && std::memcmp (saved.getData(), "CNOI", 4) == 0,
                "bytes without Cnoidal's mark are not kept, and nothing is said about them");
    }
}

// A file whose name starts with "~" names a place in somebody's home folder to JUCE, not a file in
// the folder it is put into: a sample so named was copied to the wrong place (or not at all), the
// oscillator then named no sample and played Analog Strings, and the import said it had worked.
void tildeFileNames()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Basic Sampler", "Templates"));
    const juce::File outside = runTemp().getChildFile ("Tilde");
    outside.createDirectory();
    // (by their full paths, as a file chooser gives them: getChildFile is the very call that takes such a name for a place)
    const juce::File wav (outside.getFullPathName() + "/~kick.wav"), table (outside.getFullPathName() + "/~table.wav");
    const juce::String here = juce::File::getCurrentWorkingDirectory().getFullPathName();
    const juce::File strayWav (here + "/~kick.wav"), strayTable (here + "/~table.wav");
    writeWav (wav, 48000u, 1, 16, 96000u, 96000);
    writeWav (table, 48000u, 1, 16, 8u * 2048u * 2u, 8 * 2048 * 2);

    const juce::String error = rig.proc.importSample (0, wav);
    const juce::String reference = rig.proc.patch().osc[0].sample;
    const bool stray = strayWav.existsAsFile();
    strayWav.deleteFile();
    expect (error.isEmpty() && reference == "sample:-kick.wav" && Library::sampleDir().getChildFile ("-kick.wav").hasIdenticalContentTo (wav)
             && rig.proc.missingSample (0).isEmpty() && ! stray,
            "a sample whose file name starts with ~ is kept in the samples folder and the oscillator plays it (it names \"" + reference
                + "\"; " + (error.isEmpty() ? juce::String ("no error") : error) + (stray ? "; a copy was left in the working folder" : "") + ")");

    const auto imported = Library::instance().importTableFile (table);
    const bool strayCopy = strayTable.existsAsFile();
    strayTable.deleteFile();
    expect (imported.table != nullptr && imported.kept == Library::wavetableDir().getChildFile ("-table.wav") && imported.kept.existsAsFile() && ! strayCopy,
            "a wavetable file so named is kept in the Wavetables folder (" + (imported.kept == juce::File() ? juce::String ("no copy kept") : imported.kept.getFileName())
                + (strayCopy ? "; a copy was left in the working folder" : "") + ")");

    outside.deleteRecursively();
    Library::sampleDir().deleteRecursively();
    Library::wavetableDir().deleteRecursively();
}

// MIDI learn takes the first controller that moves. It took the last one heard before the window's
// next look: of two that moved together the later, and of a 14-bit controller its fine half (the
// controller 32 higher, sent right after), which then swept the parameter's whole range for the
// smallest move of the knob.
void learnTakesFirstController()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const int cutoff = cno::filterParam (0, cno::FltP::Cutoff);
    auto& map = ControllerMap::shared();
    juce::MidiBuffer midi;
    const auto cc = [&midi] (int number, int value, int at) { midi.addEvent (juce::MidiMessage::controllerEvent (1, number, value), at); };
    const auto learned = [&]
    {
        rig.block (midi);
        rig.proc.serviceControllers();
        const int controller = map.controllerFor (cutoff);
        map.forget (cutoff);
        rig.proc.learnController (-1);
        return controller;
    };

    rig.proc.learnController (cutoff);
    cc (21, 64, 0);
    cc (22, 64, 1);
    int got = learned();
    expect (got == 21, "of two controllers that move in one block, the first is learned (CC " + juce::String (got) + " of 21 then 22)");
    rig.proc.learnController (cutoff);
    cc (22, 64, 0);
    cc (21, 64, 1);
    got = learned();
    expect (got == 22, "in either order (CC " + juce::String (got) + " of 22 then 21)");

    // a 14-bit controller: its coarse half, then its fine half 32 higher
    rig.proc.learnController (cutoff);
    cc (20, 64, 0);
    cc (52, 37, 0);
    got = learned();
    expect (got == 20, "a 14-bit controller is learned by its coarse half (CC " + juce::String (got) + " of 20 then 52)");

    // learning begun between the two halves: the fine half that follows its coarse half is not the one
    cc (20, 64, 0);
    rig.block (midi);
    rig.proc.learnController (cutoff);
    cc (52, 37, 0);
    rig.block (midi);
    rig.proc.serviceControllers();
    expect (map.controllerFor (cutoff) < 0 && rig.proc.learningParam() == cutoff,
            "a fine half that comes right after its coarse half is not learned on its own (CC " + juce::String (map.controllerFor (cutoff)) + ")");
    cc (20, 65, 0);
    cc (52, 12, 0);
    got = learned();
    expect (got == 20, "... the next move of the controller is, by its coarse half (CC " + juce::String (got) + ")");

    // a controller from 33 to 63 that is one of its own is still learned
    rig.proc.learnController (cutoff);
    cc (52, 64, 0);
    cc (52, 65, 1);
    got = learned();
    expect (got == 52, "a controller from 33 to 63 that moves on its own is learned (CC " + juce::String (got) + " of 52)");
}

// A sound begun in a new instance (nothing loaded, no New sound) was saved with the first eleven
// of all the effects as its order for builds before the rack, not the eleven those builds have:
// opened in 1.1, its effects ran in another order.
void newInstanceLegacyOrder()
{
    const auto order = [] (CnoidalProcessor& proc)
    {
        juce::StringArray ids;
        const juce::var sound = proc.stateToVar (false);
        if (auto* list = sound["fx"].getArray())
            for (const auto& item : *list)
                ids.add (item.toString());
        return ids;
    };
    Rig fresh, begun;
    begun.proc.initPatch();                                             // New sound
    const juce::StringArray a = order (fresh.proc), b = order (begun.proc);
    bool legacyOnly = a.size() == cno::kFxLegacy;
    for (const auto& id : a)
        legacyOnly = legacyOnly && juce::isPositiveAndBelow (cno::fxFromId (id.toStdString()), (int) cno::kFxLegacy);
    expect (legacyOnly && a == b, "a new instance writes the order of the eleven effects of 1.0 to 1.2 as New sound does (" + a.joinIntoString (", ")
                + "; New sound: " + b.joinIntoString (", ") + ")");
}

// A number where a sound has text (a name, an effect in the rack, a route's source) is not turned
// into text. JUCE's way of writing a number as text is undefined for one that is not a number,
// which is what a sound handed over as values can hold, and "nan" was then the sound's name.
void numbersAreNotText()
{
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
    juce::var sound = rig.proc.stateToVar (false);
    const juce::var nan (std::numeric_limits<double>::quiet_NaN());
    auto* root = sound.getDynamicObject();
    for (const char* key : { "name", "author", "category", "notes" })
        root->setProperty (key, nan);
    for (const char* key : { "rack", "fx", "macros" })
        if (auto* list = sound[key].getArray())
            for (auto& item : *list)
                item = nan;
    if (auto* oscs = sound["osc"].getArray())
        for (auto& o : *oscs)
        {
            o.getDynamicObject()->setProperty ("table", nan);
            o.getDynamicObject()->setProperty ("sample", nan);
        }
    if (auto* mods = sound["mod"].getArray())
        for (auto& m : *mods)
            for (const char* key : { "src", "dst", "via" })
                m.getDynamicObject()->setProperty (key, nan);

    const juce::String error = rig.proc.applyState (sound, true);
    const Patch p = rig.proc.patch();
    const Patch usual;
    expect (error.isEmpty() && p.name == "Untitled" && p.author.isEmpty() && p.category == "User" && p.notes.isEmpty()
             && p.macroName[0] == usual.macroName[0] && p.osc[0].table == usual.osc[0].table && p.osc[0].sample == usual.osc[0].sample && p.matrix.count == 0,
            "a sound with numbers that are not numbers where its texts belong is read with the usual texts (name \"" + p.name + "\", category \"" + p.category
                + "\", macro 1 \"" + p.macroName[0] + "\", osc A \"" + p.osc[0].table + "\", " + juce::String (p.matrix.count) + " routes; " + error + ")");
    expect (rig.play().isEmpty() && ! Patch::unknownParts (sound).isEmpty(), "... and plays, and the parts that are no names count as parts this version does not know");
}

// A whole number of 19 digits or more does not fit the 64 bits JUCE's JSON reader adds it up in,
// with no check: the value wrapped (undefined in C++), and could come out with the other sign. A
// text with such a number is not read; nor one with an exponent too long for the reader's 32 bits.
void longNumbersRefused()
{
    juce::var v;
    expect (parseJson ("{ \"amt\": 123456789012345678901234567890 }", v, 4096).failed(),
            "a whole number of 30 digits is not read (it read as " + v["amt"].toString() + ")");
    expect (parseJson ("[ 1, -9999999999999999999, 2 ]", v, 4096).failed(), "nor one of 19 digits with a minus sign");
    expect (parseJson ("[ 1234567890123456789012345.5e3 ]", v, 4096).failed(), "nor one that goes on with a fraction and an exponent");
    expect (parseJson ("[ 1e99999999999 ]", v, 4096).failed(), "nor a number with an exponent of eleven digits");

    expect (parseJson ("[ 123456789012345678, -123456789012345678 ]", v, 4096).wasOk() && (juce::int64) v[0] == 123456789012345678ll && (juce::int64) v[1] == -123456789012345678ll,
            "a whole number of 18 digits is read as it is");
    expect (parseJson ("[ 0.30000001192092895507812500000, 1.5e-300, 2.5E+12, 0.000001234567890123456789012345 ]", v, 4096).wasOk()
             && std::abs ((double) v[0] - 0.30000001192092896) < 1.0e-15 && (double) v[1] > 0.0 && juce::exactlyEqual ((double) v[2], 2.5e12)
             && std::abs ((double) v[3] - 1.234567890123456789e-6) < 1.0e-15,
            "digits after the point may be as many as they like, and exponents as usual");
    expect (parseJson ("{ \"1234567890123456789012345\": \"99999999999999999999\" }", v, 4096).wasOk(), "digits inside a name or a text are not a number");

    // a preset with such a number in it is not loaded
    Rig rig;
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Acid Arp", {}));
    juce::String json = juce::JSON::toString (rig.proc.stateToVar (false), true);
    json = json.replaceFirstOccurrenceOf ("\"amt\": ", "\"amt\": 99999999999999999999");
    rig.proc.loadPreset (rig.proc.presets.indexOf ("Init", {}));
    const juce::File file = runTemp().getChildFile ("Long Number" + PresetManager::fileExtension());
    file.replaceWithText (json);
    const juce::String error = rig.proc.loadPresetFile (file);
    expect (json.contains ("99999999999999999999") && error.isNotEmpty() && rig.proc.currentPatchName() == "Init",
            "a preset with a 20-digit amount on a route is not loaded (" + (error.isEmpty() ? "it loaded as " + rig.proc.currentPatchName() : error) + ")");
    file.deleteFile();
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
    { "non-finite-routes",     nonFiniteRoutes,        nullptr },
    { "typed-not-a-number",    typedNotANumber,        nullptr },
    { "patterns-held-in-range", patternsHeldInRange,   nullptr },
    { "big-sample-kept-in-part", bigSampleKeptInPart,  nullptr },
    { "loose-user-preset",     looseUserPreset,        nullptr },
    { "untrusted-json",        untrustedJson,          nullptr },
    { "non-finite-transport",  nonFiniteTransport,     nullptr },
    { "stale-pid-file",        stalePidFile,           nullptr },
    { "server-files",          serverFiles,            nullptr },
    { "editor-saved-size",     editorOpensAtSavedSize, nullptr },
    { "lying-wav-headers",     lyingWavHeaders,        nullptr },
    { "bypass-clears-tails",   bypassClearsTails,      nullptr },
    { "bypass-follows-pedal",  bypassFollowsPedal,     nullptr },
    { "controllers-and-automation", controllersAndAutomation, nullptr },
    { "copy-to-other-side-told", copyToOtherSideTellsHost, nullptr },
    { "controller-hold-lets-go", controllerHoldLetsGo,    nullptr },
    { "controller-overtaken",  controllerOvertakenByAutomation, nullptr },
    { "ask-waits-for-held-control", askWaitsForHeldControl, nullptr },
    { "ask-cancel-before-start", askCancelBeforeStart, nullptr },
    { "empty-block-midi",      emptyBlockMidi,         nullptr },
    { "event-flood",           eventFlood,             nullptr },
    { "on-screen-keyboard",    onScreenKeyboard,       nullptr },
    { "destroyed-off-thread",  destroyedOffTheMessageThread, nullptr },
    { "destroyed-during-long-call", destroyedDuringLongCall, nullptr },
    { "full-disk",             fullDisk,               nullptr },
    { "preset-names-inside",   presetNamesStayInside,  nullptr },
    { "preset-replace-agreed", presetReplaceNeedsAgreement, nullptr },
    { "preset-identity",       presetIdentityByOrigin, nullptr },
    { "damaged-settings",      damagedSettingsKept,    nullptr },
    { "clicks-while-idle",     clicksWhileIdle,        nullptr },
    { "values-stay-put",       valuesStayPut,          nullptr },
    { "preset-names-for-host", presetNamesForTheHost,  nullptr },
    { "sample-names-kept",     sampleNamesKept,        nullptr },
    { "save-during-load",      saveDuringLoad,         nullptr },
    { "host-told-of-loads",    hostToldOfLoads,        nullptr },
    { "newer-state-kept",      newerStateKept,         nullptr },
    { "newer-parts-kept",      newerPartsKept,         nullptr },
    { "newer-parts-elsewhere", newerPartsElsewhereKept, nullptr },
    { "tuning-in-newer-project", tuningKeptInNewerProject, nullptr },
    { "settings-two-programs", settingsFromTwoPrograms, nullptr },
    { "settings-lock",         settingsLockHonoured,   nullptr },
    { "controllers-without-file", controllersWithoutSettingsFile, nullptr },
    { "preset-scan-shallow",   presetScanStaysShallow, nullptr },
    { "special-files",         specialFiles,           nullptr },
    { "wavetable-import",      wavetableImport,        nullptr },
    { "sample-paths",          samplePaths,            nullptr },
    { "preset-loading",        presetLoading,          nullptr },
    { "effects-rack",          effectsRack,            nullptr },
    { "effects-switched-on",   switchedOnJoinsRack,    nullptr },
    { "json-names",            namesInJson,            nullptr },
    { "factory-bank-room",     factoryBankRoom,        nullptr },
    { "wavetable-import-late", wavetableImportLate,    nullptr },
    { "wavetable-drop",        wavetableDrop,          nullptr },
    { "controller-write-back", controllerWriteBack,    nullptr },
    { "linked-files",          linkedFilesWrittenThrough, nullptr },
    { "accent-spellings",      accentSpellings,        nullptr },
    { "comma-locale",          commaLocale,            nullptr },
    { "vst3-parameter-order",  vst3ParameterOrder,     nullptr },
    { "gestures-during-restore", gesturesDuringRestore, nullptr },
    { "links-to-elsewhere",    linksToElsewhereNotWritten, nullptr },
    { "long-text-held",        longTextHeld,           nullptr },
    { "found-sample-keeps-root", foundSampleKeepsRootAndLoop, nullptr },
    { "surrogates-in-text",    surrogatesInText,       nullptr },
    { "refused-state-kept",    refusedStateKept,       nullptr },
    { "tilde-file-names",      tildeFileNames,         nullptr },
    { "learn-first-controller", learnTakesFirstController, nullptr },
    { "legacy-effect-order",   newInstanceLegacyOrder, nullptr },
    { "numbers-not-text",      numbersAreNotText,      nullptr },
    { "long-numbers",          longNumbersRefused,     nullptr },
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

    runTemp().deleteRecursively();
    std::cout << checks << " checks, " << failures << " failed, " << pending << " cases pending" << std::endl;
    return failures == 0 ? 0 : 1;
}

} // namespace cnoidal
