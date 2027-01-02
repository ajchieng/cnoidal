// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// CnoidalTool - development helper. Not part of the product.
//
//   CnoidalTool snapshot <out.png> [--tab 0|1|2|3] [--browser] [--save] [--scale 1.0] [--preset "Name"] [--silent] [--standalone]
//                                 [--wavetable <osc> [--blank]] [--learn <parameter id>] [--do "click:x,y;..."]
//                                 [--night] [--ask empty|reply|more|working|error|loading|reading|asleep|notinstalled|nomodel|failed]
//                                 --ask puts a prepared conversation or model state on the ASK page; no model is asked
//                                 nothing is shown on screen while it works; --window uses a real window instead
//   CnoidalTool render   <preset name | file.cnopreset> <out.wav> [--seconds 4] [--note 60] [--chord]
//                        [--chords "48,55,58,62;46,53,57,60" [--hold 2.5] [--gap 0.1] [--tail 3] [--velocity 0.8]]
//   CnoidalTool presets  <output folder> [--replace] [--pack <name>] [--jobs <n>] [--bank <file>]
//                                                 write the factory bank's review files and the packed bank (built beside
//                                                 them, swapped in when all of it succeeded); a folder with presets the
//                                                 bank does not name needs --replace; --pack levels only that pack; one
//                                                 run at a time per folder, and a run stopped part-way is undone or
//                                                 finished by the next from its record (<folder>.bank-transaction)
//   CnoidalTool bank                              the preset files built into the plug-in are the bank the code describes
//   CnoidalTool check [--verbose]                 play every factory preset; check its level against the bank's targets
//   CnoidalTool state                             save / restore round trip of every preset
//   CnoidalTool user [--trash]                    saving, listing, stepping, importing and deleting the user's own presets;
//                                                 a folder named by CNOIDAL_USER_DIR has to be empty
//   CnoidalTool edits                             undo and redo, MIDI learn and the wavetable editor's model;
//                                                 a folder named by CNOIDAL_USER_DIR has to be empty here as well
//   CnoidalTool ui [--only <case>]                the editor itself, worked with a scripted mouse and keyboard and with no
//                                                 window on screen; a folder named by CNOIDAL_USER_DIR has to be empty
//   CnoidalTool processor [--long] [--only <case>]  damaged saved states, lying audio files, a broken host clock: what the
//                                                 plug-in does with input it did not write (Tests/ProcessorTests.cpp)
//   CnoidalTool repeat [--preset "Name"]          a render after a reset is the same every time, whatever came before
//   CnoidalTool fingerprint [--write]             every factory preset's level, attack, tail and spectrum against the ones recorded
//                                                 in Tests/reference/presets.json; --write records them afresh
//   CnoidalTool survey [--category X] [--note N]  measured attack, tail, balance, offset, brightness and pitch per preset
//   CnoidalTool sample <audio file>               what a file loads as: length, rate, root note
//   CnoidalTool icon <out.png>                    draw the application icon
//   CnoidalTool tool-check [--verbose]            this tool's own workings: a failed JUCE check ends a run with status 1,
//                                                 a test's wait follows the work, what fingerprint --write and presets report
//
// Every command works in a scratch user folder of its own and leaves the real ~/Music/Cnoidal and
// its settings alone, except ask and chat, which keep the sounds they make there. Add
// --real-user-folder to use the real one (to render a sound of your own, say), or set
// CNOIDAL_USER_DIR to name another folder.
//
// Text to sound (a development prototype; needs the model server from scripts/ai-server.sh):
//   CnoidalTool ask "<description>" [--from "<preset>"] [--out <folder>]
//                                                 one sound from a description: a preset and an audio file, in
//                                                 ~/Music/Cnoidal/AI Sessions/<date and time> unless --out names a folder
//   CnoidalTool chat [--out <folder>]             the same as a conversation: describe, then "brighter", "less reverb" ...;
//                                                 /save files the sound in your own presets under AI
//   CnoidalTool ask-batch <descriptions file> <out folder>
//                                                 every line of the file (> continues the sound before); timings and a page to listen from
//   CnoidalTool assist-check [--verbose]          the same code checked on prepared replies; needs no model
//   CnoidalTool assist-show reference|grammar|system|describe "<preset>"
//                                                 what the model is given
//   CnoidalTool assist-live ["request"] ["change"] ["change after the sleep"] [--more "<request>|<request>..."]
//                                                 the ASK page's own path against the real model, with no window: START,
//                                                 a new sound, a change, sleep and wake (if CNOIDAL_AI_IDLE_SECONDS is 120
//                                                 or less), STOP. Loads the model; begins only if none is running
//   CnoidalTool ask-bench run <out folder> [--seeds 1,2] [--only round-trip|held-out] [--all] [--limit <n>]
//                                                 the bench (docs/ask-plan.md): round trips from Tests/ask-bench/round-trip.txt,
//                                                 the held-out requests of Tests/ask-bench/held-out.txt, once per seed
//   CnoidalTool ask-bench report <run> [<run>]    its scores, or two runs side by side against the spread of their seeds
//   CnoidalTool ask-bench rescore <run> <new folder>   its held-out sounds scored again by the expectations as they are now
//   CnoidalTool ask-bench listen <out> <run> [<run>]   a blind page to rate the held-out sounds 1 to 5
//   CnoidalTool ask-bench tally <page folder> <ratings.json> [--csv <table.csv>]   the ratings per run, the reasons
//                                                 ticked at each rating, new sounds and changes apart; --csv writes one
//                                                 row per sound with its verdict and what the run measured of it
//   CnoidalTool ask-bench check                   the bench's files, leaving out, seeds and ranking; needs no model
//   CnoidalTool ask-bench retrieval <out folder> [--round-trip <file> | --all] [--requests <file>]... [--limit <n>] [--no-synonyms]
//                                                 the shortlist alone, in minutes and with no model: for each round trip, the
//                                                 start rank of the sounds it lists, with the sound left out, then its
//                                                 near-duplicates too; for a request file, what the words find nothing for
//   CnoidalTool shortlist "<request>" [--why] [--clap-port <n>]   the factory sounds ASK would offer to start from; --why gives
//                                                 each one's score; --clap-port blends in the sound search on that port
//   CnoidalTool clap-live ["request"]              the sound search's server as START runs it (no chat model): started, asked for
//                                                 one request's blend with its key, stopped
//   CnoidalTool vocab [--check <synonyms file>]   the bank's words a request can match (categories, tags, words of the
//                                                 descriptions) and how many sounds use each; --check holds a synonym
//                                                 table's right sides to them
#include "Assist/Audition.h"
#include "Assist/SoundCheck.h"
#include "Assist/Session.h"
#include "Assist/SoundDesigner.h"
#include "Assist/SoundSearch.h"
#include "Assist/Synonyms.h"
#include "Plugin/Controllers.h"
#include "Plugin/FactoryBank.h"
#include "Plugin/SafeJson.h"
#include "Plugin/Library.h"
#include "Plugin/Settings.h"
#include "Plugin/PluginProcessor.h"
#include "Plugin/TableDraft.h"
#include "UI/Displays.h"
#include "UI/Header.h"
#include "UI/PluginEditor.h"
#include "UI/SynthPanels.h"

#include "BankQuality.h"
#include "FactoryPresets.h"
#include "PresetBuilder.h"
#include "PresetTags.h"
#include "../Tests/FakeServer.h"
#include "../Tests/TestTime.h"

namespace cnoidal { int processorTests (const juce::StringArray& args); }      // Tests/ProcessorTests.cpp
namespace cnoidal { int assistServerTests (const juce::StringArray& args); }  // Tests/AssistServerTests.cpp
#include "Engine/Scala.h"
#include "Engine/Fft.h"
#include "Engine/WavetableFactory.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <clocale>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <thread>
#include <tuple>

#if JUCE_MAC
 #include <objc/message.h>
 #include <objc/runtime.h>
#endif
#if ! JUCE_WINDOWS
 #include <fcntl.h>
 #include <signal.h>
 #include <sys/file.h>
 #include <unistd.h>
#endif
#if JUCE_LINUX
 #include <dlfcn.h>
#endif

using namespace cnoidal;

namespace
{

constexpr double kRate = assist::Player::kRate;
constexpr int kBlock = assist::Player::kBlock;

void pump (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

// `snapshot` draws the editor in a real window, and the real mouse pointer may happen to be over
// it. Its movements must not get mixed into the scripted ones (a move in the middle of a
// scripted drag ends the drag), so this process stops listening to the real mouse altogether.
void ignoreTheRealMouse()
{
   #if JUCE_MAC
    using Handler = void* (^) (void*);
    static const Handler withoutTheMouse = ^void* (void* event)
    {
        const auto type = ((unsigned long (*) (void*, SEL)) objc_msgSend) (event, sel_registerName ("type"));
        const bool mouse = (type >= 1 && type <= 9) || type == 22 || (type >= 25 && type <= 27);     // buttons, moves, drags, enter and exit, the wheel
        return mouse ? nullptr : event;
    };
    const unsigned long long everything = ~0ull;
    ((void* (*) (void*, SEL, unsigned long long, Handler)) objc_msgSend) ((void*) objc_getClass ("NSEvent"),
                                                                          sel_registerName ("addLocalMonitorForEventsMatchingMask:handler:"),
                                                                          everything, withoutTheMouse);
   #endif
}

// The window that is not there (NoWindow, below) has no X window behind it on Linux, and JUCE still
// asks X to change things about it: which mouse pointer shows over it, for one. X answers that
// there is no such window, and Xlib's own way with such an answer is to end the process. JUCE
// hands Xlib a handler that lets them go only in an application of its own (Cnoidal's standalone
// one, say); a plug-in has its host's. This program is neither, so it hands over one of its own.
void letXComplaintsGo()
{
   #if JUCE_LINUX
    using Handler = int (*) (void*, void*);                     // int (*) (Display*, XErrorEvent*)
    if (void* x = ::dlopen ("libX11.so.6", RTLD_LAZY))           // (the library JUCE uses; not there, no X)
        if (auto set = reinterpret_cast<Handler (*) (Handler)> (::dlsym (x, "XSetErrorHandler")))
            set ([] (void*, void*) { return 0; });
   #endif
}

// A window that is not there. The editor believes it is on screen and takes scripted mouse and
// key presses the usual way, but nothing appears on the real screen, and the real mouse and
// keyboard cannot reach it.
struct NoWindow final : public juce::ComponentPeer
{
    NoWindow (juce::Component& c, int flags) : juce::ComponentPeer (c, flags) {}

    using juce::ComponentPeer::localToGlobal;
    using juce::ComponentPeer::globalToLocal;

    void* getNativeHandle() const override                                      { return nullptr; }
    void setVisible (bool) override                                             {}
    void setTitle (const juce::String&) override                                {}
    void setBounds (const juce::Rectangle<int>& b, bool) override               { bounds = b; }
    juce::Rectangle<int> getBounds() const override                             { return bounds; }
    juce::Point<float> localToGlobal (juce::Point<float> p) override            { return p + bounds.getPosition().toFloat(); }
    juce::Point<float> globalToLocal (juce::Point<float> p) override            { return p - bounds.getPosition().toFloat(); }
    void setMinimised (bool) override                                           {}
    bool isMinimised() const override                                           { return false; }
    bool isShowing() const override                                             { return true; }
    void setFullScreen (bool) override                                          {}
    bool isFullScreen() const override                                          { return false; }
    void setIcon (const juce::Image&) override                                  {}
    bool contains (juce::Point<int> p, bool) const override                     { return bounds.withZeroOrigin().contains (p); }
    OptionalBorderSize getFrameSizeIfPresent() const override                   { return {}; }
    juce::BorderSize<int> getFrameSize() const override                         { return {}; }
    bool setAlwaysOnTop (bool) override                                         { return true; }
    void toFront (bool) override                                                {}
    void toBehind (juce::ComponentPeer*) override                               {}
    bool isFocused() const override                                             { return focused; }
    void grabFocus() override                                                   { focused = true; }
    void textInputRequired (juce::Point<int>, juce::TextInputTarget&) override  {}
    void repaint (const juce::Rectangle<int>& r) override                        { repainted.add (r); }
    void performAnyPendingRepaintsNow() override                                {}
    void setAlpha (float) override                                              {}
    juce::StringArray getAvailableRenderingEngines() override                   { return { "None" }; }

    juce::Rectangle<int> bounds;
    juce::RectangleList<int> repainted;                 // what the editor has asked to have drawn again
    bool focused = false;
};

// The editor, put where it can be worked: by default on a window that is not there. A real
// window (realWindow) shows on the screen of whoever is at the machine and can take their
// keyboard, so that is only for when somebody asks to watch.
struct Stage final : public juce::Component
{
    Stage (juce::AudioProcessorEditor& e, bool realWindow) : editor (e), real (realWindow)
    {
        setOpaque (true);
        setBounds (40, 40, editor.getWidth(), editor.getHeight());
        addAndMakeVisible (editor);
        editor.setTopLeftPosition (0, 0);
        if (real)
            ignoreTheRealMouse();
        addToDesktop (0);
        setVisible (true);
    }

    ~Stage() override
    {
        removeFromDesktop();
        removeChildComponent (&editor);
    }

    void paint (juce::Graphics& g) override     { g.fillAll (juce::Colours::black); }

    juce::ComponentPeer* createNewPeer (int flags, void* native) override
    {
        if (real)
            return juce::Component::createNewPeer (flags, native);
        return new NoWindow (*this, flags);
    }

    juce::AudioProcessorEditor& editor;
    const bool real;
};

// The whole plug-in processor, played without a host. It is also a player for the listening code
// in Source/Assist/Audition (levelling and measuring a sound).
struct Host final : public assist::Player
{
    Host()
    {
        proc.setPlayConfigDetails (0, 2, kRate, kBlock);
        proc.prepareToPlay (kRate, kBlock);
    }

    ~Host() override { proc.releaseResources(); }

    bool load (const assist::Sound& sound) override            { return proc.applyState (sound.toVar(), true).isEmpty(); }
    void setParam (int paramId, float realValue) override      { proc.setValue (paramId, realValue); }
    void reset() override                                      { proc.reset(); }
    void noteOn (int note, float velocity = 0.8f) override     { pending.addEvent (juce::MidiMessage::noteOn (1, note, velocity), 0); }
    void noteOff (int note) override                           { pending.addEvent (juce::MidiMessage::noteOff (1, note), 0); }
    void controller (int number, int value)                    { pending.addEvent (juce::MidiMessage::controllerEvent (1, number, value), 0); }

    // Runs `blocks` blocks; appends to `out` when given. Returns the processing time in seconds.
    double run (int blocks, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr) override
    {
        double seconds = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            const auto start = juce::Time::getHighResolutionTicks();
            proc.processBlock (buffer, pending);
            seconds += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
            pending.clear();
            if (outL != nullptr) outL->insert (outL->end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + kBlock);
            if (outR != nullptr) outR->insert (outR->end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + kBlock);
        }
        return seconds;
    }

    bool load (const juce::String& nameOrFile)
    {
        const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (nameOrFile);
        juce::String error;
        if (nameOrFile.endsWithIgnoreCase (PresetManager::fileExtension()) && file.existsAsFile())
            error = proc.loadPresetFile (file);
        else
        {
            const int index = proc.presets.indexOf (nameOrFile, {});
            error = index >= 0 ? proc.loadPreset (index) : "No preset called " + nameOrFile;
        }
        if (error.isNotEmpty())
            std::cerr << error << std::endl;
        return error.isEmpty();
    }

    CnoidalProcessor proc;
    juce::AudioBuffer<float> buffer { 2, kBlock };
    juce::MidiBuffer pending;
};

juce::String option (const juce::StringArray& args, const juce::String& name, const juce::String& fallback = {})
{
    const int i = args.indexOf (name);
    return i >= 0 && i + 1 < args.size() ? args[i + 1] : fallback;
}

// The commands that use the model's real server. Every other command is given a record folder of
// its own and a port nothing listens on (see scratchUserFolder), where no server is ever found.
bool asksModel (const juce::StringArray& args)
{
    return juce::StringArray { "ask", "chat", "ask-batch", "ask-score", "assist-live" }.contains (args[0])
        || (args[0] == "ask-bench" && args[1] == "run");
}

// Set when this command was given a record folder of its own (it is not one of asksModel's).
bool givenScratchRunFolder = false;

// Whether this run is held to the tests' rule for the user folder: never the real one, and never
// one that holds anything. (With scratchUserFolder, at the end of this file.)
bool heldToTestFolderRule (const juce::StringArray& args);

bool writeAudio (juce::AudioFormat& format, const juce::File& file, const std::vector<float>& l, const std::vector<float>& r)
{
    file.deleteFile();
    file.getParentDirectory().createDirectory();
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    if (! fileStream->openedOk())
        return false;
    std::unique_ptr<juce::OutputStream> stream (std::move (fileStream));
    auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                      .withSampleRate (kRate)
                                                      .withNumChannels (2)
                                                      .withBitsPerSample (24));
    if (writer == nullptr)
        return false;
    const float* channels[2] = { l.data(), r.data() };
    return writer->writeFromFloatArrays (channels, 2, (int) l.size());
}

bool writeWav (const juce::File& file, const std::vector<float>& l, const std::vector<float>& r)
{
    juce::WavAudioFormat wav;
    return writeAudio (wav, file, l, r);
}

// Levels, auditions and single-note measurements are in Source/Assist/Audition, shared with the plug-in.
using assist::Level, assist::measure, assist::Audition, assist::audition, assist::Measured, assist::measureNote;
using assist::kTargetLoudness, assist::kTargetPeak, assist::slowStart, assist::hear;

// ---------------------------------------------------------------------------------------------
// Prepared replies for the ASK page: what a model might send for "warm pad that opens slowly" and
// then "brighter". They follow the reply format and the factory bank's rules, so nothing is sent
// back for repair.
namespace prepared
{
    const char* const startName = "Seventies Pad";
    const char* const start = "{\"start\": \"Seventies Pad\"}";

    const char* const pad =
        "{\"plan\": \"Slowed the attack to two seconds, lowered the filter so the sound opens as it swells, and lengthened the hall.\", "
        "\"name\": \"Slow Harbour\", \"category\": \"Pad\", "
        "\"notes\": \"A warm pad that opens over two seconds. M1 tone, M2 ensemble, M3 phaser, M4 hall.\", "
        "\"set\": {\"env1_attack\": 2.0, \"env1_release\": 2.2, \"flt2_on\": true, \"flt2_type\": \"LP 12\", \"flt2_cutoff\": 1600.0, \"reverb_decay\": 4.5, \"reverb_mix\": 0.3, \"oscB_level\": 0.55, \"env2_attack\": 2.5}, "
        "\"mod\": [{\"src\": \"env2\", \"dst\": \"flt2_cutoff\", \"amt\": 0.35}]}";
    const char* const brighter =
        "{\"plan\": \"Raised the filter and the wave position for more top end, and let the envelope open it further.\", "
        "\"name\": \"Slow Harbour\", \"category\": \"Pad\", "
        "\"notes\": \"A warm pad that opens over two seconds, now with more air. M1 tone, M2 ensemble, M3 phaser, M4 hall.\", "
        "\"set\": {\"flt2_on\": true, \"flt2_type\": \"LP 12\", \"flt2_cutoff\": 3200.0, \"oscA_pos\": 0.72, \"eq_on\": true, \"eq_high_gain\": 3.0}, "
        "\"mod\": [{\"src\": \"env2\", \"dst\": \"flt2_cutoff\", \"amt\": 0.5}]}";
    const char* const longerTail =
        "{\"plan\": \"Lengthened the release and the hall.\", \"name\": \"Slow Harbour\", \"category\": \"Pad\", "
        "\"notes\": \"A warm pad that opens over two seconds, now with more air. M1 tone, M2 ensemble, M3 phaser, M4 hall.\", "
        "\"set\": {\"env1_release\": 3.5, \"reverb_decay\": 6.0}}";
}

// What a stand-in for llama-server answers to --version: the build START was tested with.
const char* const kStandInVersion = "case \"$1\" in --version) echo \"version: 1.2.0 (build 13368, commit 0)\" >&2; exit 0 ;; esac\n";

// Where a model's program would be if there were one: stand-ins in `folder`, on a port nobody uses.
// `program` is what the stand-in for llama-server does when it is started.
assist::ModelServer::Config standInModel (const juce::File& folder, const juce::String& program = "exec sleep 30")
{
    folder.createDirectory();
    assist::ModelServer::Config config;
    config.program = folder.getChildFile ("stand-in-server");
    config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kStandInVersion) + program + "\n", false, false, "\n");
    config.program.setExecutePermission (true);
    config.model = folder.getChildFile ("Stand-In-Model.gguf");
    config.model.replaceWithText ("not a model");
    config.pidFile = folder.getChildFile ("server.pid");
    config.logFile = folder.getChildFile ("server.log");
    config.port = 47617;
    return config;
}

// A wait for work that is done on another thread, such as a session's answer to a scripted reply.
// A session works on a low-priority thread, which a busy Mac runs many times slower: a wait of a
// fixed time then gave up on work that was still being done (the `assist` test at a load of over
// 100, and `ui` under the thread sanitizer at 45). So the limit is on the work, not on the clock:
// the wait gives up once `limitMs` have passed and this program has also had that much time on a
// processor to do the work in, and in any case after ten times `limitMs`, so that something that
// hangs still fails. On a quiet machine the two are about the same, and a wait ends as before.
//
// This program's time on a processor so far, all its threads together, in milliseconds; negative
// where it cannot be read (on Windows the C library's clock() counts the time on the wall, so
// there only the ten times hold).
double processorMs()
{
   #if JUCE_WINDOWS
    return -1.0;
   #else
    return 1000.0 * (double) std::clock() / (double) CLOCKS_PER_SEC;
   #endif
}

// Whether such a wait is over: `waitedMs` on the clock, `workedMs` on a processor (negative: not known).
bool waitIsOver (double waitedMs, double workedMs, double limitMs)
{
    constexpr double kGenerous = 10.0;
    return waitedMs >= limitMs && (workedMs >= limitMs || waitedMs >= kGenerous * limitMs);
}

// True as soon as `done` says so, which it is asked before every `step`; false when the wait is over.
bool waitWhileWorking (const std::function<bool()>& done, double limitMs, const std::function<void()>& step = [] { pump (5); })
{
    const double began = juce::Time::getMillisecondCounterHiRes(), workedBefore = processorMs();
    for (;;)
    {
        if (done())
            return true;
        if (waitIsOver (juce::Time::getMillisecondCounterHiRes() - began, workedBefore >= 0.0 ? processorMs() - workedBefore : -1.0, limitMs))
            return false;
        step();
    }
}

bool waitUntilIdle (assist::Session& session, int timeoutMs = 60000)
{
    waitWhileWorking ([&session] { return session.isIdle(); }, test::timeLimit (timeoutMs), [] { pump (10); });
    pump (40);
    return session.isIdle();
}

assist::Sound soundIn (CnoidalProcessor& proc)
{
    assist::Sound sound;
    juce::String error;
    assist::Sound::fromVar (proc.stateToVar (false), sound, error);
    return sound;
}

// Puts a prepared conversation or model state behind the ASK page, for a picture of it. This has
// to happen before the window exists. Nothing here asks a model or starts one.
void prepareAskScene (Host& host, const juce::String& scene)
{
    using State = assist::ModelServer::State;
    auto& session = host.proc.assistSession();
    const juce::File folder = Library::userRoot().getChildFile ("Model Stand-In");
    auto config = standInModel (folder);
    config.model = folder.getChildFile ("Qwen3.6-27B-Q4_K_M.gguf");
    config.model.replaceWithText ("not a model");

    const auto pin = [&session] (State state, const juce::String& detail = {}, bool reading = false)
    {
        assist::ModelServer::Status status;
        status.state = state;
        status.detail = detail;
        status.pid = state == State::ready || state == State::asleep || state == State::loading ? 4242 : 0;
        status.canStop = status.pid > 0;
        status.idleSeconds = status.pid > 0 ? 900 : -1;
        status.port = 8090;
        session.pinModelForTests (status, reading, 16.8);
    };

    if (scene == "error")
    {
        // nothing is scripted and nothing runs: the request finds no model and says so
        session.useForTests (nullptr, config);
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, soundIn (host.proc));
        waitUntilIdle (session);
        return;
    }

    auto script = std::make_unique<assist::ScriptedClient>();
    auto* replies = script.get();
    session.useForTests (std::move (script), config);

    if (scene == "missed")
    {
        // an answer that leaves the reverb ringing past its own aim, twice: kept, with the miss listed
        const juce::String shorter = "{\"aim\": {\"attack_ms\": 400, \"held_db\": 0, \"tail_s\": 0.3, \"bright\": \"as it is\"}, "
                                     "\"plan\": \"Shorten the amp envelope's release so the note stops soon after the key.\", \"set\": {\"env1_release\": 0.1}}";
        replies->replies = { prepared::start, prepared::pad, shorter, shorter };
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, soundIn (host.proc));
        waitUntilIdle (session);
        session.ask ("much shorter release", assist::Session::Mode::changeSound, soundIn (host.proc));
        waitUntilIdle (session);
        pin (State::ready);
    }
    else if (scene == "reply" || scene == "working")
    {
        replies->replies = { prepared::start, prepared::pad, prepared::brighter, prepared::longerTail };
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, soundIn (host.proc));
        waitUntilIdle (session);
        session.ask ("brighter", assist::Session::Mode::changeSound, soundIn (host.proc));
        waitUntilIdle (session);
        if (scene == "working")
        {
            replies->delayMs = 10 * 60 * 1000;          // still being written when the picture is taken
            session.ask ("less reverb, longer tail", assist::Session::Mode::changeSound, soundIn (host.proc));
            pump (2600);
        }
        pin (State::ready);
    }
    else if (scene == "more")
    {
        // a new sound just made, with 3 MORE under it
        replies->replies = { prepared::start, prepared::pad };
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, soundIn (host.proc));
        waitUntilIdle (session);
        pin (State::ready);
    }
    else if (scene == "held")
    {
        // a reply that arrives after another preset was chosen: held, with LOAD IT and KEEP MINE
        replies->replies = { prepared::start, prepared::pad, prepared::brighter };
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, soundIn (host.proc));
        waitUntilIdle (session);
        replies->delayMs = 400;
        session.ask ("brighter", assist::Session::Mode::changeSound, soundIn (host.proc));
        pump (100);
        host.load ("Init");
        waitUntilIdle (session);
        pin (State::ready);
    }
    else if (scene == "loading")        pin (State::loading);
    else if (scene == "reading")        pin (State::ready, {}, true);
    else if (scene == "asleep")         pin (State::asleep);
    else if (scene == "notinstalled")   pin (State::notInstalled, "/opt/homebrew/bin/llama-server");
    else if (scene == "nomodel")        pin (State::noModel, juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                                                 .getChildFile ("Library/Application Support/Cnoidal/Models/Qwen3.6-27B-Q4_K_M.gguf").getFullPathName());
    else if (scene == "failed")         pin (State::failed, "error: failed to load model: not enough memory");
    else if (scene == "stranger")       pin (State::stranger);
    else                                pin (State::stopped);
}

// ---------------------------------------------------------------------------------------------
int snapshot (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    Host host;
    const juce::String preset = option (args, "--preset");
    if (preset.isNotEmpty() && ! host.load (preset))
    {
        std::cout << "No preset or preset file called \"" << preset << "\"; nothing drawn." << std::endl;
        return 1;
    }
    if (const juce::String scene = option (args, "--ask"); scene.isNotEmpty())
        prepareAskScene (host, scene);
    host.proc.ownTempoShown = args.contains ("--standalone");      // the window as the standalone app has it (TEMPO)

    std::unique_ptr<juce::AudioProcessorEditor> editor (host.proc.createEditor());
    auto* cnoidal = dynamic_cast<CnoidalEditor*> (editor.get());
    if (cnoidal == nullptr)
        return 1;

    const float scale = option (args, "--scale", "1").getFloatValue();
    editor->setSize (juce::roundToInt ((float) kEditorWidth * scale), juce::roundToInt ((float) kEditorHeight * scale));
    Stage stage (*editor, args.contains ("--window"));
    if (args.contains ("--night") != isNightPalette())
    {
        CnoidalEditor::setNightChart (args.contains ("--night"));       // (this run's settings folder remembers it)
        pump (60);
    }

    cnoidal->showTab (option (args, "--tab", "0").getIntValue());
    if (args.contains ("--browser")) cnoidal->showBrowser (true);
    if (args.contains ("--save"))    cnoidal->showSaveDialog (true);
    if (args.contains ("--wavetable")) cnoidal->showWavetableEditor (option (args, "--wavetable", "0").getIntValue(), args.contains ("--blank"));
    if (args.contains ("--learn"))   host.proc.learnController (cno::findParam (option (args, "--learn").toStdString()));

    // play a chord so the scope, meters and modulation rings have something to show
    if (! args.contains ("--silent"))
        for (int note : { 48, 60, 64, 67 })
            host.noteOn (note);

    for (int i = 0; i < 16; ++i)
    {
        host.run (6);
        pump (25);
    }

    // scripted mouse gestures, in base (1280 x 832) coordinates:
    //   click:x,y  rclick:x,y  dclick:x,y  drag:x1,y1,x2,y2  move:x,y  wait:ms  type:text  key:return|escape|undo|redo|left|right  cc:number,value
    if (auto* peer = stage.getPeer())
    {
        const auto send = [&] (juce::Point<float> p, juce::ModifierKeys mods)
        {
            peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p * scale, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
            pump (30);
        };

        for (const auto& step : juce::StringArray::fromTokens (option (args, "--do"), ";", {}))
        {
            const juce::String verb = step.upToFirstOccurrenceOf (":", false, false).trim();
            const juce::String rest = step.fromFirstOccurrenceOf (":", false, false);
            const auto n = juce::StringArray::fromTokens (rest, ",", {});
            const juce::Point<float> a (n[0].getFloatValue(), n[1].getFloatValue()), b (n[2].getFloatValue(), n[3].getFloatValue());
            const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier), right (juce::ModifierKeys::rightButtonModifier);

            if (verb == "move")        send (a, none);
            else if (verb == "click")  { send (a, none); send (a, left); send (a, none); }
            else if (verb == "rclick")
            {
                // a right-click opens a menu, and a menu is a real window even when the editor's is not
                if (args.contains ("--window")) { send (a, none); send (a, right); send (a, none); }
                else                            std::cout << "rclick skipped: it would open a real menu on screen (use --window to allow it)" << std::endl;
            }
            else if (verb == "aclick")      // alt-click: keyboard modifiers come from the global state, not from the event
            {
                juce::ModifierKeys::currentModifiers = juce::ModifierKeys (juce::ModifierKeys::altModifier);
                send (a, none); send (a, left); send (a, none);
                juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
            }
            else if (verb == "dclick") { send (a, none); send (a, left); send (a, none); send (a, left); send (a, none); }
            else if (verb == "drag")
            {
                send (a, none);
                send (a, left);
                for (int i = 1; i <= 8; ++i)
                    send (a + (b - a) * ((float) i / 8.0f), left);
                send (b, none);
            }
            else if (verb == "hold")   { send (a, none); send (a, left); for (int i = 1; i <= 8; ++i) send (a + (b - a) * ((float) i / 8.0f), left); }
            else if (verb == "wait")   pump (rest.getIntValue());
            else if (verb == "cc")     host.controller (n[0].getIntValue(), n[1].getIntValue());     // a MIDI controller moves
            else if (verb == "type")
            {
                for (auto c : rest)
                {
                    peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                    pump (10);
                }
            }
            else if (verb == "key")
            {
                const int command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
                const juce::KeyPress press = rest == "return" ? juce::KeyPress (juce::KeyPress::returnKey)
                                           : rest == "undo"   ? juce::KeyPress ('z', command, 0)
                                           : rest == "redo"   ? juce::KeyPress ('z', command | shift, 0)
                                           : rest == "left"   ? juce::KeyPress (juce::KeyPress::leftKey)
                                           : rest == "right"  ? juce::KeyPress (juce::KeyPress::rightKey)
                                                              : juce::KeyPress (juce::KeyPress::escapeKey);
                peer->handleKeyPress (press);
                pump (30);
            }

            host.run (4);
            pump (60);
        }
    }

    for (int i = 0; i < 8; ++i)
    {
        host.run (6);
        pump (25);
    }

    const juce::Image image = editor->createComponentSnapshot (editor->getLocalBounds(), true, option (args, "--density", "1").getFloatValue());
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    out.deleteFile();
    out.getParentDirectory().createDirectory();
    juce::FileOutputStream stream (out);
    const bool ok = stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);

    // what the wavetable editor is letting the oscillator play (its drawing, built in the background)
    if (args.contains ("--wavetable"))
    {
        const int osc = option (args, "--wavetable", "0").getIntValue();
        if (const auto table = host.proc.previewedTable (osc))
        {
            double sum = 0.0;
            for (const float x : table->sourceData()) sum += std::abs ((double) x);
            std::cout << "listening to \"" << table->name() << "\": " << table->numFrames() << " frame(s), mean level "
                      << juce::String (sum / (double) juce::jmax ((size_t) 1, table->sourceData().size()), 5) << std::endl;
        }
        else
            std::cout << "the oscillator is playing its own table (" << host.proc.patch().osc[juce::jlimit (0, cno::kNumOscs - 1, osc)].table << ")" << std::endl;
    }

    std::cout << (ok ? "wrote " : "could not write ") << out.getFullPathName() << std::endl;
    return ok ? 0 : 1;
}

// Pop-up menus close themselves when the process is not in front, so they cannot be captured
// with `snapshot`. This draws one with the same look-and-feel calls instead.
int menuSample (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    CnoidalLookAndFeel look;
    struct Entry { const char* text; bool separator, header, active, highlighted, ticked, sub; };
    const Entry entries[] = {
        { "Filter 1 Cutoff", false, true, true, false, false, false },
        { "Reset to 2.00 kHz", false, false, true, false, false, false },
        { "Enter value...", false, false, true, true, false, false },
        { "", true, false, true, false, false, false },
        { "Add modulation", false, false, true, false, false, true },
        { "LFO 1   +25%", false, false, true, false, true, true },
        { "Not available", false, false, false, false, false, false } };

    int width = 0, total = 2 * look.getPopupMenuBorderSize();
    std::vector<int> heights;
    for (const auto& e : entries)
    {
        int w = 0, h = 0;
        look.getIdealPopupMenuItemSize (e.text, e.separator, 22, w, h);
        if (e.header) h = 22;
        width = juce::jmax (width, w);
        heights.push_back (h);
        total += h;
    }

    juce::Image image (juce::Image::ARGB, (width + 40) * 2, (total + 40) * 2, true);
    {
        juce::Graphics g (image);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        g.fillAll (col::bg);
        g.setOrigin (20, 20);
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (0, 0, width, total);
            look.drawPopupMenuBackground (g, width, total);
        }
        int y = look.getPopupMenuBorderSize();
        for (size_t i = 0; i < heights.size(); ++i)
        {
            const auto& e = entries[i];
            const juce::Rectangle<int> area (0, y, width, heights[i]);
            if (e.header) look.drawPopupMenuSectionHeader (g, area, e.text);
            else          look.drawPopupMenuItem (g, area, e.separator, e.active, e.highlighted, e.ticked, e.sub, e.text, {}, nullptr, nullptr);
            y += heights[i];
        }
        g.setOrigin (0, total + 4);
        look.drawTooltip (g, "Drag onto a knob to modulate it with LFO 1", 280, 24);
    }

    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream) ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
int render (const juce::StringArray& args)
{
    if (args.size() < 3)
        return 2;

    Host host;
    if (! host.load (args[1]))
        return 1;

    const double seconds = option (args, "--seconds", "4").getDoubleValue();
    const int note = option (args, "--note", "60").getIntValue();
    const bool chord = args.contains ("--chord");
    std::vector<float> l, r;
    const auto blocks = [] (double s) { return (int) (s * kRate / kBlock); };

    // --chords "48,55,58,62;46,53,57,60" plays each chord in turn (MIDI notes) for --hold seconds,
    // --gap seconds apart, at --velocity, then lets it ring for --tail seconds.
    if (const juce::String chords = option (args, "--chords"); chords.isNotEmpty())
    {
        const double hold = option (args, "--hold", "2.5").getDoubleValue();
        const double gap = option (args, "--gap", "0.1").getDoubleValue();
        const double tail = option (args, "--tail", "3").getDoubleValue();
        const float velocity = (float) option (args, "--velocity", "0.8").getDoubleValue();
        host.run (8);
        for (const auto& c : juce::StringArray::fromTokens (chords, ";", ""))
        {
            const auto notes = juce::StringArray::fromTokens (c, ",", "");
            for (const auto& n : notes) host.noteOn (n.trim().getIntValue(), velocity);
            host.run (blocks (hold), &l, &r);
            for (const auto& n : notes) host.noteOff (n.trim().getIntValue());
            host.run (blocks (gap), &l, &r);
        }
        host.run (blocks (tail), &l, &r);
    }
    else
    {
        host.run (8);
        host.noteOn (note);
        if (chord) { host.noteOn (note + 4); host.noteOn (note + 7); host.noteOn (note + 12); }
        host.run ((int) (seconds * 0.6 * kRate / kBlock), &l, &r);
        host.noteOff (note);
        if (chord) { host.noteOff (note + 4); host.noteOff (note + 7); host.noteOff (note + 12); }
        host.run ((int) (seconds * 0.4 * kRate / kBlock), &l, &r);
    }

    const Level level = measure (l, r);
    const bool ok = writeWav (juce::File::getCurrentWorkingDirectory().getChildFile (args[2]), l, r);
    std::cout << args[1] << ": peak " << juce::Decibels::gainToDecibels (level.peak) << " dB, rms "
              << juce::Decibels::gainToDecibels (level.rms) << " dB" << (ok ? "" : "  (could not write the file)") << std::endl;
    return ok ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// The file a factory sound is written to in Assets/Presets.
juce::String presetFileName (const Patch& patch)
{
    return PresetManager::legalName (patch.category + " - " + patch.name) + PresetManager::fileExtension();
}

// The pack a factory sound is listed under: its own, or "Core" for the sounds made before packs.
juce::String listedPack (const Patch& patch)
{
    return patch.pack.isNotEmpty() ? patch.pack : juce::String ("Core");
}

// Whether the factory sound of this name is levelled and auditioned as a chord though its
// category is played one note at a time (FactoryPreset::playedAsChord). The bank built into the
// plug-in does not carry this, so it is read from the bank's code; factory names are unique.
bool playedAsChord (const juce::String& factoryName)
{
    static const std::set<juce::String> names = []
    {
        std::set<juce::String> chords;
        for (const auto& preset : buildFactoryPresets())
            if (preset.playedAsChord)
                chords.insert (preset.patch.name);
        return chords;
    }();
    return names.count (factoryName) > 0;
}

// Which part of the factory bank a test runs on: "--shard k/n" takes every n-th factory sound
// starting from the k-th (so every part holds a little of each category). No option: all of it.
struct Shard
{
    int k = 1, n = 1;
    explicit Shard (const juce::StringArray& args)
    {
        const juce::String s = option (args, "--shard");
        if (s.isNotEmpty())
        {
            n = juce::jmax (1, s.fromFirstOccurrenceOf ("/", false, false).getIntValue());
            k = juce::jlimit (1, n, s.upToFirstOccurrenceOf ("/", false, false).getIntValue());
        }
    }
    bool takes (int factoryOrdinal) const noexcept   { return factoryOrdinal % n == k - 1; }
    juce::String text() const                        { return n > 1 ? " (part " + juce::String (k) + " of " + juce::String (n) + ")" : juce::String(); }
};

// ---- writing the bank: one run at a time for a folder, and a record of exactly what a run owns
//
// A `presets` run builds the new review folder and compressed bank beside the old ones, then swaps
// them in by renaming. Before it makes anything it writes down, beside the folder, the exact
// names it will build under and move the old ones aside to (BankTransaction, in
// "<folder>.bank-transaction"). A run stopped part-way (Ctrl-C, a closed pipe, a crash) is undone
// or finished by the next one from that record alone: it touches the paths named there and
// nothing else. The old clean-up went by name patterns, before even looking at the command: a run
// that then refused its folder had already deleted a folder of someone's own that happened to be
// called Presets.previous-personal, and a second run deleted the folder a first was still
// building. Now a second run for the same folder stops at once (BankLock), and anything that only
// looks like a left-over is said and left alone.

// One run at a time for a folder. Not a wait: the other run takes minutes. (A lock on a file beside
// the folder, taken per opening of that file, so two runs in one process keep out of each other too.)
struct BankLock
{
    explicit BankLock (const juce::File& target)
    {
       #if JUCE_WINDOWS
        named = std::make_unique<juce::InterProcessLock> ("CnoidalBank-" + juce::String::toHexString (target.getFullPathName().hashCode64()));
        held = named->enter (0);
       #else
        const juce::File f = target.getSiblingFile (target.getFileName() + ".bank-lock");
        if (f.getParentDirectory().createDirectory().wasOk())
            fd = ::open (f.getFullPathName().toRawUTF8(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
        held = fd >= 0 && ::flock (fd, LOCK_EX | LOCK_NB) == 0;
       #endif
    }
    ~BankLock()
    {
       #if JUCE_WINDOWS
        if (held) named->exit();
       #else
        if (fd >= 0) ::close (fd);
       #endif
    }
    bool held = false;
   #if JUCE_WINDOWS
    std::unique_ptr<juce::InterProcessLock> named;
   #else
    int fd = -1;
   #endif
    JUCE_DECLARE_NON_COPYABLE (BankLock)
};

// What one run owns, and how far it has got.
struct BankTransaction
{
    juce::File target, bankFile;                // the review folder and the compressed bank
    juce::File staging, stagingBank;            // the new ones, being built beside them
    juce::File previous, previousBank;          // where the old ones go while the new ones are put in place
    bool committing = false;                    // both new ones are complete, and the swap has begun

    static juce::File recordFor (const juce::File& target) { return target.getSiblingFile (target.getFileName() + ".bank-transaction"); }
    juce::File record() const                   { return recordFor (target); }

    // New names, each with a token of its own, beside the folder and the bank.
    static BankTransaction begin (const juce::File& target, const juce::File& bankFile)
    {
        // (16 hex digits always: .gitignore leaves out these names, and only these)
        const auto token = [] { return juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()).paddedLeft ('0', 16); };
        BankTransaction t;
        t.target = target;
        t.bankFile = bankFile;
        t.staging = target.getSiblingFile (target.getFileName() + ".building-" + token());
        t.stagingBank = bankFile.getSiblingFile (bankFile.getFileName() + ".building-" + token());
        t.previous = target.getSiblingFile (target.getFileName() + ".previous-" + token());
        t.previousBank = bankFile.getSiblingFile (bankFile.getFileName() + ".previous-" + token());
        return t;
    }

    bool save() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("target", target.getFullPathName());
        o->setProperty ("bank", bankFile.getFullPathName());
        o->setProperty ("staging", staging.getFullPathName());
        o->setProperty ("stagingBank", stagingBank.getFullPathName());
        o->setProperty ("previous", previous.getFullPathName());
        o->setProperty ("previousBank", previousBank.getFullPathName());
        o->setProperty ("committing", committing);
        return record().replaceWithText (juce::JSON::toString (juce::var (o), false));      // (written beside it and renamed into place)
    }
    void forget() const                         { record().deleteFile(); }

    // The record beside this folder, if there is one. It is acted on only if every path in it is one
    // this tool would have chosen for this folder and bank: a name beside them, of the form begin()
    // gives. Anything else is not this tool's, and `why` says so.
    static std::optional<BankTransaction> load (const juce::File& target, const juce::File& bankFile, juce::String& why)
    {
        const juce::File file = recordFor (target);
        if (! file.existsAsFile())
            return std::nullopt;
        juce::var v;
        if (parseJsonFile (file, v, 64 * 1024).failed() || ! v.isObject())
        {
            why = file.getFileName() + " cannot be read";
            return std::nullopt;
        }
        const auto ours = [] (const juce::var& path, const juce::File& beside, const char* kind) -> juce::File
        {
            const juce::File f (path.toString());
            const juce::String start = beside.getFileName() + kind;
            const juce::String token = f.getFileName().fromFirstOccurrenceOf (start, false, false);
            const bool formed = juce::File::isAbsolutePath (path.toString()) && f.getParentDirectory() == beside.getParentDirectory()
                             && f.getFileName().startsWith (start) && token.length() == 16 && token.containsOnly ("0123456789abcdef");
            return formed ? f : juce::File();
        };
        BankTransaction t;
        t.target = target;
        t.bankFile = bankFile;
        t.staging = ours (v["staging"], target, ".building-");
        t.stagingBank = ours (v["stagingBank"], bankFile, ".building-");
        t.previous = ours (v["previous"], target, ".previous-");
        t.previousBank = ours (v["previousBank"], bankFile, ".previous-");
        t.committing = (bool) v["committing"];
        if (juce::File (v["target"].toString()) != target || juce::File (v["bank"].toString()) != bankFile
             || t.staging == juce::File() || t.stagingBank == juce::File() || t.previous == juce::File() || t.previousBank == juce::File())
        {
            why = file.getFileName() + " names paths that are not this run's to touch";
            return std::nullopt;
        }
        return t;
    }
};

// A rename that never writes over anything (juce::File::moveFileTo deletes a file in the way first).
bool renameOnly (const juce::File& from, const juce::File& to)
{
    return from.exists() && ! to.exists() && ! to.isSymbolicLink() && from.moveFileTo (to);
}
using BankRename = std::function<bool (const juce::File& from, const juce::File& to)>;

// The swap: the old folder and the old bank are moved aside, the new ones are moved in, and only
// then are the old ones deleted. A rename that fails puts back what had been moved, so the folder
// and the bank are the old pair or the new pair, never one of each. Returns false, with a reason,
// if the new pair is not in place. Leaves `staging` and `stagingBank` for the caller when it fails;
// the record is kept whenever something could not be put back, for the next run.
bool commitBank (BankTransaction& t, const BankRename& rename, juce::String& error)
{
    t.committing = true;
    if (! t.save())
    {
        error = "could not write " + t.record().getFullPathName();
        t.committing = false;
        return false;
    }
    const bool hadFolder = t.target.exists(), hadBank = t.bankFile.exists();
    struct Step { juce::File from, to; };
    std::vector<Step> done;
    const auto move = [&] (const juce::File& from, const juce::File& to)
    {
        if (! rename (from, to))
            return false;
        done.push_back ({ from, to });
        return true;
    };
    const bool moved = (! hadFolder || move (t.target, t.previous))
                    && (! hadBank || move (t.bankFile, t.previousBank))
                    && move (t.staging, t.target)
                    && move (t.stagingBank, t.bankFile);
    if (moved)
    {
        t.previous.deleteRecursively();
        t.previousBank.deleteFile();
        t.forget();
        return true;
    }

    bool back = true;
    for (auto it = done.rbegin(); it != done.rend(); ++it)
        back = rename (it->to, it->from) && back;
    if (back)
    {
        t.committing = false;
        t.save();                                   // (what is left to clear is the new pair, still beside)
        error = "could not put the new bank in place; the folder and the bank were left as they were";
    }
    else
        error = "could not put the new bank in place, nor put everything back: " + t.record().getFullPathName()
              + " says where each is, and the next run finishes or undoes it";
    return false;
}

// Finishes or undoes the run the record beside the folder describes, from the paths it names and
// nothing else. False, with a reason, if it could not (everything is then left as it is). `done`
// says what it did.
bool recoverBank (const juce::File& target, const juce::File& bankFile, juce::StringArray& done, juce::String& error)
{
    juce::String why;
    const auto found = BankTransaction::load (target, bankFile, why);
    if (! found.has_value())
    {
        if (why.isNotEmpty())
        {
            error = why + ", so it was left alone, and so is everything it may name. Look at it, and remove it once nothing it names is needed.";
            return false;
        }
        return true;
    }
    const BankTransaction& t = *found;
    const auto removed = [&done] (const juce::File& f) { if (f.exists() && f.deleteRecursively()) done.add ("removed " + f.getFileName()); };
    const auto putBack = [&] (const juce::File& from, const juce::File& to)
    {
        if (! from.exists() || to.exists())
            return true;
        if (! renameOnly (from, to))
            return false;
        done.add ("put " + from.getFileName() + " back as " + to.getFileName());
        return true;
    };

    if (t.committing && ! t.staging.exists())
    {
        // The new folder is in place: the swap is finished (the new bank, if it had not been moved
        // in yet, goes in), and the old pair goes.
        if (t.stagingBank.exists() && ! putBack (t.stagingBank, t.bankFile))
        {
            error = "could not move " + t.stagingBank.getFullPathName() + " to " + t.bankFile.getFullPathName();
            return false;
        }
        if (t.stagingBank.exists())
        {
            error = t.bankFile.getFullPathName() + " is there, and so is the new bank a stopped run made, " + t.stagingBank.getFileName()
                  + ": which to keep is not this tool's to guess";
            return false;
        }
        removed (t.previous);
        removed (t.previousBank);
    }
    else
    {
        // The new pair was not finished, or not put in place: the old one goes back where it was.
        if (! putBack (t.previous, t.target) || ! putBack (t.previousBank, t.bankFile))
        {
            error = "could not put the folder or the bank a stopped run had moved aside back in place";
            return false;
        }
        removed (t.staging);
        removed (t.stagingBank);
    }
    t.forget();
    return true;
}

// Names beside the folder and the bank that look like what a run leaves behind but are not in any
// record: said, and left alone.
juce::StringArray bankLookalikes (const juce::File& target, const juce::File& bankFile)
{
    juce::StringArray found;
    for (const auto& [folder, pattern] : { std::pair { target.getParentDirectory(), target.getFileName() + ".building-*" },
                                           std::pair { target.getParentDirectory(), target.getFileName() + ".previous-*" },
                                           std::pair { bankFile.getParentDirectory(), bankFile.getFileName() + ".building-*" },
                                           std::pair { bankFile.getParentDirectory(), bankFile.getFileName() + ".previous-*" } })
        for (const auto& f : folder.findChildFiles (juce::File::findFilesAndDirectories, false, pattern))
            found.add (f.getFileName());
    return found;
}

// Writes the factory bank: a .cnopreset file per sound into the folder given (for review and
// diffs), and the compressed bank the plug-in carries beside it (Assets/Bank/factory.cnobank, or
// --bank <file>). Every sound is levelled by playing it; --pack <name> levels only that pack's
// sounds and keeps every other sound's level as its file has it. --jobs <n> levels on n threads.
// A folder that holds presets the bank does not name is written over only with --replace.
int writePresets (const juce::StringArray& given)
{
    juce::StringArray args (given);
    const bool replace = args.contains ("--replace");
    args.removeString ("--replace");
    if (args.size() < 2 || args[1].startsWith ("--"))
        return 2;
    const juce::File target = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    const juce::File bankFile = args.contains ("--bank") ? juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--bank"))
                                                         : target.getSiblingFile ("Bank").getChildFile ("factory.cnobank");
    const juce::String onlyPack = option (args, "--pack");
    const int jobs = juce::jlimit (1, 16, option (args, "--jobs", juce::String (juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2))).getIntValue());

    // Everything the command says is checked before anything on disk is touched.
    const auto bank = buildFactoryPresets();
    if (onlyPack.isNotEmpty() && std::none_of (bank.begin(), bank.end(), [&] (const FactoryPreset& p) { return listedPack (p.patch) == onlyPack; }))
    {
        std::cerr << "no sound is in a pack called " << onlyPack << std::endl;
        return 1;
    }

    // A folder that holds presets the bank does not name is somebody's own (or the bank has
    // renamed a sound): it is written over only when --replace says so. Looked at before anything
    // is written (the lock beside the folder included), and again once a stopped run is put right.
    std::set<juce::String> named;
    for (const auto& preset : bank)
        named.insert (presetFileName (preset.patch));
    const auto refusedFolder = [&]
    {
        if (replace || ! target.isDirectory())
            return false;
        juce::StringArray strangers;
        for (const auto& f : target.findChildFiles (juce::File::findFiles, false, "*" + PresetManager::fileExtension()))
            if (named.count (f.getFileName()) == 0)
                strangers.add (f.getFileName());
        if (strangers.isEmpty())
            return false;
        strangers.sort (true);
        std::cerr << target.getFullPathName() << " holds " << strangers.size() << " preset(s) the factory bank does not name ("
                  << strangers.joinIntoString (", ").substring (0, 200) << "). Add --replace to write the bank over all of them." << std::endl;
        return true;
    };
    if (refusedFolder())
        return 1;

    // One run at a time for this folder; then the run a record beside it describes, if one was
    // stopped part-way, is undone or finished, from the paths it names alone.
    const BankLock lock (target);
    if (! lock.held)
    {
        std::cerr << "another presets run is writing " << target.getFullPathName() << "; nothing was changed" << std::endl;
        return 1;
    }
    {
        juce::StringArray done;
        juce::String problem;
        if (! recoverBank (target, bankFile, done, problem))
        {
            std::cerr << "An earlier run was stopped part-way, and " << problem << std::endl;
            return 1;
        }
        if (! done.isEmpty())
            std::cout << "An earlier run was stopped part-way: " << done.joinIntoString (", ") << "." << std::endl;
        if (const auto others = bankLookalikes (target, bankFile); ! others.isEmpty())
            std::cout << "Left alone (no run of this tool's says they are its own): " << others.joinIntoString (", ") << "." << std::endl;
    }
    if (refusedFolder())
        return 1;

    // The bank is built beside the folder and swapped in only when every sound has succeeded: a
    // failure half-way leaves the folder as it was, and nothing in it is deleted before then. What
    // this run builds and moves is written down before it makes any of it (BankTransaction), and
    // what it leaves on the way out is its own, by those exact names.
    BankTransaction transaction = BankTransaction::begin (target, bankFile);
    if (! target.getParentDirectory().createDirectory() || ! transaction.save())
    {
        std::cerr << "could not write " << transaction.record().getFullPathName() << std::endl;
        return 1;
    }
    struct Cleanup
    {
        const BankTransaction& t;
        bool committed = false;
        ~Cleanup()
        {
            if (committed || t.committing)      // (in place, or not all put back: the record stays for the next run)
                return;
            t.staging.deleteRecursively();
            t.stagingBank.deleteFile();
            t.forget();
        }
    } cleanup { transaction };
    const juce::File folder = transaction.staging;
    if (! folder.createDirectory())
    {
        std::cerr << "could not create " << folder.getFullPathName() << std::endl;
        return 1;
    }

    // ---- each sound's master volume: measured, or (with --pack) kept from its file
    struct Level
    {
        bool measured = false;
        float master = 0.0f, wanted = 0.0f;
        Audition a;
        juce::String error;
    };
    std::vector<Level> levels (bank.size());
    std::vector<size_t> toMeasure;
    for (size_t i = 0; i < bank.size(); ++i)
    {
        if (onlyPack.isNotEmpty() && listedPack (bank[i].patch) != onlyPack)
        {
            juce::var was;
            Patch patch;
            cno::ParamValues values;
            juce::String error;
            const juce::File file = target.getChildFile (presetFileName (bank[i].patch));
            if (parseJsonFile (file, was, kMaxPresetBytes).wasOk() && Patch::fromVar (was, patch, values.v, error))
            {
                // Read back through the parameter's 0..1 range, 4.3 comes out as 4.3000045. Levels
                // are written in tenths of a dB, so rounding to that gives back what the file holds.
                levels[i].master = std::round (values[cno::pid::MasterVolume] * 10.0f) / 10.0f;
                continue;
            }
        }
        toMeasure.push_back (i);
    }

    // Bring every sound to about the same level with its master volume. The master gain is the
    // last thing before the limiter, so one measurement at 0 dB with the limiter off tells exactly
    // how much gain the sound needs: enough to reach the loudness target, but never so much that
    // its peaks pass the peak target. One player per thread, each made here and used by its
    // thread alone.
    {
        const float targetLoud = juce::Decibels::decibelsToGain (kTargetLoudness);
        const float targetPeak = juce::Decibels::decibelsToGain (kTargetPeak);
        std::vector<std::unique_ptr<Host>> hosts;
        for (int j = 0; j < juce::jmin (jobs, (int) toMeasure.size()); ++j)
            hosts.push_back (std::make_unique<Host>());
        std::atomic<size_t> next { 0 };
        std::vector<std::thread> workers;
        for (auto& h : hosts)
            workers.emplace_back ([&, host = h.get()]
            {
                for (size_t k = next++; k < toMeasure.size(); k = next++)
                {
                    const auto& preset = bank[toMeasure[k]];
                    auto& level = levels[toMeasure[k]];
                    level.measured = true;
                    level.error = host->proc.applyState (preset.patch.toVar (preset.values.v), true);
                    if (level.error.isNotEmpty())
                        continue;
                    host->proc.setValue (cno::pid::MasterVolume, 0.0f);
                    host->proc.setValue (cno::pid::LimiterOn, 0.0f);
                    level.a = audition (*host, preset.patch.category, 0.0, preset.playedAsChord);
                    if (! level.a.finite || level.a.loud < 1.0e-4f)
                    {
                        level.error = level.a.finite ? "silent" : "not finite";
                        continue;
                    }
                    level.wanted = juce::Decibels::gainToDecibels (juce::jmin (targetLoud / level.a.loud, targetPeak / level.a.peak));
                    level.master = std::round (juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, level.wanted) * 10.0f) / 10.0f;
                }
            });
        for (auto& w : workers)
            w.join();
    }

    // ---- the files, and the bank
    std::vector<std::pair<FactoryBank::Entry, juce::var>> packed;
    packed.reserve (bank.size());
    for (size_t i = 0; i < bank.size(); ++i)
    {
        const auto& preset = bank[i];
        const auto& level = levels[i];
        if (level.error.isNotEmpty())
        {
            std::cerr << preset.patch.name << ": " << level.error << std::endl;
            return 1;
        }

        cno::ParamValues values = preset.values;
        values[cno::pid::MasterVolume] = level.master;
        const juce::var data = preset.patch.toVar (values.v);

        const juce::String fileName = presetFileName (preset.patch);
        if (! folder.getChildFile (fileName).replaceWithText (juce::JSON::toString (data, false)))
        {
            std::cerr << "could not write " << fileName << std::endl;
            return 1;
        }

        FactoryBank::Entry entry;
        entry.name = preset.patch.name;
        entry.category = preset.patch.category;
        entry.pack = listedPack (preset.patch);
        entry.author = preset.patch.author;
        entry.notes = preset.patch.notes;
        entry.tags = preset.patch.tags;
        entry.shape = oscShape (preset.patch, values.v, FactoryBank::kShapePoints);
        packed.emplace_back (std::move (entry), data);

        if (! level.measured)
            continue;
        std::cout << juce::String (preset.patch.category).paddedRight (' ', 10) << juce::String (preset.patch.name).paddedRight (' ', 26)
                  << " master " << juce::String (level.master, 1).paddedLeft (' ', 6)
                  << (level.wanted > level.master + 0.05f ? " (wanted " + juce::String (level.wanted, 1) + ")" : juce::String()).paddedRight (' ', 15)
                  << " loud " << juce::String (juce::Decibels::gainToDecibels (level.a.loud) + level.master, 1).paddedLeft (' ', 6)
                  << "  peak " << juce::String (juce::Decibels::gainToDecibels (level.a.peak) + level.master, 1).paddedLeft (' ', 6)
                  << "  cpu " << juce::String (level.a.load * 100.0, 1).paddedLeft (' ', 5) << "%" << std::endl;
    }

    const juce::MemoryBlock bankBytes = FactoryBank::write (packed);
    // Written beside its place, and moved there once the new presets folder is in place.
    if (! bankFile.getParentDirectory().createDirectory())
    {
        std::cerr << "could not create " << bankFile.getParentDirectory().getFullPathName() << std::endl;
        return 1;
    }
    if (! transaction.stagingBank.replaceWithData (bankBytes.getData(), bankBytes.getSize()))
    {
        std::cerr << "could not write the bank" << std::endl;
        return 1;
    }

    // Whatever else the folder holds goes with the new bank, and then the new folder and bank take
    // the old ones' places by being renamed (commitBank): the two hold the old bank or the new one,
    // never part of each, and neither old one is deleted until both new ones are in place.
    if (target.isDirectory())
        for (const auto& other : target.findChildFiles (juce::File::findFilesAndDirectories, false, "*"))
            if (! (other.existsAsFile() && other.hasFileExtension (PresetManager::fileExtension())))
            {
                const juce::File copy = folder.getChildFile (other.getFileName());
                if (! (other.isDirectory() ? other.copyDirectoryTo (copy) : other.copyFileTo (copy)))
                {
                    std::cerr << "could not keep " << other.getFullPathName() << " with the new bank" << std::endl;
                    return 1;
                }
            }
    juce::String problem;
    if (! commitBank (transaction, renameOnly, problem))
    {
        std::cerr << problem << std::endl;
        return 1;
    }
    cleanup.committed = true;

    std::cout << bank.size() << " presets written to " << target.getFullPathName() << " (" << toMeasure.size() << " levelled), and the bank to "
              << bankFile.getFullPathName() << " (" << juce::String ((double) bankBytes.getSize() / 1024.0, 1) << " KB)" << std::endl;
    return 0;
}

// The compressed bank the plug-in carries against the review files in Assets/Presets, which the
// same `presets` run writes: the same sounds, setting for setting, and an index that says what
// each sound says (its text, tags and pack, and a picture of its wave as oscShape draws it).
int bankFileMatchesReviewFiles (Host& host, const std::function<void (const juce::String&)>& fail)
{
    const juce::File folder = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Assets/Presets");
    const auto& list = host.proc.presets.presets();
    int compared = 0, factory = 0;
    for (const auto& info : list)
    {
        if (! info.factory)
            continue;
        ++factory;
        juce::String error;
        const juce::var inBank = host.proc.presets.load (info, error);
        Patch patch;
        cno::ParamValues values;
        if (error.isNotEmpty() || ! Patch::fromVar (inBank, patch, values.v, error))
        {
            fail (info.category + " / " + info.name + ": the bank's copy does not load (" + error + ")");
            continue;
        }

        juce::var inFile;
        const juce::File file = folder.getChildFile (presetFileName (patch));
        if (parseJsonFile (file, inFile, kMaxPresetBytes).failed())
            fail (info.category + " / " + info.name + ": no review file " + file.getFileName());
        else if (juce::JSON::toString (inFile, true) != juce::JSON::toString (inBank, true))
            fail (info.category + " / " + info.name + ": the bank and " + file.getFileName() + " differ");

        juce::StringArray differs;
        if (info.name != patch.name || info.category != patch.category)  differs.add ("name or category");
        if (info.author != patch.author)                                   differs.add ("author");
        if (info.notes != patch.notes)                                     differs.add ("notes");
        if (info.tags != patch.tags)                                       differs.add ("tags");
        if (info.pack != listedPack (patch))                               differs.add ("pack");
        const auto shape = oscShape (patch, values.v, FactoryBank::kShapePoints);
        bool sameShape = shape.size() == info.shape.size();
        for (size_t k = 0; sameShape && k < shape.size(); ++k)
            sameShape = std::abs (shape[k] - info.shape[k]) <= 0.51f / 127.0f;
        if (! sameShape)                                                   differs.add ("picture");
        if (! differs.isEmpty())
            fail (info.category + " / " + info.name + ": the index and the preset disagree on its " + differs.joinIntoString (", "));
        ++compared;
    }

    const int files = folder.getNumberOfChildFiles (juce::File::findFiles, "*" + PresetManager::fileExtension());
    if (files != factory)
        fail (juce::String (files) + " review files in Assets/Presets, and " + juce::String (factory) + " sounds in the bank");
    return compared;
}

// docs/preset-tags.md lists the tags of Tools/PresetTags.h, no more and no fewer.
void tagListMatchesDocs (const std::function<void (const juce::String&)>& fail)
{
    const juce::File doc = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("docs/preset-tags.md");
    std::set<juce::String> written, inCode;
    for (const auto& line : juce::StringArray::fromLines (doc.loadFileAsString()))
        if (line.startsWith ("- **"))
            for (const auto& part : juce::StringArray::fromTokens (line, "`", {}))
                if (! part.containsAnyOf (" *:,") && part.isNotEmpty())
                    written.insert (part);
    for (const auto& g : bank::tagGroups())
        for (const auto& t : g.tags)
            inCode.insert (t);
    for (const auto& t : inCode)
        if (written.count (t) == 0) fail ("the tag " + t + " is in Tools/PresetTags.h and not in docs/preset-tags.md");
    for (const auto& t : written)
        if (inCode.count (t) == 0) fail ("the tag " + t + " is in docs/preset-tags.md and not in Tools/PresetTags.h");
}

// Each of the factory rules for packs turns away the sound it is for, and lets a good one through.
void factoryRulesWork (const std::function<void (const juce::String&)>& fail)
{
    using namespace bank;
    namespace M = cno::ModSrc;
    struct Make
    {
        const char* name = "Test Lead";
        const char* category = "Lead";
        const char* notes = "A test sound. M1 opens the filter.";
        std::vector<const char*> tags { "warm", "wavetable" };
        bool velocity = true, wheel = true, macroMix = false, secondMixMacro = false;
    };
    const auto make = [] (const Make& m)
    {
        Sound s (m.category, m.name, m.notes);
        s.p.patch.pack = "Test";
        s.wave (A, "Basic Shapes").filter (0, cno::FilterType::LP12, 2000.0f)
         .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f));
        for (const char* t : m.tags) s.tags ({ t });
        if (m.velocity) s.mod (M::Velocity, cut (0), oct (1.0f));
        if (m.wheel)    s.mod (M::ModWheel, cut (0), oct (1.0f));
        if (m.macroMix) s.macro (1, "SPACE").mod (M::Macro2, cno::pid::ReverbMix, 0.3f);
        if (m.secondMixMacro) s.macro (2, "ECHO").mod (M::Macro3, cno::pid::DelayMix, 0.3f);
        return factoryRuleProblems (s.p.patch, s.p.values);
    };
    const auto expectCaught = [&] (const Make& m, const juce::String& what, const juce::String& phrase)
    {
        const auto problems = make (m);
        if (problems.joinIntoString ("; ").containsIgnoreCase (phrase))
            return;
        fail ("the factory rules let through " + what + (problems.isEmpty() ? juce::String() : " (they said: " + problems.joinIntoString ("; ") + ")"));
    };

    if (const auto problems = make ({}); ! problems.isEmpty())
        fail ("the factory rules turn away a sound that keeps them: " + problems.joinIntoString ("; "));
    { Make m; m.tags = { "warm" };                    expectCaught (m, "a sound with one tag", "fewer than two tags"); }
    { Make m; m.tags = { "warm", "fluffy" };          expectCaught (m, "a tag that is not in the list", "not in docs/preset-tags.md"); }
    { Make m; m.tags = { "warm", "granular" };        expectCaught (m, "a sound tagged granular that plays no grains", "tagged granular"); }
    { Make m; m.tags = { "warm", "aftertouch" };      expectCaught (m, "a sound tagged aftertouch with no aftertouch route", "tagged aftertouch"); }
    { Make m; m.tags = { "warm", "glide" };           expectCaught (m, "a sound tagged glide with no glide time", "tagged glide"); }
    { Make m; m.tags = { "warm", "mono" };            expectCaught (m, "a sound tagged mono that plays chords", "tagged mono"); }
    { Make m; m.velocity = false;                     expectCaught (m, "a lead that ignores velocity", "velocity"); }
    { Make m; m.wheel = false;                        expectCaught (m, "a lead with no mod wheel route", "mod wheel"); }
    { Make m; m.macroMix = true; m.notes = "Test. M1 opens the filter, M2 adds space.";
      m.secondMixMacro = true;                        expectCaught (m, "two macros that only turn effects up", "only set an effect"); }
    { Make m; m.macroMix = true;                      expectCaught (m, "a macro the notes do not mention", "M2"); }
    { Make m; m.name = "Moog Lead";                   expectCaught (m, "a maker's name", "moog"); }
    { Make m; m.notes = "A TB-303-style line. M1 opens the filter."; expectCaught (m, "a model's name in the notes", "303"); }
    { Make m; m.name = "Very Long Lead Name";         expectCaught (m, "a name of four words", "three words"); }
    { Make m; m.name = "Soft Mallets";                expectCaught (m, "a name with a word refused in names", "mallets"); }
    { Make m; m.notes = "Opens under your fingers. M1 opens the filter.";
      if (! make (m).isEmpty()) fail ("the factory rules refuse a word in the notes that is refused only in names"); }
    {
        Sound s ("Lead", "Test Lead", "A test sound. M1 opens the filter.");
        s.p.patch.pack = "Test";
        s.wave (A, "Basic Shapes").filter (0, cno::FilterType::LP12, 2000.0f).tags ({ "warm", "wavetable" })
         .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f)).mod (M::Velocity, cut (0), oct (1.0f)).mod (M::ModWheel, cut (0), oct (1.0f))
         .set (cno::pid::Oversample, 0.0f).set (cno::pid::LimiterOn, 0.0f);
        const auto problems = factoryRuleProblems (s.p.patch, s.p.values).joinIntoString ("; ");
        if (! problems.contains ("QUALITY 2x") || ! problems.contains ("limiter"))
            fail ("the factory rules let through a sound at QUALITY 1x with the limiter off (" + problems + ")");
    }
    { Make m; m.category = "FX"; m.velocity = false;
      if (make (m).joinIntoString ("; ").containsIgnoreCase ("velocity")) fail ("the factory rules ask an FX sound for velocity"); }
    { Make m; m.tags = { "warm", "microtonal" };      expectCaught (m, "a sound tagged microtonal that plays in twelve equal steps", "tagged microtonal"); }
    {
        // a sound that carries a tuning (docs/design-preset-tuning.md): one that plays, and one that cannot
        const auto tuned = [] (bool playable)
        {
            Sound s ("Lead", "Test Lead", "A test sound. M1 opens the filter.");
            s.p.patch.pack = "Test";
            s.wave (A, "Basic Shapes").filter (0, cno::FilterType::LP12, 2000.0f).tags ({ "warm", "microtonal" })
             .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f)).mod (M::Velocity, cut (0), oct (1.0f)).mod (M::ModWheel, cut (0), oct (1.0f));
            if (playable) s.tuning ("19 equal steps");
            else          s.p.patch.tuning = { "! nothing but a comment\n", "Broken", {}, {} };
            return factoryRuleProblems (s.p.patch, s.p.values).joinIntoString ("; ");
        };
        if (const auto problems = tuned (true); problems.isNotEmpty())
            fail ("the factory rules turn away a sound in 19 equal steps tagged microtonal (" + problems + ")");
        if (const auto problems = tuned (false); ! problems.contains ("cannot be played"))
            fail ("the factory rules let through a tuning that cannot be played (" + problems + ")");
    }

    // an effect played as a chord is levelled as one (playedAsChord), and only such a sound
    const auto chordRule = [] (const char* category, const char* notes, bool marked)
    {
        Sound s (category, "Test Sound", notes);
        if (marked) s.playedAsChord();
        return chordRuleProblem (s.p);
    };
    if (chordRule ("FX", "A chord that swells up. M1 opens the filter.", true).isNotEmpty()
        || chordRule ("Cinematic", "A rising whine. M1 opens the filter.", false).isNotEmpty())
        fail ("the chord rule turns away an effect that keeps it");
    if (chordRule ("FX", "A chord that swells up. M1 opens the filter.", false).isEmpty())
        fail ("the factory rules let through an effect whose notes call it a chord, levelled on one note");
    if (chordRule ("Cinematic", "A rising whine. M1 opens the filter.", true).isEmpty())
        fail ("the factory rules let through a sound levelled as a chord whose notes do not say to play one");
    if (chordRule ("Lead", "Play it in chords. M1 opens the filter.", true).isEmpty())
        fail ("the factory rules let a lead be levelled as a chord");
    {
        // A Core sound (no pack) keeps the pack-only rules out, but its tags are still checked.
        Sound s ("Pad", "Test Pad", "A test sound.");
        s.wave (A, "Basic Shapes").tags ({ "granular" });
        const auto problems = factoryRuleProblems (s.p.patch, s.p.values).joinIntoString ("; ");
        if (! problems.contains ("tagged granular"))
            fail ("the factory rules let through a Core sound tagged granular that plays no grains (" + problems + ")");
        if (problems.contains ("fewer than two tags") || problems.contains ("velocity"))
            fail ("the factory rules hold a Core sound to the pack rules (" + problems + ")");
    }
    {
        // glide is a slide of 60 ms or more; mono is the Mono or Legato voice mode
        Sound slides ("Bass", "Test Bass", "A test sound.");
        slides.wave (A, "Basic Shapes").mono (0.06f).tags ({ "glide", "mono" });
        if (const auto problems = factoryRuleProblems (slides.p.patch, slides.p.values); ! problems.isEmpty())
            fail ("the factory rules turn away a mono sound with a 60 ms glide tagged glide and mono (" + problems.joinIntoString ("; ") + ")");
        Sound smooths ("Bass", "Test Bass", "A test sound.");
        smooths.wave (A, "Basic Shapes").mono (0.03f).tags ({ "glide" });
        if (! factoryRuleProblems (smooths.p.patch, smooths.p.values).joinIntoString ("; ").contains ("tagged glide"))
            fail ("the factory rules let through a sound tagged glide with only a 30 ms glide");
    }
}

// The factory bank as Tools/Presets*.cpp describe it, built here with the bank's rules, against the
// .cnopreset files built into the plug-in: the same sounds by category and name, none missing and
// none extra, with the same settings, all but master volume (which `presets` sets by measuring each
// sound as it writes the files). Fails when the code was changed and the files not written again,
// when a file was edited by hand, and when a stray file was swept into the plug-in.
int bankMatchesFiles (const juce::StringArray&)
{
    const auto bank = buildFactoryPresets();             // (stops with status 3, naming the sound, if one breaks a rule)
    Host fromFile, fromCode;
    const auto& list = fromFile.proc.presets.presets();
    std::map<juce::String, int> files;
    int problems = 0, compared = 0, fileCount = 0;
    const auto fail = [&problems] (const juce::String& what) { ++problems; std::cout << "FAIL " << what << std::endl; };

    for (int i = 0; i < list.size(); ++i)
        if (const auto& info = list.getReference (i); info.factory)
        {
            ++fileCount;
            if (! files.emplace (info.category + " / " + info.name, i).second)
                fail (info.category + " / " + info.name + ": two files hold this sound");
        }
    if (fileCount != (int) bank.size())
        fail (juce::String (fileCount) + " preset files are built into the plug-in, and the code describes " + juce::String ((int) bank.size()) + " sounds");

    std::set<juce::String> inCode;
    for (const auto& preset : bank)
    {
        const juce::String key = preset.patch.category + " / " + preset.patch.name;
        inCode.insert (key);
        const auto found = files.find (key);
        if (found == files.end())
        {
            fail (key + ": in the code, and no file holds it");
            continue;
        }
        if (const auto error = fromFile.proc.loadPreset (found->second); error.isNotEmpty())
        {
            fail (key + ": its file could not be loaded (" + error + ")");
            continue;
        }
        if (const auto error = fromCode.proc.applyState (preset.patch.toVar (preset.values.v), true); error.isNotEmpty())
        {
            fail (key + ": the code's sound could not be loaded (" + error + ")");
            continue;
        }
        ++compared;

        juce::StringArray differs;
        const Patch inFile = fromFile.proc.patch(), described = fromCode.proc.patch();
        if (! inFile.sameAs (described))
            differs.add ("its routes, shapes, effect order, sources, macro names or text");
        for (int p = 0; p < cno::kNumParams; ++p)
        {
            const float a = fromFile.proc.value (p), b = fromCode.proc.value (p);
            if (p != cno::pid::MasterVolume && std::abs (a - b) > 1.0e-5f * juce::jmax (1.0f, std::abs (b)))
                differs.add (juce::String (cno::paramInfo (p).id) + " is " + juce::String (a) + " in the file and " + juce::String (b) + " in the code");
        }
        if (! differs.isEmpty())
        {
            if (differs.size() > 4)
                differs.set (4, "and " + juce::String (differs.size() - 4) + " more"), differs.removeRange (5, differs.size());
            fail (key + ": " + differs.joinIntoString ("; "));
        }
    }
    for (const auto& file : files)
        if (inCode.count (file.first) == 0)
            fail (file.first + ": a file with no sound in the code");
    std::cout << compared << " of " << (int) bank.size() << " sounds in the code compared with the bank built into the plug-in." << std::endl;

    const int reviewed = bankFileMatchesReviewFiles (fromFile, fail);
    std::cout << reviewed << " sounds in the bank compared with the review files in Assets/Presets and with the bank's index." << std::endl;
    tagListMatchesDocs (fail);
    factoryRulesWork (fail);

    std::cout << problems << " problems." << std::endl;
    if (problems > 0)
        std::cout << "After changing the bank's code, write the files again with: CnoidalTool presets Assets/Presets" << std::endl;
    return problems == 0 && compared > 0 ? 0 : 1;
}

// Whether this is a thread-sanitizer build (CNOIDAL_SANITIZE=thread).
constexpr bool threadSanitizer()
{
   #if defined (__SANITIZE_THREAD__)
    return true;
   #elif defined (__has_feature)
    #if __has_feature (thread_sanitizer)
     return true;
    #else
     return false;
    #endif
   #else
    return false;
   #endif
}

// Plays every factory preset as it ships and checks its level against the bank's targets.
int check (const juce::StringArray& args)
{
    const bool verbose = args.contains ("--verbose");
    const Shard shard (args);
    Host host;
    const auto& list = host.proc.presets.presets();
    int problems = 0, tested = 0, ordinal = 0, newSounds = 0;
    double worst = 0.0;
    juce::String worstName;
    float quietest = 100.0f, loudest = -100.0f;

    // A sound in a pack may take at most half as much again of a core as the heaviest sound of
    // the first bank, Granular Voices, played here in the same run (so on this machine). Time on
    // the wall clock also counts whatever else the machine does meanwhile: a busy CI runner, the
    // other tests under ctest -j, a move to a slower core. One take of Granular Voices at the
    // start, against sounds played minutes later, failed sounds that take at most a quarter more
    // than it. So a sound that seems over the limit, against the quickest take of Granular Voices
    // so far, is played four times more, turn about with Granular Voices, and judged against those
    // four takes of Granular Voices alone, by the quickest take of each: other work only ever adds
    // time, and a sound that really is that much heavier is so in every take. (On a busy Mac,
    // Granular Voices took from 3.4 % to 6.0 % of a core from one take to the next: one pair of
    // takes decides nothing.)
    // Not in a thread-sanitizer build: every sound takes more than a whole core there, and five
    // takes of Granular Voices in a row came to anything from 109 % to 173 % of one, a spread as
    // wide as the limit.
    constexpr const char* kHeaviest = "Granular Voices";
    constexpr double kMostAgain = 1.5;
    constexpr int kRounds = 4;                          // more takes of each, for a sound that seems over the limit
    const int heaviest = threadSanitizer() ? -1 : host.proc.presets.indexOf (kHeaviest, {});
    const auto loadOf = [&host, &list] (int index)      // one audition's share of a core (0: the preset did not load)
    {
        return host.proc.loadPreset (index).isEmpty() ? audition (host, list.getReference (index).category).load : 0.0;
    };
    const auto quicker = [] (double best, double take) { return take > 0.0 && (best <= 0.0 || take < best) ? take : best; };
    double heaviestLoad = 0.0;                          // its quickest take so far, of three to begin with
    for (int take = 0; take < 3 && heaviest >= 0; ++take)
        heaviestLoad = quicker (heaviestLoad, loadOf (heaviest));

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory || ! shard.takes (ordinal++))
            continue;
        const juce::String error = host.proc.loadPreset (i);
        if (error.isNotEmpty())
        {
            std::cout << "FAIL " << info.name << ": " << error << std::endl;
            ++problems;
            continue;
        }

        ++tested;
        const Audition a = audition (host, info.category, 0.0, playedAsChord (info.name));
        const float loud = juce::Decibels::gainToDecibels (a.loud), peak = juce::Decibels::gainToDecibels (a.peak);

        // how much more gain the preset could take before it reaches one of the two targets
        const float room = juce::jmin (kTargetLoudness - loud, kTargetPeak - peak);
        const bool bad = ! a.finite || a.loud < 1.0e-4f || room > 1.0f || room < -0.5f;
        if (bad) ++problems;
        double load = a.load;
        if (info.pack != "Core" && heaviestLoad > 0.0 && load > kMostAgain * heaviestLoad)
        {
            double beside = 0.0;                        // Granular Voices, played turn about with this sound
            for (int round = 0; round < kRounds; ++round)
            {
                beside = quicker (beside, loadOf (heaviest));
                load = quicker (load, loadOf (i));
            }
            heaviestLoad = quicker (heaviestLoad, beside);
            if (beside > 0.0 && load > kMostAgain * beside)
            {
                ++problems;
                std::cout << "FAIL " << info.category << " / " << info.name << ": takes " << juce::String (load * 100.0, 2) << " % of a core (its quickest of "
                          << kRounds + 1 << " takes), more than half again as much as " << kHeaviest << " played turn about with it ("
                          << juce::String (beside * 100.0, 2) << " %, its quickest of " << kRounds << ")" << std::endl;
            }
        }
        if (load > worst) { worst = load; worstName = info.name; }
        quietest = juce::jmin (quietest, -room);
        loudest = juce::jmax (loudest, -room);
        if (bad || (verbose && std::abs (room) > 0.25f))
            std::cout << (bad ? "FAIL " : "note ") << info.category << " / " << info.name << ": loudness " << loud << " dB, peak " << peak << " dB"
                      << (a.finite ? "" : ", not finite") << std::endl;

        // A sound made after docs/presets-500-plan.md is solid (it speaks, stops and holds within its
        // category's limits, M3 and M4 at zero) and polished (BankQuality.h); a miss of either fails.
        if (! quality::predatesPlan (info.name))
        {
            ++newSounds;
            const Patch patch = host.proc.patch();
            cno::ParamValues values;
            for (int p = 0; p < cno::kNumParams; ++p) values[p] = host.proc.value (p);
            const auto verdict = quality::judge (host, patch, values);
            for (const auto& miss : verdict.solid)
            {
                ++problems;
                std::cout << "FAIL " << info.category << " / " << info.name << " is not solid: " << miss << std::endl;
            }
            for (const auto& miss : verdict.polish)
            {
                problems += quality::kPolishFails ? 1 : 0;
                std::cout << (quality::kPolishFails ? "FAIL " : "note ") << info.category << " / " << info.name << " is not polished: " << miss << std::endl;
            }
        }
    }
    if (quality::prePlanNames().empty())
    {
        ++problems;
        std::cout << "FAIL " << quality::prePlanFile().getFullPathName() << " lists no sounds, so every sound counts as new: "
                  << "write it with CnoidalTool pre-plan --write" << std::endl;
    }

    if (threadSanitizer())
        std::cout << "The sounds' share of a core is not compared with " << kHeaviest << " in a thread-sanitizer build." << std::endl;
    std::cout << tested << " factory presets" << shard.text() << ", " << problems << " problems. Level against the target: " << quietest << " to " << loudest
              << " dB. Heaviest: " << worstName << " at " << worst * 100.0 << "% of one core. " << newSounds
              << " made after the plan, held to its solid and polished checks." << std::endl;
    return problems == 0 && tested > 0 ? 0 : 1;
}

// Renders every preset, plays a different one, then renders the first again: after a reset the
// two renders have to be the same sample for sample, whatever was played in between.
// A chord held for 1.2 s and 0.6 s of what follows, from a reset: the phrase `repeat` and
// `fingerprint` both play.
constexpr double kPhraseHeld = 1.2, kPhraseAfter = 0.6;

void playPhrase (Host& host, std::vector<float>& l, std::vector<float>& r)
{
    host.proc.reset();
    host.run (8);
    for (int n : { 48, 55, 60, 64 }) host.noteOn (n, 0.8f);
    host.run ((int) (kPhraseHeld * kRate / kBlock), &l, &r);
    for (int n : { 48, 55, 60, 64 }) host.noteOff (n);
    host.run ((int) (kPhraseAfter * kRate / kBlock), &l, &r);
}

int repeatable (const juce::StringArray& args)
{
    const Shard shard (args);
    Host host;
    const auto& list = host.proc.presets.presets();
    const juce::String only = option (args, "--preset");
    int problems = 0, tested = 0, ordinal = 0;

    auto render = [&host] (std::vector<float>& l, std::vector<float>& r) { playPhrase (host, l, r); };

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory || ! shard.takes (ordinal++) || (only.isNotEmpty() && info.name != only))
            continue;

        std::vector<float> l1, r1, l2, r2, scratchL, scratchR;
        if (host.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }
        render (l1, r1);

        if (host.proc.loadPreset ((i + 7) % list.size()).isNotEmpty()) { ++problems; continue; }
        for (int n : { 41, 53, 65 }) host.noteOn (n, 1.0f);
        host.run ((int) (0.4 * kRate / kBlock), &scratchL, &scratchR);          // left sounding on purpose

        if (host.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }
        render (l2, r2);

        float peak = 0.0f, worst = 0.0f;
        size_t where = 0;
        for (size_t k = 0; k < l1.size(); ++k)
        {
            peak = juce::jmax (peak, std::abs (l1[k]), std::abs (r1[k]));
            const float d = juce::jmax (std::abs (l1[k] - l2[k]), std::abs (r1[k] - r2[k]));
            if (d > worst) { worst = d; where = k; }
        }

        ++tested;
        if (worst > 1.0e-5f * juce::jmax (peak, 1.0e-3f))
        {
            ++problems;
            std::cout << "FAIL " << info.category << " / " << info.name << ": differs by " << juce::Decibels::gainToDecibels (worst / juce::jmax (peak, 1.0e-6f))
                      << " dB of its peak, first at " << juce::String ((double) where / kRate, 3) << " s" << std::endl;
        }
    }

    std::cout << tested << " presets rendered twice" << shard.text() << ", " << problems << " not repeatable." << std::endl;
    return problems == 0 && tested > 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// A fingerprint of how every factory preset sounds: its level and peak, how fast it speaks, how
// much is left 0.6 s after the keys come up, where its energy sits in eight bands, how it sits
// between the speakers (so swapped or collapsed channels show), and the frequency of its strongest
// partial to a cent or so (so a detune too small to move a band shows).
// `fingerprint` compares the bank as it plays now with the file kept in Tests/reference, so that
// a change to the engine which alters existing sounds cannot pass unnoticed. `fingerprint --write`
// records the bank afresh: for a change that is meant to be heard, or after the presets
// themselves have changed. Say which sounds moved, and why, in the changelog.
struct Fingerprint
{
    static constexpr int kBands = 8;
    double level = -120.0, peak = -120.0;       // dB: rms while the keys are down, highest sample of the whole phrase
    double speak = 0.0;                          // ms until it first reaches half of its peak
    double tail = -120.0;                        // dB: the last 0.1 s against the level
    double band[kBands] {};                      // dB against the whole: below 100 Hz, then octaves, then above 6.4 kHz
    double balance = 0.0;                        // dB: the left channel against the right, while the keys are down
    double side = -80.0;                         // dB: what differs between the channels against what they share
    double partial = 0.0;                        // Hz: the strongest partial, in the same stretch as the bands
    double lead = 0.0;                           // dB: how far it stands above the next strongest (half a semitone away or more)
};

Fingerprint fingerprintOf (const std::vector<float>& l, const std::vector<float>& r)
{
    const auto db = [] (double power) { return 10.0 * std::log10 (juce::jmax (power, 1.0e-12)); };
    Fingerprint f;
    const size_t total = l.size();
    const size_t held = juce::jmin (total, (size_t) ((int) (kPhraseHeld * kRate / kBlock) * kBlock));
    if (held == 0)
        return f;

    double sum = 0.0, peak = 0.0, heldPeak = 0.0, left = 0.0, right = 0.0, mid = 0.0, side = 0.0;
    for (size_t i = 0; i < total; ++i)
    {
        const double a = juce::jmax (std::abs ((double) l[i]), std::abs ((double) r[i]));
        peak = juce::jmax (peak, a);
        if (i < held)
        {
            heldPeak = juce::jmax (heldPeak, a);
            sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
            left += (double) l[i] * l[i];
            right += (double) r[i] * r[i];
            mid += 0.25 * ((double) l[i] + r[i]) * ((double) l[i] + r[i]);
            side += 0.25 * ((double) l[i] - r[i]) * ((double) l[i] - r[i]);
        }
    }
    const double level = sum / (double) held;
    f.level = db (level);
    f.peak = db (peak * peak);
    f.balance = juce::jlimit (-80.0, 80.0, db (left) - db (right));
    f.side = juce::jmax (-80.0, db (side) - db (mid));

    for (size_t i = 0; i < held; ++i)
        if (juce::jmax (std::abs ((double) l[i]), std::abs ((double) r[i])) >= 0.5 * heldPeak)
        {
            f.speak = 1000.0 * (double) i / kRate;
            break;
        }

    const size_t last = juce::jmin (total, (size_t) (0.1 * kRate));
    double tail = 0.0;
    for (size_t i = total - last; i < total; ++i)
        tail += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
    f.tail = juce::jmax (-80.0, db (tail / (double) juce::jmax ((size_t) 1, last)) - f.level);

    // where the energy sits: 32768 samples from 0.2 s in, both channels
    constexpr int order = 15, size = 1 << order;
    const size_t from = (size_t) (0.2 * kRate);
    double bands[Fingerprint::kBands] {}, all = 0.0;
    std::vector<double> spectrum ((size_t) size / 2, 0.0);             // both channels' power, for the strongest partial
    if (from + (size_t) size <= held)
    {
        std::vector<std::complex<float>> buffer ((size_t) size);
        for (const auto* channel : { &l, &r })
        {
            for (int i = 0; i < size; ++i)
            {
                const float window = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size);
                buffer[(size_t) i] = { (*channel)[from + (size_t) i] * window, 0.0f };
            }
            cno::fft (buffer.data(), size, false);
            for (int k = 1; k < size / 2; ++k)
            {
                const double hz = (double) k * kRate / (double) size;
                const int band = hz < 100.0 ? 0 : juce::jmin (Fingerprint::kBands - 1, 1 + (int) std::floor (std::log2 (hz / 100.0)));
                const double power = std::norm (buffer[(size_t) k]);
                bands[band] += power;
                all += power;
                spectrum[(size_t) k] += power;
            }
        }
    }
    for (int b = 0; b < Fingerprint::kBands; ++b)
        f.band[b] = all > 0.0 ? juce::jmax (-80.0, db (bands[b] / all)) : -80.0;

    // The strongest partial between 20 Hz and 16 kHz, placed between the bins by the curve through
    // the three around it (on the logarithm of the power, which fits the window's peak closely),
    // and how far it stands above the strongest peak at least half a semitone away.
    const int lowest = juce::jmax (2, (int) (20.0 * size / kRate)), highest = juce::jmin (size / 2 - 2, (int) (16000.0 * size / kRate));
    int best = 0;
    for (int k = lowest; k <= highest; ++k)
        if (spectrum[(size_t) k] > spectrum[(size_t) k - 1] && spectrum[(size_t) k] >= spectrum[(size_t) k + 1]
             && (best == 0 || spectrum[(size_t) k] > spectrum[(size_t) best]))
            best = k;
    if (best > 0 && spectrum[(size_t) best] > 0.0)
    {
        const double a = std::log (spectrum[(size_t) best - 1] + 1.0e-30), b = std::log (spectrum[(size_t) best] + 1.0e-30),
                     c = std::log (spectrum[(size_t) best + 1] + 1.0e-30);
        const double shift = std::abs (a - 2.0 * b + c) > 1.0e-12 ? juce::jlimit (-0.5, 0.5, 0.5 * (a - c) / (a - 2.0 * b + c)) : 0.0;
        f.partial = ((double) best + shift) * kRate / (double) size;
        double next = 0.0;
        for (int k = lowest; k <= highest; ++k)
            if (spectrum[(size_t) k] > spectrum[(size_t) k - 1] && spectrum[(size_t) k] >= spectrum[(size_t) k + 1]
                 && std::abs (1200.0 * std::log2 ((double) k / (double) best)) >= 50.0)
                next = juce::jmax (next, spectrum[(size_t) k]);
        f.lead = juce::jmin (80.0, db (spectrum[(size_t) best]) - db (next));
    }
    return f;
}

juce::var fingerprintToVar (const Fingerprint& f)
{
    const auto rounded = [] (double v) { return std::round (v * 100.0) / 100.0; };
    juce::var v (new juce::DynamicObject());
    auto* o = v.getDynamicObject();
    o->setProperty ("level", rounded (f.level));
    o->setProperty ("peak", rounded (f.peak));
    o->setProperty ("speak", rounded (f.speak));
    o->setProperty ("tail", rounded (f.tail));
    juce::Array<juce::var> bands;
    for (double b : f.band) bands.add (rounded (b));
    o->setProperty ("bands", bands);
    o->setProperty ("balance", rounded (f.balance));
    o->setProperty ("side", rounded (f.side));
    o->setProperty ("partial", std::round (f.partial * 1000.0) / 1000.0);
    o->setProperty ("lead", rounded (f.lead));
    return v;
}

// The file's layout: every number with two decimals at most.
juce::JSON::FormatOptions fingerprintFormat()
{
    return juce::JSON::FormatOptions().withSpacing (juce::JSON::Spacing::multiLine).withMaxDecimalPlaces (2);
}

const char* const kFingerprintBands[Fingerprint::kBands] = { "below 100 Hz", "100-200 Hz", "200-400 Hz", "400-800 Hz", "0.8-1.6 kHz", "1.6-3.2 kHz",
                                                             "3.2-6.4 kHz", "above 6.4 kHz" };

// What `fingerprint --write` changes in an entry it writes over: every figure whose number in the
// file becomes another, however little, and no other. Both sides are taken as the file holds
// them. (Compared with the figure as measured, a partial under 175 Hz that had not moved was
// listed on every run, because the file keeps it to a hundredth of a hertz; and a figure whose
// last digit did change was not, because half a hundredth was under what counted as a change.)
juce::String fingerprintRewrites (const juce::var& then, const Fingerprint& now)
{
    const juce::var is = juce::JSON::parse (juce::JSON::toString (fingerprintToVar (now), fingerprintFormat()));
    juce::StringArray differs;
    const auto compare = [&differs] (const juce::String& what, const juce::var& was, const juce::var& becomes, const char* unit)
    {
        // (a figure the file does not have yet is not a change in the sound)
        if (! was.isVoid() && std::abs ((double) was - (double) becomes) > 0.001)
            differs.add (what + " " + juce::String ((double) was, 2) + " -> " + juce::String ((double) becomes, 2) + " " + unit);
    };
    compare ("level", then["level"], is["level"], "dB");
    compare ("peak", then["peak"], is["peak"], "dB");
    compare ("speaks after", then["speak"], is["speak"], "ms");
    compare ("tail", then["tail"], is["tail"], "dB");
    const auto* was = then["bands"].getArray();
    const auto* becomes = is["bands"].getArray();
    for (int b = 0; b < Fingerprint::kBands && was != nullptr && becomes != nullptr && b < was->size() && b < becomes->size(); ++b)
        compare (kFingerprintBands[b], was->getReference (b), becomes->getReference (b), "dB");
    compare ("left against right", then["balance"], is["balance"], "dB");
    compare ("side against middle", then["side"], is["side"], "dB");
    compare ("strongest partial", then["partial"], is["partial"], "Hz");
    compare ("its lead", then["lead"], is["lead"], "dB");
    return differs.joinIntoString ("; ");
}

// What differs between a sound as recorded and as it plays now, beyond what the test allows, or nothing.
juce::String fingerprintDifference (const juce::var& then, const Fingerprint& now)
{
    juce::StringArray differs;
    const auto compare = [&] (const juce::String& what, double was, double is, double allowed, const juce::String& unit)
    {
        if (std::abs (was - is) > allowed)
            differs.add (what + " " + juce::String (was, 2) + " -> " + juce::String (is, 2) + " " + unit);
    };

    const double level = then.getProperty ("level", -120.0), speak = then.getProperty ("speak", 0.0), tail = then.getProperty ("tail", -80.0);
    compare ("level", level, now.level, 0.5, "dB");
    compare ("peak", then.getProperty ("peak", -120.0), now.peak, 1.0, "dB");
    compare ("speaks after", speak, now.speak, juce::jmax (5.0, 0.15 * speak), "ms");
    if (tail > -60.0 || now.tail > -60.0)
        compare ("tail", tail, now.tail, 3.0, "dB");

    const auto* bands = then.getProperty ("bands", juce::var()).getArray();
    for (int b = 0; b < Fingerprint::kBands; ++b)
    {
        const double was = bands != nullptr && b < bands->size() ? (double) bands->getReference (b) : -80.0;
        const double loudest = juce::jmax (was, now.band[b]);
        if (loudest > -60.0)                                             // a band with next to nothing in it says nothing
            compare (kFingerprintBands[b], was, now.band[b], loudest > -40.0 ? 1.0 : 3.0, "dB");
    }

    // (figures a file recorded before they were measured does not have are not compared)
    if (then.hasProperty ("balance"))
        compare ("left against right", then["balance"], now.balance, 0.5, "dB");
    if (then.hasProperty ("side") && ((double) then["side"] > -40.0 || now.side > -40.0))
        compare ("side against middle", then["side"], now.side, 1.5, "dB");
    if (then.hasProperty ("partial"))
    {
        // a partial that clearly stands out, in both: how far it has moved, in cents (one that only
        // just leads may give way to another at the slightest change, which says nothing)
        const double was = then["partial"], lead = then.getProperty ("lead", 0.0);
        if (was > 0.0 && now.partial > 0.0 && lead >= 1.0 && now.lead >= 1.0)
        {
            const double cents = 1200.0 * std::log2 (now.partial / was);
            if (std::abs (cents) > 3.0)
                differs.add ("strongest partial " + juce::String (was, 2) + " -> " + juce::String (now.partial, 2) + " Hz ("
                             + (cents > 0.0 ? "+" : "") + juce::String (cents, 1) + " cents)");
        }
    }
    return differs.joinIntoString ("; ");
}

void playDemo (Host& host, const juce::String& category, std::vector<float>& l, std::vector<float>& r, double held = 0.0, bool glides = false);

// Whether a sound slides from note to note (a mono voice with a glide time), so that its demo
// plays notes that overlap: played apart, as the demo plays other sounds, they never slide.
bool demoGlides (const assist::Sound& sound)
{
    return sound.values[cno::pid::VoiceMode] > 0.5f && sound.values[cno::pid::GlideTime] > 0.02f;
}

// ---------------------------------------------------------------------------------------------
// fx-audition <folder>: each effect that came with the rack, on a pad, a pluck, a bass and a drum
// loop (rendered dry, their own effects off), with measurements and a page to listen from.
namespace fxaudition
{
    namespace pid = cno::pid;
}
namespace fxaudition
{
    struct Source { const char* name; const char* preset; const char* category; float held; };
    const Source kSources[] = { { "pad", "Warm Analog", "Pad", 48.0f }, { "pluck", "Classic Pluck", "Pluck", 60.0f },
                                { "bass", "Acid Line", "Bass", 36.0f }, { "drums", nullptr, "Drums", -1.0f } };

    struct Demo { int fx; std::vector<std::pair<int, float>> set; const char* settings; };

    std::vector<Demo> demos()
    {
        return {
            { cno::Fx::Stereo,    { { pid::StereoWidth, 1.8f }, { pid::StereoMono, 150.0f } }, "width 180 %, mono below 150 Hz" },
            { cno::Fx::Tremolo,   { { pid::TremDepth, 0.7f }, { pid::TremStereo, 0.5f } }, "1/8, depth 70 %, stereo 50 %" },
            { cno::Fx::Rotary,    { { pid::RotSpeed, 1.0f } }, "fast, the rest as set" },
            { cno::Fx::Tape,      { { pid::TapeWow, 0.5f }, { pid::TapeFlutter, 0.3f }, { pid::TapeSat, 0.5f }, { pid::TapeHiss, 0.3f }, { pid::TapeAge, 0.4f } },
                                  "wow 50 %, flutter 30 %, saturation 50 %, hiss 30 %, age 40 %" },
            { cno::Fx::Lofi,      {}, "as set: 12 kHz, 10 bits, jitter 10 %, crackle 20 %" },
            { cno::Fx::Transient, { { pid::TransAttack, 0.6f }, { pid::TransSustain, -0.4f } }, "attack +60 %, sustain -40 %" },
            { cno::Fx::Shifter,   { { pid::ShiftFreq, 90.0f }, { pid::ShiftFb, 0.3f }, { pid::ShiftStereo, 0.5f } }, "shift 90 Hz, feedback 30 %, stereo 50 %, mix 50 %" },
            { cno::Fx::Pitch,     {}, "as set: +12 semitones, grain 60 ms, mix 50 %" },
            { cno::Fx::Vowel,     { { pid::VowelDepth, 0.6f }, { pid::VowelRate, 0.3f } }, "from A, motion 0.3 Hz, depth 60 %" },
            { cno::Fx::Grains,    {}, "as set: 250 ms back, 80 ms grains, 12 a second, spray 30 %, feedback 30 %, mix 40 %" },
            { cno::Fx::Stutter,   { { pid::StutChance, 0.7f } }, "1/16 slices, 4 repeats, chance 70 %" },
            { cno::Fx::Resonator, {}, "as set: follows the keys, octaves, 1.5 s, mix 50 %" },
            { cno::Fx::Spectral,  { { pid::SpecBlur, 0.7f }, { pid::SpecTilt, 0.3f } }, "blur 70 %, tilt +30 %, mix 50 %" } };
    }

    // A dry source: the preset with its effects off, or a two-bar beat at 120 bpm.
    void renderSource (const Source& src, std::vector<float>& l, std::vector<float>& r)
    {
        const auto dryHost = [] (Host& host, const char* preset)
        {
            host.load (juce::String (preset));
            for (int fx = 0; fx < cno::Fx::Count; ++fx) host.setParam (cno::fxOnParam (fx), 0.0f);
        };
        if (src.preset != nullptr)
        {
            Host host;
            dryHost (host, src.preset);
            playDemo (host, src.category, l, r);
            return;
        }
        // kick, snare, hats; each part rendered on its own and summed
        struct Part { const char* preset; int note; std::vector<double> beats; };
        const Part parts[] = { { "Kick Punch", 36, { 0, 1.5, 2, 4, 5.5, 6 } }, { "Snare Tight", 48, { 1, 3, 5, 7 } },
                               { "Hat Closed", 60, { 0, .5, 1, 1.5, 2, 2.5, 3, 3.5, 4, 4.5, 5, 5.5, 6, 6.5, 7, 7.5 } } };
        const int blocks = (int) (6.0 * kRate / kBlock);
        l.assign ((size_t) (blocks * kBlock), 0.0f);
        r.assign (l.size(), 0.0f);
        for (const auto& part : parts)
        {
            Host host;
            dryHost (host, part.preset);
            host.proc.reset();
            host.run (8);
            std::vector<float> pl, pr;
            for (int b = 0; b < blocks; ++b)
            {
                for (double beat : part.beats)
                {
                    const int at = (int) std::lround (beat * 0.5 * kRate / kBlock);
                    if (at == b) host.noteOn (part.note, 0.8f);
                    if (at + 8 == b) host.noteOff (part.note);
                }
                host.run (1, &pl, &pr);
            }
            for (size_t i = 0; i < l.size(); ++i) { l[i] += pl[i] * 0.7f; r[i] += pr[i] * 0.7f; }
        }
    }

    struct Numbers { double rmsDb = 0, changeDb = 0, centroidDry = 0, centroidWet = 0, widthDry = 0, widthWet = 0, peak = 0; bool finite = true; };

    double centroid (const std::vector<float>& l, const std::vector<float>& r)
    {
        constexpr int N = 4096;
        std::vector<std::complex<float>> buf (N);
        double num = 0, den = 0;
        for (size_t start = 0; start + N <= l.size(); start += N / 2)
        {
            for (int k = 0; k < N; ++k)
            {
                const float w = 0.5f - 0.5f * std::cos (cno::kTwoPiF * (float) k / (float) N);
                buf[(size_t) k] = { 0.5f * (l[start + (size_t) k] + r[start + (size_t) k]) * w, 0.0f };
            }
            cno::fft (buf.data(), N, false);
            for (int k = 1; k < N / 2; ++k)
            {
                const double m = std::abs (buf[(size_t) k]);
                num += m * k * kRate / N; den += m;
            }
        }
        return den > 0 ? num / den : 0.0;
    }

    double width (const std::vector<float>& l, const std::vector<float>& r)
    {
        double m = 0, s = 0;
        for (size_t i = 0; i < l.size(); ++i) { m += (l[i] + r[i]) * (l[i] + r[i]); s += (l[i] - r[i]) * (l[i] - r[i]); }
        return m > 0 ? std::sqrt (s / m) : 0.0;
    }

    Numbers compare (const std::vector<float>& dl, const std::vector<float>& dr, const std::vector<float>& wl, const std::vector<float>& wr)
    {
        Numbers n;
        double ed = 0, ew = 0, diff = 0;
        for (size_t i = 0; i < dl.size(); ++i)
        {
            n.finite = n.finite && std::isfinite (wl[i]) && std::isfinite (wr[i]);
            ed += dl[i] * dl[i] + dr[i] * dr[i];
            ew += wl[i] * wl[i] + wr[i] * wr[i];
            diff += (wl[i] - dl[i]) * (wl[i] - dl[i]) + (wr[i] - dr[i]) * (wr[i] - dr[i]);
            n.peak = std::max ({ n.peak, (double) std::abs (wl[i]), (double) std::abs (wr[i]) });
        }
        n.rmsDb = 10.0 * std::log10 ((ew + 1e-20) / (ed + 1e-20));
        n.changeDb = 10.0 * std::log10 ((diff + 1e-20) / (ed + 1e-20));
        n.centroidDry = centroid (dl, dr); n.centroidWet = centroid (wl, wr);
        n.widthDry = width (dl, dr); n.widthWet = width (wl, wr);
        return n;
    }
}

// fx-cpu: the share of one core each effect takes alone (all its switches on, the rest as set), at
// 48 and 192 kHz, and a full rack of the eight heaviest.
int fxCpu (const juce::StringArray&)
{
    double cost[cno::Fx::Count] {};
    const auto measureRack = [] (const cno::FxRack& rack, double rate)
    {
        auto chain = std::make_unique<cno::FxChain>();
        chain->prepare (rate);
        cno::ParamValues values;
        for (int fx = 0; fx < cno::Fx::Count; ++fx) values[cno::fxOnParam (fx)] = 1.0f;
        values[cno::pid::GrainDensity] = 60.0f;                     // (the most grains)
        const int seconds = 4, total = (int) rate * seconds;
        std::vector<float> l (256), r (256);
        cno::Rng rng (3);
        cno::FxContext context;
        context.playing = true;
        double busy = 0.0;
        for (int pos = 0; pos < total; pos += 256)
        {
            for (int i = 0; i < 256; ++i) { l[(size_t) i] = 0.3f * rng.bi(); r[(size_t) i] = 0.3f * rng.bi(); }
            const auto start = juce::Time::getHighResolutionTicks();
            for (int at = 0; at < 256; at += cno::kControlBlock)
            {
                context.ppq = (double) (pos + at) * 2.0 / rate;
                chain->process (l.data() + at, r.data() + at, cno::kControlBlock, values.v, rack, context, cno::kControlBlock);
            }
            busy += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
        }
        return 100.0 * busy / seconds;
    };
    for (double rate : { 48000.0, 192000.0 })
    {
        std::cout << "at " << rate / 1000.0 << " kHz:" << std::endl;
        for (int fx = 0; fx < cno::Fx::Count; ++fx)
        {
            cno::FxRack one = cno::FxRack::empty();
            one.slot[one.count++] = (uint8_t) fx;
            cost[fx] = measureRack (one, rate);
            std::cout << "  " << juce::String (cno::fxName (fx)).paddedRight (' ', 12) << juce::String (cost[fx], 2) << " %" << std::endl;
        }
        int order[cno::Fx::Count];
        for (int fx = 0; fx < cno::Fx::Count; ++fx) order[fx] = fx;
        std::sort (order, order + cno::Fx::Count, [&] (int a, int b) { return cost[a] > cost[b]; });
        cno::FxRack heavy = cno::FxRack::empty();
        juce::String names;
        for (int i = 0; i < cno::kRackSlots; ++i) { heavy.slot[heavy.count++] = (uint8_t) order[i]; names << cno::fxName (order[i]) << " "; }
        std::cout << "  the eight heaviest together (" << names.trim() << "): " << juce::String (measureRack (heavy, rate), 2) << " %" << std::endl;
    }
    return 0;
}

int fxAudition (const juce::StringArray& args)
{
    using namespace fxaudition;
    if (args.size() < 2) return 2;
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    folder.createDirectory();
    const double bpm = 120.0;

    std::vector<float> dry[4][2];
    for (int s = 0; s < 4; ++s)
    {
        renderSource (kSources[s], dry[s][0], dry[s][1]);
        writeWav (folder.getChildFile (juce::String ("dry-") + kSources[s].name + ".wav"), dry[s][0], dry[s][1]);
    }

    juce::String rows, csv = "effect,source,level change dB,difference dB,centroid dry Hz,centroid wet Hz,width dry,width wet,peak\n";
    bool ok = true;
    for (const auto& demo : demos())
    {
        cno::ParamValues values;
        for (const auto& [id, value] : demo.set) values[id] = value;
        values[cno::fxOnParam (demo.fx)] = 1.0f;
        cno::FxRack rack = cno::FxRack::empty();
        rack.slot[rack.count++] = (uint8_t) demo.fx;

        juce::String cells;
        for (int s = 0; s < 4; ++s)
        {
            cno::FxChain chain;
            chain.prepare (kRate);
            std::vector<float> wl = dry[s][0], wr = dry[s][1];
            const int total = (int) wl.size();
            for (int pos = 0; pos < total; pos += cno::kControlBlock)
            {
                cno::FxContext context;
                context.bpm = bpm;
                context.playing = true;
                context.ppq = (double) pos * bpm / (60.0 * kRate);
                if (kSources[s].held > 0) { context.numHeld = 1; context.heldPitch[0] = kSources[s].held; }
                const int n = std::min (cno::kControlBlock, total - pos);
                chain.process (wl.data() + pos, wr.data() + pos, n, values.v, rack, context, cno::kControlBlock);
            }
            const juce::String file = juce::String (cno::fxId (demo.fx)) + "-" + kSources[s].name + ".wav";
            writeWav (folder.getChildFile (file), wl, wr);
            const Numbers m = compare (dry[s][0], dry[s][1], wl, wr);
            ok = ok && m.finite && m.peak < 2.0;
            csv << cno::fxId (demo.fx) << "," << kSources[s].name << "," << juce::String (m.rmsDb, 1) << "," << juce::String (m.changeDb, 1) << ","
                << juce::String (m.centroidDry, 0) << "," << juce::String (m.centroidWet, 0) << "," << juce::String (m.widthDry, 2) << ","
                << juce::String (m.widthWet, 2) << "," << juce::String (m.peak, 2) << "\n";
            std::cout << cno::fxName (demo.fx) << " / " << kSources[s].name << ": level " << juce::String (m.rmsDb, 1) << " dB, difference "
                      << juce::String (m.changeDb, 1) << " dB, centroid " << juce::String (m.centroidDry, 0) << " -> " << juce::String (m.centroidWet, 0)
                      << " Hz, width " << juce::String (m.widthDry, 2) << " -> " << juce::String (m.widthWet, 2) << ", peak " << juce::String (m.peak, 2)
                      << (m.finite ? "" : "  NOT FINITE") << std::endl;
            cells << "<tr><td>" << kSources[s].name << "</td><td><audio controls preload=none src=\"dry-" << kSources[s].name << ".wav\"></audio></td>"
                  << "<td><audio controls preload=none src=\"" << file << "\"></audio></td><td class=n>level " << juce::String (m.rmsDb, 1)
                  << " dB \xc2\xb7 brightness " << juce::String (m.centroidDry, 0) << " \xe2\x86\x92 " << juce::String (m.centroidWet, 0) << " Hz \xc2\xb7 width "
                  << juce::String (m.widthDry, 2) << " \xe2\x86\x92 " << juce::String (m.widthWet, 2) << "</td></tr>\n";     // (a middle dot and an arrow, UTF-8)
        }
        const juce::String id = cno::fxId (demo.fx);
        rows << "<section id=\"" << id << "\"><h2>" << cno::fxName (demo.fx) << "</h2><p>" << cno::fxBlurb (demo.fx) << "</p><p class=set>Settings: "
             << demo.settings << "</p><table>" << cells << "</table><div class=verdict data-fx=\"" << id << "\">"
             << "<label><input type=radio name=\"" << id << "\" value=keep> Keep</label>"
             << "<label><input type=radio name=\"" << id << "\" value=fix> Fix</label>"
             << "<label><input type=radio name=\"" << id << "\" value=drop> Drop</label>"
             << "<input class=note placeholder=\"What to change (optional)\"></div></section>\n";
    }

    const juce::String page = R"(<!DOCTYPE html><html lang=en><meta charset=utf-8><title>Cnoidal: the new effects</title>
<style>body{font:15px/1.5 -apple-system,system-ui,sans-serif;max-width:1100px;margin:2em auto;padding:0 1em;color:#222}
h1{font-size:1.5em}h2{margin:1.6em 0 .2em;font-size:1.2em}section{border-top:1px solid #ddd}td{padding:2px 8px 2px 0;vertical-align:middle}
.n{color:#555;font-size:13px}.set{color:#555;margin:0}.verdict{margin:.5em 0 1em}.verdict label{margin-right:1em}.note{width:24em}
audio{height:30px;width:260px}button{font:inherit;padding:.3em 1em}</style>
<h1>The new effects: listen and judge</h1>
<p>Each effect on four dry sources (their own effects off). Left: dry. Right: through the effect. The drum loop and the synced
effects run at 120 bpm. The Resonator follows one held key per source here (the pad's and pluck's roots, the bass's), not every note.
Spectral's wet signal is 43 ms late, by design. Choose keep, fix or drop for each, then press the button at the end and paste what it copies.</p>
)" + rows + R"(<p><button id=copy>Copy my verdicts</button> <span id=done></span></p>
<script>
const key='cnoidal-fx-verdicts';const saved=JSON.parse(localStorage.getItem(key)||'{}');
document.querySelectorAll('.verdict').forEach(d=>{const fx=d.dataset.fx,s=saved[fx]||{};
 d.querySelectorAll('input[type=radio]').forEach(r=>{r.checked=r.value===s.v;r.onchange=save});
 const n=d.querySelector('.note');n.value=s.n||'';n.oninput=save;});
function collect(){const o={};document.querySelectorAll('.verdict').forEach(d=>{const r=d.querySelector('input:checked');
 o[d.dataset.fx]={v:r?r.value:'',n:d.querySelector('.note').value};});return o}
function save(){localStorage.setItem(key,JSON.stringify(collect()))}
document.getElementById('copy').onclick=()=>{const o=collect();const t=Object.entries(o).map(([k,x])=>k+': '+(x.v||'?')+(x.n?' ('+x.n+')':'')).join('\n');
 navigator.clipboard.writeText(t).then(()=>document.getElementById('done').textContent='Copied.')};
</script></html>
)";
    folder.getChildFile ("index.html").replaceWithText (page);
    folder.getChildFile ("results.csv").replaceWithText (csv);
    std::cout << "Page: " << folder.getChildFile ("index.html").getFullPathName() << std::endl;
    return ok ? 0 : 1;
}

int fingerprint (const juce::StringArray& args)
{
    const juce::File file = args.contains ("--file") ? juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--file"))
                                                     : juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Tests/reference/presets.json");
    const bool write = args.contains ("--write");

    juce::var recorded;
    const bool haveFile = file.existsAsFile() && juce::JSON::parse (file.loadFileAsString(), recorded).wasOk() && recorded["presets"].isObject();
    if (! write && ! haveFile)
    {
        std::cout << "No fingerprints to compare with at " << file.getFullPathName() << ". Record them with: CnoidalTool fingerprint --write" << std::endl;
        return 1;
    }

    Host host;
    const auto& list = host.proc.presets.presets();
    juce::var presets (new juce::DynamicObject());
    juce::StringArray seen;
    int compared = 0, different = 0, within = 0;

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory)
            continue;
        if (host.proc.loadPreset (i).isNotEmpty())
        {
            std::cout << "FAIL " << info.category << " / " << info.name << ": could not be loaded" << std::endl;
            ++different;
            continue;
        }

        std::vector<float> l, r;
        playPhrase (host, l, r);
        const Fingerprint now = fingerprintOf (l, r);
        const juce::String key = info.category + " / " + info.name;
        seen.add (key);
        ++compared;

        const juce::var then = haveFile ? recorded["presets"].getProperty (key, juce::var()) : juce::var();
        if (write)
        {
            // What is written over is said, every figure that moved: so that a sound cannot drift
            // away from its recording a little at a time, each step inside what the test allows.
            presets.getDynamicObject()->setProperty (key, fingerprintToVar (now));
            if (haveFile)
            {
                const juce::String beyond = then.isObject() ? fingerprintDifference (then, now) : juce::String ("new");
                const juce::String any = then.isObject() ? fingerprintRewrites (then, now) : juce::String();
                if (beyond.isNotEmpty())
                {
                    ++different;
                    std::cout << "moved  " << key << ": " << beyond << std::endl;
                }
                else if (any.isNotEmpty())
                {
                    ++within;
                    std::cout << "within " << key << ": " << any << std::endl;
                }
            }
            continue;
        }

        const juce::String difference = then.isObject() ? fingerprintDifference (then, now) : juce::String ("it is not in the file");
        if (difference.isNotEmpty())
        {
            ++different;
            std::cout << "FAIL " << key << ": " << difference << std::endl;
        }
    }

    if (write)
    {
        juce::var root (new juce::DynamicObject());
        root.getDynamicObject()->setProperty ("about", "How every factory preset sounds, as CnoidalTool fingerprint measures it. Written by CnoidalTool fingerprint --write; "
                                                       "compared by the presets-reference test. Levels in dB, speak in ms.");
        root.getDynamicObject()->setProperty ("presets", presets);
        file.getParentDirectory().createDirectory();
        if (! file.replaceWithText (juce::JSON::toString (root, fingerprintFormat()) + "\n", false, false, "\n"))
        {
            std::cout << "Could not write " << file.getFullPathName() << std::endl;
            return 1;
        }
        std::cout << compared << " fingerprints written to " << file.getFullPathName();
        if (haveFile)
            std::cout << ": against the file it replaced, " << different << " moved beyond what the test allows, and "
                      << within << " more moved within it";
        std::cout << std::endl;
        return compared > 0 ? 0 : 1;
    }

    if (auto* was = recorded["presets"].getDynamicObject())
        for (const auto& p : was->getProperties())
            if (! seen.contains (p.name.toString()))
            {
                ++different;
                std::cout << "FAIL " << p.name.toString() << ": it is in the file and no longer in the bank" << std::endl;
            }

    std::cout << compared << " presets compared with " << file.getFileName() << ", " << different << " differ." << std::endl;
    if (different > 0)
        std::cout << "If the change is meant to be heard, record the bank afresh with: CnoidalTool fingerprint --write" << std::endl;
    return different == 0 && compared > 0 ? 0 : 1;
}

// Plays one note of every preset and prints what can be measured about it: how fast it speaks,
// how long it rings, where its energy sits, how it sits between the speakers, whether it is in
// tune. A stand-in for a listening pass; the columns are read by a person.
int survey (const juce::StringArray& args)
{
    Host host;
    const auto& list = host.proc.presets.presets();
    const juce::String only = option (args, "--category");
    const int noteOption = option (args, "--note", "-1").getIntValue();

    std::cout << "category  name                        speak ms  tail s   L-R dB    dc   centre Hz   pitch st  clear   rms dB  held dB  start Hz    end Hz" << std::endl;

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory || (only.isNotEmpty() && info.category != only))
            continue;
        if (host.proc.loadPreset (i).isNotEmpty())
            return 1;

        const Measured m = measureNote (host, info.category, noteOption);

        std::cout << info.category.paddedRight (' ', 10) << info.name.paddedRight (' ', 26)
                  << juce::String (m.speak * 1000.0, 0).paddedLeft (' ', 9)
                  << (m.tail >= 14.9 ? juce::String (">15") : juce::String (m.tail, 1)).paddedLeft (' ', 8)
                  << juce::String (m.balance, 1).paddedLeft (' ', 9)
                  << juce::String (m.dc, 3).paddedLeft (' ', 7)
                  << juce::String (m.centre, 0).paddedLeft (' ', 11)
                  << juce::String (m.offset, 2).paddedLeft (' ', 10)
                  << juce::String (m.clarity, 2).paddedLeft (' ', 7)
                  << juce::String (juce::Decibels::gainToDecibels ((float) m.rms), 1).paddedLeft (' ', 9)
                  << juce::String (m.fade, 1).paddedLeft (' ', 9)
                  << juce::String (m.centreStart, 0).paddedLeft (' ', 10)
                  << juce::String (m.centreEnd, 0).paddedLeft (' ', 10) << std::endl;
    }
    return 0;
}

// Draws the application icon as a 1024 x 1024 PNG, in the editor's Tide chart colours: the header's
// mark (three cnoidal crests) in ink on a paper tile, over a fader with its orange value cap.
int appIcon (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    applyPalette (false);                   // the light chart, whatever the saved settings say

    const int size = 1024;
    juce::Image image (juce::Image::ARGB, size, size, true);
    {
        juce::Graphics g (image);
        const auto tile = juce::Rectangle<float> (0.0f, 0.0f, (float) size, (float) size).reduced (100.0f);       // the margin macOS icons keep
        juce::Path shape;
        shape.addRoundedRectangle (tile, tile.getWidth() * 0.225f);

        // a soft shadow under the tile, as under the other icons in the Dock
        juce::DropShadow (juce::Colours::black.withAlpha (0.30f), 28, { 0, 12 }).drawForPath (g, shape);

        // paper, a shade lighter at the top, with a hairline edge so it holds on a white window
        g.setGradientFill (juce::ColourGradient (col::paper.interpolatedWith (juce::Colours::white, 0.30f), tile.getCentreX(), tile.getY(),
                                                 col::paper, tile.getCentreX(), tile.getBottom(), false));
        g.fillPath (shape);
        g.setColour (col::rule (0.22f));
        g.strokePath (shape, juce::PathStrokeType (3.0f));

        // the mark, drawn by the same code as the header's and in its proportions (56 x 20)
        const float thickness = 32.0f;
        const float markW = 640.0f, markH = markW / 2.8f;
        const auto mark = juce::Rectangle<float> (tile.getCentreX() - markW * 0.5f, tile.getCentreY() - markH * 0.5f - 78.0f, markW, markH);
        icon::logo (g, mark, col::ink, thickness);

        // a fader as on every page: ink up to the value, the orange cap, then the track and its ticks
        const float y = mark.getBottom() + 92.0f;
        const float x0 = mark.getX() + thickness * 0.5f, x1 = mark.getRight() - thickness * 0.5f;
        const float value = x0 + (x1 - x0) * 0.62f;
        g.setColour (col::rule (0.34f));
        for (int i = 0; i <= 10; ++i)
        {
            const float x = x0 + (x1 - x0) * (float) i / 10.0f;
            g.fillRect (juce::Rectangle<float> (x - 3.0f, y + 10.0f, 6.0f, 24.0f));
        }
        g.fillRect (juce::Rectangle<float> (value, y - 4.0f, x1 - value, 8.0f));
        g.setColour (col::ink);
        g.fillRoundedRectangle (juce::Rectangle<float> (x0, y - 7.0f, value - x0, 14.0f), 7.0f);
        g.setColour (col::buoy);
        g.fillRoundedRectangle (juce::Rectangle<float> (value - 11.0f, y - 38.0f, 22.0f, 76.0f), 4.0f);
    }

    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream out (file);
    const bool ok = out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
    std::cout << (ok ? "wrote " : "could not write ") << file.getFullPathName() << std::endl;
    return ok ? 0 : 1;
}

// A note played from a clean start: what two instances holding the same sound must agree on.
std::vector<float> playOneNote (Host& host)
{
    std::vector<float> l, r;
    host.reset();
    host.run (4);
    host.noteOn (57, 0.8f);
    host.run (60, &l, &r);
    host.noteOff (57);
    host.run (30, &l, &r);
    l.insert (l.end(), r.begin(), r.end());
    return l;
}

// Every value that `was` holds is in `now`, and the same (numbers to 1e-5 of their size); `now`
// may hold more, for what has been added since. Where they differ goes into `differs`.
void stillHolds (const juce::var& was, const juce::var& now, const juce::String& at, juce::StringArray& differs)
{
    if (auto* object = was.getDynamicObject())
    {
        if (! now.isObject())
        {
            differs.add (at + " is no longer a group");
            return;
        }
        for (const auto& property : object->getProperties())
        {
            const juce::String key = property.name.toString();
            if (at.isEmpty() && (key == "soliton" || key == "cnoidal"))           // the format's mark, renamed with the product
                continue;
            if (! now.getDynamicObject()->hasProperty (property.name))
                differs.add (at + key + " is gone");
            else
                stillHolds (property.value, now[property.name], at + key + " ", differs);
        }
    }
    else if (const auto* list = was.getArray())
    {
        // the one list that has grown with the product: the macros' names, four up to 1.1 and eight since
        const bool grows = at == "macros ";
        if (now.getArray() == nullptr || (grows ? now.size() < list->size() : now.size() != list->size()))
            differs.add (at + "had " + juce::String (list->size()) + " entries and has " + (now.isArray() ? juce::String (now.size()) : juce::String ("none")));
        else
            for (int i = 0; i < list->size(); ++i)
                stillHolds (list->getReference (i), now[i], at + juce::String (i) + " ", differs);
    }
    else if (was.isString())
    {
        if (! now.isString() || now.toString() != was.toString())
            differs.add (at + "was \"" + was.toString().substring (0, 60) + "\" and is \"" + now.toString().substring (0, 60) + "\"");
    }
    else if (was.isBool())
    {
        if (! now.isBool() || (bool) now != (bool) was)
            differs.add (at + "was " + was.toString() + " and is " + now.toString());
    }
    else if (was.isDouble() || was.isInt() || was.isInt64())
    {
        const double a = was, b = now;
        if (! (now.isDouble() || now.isInt() || now.isInt64()) || std::abs (a - b) > 1.0e-5 * juce::jmax (1.0, std::abs (a)))
            differs.add (at + "was " + was.toString() + " and is " + now.toString());
    }
}

// Sessions and presets saved by earlier releases (a folder for each under Tests/fixtures, written
// by that release itself, as 1.1.0 by Soliton 1.1.0): every setting they hold comes back as it was
// saved, and the sound plays. A release's folder with nothing in it to load fails.
int releasedFilesLoad()
{
    const juce::File fixtures = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Tests/fixtures");
    auto releases = fixtures.findChildFiles (juce::File::findDirectories, false);
    releases.sort();
    int problems = 0, tested = 0;
    for (const auto& folder : releases)
    {
        const juce::String release = folder.getFileName();
        const auto files = folder.findChildFiles (juce::File::findFiles, false, "*.state;*.solpreset;*.cnopreset");
        if (files.isEmpty())
        {
            ++problems;
            std::cout << "FAIL no files saved by " << release << " in " << folder.getFullPathName() << std::endl;
        }
        for (const auto& file : files)
        {
            Host host;
            juce::var was;
            juce::String error;
            juce::MemoryBlock bytes;
            const bool session = file.hasFileExtension ("state");
            if (! file.loadFileAsData (bytes))
                error = "could not be read";
            else if (session)
            {
                // (what the plug-in is given: a mark, a version and the settings as zipped JSON)
                if (bytes.getSize() <= 8)
                    error = "is too short to be a saved state";
                else
                {
                    juce::MemoryInputStream raw (static_cast<const char*> (bytes.getData()) + 8, bytes.getSize() - 8, false);
                    juce::GZIPDecompressorInputStream unzipped (raw);
                    was = juce::JSON::parse (unzipped.readEntireStreamAsString());
                    host.proc.setStateInformation (bytes.getData(), (int) bytes.getSize());
                }
            }
            else
            {
                was = juce::JSON::parse (file.loadFileAsString());
                error = host.proc.loadPresetFile (file);
            }
            if (error.isEmpty() && ! was.isObject())
                error = "holds no settings";

            juce::StringArray differs;
            if (error.isEmpty())
            {
                // a preset file is named by its file name, whatever name it holds
                const juce::String name = session ? was["name"].toString() : file.getFileNameWithoutExtension();
                if (! session)
                    was.getDynamicObject()->removeProperty ("name");
                stillHolds (was, host.proc.stateToVar (session), {}, differs);
                if (host.proc.currentPatchName() != name)
                    differs.add ("it loads as \"" + host.proc.currentPatchName() + "\", not \"" + name + "\"");
                // nothing an earlier release wrote is taken for a part only a newer version knows
                // (which would keep the file as it came and tell the player it is from a newer one)
                if (const auto unknown = Patch::unknownParts (was); ! unknown.isEmpty())
                    differs.add ("it is taken for a newer version's: " + unknown.joinIntoString (", "));
                if (host.proc.stateNotice().isNotEmpty())
                    differs.add ("it shows the notice for a newer version's state");
                const auto note = playOneNote (host);
                float peak = 0.0f;
                bool finite = true;
                for (float v : note) { finite = finite && std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); }
                if (! finite || peak < 1.0e-3f)
                    differs.add (finite ? "it plays nothing" : "it plays numbers that are not numbers");
            }
            ++tested;
            if (error.isNotEmpty() || ! differs.isEmpty())
            {
                ++problems;
                if (differs.size() > 6)
                    differs.set (6, "and " + juce::String (differs.size() - 6) + " more"), differs.removeRange (7, differs.size());
                std::cout << "FAIL " << release << " " << file.getFileName() << ": " << (error.isNotEmpty() ? error : differs.joinIntoString ("; ")) << std::endl;
            }
        }
    }
    std::cout << tested << " files saved by " << releases.size() << " earlier release(s) loaded, " << problems << " problems." << std::endl;
    if (releases.isEmpty())
        std::cout << "FAIL no files saved by an earlier release in " << fixtures.getFullPathName() << std::endl;
    return releases.isEmpty() ? 1 : problems;
}

// Saves the state of every preset, restores it into a second instance and compares everything the
// state carries: every parameter, the patch in every part (routes, LFO shapes point by point,
// effect order, sources, macro names, text, imported wavetables), and a note played on both, sample
// for sample. Then the files the last release saved.
int stateRoundTrip (const juce::StringArray& args)
{
    const Shard shard (args);
    Host a, b;
    const auto& list = a.proc.presets.presets();
    int problems = 0, tested = 0, ordinal = 0;

    for (int i = 0; i < list.size(); ++i)
    {
        if (! list.getReference (i).factory || ! shard.takes (ordinal++))
            continue;
        if (a.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }

        juce::MemoryBlock state;
        a.proc.getStateInformation (state);
        b.proc.setStateInformation (state.getData(), (int) state.getSize());

        juce::StringArray differs;
        if (b.proc.currentPatchName() != a.proc.currentPatchName())
            differs.add ("it comes back as \"" + b.proc.currentPatchName() + "\"");
        for (int p = 0; p < cno::kNumParams; ++p)                 // (to a float's rounding: the state holds real values, the host's are 0 to 1)
            if (std::abs (a.proc.param (p).getValue() - b.proc.param (p).getValue()) > 1.0e-6f)
                differs.add (juce::String (cno::paramInfo (p).id) + " " + a.proc.param (p).getCurrentValueAsText() + " -> " + b.proc.param (p).getCurrentValueAsText());
        if (! a.proc.patch().sameAs (b.proc.patch()))
            differs.add ("its routes, shapes, effect order, sources, macro names, text or wavetables");
        if (differs.isEmpty() && playOneNote (a) != playOneNote (b))
            differs.add ("a note played on both comes out different");

        ++tested;
        if (! differs.isEmpty())
        {
            ++problems;
            std::cout << "FAIL " << list.getReference (i).name << ": the restored state differs: " << differs.joinIntoString ("; ") << std::endl;
        }
    }

    std::cout << tested << " presets round-tripped through the saved state" << shard.text() << ", " << problems << " problems." << std::endl;
    const int older = shard.k == 1 ? releasedFilesLoad() : 0;          // (once, in the first part)
    return problems == 0 && older == 0 && tested > 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// What does this audio file load as? Prints its length, rate and root note, as a sample.
int sampleInfo (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;
    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    juce::String error;
    const auto sample = Library::instance().sampleFromFile (file, error);
    if (sample == nullptr)
    {
        std::cout << "not loaded: " << error << std::endl;
        return 1;
    }
    std::cout << file.getFileName() << ": " << sample->numFrames << " frames at " << sample->sampleRate << " Hz ("
              << juce::String ((double) sample->numFrames / sample->sampleRate, 2) << " s), root note " << sample->rootNote
              << (sample->loopable ? ", loops" : ", one shot") << std::endl;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The user's own presets: everything the SAVE dialog, the browser and the preset arrows rely on.
int userPresets (const juce::StringArray& args)
{
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes and deletes presets." << std::endl;
        return 2;
    }
    const juce::File root (rootPath);
    if (root.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };

    Host host;
    auto& proc = host.proc;
    const int factoryCount = proc.presets.presets().size();
    expect (factoryCount > 100, "the factory bank is there");

    // ---- a changed factory sound saved under its own name: both are listed, and can be told apart
    const int original = proc.presets.indexOf ("Wobble Bass", "Bass");
    expect (original >= 0, "the factory preset to start from exists");
    expect (proc.loadPreset (original).isEmpty(), "it loads");
    expect (proc.currentPresetIndex() == original && ! proc.isModified(), "a loaded preset is the current one and not modified");

    proc.setValue (cno::pid::MasterTune, 37.0f);
    proc.setMacroName (0, "TESTED");
    pump (50);
    expect (proc.isModified(), "changing a control marks the sound as modified");
    expect (proc.saveUserPreset ("Wobble Bass", "Bass", "Tester").isEmpty(), "saving works");
    const juce::File saved = Library::presetDir().getChildFile ("Bass").getChildFile ("Wobble Bass.cnopreset");
    expect (saved.existsAsFile(), "the file is where the dialog said it would be");
    expect (proc.presets.presets().size() == factoryCount + 1, "the list has one more entry");
    expect (! proc.isModified(), "a saved sound is no longer modified");

    const int mine = proc.currentPresetIndex();
    expect (mine == original + 1, "the user's copy is listed right after the factory original");
    expect (juce::isPositiveAndBelow (mine, proc.presets.presets().size()) && ! proc.presets.presets().getReference (mine).factory,
            "the current preset is the user's copy");

    // ---- the arrows walk through the whole list once, duplicates included
    {
        const int n = proc.presets.presets().size();
        proc.loadPreset (0);
        juce::Array<int> seen;
        for (int i = 0; i < n; ++i)
        {
            seen.addIfNotAlreadyThere (proc.currentPresetIndex());
            proc.stepPreset (1);
        }
        expect (seen.size() == n && proc.currentPresetIndex() == 0, "stepping forwards visits every preset once and comes round");
        seen.clear();
        for (int i = 0; i < n; ++i)
        {
            seen.addIfNotAlreadyThere (proc.currentPresetIndex());
            proc.stepPreset (-1);
        }
        expect (seen.size() == n && proc.currentPresetIndex() == 0, "stepping backwards does the same");
    }

    // ---- the two sounds are really different, and each comes back as it was
    expect (proc.loadPreset (original).isEmpty() && std::abs (proc.value (cno::pid::MasterTune)) < 1.0e-3f, "the factory original is untouched");
    expect (proc.loadPreset (mine).isEmpty() && std::abs (proc.value (cno::pid::MasterTune) - 37.0f) < 1.0e-3f, "the user's copy has the change");
    expect (proc.patch().macroName[0] == "TESTED" && proc.patch().author == "Tester", "and its macro name and author");

    // ---- a session saved with the user's copy comes back pointing at the user's copy
    {
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        Host other;
        other.proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (other.proc.currentPresetIndex() == mine, "a restored session knows the sound was the user's copy");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) - 37.0f) < 1.0e-3f, "and has its settings");
    }

    // ---- MPE belongs to the player's set-up: presets leave it alone, sessions keep it
    {
        proc.setValue (cno::pid::MpeOn, 1.0f);
        proc.setValue (cno::pid::MpeBend, 24.0f);
        proc.loadPreset (original);
        proc.stepPreset (1);
        proc.initPatch();
        pump (20);
        expect (proc.value (cno::pid::MpeOn) > 0.5f && std::abs (proc.value (cno::pid::MpeBend) - 24.0f) < 0.5f,
                "MPE stays on through preset changes and New sound");

        juce::MemoryBlock state;
        proc.getStateInformation (state);
        Host other;
        other.proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (other.proc.value (cno::pid::MpeOn) > 0.5f && std::abs (other.proc.value (cno::pid::MpeBend) - 24.0f) < 0.5f,
                "and a saved session brings it back");
        proc.setValue (cno::pid::MpeOn, 0.0f);
        proc.setValue (cno::pid::MpeBend, 48.0f);
        proc.loadPreset (mine);
    }

    // ---- saving again replaces, it does not add
    proc.setValue (cno::pid::MasterTune, -12.0f);
    expect (proc.saveUserPreset ("Wobble Bass", "Bass", "Tester").isEmpty(), "saving over it works");
    expect (proc.presets.presets().size() == factoryCount + 1, "and does not add a second copy");
    proc.loadPreset (original);
    proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass", true));
    expect (std::abs (proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "the replaced preset has the newer setting");

    // ---- a new category, and a name with characters a file name cannot have
    expect (proc.saveUserPreset ("  Night / Drive: 2?  ", "My Sounds", "").isEmpty(), "an awkward name is accepted");
    const juce::String cleaned = proc.currentPatchName();
    expect (cleaned == "Night Drive 2", "and cleaned up (" + cleaned + ")");
    expect (Library::presetDir().getChildFile ("My Sounds").getChildFile (cleaned + ".cnopreset").existsAsFile(), "into the new category's folder");
    expect (proc.presets.categories().contains ("My Sounds"), "the new category is listed");
    expect (proc.saveUserPreset ("   ", "My Sounds", "").isNotEmpty(), "an empty name is refused");
    expect (proc.saveUserPreset ("No Category", "", "").isEmpty()
             && Library::presetDir().getChildFile ("User").getChildFile ("No Category.cnopreset").existsAsFile(), "no category means User");

    // ---- a preset file dropped loose into the folder is found, in User
    expect (saved.copyFileTo (Library::presetDir().getChildFile ("Loose One.cnopreset")), "copy a file into the preset folder");
    proc.presets.rescan();
    const int loose = proc.presets.indexOf ("Loose One", "User", true);
    expect (loose >= 0 && proc.loadPreset (loose).isEmpty() && proc.currentPresetIndex() == loose, "a loose file in the preset folder is listed under User and loads");

    // ---- export, then import into a fresh instance
    {
        proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass", true));
        const juce::File exported = root.getChildFile ("Elsewhere").getChildFile ("Exported Sound.cnopreset");
        exported.getParentDirectory().createDirectory();
        expect (exported.replaceWithText (juce::JSON::toString (proc.stateToVar (false), false)), "export writes a file");

        Host other;
        expect (other.proc.loadPresetFile (exported).isEmpty(), "the exported file imports");
        expect (other.proc.currentPatchName() == "Exported Sound", "an imported sound takes the file's name");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "and has the exported settings");
        expect (other.proc.currentPresetIndex() < 0, "it is not in the preset list until it is saved");

        // a file inside the preset folder is the preset itself
        expect (other.proc.loadPresetFile (saved).isEmpty() && other.proc.currentPresetIndex() == other.proc.presets.indexOf ("Wobble Bass", "Bass", true),
                "opening a file from the preset folder selects that preset");

        // a file from before the rename: the old ending, and the old name as its mark
        {
            juce::var old = proc.stateToVar (false);
            auto* fields = old.getDynamicObject();
            const bool marked = fields != nullptr && fields->hasProperty ("cnoidal");
            if (marked)
            {
                fields->setProperty ("soliton", fields->getProperty ("cnoidal"));
                fields->removeProperty ("cnoidal");
            }
            const juce::File oldFile = root.getChildFile ("Elsewhere").getChildFile ("Old Sound.solpreset");
            expect (marked && oldFile.replaceWithText (juce::JSON::toString (old, false)), "write a preset as it was before the rename");

            Host third;
            expect (PresetManager::isPresetFile (oldFile.getFullPathName()), "a file with the old ending counts as a preset");
            expect (third.proc.loadPresetFile (oldFile).isEmpty(), "a preset from before the rename imports");
            expect (third.proc.currentPatchName() == "Old Sound" && std::abs (third.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f,
                    "with its name and settings");

            // and a project saved before the rename: the same data under the old four letters
            juce::MemoryBlock state;
            proc.getStateInformation (state);
            expect (state.getSize() > 8 && std::memcmp (state.getData(), "CNOI", 4) == 0, "a saved project starts with the new four letters");
            std::memcpy (state.getData(), "SLTN", 4);
            Host fourth;
            fourth.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (std::abs (fourth.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "a project saved before the rename loads");
        }

        const juce::File junk = root.getChildFile ("Elsewhere").getChildFile ("Junk.cnopreset");
        junk.replaceWithText ("this is not a preset");
        expect (other.proc.loadPresetFile (junk).isNotEmpty(), "a file that is not a preset is refused");
        expect (other.proc.loadPresetFile (root.getChildFile ("nowhere.cnopreset")).isNotEmpty(), "so is a missing file");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "and neither disturbs the sound that was loaded");
    }

    // ---- a sample and a wavetable of the user's own
    {
        // note names in file names, with C3 as note 60
        expect (rootNoteFromFileName ("Pad C3.wav") == 60 && rootNoteFromFileName ("bass_F#1.aif") == 42
                 && rootNoteFromFileName ("Glass Bb2 soft.wav") == 58 && rootNoteFromFileName ("A-1.wav") == 21
                 && rootNoteFromFileName ("Take 2 D4.flac") == 74, "note names in file names are understood");
        expect (rootNoteFromFileName ("Cello.wav") < 0 && rootNoteFromFileName ("Kick 808.wav") < 0
                 && rootNoteFromFileName ("Bass2000.wav") < 0 && rootNoteFromFileName ("E.wav") < 0, "and words that only look like one are not");

        const juce::File folder = root.getChildFile ("Audio");
        std::vector<float> tone ((size_t) kRate), silence;
        for (size_t i = 0; i < tone.size(); ++i)
            tone[i] = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f * (float) i / (float) kRate);
        const juce::File wav = folder.getChildFile ("Test Pad C2.wav");
        expect (writeWav (wav, tone, tone), "write a test sample");

        proc.loadPreset (proc.presets.indexOf ("Basic Sampler", "Templates"));

        // the other kinds of file that every platform reads, each written here and read back
        {
            juce::AiffAudioFormat aiff;
            juce::FlacAudioFormat flac;
            juce::OggVorbisAudioFormat ogg;
            const std::pair<juce::AudioFormat*, const char*> kinds[] = { { &aiff, "Test Pad E2.aiff" }, { &flac, "Test Pad E2.flac" }, { &ogg, "Test Pad E2.ogg" } };
            for (const auto& [format, name] : kinds)
            {
                const juce::File file = folder.getChildFile (name);
                const juce::String kind = format->getFormatName();
                expect (writeAudio (*format, file, tone, tone), "write a test sample: " + kind);
                expect (proc.importSample (0, file).isEmpty()
                         && std::abs (proc.value (cno::oscParam (0, cno::OscP::SmpRoot)) - 52.0f) < 0.5f, "it loads as a sample: " + kind);
                std::vector<float> l, r;
                host.noteOn (52);
                host.run (60, &l, &r);
                host.noteOff (52);
                host.run (200);
                expect (measure (l, r).peak > 0.01f, "and is heard: " + kind);
            }
        }

        expect (proc.importSample (0, wav).isEmpty(), "a WAV file loads as a sample");
        const juce::File kept = Library::sampleDir().getChildFile (wav.getFileName());
        expect (proc.patch().osc[0].sample == "sample:" + wav.getFileName() && kept.hasIdenticalContentTo (wav),
                "the sound refers to a copy kept in the samples folder, by its name there (" + proc.patch().osc[0].sample + ")");
        expect (std::abs (proc.value (cno::oscParam (0, cno::OscP::SmpRoot)) - 48.0f) < 0.5f, "the root note comes from the file name (C2)");
        expect (proc.missingSample (0).isEmpty(), "and nothing is reported missing");

        std::vector<float> l, r;
        host.noteOn (48);
        host.run (60, &l, &r);
        host.noteOff (48);
        host.run (200);
        expect (measure (l, r).peak > 0.01f, "the sample is heard");

        expect (proc.saveUserPreset ("With My Sample", "User", "").isEmpty(), "a sound using it saves");
        expect (wav.deleteFile() && kept.deleteFile(), "remove the sample file, and its copy");
        proc.loadPreset (original);
        expect (proc.loadPreset (proc.presets.indexOf ("With My Sample", "User", true)).isEmpty(), "the preset still loads without its sample");
        expect (proc.missingSample (0) == "Test Pad C2.wav", "and says which file is missing");
        l.clear(); r.clear();
        host.noteOn (48);
        host.run (60, &l, &r);
        host.noteOff (48);
        host.run (200);
        const Level quiet = measure (l, r);
        expect (quiet.finite && quiet.peak < 1.0e-4f, "the oscillator without its sample is silent");
        expect (proc.importSample (0, folder.getChildFile ("not there.wav")).isNotEmpty(), "a missing file is refused");
        expect (proc.importSample (0, saved).isNotEmpty(), "so is a file that is not audio");

        // eight different cycles of 2048 samples: a wavetable
        std::vector<float> cycles ((size_t) 8 * 2048);
        for (int f = 0; f < 8; ++f)
            for (int i = 0; i < 2048; ++i)
                cycles[(size_t) (f * 2048 + i)] = 0.8f * std::sin (2.0f * juce::MathConstants<float>::pi * (float) (f + 1) * (float) i / 2048.0f);
        const juce::File tableFile = folder.getChildFile ("Eight Steps.wav");
        expect (writeWav (tableFile, cycles, cycles), "write a test wavetable");

        proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
        expect (proc.importWavetable (0, tableFile).isEmpty(), "a WAV of 2048-sample cycles loads as a wavetable");
        {
            const Patch patch = proc.patch();
            const auto found = patch.userTables.find ("Eight Steps");
            expect (patch.osc[0].table == "user:Eight Steps" && found != patch.userTables.end() && found->second != nullptr
                     && found->second->numFrames() == 8, "with its eight frames");
        }
        expect (proc.saveUserPreset ("With My Table", "User", "").isEmpty(), "a sound using it saves");
        expect (tableFile.deleteFile(), "remove the wavetable file");

        Host other;
        expect (other.proc.loadPreset (other.proc.presets.indexOf ("With My Table", "User", true)).isEmpty(), "the preset loads in a new instance");
        const Patch patch = other.proc.patch();
        const auto found = patch.userTables.find ("Eight Steps");
        expect (found != patch.userTables.end() && found->second != nullptr && found->second->numFrames() == 8,
                "and carries the wavetable inside it, file or no file");
        l.clear(); r.clear();
        other.noteOn (57);
        other.run (60, &l, &r);
        expect (measure (l, r).peak > 0.01f, "and plays");

        // loading a table from the factory list drops the imported one that is no longer used
        expect (other.proc.setOscTable (0, "factory:Basic Shapes").isEmpty() && other.proc.patch().userTables.empty(),
                "an imported wavetable that is no longer used is not carried along");
    }

    // ---- the settings shared by every instance
    {
        expect (settings::file().isAChildOf (root), "the settings file follows the user folder when that is moved");
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f && settings::author().isEmpty(), "settings start out at their defaults");
        expect (! settings::file().exists(), "reading settings does not create a file");
        settings::setWindowScale (1.25f);
        settings::setAuthor ("  Test Author  ");
        expect (std::abs (settings::windowScale() - 1.25f) < 1.0e-6f && settings::author() == "Test Author", "settings are kept");
        Host fresh;
        expect (std::abs (fresh.proc.uiScale.load() - 1.25f) < 1.0e-6f, "a new instance opens at the chosen window size");
        settings::setWindowScale (9.0f);
        expect (std::abs (settings::windowScale() - 2.0f) < 1.0e-6f, "a silly window size is limited");
        settings::file().replaceWithText ("{ not json");
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f, "a damaged settings file is ignored");
        settings::setWindowScale (1.0f);
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f && settings::author().isEmpty(), "and replaced by the next change");

        const juce::File manual = settings::manualPage();
        const juce::String text = manual.loadFileAsString();
        expect (manual.existsAsFile() && manual.isAChildOf (root), "the built-in manual can be written out");
        expect (text.startsWith ("<!DOCTYPE html>") && text.contains ("<h1 id=\"cnoidal-user-manual\">") && text.trimEnd().endsWith ("</html>"),
                "and is the whole page");

        // Each part listed has its own section, headed by its name between two rules, and each
        // section holds that part's licence: a phrase of each is looked for in its own section,
        // which runs to the next part's heading (a licence text may hold a rule of its own).
        // (Built on Windows, the page has Windows line ends.)
        const juce::String licences = settings::licencesPage().loadFileAsString().replace ("\r\n", "\n");
        const juce::String rule = "================================================================================";
        const auto head = [&] (const juce::String& title) { return rule + "\n" + title + "\n" + rule + "\n"; };
        expect (licences.contains ("is free software: you can redistribute it") && licences.contains ("GNU Affero General Public License, version 3"),
                "the built-in licences page says Cnoidal is free software under the GNU AGPL, version 3");
        expect (licences.contains ("Independent JPEG Group"), "and acknowledges the Independent JPEG Group");
        const std::pair<const char*, const char*> parts[] = {
            { "GNU Affero General Public License, version 3", "GNU AFFERO GENERAL PUBLIC LICENSE" },
            { "JUCE", "dual-licensed under the" },
            { "IBM Plex", "SIL OPEN FONT LICENSE" },
            { "VST 3 SDK", "Steinberg Media Technologies" },
            { "AudioUnitSDK", "Apache License" },
            { "CLAP", "Alexandre BIQUE" },
            { "clap-helpers", "Alexandre BIQUE" },
            { "clap-juce-extensions", "Paul Walker" },
            { "FLAC", "Josh Coalson" },
            { "Ogg Vorbis", "Xiph.org Foundation" },
            { "zlib", "Jean-loup Gailly" },
            { "libpng", "PNG Reference Library License" },
            { "HarfBuzz", "HarfBuzz is licensed" },
            { "SheenBidi", "Apache License" },
        };
        for (const auto& [title, phrase] : parts)
        {
            const int at = licences.indexOf (head (title));
            int end = licences.length();
            for (const auto& other : parts)
                if (const int o = licences.indexOf (head (other.first)); o > at && o < end)
                    end = o;
            const juce::String section = at < 0 ? juce::String() : licences.substring (at, end);
            // CLAP's three parts are in the plug-in, and on the page, only when the CLAP format is built
            const bool clapPart = juce::String (title).startsWithIgnoreCase ("clap");
            if (clapPart && ! CNOIDAL_HAS_CLAP)
                expect (at < 0, juce::String ("a build without CLAP leaves the licence of ") + title + " off the licences page");
            else
                expect (section.contains (phrase), juce::String ("the built-in licences page carries the licence of ") + title);
        }
    }

    // ---- deleting
    expect (! proc.presets.remove (proc.presets.presets().getReference (original)), "a factory preset cannot be deleted");
    if (args.contains ("--trash"))
    {
        // moves one file to the real Trash, so it is not part of the automatic run
        const int doomed = proc.presets.indexOf ("No Category", "User", true);
        const int before = proc.presets.presets().size();
        expect (doomed >= 0 && proc.presets.remove (PresetInfo (proc.presets.presets().getReference (doomed))), "a user preset can be deleted");
        expect (proc.presets.presets().size() == before - 1 && proc.presets.indexOf ("No Category", "User", true) < 0, "and leaves the list");
        expect (! Library::presetDir().getChildFile ("User").getChildFile ("No Category.cnopreset").exists(), "and the folder");
    }

    std::cout << checks << " checks of the user's presets, " << problems << " failed." << std::endl;
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// Undo and redo, MIDI learn and the wavetable editor's model: what is behind those three
// features and does not need a window.
struct Sound
{
    explicit Sound (CnoidalProcessor& proc)
        : patch (proc.patch()), modified (proc.isModified()), index (proc.currentPresetIndex()),
          json (juce::JSON::toString (proc.stateToVar (false), true))
    {
        for (int i = 0; i < cno::kNumParams; ++i)
            norm.push_back (proc.param (i).getValue());
    }

    // The same sound: every parameter, every part of the patch, its place in the preset list.
    bool sameAs (const Sound& other, juce::String* why = nullptr) const
    {
        for (size_t i = 0; i < norm.size(); ++i)
            if (std::abs (norm[i] - other.norm[i]) > 1.0e-6f)
            {
                if (why != nullptr) *why = "parameter " + juce::String (cno::paramInfo ((int) i).name);
                return false;
            }
        if (! patch.sameAs (other.patch)) { if (why != nullptr) *why = "the patch";                return false; }
        if (index != other.index)         { if (why != nullptr) *why = "the place in the list";    return false; }
        return true;
    }

    std::vector<float> norm;
    Patch patch;
    bool modified;
    int index;
    juce::String json;
};

int edits (const juce::StringArray&)
{
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes settings and files." << std::endl;
        return 2;
    }
    const juce::File root (rootPath);
    if (root.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };
    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };
    const auto nameOf = [] (int id) { return juce::String (cno::paramInfo (id).name); };

    const int tune = cno::pid::MasterTune, cutoff = cno::filterParam (0, cno::FltP::Cutoff);

    // =========================================================================================
    // Undo and redo
    // =========================================================================================
    {
        juce::uint32 now = 1000;                                // time, stepped on by hand where the checks need it to pass
        Host host;                                              // (made after the time: the processor reads it as it is taken down)
        auto& proc = host.proc;
        proc.setClockForTests ([&now] { return now; });
        expect (! proc.canUndo() && ! proc.canRedo() && proc.undoName().isEmpty(), "a new instance has nothing to undo");
        expect (! proc.undo() && ! proc.redo(), "and undo and redo then do nothing");

        // ---- one control
        const Sound fresh (proc);
        proc.setValue (tune, 12.0f);
        expect (proc.canUndo() && proc.undoName() == nameOf (tune) && proc.isModified(), "moving a control can be undone, and says what it was");
        expect (proc.undo() && near (proc.value (tune), 0.0f) && ! proc.isModified(), "undo puts the value back, and the sound is unmodified again");
        expect (Sound (proc).sameAs (fresh) && Sound (proc).json == fresh.json, "nothing else moved");
        expect (! proc.canUndo() && proc.canRedo() && proc.redoName() == nameOf (tune), "then it can be redone");
        expect (proc.redo() && near (proc.value (tune), 12.0f) && proc.isModified(), "redo brings the change back");
        expect (! proc.canRedo() && ! proc.redo(), "and there is nothing more to redo");

        // ---- what counts as one step
        proc.endUndoGroup();
        proc.setValue (tune, 20.0f);
        proc.setValue (tune, 30.0f);
        proc.setValue (tune, 40.0f);
        expect (proc.undo() && near (proc.value (tune), 12.0f), "quick changes to one control are one step");
        expect (proc.redo() && near (proc.value (tune), 40.0f), "and come back as one");

        proc.endUndoGroup();
        proc.setValue (tune, 50.0f);
        proc.endUndoGroup();
        proc.setValue (tune, 60.0f);
        expect (proc.undo() && near (proc.value (tune), 50.0f) && proc.undo() && near (proc.value (tune), 40.0f),
                "changes made one after another are separate steps");
        proc.redo();
        proc.redo();

        proc.endUndoGroup();
        proc.setValue (tune, 70.0f);
        now += 799;
        proc.setValue (tune, 75.0f);
        now += 800;
        proc.setValue (tune, 80.0f);
        expect (proc.undo() && near (proc.value (tune), 75.0f), "a change made 0.8 s or more after the last one is a step of its own");
        expect (proc.undo() && near (proc.value (tune), 60.0f), "and one 0.799 s after it joins it");
        proc.redo();
        proc.redo();

        // a new change throws the redo list away
        proc.endUndoGroup();
        proc.undo();
        expect (proc.canRedo(), "after an undo there is something to redo");
        proc.setValue (cno::pid::Transpose, 3.0f);
        expect (! proc.canRedo() && proc.undoName() == nameOf (cno::pid::Transpose), "a new change replaces what could be redone");

        // two controls moved by one drag are one step
        proc.endUndoGroup();
        proc.setValue (cno::envParam (0, cno::EnvP::Decay), 1.5f);
        proc.setValue (cno::envParam (0, cno::EnvP::Sustain), 0.25f);
        expect (proc.undoName().contains (nameOf (cno::envParam (0, cno::EnvP::Decay))) && proc.undoName().contains (nameOf (cno::envParam (0, cno::EnvP::Sustain))),
                "two controls moved in the same moment are one step, named after both (" + proc.undoName() + ")");
        const float sustainDefault = cno::paramInfo (cno::envParam (0, cno::EnvP::Sustain)).def;
        expect (proc.undo() && near (proc.value (cno::envParam (0, cno::EnvP::Sustain)), sustainDefault)
                 && proc.undoName() == nameOf (cno::pid::Transpose), "and one undo takes both back");

        // what the host does is not part of it
        proc.endUndoGroup();
        const juce::String before = proc.undoName();
        const int version = proc.historyVersion();
        proc.param (cutoff).setValueNotifyingHost (0.9f);
        expect (proc.undoName() == before && proc.historyVersion() == version, "automation from the host is not recorded");

        // ---- the parts of a sound that are not parameters
        proc.initPatch();
        proc.endUndoGroup();
        {
            const Sound start (proc);
            cno::ModMatrix m = proc.patch().matrix;
            m.add (cno::ModSrc::Lfo1, cutoff, 0.5f, false);
            proc.holdUndoGroup (true);                  // a modulator is dragged onto a knob and dropped
            proc.setModMatrix (m);
            proc.holdUndoGroup (false);
            expect (proc.undoName() == "Modulation" && proc.patch().matrix.count == start.patch.matrix.count + 1, "a modulation route is a step");

            // dragging an amount calls this many times with the mouse held: still one step
            proc.holdUndoGroup (true);
            for (float amount : { 0.1f, 0.2f, 0.3f, 0.4f })
            {
                m.c[m.count - 1].amount = amount;
                proc.setModMatrix (m);
            }
            proc.holdUndoGroup (false);
            expect (proc.undo() && near (proc.patch().matrix.c[m.count - 1].amount, 0.5f), "a whole drag of a modulation amount is one step");
            expect (proc.undo() && Sound (proc).sameAs (start) && ! proc.isModified(), "and the route itself is the step before it");
            expect (proc.redo() && proc.redo() && near (proc.patch().matrix.c[m.count - 1].amount, 0.4f), "both come back");

            // a press that changes something at once and is then dragged on is still one step:
            // the shape gets a point where the mouse went down, and the point is then moved
            proc.endUndoGroup();
            const cno::LfoShape shapeBefore = proc.patch().lfos.shape[1];
            cno::LfoShape shape;
            shape.add (0.0f, 0.0f); shape.add (0.5f, 1.0f); shape.add (1.0f, 0.0f);
            proc.setLfoShape (1, shape);                // on the press ...
            proc.holdUndoGroup (true);                  // ... which the window hears about just after
            for (float x : { 0.4f, 0.3f, 0.25f })
            {
                shape.x[1] = x;
                shape.curve[1] = 0.5f;
                proc.setLfoShape (1, shape);
            }
            proc.holdUndoGroup (false);
            expect (proc.undoName() == "LFO 2 Shape" && proc.patch().lfos.shape[1].numPoints == 3
                     && near (proc.patch().lfos.shape[1].x[1], 0.25f), "an LFO shape is a step");
            expect (proc.undo() && proc.patch().lfos.shape[1].numPoints == shapeBefore.numPoints && proc.undoName() == "Modulation",
                    "a press that changes something and the drag that follows it are one step");
            proc.redo();

            // but a press some time after a change made without the mouse starts a new step
            proc.endUndoGroup();
            proc.setValue (tune, 3.0f);                 // the scroll wheel, say
            now += 61;                                  // (a press within 60 ms of a change belongs to it)
            proc.holdUndoGroup (true);
            proc.setValue (tune, 6.0f);
            proc.holdUndoGroup (false);
            expect (proc.undo() && near (proc.value (tune), 3.0f) && proc.undo() && near (proc.value (tune), 0.0f),
                    "a drag that comes after a turn of the wheel is a step of its own");

            proc.endUndoGroup();
            cno::FxRack order = proc.patch().fxRack;
            std::swap (order.slot[0], order.slot[3]);
            proc.setFxRack (order, "Move Distortion");
            expect (proc.undoName() == "Move Distortion", "so is the order of the effects");

            proc.endUndoGroup();
            proc.setMacroName (2, "GROWL");
            proc.endUndoGroup();
            proc.setPatchInfo ("Somebody", "Notes about it");
            const Sound edited (proc);

            for (int i = 0; i < 6; ++i)
                proc.undo();
            juce::String why;
            expect (Sound (proc).sameAs (start, &why) && ! proc.isModified(), "undoing every one of them gives the sound it started as (" + why + ")");
            expect (Sound (proc).json == start.json, "to the last digit");
            for (int i = 0; i < 6; ++i)
                proc.redo();
            expect (Sound (proc).sameAs (edited, &why) && Sound (proc).json == edited.json && proc.isModified(),
                    "and redoing them all gives the edited one (" + why + ")");
            expect (proc.patch().macroName[2] == "GROWL" && proc.patch().author == "Somebody", "names and notes included");
        }

        // ---- loading presets
        {
            proc.initPatch();
            proc.endUndoGroup();
            proc.setValue (tune, -33.0f);
            cno::ModMatrix m = proc.patch().matrix;
            m.add (cno::ModSrc::Velocity, cutoff, 0.3f, false);
            proc.endUndoGroup();
            proc.setModMatrix (m);
            const Sound unsaved (proc);
            expect (unsaved.modified, "a sound that has been worked on is modified");

            const int first = proc.presets.indexOf ("Wobble Bass", "Bass");
            expect (first >= 0 && proc.loadPreset (first).isEmpty(), "a preset loads over it");
            const Sound loaded (proc);
            expect (proc.undoName() == "Load Wobble Bass", "loading is a step, named after the preset (" + proc.undoName() + ")");

            juce::String why;
            expect (proc.undo() && Sound (proc).sameAs (unsaved, &why) && proc.isModified(), "undo brings the unsaved sound back whole (" + why + ")");
            expect (Sound (proc).json == unsaved.json, "to the last digit");
            expect (proc.redo() && Sound (proc).sameAs (loaded, &why) && ! proc.isModified() && proc.currentPresetIndex() == first,
                    "and redo loads the preset again, unmodified (" + why + ")");
            expect (Sound (proc).json == loaded.json, "to the last digit as well");

            // stepping through presets is one step back to where you started
            proc.undo();
            proc.stepPreset (1);
            proc.stepPreset (1);
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            const Sound last (proc);
            expect (proc.undo() && Sound (proc).sameAs (unsaved, &why) && proc.isModified(), "after browsing several presets one undo still brings the unsaved sound back (" + why + ")");
            expect (proc.redo() && Sound (proc).sameAs (last, &why), "and redo goes to the last one looked at (" + why + ")");

            // loading the preset that is already there changes nothing and adds no step
            const juce::String top = proc.undoName();
            const int versionNow = proc.historyVersion();
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            expect (proc.undoName() == top && proc.historyVersion() == versionNow, "loading the sound that is already there is not a step");

            // a preset that cannot be loaded leaves everything alone
            expect (proc.loadPreset (100000).isNotEmpty() && proc.undoName() == top, "a preset that does not load is not a step either");
        }

        // ---- samples and wavetables
        {
            const juce::File folder = root.getChildFile ("Audio");
            std::vector<float> tone ((size_t) kRate / 2);
            for (size_t i = 0; i < tone.size(); ++i)
                tone[i] = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 220.0f * (float) i / (float) kRate);
            const juce::File wav = folder.getChildFile ("Undo Test A2.wav");
            expect (writeWav (wav, tone, tone), "write a test sample");

            proc.loadPreset (proc.presets.indexOf ("Basic Sampler", "Templates"));
            proc.endUndoGroup();
            const Sound start (proc);
            const int rootId = cno::oscParam (0, cno::OscP::SmpRoot);
            expect (proc.importSample (0, wav).isEmpty() && near (proc.value (rootId), 57.0f, 0.5f), "a sample loads and brings its root note");
            expect (proc.undoName() == "Osc A Sample", "as one step (" + proc.undoName() + ")");
            juce::String why;
            expect (proc.undo() && Sound (proc).sameAs (start, &why) && proc.resources()->sample[0] != nullptr
                     && proc.patch().osc[0].sample == start.patch.osc[0].sample, "which undo takes back, root note and all (" + why + ")");
            expect (proc.redo() && proc.patch().osc[0].sample == Library::sampleReference (Library::sampleDir().getChildFile (wav.getFileName()))
                        && near (proc.value (rootId), 57.0f, 0.5f),
                    "and redo brings back");

            // a wavetable made in the editor
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            proc.endUndoGroup();
            const Sound saw (proc);
            TableDraft draft;
            draft.setShape (0, cno::wave::Shape::Square);
            const auto table = draft.build ("Drawn");
            expect (proc.applyUserTable (0, "  Drawn  ", table).isEmpty(), "a drawn wavetable can be given to an oscillator");
            expect (proc.patch().osc[0].table == "user:Drawn" && proc.patch().userTables.count ("Drawn") == 1
                     && proc.resources()->table[0] == table, "it is kept in the patch under its name, and is the one that plays");
            expect (proc.undoName() == "Osc A Wavetable" && proc.isModified(), "that is a step too");
            expect (proc.undo() && Sound (proc).sameAs (saw, &why) && proc.patch().userTables.empty()
                     && proc.resources()->table[0] != table, "undo takes the table out of the patch again (" + why + ")");
            expect (proc.redo() && proc.resources()->table[0] == table && proc.patch().userTables.count ("Drawn") == 1, "redo puts the very same table back");
            expect (proc.applyUserTable (0, "Nothing", {}).isNotEmpty() && proc.applyUserTable (7, "Drawn", table).isNotEmpty(), "nonsense is refused");

            // trying a table out changes the sound that is heard and nothing else
            const Sound withTable (proc);
            TableDraft silentDraft;
            silentDraft.setShape (0, cno::wave::Shape::Silence);
            const auto render = [&]
            {
                std::vector<float> l, r;
                host.run (40);
                host.noteOn (57);
                host.run (40, &l, &r);
                host.noteOff (57);
                host.run (200);
                return measure (l, r).peak;
            };
            const float normal = render();
            const juce::String top = proc.undoName();
            proc.previewTable (0, silentDraft.build ("Silent"));
            const float previewed = render();
            expect (normal > 0.01f && previewed < 1.0e-4f, "a table that is being tried out is the one that sounds");
            expect (Sound (proc).sameAs (withTable) && Sound (proc).json == withTable.json && proc.undoName() == top
                     && proc.resources()->table[0] == table, "while the patch, its wavetables and the undo list stay as they were");
            proc.previewTable (0, {});
            expect (render() > 0.01f, "and when the trial ends the oscillator plays its own table again");

            // the trial does not outlive a preset change
            proc.previewTable (0, silentDraft.build ("Silent"));
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            expect (render() > 0.01f, "loading a preset ends a trial");
        }

        // ---- saving, and the modified flag
        {
            proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass"));
            proc.endUndoGroup();
            proc.setValue (tune, 5.0f);
            proc.endUndoGroup();
            proc.setValue (tune, 9.0f);
            expect (proc.saveUserPreset ("Undo Save Test", "User", "").isEmpty() && ! proc.isModified(), "the edited sound saves");
            expect (proc.undo() && near (proc.value (tune), 5.0f) && proc.isModified(), "undoing past a save gives a modified sound");
            expect (proc.redo() && near (proc.value (tune), 9.0f) && ! proc.isModified(), "redoing back to what was saved gives the unmodified one");
            expect (proc.currentPatchName() == "Undo Save Test", "the name it was saved under stays");
            proc.undo();
            proc.undo();
            proc.undo();
            expect (proc.currentPatchName() != "Undo Save Test", "undoing the load before it goes back to the sound before");
        }

        // ---- limits
        {
            proc.initPatch();
            for (int i = 0; i < 150; ++i)
            {
                proc.endUndoGroup();
                proc.setValue (tune, (float) (i % 2 == 0 ? 10 + i / 4 : -10 - i / 4));
            }
            int steps = 0;
            while (proc.undo() && steps < 1000)
                ++steps;
            expect (steps == EditHistory::kMaxSteps, "the history keeps the last " + juce::String (EditHistory::kMaxSteps) + " steps (" + juce::String (steps) + ")");

            // a session coming back starts a new history
            proc.setValue (tune, 1.0f);
            expect (proc.canUndo(), "something to undo");
            juce::MemoryBlock state;
            proc.getStateInformation (state);
            proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (! proc.canUndo() && ! proc.canRedo() && near (proc.value (tune), 1.0f), "restoring a session empties the history and keeps the sound");
        }
    }

    // =========================================================================================
    // A/B compare
    // =========================================================================================
    {
        juce::uint32 now = 1000;
        Host host;
        auto& proc = host.proc;
        proc.setClockForTests ([&now] { return now; });
        const auto later = [&] { proc.endUndoGroup(); now += 5000; };
        juce::String why;

        expect (proc.compareSlot() == 0 && ! proc.hasOtherSound(), "A/B: a new instance plays A and has no B yet");
        proc.loadPreset (0);
        later();
        const Sound a0 (proc);
        proc.setValue (cutoff, 500.0f);
        later();
        const Sound a1 (proc);

        expect (proc.switchCompare() && proc.compareSlot() == 1 && proc.hasOtherSound(), "A/B: switching goes to B");
        expect (Sound (proc).sameAs (a1, &why) && proc.isModified() == a1.modified, "A/B: B starts as a copy of A, modified mark and all (" + why + ")");
        later();
        proc.setValue (tune, 30.0f);
        later();
        const Sound b1 (proc);
        expect (proc.switchCompare() && proc.compareSlot() == 0 && Sound (proc).sameAs (a1, &why), "A/B: back to A, as it was left (" + why + ")");
        later();
        expect (proc.switchCompare() && proc.compareSlot() == 1 && Sound (proc).sameAs (b1, &why), "A/B: and to B again, with its change (" + why + ")");
        expect (proc.undoName() == "Switch to B", "A/B: a switch is a step of undo, and says so (" + proc.undoName() + ")");
        later();

        expect (proc.undo() && proc.compareSlot() == 0 && Sound (proc).sameAs (a1, &why), "A/B: undoing a switch goes back to the side before (" + why + ")");
        expect (proc.undo() && proc.compareSlot() == 1 && Sound (proc).sameAs (b1, &why), "A/B: and the switch before that (" + why + ")");
        expect (proc.undo() && proc.compareSlot() == 1 && near (proc.value (tune), 0.0f) && near (proc.value (cutoff), 500.0f, 0.5f),
                "A/B: a change made on B is undone on B");
        expect (proc.undo() && proc.compareSlot() == 0 && ! proc.hasOtherSound() && Sound (proc).sameAs (a1, &why),
                "A/B: undoing the first switch leaves no B (" + why + ")");
        expect (proc.undo() && Sound (proc).sameAs (a0, &why), "A/B: and the change on A before it is undone on A (" + why + ")");
        for (int i = 0; i < 5; ++i)
            proc.redo();
        expect (proc.compareSlot() == 1 && Sound (proc).sameAs (b1, &why) && ! proc.canRedo(), "A/B: redo brings all of it back, ending on B (" + why + ")");
        later();

        proc.copyToOtherSide();
        expect (proc.undoName() == "Copy B to A", "A/B: copying is a step of undo, and says which way (" + proc.undoName() + ")");
        later();
        expect (proc.switchCompare() && proc.compareSlot() == 0 && Sound (proc).sameAs (b1, &why), "A/B: after Copy B to A, A is the same as B (" + why + ")");
        later();
        proc.undo();
        proc.undo();
        later();
        expect (proc.switchCompare() && proc.compareSlot() == 0 && Sound (proc).sameAs (a1, &why), "A/B: undoing the copy gives A its own sound back (" + why + ")");
        later();

        // a preset loads into the side that is playing; the other side keeps its sound
        proc.loadPreset (1);
        later();
        const Sound a2 (proc);
        expect (proc.switchCompare() && Sound (proc).sameAs (b1, &why), "A/B: a preset loads into the side playing, and the other keeps its sound (" + why + ")");
        later();
        proc.switchCompare();
        later();

        // the project keeps both sides, and which is playing
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        {
            Host second;
            second.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (second.proc.compareSlot() == 0 && second.proc.hasOtherSound() && Sound (second.proc).sameAs (a2, &why),
                    "A/B: a project brings back the side that was playing (" + why + ")");
            expect (second.proc.switchCompare() && Sound (second.proc).sameAs (b1, &why), "A/B: and the sound on the other side (" + why + ")");
        }
        proc.switchCompare();
        proc.getStateInformation (state);
        {
            Host third;
            third.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (third.proc.compareSlot() == 1 && Sound (third.proc).sameAs (b1, &why), "A/B: B too, when B was playing (" + why + ")");
        }

        // a project or preset saved before A/B has only A
        const Patch plain;
        const cno::ParamValues defaults;
        proc.applyState (plain.toVar (defaults.v), false);
        expect (proc.compareSlot() == 0 && ! proc.hasOtherSound(), "A/B: a project saved without a B comes back with A alone");
    }

    // A/B with imported wavetables. A switch used to write the other side out and read it back,
    // decoding each of its tables afresh, and the history, counting the old tables and the new
    // copies (and every table the two sounds hold anyway) against its limit, let go of the steps
    // before: with a 256-frame table on each oscillator, the first click left one step to undo.
    {
        juce::uint32 now = 1000;
        Host host;
        auto& proc = host.proc;
        proc.setClockForTests ([&now] { return now; });
        const auto later = [&] { proc.endUndoGroup(); now += 5000; };
        juce::String why;

        const auto fullTable = [] (cno::wave::Shape shape, const juce::String& name)
        {
            TableDraft draft;
            draft.duplicateFrame (0);
            draft.setShape (1, shape);
            draft.morph (TableDraft::kMaxFrames, false);
            return draft.build (name);
        };
        const auto playing = [&proc]
        {
            std::vector<const cno::Wavetable*> tables;
            for (const auto& t : proc.resources()->table)
                tables.push_back (t.get());
            return tables;
        };
        const auto stepsToUndo = [&proc]
        {
            int n = 0;
            while (n < EditHistory::kMaxSteps && proc.undo())
                ++n;
            for (int i = 0; i < n; ++i)
                proc.redo();
            return n;
        };

        proc.loadPreset (0);
        later();
        const int before = stepsToUndo();
        later();
        const Sound start (proc);

        for (int o = 0; o < cno::kNumOscs; ++o)
        {
            const juce::String name = "A" + juce::String (o);
            expect (proc.applyUserTable (o, name, fullTable (cno::wave::Shape::Saw, name)).isEmpty(), "(A: a 256-frame table on each oscillator)");
            later();
        }
        proc.setValue (cutoff, 500.0f);
        later();
        const Sound a (proc);
        const auto aTables = playing();

        expect (proc.switchCompare() && proc.compareSlot() == 1 && playing() == aTables,
                "A/B with imported tables: B starts with A's very tables, not copies of them decoded again");
        later();
        for (int o = 0; o < cno::kNumOscs; ++o)
        {
            const juce::String name = "B" + juce::String (o);
            expect (proc.applyUserTable (o, name, fullTable (cno::wave::Shape::Square, name)).isEmpty(), "(B: tables of its own)");
            later();
        }
        const Sound b (proc);
        const auto bTables = playing();

        bool kept = true;
        for (int i = 0; i < 5; ++i)
        {
            const bool toA = proc.compareSlot() == 1;
            kept = proc.switchCompare() && Sound (proc).sameAs (toA ? a : b, &why) && playing() == (toA ? aTables : bTables) && kept;
            later();
        }
        expect (kept && proc.compareSlot() == 0, "A/B with imported tables: switched back and forth, each side plays its very tables (" + why + ")");

        // 3 tables, Cutoff, the switch, B's 3 tables and 5 switches more
        const int steps = stepsToUndo() - before;
        expect (steps == 13, "A/B with imported tables: switching costs no step of undo (" + juce::String (steps) + " of 13 to go back through)");
        int back = 0;
        while (back < 13 && proc.undo())
            ++back;
        expect (back == 13 && proc.compareSlot() == 0 && ! proc.hasOtherSound() && Sound (proc).sameAs (start, &why),
                "A/B with imported tables: undo goes back through every switch to the sound before them (" + why + ")");
    }

    // =========================================================================================
    // Tuning
    // =========================================================================================
    {
        Host host;
        auto& proc = host.proc;
        const auto& nineteen = cno::builtInScales()[3];
        expect (proc.scaleName().isEmpty() && proc.keyMapName().isEmpty(), "tuning: a new instance plays twelve equal steps");
        expect (proc.setScale (nineteen.scl, nineteen.name).isEmpty() && proc.scaleName() == juce::String (nineteen.name),
                "tuning: a scale can be set (" + proc.scaleName() + ")");
        expect (proc.setScale ("not a scale", "Bad").isNotEmpty() && proc.scaleName() == juce::String (nineteen.name),
                "tuning: one that cannot be read is refused, and the scale stays");

        // A sound carries its tuning (docs/design-preset-tuning.md). A preset with none puts twelve
        // equal steps back, unless the player keeps theirs.
        const bool hadSettings = settings::file().exists();             // (the MIDI learn checks below expect none)
        // A preset that changes a tuning that is set says so, in one line that tells where to keep
        // one's own (the design note's "how loud the change is"); nothing else that loads does
        int notices = proc.loadNoticeCount();
        const auto told = [&] (const juce::String& tuningName)
        {
            const bool once = proc.loadNoticeCount() == notices + 1
                              && proc.loadNotice() == "Tuning: " + tuningName + " (from the preset). Lock your tuning in the TUNING menu.";
            notices = proc.loadNoticeCount();
            return once;
        };
        const auto toldNothing = [&] { const bool none = proc.loadNoticeCount() == notices; notices = proc.loadNoticeCount(); return none; };
        expect (proc.loadPreset (1).isEmpty() && proc.scaleName().isEmpty(), "tuning: a preset with no tuning puts twelve equal steps back");
        expect (told ("12 equal steps"), "tuning: ... and says so: \"" + proc.loadNotice() + "\"");
        const juce::String undoBefore = proc.undoName();
        expect (proc.setScale (nineteen.scl, nineteen.name).isEmpty() && proc.isModified() && proc.undoName() == undoBefore,
                "tuning: choosing a scale marks the sound changed, and is no step of undo (" + proc.undoName() + ")");
        expect (proc.saveUserPreset ("Nineteen Test", "Tuned", "").isEmpty(), "tuning: a sound in 19 equal steps can be saved");
        const juce::File tunedFile = Library::presetDir().getChildFile ("Tuned").getChildFile ("Nineteen Test" + PresetManager::fileExtension());
        juce::var written;
        expect (parseJsonFile (tunedFile, written, kMaxPresetBytes).wasOk() && written["tuning"]["scaleName"].toString() == juce::String (nineteen.name),
                "tuning: the saved file holds its tuning");
        const int tunedIndex = proc.presets.indexOf ("Nineteen Test", "Tuned");
        expect (proc.loadPreset (1).isEmpty() && proc.scaleName().isEmpty(), "tuning: another preset with none plays twelve equal steps again");
        expect (told ("12 equal steps"), "tuning: ... and says so again");
        expect (proc.loadPreset (1).isEmpty() && toldNothing(), "tuning: a preset that leaves twelve equal steps as they are says nothing");
        proc.setValue (cno::pid::MasterTune, 3.0f);                    // (presets loaded one after another are one step: a turn
        proc.endUndoGroup();                                            //  of a knob in between makes the next load a step of its own)
        expect (tunedIndex >= 0 && proc.loadPreset (tunedIndex).isEmpty() && proc.scaleName() == juce::String (nineteen.name),
                "tuning: loading the saved preset brings its tuning back");
        expect (toldNothing(), "tuning: ... and says nothing where the tuning was the usual one (it is the preset's, as the button shows)");
        const juce::String undoing = proc.undoName();
        const bool undone = proc.undo();
        const juce::String afterUndo = proc.scaleName();
        expect (undone && afterUndo.isEmpty() && proc.redo() && proc.scaleName() == juce::String (nineteen.name),
                "tuning: undo of that load puts the tuning before it back, and redo the preset's (undid \"" + undoing + "\": "
                + (afterUndo.isEmpty() ? juce::String ("12 equal steps") : afterUndo) + ")");
        expect (toldNothing(), "tuning: undo and redo of a load say nothing");

        const auto& pythagorean = cno::builtInScales()[1];
        CnoidalProcessor::setKeepsTuning (true);
        expect (proc.setScale (pythagorean.scl, pythagorean.name).isEmpty() && proc.loadPreset (tunedIndex).isEmpty()
                 && proc.scaleName() == juce::String (pythagorean.name),
                "tuning: with \"keep my tuning\" on, a preset in another tuning plays in the player's");
        proc.initPatch();
        expect (proc.loadPreset (1).isEmpty() && proc.scaleName() == juce::String (pythagorean.name),
                "tuning: ... and so do a preset with none and Init");
        expect (toldNothing(), "tuning: ... and nothing is said, as nothing changed");
        CnoidalProcessor::setKeepsTuning (false);

        expect (proc.loadPreset (tunedIndex).isEmpty() && proc.switchCompare() && proc.compareSlot() == 1 && proc.scaleName() == juce::String (nineteen.name),
                "tuning: B starts as a copy of A, its tuning too");
        expect (told (nineteen.name), "tuning: with it off, a preset in another tuning than the player's says so, and the switch to B nothing: \""
                                          + proc.loadNotice() + "\"");
        expect (proc.loadPreset (1).isEmpty() && proc.scaleName().isEmpty() && proc.switchCompare() && proc.compareSlot() == 0
                 && proc.scaleName() == juce::String (nineteen.name),
                "tuning: A and B each keep their own");
        expect (told ("12 equal steps"), "tuning: ... and there the preset with none says so, and the switch back to A nothing");
        {
            const Patch untuned;
            const cno::ParamValues defaults;
            expect (proc.loadSound (untuned.toVar (defaults.v), "ASK").isEmpty() && proc.scaleName() == juce::String (nineteen.name),
                    "tuning: a sound from ASK plays in the tuning that is set");
            expect (toldNothing(), "tuning: ... and says nothing");

            juce::MemoryBlock tunedState;
            proc.getStateInformation (tunedState);
            Host second;
            second.proc.setStateInformation (tunedState.getData(), (int) tunedState.getSize());
            expect (second.proc.scaleName() == juce::String (nineteen.name), "tuning: the project keeps the sound's tuning");

            // a project saved before sounds carried a tuning kept it beside the sound, in "session"
            juce::var old = untuned.toVar (defaults.v), session (new juce::DynamicObject()), tuning (new juce::DynamicObject());
            tuning.getDynamicObject()->setProperty ("scale", juce::String (pythagorean.scl));
            tuning.getDynamicObject()->setProperty ("scaleName", juce::String (pythagorean.name));
            session.getDynamicObject()->setProperty ("tuning", tuning);
            old.getDynamicObject()->setProperty ("session", session);
            Host third;
            expect (third.proc.applyState (old, false).isEmpty() && third.proc.scaleName() == juce::String (pythagorean.name),
                    "tuning: a project saved before sounds carried a tuning still has it");

            // ... and so do both sides of its A/B, whichever was playing: the tuning was the project's,
            // so the side kept for later played in it too. Saved and opened again, it still does.
            for (const char* playing : { "A", "B" })
            {
                juce::var withAB = untuned.toVar (defaults.v), abSession (new juce::DynamicObject()), compare (new juce::DynamicObject());
                juce::var other = untuned.toVar (defaults.v);
                other.getDynamicObject()->setProperty ("name", "The Other Side");
                compare.getDynamicObject()->setProperty ("playing", playing);
                compare.getDynamicObject()->setProperty ("other", other);
                abSession.getDynamicObject()->setProperty ("tuning", tuning);
                abSession.getDynamicObject()->setProperty ("compare", compare);
                withAB.getDynamicObject()->setProperty ("session", abSession);
                const auto scaleOf = [] (CnoidalProcessor& p) { return p.scaleName().isEmpty() ? juce::String ("12 equal steps") : p.scaleName(); };

                Host fourth;
                const bool restored = fourth.proc.applyState (withAB, false).isEmpty() && fourth.proc.compareSlot() == (juce::String (playing) == "B" ? 1 : 0)
                                      && fourth.proc.scaleName() == juce::String (pythagorean.name);
                juce::MemoryBlock savedAgain;
                fourth.proc.getStateInformation (savedAgain);          // (saved before the other side has been played)
                const bool switched = fourth.proc.switchCompare();
                expect (restored && switched && fourth.proc.scaleName() == juce::String (pythagorean.name),
                        juce::String ("tuning: ... and with A/B, playing ") + playing + ", the other side plays in it too (" + scaleOf (fourth.proc) + ")");

                Host fifth;
                fifth.proc.setStateInformation (savedAgain.getData(), (int) savedAgain.getSize());
                const juce::String first = scaleOf (fifth.proc);
                expect (fifth.proc.switchCompare() && first == juce::String (pythagorean.name) && fifth.proc.scaleName() == juce::String (pythagorean.name),
                        juce::String ("tuning: ... and once that project is saved and opened again, both sides still do (") + first + ", then "
                            + scaleOf (fifth.proc) + ")");
            }

            Patch broken;
            broken.tuning = { "! nothing but a comment\n", "Broken", {}, {} };
            expect (third.proc.applyState (broken.toVar (defaults.v), true).isEmpty() && third.proc.scaleName().isEmpty()
                     && third.proc.patch().tuning.isUsual(),
                    "tuning: one that cannot be played is let go, and the keys play twelve equal steps");
        }
        tunedFile.deleteFile();
        proc.presets.rescan();
        if (! hadSettings)
            settings::file().deleteFile();
        proc.setScale (nineteen.scl, nineteen.name);

        const juce::File kbm = root.getChildFile ("White keys.kbm"), scl = root.getChildFile ("Seven.scl"), other = root.getChildFile ("notes.txt");
        kbm.replaceWithText ("! white keys\n12\n0\n127\n60\n69\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n");
        scl.replaceWithText ("Seven\n 7\n200.0\n400.0\n500.0\n700.0\n900.0\n1100.0\n2/1\n");
        other.replaceWithText ("hello");
        expect (proc.loadTuningFile (scl).isEmpty() && proc.loadTuningFile (kbm).isEmpty()
                 && proc.scaleName() == "Seven" && proc.keyMapName() == "White keys",
                "tuning: a scale and a keyboard mapping are loaded from files, and named after them");
        expect (proc.loadTuningFile (other).isNotEmpty() && proc.scaleName() == "Seven", "tuning: a file that is neither is refused");

        juce::MemoryBlock state;
        proc.getStateInformation (state);
        {
            Host second;
            second.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (second.proc.scaleName() == "Seven" && second.proc.keyMapName() == "White keys", "tuning: the project keeps the scale and the mapping");
        }

        proc.resetKeyMap();
        expect (proc.scaleName() == "Seven" && proc.keyMapName().isEmpty(), "tuning: the mapping goes back to the usual one on its own");
        proc.resetScale();
        expect (proc.scaleName().isEmpty(), "tuning: and the scale to twelve equal steps");
        proc.setStateInformation (state.getData(), (int) state.getSize());
        const Patch plain;
        const cno::ParamValues defaults;
        proc.applyState (plain.toVar (defaults.v), false);
        expect (proc.scaleName().isEmpty() && proc.keyMapName().isEmpty(), "tuning: a project saved without one plays twelve equal steps");

        // The changed mark after a change that is no step of undo: the change stays through undo
        // and redo of the steps around it, and so does the mark. (It was taken from the step put
        // back: after a save, a scale chosen, then an undo and a redo showed the sound unchanged.)
        {
            Host fresh;
            auto& p = fresh.proc;
            const auto mark = [&]
            {
                return juce::String (p.isModified() ? "changed" : "unchanged") + ", " + (p.scaleName().isEmpty() ? juce::String ("12 equal steps") : p.scaleName())
                     + (p.keyMapName().isEmpty() ? juce::String() : ", mapped by " + p.keyMapName());
            };
            p.setValue (tune, 1.0f);
            p.endUndoGroup();
            expect (p.saveUserPreset ("Changed Mark", "Tuned", "").isEmpty() && ! p.isModified(), "(saved: unchanged)");
            expect (p.setScale (nineteen.scl, nineteen.name).isEmpty() && p.isModified(), "(a scale chosen: changed)");
            bool wentBack = p.undo();
            juce::String between = mark();
            bool cameBack = p.redo();
            expect (wentBack && cameBack && p.isModified() && p.scaleName() == juce::String (nineteen.name),
                    "changed mark: a scale chosen after a save stays marked through an undo and a redo of the step before it (" + between + ", then " + mark() + ")");

            // with the step on the redo side when the change is made
            p.setValue (tune, 2.0f);
            p.endUndoGroup();
            wentBack = p.undo();
            expect (wentBack && p.saveUserPreset ("Changed Mark", "Tuned", "").isEmpty() && ! p.isModified(), "(undone, then saved: unchanged)");
            expect (p.loadTuningFile (kbm).isEmpty() && p.isModified(), "(a keyboard mapping from a file: changed)");
            cameBack = p.redo();
            between = mark();
            wentBack = p.undo();
            expect (cameBack && wentBack && p.isModified() && p.keyMapName() == "White keys",
                    "changed mark: so does a keyboard mapping chosen with a step still to redo, through the redo and an undo (" + between + ", then " + mark() + ")");

            // A control let go after an undo made while it was held: no step of its own (the sound
            // changed under it), but what it moved stays through undo and redo all the same
            p.setValue (tune, 3.0f);
            p.endUndoGroup();
            expect (p.saveUserPreset ("Changed Mark", "Tuned", "").isEmpty() && ! p.isModified(), "(saved again: unchanged)");
            auto& knob = p.param (cutoff);
            const float cutoffSaved = p.value (cutoff);
            knob.beginChangeGesture();
            knob.setValueNotifyingHost (knob.getValue() * 0.8f);
            wentBack = p.undo();                                      // (Cmd-Z while the knob is held)
            knob.setValueNotifyingHost (knob.getValue() * 0.8f);
            knob.endChangeGesture();
            between = mark();
            cameBack = p.redo();
            expect (wentBack && cameBack && ! near (p.value (cutoff), cutoffSaved, 1.0f) && p.isModified(),
                    "changed mark: and so does a control let go after an undo made while it was held (" + between + ", then " + mark() + ")");
            Library::presetDir().getChildFile ("Tuned").deleteRecursively();
            p.presets.rescan();
        }
        for (const auto& f : { kbm, scl, other })
            f.deleteFile();
    }

    // =========================================================================================
    // Copy and paste of a module
    // =========================================================================================
    {
        juce::uint32 now = 1000;
        Host host;
        auto& proc = host.proc;
        proc.setClockForTests ([&now] { return now; });
        const auto later = [&] { proc.endUndoGroup(); now += 5000; };
        using M = CnoidalProcessor::Module;
        juce::String why;
        const auto sameParams = [&] (CnoidalProcessor& p, int first, int other, int count)
        {
            for (int i = 0; i < count; ++i)
                if (! juce::exactlyEqual (p.value (first + i), p.value (other + i)))
                    return false;
            return true;
        };
        const auto sameShape = [] (const cno::LfoShape& a, const cno::LfoShape& b)
        {
            if (a.numPoints != b.numPoints) return false;
            for (int i = 0; i < a.numPoints; ++i)
                if (! juce::exactlyEqual (a.x[i], b.x[i]) || ! juce::exactlyEqual (a.y[i], b.y[i]) || ! juce::exactlyEqual (a.curve[i], b.curve[i]))
                    return false;
            return true;
        };
        const auto samePattern = [] (const cno::SeqPattern& a, const cno::SeqPattern& b)
        {
            for (int i = 0; i < cno::kMaxSeqSteps; ++i)
                if (! juce::exactlyEqual (a.value[i], b.value[i]) || ! juce::exactlyEqual (a.chance[i], b.chance[i]) || a.slide[i] != b.slide[i])
                    return false;
            return true;
        };

        // a sound whose Osc A, Filter 1, Env 2, LFO 2, Seq 1 and reverb are set apart from the rest
        const juce::String otherTable = "factory:" + juce::String (cno::factoryTableInfo (cno::numFactoryTables() - 1).name);
        proc.setValue (cno::oscParam (0, cno::OscP::Level), 0.3f);
        proc.setValue (cno::oscParam (0, cno::OscP::Semi), 7.0f);
        proc.setValue (cno::oscParam (0, cno::OscP::UniVoices), 5.0f);
        proc.setOscTable (0, otherTable);
        proc.setValue (cno::filterParam (0, cno::FltP::Cutoff), 321.0f);
        proc.setValue (cno::filterParam (0, cno::FltP::Type), (float) cno::FilterType::BP24);
        proc.setValue (cno::envParam (1, cno::EnvP::Attack), 0.8f);
        proc.setValue (cno::lfoParam (1, cno::LfoP::Rate), 3.5f);
        cno::LfoShape shape;
        shape.add (0.0f, 0.2f); shape.add (0.3f, 1.0f, 0.5f); shape.add (1.0f, 0.0f);
        proc.setLfoShape (1, shape);
        cno::SeqPattern pattern = cno::SeqPattern::blank();
        pattern.value[0] = 0.5f; pattern.value[3] = -0.25f; pattern.chance[1] = 0.5f; pattern.slide[2] = true;
        proc.setSeqPattern (0, pattern);
        proc.setValue (cno::pid::ReverbMix, 0.7f);
        cno::ModMatrix routes = proc.patch().matrix;
        routes.add (cno::ModSrc::Lfo1, cno::oscParam (0, cno::OscP::Level), 0.25f, false, cno::ModSrc::None);
        proc.setModMatrix (routes);
        later();
        const Sound start (proc);
        const juce::String lastStep = proc.undoName();

        // copying changes nothing, and the clip says what it holds
        const juce::String oscA = proc.copyModule (M::Osc, 0);
        M kind = M::Fx;
        int index = -1;
        expect (CnoidalProcessor::readModuleClip (oscA, kind, index) && kind == M::Osc && index == 0, "copy: the clip says it holds Osc A");
        expect (Sound (proc).sameAs (start, &why) && proc.undoName() == lastStep, "copy: copying changes nothing and is no step (" + why + ")");
        expect (! CnoidalProcessor::readModuleClip ("Osc A", kind, index)
                 && ! CnoidalProcessor::readModuleClip ("{\"module\": {\"kind\": \"osc\", \"index\": 0}}", kind, index)
                 && ! CnoidalProcessor::readModuleClip (oscA.replace ("\"index\": 0", "\"index\": 9"), kind, index)
                 && proc.copyModule (M::Osc, 3).isEmpty(),
                "copy: other text, a clip that is not from Cnoidal, and a module that does not exist are none");

        // an oscillator into another: every control, and its wavetable; one step of undo
        expect (proc.pasteModule (M::Osc, 2, oscA).isEmpty(), "paste: Osc A goes into Osc C");
        expect (sameParams (proc, cno::oscParam (2, 0), cno::oscParam (0, 0), cno::OscP::Count) && proc.patch().osc[2].table == otherTable,
                "paste: Osc C now has every setting of Osc A, and its wavetable");
        expect (proc.resources()->table[2] != nullptr && proc.resources()->table[2]->name() == proc.resources()->table[0]->name(),
                "paste: and plays it");
        {
            const Sound after (proc);
            bool alone = proc.patch().osc[1].table == start.patch.osc[1].table;
            for (int i = 0; i < cno::OscP::Count; ++i)
                alone = alone && juce::exactlyEqual (after.norm[(size_t) cno::oscParam (1, i)], start.norm[(size_t) cno::oscParam (1, i)]);
            expect (alone, "paste: Osc B is left alone");
        }
        expect (proc.patch().matrix.count == start.patch.matrix.count, "paste: routes stay where they were");
        expect (proc.undoName() == "Paste into Osc C" && proc.isModified(), "paste: it is a step of undo, and says so (" + proc.undoName() + ")");
        const Sound pasted (proc);
        expect (proc.undo() && Sound (proc).sameAs (start, &why), "paste: undo takes all of it back (" + why + ")");
        expect (proc.redo() && Sound (proc).sameAs (pasted, &why), "paste: redo brings it back (" + why + ")");
        later();

        // a filter, an envelope, an LFO with its shape, a sequencer with its pattern
        expect (proc.pasteModule (M::Filter, 1, proc.copyModule (M::Filter, 0)).isEmpty()
                 && sameParams (proc, cno::filterParam (1, 0), cno::filterParam (0, 0), cno::FltP::Count),
                "paste: Filter 1 into Filter 2");
        later();
        expect (proc.pasteModule (M::Env, 3, proc.copyModule (M::Env, 1)).isEmpty()
                 && sameParams (proc, cno::envParam (3, 0), cno::envParam (1, 0), cno::EnvP::Count),
                "paste: Env 2 into Env 4");
        later();
        expect (proc.pasteModule (M::Lfo, 3, proc.copyModule (M::Lfo, 1)).isEmpty()
                 && sameParams (proc, cno::lfoParam (3, 0), cno::lfoParam (1, 0), cno::LfoP::Count)
                 && sameShape (proc.patch().lfos.shape[3], shape),
                "paste: LFO 2 into LFO 4, with its shape");
        later();
        expect (proc.pasteModule (M::Seq, 1, proc.copyModule (M::Seq, 0)).isEmpty()
                 && sameParams (proc, cno::seqParam (1, 0), cno::seqParam (0, 0), cno::SeqP::Count)
                 && samePattern (proc.patch().lfos.seq[1], pattern),
                "paste: Seq 1 into Seq 2, with its pattern");
        later();
        const int steps = proc.historyVersion();
        expect (proc.pasteModule (M::Seq, 1, proc.copyModule (M::Seq, 1)).isEmpty() && proc.historyVersion() == steps,
                "paste: a module pasted onto itself changes nothing and is no step");

        // what does not fit is refused, and nothing moves
        const Sound beforeRefusals (proc);
        const juce::String reverb = proc.copyModule (M::Fx, cno::Fx::Reverb);
        expect (proc.pasteModule (M::Fx, cno::Fx::Delay, reverb).isNotEmpty(), "paste: a reverb does not go into the delay");
        expect (proc.pasteModule (M::Filter, 0, oscA).isNotEmpty(), "paste: an oscillator does not go into a filter");
        expect (proc.pasteModule (M::Osc, 0, "{ \"module\": 3 }").isNotEmpty() && proc.pasteModule (M::Osc, 5, oscA).isNotEmpty(),
                "paste: nor does anything that is not a module, nor into a module that does not exist");
        expect (Sound (proc).sameAs (beforeRefusals, &why) && proc.historyVersion() == steps, "paste: a refusal changes nothing (" + why + ")");

        // into another instance: an effect, and an oscillator playing a wavetable of its own
        Host second;
        expect (second.proc.pasteModule (M::Fx, cno::Fx::Reverb, reverb).isEmpty() && juce::exactlyEqual (second.proc.value (cno::pid::ReverbMix), 0.7f),
                "paste: a reverb copied in one instance goes into another's reverb");

        // every effect, the rack's newer ones (whose settings come after the sequencers) too: each
        // of its settings, moved to the top of its range, arrives in the other instance
        {
            Host from, to;
            juce::StringArray lost;
            for (int fx = 0; fx < cno::Fx::Count; ++fx)
            {
                const int first = cno::fxOnParam (fx), count = cno::fxParamCount (fx);
                for (int i = 0; i < count; ++i)
                    from.proc.setValue (first + i, cno::paramInfo (first + i).max);
                const juce::String error = to.proc.pasteModule (M::Fx, fx, from.proc.copyModule (M::Fx, fx));
                int arrived = 0;
                for (int i = 0; i < count; ++i)
                    arrived += juce::exactlyEqual (to.proc.value (first + i), from.proc.value (first + i)) ? 1 : 0;
                if (error.isNotEmpty() || count < 2 || arrived != count)
                    lost.add (juce::String (cno::fxName (fx)) + " " + juce::String (arrived) + "/" + juce::String (count) + (error.isNotEmpty() ? " (" + error + ")" : juce::String()));
            }
            expect (lost.isEmpty(), "paste: every effect's settings go into another instance's same effect (" + lost.joinIntoString (", ") + ")");
        }
        TableDraft draft;
        draft.setShape (0, cno::wave::Shape::Square);
        expect (proc.applyUserTable (0, "Mine", draft.build ("Mine")).isEmpty(), "(Osc A plays a drawn table)");

        // with a drawn table in the sound, every module copies, and its clip holds the table only
        // if it is the oscillator that plays it (Env 4, LFO 4 and the effects from Chorus on once
        // took the host down here)
        {
            juce::StringArray wrong;
            for (const M copied : { M::Osc, M::Filter, M::Env, M::Lfo, M::Seq, M::Fx })
                for (int i = 0; i < CnoidalProcessor::moduleCount (copied); ++i)
                {
                    const juce::String text = proc.copyModule (copied, i);
                    const juce::var clip = juce::JSON::parse (text);
                    const auto* tables = clip["tables"].getDynamicObject();
                    const int kept = tables != nullptr ? tables->getProperties().size() : 0;
                    const int plays = copied == M::Osc && proc.patch().osc[i].table == "user:Mine" ? 1 : 0;
                    M read = M::Osc;
                    int at = -1;
                    if (! CnoidalProcessor::readModuleClip (text, read, at) || read != copied || at != i || kept != plays)
                        wrong.add (CnoidalProcessor::moduleName (copied, i) + " (" + juce::String (kept) + " tables)");
                }
            expect (wrong.isEmpty(), "copy: with a drawn table playing, every module copies, keeping the table only for its oscillator ("
                                         + wrong.joinIntoString (", ") + ")");
        }

        const juce::String drawn = proc.copyModule (M::Osc, 0);
        expect (proc.pasteModule (M::Osc, 1, drawn).isEmpty() && proc.patch().osc[1].table == "user:Mine" && proc.patch().userTables.size() == 1,
                "paste: in its own instance, a drawn table is the one already there, though the clipboard holds it at 16 bits");
        TableDraft otherDraft;
        otherDraft.setShape (0, cno::wave::Shape::Saw);
        expect (second.proc.applyUserTable (1, "Mine", otherDraft.build ("Mine")).isEmpty(), "(and the other instance's Osc B plays another of the same name)");
        const auto theirs = second.proc.patch().userTables.at ("Mine");
        expect (second.proc.pasteModule (M::Osc, 0, drawn).isEmpty() && second.proc.patch().osc[0].table == "user:Mine 2"
                 && second.proc.patch().osc[1].table == "user:Mine" && second.proc.patch().userTables.at ("Mine") == theirs,
                "paste: a drawn table comes along, under a name of its own where the name is taken");
        expect (second.proc.pasteModule (M::Osc, 2, drawn).isEmpty() && second.proc.patch().osc[2].table == "user:Mine 2"
                 && second.proc.patch().userTables.size() == 2,
                "paste: and the same table pasted again is the one already there");
        juce::MemoryBlock state;
        second.proc.getStateInformation (state);
        {
            Host third;
            third.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (third.proc.patch().osc[0].table == "user:Mine 2" && third.proc.resources()->table[0] != nullptr,
                    "paste: the pasted table is saved with the project");
        }
    }

    // =========================================================================================
    // MIDI learn
    // =========================================================================================
    {
        auto& map = ControllerMap::shared();
        expect (map.isEmpty() && ! settings::file().exists(), "no controllers are assigned to begin with, and no settings file is made");
        expect (! ControllerMap::canLearn (64) && ! ControllerMap::canLearn (0) && ! ControllerMap::canLearn (123)
                 && ! ControllerMap::canLearn (6) && ! ControllerMap::canLearn (98) && ! ControllerMap::canLearn (-1) && ! ControllerMap::canLearn (128)
                 && ControllerMap::canLearn (1) && ControllerMap::canLearn (7) && ControllerMap::canLearn (21) && ControllerMap::canLearn (74),
                "the pedal, bank select, data entry and channel mode messages cannot be learned; the rest can");

        juce::uint32 now = 1000;                                // (as above, made before the host)
        Host host;
        auto& proc = host.proc;
        proc.setClockForTests ([&now] { return now; });
        proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
        host.run (4);

        // ---- learning
        proc.learnController (cutoff);
        expect (proc.learningParam() == cutoff, "learning waits for a controller");
        host.controller (64, 127);                              // the pedal is not a candidate
        host.run (1);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff && map.isEmpty(), "the sustain pedal is not taken");

        const float cutoffBefore = proc.value (cutoff);
        const int learnsBefore = proc.learnCount();
        host.controller (21, 100);
        host.run (1);
        expect (near (proc.engine().params().v[cutoff], cutoffBefore, 0.5f), "the movement that teaches does not move the parameter");
        proc.serviceControllers();
        expect (proc.learningParam() < 0 && map.controllerFor (cutoff) == 21 && map.paramFor (21) == cutoff, "the first controller that moves is assigned");
        expect (proc.learnCount() == learnsBefore + 1 && proc.lastLearnedController() == 21 && proc.lastLearnedParam() == cutoff, "and the panel can say so");
        expect (settings::controllers().count (21) == 1 && settings::controllers()[21] == juce::String (cno::paramInfo (cutoff).id),
                "the assignment is written to the settings");

        // ---- moving
        const float top = cno::paramInfo (cutoff).max;
        proc.endUndoGroup();
        host.controller (21, 127);
        host.run (1);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f) && near (proc.value (cutoff), cutoffBefore, 0.5f),
                "a learned controller is heard in the same block, before the parameter has been told");
        {
            const juce::var early = proc.stateToVar (false);
            expect (near ((float) (double) early["params"][juce::Identifier (cno::paramInfo (cutoff).id)], top, 1.0f),
                    "a state saved in that moment already has the new value");
        }
        host.run (3);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f), "and stays put in the blocks that follow");
        proc.serviceControllers();
        expect (near (proc.value (cutoff), top, 1.0f) && proc.isModified(), "then the parameter follows, and the sound counts as modified");
        host.run (2);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f), "with nothing jumping when it does");

        host.controller (21, 0);
        host.controller (21, 64);
        host.run (1);
        proc.serviceControllers();
        const float middle = cno::paramInfo (cutoff).toValue (64.0f / 127.0f);
        expect (near (proc.value (cutoff), middle, middle * 0.001f), "of several movements in one block the last one counts");

        // the move is one undo step once the controller has come to rest
        expect (proc.undoName() != nameOf (cutoff), "while the controller is still moving nothing is recorded yet");
        now += 399;
        proc.serviceControllers();
        expect (proc.undoName() != nameOf (cutoff), "nor after 0.399 s without a move");
        now += 1;
        proc.serviceControllers();
        expect (proc.undoName() == nameOf (cutoff), "a controller that has been still for 0.4 s has come to rest and leaves one step (" + proc.undoName() + ")");
        host.controller (21, 20);
        host.run (1);
        proc.serviceControllers();
        now += 450;
        proc.serviceControllers();
        expect (proc.undo() && near (proc.value (cutoff), cutoffBefore, 0.5f), "however often it moved in between: undo goes back to where the knob was before");
        proc.redo();

        // undo straight after a move, before the controller has come to rest
        {
            const float rested = proc.value (cutoff);
            host.controller (21, 90);
            host.run (1);
            proc.serviceControllers();
            const bool moved = ! near (proc.value (cutoff), rested, 0.5f);
            expect (moved && proc.undo() && near (proc.value (cutoff), rested, 0.5f),
                    "undo straight after a controller has moved takes that move back");
            host.run (2);
            expect (near (proc.engine().params().v[cutoff], rested, 0.5f), "and the sound goes back with it");
            expect (proc.redo() && ! near (proc.value (cutoff), rested, 0.5f) && ! proc.canRedo(), "redo brings the move back");
        }

        // ---- switches and lists
        const int filterOn = cno::filterParam (1, cno::FltP::On), filterType = cno::filterParam (0, cno::FltP::Type);
        map.assign (22, filterOn);
        map.assign (23, filterType);
        host.controller (22, 127);
        host.controller (23, 127);
        host.run (1);
        proc.serviceControllers();
        expect (proc.value (filterOn) > 0.5f && juce::roundToInt (proc.value (filterType)) == cno::FilterType::Count - 1,
                "a switch goes on at the top of the controller's travel, and a list reaches its last entry");
        host.controller (22, 0);
        host.controller (23, 0);
        host.run (1);
        proc.serviceControllers();
        expect (proc.value (filterOn) < 0.5f && juce::roundToInt (proc.value (filterType)) == 0, "and off, and the first entry, at the bottom");

        // ---- one controller, one parameter
        map.assign (21, tune);
        expect (map.controllerFor (cutoff) < 0 && map.controllerFor (tune) == 21, "teaching a controller something new takes it away from the old parameter");
        map.assign (30, tune);
        expect (map.paramFor (21) < 0 && map.controllerFor (tune) == 30, "and a parameter follows only the controller it learned last");
        map.assign (64, tune);
        map.assign (31, -5);
        map.assign (31, cno::kNumParams);
        expect (map.controllerFor (tune) == 30 && map.paramFor (31) < 0, "assignments that make no sense are ignored");

        // ---- the mod wheel still works when it has not been taught anything, and a learned controller no longer reaches the engine
        {
            cno::ModMatrix m;
            m.add (cno::ModSrc::ModWheel, cutoff, 1.0f, false);
            proc.setModMatrix (m);
            proc.setValue (cutoff, 200.0f);
            const auto brightness = [&]
            {
                std::vector<float> l, r;
                host.noteOn (45);
                host.run (60, &l, &r);
                host.noteOff (45);
                host.run (200);
                double diff = 0.0;
                for (size_t i = 1; i < l.size(); ++i) diff += std::abs (l[i] - l[i - 1]);
                return (float) diff;
            };
            host.controller (1, 0);
            host.run (20);
            const float dark = brightness();
            host.controller (1, 127);
            host.run (20);
            const float bright = brightness();
            expect (bright > dark * 1.5f, "the mod wheel modulates as before while nothing has learned it");

            host.controller (1, 0);
            host.run (20);
            map.assign (1, cno::pid::BendUp);                  // something that is not heard while no bend is applied
            host.controller (1, 127);
            host.run (20);
            proc.serviceControllers();
            const float taught = brightness();
            expect (taught < dark * 1.2f && near (proc.value (cno::pid::BendUp), cno::paramInfo (cno::pid::BendUp).max, 0.01f),
                    "once it has been taught a parameter it moves that, and is no longer the Mod Wheel source");
            map.forget (cno::pid::BendUp);
            proc.setValue (cno::pid::BendUp, cno::paramInfo (cno::pid::BendUp).def);
        }

        // ---- MPE: controller 74 belongs to the fingers
        proc.setValue (cno::pid::MpeOn, 1.0f);
        host.run (1);
        proc.learnController (cutoff);
        host.controller (74, 90);
        host.run (1);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff && map.paramFor (74) < 0, "with MPE on, controller 74 is the slide and is not learned");
        proc.learnController (-1);
        expect (proc.learningParam() < 0, "learning can be cancelled");
        proc.setValue (cno::pid::MpeOn, 0.0f);
        host.run (1);

        // a controller that moves when nothing is being taught is not remembered for later
        host.controller (40, 100);
        host.run (1);
        proc.learnController (cutoff);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff, "a controller that moved before learning began does not count");
        proc.learnController (-1);

        // ---- every instance follows the same assignments, and they survive a restart
        map.assign (21, cutoff);
        {
            Host other;
            other.proc.loadPreset (other.proc.presets.indexOf ("Basic Saw", "Templates"));
            other.controller (21, 127);
            other.run (1);
            other.proc.serviceControllers();
            expect (near (other.proc.value (cutoff), top, 1.0f), "another instance follows the same controller");
        }
        map.reload();
        expect (map.controllerFor (cutoff) == 21 && map.controllerFor (tune) == 30 && map.controllerFor (filterOn) == 22,
                "the assignments read back from the settings file are the same");

        // a settings file with nonsense in it does no harm
        {
            const juce::File file = settings::file();
            juce::var all = juce::JSON::parse (file.loadFileAsString());
            auto* bad = new juce::DynamicObject();
            bad->setProperty ("21", juce::String (cno::paramInfo (cutoff).id));
            bad->setProperty ("64", juce::String (cno::paramInfo (tune).id));
            bad->setProperty ("25", "no_such_parameter");
            bad->setProperty ("900", juce::String (cno::paramInfo (tune).id));
            bad->setProperty ("x", 12);
            all.getDynamicObject()->setProperty ("controllers", juce::var (bad));
            file.replaceWithText (juce::JSON::toString (all));
            map.reload();
            expect (map.controllerFor (cutoff) == 21 && map.controllerFor (tune) < 0 && map.paramFor (25) < 0 && map.paramFor (64) < 0,
                    "entries in the settings that make no sense are left out");
        }

        map.forget (cutoff);
        expect (map.controllerFor (cutoff) < 0 && settings::controllers().count (21) == 0, "an assignment can be forgotten, in the settings too");
        map.assign (21, cutoff);
        map.assign (22, filterOn);
        map.forgetAll();
        expect (map.isEmpty() && settings::controllers().empty(), "and all of them at once");
        const float held = proc.value (cutoff);
        host.controller (21, 3);
        host.run (1);
        proc.serviceControllers();
        expect (near (proc.value (cutoff), held, 0.01f), "a forgotten controller moves nothing");
    }

    // =========================================================================================
    // The wavetable editor's model
    // =========================================================================================
    {
        const int N = TableDraft::kFrameSize;
        float bars[TableDraft::kNumBars];

        TableDraft draft;
        draft.harmonics (0, bars);
        expect (draft.numFrames() == 1 && near (bars[0], 1.0f, 0.01f) && bars[1] < 1.0e-3f, "a new draft is one frame with a sine in it");

        // ---- drawing
        draft.setShape (0, cno::wave::Shape::Silence);
        draft.draw (0, 0.25f, 0.5f, 0.75f, -0.5f);
        expect (near (draft.frame (0)[N / 4], 0.5f, 0.01f) && near (draft.frame (0)[N / 2], 0.0f, 0.01f) && near (draft.frame (0)[3 * N / 4], -0.5f, 0.01f)
                 && near (draft.frame (0)[N / 8], 0.0f) && near (draft.frame (0)[7 * N / 8], 0.0f), "a pen stroke draws a line between its two ends, and only there");
        TableDraft backwards;
        backwards.setShape (0, cno::wave::Shape::Silence);
        backwards.draw (0, 0.75f, -0.5f, 0.25f, 0.5f);
        expect (backwards == draft, "whichever way the pen went");
        draft.draw (0, -3.0f, 9.0f, 0.1f, 9.0f);
        expect (near (draft.frame (0)[0], 1.0f) && near (draft.frame (0)[N / 20], 1.0f), "strokes that leave the page are kept on it");
        draft.setShape (0, cno::wave::Shape::Silence);
        draft.drawStep (0, 0.30f, 0.8f, 8);
        expect (near (draft.frame (0)[2 * N / 8], 0.8f) && near (draft.frame (0)[3 * N / 8 - 1], 0.8f) && near (draft.frame (0)[2 * N / 8 - 1], 0.0f)
                 && near (draft.frame (0)[3 * N / 8], 0.0f), "drawing in steps sets one whole step");

        // ---- harmonics
        draft.setShape (0, cno::wave::Shape::Saw);
        draft.harmonics (0, bars);
        expect (near (bars[1] / bars[0], 0.5f, 0.01f) && near (bars[9] / bars[0], 0.1f, 0.01f), "the bars of a saw fall off as one over the harmonic number");
        draft.setHarmonic (0, 2, 0.0f);
        draft.harmonics (0, bars);
        expect (bars[1] < 1.0e-3f && bars[0] > 0.3f && bars[2] > 0.1f, "a bar pulled down removes that harmonic and leaves the others");
        draft.setShape (0, cno::wave::Shape::Sine);
        draft.setHarmonic (0, 3, 1.0f);
        float peak = 0.0f;
        for (int i = 0; i < N; ++i) peak = juce::jmax (peak, std::abs (draft.frame (0)[i]));
        draft.harmonics (0, bars);
        expect (peak <= 1.0001f && near (bars[2] / bars[0], 1.0f, 0.01f), "a bar pushed up adds one, and the frame is scaled back to fit");

        // ---- frames
        TableDraft table;
        table.setShape (0, cno::wave::Shape::Sine);
        expect (table.duplicateFrame (0) && table.numFrames() == 2, "a frame can be duplicated");
        table.setShape (1, cno::wave::Shape::Square);
        expect (table.duplicateFrame (1) && table.numFrames() == 3, "again");
        table.setShape (2, cno::wave::Shape::Saw);
        const TableDraft three = table;
        expect (table.moveFrame (2, 0) && std::equal (table.frame (0), table.frame (0) + N, three.frame (2))
                 && std::equal (table.frame (1), table.frame (1) + N, three.frame (0)) && std::equal (table.frame (2), table.frame (2) + N, three.frame (1)),
                "moving a frame shifts the ones between");
        expect (table.moveFrame (0, 2) && table == three && ! table.moveFrame (1, 1), "and moving it back restores the order");
        expect (table.removeFrame (1) && table.numFrames() == 2 && std::equal (table.frame (1), table.frame (1) + N, three.frame (2)), "a frame can be removed");
        TableDraft single;
        expect (! single.removeFrame (0) && single.numFrames() == 1, "but not the last one");

        expect (table.morph (16, false) && table.numFrames() == 16 && std::equal (table.frame (0), table.frame (0) + N, three.frame (0)),
                "a table of two frames can be spread over sixteen, the first staying what it was");
        float worst = 0.0f;
        for (int i = 0; i < N; ++i) worst = juce::jmax (worst, std::abs (table.frame (15)[i] - three.frame (2)[i]));
        expect (worst < 1.0e-4f, "and the last");
        expect (! table.morph (16, false), "asking for the number of frames there already are does nothing");
        TableDraft full = three;
        expect (full.morph (10000, true) && full.numFrames() == TableDraft::kMaxFrames && ! full.duplicateFrame (0), "a table is never more than 256 frames");

        // ---- the table that comes out
        const auto built = three.build ("Three");
        expect (built != nullptr && built->numFrames() == 3 && built->name() == "Three", "a draft builds into a wavetable with its frames");
        TableDraft quiet;
        quiet.setShape (0, cno::wave::Shape::Silence);
        quiet.draw (0, 0.0f, 0.2f, 0.5f, 0.2f);
        quiet.draw (0, 0.5f, -0.2f, 1.0f, -0.2f);
        float builtPeak = 0.0f;
        const auto loud = quiet.build ("Quiet");
        for (int i = 0; i < N; ++i) builtPeak = juce::jmax (builtPeak, std::abs (loud->sourceFrame (0)[i]));
        expect (near (builtPeak, 1.0f, 0.01f), "what was drawn small comes out at full level");
        expect (TableDraft (*built) == TableDraft (*TableDraft (*built).build ("Again")), "opening a built table and building it again changes nothing");

        // from a table of ours
        const auto factory = Library::instance().factoryTable ("Basic Shapes");
        expect (factory != nullptr && factory->numFrames() > 1, "the factory table to start from is there");
        if (factory != nullptr && factory->numFrames() > 1)
        {
            const TableDraft opened (*factory);
            const int lastFrame = factory->numFrames() - 1;
            expect (opened.numFrames() == factory->numFrames()
                     && std::equal (opened.frame (1), opened.frame (1) + N, factory->sourceFrame (1))
                     && std::equal (opened.frame (lastFrame), opened.frame (lastFrame) + N, factory->sourceFrame (lastFrame)),
                    "a draft made from a factory table has its frames");
        }

        // ---- as a file
        const juce::File file = Library::wavetableDir().getChildFile ("Three Shapes.wav");
        expect (three.writeWav (file).isEmpty() && file.existsAsFile() && file.getSize() == 12 + 24 + 44 + 8 + 3 * N * 4, "a draft saves as a WAV file in the wavetable folder");
        juce::String error;
        const auto readBack = Library::instance().tableFromFile (file, error);
        expect (readBack != nullptr && readBack->numFrames() == 3, "which loads again as a wavetable of three frames (" + error + ")");
        if (readBack != nullptr && readBack->numFrames() == 3)
        {
            float difference = 0.0f;
            for (int i = 0; i < 3 * N; ++i)
                difference = juce::jmax (difference, std::abs (readBack->sourceData()[(size_t) i] - built->sourceData()[(size_t) i]));
            expect (difference < 1.0e-4f, "with the same frames as the table built from the draft");
        }
        expect (single.writeWav (file).isEmpty() && file.getSize() == 12 + 24 + 44 + 8 + N * 4, "saving over a file replaces it");
        const auto one = Library::instance().tableFromFile (file, error);
        expect (one != nullptr && one->numFrames() == 1, "a single frame reads back as a single frame");
        expect (three.writeWav (file.getChildFile ("under a file.wav")).isNotEmpty(), "a place that cannot be written to is reported");
    }

    std::cout << checks << " checks of undo, MIDI learn and the wavetable model, " << problems << " failed." << std::endl;
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// The editor itself, worked with a scripted mouse and keyboard on a window that is not there:
// what its buttons, its drawing and its keys do is checked against the processor underneath.
// (Nothing here opens a file chooser or another program: those are real windows. The menus that
// the right-clicks case opens are the editor's own, parts of its window, and are closed at once.)
template <typename Fn>
void eachVisible (juce::Component& c, Fn&& fn)
{
    if (! c.isVisible())
        return;
    fn (c);
    for (auto* child : c.getChildren())
        eachVisible (*child, fn);
}

juce::Component* withId (juce::Component& root, const juce::String& id)
{
    juce::Component* found = nullptr;
    eachVisible (root, [&] (juce::Component& c) { if (found == nullptr && c.getComponentID() == id) found = &c; });
    return found;
}

juce::Button* buttonSaying (juce::Component& root, const juce::String& text)
{
    juce::Button* found = nullptr;
    eachVisible (root, [&] (juce::Component& c)
    {
        if (found == nullptr)
            if (auto* b = dynamic_cast<juce::Button*> (&c))
                if (b->getButtonText() == text)
                    found = b;
    });
    return found;
}

ParamControl* controlFor (juce::Component& root, int paramId)
{
    ParamControl* found = nullptr;
    eachVisible (root, [&] (juce::Component& c)
    {
        if (found == nullptr)
            if (auto* p = dynamic_cast<ParamControl*> (&c))
                if (p->paramId() == paramId)
                    found = p;
    });
    return found;
}

juce::uint64 fingerprint (const cno::WavetablePtr& table)
{
    juce::uint64 h = 1469598103934665603ull;
    if (table != nullptr)
        for (const float x : table->sourceData())
        {
            juce::uint32 bits = 0;
            std::memcpy (&bits, &x, sizeof (bits));
            h = (h ^ bits) * 1099511628211ull;
        }
    return h;
}

// ---------------------------------------------------------------------------------------------
// An editor on a window that is not there, with a scripted mouse and keyboard: for the cases below.
struct UiDriver
{
    explicit UiDriver (Host& h) : host (h)
    {
        editor.reset (host.proc.createEditor());
        editor->setSize (kEditorWidth, kEditorHeight);
        stage = std::make_unique<Stage> (*editor, false);
        peer = stage->getPeer();
        settle (80);
    }
    ~UiDriver() { close(); }

    void close()                            { stage.reset(); editor.reset(); peer = nullptr; }     // as a host closes the window
    CnoidalEditor& cnoidal()                { return *dynamic_cast<CnoidalEditor*> (editor.get()); }
    juce::Component& root()                 { return *stage; }
    juce::Component* find (const juce::String& id)   { return withId (*stage, id); }

    void settle (int ms = 70)               { host.run (2); pump (ms); }
    void send (juce::Point<float> p, juce::ModifierKeys mods)
    {
        peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
        pump (12);
    }
    // extraMods: keys held during the click (JUCE reads them from its own record of the keyboard)
    void click (juce::Point<float> p, int extraMods = 0)
    {
        const auto keys = juce::ModifierKeys::currentModifiers;
        juce::ModifierKeys::currentModifiers = juce::ModifierKeys (extraMods);
        send (p, juce::ModifierKeys (extraMods));
        send (p, juce::ModifierKeys (extraMods | juce::ModifierKeys::leftButtonModifier));
        send (p, juce::ModifierKeys (extraMods));
        juce::ModifierKeys::currentModifiers = keys;
        settle();
    }
    void press (const juce::KeyPress& key)  { peer->handleKeyPress (key); settle(); }
    void peerKey (const juce::KeyPress& key) { peer->handleKeyPress (key); }      // and nothing else: no time for anything to follow
    void type (const juce::String& text)
    {
        for (const auto c : text)
        {
            peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
            pump (5);
        }
        settle();
    }
    juce::Point<float> at (juce::Component& c, float x01 = 0.5f, float y01 = 0.5f)
    {
        return stage->getLocalPoint (&c, juce::Point<float> ((float) c.getWidth() * x01, (float) c.getHeight() * y01));
    }
    bool waitFor (const std::function<bool()>& done, int timeoutMs = 4000)
    {
        for (int waited = 0; waited < timeoutMs; waited += 20)
        {
            if (done())
                return true;
            host.run (1);
            pump (20);
        }
        return done();
    }
    // the box an Alt-click opens to type a value in (it sits on the window's root, over the page)
    juce::TextEditor* valueBox()
    {
        juce::TextEditor* found = nullptr;
        eachVisible (*stage, [&] (juce::Component& c)
        {
            if (auto* t = dynamic_cast<juce::TextEditor*> (&c); found == nullptr && t != nullptr && t->getParentComponent() != nullptr
                                                                && t->getParentComponent()->getComponentID() == "cnoidalRoot")
                found = t;
        });
        return found;
    }
    bool typingGoesTo (const juce::Component* c) const   { return c != nullptr && c->hasKeyboardFocus (true); }

    // A button pressed, held and let go one event at a time, by the mouse or by a second pointer
    // on the same window (a pen: the only second pointer JUCE has on a Mac, where there is no touch).
    void pointer (juce::Point<float> p, bool down, bool pen = false)
    {
        peer->handleMouseEvent (pen ? juce::MouseInputSource::InputSourceType::pen : juce::MouseInputSource::InputSourceType::mouse, p,
                                down ? juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier) : juce::ModifierKeys(),
                                0.0f, 0.0f, juce::Time::currentTimeMillis());
        pump (12);
    }
    void wheel (juce::Point<float> p, float deltaY)
    {
        juce::MouseWheelDetails w;
        w.deltaX = 0.0f;
        w.deltaY = deltaY;
        w.isReversed = w.isSmooth = w.isInertial = false;
        peer->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, p, juce::Time::currentTimeMillis(), w);
        pump (12);
    }
    template <typename T>
    T* first()
    {
        T* found = nullptr;
        eachVisible (*stage, [&] (juce::Component& c) { if (found == nullptr) found = dynamic_cast<T*> (&c); });
        return found;
    }

    Host& host;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    std::unique_ptr<Stage> stage;
    juce::ComponentPeer* peer = nullptr;
};

// What the host hears of the change gestures, parameter by parameter: how many began and ended,
// how many began again while one was already open, and how many ended with none open.
struct GestureLog final : juce::AudioProcessorParameter::Listener
{
    explicit GestureLog (juce::AudioProcessor& p) : proc (p)
    {
        open.assign ((size_t) proc.getParameters().size(), 0);
        for (auto* prm : proc.getParameters())
            prm->addListener (this);
    }
    ~GestureLog() override
    {
        for (auto* prm : proc.getParameters())
            prm->removeListener (this);
    }
    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int index, bool starting) override
    {
        auto& o = open[(size_t) index];
        if (starting)
        {
            ++begun;
            twice += o > 0 ? 1 : 0;
            ++o;
        }
        else
        {
            ++ended;
            if (o == 0) ++stray;
            else --o;
        }
    }
    int stillOpen() const   { int n = 0; for (const int o : open) n += o; return n; }
    void reset()            { begun = ended = twice = stray = 0; std::fill (open.begin(), open.end(), 0); }
    juce::String text() const
    {
        return juce::String (begun) + " begun, " + juce::String (ended) + " ended, " + juce::String (stillOpen()) + " still open, "
             + juce::String (twice) + " begun twice, " + juce::String (stray) + " ended with none open";
    }

    juce::AudioProcessor& proc;
    std::vector<int> open;
    int begun = 0, ended = 0, twice = 0, stray = 0;
};

// The interface fixes of the audit's Stage 5, a case each. `ui` runs them all after its own
// checks; `ui --only <case>` runs one. Returns how many cases ran.
int interfaceCases (const juce::String& only, const std::function<void (bool, const juce::String&)>& expect)
{
    Host host;
    auto& proc = host.proc;
    int ran = 0;
    const auto wanted = [&] (const char* name) { if (only.isNotEmpty() && only != name) return false; ++ran; return true; };

    // ---- 5.1: a click on ROUTING no longer sends the keyboard into the Author box
    if (wanted ("routing-focus"))
    {
        UiDriver d (host);
        d.cnoidal().showTab (2);
        d.settle();
        auto* author = d.find ("author");
        auto* notes = d.find ("notes");
        auto* limiter = controlFor (d.root(), cno::pid::LimiterOn);
        expect (author != nullptr && notes != nullptr && limiter != nullptr, "routing-focus: ROUTING shows Author, Notes and the limiter switch");
        if (author != nullptr && notes != nullptr && limiter != nullptr)
        {
            const juce::String authorBefore = proc.patch().author;
            d.click (d.at (*limiter));
            expect (! d.typingGoesTo (author) && ! d.typingGoesTo (notes), "routing-focus: clicking the limiter switch does not send typing to Author or Notes");
            d.press (juce::KeyPress (juce::KeyPress::spaceKey, 0, ' '));
            expect (dynamic_cast<juce::TextEditor*> (author)->getText() == authorBefore,
                    "routing-focus: a space pressed after it is not typed into Author (\"" + dynamic_cast<juce::TextEditor*> (author)->getText() + "\")");
            d.cnoidal().showTab (0);                                // leaving the page saves whatever the boxes hold
            d.settle();
            expect (proc.patch().author == authorBefore, "routing-focus: and the sound's author is as it was (\"" + proc.patch().author + "\")");
        }

        // an open value box closes when something else is clicked
        d.cnoidal().showTab (0);
        d.settle();
        if (auto* fader = controlFor (d.root(), cno::filterParam (0, cno::FltP::Cutoff)))
        {
            d.click (d.at (*fader), juce::ModifierKeys::altModifier);
            const bool opened = d.valueBox() != nullptr;
            expect (opened, "routing-focus: Alt-click on a fader opens a box to type its value in");
            const juce::Point<float> empty (6.0f, 70.0f);
            auto* there = d.root().getComponentAt (empty.roundToInt());
            expect (there != nullptr && there->findParentComponentOfClass<ParamControl>() == nullptr && dynamic_cast<ParamControl*> (there) == nullptr,
                    "(the test's empty spot is empty)");
            d.click (empty);
            expect (opened && d.waitFor ([&] { return d.valueBox() == nullptr; }, 1000), "routing-focus: clicking anywhere else closes it");
        }
        else
            expect (false, "routing-focus: Filter 1 Cutoff's fader is on the first page (for the Alt-click value box)");
    }

    // ---- 5.1: Author and Notes are saved while typing, and when the window closes
    if (wanted ("author-notes"))
    {
        proc.loadPreset (0);
        const juce::String original = proc.patch().notes;
        {
            UiDriver d (host);
            d.cnoidal().showTab (2);
            d.settle();
            auto* notes = dynamic_cast<juce::TextEditor*> (d.find ("notes"));
            expect (notes != nullptr, "author-notes: ROUTING shows the Notes box");
            if (notes != nullptr)
            {
                d.click (d.at (*notes, 0.5f, 0.1f));
                notes->moveCaretToEnd();
                d.type (" For the night shift.");
                expect (d.waitFor ([&] { return proc.patch().notes == original + " For the night shift."; }, 3000),
                        "author-notes: what is typed into Notes is saved after a short pause, while the box still has the keyboard (\"" + proc.patch().notes + "\")");
                d.type (" Twice.");
                expect (d.waitFor ([&] { return proc.patch().notes.endsWith ("Twice."); }, 3000), "author-notes: and so is what is typed after that");
                expect (proc.undoName() == "Author and Notes", "author-notes: the typing is a step for undo (\"" + proc.undoName() + "\")");
                proc.undo();
                d.settle();
                expect (proc.patch().notes == original && notes->getText() == original,
                        "author-notes: one undo takes back all of it, and the box, still typed in, shows the notes as they were");
                // what is typed reaches the sound at once, not after a pause: a host saving the
                // project straight after a key had the text as it was half a second before
                d.click (d.at (*notes, 0.5f, 0.1f));
                notes->moveCaretToEnd();
                for (const auto c : juce::String (" Now"))
                    d.peerKey (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                pump (15);
                expect (proc.patch().notes == original + " Now", "author-notes: what is typed is in the sound a moment later, with no pause (\""
                                                                      + proc.patch().notes + "\")");
                notes->setText (original, true);
                d.settle();
                d.click (d.at (*notes, 0.5f, 0.1f));
                notes->moveCaretToEnd();
                d.type (" Kept.");
            }
            d.close();                                      // at once: no pause, no click elsewhere
        }
        expect (proc.patch().notes == original + " Kept.", "author-notes: typing just before the window closes is kept (\"" + proc.patch().notes + "\")");

        // A pause while typing a name into Author does not make the half-typed name the default
        // for new sounds; leaving the box does
        {
            const juce::String before = settings::author();
            settings::setAuthor ("Somebody Else");
            UiDriver d (host);
            d.cnoidal().showTab (2);
            d.settle();
            auto* author = dynamic_cast<juce::TextEditor*> (d.find ("author"));
            expect (author != nullptr, "author-notes: ROUTING shows the Author box");
            if (author != nullptr)
            {
                d.click (d.at (*author));
                author->selectAll();
                d.type ("Ma");
                pump (800);
                expect (settings::author() == "Somebody Else" && proc.patch().author == "Ma",
                        "author-notes: a pause in typing Author gives the sound the name, but not the default for new sounds (\"" + settings::author() + "\")");
                d.type ("ria");
                d.press (juce::KeyPress (juce::KeyPress::returnKey));
                expect (settings::author() == "Maria", "author-notes: Return makes the name the default (\"" + settings::author() + "\")");
            }
            d.close();
            settings::setAuthor (before);
        }
    }

    // ---- 5.2: Night chart repaints the windows where they are, and a new window brings the others along
    if (wanted ("night-chart"))
    {
        CnoidalEditor::setNightChart (false);
        UiDriver a (host);
        auto* rootBefore = a.find ("cnoidalRoot");
        a.cnoidal().showWavetableEditor (0, true);
        a.settle();
        auto* tableEditor = a.find ("wavetableEditor");
        auto* name = dynamic_cast<juce::TextEditor*> (a.find ("wavetableName"));
        expect (tableEditor != nullptr && name != nullptr, "night-chart: the wavetable editor is open, with its name box");
        if (name != nullptr)
        {
            a.click (a.at (*name));
            name->setText ("Half drawn", true);
            a.settle();
        }

        CnoidalEditor::setNightChart (true);
        a.settle (120);
        // (the name box is only looked at if it is still the same one: a rebuilt window deleted it)
        const bool same = tableEditor != nullptr && name != nullptr && a.find ("cnoidalRoot") == rootBefore
                       && a.find ("wavetableEditor") == tableEditor && a.find ("wavetableName") == name;
        expect (isNightPalette() && same && name->getText() == "Half drawn",
                "night-chart: switching to the night chart keeps the window as it was: the wavetable editor, its drawing and its half-typed name");
        expect (a.editor->getLookAndFeel().findColour (juce::TextEditor::textColourId) == col::ink && same
                    && name->findColour (juce::TextEditor::textColourId) == col::ink,
                "night-chart: and it is drawn in the night palette, text that was typed included");

        // The choice changed somewhere else (another program): a new window takes it up, and the
        // one already open goes along with it.
        CnoidalEditor::setNightChart (false);
        a.settle();
        settings::setNightChart (true);
        {
            UiDriver b (host);
            expect (isNightPalette(), "night-chart: a window opened after the choice changed elsewhere is in the night palette");
            expect (a.editor->getLookAndFeel().findColour (juce::TextEditor::textColourId) == col::ink,
                    "night-chart: and the window that was already open is repainted in it, not left half in the day palette");
        }
        CnoidalEditor::setNightChart (false);
    }

    // ---- 5.3: the browser's pictures come from one frame of each table, quickly, and still right
    if (wanted ("browser-shapes"))
    {
        UiDriver d (host);
        const int builtBefore = Library::instance().factoryTablesBuilt();
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        d.cnoidal().showBrowser (true);
        auto* browser = d.find ("presetBrowser");
        const auto pending = [browser] { return browser == nullptr ? -1 : (int) browser->getProperties().getWithDefault ("shapesPending", 0); };
        const bool done = browser != nullptr && d.waitFor ([&] { return pending() == 0; }, 30000);
        const double took = juce::Time::getMillisecondCounterHiRes() - t0;
        expect (done && took < test::timeLimit (5000.0), "browser-shapes: the pictures of every sound's wave are ready soon after the browser first opens ("
                                           + juce::String (took / 1000.0, 2) + " s)");
        expect (done && Library::instance().factoryTablesBuilt() == builtBefore,
                "browser-shapes: without building any wavetable whole, under the lock that loading a sound needs ("
                    + juce::String (Library::instance().factoryTablesBuilt() - builtBefore) + " built)");

        // each factory sound's picture is the frame of its table that the sound starts on, as the
        // whole table holds it
        std::map<int, cno::WavetablePtr> built;
        const auto& all = proc.presets.presets();
        int compared = 0;
        float worst = 0.0f;
        for (int i = 0; i < all.size(); ++i)
        {
            const auto& info = all.getReference (i);
            juce::String error;
            const juce::var data = proc.presets.load (info, error);
            Patch patch;
            std::vector<float> values ((size_t) cno::kNumParams);
            if (! info.factory || error.isNotEmpty() || ! Patch::fromVar (data, patch, values.data(), error) || ! patch.osc[0].table.startsWith ("factory:"))
                continue;
            const auto shape = oscShape (patch, values.data(), 96);
            const int index = cno::findFactoryTable (patch.osc[0].table.substring (8).toStdString());
            if (shape.size() != 96 || index < 0)
                continue;
            auto& table = built[index];
            if (table == nullptr)
                table = cno::buildFactoryTable (index);
            const auto& posInfo = cno::paramInfo (cno::oscParam (0, cno::OscP::Pos));
            const float pos = juce::jlimit (0.0f, 1.0f, (values[(size_t) cno::oscParam (0, cno::OscP::Pos)] - posInfo.min) / (posInfo.max - posInfo.min));
            const float* frame = table->sourceFrame (juce::roundToInt (pos * (float) (table->numFrames() - 1)));
            float peak = 1.0e-6f;
            for (int k = 0; k < 96; ++k) peak = juce::jmax (peak, std::abs (frame[k * cno::Wavetable::kFrameSize / 96]));
            for (int k = 0; k < 96; ++k) worst = juce::jmax (worst, std::abs (shape[(size_t) k] - frame[k * cno::Wavetable::kFrameSize / 96] / peak));
            ++compared;
        }
        expect (compared > 40 && worst < 1.0e-3f, "browser-shapes: each factory sound's picture matches the frame of its table (" + juce::String (compared)
                                                     + " compared, off by " + juce::String (worst, 6) + " at most)");
    }

    // ---- 5.4: every change gesture the host hears begin also ends, whatever cuts the drag short
    if (wanted ("open-gestures"))
    {
        proc.loadPreset (0);
        GestureLog log (proc);

        // Presses the control down, somewhere that starts a drag, and moves it a little. Where on
        // it that is depends on the control (the corners of an envelope), so it tries a few places.
        const auto grab = [&] (UiDriver& d, juce::Component& c) -> std::optional<juce::Point<float>>
        {
            for (float y : { 0.5f, 0.3f, 0.7f, 0.15f, 0.85f })
                for (float x : { 0.5f, 0.1f, 0.2f, 0.3f, 0.4f, 0.6f, 0.7f, 0.8f, 0.9f })
                {
                    const auto p = d.at (c, x, y);
                    const int before = log.begun;
                    d.pointer (p, false);
                    d.pointer (p, true);
                    if (log.begun > before)
                    {
                        d.pointer (p + juce::Point<float> (7.0f, -5.0f), true);
                        return p;
                    }
                    d.pointer (p, false);
                    pump (40);
                }
            return std::nullopt;
        };

        // The window closes while each kind of control is being dragged.
        struct Kind { const char* name; std::function<juce::Component* (UiDriver&)> find; };
        const Kind kinds[] = {
            { "a fader",                [] (UiDriver& d) -> juce::Component* { return d.first<Fader>(); } },
            { "a number box",           [] (UiDriver& d) -> juce::Component* { return d.first<NumBox>(); } },
            { "the oscillator picture", [] (UiDriver& d) -> juce::Component* { return d.first<OscDisplay>(); } },
            { "the filter curve",       [] (UiDriver& d) -> juce::Component* { return d.first<FilterDisplay>(); } },
            { "the envelope",           [] (UiDriver& d) -> juce::Component* { return d.first<EnvDisplay>(); } },
        };
        for (const auto& kind : kinds)
        {
            log.reset();
            UiDriver d (host);
            d.cnoidal().showTab (0);
            d.settle();
            auto* c = kind.find (d);
            const bool held = c != nullptr && grab (d, *c).has_value();
            d.close();
            expect (held && log.begun > 0 && log.stillOpen() == 0 && log.twice == 0 && log.stray == 0,
                    juce::String ("open-gestures: the window closing in the middle of a drag on ") + kind.name + " ends its gesture (" + log.text() + ")");
        }

        // The wheel turned over a number box that is being dragged is not a gesture of its own.
        {
            log.reset();
            UiDriver d (host);
            d.cnoidal().showTab (0);
            d.settle();
            auto* box = d.first<NumBox>();
            if (const auto p = box != nullptr ? grab (d, *box) : std::nullopt)
            {
                d.wheel (*p, 0.5f);
                d.pointer (*p + juce::Point<float> (14.0f, -10.0f), true);
                d.pointer (*p + juce::Point<float> (14.0f, -10.0f), false);
            }
            d.settle();
            expect (box != nullptr && log.begun == 1 && log.ended == 1 && log.twice == 0 && log.stray == 0,
                    "open-gestures: the wheel turned during a drag on a number box does not split its gesture (" + log.text() + ")");
        }

        // A second pointer pressed on a control that is being dragged leaves the drag alone.
        for (const char* name : { "a fader", "the filter curve" })
        {
            log.reset();
            UiDriver d (host);
            d.cnoidal().showTab (0);
            d.settle();
            juce::Component* c = juce::String (name) == "a fader" ? (juce::Component*) d.first<Fader>() : (juce::Component*) d.first<FilterDisplay>();
            bool movedAfter = false;
            if (const auto p = c != nullptr ? grab (d, *c) : std::nullopt)
            {
                const auto other = d.at (*c, 0.25f, 0.5f);
                d.pointer (other, false, true);
                d.pointer (other, true, true);
                d.pointer (other, false, true);
                // (one way and then the other: the control may already be at one end)
                for (const auto move : { juce::Point<float> (40.0f, -12.0f), juce::Point<float> (-40.0f, 12.0f) })
                {
                    std::vector<float> before;
                    for (auto* prm : proc.getParameters()) before.push_back (prm->getValue());
                    d.pointer (*p + move, true);
                    for (size_t i = 0; i < before.size(); ++i)
                        movedAfter = movedAfter || ! juce::exactlyEqual (before[i], proc.getParameters()[(int) i]->getValue());
                }
                d.pointer (*p, false);
            }
            d.settle();
            expect (c != nullptr && log.begun > 0 && log.stillOpen() == 0 && log.twice == 0 && log.stray == 0 && movedAfter,
                    juce::String ("open-gestures: a pen pressed and let go on ") + name + " that the mouse is dragging leaves the drag going, as one gesture ("
                        + log.text() + (movedAfter ? "" : ", and the mouse's move after it did nothing") + ")");
        }

        // A window closed with the button down does not leave undo joining every later change.
        {
            {
                UiDriver d (host);
                d.cnoidal().showTab (0);
                d.settle();
                const juce::Point<float> empty (6.0f, 70.0f);
                d.pointer (empty, false);
                d.pointer (empty, true);
                d.close();
            }
            auto& volume = proc.param (cno::pid::MasterVolume);
            const auto move = [&] (float realValue)
            {
                volume.beginChangeGesture();
                volume.setValueNotifyingHost (volume.convertTo0to1 (realValue));
                volume.endChangeGesture();
            };
            const auto& info = cno::paramInfo (cno::pid::MasterVolume);
            const float a = info.min + 0.3f * (info.max - info.min), b = info.min + 0.6f * (info.max - info.min);
            juce::uint32 now = juce::Time::getMillisecondCounter();
            proc.setClockForTests ([&now] { return now; });
            move (a);
            now += 950;                                         // longer than undo's join window
            move (b);
            proc.undo();
            expect (std::abs (proc.value (cno::pid::MasterVolume) - a) < 1.0e-3f,
                    "open-gestures: after a window closed with the mouse held down, two changes a second apart are still two steps for undo");
            proc.undo();
            proc.setClockForTests ({});
        }
    }

    // ---- 5.5: a sound saved while the browser is open joins its list, filtered as the list is
    if (wanted ("browser-list"))
    {
        UiDriver d (host);
        d.cnoidal().showBrowser (true);
        d.settle();
        auto* browser = dynamic_cast<PresetBrowser*> (d.find ("presetBrowser"));
        auto* index = dynamic_cast<juce::ListBox*> (d.find ("presetCategories"));
        auto* list = dynamic_cast<juce::ListBox*> (d.find ("presetList"));
        expect (browser != nullptr && index != nullptr && list != nullptr, "browser-list: the browser shows its categories and its list");
        if (browser != nullptr && index != nullptr && list != nullptr)
        {
            const juce::String chosen = proc.presets.presets().getReference (0).category;
            const auto inChosen = [&]
            {
                juce::Array<int> rows;
                const auto& all = proc.presets.presets();
                for (int i = 0; i < all.size(); ++i)
                    if (all.getReference (i).category == chosen)
                        rows.add (i);
                return rows;
            };
            const auto shown = [&]
            {
                juce::Array<int> rows;
                for (int r = 0; r < list->getListBoxModel()->getNumRows(); ++r)
                    rows.add (browser->shownPreset (r));
                return rows;
            };
            const auto row = index->getRowPosition (proc.presets.categories().indexOf (chosen) + 1, true);
            d.click (d.root().getLocalPoint (index, row.getCentre().toFloat()));
            expect (shown() == inChosen(), "browser-list: a click on the category " + chosen + " shows only its sounds");

            const juce::String error = proc.saveUserPreset ("AAA Saved In The Browser", chosen, "Tester");
            d.settle();
            const auto now = inChosen();
            const int current = proc.currentPresetIndex();
            expect (error.isEmpty() && shown() == now && now.contains (current),
                    "browser-list: a sound saved with the browser open is in its list, which still shows " + chosen + " and only that ("
                        + juce::String (shown().size()) + " rows for " + juce::String (now.size()) + " sounds)");
            expect (list->getSelectedRow() >= 0 && list->getSelectedRow() == now.indexOf (current),
                    "browser-list: and the row lit is the sound just saved");

            // deleted here, not with PresetManager::remove: that moves the file to the Trash, and on
            // macOS a file anywhere on the start-up disk goes to the owner's own Trash, scratch folder or not
            const auto& all = proc.presets.presets();
            if (juce::isPositiveAndBelow (current, all.size()) && ! all.getReference (current).factory)
            {
                const juce::File saved = all.getReference (current).file;
                saved.deleteFile();
                proc.presets.rescan();
                expect (! saved.exists() && proc.presets.indexOf ("AAA Saved In The Browser", chosen, true) < 0,
                        "browser-list: (the sound saved for this is deleted again, not put in the Trash)");
            }
        }
    }

    // ---- the browser at the size of the bank: packs in the index, search by every word, and a
    //      first open of "All sounds" that does not keep the window waiting
    if (wanted ("browser-packs"))
    {
        UiDriver d (host);
        proc.presets.presets();                                         // (the bank's index is read once per process, before this)
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        d.cnoidal().showBrowser (true);
        const double opened = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "browser-packs: the browser opened on " << proc.presets.presets().size() << " sounds in " << juce::String (opened, 1) << " ms" << std::endl;
        d.settle();
        auto* browser = dynamic_cast<PresetBrowser*> (d.find ("presetBrowser"));
        auto* index = dynamic_cast<juce::ListBox*> (d.find ("presetCategories"));
        auto* list = dynamic_cast<juce::ListBox*> (d.find ("presetList"));
        juce::TextEditor* search = nullptr;
        if (browser != nullptr)
            for (auto* c : browser->getChildren())
                if (auto* t = dynamic_cast<juce::TextEditor*> (c)) search = t;
        const auto& all = proc.presets.presets();
        expect (browser != nullptr && index != nullptr && list != nullptr && search != nullptr, "browser-packs: the browser shows its index, list and search");
        expect (opened < 100.0, "browser-packs: the browser opens on all " + juce::String (all.size()) + " sounds in under 100 ms ("
                                    + juce::String (opened, 1) + " ms)");
        if (browser != nullptr && index != nullptr && list != nullptr && search != nullptr)
        {
            const auto shown = [&]
            {
                juce::Array<int> rows;
                for (int r = 0; r < list->getListBoxModel()->getNumRows(); ++r)
                    rows.add (browser->shownPreset (r));
                return rows;
            };
            const auto wantedBy = [&] (const std::function<bool (const PresetInfo&)>& test)
            {
                juce::Array<int> rows;
                for (int i = 0; i < all.size(); ++i)
                    if (test (all.getReference (i))) rows.add (i);
                return rows;
            };

            // the packs follow the categories, under a heading that cannot be chosen
            const auto packs = proc.presets.packs();
            const int headingRow = proc.presets.categories().size() + 1;
            expect (! packs.isEmpty() && index->getListBoxModel()->getNumRows() == headingRow + 1 + packs.size(),
                    "browser-packs: the index lists every pack under the categories (" + packs.joinIntoString (", ") + ")");
            // The index scrolls once the categories and packs no longer fit, so each row is brought
            // into view before it is clicked.
            const auto clickRow = [&] (int row)
            {
                index->scrollToEnsureRowIsOnscreen (row);
                d.click (d.root().getLocalPoint (index, index->getRowPosition (row, true).getCentre().toFloat()));
            };
            if (! packs.isEmpty())
            {
                const auto before = shown();
                clickRow (headingRow);
                expect (shown() == before, "browser-packs: a click on the Packs heading changes nothing");
                clickRow (headingRow + 1);
                const auto inPack = wantedBy ([&] (const PresetInfo& p) { return p.pack == packs[0]; });
                expect (! inPack.isEmpty() && shown() == inPack, "browser-packs: a click on the pack " + packs[0] + " shows its "
                                                                   + juce::String (inPack.size()) + " sounds and only those");
                clickRow (0);
            }

            // every word, in any order, in any of the sound's texts
            const auto words = [] (const juce::String& text) { return juce::StringArray::fromTokens (text, " ", ""); };
            int twoWords = -1, inNotes = -1;
            juce::String notesWord;
            for (int i = 0; i < all.size() && (twoWords < 0 || inNotes < 0); ++i)
            {
                const auto& p = all.getReference (i);
                if (twoWords < 0 && p.factory && words (p.name).size() == 2)
                    twoWords = i;
                if (inNotes < 0 && p.factory)
                    for (const auto& w : words (p.notes))
                        if (w.length() >= 7 && w.containsOnly ("abcdefghijklmnopqrstuvwxyz") && ! p.name.containsIgnoreCase (w))
                        { inNotes = i; notesWord = w; break; }
            }
            if (twoWords >= 0)
            {
                const auto name = words (all.getReference (twoWords).name);
                const juce::String reversed = name[1].toLowerCase() + "  " + name[0].toUpperCase();
                search->setText (reversed, true);
                d.settle();
                const auto found = shown();
                expect (found.contains (twoWords), "browser-packs: \"" + reversed + "\" finds " + all.getReference (twoWords).name);
                auto tokens = words (reversed);
                tokens.removeEmptyStrings();
                expect (found == wantedBy ([&] (const PresetInfo& p) { return presetMatches (p, tokens); }),
                        "browser-packs: and shows exactly the sounds that hold both words (" + juce::String (found.size()) + ")");
            }
            if (inNotes >= 0)
            {
                search->setText (notesWord, true);
                d.settle();
                expect (shown().contains (inNotes), "browser-packs: a word from a sound's notes (\"" + notesWord + "\") finds " + all.getReference (inNotes).name);
            }
            {
                PresetInfo tagged;
                tagged.name = "Plain";
                tagged.tags = { "techno", "gritty" };
                expect (presetMatches (tagged, { "gritty", "TECHNO" }) && ! presetMatches (tagged, { "gritty", "house" }),
                        "browser-packs: tags count as words of a sound, and every word has to be found");
            }
            search->setText ({}, true);
            d.settle();
        }
    }

    // ---- 5.5: the oscillator picture draws the sample it has now, never the one before it
    if (wanted ("sample-picture"))
    {
        UiDriver d (host);
        d.cnoidal().showTab (0);
        proc.setValue (cno::oscParam (0, cno::OscP::Type), (float) cno::OscType::Sample);
        d.settle();
        auto* display = d.first<OscDisplay>();
        expect (display != nullptr, "sample-picture: VOICE shows the first oscillator's picture");
        const juce::File dir = Library::sampleDir();
        dir.createDirectory();

        // a short sound that is silent but for one burst, at `where` (0 to 1) along it
        const auto burst = [&] (const juce::String& name, float where)
        {
            std::vector<float> l ((size_t) (kRate / 5), 0.0f);
            const size_t at = (size_t) (where * (float) (l.size() - 2000));
            for (size_t i = 0; i < 2000; ++i)
                l[at + i] = 0.8f * std::sin ((float) i * 0.05f);
            const juce::File f = dir.getChildFile (name + ".wav");
            writeWav (f, l, l);
            return Library::sampleReference (f);
        };
        const auto picture = [&] { return display->createComponentSnapshot (display->getLocalBounds(), false, 1.0f); };
        const auto differ = [] (const juce::Image& a, const juce::Image& b)
        {
            if (a.getBounds() != b.getBounds()) return true;
            for (int y = 0; y < a.getHeight(); ++y)
                for (int x = 0; x < a.getWidth(); ++x)
                    if (a.getPixelAt (x, y) != b.getPixelAt (x, y)) return true;
            return false;
        };
        expect (cno::numFactorySamples() >= 4, "(there are four factory samples to step through)");

        // The picture is worked out once per sample and kept with a note of which sample it is
        // of. A note that only remembered where the sample was in memory would take a later
        // sample made in the same place for the old one: the sample itself is kept with it, and
        // both are let go as soon as the oscillator plays another sample (or none: kept until the
        // picture was drawn again, it held up to three long samples for as long as the window
        // was open).
        constexpr int kTries = 12;
        int tries = 0, stale = 0, kept = 0, letGo = 0;
        for (int k = 0; display != nullptr && cno::numFactorySamples() >= 4 && k < kTries; ++k, ++tries)
        {
            // A is drawn. The sound steps on through four other samples, unseen (the library keeps
            // the four most recent, so it lets go of A), and then to B.
            if (proc.setOscSample (0, burst ("early " + juce::String (k), 0.05f), false).isNotEmpty())
                break;
            d.settle (20);
            picture();
            const std::weak_ptr<const cno::SampleData> drawn = proc.resources()->sample[0];
            for (int f = 0; f < 4; ++f)
            {
                proc.setOscSample (0, "factory:" + juce::String (cno::factorySampleInfo (f).name), false);
                d.settle (20);
            }
            kept += drawn.expired() ? 0 : 1;
            proc.setOscSample (0, burst ("late " + juce::String (k), 0.9f), false);
            d.settle (20);

            const auto shown = picture();
            letGo += drawn.expired() ? 1 : 0;
            display->setSize (display->getWidth() + 1, display->getHeight());      // (a new size draws it all again)
            display->setSize (display->getWidth() - 1, display->getHeight());
            stale += differ (shown, picture()) ? 1 : 0;
        }
        expect (tries == kTries && kept == 0,
                "sample-picture: the sample a picture was drawn from is let go once the oscillator plays another, unseen ("
                    + juce::String (kept) + " of " + juce::String (tries) + " still held)");
        expect (tries == kTries && letGo == tries, "sample-picture: and is let go of once it has been ("
                                                       + juce::String (letGo) + " of " + juce::String (tries) + ")");
        expect (tries == kTries && stale == 0, "sample-picture: each time the sample changes, the picture is drawn from the new one ("
                                                   + juce::String (stale) + " of " + juce::String (tries) + " drew an old one)");
        proc.setValue (cno::oscParam (0, cno::OscP::Type), 0.0f);
    }

    // ---- 5.6: drawing the window again makes no fonts and measures no fixed text, and a move
    // of the mouse over the drawn wave redraws the pen, not the whole wave
    if (wanted ("paint-work"))
    {
        // a sound with modulation, so that faders carry the codes of their routes
        int routed = -1;
        for (int i = 0; i < proc.presets.presets().size() && routed < 0; ++i)
        {
            proc.loadPreset (i);
            if (proc.patch().matrix.count >= 4)
                routed = i;
        }
        expect (routed >= 0, "paint-work: a factory sound with four or more modulation routes");

        UiDriver d (host);
        d.cnoidal().showTab (0);
        d.settle();
        const auto paint = [&] { (void) d.root().createComponentSnapshot (d.root().getLocalBounds(), true, 1.0f); };
        paint();
        const int fonts = fontsMade(), texts = fixedTextsMeasured();
        paint();
        expect (fontsMade() == fonts, "paint-work: drawing VOICE a second time makes no fonts (" + juce::String (fontsMade() - fonts) + " made)");
        expect (fixedTextsMeasured() == texts, "paint-work: and measures no label or modulation code again ("
                                                   + juce::String (fixedTextsMeasured() - texts) + " measured)");

        d.cnoidal().showWavetableEditor (0, false);
        d.settle();
        auto* wave = d.find ("wavetableWave");
        auto* window = dynamic_cast<NoWindow*> (d.peer);
        expect (wave != nullptr && window != nullptr, "paint-work: the wavetable editor shows the wave to draw on");
        if (wave != nullptr && window != nullptr)
        {
            const auto area = d.root().getLocalArea (wave, wave->getLocalBounds());
            d.send (d.at (*wave, 0.2f, 0.5f), {});
            juce::int64 most = 0, moves = 0;
            for (float x = 0.25f; x < 0.85f; x += 0.05f, ++moves)
            {
                window->repainted.clear();
                // (straight to the window, with no waiting: only what the move itself asks for)
                d.peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, d.at (*wave, x, 0.5f), {}, 0.0f, 0.0f,
                                          juce::Time::currentTimeMillis());
                juce::int64 redrawn = 0;
                for (const auto& r : window->repainted)
                    redrawn += (juce::int64) r.getIntersection (area).getWidth() * r.getIntersection (area).getHeight();
                most = juce::jmax (most, redrawn);
            }
            d.settle();
            const juce::int64 whole = (juce::int64) area.getWidth() * area.getHeight();
            expect (most > 0 && most * 8 < whole, "paint-work: each move of the mouse over the wave redraws the pen, not the whole wave (at most "
                                                      + juce::String (100.0 * (double) most / (double) juce::jmax ((juce::int64) 1, whole), 1)
                                                      + "% of it, over " + juce::String (moves) + " moves)");
        }
    }

    // ---- 5.7: the About box closes on any click, as it says, the card itself included
    if (wanted ("about-close"))
    {
        UiDriver d (host);
        juce::Component* about = nullptr;
        std::function<void (juce::Component&)> look = [&] (juce::Component& c)
        {
            if (about == nullptr && c.getComponentID() == "about") about = &c;
            for (auto* child : c.getChildren()) look (*child);
        };
        look (d.root());
        expect (about != nullptr, "about-close: the window has an About box");
        if (about != nullptr)
        {
            // where the card is: its middle, and a line of its text; then outside it
            for (const auto at : { juce::Point<float> (0.5f, 0.45f), juce::Point<float> (0.5f, 0.35f), juce::Point<float> (0.03f, 0.97f) })
            {
                about->setVisible (true);
                about->toFront (true);
                d.settle();
                d.click (d.at (*about, at.x, at.y));
                expect (! about->isVisible(), "about-close: a click at " + juce::String (at.x, 2) + ", " + juce::String (at.y, 2) + " of the window closes it");
            }
        }
    }

    // ---- 5.8: a screen reader finds each control's name, kind and value, and each button's name
    if (wanted ("accessibility"))
    {
        UiDriver d (host);
        int controls = 0, buttons = 0;
        juce::StringArray badControls, badButtons;
        const auto look = [&] (const juce::String& where)
        {
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* control = dynamic_cast<ParamControl*> (&c))
                {
                    ++controls;
                    const auto h = static_cast<juce::Component&> (*control).createAccessibilityHandler();
                    const juce::String name = toJuce (cno::paramInfo (control->paramId()).name);
                    bool ok = h != nullptr && h->getRole() != juce::AccessibilityRole::unspecified && h->getTitle() == name;
                    if (ok && dynamic_cast<Toggle*> (control) != nullptr)
                    {
                        const auto state = h->getCurrentState();
                        ok = h->getRole() == juce::AccessibilityRole::toggleButton && state.isCheckable()
                          && state.isChecked() == dynamic_cast<Toggle*> (control)->isOn();
                    }
                    else if (ok)
                        ok = h->getValueInterface() != nullptr && h->getValueInterface()->getCurrentValueAsString() == control->valueText();
                    if (! ok && ! badControls.contains (name))
                        badControls.add (name + " (" + where + ")");
                }
                else if (auto* button = dynamic_cast<juce::Button*> (&c))
                {
                    ++buttons;
                    const auto h = static_cast<juce::Component&> (*button).createAccessibilityHandler();     // (protected in Button)
                    if (h == nullptr || h->getTitle().trim().isEmpty())
                    {
                        const juce::String id = button->getComponentID().isNotEmpty() ? button->getComponentID() : button->getTooltip();
                        badButtons.addIfNotAlreadyThere ((id.isNotEmpty() ? id : juce::String ("a button")) + " (" + where + ")");
                    }
                }
            });
        };
        const char* pages[] = { "VOICE", "EFFECTS", "ROUTING" };
        for (int tab = 0; tab < 3; ++tab)
        {
            d.cnoidal().showTab (tab);
            d.settle();
            look (pages[tab]);
        }
        d.cnoidal().showBrowser (true);
        d.settle();
        look ("browser");
        d.cnoidal().showBrowser (false);
        d.cnoidal().showWavetableEditor (0, false);
        d.settle();
        look ("wavetable editor");
        d.cnoidal().showTab (0);
        d.settle();

        expect (controls > 100 && badControls.isEmpty(), "accessibility: every control gives its name, what kind of control it is and its value, as shown ("
                                                            + juce::String (badControls.size()) + " of " + juce::String (controls) + " do not: "
                                                            + badControls.joinIntoString (", ").substring (0, 300) + ")");
        expect (buttons > 20 && badButtons.isEmpty(), "accessibility: every button has a name ("
                                                         + juce::String (badButtons.size()) + " of " + juce::String (buttons) + " have none: "
                                                         + badButtons.joinIntoString (", ").substring (0, 300) + ")");

        // what a screen reader sets reaches the sound
        const int cutoff = cno::filterParam (0, cno::FltP::Cutoff);
        if (auto* fader = controlFor (d.root(), cutoff))
        {
            const auto h = static_cast<juce::Component&> (*fader).createAccessibilityHandler();
            auto* value = h != nullptr ? h->getValueInterface() : nullptr;
            if (value != nullptr)
            {
                const auto range = value->getRange();
                const double target = range.isValid() ? range.getMinimumValue() + 0.25 * (range.getMaximumValue() - range.getMinimumValue()) : 0.25;
                value->setValue (target);
            }
            d.settle();
            expect (value != nullptr && std::abs (cno::paramInfo (cutoff).toNorm (proc.value (cutoff)) - 0.25f) < 1.0e-3f,
                    "accessibility: a value set through the screen reader moves the parameter (Filter 1 Cutoff to a quarter of its fader)");
            if (value != nullptr)
                value->setValueAsString ("1000 Hz");
            d.settle();
            expect (value != nullptr && std::abs (proc.value (cutoff) - 1000.0f) < 1.0f,
                    "accessibility: and so does a value typed as text (\"1000 Hz\": " + juce::String (proc.value (cutoff), 1) + ")");
        }
        else
            expect (false, "accessibility: Filter 1 Cutoff's fader is on the page (for the screen reader's value)");
        Toggle* toggle = nullptr;
        eachVisible (d.root(), [&] (juce::Component& c) { if (toggle == nullptr) toggle = dynamic_cast<Toggle*> (&c); });
        if (toggle != nullptr)
        {
            const bool was = toggle->isOn();
            const auto h = static_cast<juce::Component&> (*toggle).createAccessibilityHandler();
            const bool invoked = h != nullptr && h->getActions().invoke (juce::AccessibilityActionType::toggle);
            d.settle();
            expect (invoked && toggle->isOn() != was, "accessibility: a switch can be switched by the screen reader (" + toggle->getLabel() + ")");
            if (toggle->isOn() != was)
                toggle->setValueNow (was ? 1.0f : 0.0f);
        }
        else
            expect (false, "accessibility: there is a switch on the page (for the screen reader's toggle)");

        // A code chip is a button to a screen reader only when pressing it shows something (an
        // envelope, LFO, sequencer or macro in its panel); the others can only be dragged.
        int chipButtons = 0;
        juce::StringArray idleButtons;
        for (int tab = 0; tab < 2; ++tab)
        {
            d.cnoidal().showTab (tab);
            d.settle();
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* chip = dynamic_cast<ModChip*> (&c))
                {
                    const auto h = c.createAccessibilityHandler();
                    if (h == nullptr || h->getRole() != juce::AccessibilityRole::button)
                        return;
                    const int s = chip->source;
                    const bool shows = (s >= cno::ModSrc::Env1 && s <= cno::ModSrc::Env4) || (s >= cno::ModSrc::Lfo1 && s <= cno::ModSrc::Lfo4)
                                    || (s >= cno::ModSrc::Seq1 && s <= cno::ModSrc::Seq2)
                                    || (s >= cno::ModSrc::Macro1 && s < cno::ModSrc::Macro1 + cno::kNumMacros);
                    if (tab == 0 && shows && chip->onClick)
                        ++chipButtons;
                    else
                        idleButtons.add (juce::String (pages[tab]) + " " + chip->getText());
                }
            });
        }
        d.cnoidal().showTab (0);
        d.settle();
        expect (chipButtons >= 10 && idleButtons.isEmpty(), "accessibility: only the code chips that show something when pressed are buttons ("
                                                              + juce::String (chipButtons) + " that do; said of " + juce::String (idleButtons.size())
                                                              + " that do not: " + idleButtons.joinIntoString (", ").substring (0, 120) + ")");
    }

    // ---- the Play row's OCTAVE arrows move the keys shown, stop at the ends of MIDI, and are kept
    if (wanted ("keyboard-octave"))
    {
        struct Played : juce::MidiKeyboardState::Listener
        {
            int last = -1;
            void handleNoteOn (juce::MidiKeyboardState*, int, int note, float) override   { last = note; }
            void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override        {}
        } played;
        proc.keyboardState.addListener (&played);
        proc.uiKeyboardOctave.store (0);

        int lowestKey = -2;
        {
            UiDriver d (host);
            auto* down = dynamic_cast<juce::Button*> (d.find ("octaveDown"));
            auto* up = dynamic_cast<juce::Button*> (d.find ("octaveUp"));
            juce::MidiKeyboardComponent* keys = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c) { if (keys == nullptr) keys = dynamic_cast<juce::MidiKeyboardComponent*> (&c); });
            expect (down != nullptr && up != nullptr && keys != nullptr, "keyboard-octave: the Play row has the keyboard and its two OCTAVE arrows");
            if (down != nullptr && up != nullptr && keys != nullptr)
            {
                const auto leftKey = [&]
                {
                    played.last = -1;
                    d.click (d.at (*keys, 0.5f / 29.0f, 0.9f));     // the first white key, below the black ones
                    return played.last;
                };
                expect (leftKey() == 36, "keyboard-octave: the keys start at C1 (36) to begin with (" + juce::String (played.last) + ")");
                d.click (d.at (*up));
                expect (proc.uiKeyboardOctave.load() == 1 && leftKey() == 48,
                        "keyboard-octave: up moves them an octave higher, to C2 (" + juce::String (played.last) + ")");
                for (int i = 0; i < 6; ++i)
                    d.click (d.at (*down));
                expect (proc.uiKeyboardOctave.load() == -3 && ! down->isEnabled() && up->isEnabled() && leftKey() == 0,
                        "keyboard-octave: down stops at C-2, note 0, and is greyed out there (" + juce::String (played.last) + ")");
                for (int i = 0; i < 8; ++i)
                    d.click (d.at (*up));
                expect (proc.uiKeyboardOctave.load() == 3 && ! up->isEnabled() && leftKey() == 72,
                        "keyboard-octave: up stops with the top key at C8, note 120 (" + juce::String (played.last) + ")");
                d.click (d.at (*down));
                expect (proc.uiKeyboardOctave.load() == 2, "keyboard-octave: and goes back down from there");
            }
        }
        {
            UiDriver d (host);                                      // the window closed and opened again
            juce::MidiKeyboardComponent* keys = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c) { if (keys == nullptr) keys = dynamic_cast<juce::MidiKeyboardComponent*> (&c); });
            if (keys != nullptr)
            {
                played.last = -1;
                d.click (d.at (*keys, 0.5f / 29.0f, 0.9f));
                lowestKey = played.last;
            }
        }
        expect (lowestKey == 60, "keyboard-octave: a window opened again keeps the octave (first key " + juce::String (lowestKey) + ")");

        juce::MemoryBlock state;
        proc.getStateInformation (state);
        proc.uiKeyboardOctave.store (0);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (proc.uiKeyboardOctave.load() == 2, "keyboard-octave: and the project saves it (" + juce::String (proc.uiKeyboardOctave.load()) + ")");

        proc.keyboardState.removeListener (&played);
        proc.uiKeyboardOctave.store (0);
        host.run (4);
    }

    // ---- MACROS shows four at a time; the tabs and the codes M5 to M8 turn to the second four
    if (wanted ("macro-pages"))
    {
        UiDriver d (host);
        d.cnoidal().showTab (0);
        d.settle();
        auto* pages = d.find ("macroPages");
        const auto anyControlFor = [] (juce::Component& root, int paramId)     // shown or not
        {
            ParamControl* found = nullptr;
            std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
            {
                if (auto* p = dynamic_cast<ParamControl*> (&c); p != nullptr && p->paramId() == paramId && found == nullptr)
                    found = p;
                for (auto* child : c.getChildren())
                    walk (*child);
            };
            walk (root);
            return found;
        };
        auto* m1 = anyControlFor (d.root(), cno::pid::Macro1);
        auto* m5 = anyControlFor (d.root(), cno::pid::Macro5);
        expect (pages != nullptr && m1 != nullptr && m5 != nullptr && m1->isShowing() && ! m5->isShowing(),
                "macro-pages: MACROS has tabs, and shows macros 1 to 4 to begin with");
        if (pages != nullptr && m1 != nullptr && m5 != nullptr)
        {
            d.click (d.at (*pages, 0.6f, 0.5f));
            expect (m5->isShowing() && ! m1->isShowing(), "macro-pages: the second tab shows macros 5 to 8");
            d.click (d.at (*pages, 0.1f, 0.5f));
            expect (m1->isShowing() && ! m5->isShowing(), "macro-pages: and the first tab 1 to 4 again");

            ModChip* m7 = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* chip = dynamic_cast<ModChip*> (&c); chip != nullptr && m7 == nullptr && chip->source == cno::ModSrc::Macro7
                                                               && chip->findParentComponentOfClass<ModBar>() != nullptr)
                    m7 = chip;
            });
            expect (m7 != nullptr, "macro-pages: the code bar has M7");
            if (m7 != nullptr)
            {
                d.click (d.at (*m7));
                expect (m5->isShowing() && ! m1->isShowing(), "macro-pages: a click on M7 in the code bar turns to the second four");
            }
        }
        host.run (4);
    }

    // ---- A and B in the header switch between two sounds
    if (wanted ("compare-buttons"))
    {
        UiDriver d (host);
        auto* a = dynamic_cast<juce::Button*> (d.find ("compareA"));
        auto* b = dynamic_cast<juce::Button*> (d.find ("compareB"));
        expect (a != nullptr && b != nullptr && proc.compareSlot() == 0 && a->getToggleState() && ! b->getToggleState(),
                "compare-buttons: the header has A and B, with A playing");
        if (a != nullptr && b != nullptr)
        {
            const float tuneWas = proc.value (cno::pid::MasterTune);
            d.click (d.at (*b));
            expect (proc.compareSlot() == 1 && b->getToggleState() && ! a->getToggleState(), "compare-buttons: a click on B switches to B");
            proc.setValue (cno::pid::MasterTune, tuneWas + 7.0f);
            d.click (d.at (*b));
            expect (proc.compareSlot() == 1, "compare-buttons: a click on the side playing changes nothing");
            d.click (d.at (*a));
            expect (proc.compareSlot() == 0 && a->getToggleState() && std::abs (proc.value (cno::pid::MasterTune) - tuneWas) < 1.0e-3f,
                    "compare-buttons: and one on A goes back to A's sound");
            expect (b->getTooltip().contains (proc.otherSoundName()), "compare-buttons: B's tooltip names the sound on B (" + b->getTooltip() + ")");
            d.cnoidal().grabKeyboardFocus();
            proc.undo();
            proc.undo();
            proc.undo();
            d.settle();
            expect (proc.compareSlot() == 0 && ! proc.hasOtherSound() && a->getToggleState(), "compare-buttons: undone, the buttons follow");
        }
        host.run (4);
    }

    // ---- a right-click on a module offers Copy, and Paste of a module that fits. (The menu is
    // made and its items read here; shown, it would be a real window.)
    if (wanted ("module-menus"))
    {
        using M = CnoidalProcessor::Module;
        UiDriver d (host);
        d.cnoidal().showTab (0);
        d.settle();

        std::vector<Panel*> panels;
        eachVisible (d.root(), [&] (juce::Component& c) { if (auto* p = dynamic_cast<Panel*> (&c)) panels.push_back (p); });
        int oscs = 0, filters = 0, envs = 0, lfos = 0;
        LfoPanel* lfoPanel = nullptr;
        OscPanel* oscB = nullptr;
        for (auto* p : panels)
        {
            M kind = M::Fx;
            int index = -1;
            if (! p->shownModule (kind, index))
                continue;
            oscs += kind == M::Osc;
            filters += kind == M::Filter;
            envs += kind == M::Env;
            lfos += kind == M::Lfo;
            if (kind == M::Lfo) lfoPanel = dynamic_cast<LfoPanel*> (p);
            if (kind == M::Osc && index == 1) oscB = dynamic_cast<OscPanel*> (p);
        }
        expect (oscs == cno::kNumOscs && filters == cno::kNumFilters && envs == 1 && lfos == 1,
                "module-menus: VOICE's oscillators, filters, envelopes and LFOs each say which module they show");

        const auto items = [] (const juce::PopupMenu& m)
        {
            std::vector<std::pair<juce::String, bool>> list;
            for (juce::PopupMenu::MenuItemIterator it (m); it.next();)
                list.emplace_back (it.getItem().text, it.getItem().isEnabled);
            return list;
        };
        UiContext menus (proc);                 // (what the menu needs of the window: the processor)
        if (oscB != nullptr)
        {
            auto empty = items (moduleMenu (menus, *oscB, M::Osc, 1, "some text"));
            expect (empty.size() == 2 && empty[0] == std::make_pair (juce::String ("Copy Osc B"), true) && ! empty[1].second,
                    "module-menus: Osc B offers Copy Osc B, and no Paste while nothing fits");
            // (text nested 100,000 deep used to overflow the stack of the thread that read it)
            const auto deep = items (moduleMenu (menus, *oscB, M::Osc, 1, "{\"cnoidal\":1,\"module\":" + juce::String::repeatedString ("[", 100000)));
            expect (deep.size() == 2 && deep[1] == std::make_pair (juce::String ("Paste"), false),
                    "module-menus: a clipboard of text nested 100,000 deep offers no Paste either");

            proc.setValue (cno::oscParam (0, cno::OscP::Level), 0.25f);
            proc.endUndoGroup();
            const juce::String clip = proc.copyModule (M::Osc, 0);
            const auto menu = moduleMenu (menus, *oscB, M::Osc, 1, clip);
            const auto list = items (menu);
            expect (list.size() == 2 && list[1] == std::make_pair (juce::String ("Paste Osc A into Osc B"), true),
                    "module-menus: with Osc A copied, Paste Osc A into Osc B (" + (list.size() > 1 ? list[1].first : juce::String()) + ")");
            for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                if (it.getItem().text.startsWith ("Paste") && it.getItem().action)
                    it.getItem().action();
            d.settle();
            expect (std::abs (proc.value (cno::oscParam (1, cno::OscP::Level)) - 0.25f) < 1.0e-4f && proc.undoName() == "Paste into Osc B",
                    "module-menus: which pastes it, as a step of undo (" + proc.undoName() + ")");

            const auto reverbIntoDelay = items (moduleMenu (menus, *oscB, M::Fx, cno::Fx::Delay, proc.copyModule (M::Fx, cno::Fx::Reverb)));
            expect (reverbIntoDelay.size() == 2 && reverbIntoDelay[1] == std::make_pair (juce::String ("Paste Reverb (not into Delay)"), false),
                    "module-menus: a copied reverb is not offered to the delay");
        }
        if (lfoPanel != nullptr)
        {
            lfoPanel->select (cno::kNumLfos + 1);
            M kind = M::Fx;
            int index = -1;
            expect (lfoPanel->shownModule (kind, index) && kind == M::Seq && index == 1, "module-menus: with SEQ 2 chosen, the LFO block shows Seq 2");
            lfoPanel->select (0);
        }
        host.run (4);
    }

    // ---- TUNING on the PLAY line: lit while the tuning is not the usual one
    if (wanted ("tuning-button"))
    {
        UiDriver d (host);
        auto* button = dynamic_cast<FlatButton*> (d.find ("tuning"));
        expect (button != nullptr && button->isShowing() && ! button->lit, "tuning-button: PLAY has TUNING, not lit while the tuning is the usual one");
        if (button != nullptr)
        {
            const auto& scale = cno::builtInScales()[0];
            proc.setScale (scale.scl, scale.name);
            d.settle();
            expect (button->lit && button->getTooltip().contains (scale.name), "tuning-button: lit with a scale set, which its tooltip names (" + button->getTooltip() + ")");
            proc.resetScale();
            d.settle();
            expect (! button->lit, "tuning-button: and not once it is back to twelve equal steps");
            CnoidalProcessor::setKeepsTuning (true);
            proc.resetScale();                          // (the strip looks again whenever the sound changes)
            d.settle();
            expect (button->drawIcon != nullptr && button->getTooltip().contains ("kept when a preset loads"),
                    "tuning-button: a padlock, and a tooltip that says so, while \"keep my tuning\" is on (" + button->getTooltip() + ")");
            CnoidalProcessor::setKeepsTuning (false);
            proc.resetScale();
            d.settle();
            expect (button->drawIcon == nullptr, "tuning-button: and no padlock once it is off");
        }
        host.run (4);
    }

    // ---- a preset that changes the tuning the player has set says so at the bottom of the
    // window, in one line that tells how to keep it (docs/design-preset-tuning.md)
    if (wanted ("tuning-from-preset"))
    {
        UiDriver d (host);
        Toast* toast = nullptr;
        if (auto* root = d.find ("cnoidalRoot"))
            for (auto* c : root->getChildren())
                if (auto* t = dynamic_cast<Toast*> (c))
                    toast = t;
        const auto said = [&] { return toast != nullptr && toast->isVisible() ? toast->message() : juce::String(); };
        const auto& scale = cno::builtInScales()[3];
        const int init = proc.presets.indexOf ("Init", {}), other = proc.presets.indexOf ("Basic Saw", "Templates");
        expect (toast != nullptr && init >= 0 && other >= 0, "tuning-from-preset: (the window has its line for messages, and the bank Init and Basic Saw)");
        if (toast != nullptr && init >= 0 && other >= 0)
        {
            proc.setScale (scale.scl, scale.name);
            d.settle();
            toast->show ("Something else");
            proc.loadPreset (init);
            d.settle();
            expect (said() == "Tuning: 12 equal steps (from the preset). Lock your tuning in the TUNING menu.",
                    "tuning-from-preset: a preset with none, loaded over " + juce::String (scale.name) + ", says so (\"" + said() + "\")");
            toast->show ("Something else");
            proc.loadPreset (other);
            d.settle();
            expect (toast->message() == "Something else",
                    "tuning-from-preset: the next, where the tuning stays twelve equal steps, says nothing (\"" + toast->message() + "\")");

            CnoidalProcessor::setKeepsTuning (true);
            proc.setScale (scale.scl, scale.name);
            d.settle();
            toast->show ("Something else");
            proc.loadPreset (init);
            d.settle();
            expect (toast->message() == "Something else" && proc.scaleName() == juce::String (scale.name),
                    "tuning-from-preset: nor does one with \"keep my tuning\" on, as the scale stays (\"" + toast->message() + "\")");
            CnoidalProcessor::setKeepsTuning (false);
            proc.resetScale();
            proc.loadPreset (init);
            d.settle();
        }
        host.run (4);
    }

    // ---- TEMPO, in the standalone app only: arrows, typing, the clock the synth runs on, the project
    if (wanted ("standalone-tempo"))
    {
        {
            UiDriver d (host);
            expect (d.find ("tempo") == nullptr && d.find ("tempoUp") == nullptr, "standalone-tempo: a plug-in's window has no TEMPO (the host sets it)");
        }
        proc.ownTempoShown = true;
        proc.setOwnTempo (120.0f);
        {
            UiDriver d (host);
            auto* down = dynamic_cast<juce::Button*> (d.find ("tempoDown"));
            auto* up = dynamic_cast<juce::Button*> (d.find ("tempoUp"));
            auto* box = d.find ("tempo");
            expect (down != nullptr && up != nullptr && box != nullptr, "standalone-tempo: the standalone window has TEMPO and its two arrows");
            if (down != nullptr && up != nullptr && box != nullptr)
            {
                d.click (d.at (*up));
                expect (juce::exactlyEqual (proc.ownTempo.load(), 121.0f), "standalone-tempo: up is a beat a minute faster (" + juce::String (proc.ownTempo.load()) + ")");
                d.click (d.at (*down));
                d.click (d.at (*down));
                expect (juce::exactlyEqual (proc.ownTempo.load(), 119.0f), "standalone-tempo: down a beat slower (" + juce::String (proc.ownTempo.load()) + ")");

                const auto typeTempo = [&] (const juce::String& text)
                {
                    d.click (d.at (*box), juce::ModifierKeys::altModifier);
                    auto* t = d.valueBox();
                    if (t == nullptr)
                        return false;
                    t->setText (text, false);
                    d.press (juce::KeyPress (juce::KeyPress::returnKey));
                    return true;
                };
                expect (typeTempo ("92,5") && juce::exactlyEqual (proc.ownTempo.load(), 92.5f),
                        "standalone-tempo: a typed tempo is taken, with a decimal comma (" + juce::String (proc.ownTempo.load()) + ")");
                d.waitFor ([&] { return d.valueBox() == nullptr; }, 1000);
                const bool opened = typeTempo ("1000");
                expect (opened && d.valueBox() != nullptr && juce::exactlyEqual (proc.ownTempo.load(), 92.5f),
                        "standalone-tempo: one out of range is refused and the box stays open to put it right");
                d.press (juce::KeyPress (juce::KeyPress::escapeKey));
                expect (d.waitFor ([&] { return d.valueBox() == nullptr; }, 1000), "standalone-tempo: Escape closes the box");
            }
        }
        host.run (8);
        const float heard = proc.engine().display().bpm.load();
        expect (std::abs (heard - 92.5f) < 0.01f, "standalone-tempo: the synth runs at the tempo set (" + juce::String (heard) + ")");

        juce::MemoryBlock state;
        proc.getStateInformation (state);
        proc.setOwnTempo (120.0f);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (juce::exactlyEqual (proc.ownTempo.load(), 92.5f), "standalone-tempo: and the project saves it (" + juce::String (proc.ownTempo.load()) + ")");

        proc.ownTempoShown = false;
        proc.setOwnTempo (120.0f);
        host.run (4);
    }

    // ---- the effects rack from the keyboard and to a screen reader: every slot and every effect
    // of the pool is an item that takes the keyboard and is a button with a name; Return, the
    // arrows, Option-arrows and Delete add, choose, move and remove effects; MOVE UP and DOWN do
    // what a drag does; and the controls of every effect can be reached by putting it in the rack.
    if (wanted ("fx-rack-keys"))
    {
        const cno::FxRack before = proc.patch().fxRack;
        cno::FxRack start = cno::FxRack::empty();
        for (int fx : { cno::Fx::Distortion, cno::Fx::Chorus, cno::Fx::Delay })
            start.slot[start.count++] = (uint8_t) fx;
        proc.setFxRack (start, "Test rack");
        host.run (2);

        UiDriver d (host);
        d.cnoidal().showTab (1);
        d.settle();

        const auto said = [] (juce::Component& c, bool help = false)
        {
            const auto h = c.createAccessibilityHandler();
            return h == nullptr ? juce::String() : (help ? h->getHelp() : h->getTitle());
        };
        const auto items = [&]
        {
            std::vector<FocusItem*> found;
            eachVisible (d.root(), [&] (juce::Component& c) { if (auto* f = dynamic_cast<FocusItem*> (&c)) found.push_back (f); });
            return found;
        };
        const auto slotItem = [&] (int slot) -> FocusItem*         // "Slot 2: Chorus", "Slot 4: empty, ..."
        {
            for (auto* f : items())
                if (said (*f).startsWith ("Slot " + juce::String (slot + 1) + ":"))
                    return f;
            return nullptr;
        };
        const auto poolItem = [&] (int fx) -> FocusItem*            // "Delay", "Delay, in slot 3"
        {
            for (auto* f : items())
                if (said (*f).upToFirstOccurrenceOf (",", false, false) == cno::fxName (fx))
                    return f;
            return nullptr;
        };
        const auto rackText = [&]
        {
            juce::StringArray names;
            const auto& r = proc.patch().fxRack;
            for (int i = 0; i < r.count; ++i)
                names.add (cno::fxName (r.slot[i]));
            return names.joinIntoString (", ");
        };
        const auto focused = [&]
        {
            for (auto* f : items())
                if (f->hasKeyboardFocus (false))
                    return said (*f);
            return juce::String ("nothing");
        };

        // what a keyboard and a screen reader find: three slots, the open one, the 24 effects
        {
            int bad = 0;
            juce::String firstBad;
            const auto all = items();
            for (auto* f : all)
            {
                const auto h = static_cast<juce::Component&> (*f).createAccessibilityHandler();
                const bool ok = h != nullptr && h->getRole() == juce::AccessibilityRole::button && h->getTitle().isNotEmpty()
                             && h->getHelp().isNotEmpty() && h->getActions().contains (juce::AccessibilityActionType::press)
                             && f->getWantsKeyboardFocus() && f->getWidth() > 0 && f->getHeight() > 0;
                if (! ok && bad++ == 0)
                    firstBad = h != nullptr ? h->getTitle() : juce::String ("one with no handler");
            }
            expect ((int) all.size() == 3 + 1 + cno::Fx::Count && bad == 0,
                    "fx-rack-keys: each slot, the open slot and each of the 24 effects of the pool is a named button that takes the keyboard ("
                        + juce::String ((int) all.size()) + " items, " + juce::String (bad) + " not" + (bad > 0 ? ": " + firstBad : juce::String()) + ")");
            auto* chorus = slotItem (1);
            expect (chorus != nullptr && said (*chorus).startsWith ("Slot 2: Chorus") && slotItem (3) != nullptr && said (*slotItem (3)).contains ("empty"),
                    "fx-rack-keys: a slot is read with its number and effect, the open one as empty (" + (chorus != nullptr ? said (*chorus) : juce::String ("none")) + ")");
            auto* delay = poolItem (cno::Fx::Delay);
            auto* reverb = poolItem (cno::Fx::Reverb);
            expect (delay != nullptr && said (*delay) == "Delay, in slot 3" && reverb != nullptr && said (*reverb) == "Reverb",
                    "fx-rack-keys: an effect of the pool says whether it is in the rack, and where");
            const auto menu = chorus != nullptr ? static_cast<juce::Component&> (*chorus).createAccessibilityHandler() : nullptr;
            expect (menu != nullptr && menu->getActions().contains (juce::AccessibilityActionType::showMenu),
                    "fx-rack-keys: a slot offers its menu (copy and paste) to a screen reader");
        }

        // Down goes down the slots and on to the open one, Up comes back
        if (auto* first = slotItem (0))
        {
            first->grabKeyboardFocus();
            d.settle();
            d.press (juce::KeyPress (juce::KeyPress::downKey));
            expect (focused().startsWith ("Slot 2: Chorus"), "fx-rack-keys: Down goes to the next slot (" + focused() + ")");
            d.press (juce::KeyPress (juce::KeyPress::downKey));
            d.press (juce::KeyPress (juce::KeyPress::downKey));
            expect (focused().startsWith ("Slot 4: empty"), "fx-rack-keys: and past the last effect to the open slot (" + focused() + ")");
            d.press (juce::KeyPress (juce::KeyPress::upKey));
            expect (focused().startsWith ("Slot 3: Delay"), "fx-rack-keys: Up comes back (" + focused() + ")");
        }
        else
            expect (false, "fx-rack-keys: the first slot is there to start from");

        // Return on the open slot selects it, and Return on an effect of the pool adds it there
        if (auto* open = slotItem (3))
        {
            open->grabKeyboardFocus();
            d.settle();
            d.press (juce::KeyPress (juce::KeyPress::returnKey));
            expect (said (*open).endsWith ("selected"), "fx-rack-keys: Return selects the open slot (" + said (*open) + ")");
        }
        if (auto* reverb = poolItem (cno::Fx::Reverb))
        {
            expect (said (*reverb, true).contains ("add it to the rack, in slot 4"), "fx-rack-keys: the pool says what a press would do (" + said (*reverb, true) + ")");
            reverb->grabKeyboardFocus();
            d.settle();
            d.press (juce::KeyPress (juce::KeyPress::returnKey));
            expect (rackText() == "Distortion, Chorus, Delay, Reverb", "fx-rack-keys: and Return on Reverb in the pool adds it there (" + rackText() + ")");
            expect (reverb->hasKeyboardFocus (false), "fx-rack-keys: the keyboard stays on the effect picked");
            d.press (juce::KeyPress (juce::KeyPress::upKey));
            expect (focused().startsWith ("Delay"), "fx-rack-keys: Up in the pool goes to the effect above in its column (" + focused() + ")");
            d.press (juce::KeyPress (juce::KeyPress::leftKey));
            expect (focused() != "nothing" && ! focused().startsWith ("Delay"), "fx-rack-keys: Left to the column beside it (" + focused() + ")");

            // a click on a fader still gives the keyboard to the page, not to an item near it
            if (auto* drive = controlFor (d.root(), cno::pid::DistDrive))
            {
                d.click (d.at (*drive, 0.5f, 0.7f));
                expect (dynamic_cast<FxPage*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr,
                        "fx-rack-keys: a click on a fader in the rack gives the keyboard to the page, as before (" + focused() + ")");
            }
            else
                expect (false, "fx-rack-keys: Distortion's DRIVE is on the page");
            if (auto* first = slotItem (0))
            {
                first->grabKeyboardFocus();
                d.settle();
                d.press (juce::KeyPress (juce::KeyPress::tabKey));
                expect (focused().startsWith ("Slot 2:"), "fx-rack-keys: Tab goes from slot to slot (" + focused() + ")");
            }
            if (auto* open = slotItem (4))
            {
                open->grabKeyboardFocus();
                d.settle();
                d.press (juce::KeyPress (juce::KeyPress::tabKey));
                expect (focused() == "Distortion, in slot 1", "fx-rack-keys: and from the open slot on to the pool, its first effect first (" + focused() + ")");
            }
        }
        else
            expect (false, "fx-rack-keys: Reverb is in the pool");

        // Option-Up and Option-Down move an effect, Delete takes it out
        if (auto* reverbSlot = slotItem (3))
        {
            reverbSlot->grabKeyboardFocus();
            d.settle();
            d.press (juce::KeyPress (juce::KeyPress::upKey, juce::ModifierKeys::altModifier, 0));
            d.settle (200);                                         // (the rows slide into place)
            expect (rackText() == "Distortion, Chorus, Reverb, Delay" && reverbSlot->hasKeyboardFocus (false)
                     && said (*reverbSlot).startsWith ("Slot 3: Reverb"),
                    "fx-rack-keys: Option-Up moves the effect up a slot, and the keyboard goes with it (" + rackText() + "; " + focused() + ")");
            d.press (juce::KeyPress (juce::KeyPress::downKey, juce::ModifierKeys::altModifier, 0));
            d.press (juce::KeyPress (juce::KeyPress::downKey, juce::ModifierKeys::altModifier, 0));
            d.settle (200);
            expect (rackText() == "Distortion, Chorus, Delay, Reverb", "fx-rack-keys: Option-Down moves it down, and no further than the last (" + rackText() + ")");
            d.press (juce::KeyPress (juce::KeyPress::deleteKey));
            expect (rackText() == "Distortion, Chorus, Delay" && focused().startsWith ("Slot 4: empty"),
                    "fx-rack-keys: Delete takes it out, and the keyboard goes to the slot that is now there (" + rackText() + "; " + focused() + ")");
            proc.undo();
            host.run (2);
            d.settle();
            expect (rackText() == "Distortion, Chorus, Delay, Reverb", "fx-rack-keys: each is a step of undo (" + rackText() + ")");
        }

        // MOVE UP and MOVE DOWN, under the rack, do it for the selected slot
        if (auto* chorus = slotItem (1))
        {
            static_cast<juce::Component&> (*chorus).createAccessibilityHandler()->getActions().invoke (juce::AccessibilityActionType::press);
            d.settle();
            juce::Button *up = nullptr, *down = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* b = dynamic_cast<juce::Button*> (&c))
                {
                    if (b->getTitle() == "Move Chorus up")   up = b;
                    if (b->getTitle() == "Move Chorus down") down = b;
                }
            });
            expect (up != nullptr && down != nullptr && up->isEnabled() && down->isEnabled(),
                    "fx-rack-keys: a screen reader's press selects a slot, and the arrows under the rack are named for its effect");
            if (up != nullptr && down != nullptr)
            {
                d.click (d.at (*down));
                d.settle (200);
                expect (rackText() == "Distortion, Delay, Chorus, Reverb", "fx-rack-keys: the down arrow moves it a slot down (" + rackText() + ")");
                d.click (d.at (*up));
                d.click (d.at (*up));
                d.settle (200);
                expect (rackText() == "Chorus, Distortion, Delay, Reverb" && ! up->isEnabled(),
                        "fx-rack-keys: the up arrow moves it up, and is off in the first slot (" + rackText() + ")");
            }
        }

        // every effect's controls can be reached: a screen reader's press on it in the pool puts it
        // in the selected slot, and its switch and controls are then there to be read and set
        {
            juce::StringArray unreachable;
            for (int fx = 0; fx < cno::Fx::Count; ++fx)
            {
                if (auto* first = slotItem (0))
                    static_cast<juce::Component&> (*first).createAccessibilityHandler()->getActions().invoke (juce::AccessibilityActionType::press);
                d.settle (20);
                auto* item = poolItem (fx);
                if (item != nullptr)
                    static_cast<juce::Component&> (*item).createAccessibilityHandler()->getActions().invoke (juce::AccessibilityActionType::press);
                d.settle (20);
                auto* power = controlFor (d.root(), cno::fxOnParam (fx));
                int controls = 0;                           // (a synced time shows its division, not its time)
                for (int id = cno::fxOnParam (fx) + 1; id < cno::fxOnParam (fx) + cno::fxParamCount (fx); ++id)
                    if (auto* c = controlFor (d.root(), id); c != nullptr && c->isShowing() && c->createAccessibilityHandler() != nullptr)
                        ++controls;
                const bool ok = item != nullptr && proc.patch().fxRack.contains (fx) && power != nullptr && power->isShowing()
                             && controls >= juce::jmin (2, cno::fxParamCount (fx) - 1);
                if (! ok)
                    unreachable.add (cno::fxName (fx));
            }
            expect (unreachable.isEmpty(), "fx-rack-keys: the controls of every effect can be reached from the pool ("
                                               + (unreachable.isEmpty() ? juce::String ("all 24") : "not: " + unreachable.joinIntoString (", ")) + ")");
        }

        d.close();
        proc.setFxRack (before, "Test rack");
        host.run (2);
    }

    // ---- a right-click (or a Control-click on a Mac) asks for a menu wherever it lands. On the
    // drawings, the pool of effects, the wavetable editor, the buttons and the tabs it used to be
    // taken for a click, and edited the sound. Now it changes nothing, and on a drawing it opens the
    // menu of the block it is in (Copy, Paste), as on the block's title.
    if (wanted ("right-clicks"))
    {
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
        UiDriver d (host);
        GestureLog log (proc);
        const auto mouse = juce::MouseInputSource::InputSourceType::mouse;

        // Pressed, moved by `by` while held (whileHeld is asked then), and let go: with the right
        // button, or with Control and the left one. A menu it opens is a part of the editor's window
        // (menuOptions gives every menu of the editor the window as its parent), so nothing shows on
        // the real screen; and it is closed again before anything else can run, no timer of it
        // included. Returns whether one opened.
        const auto rightClick = [&] (juce::Point<float> p, juce::Point<float> by = {}, bool control = false,
                                     const std::function<void()>& whileHeld = {})
        {
            const juce::ModifierKeys keys (control ? juce::ModifierKeys::ctrlModifier : 0);
            const juce::ModifierKeys button (control ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys::rightButtonModifier);
            const auto was = juce::ModifierKeys::currentModifiers;
            juce::ModifierKeys::currentModifiers = keys;        // (JUCE reads the keys from its own record of them)
            d.send (p, {});                                     // the mouse comes over it
            const auto t = juce::Time::currentTimeMillis();
            d.peer->handleMouseEvent (mouse, p, button, 0.0f, 0.0f, t);
            bool menu = juce::PopupMenu::dismissAllActiveMenus();
            for (int i = 1; i <= 4; ++i)
            {
                d.peer->handleMouseEvent (mouse, p + by * ((float) i / 4.0f), button, 0.0f, 0.0f, t + 10 * i);
                menu = juce::PopupMenu::dismissAllActiveMenus() || menu;
            }
            if (whileHeld)
                whileHeld();
            d.peer->handleMouseEvent (mouse, p + by, {}, 0.0f, 0.0f, t + 50);
            menu = juce::PopupMenu::dismissAllActiveMenus() || menu;
            juce::ModifierKeys::currentModifiers = was;
            d.settle();
            return menu;
        };

        // the sound as it is: every value, the patch, the undo step and the gestures the host heard
        struct Seen { std::vector<float> values; Patch patch; juce::String undo; int gestures = 0; };
        const auto look = [&]
        {
            Seen s;
            for (int i = 0; i < cno::kNumParams; ++i)
                s.values.push_back (proc.value (i));
            s.patch = proc.patch();
            s.undo = proc.undoName();
            s.gestures = log.begun;
            return s;
        };
        const auto changes = [&] (const Seen& was)
        {
            juce::StringArray what;
            for (int i = 0; i < cno::kNumParams; ++i)
                if (! juce::exactlyEqual (proc.value (i), was.values[(size_t) i]))
                    what.add (juce::String (cno::paramInfo (i).name));
            if (! proc.patch().sameAs (was.patch)) what.add ("the patch");
            if (proc.undoName() != was.undo) what.add ("a step of undo (" + proc.undoName() + ")");
            if (log.begun != was.gestures) what.add (juce::String (log.begun - was.gestures) + " gestures");
            return what.isEmpty() ? juce::String ("nothing") : what.joinIntoString (", ");
        };
        // right-clicked (and dragged) at p: what changed, and whether a menu opened
        const auto tryIt = [&] (const juce::String& what, juce::Point<float> p, juce::Point<float> by = {}, bool menuWanted = true, bool control = false)
        {
            const Seen before = look();
            const bool menu = rightClick (p, by, control);
            const juce::String changed = changes (before);
            expect (changed == "nothing" && menu == menuWanted,
                    "right-clicks: " + what + " (changed: " + changed + "; " + (menu ? "a menu opened" : "no menu") + ")");
        };
        const auto buttonTitled = [&] (const juce::String& title)
        {
            juce::Button* found = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c) { if (auto* b = dynamic_cast<juce::Button*> (&c); b != nullptr && found == nullptr && b->getTitle() == title) found = b; });
            return found;
        };

        // ---- VOICE: the oscillator, filter, envelope, LFO and step drawings
        d.cnoidal().showTab (0);
        proc.setValue (cno::oscParam (0, cno::OscP::Type), (float) cno::OscType::Sample);
        proc.setValue (cno::oscParam (0, cno::OscP::SmpLoop), (float) cno::LoopMode::Forward);
        proc.setValue (cno::oscParam (0, cno::OscP::Pos), 0.0f);
        proc.setValue (cno::oscParam (0, cno::OscP::SmpLoopStart), 0.0f);
        proc.setValue (cno::oscParam (0, cno::OscP::SmpLoopEnd), 1.0f);
        d.settle();
        if (auto* osc = d.first<OscDisplay>())
        {
            // (the auditor's case: it moved LOOP END from 1.0 to 0.8, a step of undo)
            tryIt ("on the sample's picture it moves no marker, and opens the oscillator's menu", d.at (*osc, 0.8f, 0.5f));
            proc.setValue (cno::oscParam (0, cno::OscP::Type), (float) cno::OscType::Wavetable);
            d.settle();
            tryIt ("dragged across the wavetable's picture it moves no position", d.at (*osc, 0.3f, 0.5f), { 60.0f, 0.0f });

            // a double right-click opened the wavetable editor
            const auto p = d.at (*osc, 0.5f, 0.5f);
            rightClick (p);
            rightClick (p);
            expect (d.find ("wavetableEditor") == nullptr, "right-clicks: a double right-click on the wavetable's picture does not open the wavetable editor");
            for (int i = 0; i < 2 && d.find ("wavetableEditor") != nullptr; ++i)
                d.press (juce::KeyPress (juce::KeyPress::escapeKey));
            pump (450);                                         // (past the time of a double-click)
        }
        else
            expect (false, "right-clicks: VOICE shows the oscillator's picture");

        if (auto* filter = d.first<FilterDisplay>())
        {
            tryIt ("dragged across the filter's curve it sets no cutoff or resonance, and opens the filter's menu", d.at (*filter, 0.4f, 0.5f), { 40.0f, -25.0f });
           #if JUCE_MAC
            tryIt ("and a Control-click there is a right-click", d.at (*filter, 0.6f, 0.5f), { 40.0f, -25.0f }, true, true);
           #endif
        }
        else
            expect (false, "right-clicks: VOICE shows the filter's curve");

        if (auto* env = d.first<EnvDisplay>())
        {
            // a corner or a curve: where a press of the left button starts a drag (and is let go at once)
            std::optional<juce::Point<float>> spot;
            for (float y : { 0.5f, 0.3f, 0.7f, 0.15f, 0.85f })
                for (float x : { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f })
                    if (! spot)
                    {
                        const auto p = d.at (*env, x, y);
                        const int before = log.begun;
                        d.pointer (p, false);
                        d.pointer (p, true);
                        d.pointer (p, false);
                        if (log.begun > before)
                            spot = p;
                    }
            pump (450);
            expect (spot.has_value(), "right-clicks: (the envelope has a handle to drag)");
            if (spot)
                tryIt ("dragged from a handle of the envelope it sets nothing, and opens the envelope's menu", *spot, { 30.0f, -20.0f });
        }
        else
            expect (false, "right-clicks: VOICE shows the envelope");

        auto* lfoTab = d.find ("lfoTab1");
        auto* lfo = d.first<LfoEditor>();
        if (lfoTab != nullptr && lfo != nullptr)
        {
            d.click (d.at (*lfoTab));
            proc.setValue (cno::lfoParam (0, cno::LfoP::Type), (float) cno::LfoType::Shape);
            cno::LfoShape shape;
            shape.add (0.0f, 0.0f);
            shape.add (0.5f, 1.0f);
            shape.add (1.0f, 0.0f);
            proc.setLfoShape (0, shape);
            d.settle (120);
            const auto pl = lfo->getLocalBounds().toFloat().reduced (3.0f, 4.0f).withTrimmedBottom (-2.0f);     // (LfoEditor::plot)
            const auto top = d.root().getLocalPoint (lfo, juce::Point<float> (pl.getCentreX(), pl.getY()));
            tryIt ("dragged from a point of the LFO's shape it moves no point, and opens the LFO's menu", top, { 0.0f, 25.0f });

            if (auto* tab2 = dynamic_cast<ModChip*> (d.find ("lfoTab2")))
            {
                rightClick (d.at (*tab2));
                expect (! tab2->selected, "right-clicks: a right-click on the LFO 2 tab is not a click on it");
            }
            // a modulation code dragged with the right button: dropped on a knob, it made a route
            ModChip* code = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* chip = dynamic_cast<ModChip*> (&c); chip != nullptr && code == nullptr && ! chip->tabLook && chip->source == cno::ModSrc::Lfo1
                                                               && dynamic_cast<ModBar*> (chip->getParentComponent()) != nullptr)
                    code = chip;
            });
            if (code != nullptr)
            {
                bool dragging = false;
                rightClick (d.at (*code), { 0.0f, 12.0f }, false, [&]
                {
                    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (code))
                        dragging = container->isDragAndDropActive();
                });
                expect (! dragging, "right-clicks: a modulation code dragged with the right button is not dragged");
            }
            else
                expect (false, "right-clicks: (the code bar has LFO 1's code)");
        }
        else
            expect (false, "right-clicks: VOICE shows the LFO tabs and shape");

        if (auto* seqTab = d.find ("seqTab1"))
        {
            d.click (d.at (*seqTab));
            auto* steps = dynamic_cast<StepEditor*> (d.find ("stepEditor"));
            expect (steps != nullptr && steps->isShowing(), "right-clicks: (S1's steps are shown)");
            if (steps != nullptr && steps->isShowing())
            {
                const float stepW = (float) steps->getWidth() / (float) cno::kMaxSeqSteps / (float) steps->getWidth();
                tryIt ("on a step it draws nothing, and opens the sequencer's menu", d.at (*steps, 3.5f * stepW, 0.25f));
                cno::SeqPattern pattern = proc.patch().lfos.seq[0];
                pattern.value[5] = 0.6f;
                proc.setSeqPattern (0, pattern);
                d.settle();
                pump (450);
                const Seen before = look();
                rightClick (d.at (*steps, 5.5f * stepW, 0.5f));
                rightClick (d.at (*steps, 5.5f * stepW, 0.5f));
                expect (changes (before) == "nothing", "right-clicks: and a double right-click on a step does not set it to zero (changed: " + changes (before) + ")");
                pump (450);
                rightClick (d.at (*steps, 1.0f - 20.0f / (float) steps->getWidth(), 6.0f / (float) steps->getHeight()));
                expect (! steps->isEditingChance(), "right-clicks: a right-click on CHANCE does not switch the bars to chance");
            }
        }
        else
            expect (false, "right-clicks: VOICE has S1's tab");

        // ---- the buttons and tabs
        if (auto* more = d.find ("oscMoreA"))                  // (the arrows are on the open row)
            d.click (d.at (*more));
        if (auto* next = buttonTitled ("Next wavetable"))
            tryIt ("on the oscillator's arrow it does not step to the next wavetable, and opens the oscillator's menu", d.at (*next));
        else
            expect (false, "right-clicks: (osc A's open row has an arrow to the next wavetable)");
        if (auto* sideB = d.find ("compareB"))
        {
            const int slot = proc.compareSlot();
            const bool menu = rightClick (d.at (*sideB));
            expect (proc.compareSlot() == slot && menu, "right-clicks: on B it offers its menu (copy one side to the other), as before, and does not switch");
        }
        if (auto* pages = dynamic_cast<Segmented*> (d.find ("pageTabs")); pages != nullptr && pages->getNumChildComponents() >= 2)
        {
            rightClick (d.at (*pages->getChildComponent (1)));
            expect (pages->getSelected() == 0, "right-clicks: on EFFECTS at the top it does not turn the page");
        }
        else
            expect (false, "right-clicks: (the page tabs are there)");

        // ---- EFFECTS: the pool and REMOVE
        cno::FxRack rack = cno::FxRack::empty();
        for (int fx : { cno::Fx::Distortion, cno::Fx::Chorus, cno::Fx::Delay })
            rack.slot[rack.count++] = (uint8_t) fx;
        proc.setFxRack (rack, "Test rack");
        d.cnoidal().showTab (1);
        d.settle();
        const auto inPool = [&] (int fx)                       // an effect of the pool that is not in the rack
        {
            FocusItem* found = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* f = dynamic_cast<FocusItem*> (&c); f != nullptr && found == nullptr)
                    if (const auto h = c.createAccessibilityHandler(); h != nullptr && h->getTitle() == cno::fxName (fx))
                        found = f;
            });
            return found;
        };
        if (auto* hyper = inPool (cno::Fx::Hyper))
            tryIt ("on Hyper in the pool it changes nothing in the rack", d.at (*hyper), {}, false);    // (it swapped Distortion for Hyper)
        else
            expect (false, "right-clicks: (Hyper is in the pool)");
       #if JUCE_MAC
        if (auto* phaser = inPool (cno::Fx::Phaser))
            tryIt ("nor does a Control-click on Phaser", d.at (*phaser), {}, false, true);
       #endif
        proc.setFxRack (rack, "Test rack");                     // (as it was, whatever the clicks did)
        d.settle();
        if (auto* remove = buttonTitled ("Remove Distortion"))
            tryIt ("on REMOVE it takes nothing out of the rack", d.at (*remove), {}, false);
        else
            expect (false, "right-clicks: (REMOVE is under the rack, for Distortion)");

        // ---- ROUTING: a route's amount, its bipolar switch and its cross
        {
            cno::ModMatrix m = proc.patch().matrix;
            m.add (cno::ModSrc::Lfo1, cno::filterParam (0, cno::FltP::Cutoff), 0.5f, false);
            proc.setModMatrix (m);
        }
        d.cnoidal().showTab (2);
        d.settle (120);
        auto* cross = buttonTitled ("Remove this route");
        auto* bipolar = buttonTitled ("Bipolar");
        juce::Component* amount = nullptr;
        if (cross != nullptr && cross->getParentComponent() != nullptr)
            for (auto* c : cross->getParentComponent()->getChildren())
                if (dynamic_cast<juce::Button*> (c) == nullptr)
                    amount = c;
        expect (cross != nullptr && bipolar != nullptr && amount != nullptr, "right-clicks: (ROUTING shows the route, its amount, its switch and its cross)");
        if (amount != nullptr)
        {
            tryIt ("dragged along a route's amount it sets no amount", d.at (*amount, 0.4f, 0.5f), { 50.0f, 0.0f }, false);
            const Seen before = look();
            rightClick (d.at (*amount, 0.4f, 0.5f));
            rightClick (d.at (*amount, 0.4f, 0.5f));
            expect (changes (before) == "nothing", "right-clicks: and a double right-click does not set it to zero (changed: " + changes (before) + ")");
            pump (450);
        }
        if (bipolar != nullptr)
            tryIt ("on a route's bipolar switch it does not switch it", d.at (*bipolar), {}, false);
        if (cross != nullptr)
            tryIt ("on a route's cross it does not remove the route", d.at (*cross), {}, false);

        // ---- the wavetable editor: the wave and the harmonics
        d.cnoidal().showTab (0);
        d.settle();
        d.cnoidal().showWavetableEditor (0, false);
        d.settle (120);
        auto* wave = d.find ("wavetableWave");
        auto* bars = d.find ("wavetableBars");
        auto* stepBack = dynamic_cast<juce::Button*> (d.find ("wavetableUndo"));
        expect (wave != nullptr && bars != nullptr && stepBack != nullptr && ! stepBack->isEnabled(), "right-clicks: (the wavetable editor is open, with nothing to undo)");
        if (wave != nullptr && bars != nullptr && stepBack != nullptr)
        {
            rightClick (d.at (*wave, 0.2f, 0.3f), { 80.0f, 40.0f });
            expect (! stepBack->isEnabled(), "right-clicks: dragged across the wave in the wavetable editor it draws nothing");
            rightClick (d.at (*bars, 0.1f, 0.3f), { 80.0f, 10.0f });
            expect (! stepBack->isEnabled(), "right-clicks: nor across its harmonics");
        }
        for (int i = 0; i < 2 && d.find ("wavetableEditor") != nullptr; ++i)
            d.press (juce::KeyPress (juce::KeyPress::escapeKey));

        // ---- the preset browser: it loaded the sound right-clicked, and the one loaded again
        d.cnoidal().showBrowser (true);
        d.settle (120);
        auto* browser = dynamic_cast<PresetBrowser*> (d.find ("presetBrowser"));
        auto* list = dynamic_cast<juce::ListBox*> (d.find ("presetList"));
        expect (browser != nullptr && list != nullptr && list->getListBoxModel() != nullptr, "right-clicks: (the browser shows its list)");
        if (browser != nullptr && list != nullptr && list->getListBoxModel() != nullptr)
        {
            const int loaded = proc.currentPresetIndex(), lit = list->getSelectedRow();
            const auto rowAt = [&] (int r) { return d.root().getLocalPoint (list, list->getRowPosition (r, true).getCentre().toFloat()); };
            int other = -1;
            for (int r = 0; r < list->getListBoxModel()->getNumRows() && other < 0; ++r)
                if (r != lit && browser->shownPreset (r) != loaded && list->getLocalBounds().reduced (0, 4).contains (list->getRowPosition (r, true).getCentre()))
                    other = r;
            expect (other >= 0, "right-clicks: (the list shows another sound)");
            if (other >= 0)
            {
                rightClick (rowAt (other));
                d.waitFor ([&] { return proc.currentPresetIndex() != loaded; }, 600);       // (a sound is loaded in the background)
                expect (proc.currentPresetIndex() == loaded && list->getSelectedRow() == lit,
                        "right-clicks: on a sound in the browser it does not load it, and the row of the sound loaded stays lit");
            }
            if (lit >= 0)
            {
                proc.setValue (cno::pid::MasterVolume, proc.value (cno::pid::MasterVolume) - 3.0f);
                pump (450);
                const Seen before = look();
                rightClick (rowAt (lit));
                d.waitFor ([&] { return changes (before) != "nothing"; }, 600);
                expect (changes (before) == "nothing", "right-clicks: nor on the sound loaded, over the changes made to it (changed: " + changes (before) + ")");
            }
        }
        d.cnoidal().showBrowser (false);

        d.close();
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
    }

    // ---- a user sound's picture in the browser unpacks the one frame it draws. It read the sound
    // whole, building every table it carries: most of a second for a sound with three big ones.
    if (wanted ("browser-user-shapes"))
    {
        // a sound with a table of its own of 256 frames on each oscillator, each frame a wave of its own
        constexpr int frames = cno::Wavetable::kMaxFrames, size = cno::Wavetable::kFrameSize;
        Patch patch;
        std::vector<float> values ((size_t) cno::kNumParams);
        for (int i = 0; i < cno::kNumParams; ++i)
            values[(size_t) i] = cno::paramTable()[(size_t) i].def;
        for (int o = 0; o < cno::kNumOscs; ++o)
        {
            std::vector<float> samples ((size_t) frames * size);
            for (int f = 0; f < frames; ++f)
                for (int n = 0; n < size; ++n)
                {
                    const float phase = juce::MathConstants<float>::twoPi * (float) n / (float) size;
                    samples[(size_t) (f * size + n)] = 0.6f * std::sin (phase * (float) (1 + (f + o) % 5)) + 0.3f * std::sin (phase * (float) (2 + f % 7) + (float) o);
                }
            const juce::String name = "Picture " + juce::String (o + 1);
            patch.userTables[name] = cno::Wavetable::fromFrames (name.toStdString(), samples.data(), frames, cno::Wavetable::Normalize::None);
            patch.osc[o].table = "user:" + name;
            values[(size_t) cno::oscParam (o, cno::OscP::Type)] = (float) cno::OscType::Wavetable;
        }
        const auto& posInfo = cno::paramInfo (cno::oscParam (0, cno::OscP::Pos));
        values[(size_t) cno::oscParam (0, cno::OscP::Pos)] = posInfo.min + 0.37f * (posInfo.max - posInfo.min);       // frame 95 of 256
        patch.category = "Test";
        patch.name = "Picture Test";
        const juce::var data = patch.toVar (values.data());

        // the picture as it was made: from the sound read whole (every table built), and as it is made now
        std::vector<float> was, now;
        double wholeMs = 1.0e9, pictureMs = 1.0e9;
        for (int k = 0; k < 2; ++k)
        {
            Patch whole;
            std::vector<float> wholeValues ((size_t) cno::kNumParams);
            juce::String error;
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            if (Patch::fromVar (data, whole, wholeValues.data(), error))
                was = oscShape (whole, wholeValues.data(), 96);
            wholeMs = juce::jmin (wholeMs, juce::Time::getMillisecondCounterHiRes() - t0);
        }
        for (int k = 0; k < 3; ++k)
        {
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            now = presetShape (data, 96);
            pictureMs = juce::jmin (pictureMs, juce::Time::getMillisecondCounterHiRes() - t0);
        }
        float off = was.size() == 96 && now.size() == 96 ? 0.0f : 1.0f;
        for (size_t i = 0; i < juce::jmin (was.size(), now.size()); ++i)
            off = juce::jmax (off, std::abs (was[i] - now[i]));
        expect (off < 1.0e-6f, "browser-user-shapes: a user sound's picture is the frame of its own table that it starts on (off by " + juce::String (off, 7) + ")");
        expect (pictureMs * 20.0 < wholeMs, "browser-user-shapes: made without building the sound's three tables of 256 frames (" + juce::String (pictureMs, 2)
                                                + " ms; reading the sound whole takes " + juce::String (wholeMs, 1) + " ms)");

        // the browser makes such pictures in the background, as soon as it opens
        juce::StringArray saved;
        for (int k = 0; k < 4; ++k)
        {
            juce::String error;
            const juce::String name = "Picture Test " + juce::String (k + 1);
            auto copy = data.clone();
            copy.getDynamicObject()->setProperty ("name", name);
            if (proc.presets.save (name, "Test", copy, error).existsAsFile())
                saved.add (name);
        }
        expect (saved.size() == 4, "browser-user-shapes: (four such sounds are saved)");
        {
            UiDriver d (host);
            d.cnoidal().showBrowser (true);
            auto* browser = d.find ("presetBrowser");
            const auto pending = [browser] { return browser == nullptr ? -1 : (int) browser->getProperties().getWithDefault ("shapesPending", 0); };
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            const bool done = browser != nullptr && d.waitFor ([&] { return pending() == 0; }, (int) test::timeLimit (30000.0));
            const double took = juce::Time::getMillisecondCounterHiRes() - t0;
            // (when, depends on how busy the machine is: they are made on a thread of low priority)
            expect (done, "browser-user-shapes: the browser makes their pictures in the background as it opens (in " + juce::String (took / 1000.0, 2) + " s)");
            d.cnoidal().showBrowser (false);
        }
        // deleted directly, not with PresetManager::remove, which would put them in the owner's Trash
        for (const auto& name : saved)
            if (const int i = proc.presets.indexOf (name, "Test", true); i >= 0)
                proc.presets.presets().getReference (i).file.deleteFile();
        proc.presets.rescan();
        bool gone = true;
        for (const auto& name : saved)
            gone = gone && proc.presets.indexOf (name, "Test", true) < 0;
        expect (gone, "browser-user-shapes: (the four sounds saved for this are deleted again, not put in the Trash)");
        host.run (2);
    }

    // ---- the right-click fix again, in the two places it missed. On the standalone app's TEMPO a
    // drag with the right button (or with Control held) changed the tempo and a double right-click
    // opened the box to type one in; a double right-click on a macro's name opened its rename box.
    if (wanted ("tempo-macro-right-clicks"))
    {
        proc.ownTempoShown = true;
        proc.setOwnTempo (120.0f);
        {
            UiDriver d (host);
            d.cnoidal().showTab (0);
            d.settle();
            const int left = juce::ModifierKeys::leftButtonModifier, right = juce::ModifierKeys::rightButtonModifier;
            const auto mouse = juce::MouseInputSource::InputSourceType::mouse;
            const juce::KeyPress escape (juce::KeyPress::escapeKey);
            // Pressed at p with `button` (and `keys` held), moved by `by` and let go: `clicks` times,
            // one soon after the other. A menu it opens is a part of the editor's window (see
            // right-clicks), and is closed again at once.
            const auto gesture = [&] (juce::Point<float> p, juce::Point<float> by, int button, int keys = 0, int clicks = 1)
            {
                pump (450);                                     // (past the time of a double-click with the gesture before)
                const auto was = juce::ModifierKeys::currentModifiers;
                juce::ModifierKeys::currentModifiers = juce::ModifierKeys (keys);       // (JUCE reads the keys from its own record of them)
                d.send (p, juce::ModifierKeys (keys));
                juce::int64 t = juce::Time::currentTimeMillis();
                for (int c = 0; c < clicks; ++c, t += 60)
                {
                    d.peer->handleMouseEvent (mouse, p, juce::ModifierKeys (keys | button), 0.0f, 0.0f, t);
                    juce::PopupMenu::dismissAllActiveMenus();
                    for (int i = 1; i <= 4 && ! by.isOrigin(); ++i)
                    {
                        d.peer->handleMouseEvent (mouse, p + by * ((float) i / 4.0f), juce::ModifierKeys (keys | button), 0.0f, 0.0f, t + 5 * i);
                        juce::PopupMenu::dismissAllActiveMenus();
                    }
                    d.peer->handleMouseEvent (mouse, p + by, juce::ModifierKeys (keys), 0.0f, 0.0f, t + 30);
                    juce::PopupMenu::dismissAllActiveMenus();
                }
                juce::ModifierKeys::currentModifiers = was;
                d.settle();
                juce::PopupMenu::dismissAllActiveMenus();
            };

            auto* box = d.find ("tempo");
            expect (box != nullptr, "tempo-macro-right-clicks: (the standalone window has TEMPO)");
            if (box != nullptr)
            {
                const auto p = d.at (*box);
                const auto tempo = [&] { return proc.ownTempo.load(); };
                const auto shown = [&] { return juce::String (tempo(), 1); };
                gesture (p, { 0.0f, -40.0f }, left);
                expect (tempo() > 125.0f, "tempo-macro-right-clicks: (a drag up on TEMPO with the left button makes it faster: " + shown() + ")");
                proc.setOwnTempo (120.0f);
                gesture (p, { 0.0f, -40.0f }, right);
                expect (juce::exactlyEqual (tempo(), 120.0f), "tempo-macro-right-clicks: a drag on TEMPO with the right button does not change the tempo (120.0 before, "
                                                                 + shown() + " after)");
                proc.setOwnTempo (120.0f);
               #if JUCE_MAC
                gesture (p, { 0.0f, -40.0f }, left, juce::ModifierKeys::ctrlModifier);
                expect (juce::exactlyEqual (tempo(), 120.0f), "tempo-macro-right-clicks: nor does a drag with Control held (120.0 before, " + shown() + " after)");
                proc.setOwnTempo (120.0f);
               #endif
                gesture (p, {}, right, 0, 2);
                expect (d.valueBox() == nullptr, "tempo-macro-right-clicks: a double right-click on TEMPO does not open the box to type a tempo in");
                if (d.valueBox() != nullptr)
                {
                    d.press (escape);
                    d.waitFor ([&] { return d.valueBox() == nullptr; }, 1000);
                }
                gesture (p, {}, left, 0, 2);
                expect (d.valueBox() != nullptr, "tempo-macro-right-clicks: (a double-click with the left button still opens it)");
                d.press (escape);
                d.waitFor ([&] { return d.valueBox() == nullptr; }, 1000);
            }

            ModChip* chip = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* m = dynamic_cast<ModChip*> (&c); m != nullptr && chip == nullptr && m->source == cno::ModSrc::Macro1
                                                            && dynamic_cast<MacroPanel*> (m->getParentComponent()) != nullptr)
                    chip = m;
            });
            expect (chip != nullptr, "tempo-macro-right-clicks: (MACROS shows the name of macro 1)");
            if (chip != nullptr)
            {
                const juce::String nameBefore = proc.patch().macroName[0];
                const auto renameBoxes = [&]
                {
                    int n = 0;
                    for (auto* c : chip->getParentComponent()->getChildren())
                        n += dynamic_cast<juce::TextEditor*> (c) != nullptr && c->isVisible() ? 1 : 0;
                    return n;
                };
                gesture (d.at (*chip), {}, right, 0, 2);
                expect (renameBoxes() == 0, "tempo-macro-right-clicks: a double right-click on a macro's name does not open the box to rename it");
                if (renameBoxes() > 0)
                {
                    d.press (escape);
                    d.waitFor ([&] { return renameBoxes() == 0; }, 1000);
                }
                gesture (d.at (*chip), {}, left, 0, 2);
                expect (renameBoxes() == 1, "tempo-macro-right-clicks: (a double-click with the left button still opens it)");
                d.press (escape);
                d.waitFor ([&] { return renameBoxes() == 0; }, 1000);
                expect (proc.patch().macroName[0] == nameBefore, "tempo-macro-right-clicks: (and the macro's name is as it was)");
            }
        }
        proc.ownTempoShown = false;
        proc.setOwnTempo (120.0f);
        host.run (4);
    }

    // ---- a click on the row an arrow key chose loads that sound again, as a click on a row chosen
    // by a click does. The first click after an arrow key did nothing.
    if (wanted ("browser-key-then-click"))
    {
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
        UiDriver d (host);
        d.cnoidal().showBrowser (true);
        d.settle (120);
        auto* browser = dynamic_cast<PresetBrowser*> (d.find ("presetBrowser"));
        auto* list = dynamic_cast<juce::ListBox*> (d.find ("presetList"));
        expect (browser != nullptr && list != nullptr && list->getListBoxModel() != nullptr && list->getListBoxModel()->getNumRows() > 8,
                "browser-key-then-click: (the browser shows its list)");
        if (browser != nullptr && list != nullptr && list->getListBoxModel() != nullptr && list->getListBoxModel()->getNumRows() > 8)
        {
            const int master = cno::pid::MasterVolume, wait = (int) test::timeLimit (4000.0);
            const auto rowAt = [&] (int r)
            {
                list->scrollToEnsureRowIsOnscreen (r);
                pump (40);
                return d.root().getLocalPoint (list, list->getRowPosition (r, true).getCentre().toFloat());
            };
            const auto isLoaded = [&] (int r)
            {
                return d.waitFor ([&] { return proc.presetBeingLoaded() < 0 && proc.currentPresetIndex() == browser->shownPreset (r); }, wait);
            };
            // The sound is changed, so that loading it again shows: its volume comes back. (And half
            // a second goes by: the next click is not the second of a double-click, which closes the browser.)
            const auto change = [&]
            {
                pump (500);
                proc.setValue (master, -20.0f);
                d.settle();
            };
            const auto loadedAgain = [&] { return d.waitFor ([&] { return std::abs (proc.value (master) + 20.0f) > 0.01f; }, wait); };

            int first = 1;                                      // two rows one after the other, neither the sound loaded
            while (first < 6 && (first == list->getSelectedRow() || first + 1 == list->getSelectedRow()))
                ++first;
            d.click (rowAt (first));
            expect (isLoaded (first), "browser-key-then-click: (a click on a row loads its sound)");
            change();
            d.click (rowAt (first));
            expect (loadedAgain(), "browser-key-then-click: (a second click on a row chosen by a click loads the sound again, over what was changed)");

            pump (500);
            list->grabKeyboardFocus();
            d.press (juce::KeyPress (juce::KeyPress::downKey));
            expect (list->getSelectedRow() == first + 1 && isLoaded (first + 1), "browser-key-then-click: (the Down key chooses the next row and loads its sound)");
            change();
            d.click (rowAt (first + 1));
            expect (loadedAgain(), "browser-key-then-click: one click on the row an arrow key chose loads the sound again (volume "
                                       + juce::String (proc.value (master), 1) + " dB after it was set to -20.0)");
            expect (d.find ("presetBrowser") != nullptr, "browser-key-then-click: (and the browser is still open)");
        }
        d.cnoidal().showBrowser (false);
        d.close();
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
    }

    // ---- long names in the browser. In the list a user sound's long name was drawn through its
    // USER tag; in ENTRY a sound with a lot in it (eight long macro names) ran down over the
    // buttons and off the page. The picture the checks look at is left in the user folder.
    if (wanted ("browser-long-names"))
    {
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
        for (int o = 0; o < cno::kNumOscs; ++o)
            proc.setValue (cno::oscParam (o, cno::OscP::On), 1.0f);
        proc.setValue (cno::pid::SubOn, 1.0f);
        proc.setValue (cno::pid::NoiseOn, 1.0f);
        {
            const cno::FxRack rack = proc.patch().fxRack;
            for (int i = 0; i < rack.count; ++i)
                proc.setValue (cno::fxOnParam (rack.slot[i]), 1.0f);
            cno::ModMatrix m = proc.patch().matrix;
            for (int dest = 0; dest < 4; ++dest)
                m.add (cno::ModSrc::Lfo1, cno::filterParam (0, cno::FltP::Cutoff) + dest, 0.3f, true);
            proc.setModMatrix (m);
        }
        for (int i = 0; i < cno::kNumMacros; ++i)
            proc.setMacroName (i, juce::String::repeatedString ("W", 23) + juce::String (i + 1));
        proc.setPatchInfo ("Tester", "Notes of a sound with a lot to say about itself.");

        const juce::String category = "Long Names", shortName = "Aa", longName = juce::String::repeatedString ("W", 64), loadedName = "Entry Test";
        juce::String errors;
        for (const auto& name : { shortName, longName, loadedName })       // (the last one saved is the one loaded)
            errors += proc.saveUserPreset (name, category, "Tester");
        expect (errors.isEmpty() && proc.currentPatchName() == loadedName, "browser-long-names: (three user sounds are saved: " + errors + ")");
        {
            UiDriver d (host);
            d.cnoidal().showBrowser (true);
            d.settle (200);
            auto* browser = dynamic_cast<PresetBrowser*> (d.find ("presetBrowser"));
            auto* list = dynamic_cast<juce::ListBox*> (d.find ("presetList"));
            const auto rowOf = [&] (const juce::String& name)
            {
                const int index = proc.presets.indexOf (name, category, true);
                for (int r = 0; index >= 0 && r < list->getListBoxModel()->getNumRows(); ++r)
                    if (browser->shownPreset (r) == index)
                        return r;
                return -1;
            };
            const int shortRow = browser != nullptr && list != nullptr ? rowOf (shortName) : -1, longRow = shortRow >= 0 ? rowOf (longName) : -1;
            expect (shortRow >= 0 && longRow >= 0, "browser-long-names: (the list shows them)");
            if (shortRow >= 0 && longRow >= 0)
            {
                list->scrollToEnsureRowIsOnscreen (shortRow);
                list->scrollToEnsureRowIsOnscreen (longRow);
                d.settle (120);
                const juce::Image page = browser->createComponentSnapshot (browser->getLocalBounds(), true, 1.0f);
                const juce::File picture = Library::userRoot().getChildFile ("browser-long-names.png");
                {
                    juce::FileOutputStream out (picture);
                    if (out.openedOk())
                        juce::PNGImageFormat().writeImageToStream (page, out);
                }
                const auto pictureOf = [&] (int row) { return page.getClippedImage (list->getRowPosition (row, true) + list->getPosition()); };
                const auto sameColumn = [] (const juce::Image& a, int ax, const juce::Image& b, int bx)
                {
                    for (int y = 0; y < juce::jmin (a.getHeight(), b.getHeight()); ++y)
                        if (a.getPixelAt (ax, y) != b.getPixelAt (bx, y))
                            return false;
                    return true;
                };

                // Where USER starts, from the row of the short name: the first column past the name
                // with anything drawn in it. From a little before there to the tag's end, the row of
                // the long name has to be the same picture.
                const juce::Image withShort = pictureOf (shortRow), withLong = pictureOf (longRow);
                const int blank = 150, tagEnd = 362;
                int tag = -1, drawnOver = 0, nameEnd = 0;
                if (withShort.isValid() && withLong.isValid() && withShort.getBounds() == withLong.getBounds() && withShort.getWidth() > tagEnd)
                {
                    for (int x = 200; x < tagEnd && tag < 0; ++x)
                        if (! sameColumn (withShort, x, withShort, blank))
                            tag = x;
                    for (int x = juce::jmax (blank, tag - 6); tag > 0 && x < tagEnd; ++x)
                        drawnOver += sameColumn (withLong, x, withShort, x) ? 0 : 1;
                    for (int x = 66; x < tag; ++x)
                        if (! sameColumn (withLong, x, withShort, blank))
                            nameEnd = x;
                }
                expect (tag > 250 && tag < 357, "browser-long-names: (in the row of a user sound with a short name, USER starts at x " + juce::String (tag) + ")");
                expect (tag > 0 && drawnOver == 0 && nameEnd > 200,
                        "browser-long-names: in the list, a user sound's name of 64 letters stops short of its USER tag (" + juce::String (drawnOver)
                            + " columns of the tag's place are drawn over; the name ends at x " + juce::String (nameEnd) + ", USER starts at " + juce::String (tag)
                            + "; picture: " + picture.getFullPathName() + ")");

                // ENTRY: from just above the three buttons down to the bottom of the page, nothing but the buttons
                juce::Array<juce::Button*> buttons;
                for (const char* text : { "SAVE AS...", "DELETE", "SHOW FILE" })
                    if (auto* b = buttonSaying (*browser, text))
                        buttons.add (b);
                int over = 0, above = 0;
                if (buttons.size() == 3)
                {
                    const int x0 = PresetBrowser::kEntryX, x1 = juce::jmin (page.getWidth(), PresetBrowser::kEntryX + PresetBrowser::kEntryW);
                    const int top = buttons[0]->getY() - 12;
                    const auto onButton = [&] (int x, int y)
                    {
                        for (auto* b : buttons)
                            if (b->getBounds().expanded (1).contains (x, y))
                                return true;
                        return false;
                    };
                    for (int y = top; y < page.getHeight(); ++y)
                        for (int x = x0; x < x1; ++x)
                            over += ! onButton (x, y) && page.getPixelAt (x, y) != col::paper ? 1 : 0;
                    for (int y = top - 40; y < top; ++y)
                        for (int x = x0 + 92; x < x1; ++x)
                            above += page.getPixelAt (x, y) != col::paper ? 1 : 0;
                }
                expect (buttons.size() == 3 && above > 0, "browser-long-names: (ENTRY has its three buttons, and the sound's text reaches down to them)");
                expect (buttons.size() == 3 && over == 0, "browser-long-names: in ENTRY, the text of a sound with eight long macro names stops above the buttons ("
                                                             + juce::String (over) + " dots of it are drawn beside, over or under them; picture: "
                                                             + picture.getFullPathName() + ")");
            }
            d.cnoidal().showBrowser (false);
        }
        Library::presetDir().getChildFile (category).deleteRecursively();      // (deleted, not moved to the real Trash)
        proc.presets.rescan();
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
    }

    // ---- more of the user's own sounds than the list takes (5,000): the rest were left out
    // without a word. The browser says so, once.
    if (wanted ("browser-left-out"))
    {
        const int extra = 3, limit = PresetManager::kMaxUserPresets;
        const juce::File folder = Library::presetDir().getChildFile ("Bulk");
        folder.createDirectory();
        for (int i = 0; i < limit + extra; ++i)                 // (the list is made from the names: the files are not read for it)
            folder.getChildFile ("Bulk " + juce::String (i).paddedLeft ('0', 4) + PresetManager::fileExtension()).create();
        const auto userSounds = [&]
        {
            int n = 0;
            for (const auto& p : proc.presets.presets())
                n += p.factory ? 0 : 1;
            return n;
        };
        const auto toastOf = [] (UiDriver& d)
        {
            Toast* found = nullptr;
            if (auto* root = d.find ("cnoidalRoot"))
                for (auto* c : root->getChildren())
                    if (auto* t = dynamic_cast<Toast*> (c))
                        found = t;
            return found;
        };
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        proc.presets.rescan();
        std::cout << "browser-left-out: reading a presets folder of " << limit + extra << " files took "
                  << juce::String (juce::Time::getMillisecondCounterHiRes() - t0, 1) << " ms" << std::endl;
        expect (userSounds() == limit, "browser-left-out: (of " + juce::String (limit + extra) + " sounds in the presets folder " + juce::String (limit)
                                           + " are listed: " + juce::String (userSounds()) + ")");
        {
            UiDriver d (host);
            auto* toast = toastOf (d);
            d.cnoidal().showBrowser (true);
            d.settle (150);
            const juce::String said = toast != nullptr && toast->isVisible() ? toast->message() : juce::String();
            expect (said.contains ("more than " + juce::String (limit)) && said.contains ("out"),
                    "browser-left-out: with " + juce::String (limit + extra) + " sounds in the presets folder, the browser says that there are more than the "
                        + juce::String (limit) + " it lists, and that the rest are left out (it says \"" + said + "\")");
            d.cnoidal().showBrowser (false);
            if (toast != nullptr)
                toast->show ("Something else");
            d.cnoidal().showBrowser (true);
            d.settle (150);
            expect (toast != nullptr && toast->message() == "Something else", "browser-left-out: once, not each time the browser opens (the second time: \""
                                                                                  + (toast != nullptr ? toast->message() : juce::String()) + "\")");
            d.cnoidal().showBrowser (false);
        }

        // As many sounds as the list takes and no more, with other things in the folder after them: nothing is said
        for (int i = 0; i < extra; ++i)
            folder.getChildFile ("Bulk " + juce::String (i).paddedLeft ('0', 4) + PresetManager::fileExtension()).deleteFile();
        folder.getChildFile ("notes.txt").replaceWithText ("not a preset");
        Library::presetDir().getChildFile ("Empty").createDirectory();
        proc.presets.rescan();
        {
            UiDriver d (host);
            auto* toast = toastOf (d);
            d.cnoidal().showBrowser (true);
            d.settle (150);
            expect (userSounds() == limit && toast != nullptr && ! toast->isVisible(),
                    "browser-left-out: and nothing, when the folder holds just the " + juce::String (limit) + " sounds listed, and a text file and an empty folder ("
                        + juce::String (userSounds()) + " listed; it says \"" + (toast != nullptr && toast->isVisible() ? toast->message() : juce::String()) + "\")");
            d.cnoidal().showBrowser (false);
        }
        folder.deleteRecursively();
        Library::presetDir().getChildFile ("Empty").deleteRecursively();
        proc.presets.rescan();
        host.run (2);
    }

    // ---- every box that text is typed into has a name for a screen reader, which otherwise says
    // only "edit text": the search, Author and Notes, the wavetable's name, the request on ASK, the
    // three of the Save dialog, and the boxes that open to type a value, a tempo or a macro's name.
    if (wanted ("text-box-names"))
    {
        proc.ownTempoShown = true;
        {
            UiDriver d (host);
            int boxes = 0;
            juce::StringArray unnamed;
            const juce::KeyPress escape (juce::KeyPress::escapeKey);
            const auto look = [&] (const juce::String& where)
            {
                eachVisible (d.root(), [&] (juce::Component& c)
                {
                    if (dynamic_cast<juce::TextEditor*> (&c) == nullptr)
                        return;
                    ++boxes;
                    const auto h = c.createAccessibilityHandler();
                    if (h == nullptr || h->getTitle().trim().isEmpty())
                        unnamed.add (where + (c.getComponentID().isNotEmpty() ? " (" + c.getComponentID() + ")" : juce::String()));
                });
            };
            const auto textBoxes = [&]
            {
                int n = 0;
                eachVisible (d.root(), [&] (juce::Component& c) { n += dynamic_cast<juce::TextEditor*> (&c) != nullptr ? 1 : 0; });
                return n;
            };
            const auto closeBox = [&]
            {
                d.press (escape);
                d.waitFor ([&] { return textBoxes() == 0; }, 1000);
                pump (450);                                     // (the next click is not the second of a double-click)
            };

            d.cnoidal().showTab (2);
            d.settle();
            look ("ROUTING");
            d.cnoidal().showTab (3);
            d.settle();
            look ("ASK");
            d.cnoidal().showTab (0);
            d.cnoidal().showBrowser (true);
            d.settle();
            look ("the browser");
            d.cnoidal().showBrowser (false);
            d.cnoidal().showSaveDialog (true);
            d.settle();
            look ("the Save dialog");
            d.cnoidal().showSaveDialog (false);
            d.cnoidal().showWavetableEditor (0, false);
            d.settle (120);
            look ("the wavetable editor");
            for (int i = 0; i < 2 && d.find ("wavetableEditor") != nullptr; ++i)
                d.press (escape);
            d.settle();

            if (auto* fader = controlFor (d.root(), cno::filterParam (0, cno::FltP::Cutoff)))
            {
                d.click (d.at (*fader), juce::ModifierKeys::altModifier);
                look ("a fader's value");
                closeBox();
            }
            if (auto* tempo = d.find ("tempo"))
            {
                d.click (d.at (*tempo), juce::ModifierKeys::altModifier);
                look ("the tempo");
                closeBox();
            }
            ModChip* chip = nullptr;
            eachVisible (d.root(), [&] (juce::Component& c)
            {
                if (auto* m = dynamic_cast<ModChip*> (&c); m != nullptr && chip == nullptr && m->source == cno::ModSrc::Macro1
                                                            && dynamic_cast<MacroPanel*> (m->getParentComponent()) != nullptr)
                    chip = m;
            });
            if (chip != nullptr)
            {
                // a double-click, by the times given with the events (not by the clock, which a busy machine stretches)
                const auto mouse = juce::MouseInputSource::InputSourceType::mouse;
                const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier);
                const auto p = d.at (*chip);
                d.send (p, none);
                const juce::int64 t = juce::Time::currentTimeMillis();
                for (int c = 0; c < 2; ++c)
                {
                    d.peer->handleMouseEvent (mouse, p, left, 0.0f, 0.0f, t + 60 * c);
                    d.peer->handleMouseEvent (mouse, p, none, 0.0f, 0.0f, t + 60 * c + 30);
                }
                d.settle();
                look ("a macro's name");
                closeBox();
            }

            expect (boxes >= 11 && unnamed.isEmpty(), "text-box-names: every box that text is typed into has a name for a screen reader ("
                                                         + juce::String (unnamed.size()) + " of " + juce::String (boxes) + " have none: "
                                                         + unnamed.joinIntoString (", ") + ")");
        }
        proc.ownTempoShown = false;
        host.run (2);
    }

    // ---- the Save dialog's line under the boxes says what SAVE will do with a name that is a link
    // in the presets folder: a sound is saved through a link to a preset, and is not saved over a
    // link to anything else or to nothing. (Of the last two it said "Saving will replace it" and
    // "Will be saved as".)
   #if ! JUCE_WINDOWS
    if (wanted ("save-note-links"))
    {
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
        const juce::File outside = Library::userRoot().getChildFile ("Outside"), links = Library::presetDir().getChildFile ("Links");
        outside.createDirectory();
        links.createDirectory();
        const juce::File absent = outside.getChildFile ("absent" + PresetManager::fileExtension()), other = outside.getChildFile ("notes.txt");
        other.replaceWithText ("keep me");
        const juce::String saved = proc.saveUserPreset ("Link Target", "Kept", "Tester");
        const int target = proc.presets.indexOf ("Link Target", "Kept", true);
        const juce::File real = target >= 0 ? proc.presets.presets().getReference (target).file : juce::File();
        const auto link = [&] (const juce::File& to, const juce::String& name)
        {
            return juce::File::createSymbolicLink (links.getChildFile (name + PresetManager::fileExtension()), to.getFullPathName(), true);
        };
        expect (saved.isEmpty() && real.existsAsFile() && link (absent, "Nowhere") && link (other, "Other") && link (real, "Linked"),
                "save-note-links: (the presets folder holds a link to nothing, one to a text file and one to a preset)");
        {
            UiDriver d (host);
            d.cnoidal().showSaveDialog (true);
            d.settle();
            auto* dialog = d.first<SaveDialog>();
            juce::Array<juce::TextEditor*> boxes;               // name, category, author
            if (dialog != nullptr)
                for (auto* c : dialog->getChildren())
                    if (auto* t = dynamic_cast<juce::TextEditor*> (c))
                        boxes.add (t);
            expect (dialog != nullptr && boxes.size() == 3, "save-note-links: (the Save dialog is open, with its three boxes)");
            if (dialog != nullptr && boxes.size() == 3)
            {
                const auto noteFor = [&] (const juce::String& name)
                {
                    boxes[1]->setText ("Links", true);
                    boxes[0]->setText (name, true);
                    d.settle();
                    return dialog->noteShown();
                };
                juce::String note = noteFor ("Brand New");
                expect (note.startsWith ("Will be saved as"), "save-note-links: (a name not yet there: \"" + note + "\")");
                note = noteFor ("Nowhere");
                expect (note.contains ("link") && note.contains ("cannot be saved") && ! note.contains ("Will be saved"),
                        "save-note-links: a name that is a link to nothing: the line says it is a link and that the sound cannot be saved under it (\"" + note + "\")");
                if (auto* save = buttonSaying (*dialog, "SAVE"))
                    d.click (d.at (*save));
                expect (dialog->isVisible() && ! absent.exists(), juce::String ("save-note-links: (and SAVE then saves nothing: the file the link names ")
                                                                       + (absent.exists() ? "was made)" : "is not made)"));
                absent.deleteFile();
                note = noteFor ("Other");
                expect (note.contains ("link") && note.contains ("cannot be saved") && ! note.contains ("replace"),
                        "save-note-links: a link to a file that is not a preset: the same (\"" + note + "\")");
                note = noteFor ("Linked");
                expect (note.contains ("link") && note.contains ("replace"),
                        "save-note-links: a link to a preset: the line says that saving replaces the preset it leads to (\"" + note + "\")");
            }
            d.cnoidal().showSaveDialog (false);
        }
        expect (other.loadFileAsString() == "keep me", "save-note-links: (the text file is as it was)");
        links.deleteRecursively();
        outside.deleteRecursively();
        Library::presetDir().getChildFile ("Kept").deleteRecursively();         // (deleted, not moved to the real Trash)
        proc.presets.rescan();
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
    }
   #endif

    // ---- the Save dialog says SAVE replaces a preset whenever it does: with a category of spaces
    // (it looked in the top folder while the save went into User), with other capitals, and for a
    // preset that is saved there from elsewhere while the dialog is open (not replaced until SAVE
    // is pressed again, once the line has said so).
    if (wanted ("save-note-replace"))
    {
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
        const juce::File userFolder = Library::presetDir().getChildFile ("User");
        const juce::File twin = userFolder.getChildFile ("Twin" + PresetManager::fileExtension());
        const juce::File fresh = userFolder.getChildFile ("Fresh" + PresetManager::fileExtension());
        expect (proc.saveUserPreset ("Twin", "User", "one").isEmpty() && twin.existsAsFile() && ! fresh.exists(), "save-note-replace: (User / Twin is saved)");
        const juce::String original = twin.loadFileAsString();
        {
            UiDriver d (host);
            d.cnoidal().showSaveDialog (true);
            d.settle();
            auto* dialog = d.first<SaveDialog>();
            juce::Array<juce::TextEditor*> boxes;               // name, category, author
            if (dialog != nullptr)
                for (auto* c : dialog->getChildren())
                    if (auto* t = dynamic_cast<juce::TextEditor*> (c))
                        boxes.add (t);
            expect (dialog != nullptr && boxes.size() == 3, "save-note-replace: (the Save dialog is open, with its three boxes)");
            if (dialog != nullptr && boxes.size() == 3)
            {
                const auto noteFor = [&] (const juce::String& name, const juce::String& category)
                {
                    boxes[1]->setText (category, true);
                    boxes[0]->setText (name, true);
                    d.settle();
                    return dialog->noteShown();
                };
                for (const char* category : { "   ", "...", "user" })
                {
                    const juce::String note = noteFor ("Twin", category);
                    expect (note.contains ("replace"), "save-note-replace: with the category \"" + juce::String (category)
                                                           + "\" the line says SAVE replaces User / Twin (\"" + note + "\")");
                }

                // the line says nothing is there; a preset of that name is then saved from elsewhere
                juce::String note = noteFor ("Fresh", "   ");
                expect (note.startsWith ("Will be saved as") && note.contains ("User"), "save-note-replace: (a name not yet there: \"" + note + "\")");
                const juce::String theirs = "{\"cnoidal\": 1, \"name\": \"Fresh\", \"author\": \"another window\"}";
                fresh.replaceWithText (theirs);
                auto* save = buttonSaying (*dialog, "SAVE");
                if (save != nullptr)
                    d.click (d.at (*save));
                d.settle();
                expect (save != nullptr && dialog->isVisible() && fresh.loadFileAsString() == theirs && dialog->noteShown().contains ("already"),
                        "save-note-replace: SAVE does not replace a preset that came after the line was written, and says it is there (\""
                            + dialog->noteShown() + "\")");
                if (save != nullptr)
                    d.click (d.at (*save));
                d.settle();
                expect (! dialog->isVisible() && fresh.loadFileAsString() != theirs, "save-note-replace: and SAVE again, having been told, replaces it");
            }
            d.cnoidal().showSaveDialog (false);
        }
        expect (twin.loadFileAsString() == original, "save-note-replace: (User / Twin, not saved over in the dialog, is as it was)");
        userFolder.deleteRecursively();                          // (deleted, not moved to the real Trash)
        proc.presets.rescan();
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (2);
    }

    return ran;
}

int interfaceChecks (const juce::StringArray& args)
{
    const juce::String only = option (args, "--only");
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes settings and files." << std::endl;
        return 2;
    }
    if (juce::File (rootPath).getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };
    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };
    const auto finish = [&]
    {
        std::cout << checks << " checks of the interface, " << problems << " failed." << std::endl;
        return problems == 0 ? 0 : 1;
    };

    if (only.isNotEmpty())
    {
        if (interfaceCases (only, expect) == 0)
        {
            std::cout << "No case called " << only << std::endl;
            return 2;
        }
        return finish();
    }

    const int command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
    const juce::KeyPress undoKey ('z', command, 0), redoKey ('z', command | shift, 0);
    const int master = cno::pid::MasterVolume, cutoff = cno::filterParam (0, cno::FltP::Cutoff);

    Host host;
    auto& proc = host.proc;
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        auto* cnoidal = dynamic_cast<CnoidalEditor*> (editor.get());
        if (cnoidal == nullptr)
            return 1;
        editor->setSize (kEditorWidth, kEditorHeight);
        Stage stage (*editor, false);
        auto* peer = stage.getPeer();
        expect (dynamic_cast<NoWindow*> (peer) != nullptr && editor->isShowing(), "the editor is up, on a window that is not there");
        if (peer == nullptr)
            return finish();

        // ---- a scripted mouse and keyboard
        const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier);
        const auto settle = [&] (int ms = 70) { host.run (2); pump (ms); };
        const auto send = [&] (juce::Point<float> p, juce::ModifierKeys mods)
        {
            peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
            pump (12);
        };
        const auto click = [&] (juce::Point<float> p) { send (p, none); send (p, left); send (p, none); settle(); };
        const auto drag = [&] (juce::Point<float> a, juce::Point<float> b)
        {
            send (a, none);
            send (a, left);
            for (int i = 1; i <= 8; ++i)
                send (a + (b - a) * ((float) i / 8.0f), left);
            send (b, none);
            settle();
        };
        const auto press = [&] (const juce::KeyPress& key) { peer->handleKeyPress (key); settle(); };
        const auto type = [&] (const juce::String& text)
        {
            for (const auto c : text)
            {
                peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                pump (5);
            }
            settle();
        };
        const auto at = [&] (juce::Component& c, float x01 = 0.5f, float y01 = 0.5f)
        {
            return stage.getLocalPoint (&c, juce::Point<float> ((float) c.getWidth() * x01, (float) c.getHeight() * y01));
        };
        const auto waitFor = [&] (const std::function<bool()>& done, int timeoutMs = 4000)
        {
            for (int waited = 0; waited < timeoutMs; waited += 20)
            {
                if (done())
                    return true;
                host.run (1);
                pump (20);
            }
            return done();
        };
        const auto heard = [&] { return proc.previewedTable (0); };
        // What is heard follows the drawing a moment later (it is built in the background). This
        // waits until it has caught up, and says what it is then.
        const auto heardNow = [&]
        {
            waitFor ([&]
            {
                auto* e = withId (stage, "wavetableEditor");
                return e != nullptr && (bool) e->getProperties()["listeningIsCurrent"] && proc.previewedTable (0) != nullptr;
            });
            return fingerprint (proc.previewedTable (0));
        };
        const auto editorOpen = [&] { return withId (stage, "wavetableEditor") != nullptr; };
        const auto closed = [&] { return ! editorOpen() && heard() == nullptr; };

        // =====================================================================================
        // Undo and redo in the top bar
        // =====================================================================================
        auto* knob = controlFor (stage, master);
        auto* undoButton = dynamic_cast<juce::Button*> (withId (stage, "undo"));
        auto* redoButton = dynamic_cast<juce::Button*> (withId (stage, "redo"));
        expect (knob != nullptr && undoButton != nullptr && redoButton != nullptr, "the master knob and the undo and redo buttons are on the panel");
        if (knob == nullptr || undoButton == nullptr || redoButton == nullptr)
            return finish();

        settle (120);
        expect (! undoButton->isEnabled() && ! redoButton->isEnabled() && undoButton->getTooltip() == "Nothing to undo", "with nothing done yet, both are greyed out");

        const float start = proc.value (master);
        drag (at (*knob), at (*knob) + juce::Point<float> (0.0f, 30.0f));
        const float first = proc.value (master);
        expect (! near (first, start) && near (knob->value(), first), "dragging a knob moves its parameter");
        expect (proc.undoName() == juce::String (cno::paramInfo (master).name), "and the whole drag is one step (" + proc.undoName() + ")");
        drag (at (*knob), at (*knob) + juce::Point<float> (0.0f, 30.0f));
        const float second = proc.value (master);
        settle (120);
        expect (! near (second, first) && undoButton->isEnabled() && ! redoButton->isEnabled() && undoButton->getTooltip().startsWith ("Undo: "),
                "the undo button wakes up and says what it would take back");

        click (at (*undoButton));
        expect (near (proc.value (master), first), "a second drag is a step of its own: undo takes back only that one");
        click (at (*undoButton));
        settle (120);
        expect (near (proc.value (master), start) && near (knob->value(), start) && ! undoButton->isEnabled() && redoButton->isEnabled(),
                "undo again and the knob is where it started; now there is something to redo");
        click (at (*redoButton));
        click (at (*redoButton));
        settle (120);
        expect (near (proc.value (master), second) && ! redoButton->isEnabled(), "redo twice brings both drags back");
        click (at (*undoButton));
        click (at (*undoButton));

        // =====================================================================================
        // The step sequencers: a tab in the LFO panel and the step editor
        // =====================================================================================
        {
            auto* tab = withId (stage, "seqTab1");
            expect (tab != nullptr, "the LFO panel has a tab for step sequencer 1");
            if (tab != nullptr)
            {
                click (at (*tab));
                auto* steps = dynamic_cast<StepEditor*> (withId (stage, "stepEditor"));
                expect (steps != nullptr && steps->isShowing() && steps->seqIndex() == 0, "clicking it shows the step editor for S1");
                if (steps != nullptr && steps->isShowing())
                {
                    const cno::SeqPattern before = proc.patch().lfos.seq[0];
                    // across the first eight steps, from the top to the bottom
                    const float stepW = (float) steps->getWidth() / (float) cno::kMaxSeqSteps;
                    drag (at (*steps, 0.5f * stepW / (float) steps->getWidth(), 0.22f),
                          at (*steps, 7.5f * stepW / (float) steps->getWidth(), 0.78f));
                    const cno::SeqPattern drawn = proc.patch().lfos.seq[0];
                    expect (drawn.value[0] > 0.8f && drawn.value[7] < -0.8f && drawn.value[0] > drawn.value[3] && drawn.value[3] > drawn.value[7],
                            "a stroke across the bars draws the steps it passes");
                    {
                        const auto h = static_cast<juce::Component&> (*steps).createAccessibilityHandler();
                        const juce::String said = h != nullptr && h->getValueInterface() != nullptr ? h->getValueInterface()->getCurrentValueAsString() : juce::String();
                        expect (h != nullptr && h->getTitle() == "S1 steps" && said.startsWith (juce::String (juce::roundToInt (proc.value (cno::seqParam (0, cno::SeqP::Steps)))) + " steps. 1: ")
                                    && said.contains ("1: " + juce::String (juce::roundToInt (drawn.value[0] * 100.0f)) + "%"),
                                "accessibility: a screen reader is told the step editor's name and the steps as drawn (" + said.substring (0, 60) + ")");
                    }
                    expect (juce::exactlyEqual (drawn.value[12], before.value[12]), "and leaves the others alone");
                    expect (proc.undoName() == "Seq 1 Pattern", "the stroke is one step to undo (" + proc.undoName() + ")");

                    // the marks under the bars switch slides on
                    click (at (*steps, 2.5f * stepW / (float) steps->getWidth(), 1.0f - 7.0f / (float) steps->getHeight()));
                    expect (proc.patch().lfos.seq[0].slide[2] && ! proc.patch().lfos.seq[0].slide[1], "a click under a bar switches its slide on");

                    // CHANCE: the same bars set how often a step fires
                    click (at (*steps, 1.0f - 20.0f / (float) steps->getWidth(), 6.0f / (float) steps->getHeight()));
                    expect (steps->isEditingChance(), "CHANCE switches the bars to chance");
                    click (at (*steps, 4.5f * stepW / (float) steps->getWidth(), 0.6f));
                    const float chance = proc.patch().lfos.seq[0].chance[4];
                    expect (chance > 0.2f && chance < 0.8f && juce::exactlyEqual (proc.patch().lfos.seq[0].value[4], drawn.value[4]),
                            "and a click there sets a chance without touching the value (" + juce::String (chance) + ")");

                    int undos = 0;
                    while (proc.undoName() == "Seq 1 Pattern" && undos < 6) { click (at (*undoButton)); ++undos; }
                    const cno::SeqPattern undone = proc.patch().lfos.seq[0];
                    bool same = true;
                    for (int i = 0; i < cno::kMaxSeqSteps; ++i)
                        same = same && juce::exactlyEqual (undone.value[i], before.value[i]) && undone.slide[i] == before.slide[i]
                                    && juce::exactlyEqual (undone.chance[i], before.chance[i]);
                    expect (same, "undo takes the pattern back step by step (" + juce::String (undos) + " undos, now " + proc.undoName()
                                  + ", step 1 " + juce::String (undone.value[0]) + " was " + juce::String (before.value[0])
                                  + ", chance 5 " + juce::String (undone.chance[4]) + ", slide 3 " + juce::String ((int) undone.slide[2]) + ")");

                    // a pattern survives the trip through a preset
                    for (int k = 0; k < undos; ++k) click (at (*redoButton));
                    const Patch withPattern = proc.patch();
                    cno::ParamValues values;
                    Patch back;
                    cno::ParamValues read;
                    juce::String error;
                    expect (Patch::fromVar (withPattern.toVar (values.v), back, read.v, error) && back.sameAs (withPattern),
                            "a drawn pattern comes back from a preset exactly");
                    Patch plain;
                    expect (! plain.toVar (values.v).hasProperty ("seq"), "a sound that leaves the patterns alone writes none");
                    for (int k = 0; k < undos; ++k) click (at (*undoButton));
                }
                if (auto* lfoTab = withId (stage, "lfoTab1"))
                    click (at (*lfoTab));
            }
        }

        // =====================================================================================
        // MIDI learn, as the panel shows it
        // =====================================================================================
        if (auto* cutoffKnob = controlFor (stage, cutoff))
        {
            expect (! cutoffKnob->getTooltip().contains ("MIDI controller"), "a knob that follows no controller does not claim to");
            proc.learnController (cutoff);
            settle (120);
            host.controller (21, 100);
            host.run (1);
            expect (waitFor ([&] { return ControllerMap::shared().controllerFor (cutoff) == 21; }), "the controller that moves while a knob is learning is assigned to it");
            settle (120);
            expect (cutoffKnob->getTooltip().contains ("MIDI controller 21"), "and the knob says so (" + cutoffKnob->getTooltip() + ")");
            host.controller (21, 127);
            host.run (1);
            expect (waitFor ([&] { return near (cutoffKnob->value(), cno::paramInfo (cutoff).max, 1.0f); }), "the knob on the panel follows the controller");
            expect (waitFor ([&] { return proc.undoName() == juce::String (cno::paramInfo (cutoff).name); }), "and once the controller rests, its move is a step that can be undone");
            ControllerMap::shared().forgetAll();
            settle (120);
            expect (! cutoffKnob->getTooltip().contains ("MIDI controller"), "and stops saying so when the controller is forgotten");
        }
        else
            expect (false, "the filter cutoff knob is on the panel");

        // =====================================================================================
        // The wavetable editor
        // =====================================================================================
        const juce::String ownTable = proc.patch().osc[0].table;
        const auto own = proc.resources() != nullptr ? proc.resources()->table[0] : nullptr;
        // a collapsed row keeps its EDIT button for when it is opened: open Osc A's row first
        expect (buttonSaying (stage, "EDIT") == nullptr || proc.uiOpenOsc.load() >= 0, "a collapsed oscillator row shows only its main controls");
        if (proc.uiOpenOsc.load() != 0)
            if (auto* more = withId (stage, "oscMoreA"))
                click (at (*more));
        expect (proc.uiOpenOsc.load() == 0, "the chevron opens an oscillator's row");
        auto* editButton = buttonSaying (stage, "EDIT");
        expect (editButton != nullptr && own != nullptr && ! editorOpen(), "a wavetable oscillator has an EDIT button");
        if (editButton == nullptr || own == nullptr)
            return finish();
        const juce::String undoBefore = proc.undoName();

        click (at (*editButton));
        expect (editorOpen(), "EDIT opens the wavetable editor");
        auto* wt = withId (stage, "wavetableEditor");
        auto* wave = withId (stage, "wavetableWave");
        auto* bars = withId (stage, "wavetableBars");
        auto* hear = withId (stage, "wavetableHear");
        auto* nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        auto* wtUndo = dynamic_cast<juce::Button*> (withId (stage, "wavetableUndo"));
        auto* wtRedo = dynamic_cast<juce::Button*> (withId (stage, "wavetableRedo"));
        expect (wt != nullptr && wave != nullptr && bars != nullptr && hear != nullptr && nameBox != nullptr && wtUndo != nullptr && wtRedo != nullptr,
                "with its drawing, its bars, its name and its own undo");
        if (wt == nullptr || wave == nullptr || bars == nullptr || hear == nullptr || nameBox == nullptr || wtUndo == nullptr || wtRedo == nullptr)
            return finish();

        const juce::String factoryName = ownTable.fromFirstOccurrenceOf (":", false, false);
        expect (nameBox->getText() == factoryName + " (edited)", "a factory table is given a name of its own (" + nameBox->getText() + ")");

        // ---- listening
        expect (waitFor ([&] { return heard() != nullptr; }) && heard()->numFrames() == 1, "the oscillator is given the frame that is being edited to play");
        const auto frameOne = heardNow();
        click (at (*hear, 0.75f));
        expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == own->numFrames(); }), "WHOLE TABLE lets it play every frame");
        const auto wholeTable = heardNow();
        click (at (*hear, 0.25f));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "and THIS FRAME goes back to the one");

        // ---- drawing, and taking it back
        expect (! wtUndo->isEnabled() && ! wtRedo->isEnabled(), "nothing has been drawn, so there is nothing to take back");
        drag (at (*wave, 0.2f, 0.3f), at (*wave, 0.6f, 0.7f));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != frameOne; }), "drawing in the wave changes what is heard");
        const auto drawn = heardNow();
        expect (drawn != frameOne && wtUndo->isEnabled() && ! wtRedo->isEnabled(), "and the stroke can be taken back");
        expect (proc.patch().osc[0].table == ownTable && proc.patch().userTables.empty() && proc.undoName() == undoBefore,
                "the sound itself is not touched while the editor is open");

        press (undoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }) && ! wtUndo->isEnabled() && wtRedo->isEnabled(), "Command-Z takes the whole stroke back");
        press (redoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == drawn; }) && wtUndo->isEnabled() && ! wtRedo->isEnabled(), "Shift-Command-Z draws it again");
        click (at (*wtUndo));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "the editor's undo button does the same");
        click (at (*wtRedo));
        expect (waitFor ([&] { return fingerprint (heard()) == drawn; }), "and its redo button");
        click (at (*wtUndo));

        // ---- frames
        press (juce::KeyPress (juce::KeyPress::rightKey));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != frameOne; }), "the right arrow key moves to the next frame");
        press (juce::KeyPress (juce::KeyPress::leftKey));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "and the left arrow key back");

        click (at (*hear, 0.75f));
        expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }), "(the whole table again, as it was)");
        auto* duplicate = buttonSaying (*wt, "DUPLICATE");
        auto* remove = buttonSaying (*wt, "DELETE");
        expect (duplicate != nullptr && remove != nullptr, "there are buttons to add and to take away frames");
        if (duplicate != nullptr && remove != nullptr)
        {
            const int frames = own->numFrames();
            click (at (*duplicate));
            expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == frames + 1; }), "DUPLICATE adds a frame");
            click (at (*remove));
            expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }), "DELETE takes it away again, and the table is what it was");
            press (undoKey);
            expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == frames + 1; }), "each of the two is a step");
            press (undoKey);
            expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }) && ! wtUndo->isEnabled(), "back to the table as it was opened");
        }

        // ---- the name, and whose Command-Z it is
        click (at (*nameBox));
        type ("Test Table");
        expect (nameBox->getText() == "Test Table", "the name can be typed over (" + nameBox->getText() + ")");
        drag (at (*wave, 0.3f, 0.6f), at (*wave, 0.5f, 0.2f));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != wholeTable; }), "(a stroke after the typing)");
        press (undoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }) && nameBox->getText() == "Test Table",
                "after drawing, Command-Z takes back the stroke and leaves the name alone");
        press (redoKey);
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != wholeTable; }), "(the stroke again)");
        const auto finished = heardNow();

        // ---- a file of it
        auto* save = buttonSaying (*wt, "SAVE AS FILE");
        const juce::File file = Library::wavetableDir().getChildFile ("Test Table.wav");
        expect (save != nullptr && ! file.exists(), "there is a button to save the table as a file");
        if (save != nullptr)
        {
            click (at (*save));
            expect (file.existsAsFile(), "SAVE AS FILE writes it into the wavetable folder");
            juce::String error;
            const auto back = Library::instance().tableFromFile (file, error);
            expect (back != nullptr && back->numFrames() == own->numFrames() && fingerprint (back) == finished,
                    "and the file reads back as the same table" + (error.isNotEmpty() ? " (" + error + ")" : juce::String()));
            const auto written = file.getLastModificationTime();
            click (at (*save));
            expect (save->getButtonText() == "REPLACE FILE?" && file.getLastModificationTime() == written, "a file that is already there is asked about first");
            click (at (*save));
            expect (save->getButtonText() == "SAVE AS FILE" && file.existsAsFile(), "and replaced on the second press");
        }

        // ---- cancelling
        auto* cancel = buttonSaying (*wt, "CANCEL");
        auto* apply = buttonSaying (*wt, "APPLY");
        expect (cancel != nullptr && apply != nullptr, "there are CANCEL and APPLY buttons");
        if (cancel == nullptr || apply == nullptr)
            return finish();
        click (at (*cancel));
        expect (editorOpen() && cancel->getButtonText() == "DISCARD?", "CANCEL asks before it throws a drawing away");
        drag (at (*wave, 0.7f, 0.4f), at (*wave, 0.8f, 0.6f));
        expect (cancel->getButtonText() == "CANCEL", "and forgets the question when the drawing goes on");
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != finished; }), "(what is heard has followed)");
        const auto applied = heardNow();

        // ---- applying
        click (at (*apply));
        expect (waitFor (closed), "APPLY closes the editor, and the listening ends");
        wt = wave = bars = hear = nullptr;      // (gone)
        nameBox = nullptr;
        wtUndo = wtRedo = nullptr;
        {
            const Patch now = proc.patch();
            const auto res = proc.resources();
            expect (now.osc[0].table == "user:Test Table" && now.userTables.count ("Test Table") == 1, "the oscillator plays the new table, and the sound carries it");
            expect (res != nullptr && res->table[0] != nullptr && fingerprint (res->table[0]) == applied, "exactly as it was heard in the editor");
            expect (proc.undoName() == "Osc A Wavetable", "as one step (" + proc.undoName() + ")");
        }
        click (at (*undoButton));
        expect (proc.patch().osc[0].table == ownTable && proc.patch().userTables.empty() && proc.resources()->table[0] == own,
                "undo in the top bar gives the oscillator its old table back");
        click (at (*redoButton));
        expect (proc.patch().osc[0].table == "user:Test Table" && fingerprint (proc.resources()->table[0]) == applied, "and redo the new one");

        // ---- opening a table of one's own, and Escape
        click (at (*editButton));
        nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        expect (editorOpen() && nameBox != nullptr && nameBox->getText() == "Test Table", "a table of your own opens under its own name");
        press (juce::KeyPress (juce::KeyPress::escapeKey));
        expect (waitFor (closed), "Escape closes an editor in which nothing was changed, at once");

        click (at (*editButton));
        wave = withId (stage, "wavetableWave");
        expect (editorOpen() && wave != nullptr, "(open again)");
        if (wave != nullptr)
        {
            drag (at (*wave, 0.2f, 0.2f), at (*wave, 0.4f, 0.8f));
            press (juce::KeyPress (juce::KeyPress::escapeKey));
            auto* cancelNow = buttonSaying (stage, "DISCARD?");
            expect (editorOpen() && cancelNow != nullptr, "with a drawing in it, Escape asks first");
            press (juce::KeyPress (juce::KeyPress::escapeKey));
            expect (waitFor (closed), "and closes on the second press");
            expect (proc.patch().osc[0].table == "user:Test Table" && fingerprint (proc.resources()->table[0]) == applied && proc.undoName() == "Osc A Wavetable",
                    "a drawing that was thrown away has changed nothing");
        }

        // ---- a table another oscillator plays too
        expect (proc.setOscTable (1, "user:Test Table").isEmpty(), "(Osc B plays the same table)");
        settle();
        click (at (*editButton));
        wave = withId (stage, "wavetableWave");
        apply = wave != nullptr ? buttonSaying (stage, "APPLY") : nullptr;
        expect (editorOpen() && wave != nullptr && apply != nullptr, "(open again)");
        if (wave != nullptr && apply != nullptr)
        {
            drag (at (*wave, 0.2f, 0.7f), at (*wave, 0.4f, 0.3f));
            click (at (*apply));
            expect (editorOpen() && apply->getButtonText() == "REPLACE?" && fingerprint (proc.resources()->table[1]) == applied,
                    "APPLY asks first when it would change what another oscillator plays");
            click (at (*apply));
            expect (waitFor (closed), "and applies on the second press");
            const auto res = proc.resources();
            expect (res != nullptr && res->table[0] == res->table[1] && fingerprint (res->table[1]) != applied, "to both oscillators");
            proc.undo();
            proc.undo();
            settle();
            expect (proc.patch().osc[1].table != "user:Test Table" && fingerprint (proc.resources()->table[0]) == applied, "(both undone)");
        }

        // ---- a new table from nothing
        cnoidal->showWavetableEditor (0, true);
        settle();
        wt = withId (stage, "wavetableEditor");
        wave = withId (stage, "wavetableWave");
        bars = withId (stage, "wavetableBars");
        nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        wtUndo = dynamic_cast<juce::Button*> (withId (stage, "wavetableUndo"));
        wtRedo = dynamic_cast<juce::Button*> (withId (stage, "wavetableRedo"));
        expect (wt != nullptr && wave != nullptr && bars != nullptr && nameBox != nullptr && wtUndo != nullptr && wtRedo != nullptr
                 && nameBox->getText() == "My Wavetable", "a new table starts under the name My Wavetable");
        if (wt != nullptr && wave != nullptr && bars != nullptr && wtUndo != nullptr && wtRedo != nullptr)
        {
            expect (waitFor ([&] { return heard() != nullptr; }) && heard()->numFrames() == 1, "as a single frame");
            const auto sine = heardNow();
            drag (at (*bars, 0.05f, 0.8f), at (*bars, 0.5f, 0.3f));
            expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != sine; }), "dragging over the bars sets the harmonics");
            const auto barred = heardNow();
            click (at (*wtUndo));
            expect (waitFor ([&] { return fingerprint (heard()) == sine; }) && wtRedo->isEnabled(), "which is one step as well");
            auto* sineButton = buttonSaying (*wt, "SINE");
            expect (sineButton != nullptr, "the editor has a SINE button");
            if (sineButton != nullptr)
            {
                click (at (*sineButton));
                expect (wtRedo->isEnabled() && ! wtUndo->isEnabled(), "a button that changes nothing leaves no step, and does not take away what can be redone");
            }
            click (at (*wtRedo));
            expect (waitFor ([&] { return fingerprint (heard()) == barred; }), "so it can still be redone");
            auto* saw = buttonSaying (*wt, "SAW");
            expect (saw != nullptr, "and a SAW button");
            if (saw != nullptr)
            {
                click (at (*saw));
                expect (waitFor ([&] { const auto h = fingerprint (heard()); return h != barred && h != sine; }) && ! wtRedo->isEnabled(), "a shape button replaces the frame");
            }
        }
        // (the window goes while the editor is open and its table is still being listened to)
    }
    expect (proc.previewedTable (0) == nullptr, "closing the window ends the listening too");
    expect (proc.patch().osc[0].table == "user:Test Table", "and leaves the sound as it was");
    expect (proc.hasKeptTableEditor(), "but the drawing, which was neither applied nor thrown away, is kept");

    // ---- the next window: the drawing is there again, and stays when the sound changes
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (kEditorWidth, kEditorHeight);
        Stage stage (*editor, false);
        auto* peer = stage.getPeer();
        const auto settle = [&] (int ms = 70) { host.run (2); pump (ms); };
        settle (200);
        auto* nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        expect (withId (stage, "wavetableEditor") != nullptr && nameBox != nullptr && nameBox->getText() == "My Wavetable" && ! proc.hasKeptTableEditor(),
                "a window opened again opens the wavetable editor on the drawing that was left in it");
        for (int waited = 0; waited < 4000 && proc.previewedTable (0) == nullptr; waited += 20) settle (20);
        expect (proc.previewedTable (0) != nullptr, "and the oscillator plays the drawing again");

        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        settle (200);
        expect (withId (stage, "wavetableEditor") != nullptr && proc.patch().osc[0].table != "user:Test Table",
                "loading another sound underneath (a preset arrow, a dropped file, an ASK answer) leaves the drawing open");
        if (peer != nullptr && withId (stage, "wavetableEditor") != nullptr)
        {
            peer->handleKeyPress (juce::KeyPress (juce::KeyPress::escapeKey));
            settle();
            peer->handleKeyPress (juce::KeyPress (juce::KeyPress::escapeKey));
            settle (200);
        }
        expect (withId (stage, "wavetableEditor") == nullptr && proc.previewedTable (0) == nullptr, "where it can still be thrown away");
    }
    expect (! proc.hasKeptTableEditor(), "and a drawing thrown away is not kept for the next window");
    {
        // a message shown while the window is being put together (a project from a newer version,
        // a drawing that was kept) is seen once the window has its size
        juce::Component parent;
        Toast toast;
        parent.addChildComponent (toast);
        toast.show ("A message shown before the window has its size");
        parent.setSize (kEditorWidth, kEditorHeight);
        expect (toast.isVisible() && toast.getWidth() > 100 && toast.getBottom() < parent.getHeight() && toast.getY() > 0,
                "a message shown before the window has its size is placed once it has one");

        const int oneLine = toast.getHeight();
        expect (oneLine < 40, "a short message is on one line (" + juce::String (oneLine) + " high)");

        // a message wider than the window (some ASK errors are) is shown whole, on more lines, not cut to one
        toast.show ("This project's sound was saved by a newer version of Cnoidal, and some of its settings are not used here, "
                    "so it may sound different. It is saved back as it came, as long as nothing is changed here. Open it in "
                    "the newer version to change it there, or save it under another name to keep this one as it is.");
        expect (toast.getHeight() > oneLine && toast.getWidth() <= parent.getWidth() - 80 && toast.getBottom() < parent.getHeight() && toast.getY() > 0,
                "a message wider than the window is shown on more than one line, inside it ("
                    + juce::String (toast.getWidth()) + " x " + juce::String (toast.getHeight()) + ", one line "
                    + juce::String (oneLine) + " high)");
    }

    // =========================================================================================
    // The ASK page: text to sound, on prepared replies and a stand-in for the model's program
    // =========================================================================================
    {
        using State = assist::ModelServer::State;
        using Kind = assist::Session::Entry::Kind;

        auto script = std::make_unique<assist::ScriptedClient>();
        auto* replies = script.get();
        replies->replies = { prepared::start, prepared::pad, prepared::brighter };
        proc.assistSession().useForTests (std::move (script), standInModel (juce::File (rootPath).getChildFile ("Model Stand-In")));
        proc.loadPreset (proc.presets.indexOf ("Init", {}));
        host.run (4);
        pump (60);

        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        auto* cnoidal = dynamic_cast<CnoidalEditor*> (editor.get());
        if (cnoidal == nullptr)
            return 1;
        editor->setSize (kEditorWidth, kEditorHeight);
        Stage stage (*editor, false);
        auto* peer = stage.getPeer();
        if (peer == nullptr)
            return finish();

        const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier);
        const auto settle = [&] (int ms = 70) { host.run (2); pump (ms); };
        const auto send = [&] (juce::Point<float> p, juce::ModifierKeys mods)
        {
            peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
            pump (12);
        };
        const auto click = [&] (juce::Point<float> p) { send (p, none); send (p, left); send (p, none); settle(); };
        const auto press = [&] (const juce::KeyPress& key) { peer->handleKeyPress (key); settle(); };
        const auto type = [&] (const juce::String& text)
        {
            for (const auto c : text)
            {
                peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                pump (5);
            }
            settle();
        };
        const auto at = [&] (juce::Component& c, float x01 = 0.5f, float y01 = 0.5f)
        {
            return stage.getLocalPoint (&c, juce::Point<float> ((float) c.getWidth() * x01, (float) c.getHeight() * y01));
        };
        // (A request takes a second or two here, and well over twenty under the thread sanitizer.)
        // The wait follows the work: on a busy machine a fixed time ran out with the scripted answer
        // still on its way (8 of this case's checks failed under the thread sanitizer, none alone).
        const auto waitFor = [&] (const std::function<bool()>& done, int timeoutMs = 90000)
        {
            return waitWhileWorking (done, test::timeLimit (timeoutMs), [&] { host.run (1); pump (20); });
        };
        const auto sound = [&] { return soundIn (proc); };
        // The same sound: every setting (to a millionth of its range: a setting that is put back passes through the
        // host's 0 to 1 scale and can come out different in its last digit), every route, shape, wavetable and name.
        const auto same = [] (const assist::Sound& a, const assist::Sound& b)
        {
            return assist::differences (a, b).empty() && a.patch.name == b.patch.name && a.patch.notes == b.patch.notes && a.patch.category == b.patch.category;
        };
        const auto ask = [&] (juce::TextEditor& box, const juce::String& text)
        {
            click (at (box));
            type (text);
            const bool typed = box.getText() == text;
            press (juce::KeyPress (juce::KeyPress::returnKey));
            return typed;
        };

        // ---- the fourth tab
        auto* tabs = dynamic_cast<Segmented*> (withId (stage, "pageTabs"));
        expect (tabs != nullptr && withId (stage, "askPage") == nullptr, "the top bar has the page tabs, and ASK is not the page that is open");
        if (tabs != nullptr)
            click (at (*tabs, 0.85f));
        auto* page = withId (stage, "askPage");
        auto* box = dynamic_cast<juce::TextEditor*> (withId (stage, "askInput"));
        auto* mode = dynamic_cast<Segmented*> (withId (stage, "askMode"));
        expect (page != nullptr && box != nullptr && mode != nullptr && proc.uiTab.load() == 3 && tabs != nullptr && tabs->getSelected() == 3, "clicking ASK opens the fourth page");
        if (page == nullptr || box == nullptr || mode == nullptr)
            return finish();
        const auto shows = [page] (const char* what) { return page->getProperties()[what]; };
        const auto state = [&shows]                                     // what the page shows, for a check that fails
        {
            return juce::String (" (busy ") + ((bool) shows ("busy") ? "yes" : "no") + ", held " + ((bool) shows ("held") ? "yes" : "no")
                     + ", last line of kind " + shows ("lastKind").toString() + ": \"" + shows ("lastText").toString().substring (0, 120) + "\")";
        };

        // ---- the model: stopped, started, stopped again (a stand-in that never answers)
        if (! assist::ModelServer::canStart())
        {
            // Windows: the plug-in cannot start the model's program there, so it offers no START
            std::cout << "SKIP  START and STOP: this system cannot start the model's program" << std::endl;
            expect (waitFor ([&] { return (int) shows ("model") == (int) State::stopped; }) && buttonSaying (stage, "START") == nullptr
                        && buttonSaying (stage, "STOP") == nullptr,
                    "where the model's program cannot be started, the page offers neither START nor STOP");
        }
        else
        {
            expect (waitFor ([&] { return (int) shows ("model") == (int) State::stopped && buttonSaying (stage, "START") != nullptr; }),
                    "with the model's program in place and not running, the page says it is stopped and offers START");
            if (auto* start = buttonSaying (stage, "START"))
            {
                click (at (*start));
                expect (waitFor ([&] { return (int) shows ("model") == (int) State::loading && buttonSaying (stage, "STOP") != nullptr; }),
                        "START runs it: the page says it is loading and offers STOP");
                if (auto* stop = buttonSaying (stage, "STOP"))
                    click (at (*stop));
                expect (waitFor ([&] { return (int) shows ("model") == (int) State::stopped && buttonSaying (stage, "START") != nullptr; }), "STOP ends it");
            }
        }

        // ---- a new sound
        const assist::Sound before = sound();
        const juce::String startName = prepared::startName;
        expect (mode->getSelected() == 0 && buttonSaying (stage, "SEND") != nullptr && ! buttonSaying (stage, "SEND")->isEnabled(), "the page starts on NEW, with nothing to send yet");
        replies->delayMs = 400;                         // (time to see the starting sound in the synth while the changes are "written")
        expect (ask (*box, "warm pad that opens slowly"), "a description can be typed into the box");
        expect (waitFor ([&] { return proc.currentPatchName() == startName && (bool) shows ("busy"); }),
                "the model's pick (" + startName + ") goes into the synth as soon as it is chosen, while the changes are still being written" + state());
        expect (waitFor ([&] { return proc.currentPatchName() == "Slow Harbour" && ! (bool) shows ("busy"); }), "Return sends it, and the sound that comes back is loaded into the synth" + state());
        replies->delayMs = 0;
        settle (120);
        const assist::Sound made = sound();
        expect (proc.undoName() == "Ask: warm pad that opens slowly" && proc.isModified() && proc.currentPresetIndex() < 0,
                "as one step for undo, named after the request (" + proc.undoName() + "), and not yet saved");
        expect ((int) shows ("entries") == 2 && (int) shows ("changes") > 3 && (int) shows ("lastKind") == (int) Kind::reply && box->getText().isEmpty(),
                "the conversation shows the request and the reply, and the list shows what changed (" + shows ("changes").toString() + ")");
        expect (mode->getSelected() == 1, "and the switch has moved to CHANGE");
        const juce::StringArray more = juce::StringArray::fromLines (shows ("more").toString());
        auto* firstMore = dynamic_cast<juce::Button*> (withId (stage, "askMore1"));
        expect (more.size() == assist::SoundDesigner::kCandidates - 1 && ! more.contains (startName) && firstMore != nullptr && firstMore->isShowing()
                    && firstMore->getButtonText() == more[0],
                "under the reply, 3 MORE offers the best matches for its words besides the model's pick (" + more.joinIntoString (", ") + ")");

        // ---- undo and redo
        auto* pageUndo = buttonSaying (stage, "UNDO");
        auto* topRedo = dynamic_cast<juce::Button*> (withId (stage, "redo"));
        auto* topUndo = dynamic_cast<juce::Button*> (withId (stage, "undo"));
        expect (pageUndo != nullptr && topRedo != nullptr && topUndo != nullptr, "the page has UNDO, and the top bar undo and redo");
        if (auto* undo = pageUndo)
        {
            click (at (*undo));
            expect (same (sound(), before) && proc.currentPatchName() == "Init", "UNDO on the page puts back the sound that was there before");
        }
        if (auto* redo = topRedo)
        {
            click (at (*redo));
            expect (same (sound(), made), "and redo in the top bar brings the new sound back");
        }

        // ---- a change, after a fader was moved by hand
        const int cutoff2 = cno::filterParam (1, cno::FltP::Cutoff), reverbMix = cno::pid::ReverbMix;
        proc.endUndoGroup();
        proc.setValue (reverbMix, 0.12f);
        proc.endUndoGroup();
        settle (120);
        ask (*box, "brighter");
        expect (waitFor ([&] { return near (proc.value (cutoff2), 3200.0f, 1.0f) && ! (bool) shows ("busy"); }), "a second request changes the sound that is loaded" + state());
        settle (120);
        expect (near (proc.value (reverbMix), 0.12f, 1.0e-3f), "starting from it as it is now: what was moved by hand in between is kept");
        expect (replies->seen.size() == 3 && replies->seen.back().messages.back().text.contains ("- warm pad that opens slowly")
                    && replies->seen.back().messages.back().text.contains ("\"reverb_mix\": 0.12"),
                "and the model was shown that sound, and told what was asked for before");
        expect (proc.undoName() == "Ask: brighter", "it is a step of its own");
        expect (shows ("more").toString().isEmpty() && (firstMore == nullptr || ! firstMore->isShowing()), "and 3 MORE has gone: it was for the new sound");
        if (auto* undo = topUndo)
            click (at (*undo));
        settle (120);
        expect (near (proc.value (cutoff2), 1600.0f, 1.0f) && near (proc.value (reverbMix), 0.12f, 1.0e-3f) && proc.currentPatchName() == "Slow Harbour",
                "one undo takes back that request alone");
        const assist::Sound kept = sound();

        // ---- a request that is called off
        replies->replies.push_back (prepared::longerTail);
        replies->delayMs = 1500;
        ask (*box, "less reverb, longer tail");
        expect (waitFor ([&] { return (bool) shows ("busy") && buttonSaying (stage, "CANCEL") != nullptr && buttonSaying (stage, "SEND") == nullptr; }),
                "while a request is under way the page says so, and CANCEL takes the place of SEND");
        if (auto* cancel = buttonSaying (stage, "CANCEL"))
            click (at (*cancel));
        expect (waitFor ([&] { return ! (bool) shows ("busy"); }) && (int) shows ("lastKind") == (int) Kind::note && same (sound(), kept) && buttonSaying (stage, "SEND") != nullptr,
                "CANCEL gives up on it and leaves the sound in the synth as it was");

        // ---- a request the model does not answer
        replies->delayMs = 0;
        replies->replies.clear();
        replies->seen.clear();
        ask (*box, "and again");
        expect (waitFor ([&] { return ! (bool) shows ("busy") && (int) shows ("lastKind") == (int) Kind::error; }) && same (sound(), kept),
                "a request that fails says why in the conversation and changes nothing");

        // ---- a fader moved while a request is on its way: the answer waits for the player's word
        {
            const int release = cno::envParam (0, cno::EnvP::Release);
            const auto askAndTouch = [&] (const char* request, float mix)
            {
                replies->replies = { prepared::longerTail };
                replies->seen.clear();
                replies->delayMs = 700;
                ask (*box, request);
                const bool under = waitFor ([&] { return (bool) shows ("busy"); });
                proc.endUndoGroup();
                proc.setValue (reverbMix, mix);                          // by hand, after the request was sent
                proc.endUndoGroup();
                return under;
            };

            expect (askAndTouch ("longer tail", 0.2f), "(a request under way, and a fader moved)");
            const assist::Sound mine = sound();
            const bool settled = waitFor ([&] { return ! (bool) shows ("busy") && (bool) shows ("held"); });
            expect (settled && same (sound(), mine) && buttonSaying (stage, "LOAD IT") != nullptr && buttonSaying (stage, "KEEP MINE") != nullptr
                        && (int) shows ("lastKind") == (int) Kind::note,
                    "a sound that arrives after the synth's own was changed by hand is not loaded: the page says so and offers LOAD IT and KEEP MINE" + state());
            if (auto* keep = buttonSaying (stage, "KEEP MINE"))
                click (at (*keep));
            expect (! (bool) shows ("held") && same (sound(), mine) && buttonSaying (stage, "LOAD IT") == nullptr && buttonSaying (stage, "KEEP MINE") == nullptr,
                    "KEEP MINE leaves the synth as it is, and the two buttons go");

            expect (askAndTouch ("longer tail after all", 0.25f), "(and once more)");
            expect (waitFor ([&] { return ! (bool) shows ("busy") && (bool) shows ("held"); }) && ! near (proc.value (release), 3.5f, 0.01f), "(held again)" + state());
            if (auto* load = buttonSaying (stage, "LOAD IT"))
                click (at (*load));
            settle (120);
            expect (! (bool) shows ("held") && near (proc.value (release), 3.5f, 0.01f) && proc.undoName() == "Ask: longer tail after all" && buttonSaying (stage, "LOAD IT") == nullptr,
                    "LOAD IT puts the new sound in the synth, as a step for undo" + state() + ", undo step \"" + proc.undoName() + "\"");
            replies->delayMs = 0;
        }

        // ---- the conversation belongs to the synth: it is still there in a new window
        const int entries = (int) shows ("entries");
        cnoidal->showTab (0);
        settle();
        expect (withId (stage, "askPage") == nullptr, "(another page)");
        cnoidal->showTab (3);
        settle();
        expect (withId (stage, "askPage") != nullptr && (int) withId (stage, "askPage")->getProperties()["entries"] == entries && entries >= 6,
                "coming back to the page finds the whole conversation (" + juce::String (entries) + " lines)");

        // ---- a server Cnoidal did not start, on the usual port (shown as the session would see it)
        {
            assist::ModelServer::Status stranger;
            stranger.state = State::stranger;
            stranger.port = 8090;
            proc.assistSession().pinModelForTests (stranger);
            const bool canStart = assist::ModelServer::canStart();          // (START only where the program can be started)
            expect (waitFor ([&] { return buttonSaying (stage, "USE IT") != nullptr && (buttonSaying (stage, "START") != nullptr) == canStart
                                              && buttonSaying (stage, "STOP") == nullptr; }, 5000),
                    canStart ? "a server on the usual port that Cnoidal did not start is shown with USE IT and START, and no STOP"
                             : "a server on the usual port that Cnoidal did not start is shown with USE IT, and no START or STOP");
        }
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> again (proc.createEditor());
        again->setSize (kEditorWidth, kEditorHeight);
        Stage stage (*again, false);
        pump (80);
        auto* page = withId (stage, "askPage");
        expect (page != nullptr && (int) page->getProperties()["entries"] >= 6, "and so does a window opened afresh, on the page it was closed on");
    }

    interfaceCases ({}, expect);
    return finish();
}

// =============================================================================================
// Text to sound (development prototype). A model running on this computer turns a typed
// description into changes to a sound: see Source/Assist. scripts/ai-server.sh starts the model.
// =============================================================================================
// The sentence of a sound's notes that says what it is. The rest of the notes says how to play
// it and what its macros do ("M1 opens the filter"), which nobody would type as a request, and
// so does an opening such as "Hold a chord:", which is taken off.
juce::String firstSentence (const juce::String& notes)
{
    juce::String text = notes.trim();
    for (int i = 0; i < text.length(); ++i)
        if ((text[i] == '.' || text[i] == '!' || text[i] == '?') && (i + 1 == text.length() || text[i + 1] == ' '))
        {
            text = text.substring (0, i + 1);
            break;
        }
    const int colon = text.indexOf (": ");
    if (colon > 0 && colon < 30 && (text.startsWith ("Hold ") || text.startsWith ("Hit ") || text.startsWith ("Play ")))
    {
        text = text.substring (colon + 2).trim();
        text = text.substring (0, 1).toUpperCase() + text.substring (1);
    }
    return text;
}

// The factory bank as sounds a conversation can start from.
std::vector<assist::CatalogEntry> factoryCatalog (CnoidalProcessor& proc)
{
    std::vector<assist::CatalogEntry> entries;
    for (const auto& info : proc.presets.presets())
    {
        if (! info.factory) continue;
        juce::String error;
        assist::Sound sound;
        if (assist::Sound::fromVar (proc.presets.load (info, error), sound, error) && ! assist::usesSequencers (sound))
            entries.push_back ({ info.name, info.category, sound.patch.notes, sound, info.pack, info.tags });
    }
    return entries;
}

// ---------------------------------------------------------------------------------------------
// The words of the factory bank a request can be matched by: the categories, the tags, and the
// words of the sounds' descriptions (the first sentence of their notes), each with how many of the
// sounds ASK can start from use it. The synonym table (Assets/Assist/synonyms.txt) maps what
// people type to these and nothing else.
struct Vocabulary
{
    static constexpr int kMinUses = 3;              // a description word counts once this many sounds use it
    std::map<juce::String, int> categories;         // lower case
    std::map<juce::String, int> tags;               // as written
    std::map<juce::String, int> words;              // as matchWords reads them
    int sounds = 0;

    // Whether a word, as a synonym table's right side gives it, is one of the bank's.
    bool has (const juce::String& word) const
    {
        const juce::String w = word.trim().toLowerCase();
        if (categories.count (w) == 1 || tags.count (w) == 1)
            return true;
        const auto read = assist::matchWords (w);
        return read.size() == 1 && words.count (read[0]) == 1 && words.at (read[0]) >= kMinUses;
    }
};

Vocabulary vocabularyOf (const std::vector<assist::CatalogEntry>& catalog)
{
    Vocabulary v;
    for (const auto& e : catalog)
    {
        ++v.sounds;
        ++v.categories[e.category.toLowerCase()];
        for (const auto& t : e.tags)
            ++v.tags[t.toLowerCase()];
        for (const auto& w : assist::matchWords (firstSentence (e.notes)))
            ++v.words[w];
    }
    return v;
}

// The problems with a synonym table: lines it cannot read, and words on a right side that are not
// the bank's.
juce::StringArray synonymProblems (const juce::String& text, const Vocabulary& v, assist::SynonymTable* read = nullptr)
{
    juce::StringArray problems;
    const auto table = assist::SynonymTable::parse (text, &problems);
    for (const auto& g : table.groups())
        for (const auto& w : g.means)
            if (! v.has (w))
                problems.add ("line " + juce::String (g.line) + ": \"" + w + "\" is not a tag, a category or a word of at least "
                              + juce::String (Vocabulary::kMinUses) + " sounds' descriptions");
    if (read != nullptr) *read = table;
    return problems;
}


// The factory sounds ASK would offer the model to start a new sound from, for a request. --why
// gives each one's score and where each of the request's words was found in it.
// The sound search (Assist/SoundSearch.h) for a designer, asking the llama-server with CLAP's text
// half on this computer's `port` (no key: one started by hand, for the benches and shortlist).
void useSoundSearch (assist::SoundDesigner& designer, int port)
{
    const auto map = assist::SoundMap::factory();
    if (port <= 0 || map == nullptr) return;
    designer.useSoundMap (map);
    designer.hearRequest = [map, port] (const juce::String& request) { return map->requestVector (assist::firstTokenOf (port, {}, request, 10000)); };
}

// The sound search's own server, as START runs it, with no chat model: started, asked for one
// request's blend with its key, stopped. It starts only if none is running on its port.
int clapLive (const juce::StringArray& args)
{
    const juce::String request = args.size() > 1 && ! args[1].startsWith ("--") ? args[1] : juce::String ("dusty lofi chords with vinyl crackle");
    assist::ModelServer search (assist::ModelServer::Config::searchFromEnvironment());
    std::cout << "Model: " << search.config().model.getFullPathName() << (search.config().model.existsAsFile() ? "" : " (missing)") << std::endl;
    std::cout << "Command: " << search.config().command().joinIntoString (" ") << std::endl;
    if (assist::SoundMap::factory() == nullptr) { std::cout << "This build has no sound map." << std::endl; return 1; }
    if (search.check().state != assist::ModelServer::State::stopped)
    {
        std::cout << "Something already answers on port " << search.config().port << ": not started here." << std::endl;
        return 1;
    }
    search.holdLease();
    const double began = juce::Time::getMillisecondCounterHiRes();
    const juce::String error = search.start();
    if (error.isNotEmpty()) { std::cout << "START: " << error << std::endl; return 1; }
    auto status = search.check();
    while (status.state == assist::ModelServer::State::loading && juce::Time::getMillisecondCounterHiRes() - began < 60000.0)
    {
        juce::Thread::sleep (100);
        status = search.check();
    }
    std::cout << "Ready in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - began) / 1000.0, 1) << " s on port " << status.port
              << ", pid " << status.pid << (status.answers() ? "" : " (not answering: " + status.detail + ")") << std::endl;
    int result = status.answers() ? 0 : 1;
    if (status.answers())
    {
        juce::String why;
        const double asked = juce::Time::getMillisecondCounterHiRes();
        const auto first = assist::firstTokenOf (status.port, search.key(), request, 5000, &why);
        const double ms = juce::Time::getMillisecondCounterHiRes() - asked;
        const auto noKey = assist::firstTokenOf (status.port, {}, request, 5000);
        std::cout << "One request: " << juce::String (ms, 1) << " ms, " << (int) first.size() << " numbers" << (why.isNotEmpty() ? " (" + why + ")" : juce::String())
                  << "; without the key: " << (noKey.empty() ? "refused" : "ANSWERED") << std::endl;
        if (first.empty() || ! noKey.empty()) result = 1;

        Host host;
        assist::ScriptedClient nobody;
        assist::SoundDesigner designer (nobody, factoryCatalog (host.proc), {});
        designer.useSoundMap (assist::SoundMap::factory());
        const int port = status.port;
        const juce::String key = search.key();
        designer.hearRequest = [port, key] (const juce::String& r) { return assist::SoundMap::factory()->requestVector (assist::firstTokenOf (port, key, r, 5000)); };
        const auto b = designer.blend (request);
        std::cout << "\"" << request << "\": " << (b.bySound ? "by words and sound" : "by words only") << std::endl;
        for (size_t i = 0; i < b.offered.size() && i < 6; ++i)
            std::cout << "  " << (int) i + 1 << ". " << b.offered[i]->name << " (" << b.offered[i]->category << ")" << std::endl;
        if (! b.offered.empty())
            std::cout << "  3 MORE beside " << b.offered.front()->name << ": " << designer.more (b, b.offered.front()).joinIntoString (", ") << std::endl;
        if (! b.bySound) result = 1;
    }
    const juce::String stopped = search.stop();
    std::cout << "STOP: " << (stopped.isEmpty() ? "stopped" : stopped) << std::endl;
    search.leave();
    return result;
}

int shortlistFor (const juce::StringArray& args)
{
    if (args.size() < 2 || args[1].startsWith ("--"))
    {
        std::cout << "usage: CnoidalTool shortlist \"<request>\" [--why]" << std::endl;
        return 2;
    }
    const bool why = args.contains ("--why");
    Host host;
    assist::ScriptedClient nobody;
    assist::SoundDesigner designer (nobody, factoryCatalog (host.proc), {});
    const int clap = option (args, "--clap-port", "0").getIntValue();
    if (clap > 0)
    {
        useSoundSearch (designer, clap);
        const auto b = designer.blend (args[1]);
        std::cout << (b.bySound ? "By words and sound" + (b.types.isEmpty() ? juce::String() : ", inside " + b.types.joinIntoString (", "))
                                : juce::String ("By words only: the sound search on port " + juce::String (clap) + " did not answer")) << std::endl;
        int n = 0;
        for (const auto* e : b.offered)
            std::cout << juce::String (++n).paddedLeft (' ', 3) << "  " << e->name << " (" << e->category << ")" << std::endl;
        if (b.bySound && ! b.offered.empty())
            std::cout << "3 MORE beside " << b.offered.front()->name << ": " << designer.more (b, b.offered.front()).joinIntoString (", ") << std::endl;
        return 0;
    }
    const auto list = designer.listed (args[1]);
    if (why)
        std::cout << "Scored by the request's own words, +8 in the name, +6 in the category, +4 in the tags, +2 in the notes and +2 in the pack,\n"
                     "and by the bank's words it reaches through Assets/Assist/synonyms.txt at half that, once per word or phrase."
                  << std::endl << std::endl << "     sound                               words  synonyms" << std::endl;
    int n = 0;
    for (const auto& l : list)
    {
        const juce::String sound = l.entry->name + " (" + l.entry->category + ")";
        if (! why)
        {
            std::cout << juce::String (++n).paddedLeft (' ', 3) << "  " << sound << std::endl;
            continue;
        }
        const bool init = &l == &list.back() && l.entry->name == "Init";
        const juce::String reason = l.words + l.synonyms > 0 ? l.why.joinIntoString ("; ")
                                  : (init ? juce::String ("always listed") : juce::String ("no word found: fills a place, one sound of each category in turn"));
        std::cout << juce::String (++n).paddedLeft (' ', 3) << "  " << sound.paddedRight (' ', 36) << juce::String (l.words).paddedLeft (' ', 5)
                  << juce::String (l.synonyms).paddedLeft (' ', 10)
                  << "  " << reason << std::endl;
    }
    return 0;
}

// A few seconds of the sound now loaded, played the way its category usually is, for listening to.
// `held` (seconds, from slowStart) plays one long note or chord instead, for a sound that needs it.
// `glides` (demoGlides) plays a run whose notes overlap, up and back down, so that the slides are
// heard: the listening of round 2 could not judge "more glide" on notes played apart.
void playDemo (Host& host, const juce::String& category, std::vector<float>& l, std::vector<float>& r, double held, bool glides)
{
    const bool low = category == "Bass" || category == "Drums";
    const bool mono = low || category == "Lead" || category == "FX" || category == "Cinematic";
    const bool sustained = category == "Pad" || category == "Strings" || category == "Texture" || category == "Vocal" || category == "Brass"
                        || category == "Arp" || category == "Sequence" || category == "FX" || category == "Cinematic";
    const int root = low ? 36 : (category == "Lead" || category == "Bells" || category == "Pluck" ? 60 : 48);
    const auto blocks = [] (double seconds) { return (int) (seconds * kRate / kBlock); };
    const auto play = [&] (std::initializer_list<int> notes, double down, double gap)
    {
        for (int n : notes) host.noteOn (root + n, 0.8f);
        host.run (blocks (down), &l, &r);
        for (int n : notes) host.noteOff (root + n);
        host.run (blocks (gap), &l, &r);
    };

    host.proc.reset();
    host.run (8);
    if (glides && held <= 0.0)
    {
        const double step = sustained ? 1.2 : 0.45;
        int sounding = -1;
        for (int n : { 0, 7, 12, 3, 0 })
        {
            host.noteOn (root + n, 0.8f);               // before the last one is let go: legato, so it slides
            if (sounding >= 0) host.noteOff (root + sounding);
            sounding = n;
            host.run (blocks (step), &l, &r);
        }
        host.run (blocks (step), &l, &r);               // the last note held twice as long
        host.noteOff (root + sounding);
    }
    else if (held > 0.0)
    {
        if (mono) play ({ 0 }, held, 0.0);
        else      play ({ 0, 7, 12, 16 }, held, 0.0);
    }
    else if (sustained)
    {
        if (mono) { play ({ 0 }, 2.0, 0.3); play ({ 7 }, 2.0, 0.0); }
        else      { play ({ 0, 7, 12, 16 }, 4.0, 0.0); }
    }
    else
    {
        for (int n : { 0, 3, 7, 12 }) play ({ n }, 0.32, 0.08);
        if (mono) play ({ 0 }, 0.9, 0.0);
        else      play ({ 0, 7, 12, 16 }, 0.9, 0.0);
    }
    host.run (blocks (2.5), &l, &r);
}

// Everything one text-to-sound session needs: the synth to play results on, the model, and the
// folder its sounds are written to.
struct Studio
{
    explicit Studio (const juce::StringArray& args)
        : client (assist::LocalServerClient::portFromUrl (option (args, "--server", "http://127.0.0.1:" + juce::String (assist::LocalServerClient::defaultPort())))),
          designer (client, factoryCatalog (host.proc), [this] (assist::Sound& s) { return hear (host, s); })
    {
        // the server scripts/ai-server.sh or START began, on its port and with its key
        if (option (args, "--server").isEmpty())
        {
            if (givenScratchRunFolder)
                std::cout << "(CnoidalTool " << args[0] << " was given a record folder of its own, where no model's server is found: "
                             "add it to asksModel in Tools/CnoidalTool.cpp, or give --server.)" << std::endl;
            assist::ModelServer server;
            const auto status = server.check();
            if (status.port > 0)
                client.setEndpoint (status.port, server.key());
            if (status.state == assist::ModelServer::State::stranger)
                std::cout << "(The server on port " << status.port << " was not started by Cnoidal or its script.)" << std::endl;
        }

        const juce::String out = option (args, "--out");
        folder = out.isNotEmpty() ? juce::File::getCurrentWorkingDirectory().getChildFile (out)
                                  : Library::userRoot().getChildFile ("AI Sessions").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S"));
    }

    // Writes the sound as a preset and as a short audio file. Returns the preset; `audio` gets the other.
    juce::File write (const assist::Sound& sound, juce::File& audio)
    {
        folder.createDirectory();
        const juce::String stem = juce::String (++written).paddedLeft ('0', 2) + " " + PresetManager::legalName (sound.patch.name);
        const juce::File preset = folder.getChildFile (stem + PresetManager::fileExtension());
        preset.replaceWithText (juce::JSON::toString (sound.toVar(), false));

        std::vector<float> l, r;
        audio = folder.getChildFile (stem + ".wav");
        if (host.proc.applyState (sound.toVar(), true).isEmpty())
        {
            playDemo (host, sound.patch.category, l, r, slowStart (sound), demoGlides (sound));
            writeWav (audio, l, r);
        }
        return preset;
    }

    Host host;
    assist::LocalServerClient client;
    assist::SoundDesigner designer;
    juce::File folder;
    int written = 0;
};

// Dots while the model writes, so a wait of a minute does not look like a hang.
struct ProgressDots
{
    void operator() (const juce::String& newStage, const juce::String& text)
    {
        if (newStage != stage)
        {
            end();
            stage = newStage;
            std::cout << (stage == "start" ? "Choosing a starting point " : (stage == "write" ? "Writing the sound " : "Repairing ")) << std::flush;
        }
        for (; shown + 60 <= text.length(); shown += 60)
            std::cout << "." << std::flush;
    }

    void end()
    {
        if (stage.isNotEmpty()) std::cout << std::endl;
        stage.clear();
        shown = 0;
    }

    juce::String stage;
    int shown = 0;
};

void printTurn (const assist::Turn& turn, const assist::Sound& sound)
{
    if (turn.startedFrom.isNotEmpty())
    {
        juce::StringArray others = turn.candidates;
        others.removeString (turn.startedFrom);
        std::cout << "Started from: " << turn.startedFrom << (others.isEmpty() ? juce::String() : " (3 more: " + others.joinIntoString (", ") + ")") << std::endl;
    }
    std::cout << "Sound: " << sound.patch.name << " (" << sound.patch.category << ")" << std::endl
              << "Plan:  " << turn.report.plan << std::endl
              << "Notes: " << sound.patch.notes << std::endl
              << "Changed " << turn.report.changes.size() << ":" << std::endl;
    for (const auto& c : turn.report.changes)
        std::cout << "  " << c << std::endl;
    if (! turn.report.dropped.isEmpty())
    {
        std::cout << "Could not use:" << std::endl;
        for (const auto& d : turn.report.dropped) std::cout << "  " << d << std::endl;
    }
    if (turn.aim.given)
        std::cout << "Aim:      attack_ms " << juce::roundToInt (turn.aim.attackMs) << ", held_db " << juce::roundToInt (turn.aim.heldDb)
                  << ", tail_s " << juce::String (turn.aim.tailSeconds, 2) << ", bright " << assist::brightnessSteps()[juce::jlimit (0, 4, turn.aim.brighter + 2)] << std::endl;
    std::cout << "Measured: " << turn.heard.asText() << std::endl;
    for (const auto& m : turn.missed)
        std::cout << "Misses its aim: it " << m << std::endl;
    if (turn.heard.played && ! turn.heard.silent)
        std::cout << "Level: " << juce::String (turn.heard.loudDb, 1) << " dB, peaks at " << juce::String (turn.heard.peakDb, 1) << " dB" << std::endl;
    if (! turn.problems.isEmpty())
    {
        std::cout << "Still wrong after " << turn.repairs << " repair(s):" << std::endl;
        for (const auto& p : turn.problems) std::cout << "  " << p << std::endl;
    }
    else if (turn.repairs > 0)
    {
        std::cout << "Repaired " << turn.repairs << " time(s). It was sent back for:" << std::endl;
        for (const auto& p : turn.repaired) std::cout << "  " << p << std::endl;
    }
    std::cout << "Took " << juce::String (turn.seconds, 1) << " s: " << turn.calls << " model call(s) lasting " << juce::String (turn.modelSeconds, 1)
              << " s; read " << turn.promptTokens << " tokens, reused " << turn.cachedTokens << ", wrote " << turn.replyTokens << std::endl;
}

bool modelIsReady (Studio& studio)
{
    juce::String detail;
    const bool ready = studio.client.isReady (detail);
    std::cout << detail << std::endl;
    return ready;
}

// The model reads the reference once and the server keeps it, so every request after is quick to start.
bool readReference (Studio& studio)
{
    std::cout << "The model is reading Cnoidal's reference (once per server start; later runs reuse it) ... " << std::flush;
    const assist::ModelReply warm = studio.designer.warmUp();
    std::cout << (warm.ok ? juce::String (warm.seconds, 1) + " s (" + juce::String (warm.promptTokens) + " tokens read, " + juce::String (warm.cachedTokens) + " reused)"
                          : "failed: " + warm.error) << std::endl;
    return warm.ok;
}

// CnoidalTool ask "<description>" [--from "<preset>"] [--out <folder>] [--server <url>]
int ask (const juce::StringArray& args)
{
    if (args.size() < 2 || args[1].startsWith ("--"))
    {
        std::cout << "usage: CnoidalTool ask \"<description>\" [--from \"<preset>\"] [--out <folder>] [--server <url>]" << std::endl;
        return 2;
    }

    Studio studio (args);
    if (! modelIsReady (studio))
        return 1;

    if (const juce::String from = option (args, "--from"); from.isNotEmpty())
    {
        const int index = studio.host.proc.presets.indexOf (from, {});
        juce::String error;
        assist::Sound sound;
        if (index < 0 || ! assist::Sound::fromVar (studio.host.proc.presets.load (studio.host.proc.presets.presets().getReference (index), error), sound, error))
        {
            std::cout << "No preset called " << from << std::endl;
            return 1;
        }
        studio.designer.startFrom (sound);
    }

    ProgressDots dots;
    const assist::Turn turn = studio.designer.ask (args[1], std::ref (dots));
    dots.end();
    if (! turn.ok)
    {
        std::cout << "Failed: " << turn.error << std::endl;
        return 1;
    }

    printTurn (turn, studio.designer.sound());
    juce::File audio;
    const juce::File preset = studio.write (studio.designer.sound(), audio);
    std::cout << "Preset: " << preset.getFullPathName() << std::endl << "Audio:  " << audio.getFullPathName() << std::endl;
    return turn.problems.isEmpty() ? 0 : 3;
}

// CnoidalTool chat [--out <folder>] [--server <url>]
int chat (const juce::StringArray& args)
{
    Studio studio (args);
    if (! modelIsReady (studio) || ! readReference (studio))
        return 1;

    std::cout << std::endl << "Describe a sound, then keep typing to change it." << std::endl
              << "/new starts another sound, /undo takes back the last change, /show lists the current sound, /play plays it," << std::endl
              << "/save files it in your presets under AI, /quit ends. Sounds are written to " << studio.folder.getFullPathName() << std::endl;

    juce::File lastAudio;
    std::string typed;
    for (;;)
    {
        std::cout << std::endl << (studio.designer.hasSound() ? studio.designer.sound().patch.name + " > " : juce::String ("new sound > ")) << std::flush;
        if (! std::getline (std::cin, typed))
            break;
        const juce::String line = juce::String::fromUTF8 (typed.c_str()).trim();
        if (line.isEmpty())
            continue;

        if (line == "/quit" || line == "/exit")
            break;
        if (line == "/new")
        {
            studio.designer.startNew();
            continue;
        }
        if (line == "/undo")
        {
            std::cout << (studio.designer.undo() ? "Back to " + studio.designer.sound().patch.name : juce::String ("Nothing to take back.")) << std::endl;
            continue;
        }
        if (line == "/show" || line == "/play" || line == "/save")
        {
            if (! studio.designer.hasSound())
            {
                std::cout << "There is no sound yet." << std::endl;
            }
            else if (line == "/show")
            {
                std::cout << assist::describe (studio.designer.sound()) << "measured: " << studio.designer.heard().asText() << std::endl;
            }
            else if (line == "/play")
            {
                juce::ChildProcess player;
                if (lastAudio.existsAsFile() && player.start (juce::StringArray { "/usr/bin/afplay", lastAudio.getFullPathName() }))
                    player.waitForProcessToFinish (30000);
                else
                    std::cout << "Could not play " << lastAudio.getFullPathName() << std::endl;
            }
            else
            {
                juce::String error;
                const assist::Sound& sound = studio.designer.sound();
                const juce::File file = studio.host.proc.presets.save (sound.patch.name, "AI", sound.toVar(), error);
                std::cout << (error.isEmpty() ? "Saved as " + file.getFullPathName() : "Could not save: " + error) << std::endl;
            }
            continue;
        }
        if (line.startsWith ("/"))
        {
            std::cout << "Commands: /new /undo /show /play /save /quit" << std::endl;
            continue;
        }

        ProgressDots dots;
        const assist::Turn turn = studio.designer.ask (line, std::ref (dots));
        dots.end();
        if (! turn.ok)
        {
            std::cout << "Failed: " << turn.error << std::endl;
            continue;
        }
        printTurn (turn, studio.designer.sound());
        const juce::File preset = studio.write (studio.designer.sound(), lastAudio);
        std::cout << "Preset: " << preset.getFileName() << "   Audio: " << lastAudio.getFileName() << "   (/play to hear it)" << std::endl;
    }
    return 0;
}

juce::String htmlText (const juce::String& text)
{
    return text.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;");
}

// CnoidalTool ask-batch <descriptions file> <out folder> [--server <url>]
// One description per line. A line that starts with > changes the sound of the line before it.
// Writes every preset and audio file, a table of timings and measurements, and a page to listen from.
// What a request in a batch file should come out as, written after a "|" on its line. Each word is
// one thing that can be measured without ears:
//   attack<30  attack>250      ms until a held note reaches half its loudest level
//   held<-18   held>-8         dB under the key as it is let go, against the loudest moment
//   tail<0.5   tail>3          s of ringing after the key
//   bright<400 bright>2000     Hz, the centre of the spectrum
//   opens  closes              an octave or more brighter (darker) as the key is let go than as the note starts
//   brighter darker longer shorter slower faster     against the sound before this request: a third of an
//                              octave in brightness, twice (half) the tail, half as long again (two thirds
//                              as long) to speak. Smaller changes went unheard in the first bench run.
//                              "longer" is not scored where the tail before is over half of what a tail is
//                              measured for (assist::kLongestTail): no sound could be heard to meet it.
//   tuned                      clearly pitched, on the key or whole octaves from it
//   on:<id>  off:<id>          a switch of the finished sound, for example on:dist_on
struct Expected { juce::String word, got; bool met = false; bool scored = true; };

// How many of them count: one that could not be scored (see "longer") is neither met nor missed.
int scoredCount (const std::vector<Expected>& list)
{
    return (int) std::count_if (list.begin(), list.end(), [] (const Expected& e) { return e.scored; });
}

// Which reading of the expectations a bench run was scored by: raise it whenever
// scoreExpectations passes or fails something differently, so that runs scored apart are not
// compared as if they were scored alike (ask-bench rescore brings an older run up to date).
constexpr int expectationScorer = 3;      // 2: sizes for the words that compare (see above)
                                          // 3: a failed request's expectations count, as not met; a quantity nobody
                                          //    knows before < or > is not read as brightness; "longer" may go unscored

std::vector<Expected> scoreExpectations (const juce::String& words, const assist::Heard& before, const assist::Heard& after, const assist::Sound& sound)
{
    std::vector<Expected> out;
    const bool usable = after.played && after.finite && ! after.silent;
    const bool compare = usable && before.played && ! before.silent;

    for (const auto& word : juce::StringArray::fromTokens (words, " ", ""))
    {
        if (word.isEmpty()) continue;
        Expected e;
        e.word = word;

        const int less = word.indexOfChar ('<'), more = word.indexOfChar ('>');
        if (less > 0 || more > 0)
        {
            // (any other word, "atack" or "brightness", used to be read as brightness, and could be met)
            const juce::String what = word.substring (0, juce::jmax (less, more));
            const bool known = what == "attack" || what == "held" || what == "tail" || what == "bright";
            const double limit = word.substring (juce::jmax (less, more) + 1).getDoubleValue();
            const double value = what == "attack" ? after.speakMs : (what == "held" ? after.heldDb : (what == "tail" ? after.tailSeconds : after.centreHz));
            e.got = known ? juce::String (value, what == "tail" ? 1 : 0) : juce::String ("not a word this understands");
            e.met = known && usable && (less > 0 ? value < limit : value > limit);
        }
        else if (word.startsWith ("on:") || word.startsWith ("off:"))
        {
            const int param = cno::findParam (word.fromFirstOccurrenceOf (":", false, false).toStdString());
            const bool on = param >= 0 && sound.values[param] > 0.5f;
            e.got = param < 0 ? "no such setting" : (on ? "on" : "off");
            e.met = param >= 0 && on == word.startsWith ("on:");
        }
        else if (word == "opens" || word == "closes")
        {
            e.got = juce::String (juce::roundToInt (after.startHz)) + " to " + juce::String (juce::roundToInt (after.endHz));
            e.met = usable && (word == "opens" ? after.endHz >= 2.0 * after.startHz : 2.0 * after.endHz <= after.startHz);
        }
        else if (word == "tuned")
        {
            const double off = std::abs (after.pitchOffset - 12.0 * std::round (after.pitchOffset / 12.0));
            e.got = after.clarity < 0.5 ? juce::String ("no clear pitch") : juce::String (after.pitchOffset, 2) + " st";
            e.met = usable && after.clarity >= 0.5 && off < 0.3;
        }
        else
        {
            const bool up = word == "brighter" || word == "longer" || word == "slower";
            const bool bright = word == "brighter" || word == "darker", tail = word == "longer" || word == "shorter";
            const double was = bright ? before.centreHz : (tail ? before.tailSeconds : before.speakMs);
            const double is = bright ? after.centreHz : (tail ? after.tailSeconds : after.speakMs);
            const bool known = bright || tail || word == "slower" || word == "faster";
            e.got = known ? juce::String (was, tail ? 1 : 0) + " to " + juce::String (is, tail ? 1 : 0) : juce::String ("not a word this understands");
            // How far a change must go to be heard as the one asked for. Set against the user's
            // listening of the first bench run (docs/ask-plan.md): a rise from 175 to 230 Hz as a
            // pad was held, and a tail cut from 5.9 to 3.7 s for "less reverb", went unheard, while
            // half an octave brighter or darker was heard.
            const double ratio = bright ? std::pow (2.0, 1.0 / 3.0) : (tail ? 2.0 : 1.5);
            const double floor = bright ? 1.0 : (tail ? 0.3 : 50.0);                // below this a change is not one
            e.met = known && compare && (up ? is >= ratio * was && is - was > floor : ratio * is <= was && was - is > floor)
                 && (! bright || before.root == after.root);
            // A tail is followed for kLongestTail seconds and no further, so twice a tail of more
            // than half that cannot be measured: "longer" is then neither met nor missed.
            if (word == "longer" && ratio * was > assist::kLongestTail)
            {
                e.scored = false;
                e.met = false;
            }
        }
        out.push_back (e);
    }
    return out;
}

juce::String expectationsText (const std::vector<Expected>& list, int& met)
{
    juce::StringArray parts;
    for (const auto& e : list)
    {
        parts.add (e.word + (! e.scored ? " unscored" : (e.met ? " yes" : " NO")) + " (" + e.got + ")");
        met += e.scored && e.met ? 1 : 0;
    }
    return parts.joinIntoString (", ");
}

int askBatch (const juce::StringArray& args)
{
    if (args.size() < 3)
    {
        std::cout << "usage: CnoidalTool ask-batch <descriptions file> <out folder> [--server <url>]" << std::endl;
        return 2;
    }
    const juce::File list = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    if (! list.existsAsFile())
    {
        std::cout << "No file called " << args[1] << std::endl;
        return 2;
    }

    juce::StringArray studioArgs (args);
    studioArgs.add ("--out");
    studioArgs.add (args[2]);
    Studio studio (studioArgs);
    if (! modelIsReady (studio) || ! readReference (studio))
        return 1;

    juce::String table = "number,kind,request,started from,name,category,seconds,model seconds,calls,repairs,tokens read,tokens reused,tokens written,"
                         "changes,could not use,problems left,loud dB,peak dB,speaks ms,tail s,centre Hz,centre Hz before,speaks ms before,tail s before,sent back for,"
                         "held dB,aim,misses its aim,expected\n";
    juce::String page = "<!doctype html><html><head><meta charset=\"utf-8\"><title>Cnoidal text to sound</title><style>"
                        "body{font:15px/1.45 -apple-system,sans-serif;max-width:980px;margin:32px auto;padding:0 20px;color:#111}"
                        "section{border-top:1px solid #ccc;padding:14px 0}h2{font-size:17px;margin:0 0 4px}"
                        ".follow{margin-left:36px}.small{color:#555;font-size:13px}.bad{color:#b00020}audio{width:100%;margin:8px 0}"
                        "</style></head><body><h1>Cnoidal text to sound</h1><p class=\"small\">Model: " + htmlText (studio.client.name()) + "</p>\n";

    int number = 0, failed = 0, withProblems = 0, fresh = 0, followUps = 0, expected = 0, met = 0;
    double freshSeconds = 0.0, followSeconds = 0.0;
    juce::String replies;

    for (const auto& raw : juce::StringArray::fromLines (list.loadFileAsString()))
    {
        juce::String line = raw.trim();
        if (line.isEmpty() || line.startsWith ("#"))
            continue;
        const bool follow = line.startsWith (">") && studio.designer.hasSound();
        if (line.startsWith (">")) line = line.substring (1).trim();
        if (! follow) studio.designer.startNew();
        const juce::String expecting = line.fromFirstOccurrenceOf ("|", false, false).trim();
        line = line.upToFirstOccurrenceOf ("|", false, false).trim();

        ++number;
        const assist::Heard before = studio.designer.heard();
        std::cout << std::endl << "[" << number << "] " << (follow ? "  then: " : "") << line << std::endl;
        ProgressDots dots;
        const assist::Turn turn = studio.designer.ask (line, std::ref (dots));
        dots.end();

        if (! turn.ok)
        {
            ++failed;
            std::cout << "Failed: " << turn.error << std::endl;
            table << number << "," << (follow ? "follow-up" : "new") << "," << line.quoted() << ",,,,,,,,,,,,,FAILED: " << turn.error.quoted() << "\n";
            page << "<section" << (follow ? " class=\"follow\"" : "") << "><h2>" << number << ". " << htmlText (line) << "</h2><p class=\"bad\">Failed: " << htmlText (turn.error) << "</p></section>\n";
            continue;
        }

        const assist::Sound& sound = studio.designer.sound();
        printTurn (turn, sound);
        juce::File audio;
        studio.write (sound, audio);
        replies << "[" << number << "] " << line << "\n" << turn.replies.joinIntoString ("\n") << "\n\n";

        int metHere = 0;
        const auto scored = scoreExpectations (expecting, before, turn.heard, sound);
        const juce::String scoreText = expectationsText (scored, metHere);
        expected += scoredCount (scored);
        met += metHere;
        if (! scored.empty())
            std::cout << "Expected: " << scoreText << std::endl;

        if (follow) { ++followUps; followSeconds += turn.seconds; } else { ++fresh; freshSeconds += turn.seconds; }
        if (! turn.problems.isEmpty()) ++withProblems;

        table << number << "," << (follow ? "follow-up" : "new") << "," << line.quoted() << "," << turn.startedFrom.quoted() << "," << sound.patch.name.quoted() << ","
              << sound.patch.category << "," << juce::String (turn.seconds, 1) << "," << juce::String (turn.modelSeconds, 1) << "," << turn.calls << "," << turn.repairs << ","
              << turn.promptTokens << "," << turn.cachedTokens << "," << turn.replyTokens << "," << turn.report.changes.size() << "," << turn.report.dropped.size() << ","
              << turn.problems.joinIntoString ("; ").quoted() << "," << juce::String (turn.heard.loudDb, 1) << "," << juce::String (turn.heard.peakDb, 1) << ","
              << juce::String (juce::roundToInt (turn.heard.speakMs)) << "," << juce::String (turn.heard.tailSeconds, 1) << "," << juce::String (juce::roundToInt (turn.heard.centreHz)) << ","
              << (follow ? juce::String (juce::roundToInt (before.centreHz)) : juce::String()) << "," << (follow ? juce::String (juce::roundToInt (before.speakMs)) : juce::String()) << ","
              << (follow ? juce::String (before.tailSeconds, 1) : juce::String()) << "," << turn.repaired.joinIntoString ("; ").quoted() << ","
              << juce::String (juce::roundToInt (turn.heard.heldDb)) << ","
              << (turn.aim.given ? ("attack " + juce::String (juce::roundToInt (turn.aim.attackMs)) + " held " + juce::String (juce::roundToInt (turn.aim.heldDb))
                                    + " tail " + juce::String (turn.aim.tailSeconds, 2) + " " + assist::brightnessSteps()[juce::jlimit (0, 4, turn.aim.brighter + 2)]).quoted() : juce::String())
              << "," << turn.missed.joinIntoString ("; ").quoted() << "," << scoreText.quoted() << "\n";

        page << "<section" << (follow ? " class=\"follow\"" : "") << "><h2>" << number << ". " << htmlText (line) << "</h2>"
             << "<div><b>" << htmlText (sound.patch.name) << "</b> (" << htmlText (sound.patch.category) << ")"
             << (turn.startedFrom.isNotEmpty() ? ", started from " + htmlText (turn.startedFrom) : juce::String()) << "</div>"
             << "<audio controls preload=\"none\" src=\"" << juce::URL::addEscapeChars (audio.getFileName(), false) << "\"></audio>"
             << "<div>" << htmlText (turn.report.plan) << "</div>"
             << "<div class=\"small\">" << htmlText (sound.patch.notes) << "</div>"
             << "<div class=\"small\">" << turn.report.changes.size() << " changes, " << juce::String (juce::roundToInt (turn.seconds)) << " s"
             << (turn.repairs > 0 ? ", repaired " + juce::String (turn.repairs) + " time(s)" : juce::String()) << ". Measured: " << htmlText (turn.heard.asText()) << "</div>";
        if (follow)
            page << "<div class=\"small\">Before this change: energy centre " << juce::String (juce::roundToInt (before.centreHz)) << " Hz, speaks in " << juce::String (juce::roundToInt (before.speakMs))
                 << " ms, rings " << juce::String (before.tailSeconds, 1) << " s.</div>";
        if (! turn.repaired.isEmpty())
            page << "<div class=\"small\">Sent back for: " << htmlText (turn.repaired.joinIntoString ("; ")) << "</div>";
        if (! turn.missed.isEmpty())
            page << "<div class=\"bad\">Misses its own aim: it " << htmlText (turn.missed.joinIntoString ("; it ")) << "</div>";
        if (! scored.empty())
            page << "<div class=\"small\">Expected of this request: " << htmlText (scoreText) << "</div>";
        if (! turn.problems.isEmpty())
            page << "<div class=\"bad\">Still wrong: " << htmlText (turn.problems.joinIntoString ("; ")) << "</div>";
        if (! turn.report.dropped.isEmpty())
            page << "<div class=\"small\">Could not use: " << htmlText (turn.report.dropped.joinIntoString ("; ")) << "</div>";
        page << "</section>\n";
    }

    page << "</body></html>\n";
    studio.folder.createDirectory();
    studio.folder.getChildFile ("results.csv").replaceWithText (table);
    studio.folder.getChildFile ("index.html").replaceWithText (page);
    studio.folder.getChildFile ("replies.txt").replaceWithText (replies);

    std::cout << std::endl << number << " requests: " << failed << " failed, " << withProblems << " finished with problems left." << std::endl;
    if (expected > 0)
        std::cout << "Expectations met: " << met << " of " << expected << "." << std::endl;
    if (fresh > 0)     std::cout << "New sounds: " << juce::String (freshSeconds / fresh, 1) << " s each on average (" << fresh << ")." << std::endl;
    if (followUps > 0) std::cout << "Follow-ups: " << juce::String (followSeconds / followUps, 1) << " s each on average (" << followUps << ")." << std::endl;
    std::cout << "Results in " << studio.folder.getFullPathName() << " (index.html to listen, results.csv for the numbers)." << std::endl;
    return failed == 0 ? 0 : 1;
}

// CnoidalTool ask-score <descriptions file> <folder of an earlier ask-batch>
// Plays the sounds an earlier batch wrote and holds them to the expectations in the descriptions
// file, with the measurements as they are now: for scoring a batch that was run before the
// expectations, or the measurements, were what they are. Needs no model. Like ask-batch, it fails
// (exit status 1) when a request has no sound to play, or the file holds no request; expectations
// that are not met are the score, and do not fail it.
int askScore (const juce::StringArray& args)
{
    if (args.size() < 3)
    {
        std::cout << "usage: CnoidalTool ask-score <descriptions file> <folder of an earlier ask-batch>" << std::endl;
        return 2;
    }
    const juce::File list = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
    if (! list.existsAsFile() || ! folder.isDirectory())
    {
        std::cout << "Needs a descriptions file and the folder a batch wrote." << std::endl;
        return 2;
    }

    Host host;
    assist::Heard last;
    int number = 0, expected = 0, met = 0, missing = 0;
    for (const auto& raw : juce::StringArray::fromLines (list.loadFileAsString()))
    {
        juce::String line = raw.trim();
        if (line.isEmpty() || line.startsWith ("#"))
            continue;
        const bool follow = line.startsWith (">");
        if (follow) line = line.substring (1).trim();
        const juce::String expecting = line.fromFirstOccurrenceOf ("|", false, false).trim();
        line = line.upToFirstOccurrenceOf ("|", false, false).trim();
        ++number;

        const auto files = folder.findChildFiles (juce::File::findFiles, false, juce::String (number).paddedLeft ('0', 2) + " *" + PresetManager::fileExtension());
        assist::Sound sound;
        juce::String error;
        if (files.isEmpty() || ! assist::Sound::fromVar (juce::JSON::parse (files[0]), sound, error))
        {
            std::cout << "[" << number << "] " << line << ": no sound was written for it" << std::endl;
            last = {};
            ++missing;
            continue;
        }

        const assist::Heard before = follow ? last : assist::Heard();
        const assist::Heard heard = hear (host, sound);
        last = heard;

        int metHere = 0;
        const auto scored = scoreExpectations (expecting, before, heard, sound);
        const juce::String text = expectationsText (scored, metHere);
        expected += scoredCount (scored);
        met += metHere;
        std::cout << "[" << number << "] " << (follow ? "  then: " : "") << line << "  ->  " << sound.patch.name << std::endl
                  << "     " << heard.asText() << std::endl;
        if (! scored.empty())
            std::cout << "     expected: " << text << std::endl;
    }
    std::cout << std::endl << "Expectations met: " << met << " of " << expected << "." << std::endl;
    if (number == 0)  std::cout << "The descriptions file holds no request." << std::endl;
    if (missing > 0)  std::cout << missing << " of " << number << " requests have no sound to play." << std::endl;
    return number > 0 && missing == 0 ? 0 : 1;
}

// CnoidalTool assist-show reference|grammar|system|describe "<preset>"
// Prints what the model is given, for reading and for checking the grammar with other tools.
// The ASK page's own path against the real model, with no window: START, a new sound, a change to
// it, the model going to sleep and waking for one more change, STOP. The model holds its memory
// for as long as this runs. Refuses to begin if a model is already running, so that it never
// stops one it did not start.
//   CnoidalTool assist-live ["request"] ["change"] ["change after the sleep"]
int assistLive (const juce::StringArray& args)
{
    using State = assist::ModelServer::State;
    using Mode = assist::Session::Mode;

    Host host;
    auto& session = host.proc.assistSession();
    session.watchModel (true);

    const double began = juce::Time::getMillisecondCounterHiRes();
    const auto clock = [began] { return juce::String ((juce::Time::getMillisecondCounterHiRes() - began) / 1000.0, 1).paddedLeft (' ', 7) + " s  "; };
    const auto stateName = [] (State state) -> juce::String
    {
        switch (state)
        {
            case State::notInstalled:   return "not installed";
            case State::noModel:        return "no model file";
            case State::stopped:        return "stopped";
            case State::loading:        return "loading";
            case State::ready:          return "ready";
            case State::asleep:         return "asleep";
            case State::failed:         return "failed";
            case State::stranger:       return "not started by Cnoidal";
        }
        return {};
    };
    // what the model's program has in memory (the model itself is a file kept in memory, which
    // Activity Monitor does not count as the program's), and how much of the computer's is free
    const auto memoryOf = [] (int pid) -> juce::String
    {
        const auto output = [] (const juce::StringArray& command)
        {
            juce::ChildProcess process;
            return process.start (command) ? process.readAllProcessOutput().trim() : juce::String();
        };
        const double resident = output ({ "/bin/ps", "-o", "rss=", "-p", juce::String (pid) }).getDoubleValue() / (1024.0 * 1024.0);
        const juce::String free = output ({ "/usr/bin/memory_pressure" }).fromLastOccurrenceOf ("free percentage:", false, false).trim();
        return juce::String (resident, 1) + " GB resident, " + (free.isNotEmpty() ? free : juce::String ("?")) + " of the computer's memory free";
    };

    // waits, printing every change of the model's state and of the request's stage
    juce::String lastLine;
    const auto waitFor = [&] (const std::function<bool (const assist::Session::View&)>& done, int timeoutSeconds)
    {
        for (int waited = 0; waited < timeoutSeconds * 1000; waited += 50)
        {
            pump (50);
            const auto view = session.view();
            juce::String line = "model " + (view.modelKnown ? stateName (view.model.state) : juce::String ("not looked at yet"));
            if (view.modelBusy)     line << ", being started or stopped";
            if (view.modelReading)  line << ", reading the reference";
            if (view.busy)          line << "   request: " << view.stage;
            if (view.playing.isNotEmpty()) line << ", playing " << view.playing;
            if (line != lastLine)
            {
                std::cout << clock() << line << std::endl;
                lastLine = line;
            }
            if (done (view))
                return true;
        }
        std::cout << clock() << "gave up waiting after " << timeoutSeconds << " s" << std::endl;
        return false;
    };

    int problems = 0;
    const auto expect = [&problems, &clock] (bool ok, const juce::String& what)
    {
        std::cout << clock() << (ok ? "ok       " : "PROBLEM  ") << what << std::endl;
        if (! ok)
            ++problems;
    };

    waitFor ([] (const auto& view) { return view.modelKnown; }, 15);
    auto view = session.view();
    if (view.model.state != State::stopped)
    {
        std::cout << "The model is " << stateName (view.model.state) << " (" << view.model.detail << "). This run starts and stops its own, so it begins from stopped." << std::endl;
        return 3;
    }
    std::cout << clock() << view.modelName << ", " << juce::String (view.modelGigabytes, 1) << " GB on disk" << std::endl;

    // ---- START ----
    const double startAt = juce::Time::getMillisecondCounterHiRes();
    session.startModel();
    waitFor ([] (const auto& v) { return ! v.modelBusy && v.model.state != State::loading; }, 600);
    view = session.view();
    const int pid = view.model.pid;
    expect (view.model.state == State::ready, "START: ready after " + juce::String ((juce::Time::getMillisecondCounterHiRes() - startAt) / 1000.0, 1)
                                                + " s (loading and reading the reference), process " + juce::String (pid)
                                                + ", lets go after " + juce::String (view.model.idleSeconds) + " s idle, memory " + memoryOf (pid));
    for (const auto& e : view.log)
        std::cout << "         log: " << e.text << std::endl;

    const auto request = [&] (const juce::String& text, Mode mode, const juce::String& label)
    {
        const size_t before = session.view().log.size();
        const double t = juce::Time::getMillisecondCounterHiRes();
        const bool taken = session.ask (text, mode, soundIn (host.proc));
        waitFor ([&session] (const auto&) { return session.isIdle(); }, 900);
        const auto v = session.view();
        const double seconds = (juce::Time::getMillisecondCounterHiRes() - t) / 1000.0;

        bool replied = false;
        for (size_t i = before; i < v.log.size(); ++i)
        {
            const auto& e = v.log[i];
            if (e.kind == assist::Session::Entry::Kind::request)
                std::cout << "         > " << e.text << std::endl;
            else if (e.kind == assist::Session::Entry::Kind::reply)
            {
                replied = true;
                std::cout << "         " << (e.startedFrom.isNotEmpty() ? "Began from " + e.startedFrom + ". " : juce::String()) << e.text << std::endl
                          << "         " << e.soundName << ", " << e.changes << " changes, " << e.repairs << " repair(s), " << juce::String (e.seconds, 1) << " s" << std::endl;
                for (const auto& problem : e.problems)
                    std::cout << "         still wrong: " << problem << std::endl;
            }
            else
                std::cout << "         (" << e.text << ")" << std::endl;
        }
        if (replied)
        {
            for (const auto& change : v.changes)
                std::cout << "           " << change.asText() << std::endl;
            std::cout << "         heard: " << v.heard.asText().replace ("\n", "\n                ") << std::endl;
        }
        if (replied && mode == Mode::newSound)
        {
            // what the sound search added: 3 MORE as offered, and the word match's own first four beside it
            juce::StringArray more, byWords;
            for (const auto& c : v.candidates) more.add (c.name);
            assist::ScriptedClient nobody;
            const assist::SoundDesigner words (nobody, factoryCatalog (host.proc), {});
            for (const auto* e : words.shortlist (text)) if (byWords.size() < 4) byWords.add (e->name);
            std::cout << "         sound search: " << (v.searchesBySound() ? "running, port " + juce::String (v.search.port) : "not running (words only)") << std::endl
                      << "         began from + 3 MORE: " << more.joinIntoString (", ") << std::endl
                      << "         words alone, first four: " << byWords.joinIntoString (", ") << std::endl;
        }
        const assist::Sound now = soundIn (host.proc);
        expect (taken && replied && now.patch.name == v.heardName && host.proc.undoName().startsWith ("Ask: "),
                label + ": answered in " + juce::String (seconds, 1) + " s; the synth holds \"" + now.patch.name + "\" (" + now.patch.category
                    + "), undo step \"" + host.proc.undoName() + "\"");
        return replied;
    };

    if (view.model.state == State::ready)
    {
        request (args.size() > 1 && ! args[1].startsWith ("--") ? args[1] : juce::String ("warm pad that opens slowly"), Mode::newSound, "new sound");
        request (args.size() > 2 && ! args[2].startsWith ("--") ? args[2] : juce::String ("brighter, and a longer tail"), Mode::changeSound, "change");

        // --more "<request>|<request>...": further new sounds on the same server
        for (const auto& more : juce::StringArray::fromTokens (option (args, "--more"), "|", ""))
            if (more.trim().isNotEmpty())
                request (more.trim(), Mode::newSound, "new sound");

        // ---- sleep and wake ----
        const int idle = session.view().model.idleSeconds;
        if (idle > 0 && idle <= 120)
        {
            const bool slept = waitFor ([] (const auto& v) { return v.model.state == State::asleep; }, idle + 45);
            pump (3000);
            expect (slept, "the model went to sleep by itself after about " + juce::String (idle) + " s idle; memory now " + memoryOf (pid));
            request (args.size() > 3 && ! args[3].startsWith ("--") ? args[3] : juce::String ("a little more movement"), Mode::changeSound, "change after the sleep");
            expect (session.view().model.state == State::ready, "the model shows as ready again after the request; memory " + memoryOf (pid));
        }
        else
            std::cout << clock() << "(sleep not tried: the idle time is " << idle << " s; set CNOIDAL_AI_IDLE_SECONDS to 120 or less)" << std::endl;
    }

    // ---- STOP ----
    session.stopModel();
    waitFor ([] (const auto& v) { return ! v.modelBusy; }, 60);
    pump (3000);
    view = session.view();
   #if JUCE_WINDOWS
    const bool gone = true;
   #else
    const bool gone = pid <= 0 || ::kill (pid, 0) != 0;
   #endif
    expect (view.model.state == State::stopped && gone, "STOP: the model is " + stateName (view.model.state) + " and process " + juce::String (pid) + (gone ? " is gone" : " is STILL THERE"));

    session.watchModel (false);
    std::cout << problems << " problem(s)" << std::endl;
    return problems == 0 ? 0 : 1;
}

int assistShow (const juce::StringArray& args)
{
    const juce::String what = args[1];
    if (what == "reference") { std::cout << assist::referenceText() << std::endl; return 0; }
    if (what == "grammar")   { std::cout << assist::replyGrammar() << std::flush; return 0; }

    Host host;
    if (what == "system")
    {
        assist::ScriptedClient nobody;
        std::cout << assist::SoundDesigner (nobody, factoryCatalog (host.proc), {}).systemText() << std::endl;
        return 0;
    }
    if (what == "describe" || what == "reply")
    {
        const int index = host.proc.presets.indexOf (args[2], {});
        juce::String error;
        assist::Sound sound;
        if (index < 0 || ! assist::Sound::fromVar (host.proc.presets.load (host.proc.presets.presets().getReference (index), error), sound, error))
        {
            std::cout << "No preset called " << args[2] << std::endl;
            return 1;
        }
        if (what == "describe") std::cout << assist::describe (sound) << std::flush;
        else                    std::cout << juce::JSON::toString (assist::differenceAsReply (assist::Sound(), sound), true) << std::endl;
        return 0;
    }
    std::cout << "usage: CnoidalTool assist-show reference|grammar|system|describe \"<preset>\"|reply \"<preset>\"" << std::endl;
    return 2;
}

// ---- a reader for the small part of GBNF that the setting names are written in -----------------
// Quoted text, groups, choices and rule names: enough for the test to ask the grammar itself
// which settings it admits, instead of trusting the code that wrote it.
struct GrammarExpr
{
    enum class Kind { Text, Rule, Seq, Alt };
    Kind kind = Kind::Seq;
    juce::String text;                                                   // Text: the characters. Rule: the rule's name
    std::vector<GrammarExpr> parts;
};

struct GrammarReader
{
    explicit GrammarReader (const juce::String& source) : src (source) {}

    juce::juce_wchar peek()
    {
        while (pos < src.length() && src[pos] == ' ') ++pos;
        return pos < src.length() ? src[pos] : 0;
    }

    GrammarExpr alt()
    {
        GrammarExpr a;
        a.kind = GrammarExpr::Kind::Alt;
        a.parts.push_back (seq());
        while (peek() == '|') { ++pos; a.parts.push_back (seq()); }
        return a.parts.size() == 1 ? a.parts.front() : a;
    }

    GrammarExpr seq()
    {
        GrammarExpr s;
        for (;;)
        {
            const auto c = peek();
            if (c == 0 || c == '|' || c == ')') break;
            GrammarExpr item;
            if (c == '"')
            {
                item.kind = GrammarExpr::Kind::Text;
                for (++pos; pos < src.length() && src[pos] != '"'; ++pos)
                {
                    if (src[pos] == '\\') ++pos;
                    item.text << juce::String::charToString (src[pos]);
                }
                ++pos;
            }
            else if (c == '(')
            {
                ++pos;
                item = alt();
                if (peek() == ')') ++pos;
            }
            else
            {
                item.kind = GrammarExpr::Kind::Rule;
                while (pos < src.length() && (juce::CharacterFunctions::isLetterOrDigit (src[pos]) || src[pos] == '-'))
                    item.text << juce::String::charToString (src[pos++]);
                if (item.text.isEmpty()) { ++pos; continue; }             // something this reader does not know: skip it
            }
            s.parts.push_back (item);
        }
        return s;
    }

    const juce::String& src;
    int pos = 0;
};

// Whether `input` from `at` reads as `e`; what follows is handed to `rest`. A rule name stands
// for a value: the input spells it as <name> (ws reads as nothing).
bool reads (const GrammarExpr& e, const juce::String& input, int at, const std::function<bool (int)>& rest);

bool readsFrom (const GrammarExpr& e, size_t part, const juce::String& input, int at, const std::function<bool (int)>& rest)
{
    if (part == e.parts.size())
        return rest (at);
    return reads (e.parts[part], input, at, [&] (int next) { return readsFrom (e, part + 1, input, next, rest); });
}

bool reads (const GrammarExpr& e, const juce::String& input, int at, const std::function<bool (int)>& rest)
{
    switch (e.kind)
    {
        case GrammarExpr::Kind::Text:
            return input.substring (at, at + e.text.length()) == e.text && rest (at + e.text.length());
        case GrammarExpr::Kind::Rule:
        {
            if (e.text == "ws") return rest (at);
            const juce::String mark = "<" + e.text + ">";
            return input.substring (at, at + mark.length()) == mark && rest (at + mark.length());
        }
        case GrammarExpr::Kind::Alt:
            for (const auto& p : e.parts)
                if (reads (p, input, at, rest)) return true;
            return false;
        case GrammarExpr::Kind::Seq:
            break;
    }
    return readsFrom (e, 0, input, at, rest);
}

juce::String grammarRule (const juce::String& grammar, const juce::String& name)
{
    for (const auto& line : juce::StringArray::fromLines (grammar))
        if (line.startsWith (name + " ::= "))
            return line.fromFirstOccurrenceOf (" ::= ", false, false);
    return {};
}

// CnoidalTool assist-check
// The text-to-sound code checked without a model: what the grammar admits, that a reply can
// express every factory sound, and a whole conversation run on prepared replies.
int assistCheck (const juce::StringArray& args)
{
    const bool verbose = args.contains ("--verbose");
    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
        else if (verbose)
        {
            std::cout << "ok   " << what << std::endl;
        }
    };

    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };

    Host host;
    const auto catalog = factoryCatalog (host.proc);
    expect (catalog.size() > 100, "the factory sounds load as starting points");

    // The commands that ask the model find its real server; the rest get a record folder of their own.
    // (`ask-bench run` was given one, and looked for the model on a port nothing listens on.)
    expect (asksModel ({ "ask", "a warm pad" }) && asksModel ({ "chat" }) && asksModel ({ "ask-batch", "list.txt", "out" })
             && asksModel ({ "assist-live" }) && asksModel ({ "ask-bench", "run", "out", "--seeds", "1,2" }),
            "the commands that ask the model use its real server, ask-bench run among them");
    expect (! asksModel ({ "ask-bench", "report", "a", "b" }) && ! asksModel ({ "ask-bench", "check" }) && ! asksModel ({ "ask-bench" })
             && ! asksModel ({ "snapshot", "out.png" }) && ! asksModel ({ "assist-check" }) && ! asksModel ({ "assist-server" }),
            "the other commands, and the rest of ask-bench, get a record folder of their own");

    // Every test is held to the rule for the user folder. `assist-server --hold-lease`, that test's
    // other program, is let off; the argument lets no other test off (it used to, all six).
    expect (heldToTestFolderRule ({ "processor" }) && heldToTestFolderRule ({ "assist-check" }) && heldToTestFolderRule ({ "assist-server" })
             && heldToTestFolderRule ({ "user", "--hold-lease" }) && heldToTestFolderRule ({ "edits", "--hold-lease" }) && heldToTestFolderRule ({ "ui", "--hold-lease" })
             && heldToTestFolderRule ({ "processor", "--hold-lease", "--only", "sample-names-kept" }) && heldToTestFolderRule ({ "assist-check", "--hold-lease" })
             && ! heldToTestFolderRule ({ "assist-server", "--hold-lease", "lease", "marker" }) && ! heldToTestFolderRule ({ "snapshot", "out.png" }),
            "every test is held to the rule for the user folder, with --hold-lease or without; only assist-server's lease holder is let off");

    // ---- loudness(): the K-weighting of ITU-R BS.1770, the loudest 400 ms, short and broken input
    {
        const auto tone = [] (double hz, double seconds, float left, float right)
        {
            const auto n = (size_t) (seconds * 48000.0);
            std::vector<float> l (n), r (n);
            for (size_t i = 0; i < n; ++i)
            {
                const float s = (float) std::sin (2.0 * juce::MathConstants<double>::pi * hz * (double) i / 48000.0);
                l[i] = left * s; r[i] = right * s;
            }
            return std::make_pair (l, r);
        };
        const auto db = [] (float gain) { return 20.0 * std::log10 (std::max (gain, 1.0e-12f)); };
        // a sine of 0.5 on both sides reads 20 log 0.5 - 3.01 dB plus the weighting at its pitch
        // (from the standard's own coefficients at 48 kHz: -5.567 dB at 40 Hz, +0.691 at 997, +3.968 at 4 kHz)
        for (const auto [hz, weight] : { std::pair { 40.0, -5.567 }, std::pair { 997.0, 0.691 }, std::pair { 4000.0, 3.968 } })
        {
            const auto [l, r] = tone (hz, 2.0, 0.5f, 0.5f);
            const double got = db (assist::loudness (l, r)), want = -6.0206 - 3.0103 + weight;
            expect (std::abs (got - want) < 0.1, "loudness() weighs a tone of " + juce::String (hz) + " Hz as BS.1770 does (" + juce::String (got, 2) + " dB, not " + juce::String (want, 2) + ")");
        }
        const auto [ml, mr] = tone (997.0, 2.0, 0.5f, 0.0f);
        expect (std::abs (db (assist::loudness (ml, mr)) - (-6.0206 - 3.0103 + 0.691 - 3.0103)) < 0.1, "loudness() counts a sound on one side 3 dB under the same on both");
        expect (assist::loudness (std::vector<float> (48000, 0.0f), std::vector<float> (48000, 0.0f)) == 0.0f
                    && assist::loudness ({}, {}) == 0.0f, "loudness() of silence, or of nothing, is 0");
        const auto [sl, sr] = tone (997.0, 0.2, 0.5f, 0.5f);
        expect (std::abs (db (assist::loudness (sl, sr)) - (-6.0206 - 3.0103 + 0.691 - 3.0103)) < 0.2,
                "loudness() of a sound shorter than 400 ms is its energy over 400 ms (half its length: 3 dB under the same held)");
        auto [nl, nr] = tone (997.0, 2.0, 0.5f, 0.5f);
        nl[30000] = std::numeric_limits<float>::quiet_NaN();
        nr[30001] = std::numeric_limits<float>::infinity();
        expect (std::isfinite (assist::loudness (nl, nr)) && std::abs (db (assist::loudness (nl, nr)) - (-6.0206 - 3.0103 + 0.691)) < 0.1,
                "loudness() reads past a sample that is not a number");
    }

    const auto& table = cno::paramTable();
    // not offered: the level and the player's setup, the macro positions, and the step sequencers (not taught yet)
    static const juce::StringArray hidden = []
    {
        juce::StringArray h { "master_volume", "master_tune", "limiter_on", "oversample", "mpe_on", "mpe_bend",
                              "macro1", "macro2", "macro3", "macro4", "macro5", "macro6", "macro7", "macro8" };
        for (const auto& p : cno::paramTable())
            if (juce::String (p.id).startsWith ("seq")) h.add (p.id);
        return h;
    }();

    // ---- the grammar admits every setting the model is offered, with a value of the right kind, and nothing else
    {
        const juce::String grammar = assist::replyGrammar();
        const juce::String settingRule = grammarRule (grammar, "setting"), routeRule = grammarRule (grammar, "route");
        expect (settingRule.isNotEmpty() && routeRule.isNotEmpty() && grammarRule (grammar, "root").isNotEmpty(), "the grammar has its main rules");

        GrammarReader reader (settingRule);
        const GrammarExpr setting = reader.alt();
        const auto admits = [&setting] (const juce::String& text)
        {
            return reads (setting, text, 0, [&text] (int end) { return end == text.length(); });
        };

        int offered = 0, missing = 0, wrongKind = 0, badChoices = 0;
        for (const auto& p : table)
        {
            const juce::String id (p.id);
            if (hidden.contains (id))
            {
                expect (! admits ("\"" + id + "\":<num>") && ! admits ("\"" + id + "\":<bool>") && ! admits ("\"" + id + "\":<int>"), id + " is not offered to the model");
                continue;
            }
            ++offered;
            if (p.type != cno::PType::Choice)
            {
                const char* kind = p.type == cno::PType::Bool ? "bool" : (p.type == cno::PType::Int ? "int" : "num");
                if (! admits ("\"" + id + "\":<" + kind + ">")) ++missing;
                for (const char* other : { "bool", "int", "num" })
                    if (juce::String (other) != kind && admits ("\"" + id + "\":<" + other + ">")) ++wrongKind;
                continue;
            }
            juce::String rule;
            for (int n = 0; n < 40 && rule.isEmpty(); ++n)
                if (admits ("\"" + id + "\":<ch" + juce::String (n) + ">")) rule = grammarRule (grammar, "ch" + juce::String (n));
            if (rule.isEmpty()) { ++missing; continue; }
            int listed = 0;
            for (const auto& c : p.choices)
                if (rule.contains ("\"\\\"" + juce::String (c) + "\\\"\"")) ++listed;
            if (listed != (int) p.choices.size() || juce::StringArray::fromTokens (rule, "|", "\"").size() != (int) p.choices.size()) ++badChoices;
        }
        expect (offered == cno::kNumParams - hidden.size(), "every setting but the hidden ones is offered");
        expect (missing == 0, "the grammar admits every offered setting (" + juce::String (missing) + " missing)");
        expect (wrongKind == 0, "and only with a value of its own kind");
        expect (badChoices == 0, "and a choice only with its own names");
        expect (! admits ("\"flt3_cutoff\":<num>") && ! admits ("\"flt1_cutof\":<num>") && ! admits ("\"flt1_cutoffs\":<num>") && ! admits ("\"\":<num>"),
                "a setting that does not exist is not admitted");

        // modulation destinations: exactly the settings that can be modulated, each with its depth
        // in the unit it is spaced in: octaves for a frequency on an exponential scale, semitones or
        // cents for a pitch, and a fraction of the range for everything else
        const juce::String dstPart = grammarRule (grammar, "dst");
        GrammarReader dstReader (dstPart);
        const GrammarExpr destination = dstReader.alt();
        int wrongDestinations = 0, wrongDepths = 0;
        std::set<juce::String> depthsUsed;
        for (const auto& p : table)
        {
            const bool isFloat = p.type == cno::PType::Float;
            const char* depth = "amtnum";
            if (isFloat && p.map == cno::PMap::Exp && p.unit == cno::PUnit::Hz)               depth = "amtoct";
            else if (isFloat && p.map == cno::PMap::Linear && p.unit == cno::PUnit::Semis)    depth = "amtst";
            else if (isFloat && p.map == cno::PMap::Linear && p.unit == cno::PUnit::Cents)    depth = "amtcents";
            bool admittedAtAll = false;
            for (const char* rule : { "amtnum", "amtoct", "amtst", "amtcents" })
            {
                const juce::String text = juce::String (p.id) + "\"<" + rule + ">";
                if (! reads (destination, text, 0, [&text] (int end) { return end == text.length(); })) continue;
                admittedAtAll = true;
                depthsUsed.insert (rule);
                if (juce::String (rule) != depth) ++wrongDepths;
            }
            if (admittedAtAll != (p.isModulatable() && ! hidden.contains (juce::String (p.id)))) ++wrongDestinations;
        }
        expect (dstPart.isNotEmpty() && wrongDestinations == 0, "a route may go to exactly the settings that can be modulated");
        expect (wrongDepths == 0 && depthsUsed.size() == 4, "each with its depth in its own unit (" + juce::String (wrongDepths) + " not, "
                                                                 + juce::String ((int) depthsUsed.size()) + " of the 4 units in use)");
        expect (routeRule.contains (" dst ") && grammarRule (grammar, "amtnum").endsWith (" num")
                    && grammarRule (grammar, "amtoct").contains ("\"\\\"\" num \" oct\\\"\"")
                    && grammarRule (grammar, "amtst").contains ("\"\\\"\" num \" \" (\"st\" | \"oct\") \"\\\"\"")
                    && grammarRule (grammar, "amtcents").contains ("\"\\\"\" num \" cents\\\"\""),
                "a depth is a fraction, or text: \"2 oct\", \"0.3 st\" or \"-2 oct\", \"10 cents\"");
    }

    // ---- the reference mentions every offered setting, and the hidden ones not as settings
    {
        const juce::String reference = assist::referenceText();
        int unmentioned = 0;
        for (const auto& p : table)
        {
            juce::String shown (p.id);
            for (const char* family : { "osc", "flt", "env", "lfo" })
                if (shown.startsWith (family) && shown.substring (4, 5) == "_")
                    shown = juce::String (family) + "?" + shown.substring (4);
            if (! hidden.contains (juce::String (p.id)) && ! reference.contains ("  " + shown + (p.isModulatable() ? " ~:" : ":"))) ++unmentioned;
        }
        expect (unmentioned == 0, "the reference lists every offered setting (" + juce::String (unmentioned) + " missing)");
        expect (! reference.contains ("  master_volume") && ! reference.contains ("  mpe_on"), "and leaves out the hidden ones");
        expect (reference.contains ("Analog Saw") && reference.contains ("Choir Aah") && reference.contains ("\"1/8 D\"") && reference.contains ("\"Ladder LP24\""),
                "with the wavetables, samples, note lengths and filter types by name");
    }

    // ---- a reply that names a setting the model is never offered (as one from a server that does
    //      not read the grammar can) does not set it: the level, the player's setup, the macro knobs
    {
        assist::Sound sound = catalog.front().sound;
        const assist::Sound before = sound;
        assist::ApplyReport report;
        juce::String error;
        const bool applied = assist::applyReply ("{\"set\": {\"master_tune\": -100, \"limiter_on\": false, \"oversample\": \"4x\", \"mpe_on\": true, "
                                                 "\"mpe_bend\": 96, \"macro1\": 1.0, \"seq1_steps\": 5, \"reverb_mix\": 0.31}}", sound, report, error);
        int kept = 0;
        for (const char* id : { "master_tune", "limiter_on", "oversample", "mpe_on", "mpe_bend", "macro1", "seq1_steps" })
            if (! juce::exactlyEqual (sound.values[cno::findParam (id)], before.values[cno::findParam (id)]))
                ++kept;
        expect (applied && kept == 0 && report.dropped.size() == 7 && std::abs (sound.values[cno::pid::ReverbMix] - 0.31f) < 1.0e-4f,
                "a reply that names settings the model is never offered leaves them as they were, says so, and takes the rest ("
                    + juce::String (kept) + " taken, " + juce::String (report.dropped.size()) + " dropped)");
    }

    // ---- more that only a server that does not hold replies to the grammar can send: a setting
    //      given a value of the wrong kind stays as it is, with a reason (it used to go to its
    //      default, listed as a change); so does a route whose depth is missing or is no number (it
    //      used to be removed without a word); macros 5 to 8 are not ASK's to name; a route cannot
    //      go via a source ASK is not offered; and a name is one line
    {
        const int cutoff = cno::filterParam (0, cno::FltP::Cutoff), drive = cno::filterParam (0, cno::FltP::Drive);
        assist::Sound start;
        assist::ApplyReport made;
        juce::String error;
        start.values[cno::filterParam (0, cno::FltP::On)] = 1.0f;
        start.values[cutoff] = 400.0f;
        start.values[cno::pid::ReverbMix] = 0.42f;
        assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"2 oct\"}], \"macros\": {\"1\": \"tone\"}}", start, made, error);
        const int route = start.patch.matrix.find (cno::ModSrc::Env2, cutoff);
        expect (route >= 0 && start.patch.macroName[0] == "TONE", "(the sound these checks start from has a route of two octaves and a named macro)");

        for (const char* value : { "\"bright\"", "null", "[1000]", "{\"x\":1}", "\"1e999\"", "\"nan\"", "\"\"", "1e999", "-1e999", "true" })
        {
            assist::Sound s = start;
            assist::ApplyReport report;
            const bool applied = assist::applyReply ("{\"set\": {\"flt1_cutoff\": " + juce::String (value) + ", \"reverb_mix\": " + juce::String (value) + ", \"flt1_drive\": 0.5}}",
                                                     s, report, error);
            expect (applied && near (s.values[cutoff], 400.0f, 0.01f) && near (s.values[cno::pid::ReverbMix], 0.42f, 1.0e-4f) && near (s.values[drive], 0.5f, 1.0e-4f)
                        && report.dropped.size() == 2 && report.dropped[0].contains ("flt1_cutoff") && report.dropped[1].contains ("reverb_mix") && report.changes.size() == 1,
                    "a cutoff and a mix given as " + juce::String (value) + " stay as they are, with a reason each, and the rest of the reply is taken (cutoff "
                        + juce::String (s.values[cutoff], 1) + " Hz, mix " + juce::String (s.values[cno::pid::ReverbMix], 2) + "; dropped: " + report.dropped.joinIntoString ("; ") + ")");
        }
        {
            // what the reply format allows, and the forms a preset is read in, still set the setting
            assist::Sound s = start;
            assist::ApplyReport report;
            assist::applyReply ("{\"set\": {\"flt1_cutoff\": \"2000 Hz\", \"reverb_mix\": 0.3, \"flt1_on\": false, \"flt1_type\": \"Ladder LP24\", \"reverb_on\": 1}}",
                                s, report, error);
            expect (near (s.values[cutoff], 2000.0f, 0.01f) && near (s.values[cno::pid::ReverbMix], 0.3f, 1.0e-4f) && s.values[cno::filterParam (0, cno::FltP::On)] < 0.5f
                        && s.values[cno::pid::ReverbOn] > 0.5f && report.dropped.isEmpty(),
                    "a number, a switch, a choice by its name, and the text of a number with its unit as a preset may hold it, are taken as before ("
                        + report.dropped.joinIntoString ("; ") + ")");
        }

        for (const char* amt : { "\"amt\": 1e999", "\"amt\": -1e999", "\"amt\": null", "\"amt\": [2]", "\"amt\": {\"a\":1}", "\"amt\": true", "\"bi\": true" })
        {
            assist::Sound s = start;
            assist::ApplyReport report;
            assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", " + juce::String (amt) + "}]}", s, report, error);
            const int i = s.patch.matrix.find (cno::ModSrc::Env2, cutoff);
            expect (route >= 0 && i >= 0 && juce::exactlyEqual (s.patch.matrix.c[i].amount, start.patch.matrix.c[route].amount) && report.dropped.size() == 1
                        && report.dropped[0].contains ("no depth Cnoidal can read"),
                    "a route given {" + juce::String (amt) + "} keeps the depth it had, with a reason (" + (i < 0 ? juce::String ("removed") : juce::String (s.patch.matrix.c[i].amount, 4))
                        + "; dropped: " + report.dropped.joinIntoString ("; ") + ")");
        }
        {
            assist::Sound s = start;
            assist::ApplyReport report;
            assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": 0}]}", s, report, error);
            expect (s.patch.matrix.find (cno::ModSrc::Env2, cutoff) < 0 && report.dropped.isEmpty(), "(amt 0 still removes a route)");
        }

        {
            assist::Sound s = start;
            assist::ApplyReport report;
            assist::applyReply ("{\"macros\": {\"5\": \"five\", \"8\": \"eight\", \"2\": \"two\"}, "
                                "\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.2, \"via\": \"macro7\"}, {\"src\": \"lfo2\", \"dst\": \"flt1_cutoff\", \"amt\": 0.2, \"via\": \"macro2\"}]}",
                                s, report, error);
            const int viaSeven = s.patch.matrix.find (cno::ModSrc::Lfo1, cutoff), viaTwo = s.patch.matrix.find (cno::ModSrc::Lfo2, cutoff);
            expect (s.patch.macroName[4] == "MACRO 5" && s.patch.macroName[7] == "MACRO 8" && s.patch.macroName[1] == "TWO"
                        && report.dropped.joinIntoString ("\n").contains ("no macro 5") && report.dropped.joinIntoString ("\n").contains ("no macro 8"),
                    "macros 5 to 8, which the model is not offered, keep their names, and the reply is told (" + s.patch.macroName[4] + ", " + s.patch.macroName[7]
                        + "; dropped: " + report.dropped.joinIntoString ("; ") + ")");
            expect (viaSeven >= 0 && s.patch.matrix.c[viaSeven].via == cno::ModSrc::None && viaTwo >= 0 && s.patch.matrix.c[viaTwo].via == cno::ModSrc::Macro2
                        && report.dropped.joinIntoString ("\n").contains ("via macro7"),
                    "a route cannot go via a source the model is not offered: it is added without one, and the reply is told (dropped: " + report.dropped.joinIntoString ("; ") + ")");
        }
        {
            assist::Sound s = start;
            assist::ApplyReport report;
            assist::applyReply ("{\"name\": \"Lib\\nrary\\tDrift\\r\\n\", \"category\": \"Pad\", \"notes\": \"n\"}", s, report, error);
            expect (s.patch.name == "Lib rary Drift", "a name is one line: a line break or a tab in it is a space (\"" + s.patch.name.replace ("\n", "\\n").replace ("\t", "\\t") + "\")");
        }
    }

    // ---- a route the model repeats with its depth rounded is not listed as a change; one it really changes is
    {
        const assist::Sound* warm = nullptr;
        for (const auto& entry : catalog)
            if (entry.name == "Warm Analog")
                warm = &entry.sound;
        expect (warm != nullptr, "Warm Analog is among the starting points");
        if (warm != nullptr)
        {
            // Warm Analog has lfo1 -> flt1_cutoff at 0.0401372 and env2 -> flt1_cutoff at 0.180617
            assist::Sound changed = *warm;
            assist::ApplyReport report;
            juce::String error;
            const bool applied = assist::applyReply ("{\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.04014, \"bi\": true}, "
                                                     "{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": 0.25}]}", changed, report, error);
            const auto list = assist::differences (*warm, changed);
            expect (applied && list.size() == 1 && list[0].kind == assist::Change::Kind::Route && list[0].source == cno::ModSrc::Env2
                        && list[0].before == "1.8 oct" && list[0].after == "2.491 oct",
                    "a repeated route with a rounded depth is not a change, a deeper one is, shown in octaves (" + juce::String ((int) list.size()) + " listed"
                        + (list.empty() ? juce::String() : ": " + list[0].before + " to " + list[0].after) + (error.isNotEmpty() ? ", " + error : juce::String()) + ")");

            // shown to the model in octaves, and repeated in those rounded octaves it keeps its depth exactly
            const juce::String shown = assist::describe (*warm);
            expect (shown.contains ("\"1.8 oct\"") && shown.contains ("\"0.4 oct\"") && ! shown.contains ("0.18062"),
                    "a route into a cutoff is shown to the model in octaves (" + shown.fromFirstOccurrenceOf ("\"mod\"", true, false).substring (0, 160) + ")");
            assist::Sound repeated = *warm;
            assist::ApplyReport again;
            expect (assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"1.8 oct\"}]}", repeated, again, error)
                        && assist::differences (*warm, repeated).empty() && again.dropped.isEmpty(),
                    "and a route repeated as it was shown keeps the depth it had");
        }
    }

    // ---- route depths in musical units: octaves into a frequency, semitones or octaves into a
    //      pitch, cents into a fine tuning, a fraction into everything else
    {
        assist::Sound sound;
        assist::ApplyReport report;
        juce::String error;
        const bool applied = assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"2 oct\"}, "
                                                 "{\"src\": \"lfo1\", \"dst\": \"oscA_coarse\", \"amt\": \"0.5 st\", \"bi\": true}, "
                                                 "{\"src\": \"env3\", \"dst\": \"oscA_fine\", \"amt\": \"-10 cents\"}, "
                                                 "{\"src\": \"env4\", \"dst\": \"oscB_coarse\", \"amt\": \"-2 oct\"}, "
                                                 "{\"src\": \"lfo2\", \"dst\": \"flt2_cutoff\", \"amt\": \"1200 cents\"}, "
                                                 "{\"src\": \"lfo3\", \"dst\": \"amp_level\", \"amt\": 0.25}]}", sound, report, error);
        const auto depthOf = [&sound] (const char* src, const char* dst)
        {
            const int i = sound.patch.matrix.find (cno::modSourceFromId (src), cno::findParam (dst));
            return i >= 0 ? sound.patch.matrix.c[i].amount : -9.0f;
        };
        const auto& cutoff = cno::paramInfo (cno::findParam ("flt1_cutoff"));
        const float opened = cutoff.toValue (cutoff.toNorm (400.0f) + depthOf ("env2", "flt1_cutoff"));
        expect (applied && report.dropped.isEmpty() && std::abs (opened - 1600.0f) < 1.0f,
                "\"2 oct\" into a cutoff takes 400 Hz to 1600 (" + juce::String (opened, 1) + " Hz" + (report.dropped.isEmpty() ? juce::String() : ", " + report.dropped.joinIntoString ("; ")) + ")");
        expect (near (depthOf ("lfo1", "oscA_coarse"), 0.5f / 96.0f, 1.0e-6f) && near (depthOf ("env3", "oscA_fine"), -10.0f / 200.0f, 1.0e-6f)
                    && near (depthOf ("env4", "oscB_coarse"), -24.0f / 96.0f, 1.0e-6f) && near (depthOf ("lfo2", "flt2_cutoff"), depthOf ("env2", "flt1_cutoff") / 2.0f, 1.0e-6f)
                    && near (depthOf ("lfo3", "amp_level"), 0.25f, 1.0e-6f),
                "semitones, octaves and cents into a pitch, cents into a cutoff, and a fraction elsewhere, are each the depth they say");

        assist::Sound other;
        assist::ApplyReport refused;
        assist::applyReply ("{\"mod\": [{\"src\": \"lfo1\", \"dst\": \"reverb_mix\", \"amt\": \"2 oct\"}, {\"src\": \"lfo1\", \"dst\": \"flt1_cutoff\", \"amt\": \"3 bananas\"}, "
                            "{\"src\": \"lfo2\", \"dst\": \"flt1_cutoff\", \"amt\": \"oct\"}, {\"src\": \"lfo3\", \"dst\": \"flt1_cutoff\", \"amt\": \"0 oct\"}]}", other, refused, error);
        expect (refused.dropped.size() == 3 && other.patch.matrix.count == 0,
                "a unit on a setting that takes a fraction, a unit nobody knows and a unit with no number are refused, and \"0 oct\" adds nothing ("
                    + refused.dropped.joinIntoString ("; ") + ")");
    }

    // ---- a route too shallow to show in hundredths of a semitone reads "0 st", and "0 st" removes it,
    //      as amt 0 removes any route; depth text that is not one number is refused, not read as 0 or
    //      as the number it starts with; and what changed is listed in the units the model writes
    {
        const int cutoff = cno::filterParam (0, cno::FltP::Cutoff), coarse = cno::oscParam (0, cno::OscP::Coarse);
        assist::Sound before;
        assist::ApplyReport report;
        juce::String error;
        assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"2 oct\"}]}", before, report, error);
        before.patch.matrix.add (cno::ModSrc::Lfo2, coarse, 0.00004f, true);              // 0.0038 st
        const int opens = before.patch.matrix.find (cno::ModSrc::Env2, cutoff);
        expect (opens >= 0 && assist::describe (before).contains ("\"0 st\""), "(a route of 0.0038 st is shown to the model as \"0 st\")");

        assist::Sound removed = before;
        assist::ApplyReport gone;
        assist::applyReply ("{\"mod\": [{\"src\": \"lfo2\", \"dst\": \"oscA_coarse\", \"amt\": \"0 st\"}]}", removed, gone, error);
        expect (removed.patch.matrix.count == 1 && removed.patch.matrix.find (cno::ModSrc::Lfo2, coarse) < 0,
                "a route shown as \"0 st\" is removed by \"0 st\" (" + juce::String (removed.patch.matrix.count) + " routes left)");

        for (const char* amt : { "--2 oct", "+-3 st", "1.2.3 oct", "2-3 oct" })
        {
            assist::Sound kept = before;
            assist::ApplyReport refused;
            assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"" + juce::String (amt) + "\"}]}", kept, refused, error);
            const int i = kept.patch.matrix.find (cno::ModSrc::Env2, cutoff);
            expect (opens >= 0 && i >= 0 && juce::exactlyEqual (kept.patch.matrix.c[i].amount, before.patch.matrix.c[opens].amount)
                        && refused.dropped.size() == 1 && refused.dropped[0].contains ("no depth Cnoidal can read"),
                    "the depth \"" + juce::String (amt) + "\" is refused with a reason, and the route keeps its own (" + refused.dropped.joinIntoString ("; ") + ")");
        }
        for (const char* amt : { "-.5 oct", "+2 oct", "2. oct" })
        {
            assist::Sound read = before;
            assist::ApplyReport taken;
            assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"" + juce::String (amt) + "\"}]}", read, taken, error);
            expect (taken.dropped.isEmpty() && read.patch.matrix.find (cno::ModSrc::Env2, cutoff) >= 0, "the depth \"" + juce::String (amt) + "\" is read");
        }

        assist::Sound changed = before;
        assist::ApplyReport moved;
        assist::applyReply ("{\"mod\": [{\"src\": \"env2\", \"dst\": \"flt1_cutoff\", \"amt\": \"3 oct\"}, {\"src\": \"lfo1\", \"dst\": \"oscA_coarse\", \"amt\": \"0.4 st\", \"bi\": true}, "
                            "{\"src\": \"env3\", \"dst\": \"oscA_fine\", \"amt\": \"-10 cents\"}, {\"src\": \"lfo3\", \"dst\": \"amp_level\", \"amt\": 0.25}]}", changed, moved, error);
        juce::StringArray shown;
        for (const auto& c : assist::differences (before, changed))
            if (c.kind == assist::Change::Kind::Route)
                shown.add (juce::String (cno::modSourceId (c.source)) + " " + (c.before.isEmpty() ? juce::String() : c.before + " to ") + c.after);
        expect (shown.joinIntoString (", ") == "env2 2 oct to 3 oct, lfo1 0.4 st, env3 -10 cents, lfo3 0.25"
                    && moved.changes.joinIntoString ("\n").contains ("route env2 -> flt1_cutoff: 3 oct"),
                "what changed lists a route's depth in octaves, semitones or cents, as the model writes it, and a fraction elsewhere ("
                    + shown.joinIntoString (", ") + ")");
    }

    // ---- a genre word with an accent is that word with the accent or without ("alté", "alte"), a
    //      name that only begins like one is not it ("Alt Bass"), and the name rules' word lists are
    //      built without a failed JUCE check: the four accented words were once read as Latin-1,
    //      which logged a failure each and made "alté" the word "alt"
    {
        struct FailedChecks final : juce::Logger
        {
            void logMessage (const juce::String& message) override
            {
                if (message.startsWith ("JUCE Assertion failure")) ++count;
                else std::cout << message << std::endl;
            }
            int count = 0;
        } failedChecks;
        juce::Logger* const usual = juce::Logger::getCurrentLogger();
        juce::Logger::setCurrentLogger (&failedChecks);

        for (const auto& [name, word] : std::initializer_list<std::pair<const char*, const char*>> {
                 { "Mandelao Bass", "mandelao" }, { "Mandel\xc3\xa3o Bass", "mandelao" }, { "MANDEL\xc3\x83O BASS", "mandelao" },
                 { "Alte Pad", "alte" }, { "Alt\xc3\xa9 Pad", "alte" }, { "Alte\xcc\x81 Pad", "alte" },
                 { "Musique Concrete Loop", "musique concrete" }, { "Musique Concr\xc3\xa8te Loop", "musique concrete" },
                 { "Rai Lead", "rai" }, { "Ra\xc3\xaf Lead", "rai" },
                 { "Alt Bass", "" }, { "Ra Pad", "" }, { "Sun Ra Drone", "" }, { "Mandel O Pad", "" }, { "Concrete Musique", "" } })
        {
            const juce::String found = cnoidal::genreWordIn (juce::String::fromUTF8 (name));
            expect (found == juce::String (word), "\"" + juce::String::fromUTF8 (name) + "\": the genre word found is \"" + found + "\", "
                                                      + (juce::String (word).isEmpty() ? juce::String ("where there is none") : "which should be \"" + juce::String (word) + "\""));
        }
        const bool others = cnoidal::deniedWordIn ("A plain pad.").isEmpty() && cnoidal::refusedNameWordIn ("Plain Pad").isEmpty();
        juce::Logger::setCurrentLogger (usual);
        expect (others && failedChecks.count == 0, "the name rules' word lists are built without a failed JUCE check (" + juce::String (failedChecks.count) + " failed)");
    }

    // ---- a name, category or notes that promise a real instrument, or use a maker's or a model's
    //      name, are sent back; one built on a factory sample of the instrument may say so
    {
        assist::Sound s;
        s.patch.name = "Grand Piano"; s.patch.category = "Keys"; s.patch.notes = "A warm piano for ballads.";
        expect (assist::nameProblems (s.patch, s.values).size() == 3, "a synth sound called a piano, filed under Keys and described as one is three problems");
        s.patch.name = "Trap 808 Kick"; s.patch.category = "Drums"; s.patch.notes = "A deep thump.";
        const auto drum = assist::nameProblems (s.patch, s.values);
        expect (drum.size() == 1 && drum[0].contains ("\"808\""), "a drum machine's name is one, before the instrument (" + drum.joinIntoString ("; ") + ")");
        s.patch.name = "Soft Horns";
        expect (assist::nameProblems (s.patch, s.values).size() == 1, "a plural counts as the instrument");
        s.patch.name = "Soft Hammer"; s.patch.category = "Pluck"; s.patch.notes = "Struck and warm, in any key.";
        expect (assist::nameProblems (s.patch, s.values).isEmpty(), "a name that says what the sound does, and a key that is not keys, are fine ("
                                                                        + assist::nameProblems (s.patch, s.values).joinIntoString ("; ") + ")");

        assist::Sound sampled = s;
        sampled.values[cno::oscParam (0, cno::OscP::On)] = 1.0f;
        sampled.values[cno::oscParam (0, cno::OscP::Type)] = (float) cno::OscType::Sample;
        sampled.patch.osc[0].sample = "factory:Organ Hall";
        sampled.patch.name = "Gospel Organ"; sampled.patch.category = "Keys"; sampled.patch.notes = "A warm organ that swells.";
        expect (assist::nameProblems (sampled.patch, sampled.values).isEmpty(), "a sound that plays the factory organ may be called an organ and filed under Keys ("
                                                                                    + assist::nameProblems (sampled.patch, sampled.values).joinIntoString ("; ") + ")");
        sampled.values[cno::oscParam (0, cno::OscP::On)] = 0.0f;
        expect (assist::nameProblems (sampled.patch, sampled.values).size() == 3, "but not once that oscillator is off");

        // Felt Piano was listened to and does not sound like a piano: it makes nothing true.
        sampled.values[cno::oscParam (0, cno::OscP::On)] = 1.0f;
        sampled.patch.osc[0].sample = "factory:Felt Piano";
        sampled.patch.name = "Felt Piano Glow"; sampled.patch.category = "Keys"; sampled.patch.notes = "Felt piano with a long tail.";
        expect (assist::nameProblems (sampled.patch, sampled.values).size() == 3, "the Felt Piano sample does not make a sound a piano, or keys ("
                                                                                     + assist::nameProblems (sampled.patch, sampled.values).joinIntoString ("; ") + ")");
        sampled.patch.osc[0].sample = "factory:Music Box";
        sampled.patch.name = "Tin Lullaby"; sampled.patch.notes = "A small, bright lullaby.";
        expect (assist::nameProblems (sampled.patch, sampled.values).isEmpty(), "another Keys sample still files a sound under Keys ("
                                                                                    + assist::nameProblems (sampled.patch, sampled.values).joinIntoString ("; ") + ")");

        assist::Sound kept = s;
        kept.patch.name = "Grand Piano"; kept.patch.category = "Keys";
        assist::Sound changedOnly = kept;
        changedOnly.patch.notes = "Struck and warm, now darker.";
        expect (assist::nameProblems (changedOnly.patch, changedOnly.values, &kept.patch).isEmpty(),
                "a change to a sound is not held to account for the name and category it already had");
    }

    // ---- the name check reads words, not letters: in the notes, the keyboard's keys, a vibrato that
    //      kicks in, the resonator's tuned strings and the track's kick named by a bass are no
    //      instruments, while "keys" said of the sound, "piano keys", a drum's own kick and anything
    //      in a name still are; a maker's or a model's name in a
    //      plural, run into letters or made an adjective is still that name; and only a sample of the
    //      instrument itself, on an oscillator that is heard, vouches for it
    {
        const auto problemsWith = [] (const juce::String& name, const juce::String& category, const juce::String& notes,
                                      const char* sample = nullptr, float level = 0.8f)
        {
            assist::Sound s;
            s.patch.name = name; s.patch.category = category; s.patch.notes = notes;
            if (sample != nullptr)
            {
                s.values[cno::oscParam (0, cno::OscP::On)] = 1.0f;
                s.values[cno::oscParam (0, cno::OscP::Type)] = (float) cno::OscType::Sample;
                s.values[cno::oscParam (0, cno::OscP::Level)] = level;
                s.patch.osc[0].sample = juce::String ("factory:") + sample;
            }
            return assist::nameProblems (s.patch, s.values);
        };

        for (const char* notes : { "A soft pad that is brighter on the higher keys. M1 cutoff, M2 space.",
                                   "Follows the keys played, and keeps the tone the same across the keys.",
                                   "Press into the keys (aftertouch) to brighten it.",
                                   "Low keys make a big fire, high keys a small one; hold one or two keys and let it play.",
                                   "A warm pad; the vibrato kicks in late. M1 vibrato.",
                                   "A glassy pad that rings through tuned strings." })
        {
            const auto found = problemsWith ("Glass Drift", "Pad", notes);
            expect (found.isEmpty(), "notes that say \"" + juce::String (notes) + "\" promise no instrument (" + found.joinIntoString ("; ") + ")");
        }
        for (const char* notes : { "Warm keys for late-night ballads.", "Soft piano keys with a long tail.", "Lush strings for slow chords." })
        {
            const auto found = problemsWith ("Glass Drift", "Pad", notes);
            expect (found.size() == 1, "notes that say \"" + juce::String (notes) + "\" still promise one (" + found.joinIntoString ("; ") + ")");
        }
        // a drum in the notes of a drum is that drum; in a bass's, the track's
        expect (problemsWith ("Dull Thud", "Drums", "A punchy kick for trap.").size() == 1, "a synth drum described as a kick still promises one");
        expect (problemsWith ("Low Line", "Bass", "A sub bass that stays out of the kick's way, under a separate snare.").isEmpty(),
                "a bass that names the track's kick and snare does not");
        for (const char* name : { "Higher Keys", "Tuned Strings" })
            expect (problemsWith (name, "Pad", "A soft pad.").size() == 1, "a name is held to every word in it: \"" + juce::String (name) + "\"");

        for (const char* name : { "Deep 808s", "TR808 Boom", "TR-808 Boom", "Moogy Bass", "Rhodesy Glow", "Junoish Pad", "Big 808 Slide" })
        {
            const auto found = problemsWith (name, "Pad", "A plain pad.");
            expect (found.size() == 1 && found[0].contains ("the name of a maker"), "\"" + juce::String (name) + "\" uses a maker's or a model's name ("
                                                                                       + found.joinIntoString ("; ") + ")");
        }
        expect (cnoidal::deniedWordIn ("808s") == "808" && cnoidal::deniedWordIn ("tr808") == "808" && cnoidal::deniedWordIn ("Moogy") == "moog"
                    && cnoidal::deniedWordIn ("Rhodes-ish keys") == "rhodes" && cnoidal::deniedWordIn ("a 909-style hat") == "909",
                "and the denied word it finds is the name itself (" + cnoidal::deniedWordIn ("808s") + ", " + cnoidal::deniedWordIn ("tr808") + ", "
                    + cnoidal::deniedWordIn ("Moogy") + ")");
        for (const char* text : { "Nordic Air", "Prophetic Glow", "Tuned to 1808 Hz, or 8080." })
            expect (cnoidal::deniedWordIn (text).isEmpty(), "\"" + juce::String (text) + "\" uses no denied word (" + cnoidal::deniedWordIn (text) + ")");

        expect (problemsWith ("Silk Strings", "Strings", "Lush strings for slow chords.", "Plucked String").size() == 3,
                "the plucked string sample does not make a sound strings, in its name, its category or its notes");
        // (the name was "Nylon Glow" until no name could use "nylon": the notes still say it)
        expect (problemsWith ("Soft Glow", "Pluck", "A soft nylon-string pluck.", "Plucked String").isEmpty(), "but it may be called a plucked string");
        expect (problemsWith ("Silk Strings", "Strings", "Lush strings for slow chords.", "Analog Strings").isEmpty(), "the string ensemble's sample makes a sound strings");
        {
            const auto kalimba = problemsWith ("Velvet Keys", "Keys", "Soft keys for slow chords.", "Kalimba");
            expect (kalimba.size() == 2 && ! kalimba.joinIntoString (" ").contains ("category"),
                    "a kalimba is no keys, in the name or the notes, though a Keys sample files it under Keys (" + kalimba.joinIntoString ("; ") + ")");
        }
        expect (problemsWith ("Electric Keys", "Keys", "Bright and glassy.", "Glass Hit").size() == 1, "nor is a glass hit");
        expect (problemsWith ("Organ Keys", "Keys", "A warm organ that swells.", "Organ Hall").isEmpty(), "the organ's sample may be called an organ, and keys");
        expect (problemsWith ("Gospel Organ", "Keys", "A warm organ that swells.", "Organ Hall", 0.0f).size() == 3,
                "but not on an oscillator turned all the way down");

        // the seven words no name may use, whatever the sound is made from (Plugin/NameRules.h): the
        // bank refuses them, and so does ASK; notes may use them
        for (const char* name : { "Nylon Drift", "Glass Mallet", "Velvet Ensemble", "Tine Glow", "Finger Pluck", "Night Fanfare", "Tubular Haze", "Soft Mallets" })
        {
            const auto found = problemsWith (name, "Pad", "A plain pad.");
            expect (found.size() == 1 && found[0].contains ("hints at an instrument"), "\"" + juce::String (name) + "\" uses a word no name may use ("
                                                                                          + found.joinIntoString ("; ") + ")");
        }
        {
            const auto sampled = problemsWith ("Nylon Glow", "Pluck", "A soft nylon-string pluck.", "Plucked String");
            expect (sampled.size() == 1 && sampled[0].contains ("\"nylon\""), "the plucked string sample does not make \"Nylon Glow\" a name to use ("
                                                                                  + sampled.joinIntoString ("; ") + ")");
        }
        expect (problemsWith ("Glass Drift", "Pad", "A soft pad with a mallet-like start, for a small ensemble of voices.").isEmpty(),
                "the seven words are refused in a name, not in the notes");
        expect (assist::referenceText().contains ("tine, mallet, nylon, finger, fanfare, tubular or ensemble"), "the reference tells the model the seven words");

        // words are whatever letters and digits stand together: a typographic apostrophe or dash, a
        // no-break space, an underscore, a plus or a capital in the middle of a word hides none, a
        // maker's name is still that name with its model's number run into it, and a full-width
        // digit is the digit
        for (const char* name : { "Moog\xe2\x80\x99s Ghost", "Juno\xe2\x80\x93Style Pad", "Juno\xe2\x80\x94Pad", "Moog\xc2\xa0" "Bass", "Moog_Bass", "moog+saw", "MoogBass",
                                  "Rhodes*", "Rhodes#2", "Juno60", "Prophet5", "Jupiter8", "DX7II", "\xef\xbc\x98\xef\xbc\x90\xef\xbc\x98 Sub", "M\xc3\xb6\xc3\xb6g Bass" })
        {
            const auto found = problemsWith (juce::String::fromUTF8 (name), "Pad", "A plain pad.");
            expect (found.size() == 1 && found[0].contains ("the name of a maker"), "\"" + juce::String::fromUTF8 (name) + "\" uses a maker's or a model's name ("
                                                                                       + found.joinIntoString ("; ") + ")");
        }
        for (const char* name : { "Piano\xe2\x80\x99s Ghost", "PianoRoll", "Piano_Roll", "Cello\xe2\x80\x93Like Line", "Flute\xc2\xa0Whisper" })
        {
            const auto found = problemsWith (juce::String::fromUTF8 (name), "Pad", "A plain pad.");
            expect (found.size() == 1 && found[0].contains ("promises a real"), "\"" + juce::String::fromUTF8 (name) + "\" promises an instrument ("
                                                                                   + found.joinIntoString ("; ") + ")");
        }

        // a character that does not show (a soft hyphen, a zero-width space or joiner, a word joiner,
        // a zero-width no-break space) is not there: a word reads as it shows, and no such character
        // inside a word hides it
        for (const auto& [name, says] : std::initializer_list<std::pair<const char*, const char*>> {
                 { "Mo\xc2\xad" "og Bass", "the name of a maker" }, { "Ju\xe2\x80\x8b" "no Pad", "the name of a maker" },
                 { "80\xe2\x80\x8d" "8 Sub", "the name of a maker" }, { "Moog\xe2\x81\xa0" "Bass", "the name of a maker" },
                 { "Moog\xe2\x80\x8b" "Bass", "the name of a maker" }, { "Ju\xef\xbb\xbf" "no Lead", "the name of a maker" },
                 { "Pi\xc2\xad" "ano Haze", "promises a real" }, { "Nyl\xe2\x80\x8b" "on Drift", "hints at an instrument" } })
        {
            const auto found = problemsWith (juce::String::fromUTF8 (name), "Pad", "A plain pad.");
            expect (found.size() == 1 && found[0].contains (says), "\"" + cnoidal::names::plainText (juce::String::fromUTF8 (name))
                                                                              + "\", with a character that does not show, is read as it shows (" + found.joinIntoString ("; ") + ")");
        }
        for (const char* name : { "Brassy Stab", "Stringy Pad", "Organic Drift", "Hornet", "Kicker", "1808 Overture", "Juniper60", "DeadWood", "Sub Sh1010" })
        {
            const auto found = problemsWith (name, "Pad", "A plain pad.");
            expect (found.isEmpty(), "\"" + juce::String (name) + "\" breaks no name rule (" + found.joinIntoString ("; ") + ")");
        }
        expect (cnoidal::deniedWordIn ("DeadMau5 lead") == "deadmau5" && cnoidal::deniedWordIn ("an ObXa brass") == "obxa" && cnoidal::deniedWordIn ("TB-303 line") == "tb-303"
                    && cnoidal::deniedWordIn ("pre-delay 40 ms, 20% mix").isEmpty() && cnoidal::deniedWordIn ("tuned to D, 50 cents sharp").isEmpty(),
                "a denied word with a capital or a hyphen in it is still found, and \"ms, 20\" and \"D, 50\" are no models ("
                    + cnoidal::deniedWordIn ("DeadMau5 lead") + ", " + cnoidal::deniedWordIn ("an ObXa brass") + ", " + cnoidal::deniedWordIn ("TB-303 line") + ", "
                    + cnoidal::deniedWordIn ("pre-delay 40 ms, 20% mix") + cnoidal::deniedWordIn ("tuned to D, 50 cents sharp") + ")");

        // more of the keyboard's keys, and a string of notes
        for (const char* notes : { "Sounds best with held keys.", "Dark and moody in minor keys.", "Even across keys.", "Play adjacent keys.",
                                   "Single keys ring long.", "Hold down keys.", "A string of bright notes." })
        {
            const auto found = problemsWith ("Glass Drift", "Pad", notes);
            expect (found.isEmpty(), "notes that say \"" + juce::String (notes) + "\" promise no instrument (" + found.joinIntoString ("; ") + ")");
        }

        // a change that takes away the sample that made a title true: what was true before and is
        // not any more is sent back, though the change left the titles alone; what was never true
        // is still not held against a small change
        {
            assist::Sound organ;
            organ.values[cno::oscParam (0, cno::OscP::On)] = 1.0f;
            organ.values[cno::oscParam (0, cno::OscP::Type)] = (float) cno::OscType::Sample;
            organ.values[cno::oscParam (0, cno::OscP::Level)] = 0.8f;
            organ.patch.osc[0].sample = "factory:Organ Hall";
            organ.patch.name = "Hall Organ"; organ.patch.category = "Keys"; organ.patch.notes = "A church organ in a hall.";
            assist::Sound saw = organ;
            saw.values[cno::oscParam (0, cno::OscP::Type)] = (float) cno::OscType::Wavetable;
            const auto lost = assist::nameProblems (saw.patch, saw.values, &organ.patch, &organ.values);
            expect (assist::nameProblems (organ.patch, organ.values).isEmpty() && lost.size() == 3,
                    "a change that takes the organ sample away from \"Hall Organ\" in Keys is sent back for the name, the notes and the category ("
                        + lost.joinIntoString ("; ") + ")");
            expect (assist::nameProblems (organ.patch, organ.values, &organ.patch, &organ.values).isEmpty(), "one that leaves the sample is not");

            organ.patch.name = "Grand Piano";                   // (never true: the organ sample is no piano)
            saw.patch.name = "Grand Piano";
            const auto never = assist::nameProblems (saw.patch, saw.values, &organ.patch, &organ.values);
            expect (never.size() == 2 && ! never.joinIntoString (" ").contains ("Grand Piano"),
                    "and a name that was not true before either is still not held against the change (" + never.joinIntoString ("; ") + ")");
        }

        // a name the musician asks for is theirs: it is not sent back, whatever it says. The notes and
        // the category are still the model's, and so is a name it makes of the request's words
        {
            const auto asked = [] (const juce::String& name, const juce::String& request, const juce::String& notes = "A soft dark pad.")
            {
                assist::Sound s;
                s.patch.name = name; s.patch.category = "Pad"; s.patch.notes = notes;
                return assist::nameProblems (s.patch, s.values, nullptr, nullptr, request);
            };
            expect (asked ("Midnight Piano", "a soft dark pad, call it \"Midnight Piano\"").isEmpty(), "\"call it Midnight Piano\" makes the name the musician's");
            expect (asked ("Juno Nights", "a warm pad named Juno Nights").isEmpty() && asked ("Velvet Ensemble", "Name it velvet ensemble. A slow pad").isEmpty()
                        && asked ("Juno Nights", "something warm\nand call it Juno Nights please").isEmpty(),
                    "so do \"named\" and \"name it\", in any case, on any line of what was asked");
            expect (asked ("Midnight Piano", "a soft piano pad for midnight").size() == 1 && asked ("Grand Piano", "a pad, call it Midnight Piano").size() == 1
                        && asked ("Piano", "call it what you like, a piano pad").size() == 1,
                    "a name the model makes of the request's words, or another name than the one asked for, is still the model's");
            expect (asked ("Midnight Piano", "call it Midnight Piano", "A warm piano for ballads.").size() == 1, "and the notes are still held to the rule");

            // the name must be the whole of one they gave: not one they refuse ("don't call it"), ask
            // about ("what would you call it, ...?") or only mention ("the name ... is"), and not the
            // first words of theirs ("call it 808 Heaven" gives no name "808")
            for (const auto& [name, request] : std::initializer_list<std::pair<const char*, const char*>> {
                     { "Juno", "a warm juno-style pad" },
                     { "Juno", "a warm juno-style pad, but don't call it Juno" },
                     { "Juno", "a warm juno-style pad, but don\xe2\x80\x99t call it Juno" },
                     { "Juno", "a juno pad, and please do not name it juno" },
                     { "Juno", "never ever call it Juno" },
                     { "Rhodes Ish", "what would you call it, rhodes-ish? a warm electric piano pad" },
                     { "Piano", "a dark pad, call it Piano Dreams" },
                     { "808", "a deep sub, call it 808 Heaven" },
                     { "Moog", "a fat bass, the name moog is on my keyboard" } })
            {
                const auto found = asked (name, juce::String::fromUTF8 (request));
                expect (found.size() == 1 && found[0].startsWith ("the name"), "\"" + juce::String (name) + "\" is still the model's name for \""
                                                                                  + juce::String::fromUTF8 (request) + "\" (" + found.joinIntoString ("; ") + ")");
            }
            for (const auto& [name, request] : std::initializer_list<std::pair<const char*, const char*>> {
                     { "Juno Dreams", "a warm pad, call it \"Juno Dreams\" and make it slow" },
                     { "Velvet Ensemble", "name it Velvet Ensemble" },
                     { "Juno Nights", "name: Juno Nights" },
                     { "Midnight Piano", "a dark pad called \xe2\x80\x9cMidnight Piano\xe2\x80\x9d, slow" },
                     { "808 Heaven", "a deep sub, call it 808 Heaven" },
                     { "Juno", "don't call it Moog, call it Juno" } })
            {
                const auto found = asked (name, juce::String::fromUTF8 (request));
                expect (found.isEmpty(), "\"" + juce::String (name) + "\" is the musician's own name in \"" + juce::String::fromUTF8 (request) + "\" ("
                                             + found.joinIntoString ("; ") + ")");
            }
        }
    }

    // ---- the step sequencers are kept from the model: no routes from them, no settings of theirs, no sounds that use them
    {
        assist::Sound sound;
        assist::ApplyReport report;
        juce::String error;
        assist::applyReply ("{\"set\": {\"seq1_steps\": 8}, \"mod\": [{\"src\": \"seq1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.3}, "
                            "{\"src\": \"lfo1\", \"dst\": \"seq2_rate\", \"amt\": 0.3}]}", sound, report, error);
        expect (report.dropped.size() == 3 && sound.patch.matrix.count == 0 && juce::exactlyEqual (sound.values[cno::seqParam (0, cno::SeqP::Steps)], 16.0f),
                "a reply cannot use the step sequencers (" + report.dropped.joinIntoString ("; ") + ")");
        bool anyUses = false;
        for (const auto& entry : catalog) anyUses = anyUses || assist::usesSequencers (entry.sound);
        expect (! anyUses, "and no starting point uses them");
    }

    // ---- a reply can express every factory sound: its difference from a blank sound, applied to a blank sound, is that sound again
    //      (in everything the model is offered: the level is set by measuring, and the player's setup is not the sound's)
    {
        int different = 0, unusable = 0, drawnShapes = 0;
        juce::String firstProblem;
        for (const auto& entry : catalog)
        {
            const assist::Sound blank;
            assist::Sound rebuilt;
            assist::ApplyReport report;
            juce::String error;
            juce::var difference = assist::differenceAsReply (blank, entry.sound);
            if (auto* settings = difference["set"].getDynamicObject())
                for (const auto& id : hidden)
                    settings->removeProperty (juce::Identifier (id));
            if (! assist::applyReply (juce::JSON::toString (difference, true), rebuilt, report, error) || ! report.dropped.isEmpty())
            {
                ++unusable;
                if (firstProblem.isEmpty()) firstProblem = entry.name + ": " + error + report.dropped.joinIntoString ("; ");
                continue;
            }

            bool same = rebuilt.patch.name == entry.sound.patch.name && rebuilt.patch.category == entry.sound.patch.category && rebuilt.patch.notes == entry.sound.patch.notes;
            juce::String where = same ? juce::String() : juce::String ("its name, category or notes");
            for (int i = 0; i < cno::kNumParams && same; ++i)
                if (! hidden.contains (juce::String (table[(size_t) i].id))
                     && std::abs (table[(size_t) i].toNorm (rebuilt.values[i]) - table[(size_t) i].toNorm (entry.sound.values[i])) > 1.0e-6f)
                    { same = false; where = juce::String (table[(size_t) i].id); }
            if (same && rebuilt.patch.matrix.count != entry.sound.patch.matrix.count) { same = false; where = "the number of routes"; }
            for (int i = 0; i < entry.sound.patch.matrix.count && same; ++i)
            {
                const auto& c = entry.sound.patch.matrix.c[i];
                const int j = rebuilt.patch.matrix.find (c.source, c.dest);
                if (j < 0 || std::abs (rebuilt.patch.matrix.c[j].amount - c.amount) > 1.0e-6f || rebuilt.patch.matrix.c[j].bipolar != c.bipolar || rebuilt.patch.matrix.c[j].via != c.via)
                    { same = false; where = "a route to " + juce::String (table[(size_t) c.dest].id); }
            }
            for (int o = 0; o < cno::kNumOscs && same; ++o)
                if (rebuilt.patch.osc[o].table != entry.sound.patch.osc[o].table || rebuilt.patch.osc[o].sample != entry.sound.patch.osc[o].sample)
                    { same = false; where = "an oscillator's wavetable or sample"; }
            for (int m = 0; m < cno::kNumMacros && same; ++m)
                if (rebuilt.patch.macroName[m] != entry.sound.patch.macroName[m]) { same = false; where = "a macro name"; }

            // an LFO shape drawn by hand has no name a reply could use: those are counted, not compared
            for (int l = 0; l < cno::kNumLfos; ++l)
            {
                const auto& a = rebuilt.patch.lfos.shape[l];
                const auto& b = entry.sound.patch.lfos.shape[l];
                bool equal = a.numPoints == b.numPoints;
                for (int k = 0; k < a.numPoints && equal; ++k)
                    equal = std::abs (a.x[k] - b.x[k]) < 1.0e-5f && std::abs (a.y[k] - b.y[k]) < 1.0e-5f && std::abs (a.curve[k] - b.curve[k]) < 1.0e-5f;
                if (! equal) ++drawnShapes;
            }

            if (! same)
            {
                ++different;
                if (firstProblem.isEmpty()) firstProblem = entry.name + ": " + where;
            }
        }
        expect (unusable == 0 && different == 0, "every factory sound can be written as a reply and comes back the same"
                                                    + (firstProblem.isEmpty() ? juce::String() : " (" + juce::String (unusable + different) + " do not, first " + firstProblem + ")"));
        std::cout << "(" << drawnShapes << " LFO shapes in the bank are drawn by hand and cannot be named in a reply)" << std::endl;

        const juce::String described = assist::describe (catalog.front().sound);
        expect (described.contains ("name: " + catalog.front().name) && described.contains ("difference from a blank sound: {") && ! described.contains ("master_volume"),
                "a sound is described by its name and its difference from a blank one, without its level");
    }

    // ---- a conversation on prepared replies: a new sound with slips in it, their repair, a follow-up, undo
    {
        {
            // the factory sounds a new request may start from: those that share its words first
            assist::ScriptedClient nobody;
            assist::SoundDesigner chooser (nobody, catalog, {});
            const auto names = [] (const std::vector<const assist::CatalogEntry*>& list)
            {
                juce::StringArray n;
                for (const auto* e : list) n.add (e->name + " (" + e->category + ")");
                return n;
            };
            const auto pads = chooser.shortlist ("a warm pad that opens slowly");
            int padsFirst = 0;
            while (padsFirst < (int) pads.size() && pads[(size_t) padsFirst]->category == "Pad") ++padsFirst;
            expect ((int) pads.size() <= assist::SoundDesigner::kShortlist + 1 && padsFirst >= 5 && names (pads).contains ("Init (Templates)"),
                    "a request for a pad is offered pads first, at most " + juce::String (assist::SoundDesigner::kShortlist) + " sounds and Init ("
                        + names (pads).joinIntoString (", ").substring (0, 120) + "...)");
            const auto piano = chooser.shortlist ("an electric piano for a ballad");
            expect (! piano.empty() && piano.front()->category == "Keys", "\"piano\" counts as the Keys category (first: " + (piano.empty() ? juce::String() : piano.front()->name) + ")");
            const auto vague = chooser.shortlist ("something nice");
            std::set<juce::String> categories;
            for (const auto* e : vague) categories.insert (e->category);
            expect ((int) vague.size() == assist::SoundDesigner::kShortlist + 1 && (int) categories.size() >= 10,
                    "a request with no telling words is offered one of each category in turn (" + juce::String ((int) categories.size()) + " categories)");
            // Only Init is tagged here (the bank's own sounds carry these tags too), so only its
            // tags can put it first.
            auto withTags = catalog;
            for (auto& e : withTags)
                e.tags = e.name == "Init" ? juce::StringArray { "hip-hop", "gritty" } : juce::StringArray();
            const assist::SoundDesigner tagged (nobody, withTags, {});     // (the shortlist points into its copy of the bank: it has to outlive the list)
            const auto byTag = tagged.shortlist ("gritty hiphop beat");
            expect (! byTag.empty() && byTag.front()->name == "Init", "tags count, hyphens or none");

            // a new sound's candidates: the head of the shortlist
            const auto four = chooser.candidates ("a warm pad that opens slowly");
            expect ((int) four.size() == assist::SoundDesigner::kCandidates && std::equal (four.begin(), four.end(), pads.begin()),
                    "a new request's candidates are the first " + juce::String (assist::SoundDesigner::kCandidates) + " of its shortlist ("
                        + names (four).joinIntoString (", ") + ")");

            // a word the request turns around is not looked for with "a" between ("not a bass"), after
            // "isn't" or "don't", or joined to "-free": the list is the one the plain wording gets
            for (const auto& [turned, plainly] : std::initializer_list<std::pair<const char*, const char*>> {
                     { "a soft pluck, not a bass", "a soft pluck, not bass" },
                     { "a bright lead that isn't a pad", "a bright lead, no pad" },
                     { "a dry pluck, I don't want reverb", "a dry pluck" },
                     { "a reverb-free pluck", "a pluck" } })
            {
                const auto got = names (chooser.shortlist (turned)), meant = names (chooser.shortlist (plainly));
                expect (got == meant, "\"" + juce::String (turned) + "\" is offered what \"" + juce::String (plainly) + "\" is (first "
                                          + got.joinIntoString (", ").substring (0, 100) + "...; against " + meant.joinIntoString (", ").substring (0, 100) + "...)");
            }
        }

        // ---- a new sound: the model picks where it begins, out of the shortlist; 3 MORE are the best
        // word matches besides its pick
        {
            assist::ScriptedClient words;
            assist::SoundDesigner byModel (words, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
            const auto offered = byModel.shortlist ("a soft pad");
            const auto best = byModel.candidates ("a soft pad");
            if ((int) best.size() == assist::SoundDesigner::kCandidates)
            {
                const juce::String pick = best[2]->name;            // the model's pick: not the best word match
                const juce::String kept = "{\"plan\": \"Kept as it is.\", \"name\": \"Soft Test\", \"category\": \"Pad\", \"notes\": \"A soft test pad.\", \"set\": {\"env1_attack\": 0.3}}";
                words.replies = { "{\"start\": \"" + pick + "\"}", kept, kept, kept };
                juce::String toldStart;
                juce::StringArray toldCandidates;
                const assist::Turn soft = byModel.ask ("a soft pad", {}, [&] (const assist::Sound&, const juce::String& name, const juce::StringArray& names)
                {
                    toldStart = name;
                    toldCandidates = names;
                });
                const juce::StringArray meant { pick, best[0]->name, best[1]->name, best[3]->name };
                expect (soft.ok && soft.startedFrom == pick && soft.candidates == meant && soft.calls == soft.repairs + 2,
                        "a new sound begins as the model's pick (" + soft.startedFrom + "), and its candidates are that and the best word matches besides it ("
                            + soft.candidates.joinIntoString (", ") + "; " + juce::String (soft.calls) + " calls, " + juce::String (soft.repairs) + " repairs)");
                expect (toldStart == pick && toldCandidates == meant, "the pick is told as soon as it is made, with the candidates");
                bool allListed = ! words.seen.empty();
                juce::StringArray offeredNames;
                for (const auto* e : offered)
                {
                    allListed = allListed && words.seen[0].messages.back().text.contains (e->name + " (" + e->category + "): ");
                    offeredNames.add (e->name);
                }
                expect (allListed && words.seen[0].grammar == assist::choiceGrammar (offeredNames),
                        "the request for a starting point lists the " + juce::String ((int) offered.size()) + " sounds on the shortlist, and its grammar allows those");
                expect (words.seen.size() >= 2 && words.seen[1].messages.back().text.contains ("You chose the factory sound \"" + pick + "\" as the starting point"),
                        "and the model is reminded that it chose where the sound begins");
            }
            else
            {
                expect (false, "a soft pad has " + juce::String ((int) best.size()) + " candidates, not " + juce::String (assist::SoundDesigner::kCandidates));
            }
        }

        // the synonym table built in: every line read, and every word on a right side the bank's own
        {
            const auto unread = synonymProblems (assist::SynonymTable::factoryText(), vocabularyOf (catalog));
            expect (unread.isEmpty(), "Assets/Assist/synonyms.txt: " + unread.joinIntoString ("; "));
            expect (assist::SynonymTable::factory().groups().size() >= 150,
                    "the synonym table holds " + juce::String ((int) assist::SynonymTable::factory().groups().size()) + " lines; it was written with about 230");
        }

        // finding sounds by how they sound (Assist/SoundSearch.h), on a made-up bank and sound map
        {
            // the map as scripts/clap/build_bank.py writes it, here with text width 2 and width 2
            struct Bytes
            {
                juce::MemoryBlock m;
                void u32 (uint32_t v)                       { for (int i = 0; i < 4; ++i) { const auto b = (uint8_t) (v >> (8 * i)); m.append (&b, 1); } }
                void text (const juce::String& t)           { u32 ((uint32_t) t.getNumBytesAsUTF8()); m.append (t.toRawUTF8(), t.getNumBytesAsUTF8()); }
                void floats (std::initializer_list<float> v) { u32 (0); u32 ((uint32_t) v.size()); for (float f : v) { uint32_t b; std::memcpy (&b, &f, 4); u32 (b); } }
            };
            const auto made = [] (const char* name, const char* category, const char* notes)
            {
                assist::CatalogEntry e;
                e.name = name;
                e.category = category;
                e.notes = notes;
                return e;
            };
            std::vector<assist::CatalogEntry> toy {
                made ("Init", "Templates", "Start here."),          made ("Velvet Wash", "Pad", "A warm and soft pad."),
                made ("Long Hall", "Pad", "A warm pad with a long reverb tail."), made ("Dry Pad", "Pad", "A close pad."),
                made ("Thin Pad", "Pad", "A narrow pad."),          made ("Silky One", "Lead", "A lead."),
                made ("Deep One", "Bass", "A warm bass.") };
            const std::vector<std::pair<const char*, std::array<float, 2>>> places {
                { "Velvet Wash", { 1.0f, 0.0f } }, { "Long Hall", { 0.995f, 0.0998f } }, { "Dry Pad", { 0.6f, 0.8f } },
                { "Thin Pad", { 0.0f, 1.0f } }, { "Silky One", { 0.8f, 0.6f } }, { "Deep One", { 0.7071f, 0.7071f } } };
            const auto mapBytes = [&] (const std::vector<assist::CatalogEntry>& bank)
            {
                Bytes b;
                b.m.append ("CNCLAPB1", 8);
                b.u32 (1); b.u32 (2); b.u32 (2); b.u32 ((uint32_t) places.size());
                b.text ("test");
                for (int k = 0; k < 3; ++k) { b.floats ({ 1.0f, 0.0f, 0.0f, 1.0f }); b.floats ({ 0.0f, 0.0f }); }    // pooler, projection: identity
                b.floats ({ 0.0f, 0.0f, 0.0f, 0.0f }); b.floats ({ 0.0f, 0.0f });                                      // the adapter: nothing
                for (const auto& [name, v] : places)
                {
                    b.text (name);
                    for (const auto& e : bank) if (e.name == name) b.text (assist::soundFingerprint (e.sound));
                    b.floats ({ v[0], v[1] });
                }
                return b.m;
            };
            const juce::MemoryBlock bytes = mapBytes (toy);
            juce::String error;
            const std::shared_ptr<const assist::SoundMap> map (assist::SoundMap::fromData (bytes.getData(), bytes.getSize(), error));
            expect (map != nullptr && map->size() == 6 && map->width() == 2 && map->textWidth() == 2, "a sound map is read as it was written (" + error + ")");
            if (map != nullptr)
            {
                const auto fp = assist::soundFingerprint (toy[1].sound);
                expect (map->soundVector ("Velvet Wash", fp) != nullptr && map->soundVector ("Velvet Wash", fp + "x") == nullptr
                            && map->soundVector ("Nobody", fp) == nullptr,
                        "the map gives a sound's place only for that name with that fingerprint");
                const auto v = map->requestVector ({ 2.0f, 0.0f });
                expect (v.size() == 2 && std::abs (v[0] - 1.0f) < 1.0e-4f && std::abs (v[1]) < 1.0e-4f && map->requestVector ({ 1.0f }).empty(),
                        "a request's vector goes through the head and adapter to unit length; one of the wrong size gives nothing");
            }
            {
                juce::String e1, e2;
                juce::MemoryBlock cut (bytes.getData(), bytes.getSize() - 1), wrong (bytes);
                static_cast<char*> (wrong.getData())[0] = 'X';
                expect (assist::SoundMap::fromData (cut.getData(), cut.getSize(), e1) == nullptr && assist::SoundMap::fromData (wrong.getData(), wrong.getSize(), e2) == nullptr
                            && assist::SoundMap::fromData (nullptr, 0, e2) == nullptr,
                        "a cut short or foreign sound map is refused");
            }
            {
                assist::Sound renamed = toy[1].sound, changed = toy[1].sound;
                renamed.patch.name = "Other"; renamed.patch.notes = "Other notes."; renamed.patch.tags.add ("warm"); renamed.patch.macroName[0] = "TONE";
                changed.values.v[0] = changed.values.v[0] * 0.5f + 0.1f;
                expect (assist::soundFingerprint (renamed) == assist::soundFingerprint (toy[1].sound) && assist::soundFingerprint (changed) != assist::soundFingerprint (toy[1].sound),
                        "a sound's fingerprint ignores its name, notes, tags and macro names, not its settings");
            }

            const juce::StringArray cats { "Bass", "Pad", "Bells", "Pluck", "Lead" };
            expect (assist::blend::namedTypes ("drill bass with long slides", cats) == juce::StringArray ("Bass")
                        && assist::blend::namedTypes ("a glassy bell pluck", cats) == juce::StringArray ("Pluck", "Bells")
                        && assist::blend::namedTypes ("something subtle and warm", cats).isEmpty()
                        && assist::blend::namedTypes ("soft choir", cats).isEmpty(),
                    "a request names a type only in a word of its own, and only one the bank has");
            {
                std::vector<double> score;
                const auto fused = assist::blend::fuse ({ 0, 1, 2 }, { 2, 1, 0 }, 3, &score);
                expect (fused == std::vector<size_t> { 0, 2, 1 } && score[0] > score[1], "reciprocal rank fusion: 1 / (60 + rank) from each order, ties in the first order's");
                const auto alike = [] (size_t x, size_t y) { return (x == 0 && y == 1) || (x == 1 && y == 0) ? 0.99f : 0.0f; };
                const auto kept = assist::blend::spread ({ 0, 1, 2, 3 }, { 4.0, 3.0, 2.9, 1.0 }, alike, { 0 }, 2);
                const auto plain = assist::blend::spread ({ 0, 1, 2, 3 }, { 4.0, 3.0, 2.9, 1.0 }, {}, { 0 }, 2);
                expect (kept == std::vector<size_t> { 2, 1 } && plain == std::vector<size_t> { 1, 2 },
                        "a near copy of the sound already kept waits behind another that scores almost as well");
            }

            toy[2].sound.values.v[0] = toy[2].sound.values.v[0] * 0.5f + 0.1f;     // Long Hall has changed since the map was made
            assist::ScriptedClient nobody;
            assist::SoundDesigner d (nobody, toy, {});
            const auto names = [] (const std::vector<const assist::CatalogEntry*>& list)
            {
                juce::StringArray n;
                for (const auto* e : list) n.add (e->name);
                return n;
            };
            expect (! d.blend ("a warm pad").bySound && names (d.blend ("a warm pad").offered) == names (d.shortlist ("a warm pad")),
                    "without a sound map, the sounds offered are the word shortlist exactly");
            d.useSoundMap (map);
            expect (! d.blend ("a warm pad").bySound, "without a way to hear the request, words alone");
            d.hearRequest = [] (const juce::String&) { return std::vector<float> { 0.0f, 1.0f }; };    // nearest Thin Pad
            const auto b = d.blend ("a warm pad");
            const auto offered = names (b.offered);
            expect (b.bySound && b.types == juce::StringArray ("Pad") && offered.size() >= 4
                        && juce::StringArray (offered.begin(), 4) == juce::StringArray ("Dry Pad", "Thin Pad", "Velvet Wash", "Long Hall")
                        && offered.indexOf ("Deep One") > offered.indexOf ("Long Hall") && offered.contains ("Init"),
                    "by sound as well: the named type first, fused by words and sound, the rest after, Init at the end (" + offered.joinIntoString (", ") + ")");
            const auto more = d.more (b, d.find ("Dry Pad"));
            bool allPads = more.size() == 3;
            for (const auto& m : more) allPads = allPads && d.find (m) != nullptr && d.find (m)->category == "Pad";
            expect (allPads && ! more.contains ("Dry Pad") && more.indexOf ("Thin Pad") == 2,
                    "3 MORE by sound: the best of the rest of the type, the chosen one left out, its near copy last ("
                        + more.joinIntoString (", ") + ")");
            d.hearRequest = [] (const juce::String&) { return std::vector<float> { 1.0f }; };
            expect (! d.blend ("a warm pad").bySound && names (d.blend ("a warm pad").offered) == names (d.shortlist ("a warm pad")),
                    "an answer of the wrong size from the sound search: words alone");
        }

        // synonyms in the shortlist, on a made-up bank and table
        {
            const auto made = [] (const char* name, const char* category, const char* notes)
            {
                assist::CatalogEntry e;
                e.name = name;
                e.category = category;
                e.notes = notes;
                return e;
            };
            const std::vector<assist::CatalogEntry> toy {
                made ("Init", "Templates", "Start here."),                       made ("Velvet Wash", "Pad", "A warm and soft pad."),
                made ("Long Hall", "Pad", "A pad with a long reverb tail."),    made ("Dry Pad", "Pad", "A close pad."),
                made ("Silky One", "Lead", "A lead."),                          made ("Smooth Two", "Lead", "A lead."),
                made ("Silk Note", "Lead", "A silky, smooth lead."),            made ("Dust Loop", "Drums", "A dusty loop."),
                made ("Everything", "Texture", "Wide, thick, big, deep and detuned."), made ("Felt Box", "Keys", "Gentle struck tones.") };
            const auto toyTable = assist::SynonymTable::parse ("mellow = warm, soft\n"
                                                               "silky = smooth\n"
                                                               "\"no reverb\" = dry\n"
                                                               "reverb = hall\n"
                                                               "\"boom bap\" = dusty\n"
                                                               "fat = wide, thick, big, deep, detuned\n"
                                                               "piano = keys\n");
            assist::ScriptedClient nobody;
            assist::SoundDesigner d (nobody, toy, {});
            d.synonyms = &toyTable;
            const auto order = [&d] (const juce::String& request)
            {
                juce::StringArray names;
                for (const auto& l : d.listed (request)) names.add (l.entry->name);
                return names;
            };
            const auto of = [&d] (const juce::String& request, const juce::String& name)
            {
                for (const auto& l : d.listed (request))
                    if (l.entry->name == name) return std::make_pair (l.words, l.synonyms);
                return std::make_pair (-1, -1);
            };

            expect (order ("something mellow")[0] == "Velvet Wash" && of ("something mellow", "Velvet Wash") == std::make_pair (0, 1),
                    "a sound only a synonym reaches is not offered first (" + order ("something mellow").joinIntoString (", ") + ")");
            expect (order ("silky")[0] == "Silky One" && order ("silky")[1] == "Smooth Two",
                    "a word typed does not count for more than the same through a synonym (" + order ("silky").joinIntoString (", ") + ")");
            expect (of ("silky", "Silk Note") == std::make_pair (2, 0), "a word found as typed counts again through its synonyms");
            expect (of ("fat", "Everything") == std::make_pair (0, 1), "one word's five synonyms count more than once for one sound");
            const auto hall = of ("pad with no reverb", "Long Hall"), dry = of ("pad with no reverb", "Dry Pad");
            expect (hall.first + hall.second < of ("pad with reverb", "Long Hall").first && hall.second == 0 && dry.first + dry.second > hall.first + hall.second,
                    "\"no reverb\" still favours a sound with a long reverb tail");
            expect (! assist::SynonymTable::askedWords ("not too bright pad").contains ("bright") && assist::SynonymTable::askedWords ("not too bright pad").contains ("pad"),
                    "\"not too bright\" still asks for bright");

            // what turns a word around: "a" or "an" between, "don't", "isn't" and the rest with either
            // apostrophe or none, "never", "no more", "-free"; the turning words ask for nothing
            // themselves; a comma ends what a "no" reaches, and "free" turns only the word a hyphen
            // joins it to
            const auto asks = [] (const char* request) { return assist::SynonymTable::askedWords (juce::String::fromUTF8 (request)).joinIntoString (" "); };
            for (const auto& [request, words] : std::initializer_list<std::pair<const char*, const char*>> {
                     { "a soft pluck, not a bass", "soft pluck" }, { "a bright lead that isn't a pad", "bright lead" },
                     { "a dry pluck, I don't want reverb", "dry pluck" }, { "a dry pluck, I don\xe2\x80\x99t want reverb", "dry pluck" },
                     { "a dry pluck, I dont want reverb", "dry pluck" }, { "a reverb-free pluck", "pluck" },
                     { "a pad that is never harsh", "pad" }, { "no more reverb, a pluck", "pluck" }, { "not an organ, a pad", "pad" },
                     { "no, a warm pad", "warm pad" }, { "feel free to add reverb", "feel free reverb" }, { "a free-running pad", "free running pad" } })
                expect (asks (request) == words, "\"" + juce::String::fromUTF8 (request) + "\" asks for \"" + juce::String (words) + "\" (\"" + asks (request) + "\")");
            const auto noHall = of ("a pad, I don't want reverb", "Long Hall"), freeHall = of ("a reverb-free pad", "Long Hall");
            expect (noHall.first + noHall.second < of ("pad with reverb", "Long Hall").first && noHall.second == 0 && freeHall == noHall
                        && of ("a boom bap-free beat", "Dust Loop").second == 0,
                    "\"don't want reverb\" and \"reverb-free\" favour a sound with a long reverb tail no more than \"no reverb\" does, as typed or "
                    "through the table, and a phrase turned from after it reaches nothing");

            // the shortlist reads words as the name rules do, whatever locale the host has set: a letter
            // with an accent or a full-width letter is the plain letter, and none past ASCII ends a word
            {
                const std::string was = std::setlocale (LC_CTYPE, nullptr);
                juce::StringArray read;
                bool same = true;
                for (const char* locale : { "C", "en_US.UTF-8", "C.UTF-8" })
                {
                    if (std::setlocale (LC_CTYPE, locale) == nullptr) continue;
                    const juce::String words = assist::matchWords (juce::String::fromUTF8 ("c\xc3\xa1lido pads, \xc3\x9c" "BER WIDE, "
                                                                                           "\xef\xbd\x90\xef\xbd\x8c\xef\xbd\x95\xef\xbd\x83\xef\xbd\x8b, caf\xc3\xa9"))
                                                   .joinIntoString ("|");
                    same = same && words == "calido|pad|uber|wide|pluck|cafe";
                    read.add (juce::String (locale) + ": " + words);
                }
                std::setlocale (LC_CTYPE, was.c_str());
                expect (same && read.size() >= 2, "an accented or full-width word is read whole and plain in the C locale and a UTF-8 one ("
                                                       + read.joinIntoString ("; ") + ")");
            }
            expect (of ("a boom bap beat", "Dust Loop").second > 0 && of ("bap and boom", "Dust Loop").second == 0,
                    "a quoted phrase is matched as loose words, or not as the phrase");
            expect (order ("a piano")[0] == "Felt Box" && of ("a piano", "Felt Box") == std::make_pair (0, 6),
                    "a line that names only a category does not count as the category typed");
            d.synonyms = nullptr;
            expect (of ("something mellow", "Velvet Wash") == std::make_pair (0, 0), "with no synonym table a synonym still counts");
        }

        assist::ScriptedClient script;
        script.replies = {
            // the model's first try: one value out of range, a setting and a choice that do not exist, a route into a
            // filter that is off, a macro with a name but no route
            "{\"plan\": \"A soft pad.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", "
            "\"set\": {\"env1_attack\": 0.5, \"flt1_on\": true, \"flt1_cutoff\": 90000, \"flt9_cutoff\": 100, \"flt1_type\": \"Low Pass\", \"reverb_on\": true}, "
            "\"tables\": {\"A\": \"Analog Saw\", \"B\": \"No Such Table\"}, "
            "\"lfo_shapes\": {\"1\": \"sine\"}, "
            "\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt2_cutoff\", \"amt\": 0.2, \"bi\": true}, {\"src\": \"env2\", \"dst\": \"voice_mode\", \"amt\": 0.5}], "
            "\"macros\": {\"1\": \"cutoff\"}}",
            // the repair
            "{\"plan\": \"Fixed.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"flt1_cutoff\": 900}, "
            "\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt2_cutoff\", \"amt\": 0}, {\"src\": \"macro1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.3}]}",
            // a follow-up that switches every source off, and its repair
            "{\"plan\": \"Darker.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"oscA_on\": false, \"flt1_cutoff\": 400}}",
            "{\"plan\": \"Back on.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"oscA_on\": true}}" };

        // (Init carries a pack and tags here, which a new sound made from it must not keep)
        auto tagged = catalog;
        for (auto& e : tagged)
            if (e.name == "Init") { e.sound.patch.pack = "Test Pack"; e.sound.patch.tags = { "warm", "dark" }; }
        assist::SoundDesigner designer (script, tagged, [&host] (assist::Sound& s) { return hear (host, s); });
        designer.startNewFrom ("Init");                 // (the musician's choice, over the best match for the words)
        const assist::Turn first = designer.ask ("a soft pad");
        expect (designer.hasSound() && designer.sound().patch.pack.isEmpty() && designer.sound().patch.tags.isEmpty(),
                "a new sound keeps neither the pack nor the tags of the factory sound it began as");

        expect (first.ok && first.startedFrom == "Init" && first.calls == 2 && first.repairs == 1, "a new sound from a chosen starting point: a reply and one repair");
        expect (first.problems.isEmpty(), "after the repair nothing is wrong" + (first.problems.isEmpty() ? juce::String() : " (" + first.problems.joinIntoString ("; ") + ")"));
        expect (first.report.dropped.joinIntoString ("\n").contains ("flt9_cutoff") && first.report.dropped.joinIntoString ("\n").contains ("Low Pass")
                    && first.report.dropped.joinIntoString ("\n").contains ("No Such Table") && first.report.dropped.joinIntoString ("\n").contains ("voice_mode")
                    && first.report.dropped.joinIntoString ("\n").contains ("90000"),
                "what the reply got wrong is reported: a setting, a choice, a wavetable and a route that do not exist, a value out of range");
        if (designer.hasSound())
        {
            const assist::Sound& s = designer.sound();
            expect (s.patch.name == "Test Pad" && s.patch.category == "Pad" && s.patch.osc[0].table == "factory:Analog Saw" && s.patch.osc[1].table == "factory:Basic Shapes",
                    "the name, category and wavetable are taken, the unknown wavetable is not");
            expect (near (s.values[cno::envParam (0, cno::EnvP::Attack)], 0.5f, 1.0e-3f) && s.values[cno::filterParam (0, cno::FltP::On)] > 0.5f
                        && near (s.values[cno::filterParam (0, cno::FltP::Cutoff)], 900.0f, 0.5f) && s.values[cno::pid::ReverbOn] > 0.5f,
                    "the settings are applied, and the repair's value replaces the one out of range");
            expect (s.patch.matrix.count == 1 && s.patch.matrix.find (cno::ModSrc::Macro1, cno::filterParam (0, cno::FltP::Cutoff)) == 0 && s.patch.macroName[0] == "CUTOFF",
                    "the route into the filter that is off is gone, the macro has its route and its name in capitals");
            expect (s.patch.lfos.shape[0].numPoints == cno::LfoShape::sine().numPoints && s.patch.lfos.shape[1].numPoints == cno::LfoShape::triangle().numPoints,
                    "LFO 1 has the shape that was named");
        }
        expect (first.heard.played && ! first.heard.silent && first.heard.finite && first.heard.loudDb > -30.0f && first.heard.peakDb < -2.5f,
                "the sound plays, and its level is set like the factory bank's (" + juce::String (first.heard.loudDb, 1) + " dB, peaks " + juce::String (first.heard.peakDb, 1) + " dB)");
        expect (first.heard.speakMs > 100.0, "its half second of attack shows in the measurement (" + juce::String (juce::roundToInt (first.heard.speakMs)) + " ms)");

        expect (first.repaired.joinIntoString ("\n").contains ("flt2_cutoff is modulated but that filter is off"), "what a repair was asked to put right is kept for the report");

        if (script.seen.size() >= 2)
        {
            expect (script.seen[0].messages.front().text == script.seen[1].messages.front().text,
                    "every request begins with the same reference text, so a model server can reuse it");
            expect (script.seen[0].grammar == assist::replyGrammar() && script.seen[1].grammar == assist::replyGrammar (false),
                    "each request carries the grammar its reply must follow");
            expect (! script.seen[0].messages.front().text.contains ("FACTORY SOUNDS") && script.seen[0].messages.front().text == assist::referenceText(),
                    "the reference every request begins with is the reference alone, not the factory bank");
            expect (script.seen[0].messages.back().text.contains ("a soft pad") && script.seen[0].messages.back().text.contains ("difference from a blank sound")
                        && script.seen[0].messages.back().text.contains ("\"Init\", which the musician chose"),
                    "the request for the sound holds the musician's words, the current sound, and that it was their choice to begin there");
            expect (script.seen[1].messages.back().text.contains ("flt2_cutoff is modulated but that filter is off")
                        && script.seen[1].messages.back().text.contains ("macro 1 has a name but does nothing"),
                    "the repair request says what the factory bank's rules found");
        }

        const float cutoffBefore = designer.hasSound() ? designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)] : 0.0f;
        const assist::Turn second = designer.ask ("darker");
        expect (second.ok && second.startedFrom.isEmpty() && second.calls == 2 && second.repairs == 1 && second.problems.isEmpty(),
                "a follow-up changes the same sound; one that goes silent is sent back and repaired");
        if (script.seen.size() >= 4)
        {
            expect (script.seen[2].messages.back().text.contains ("\"darker\"") && script.seen[2].messages.back().text.contains ("- a soft pad")
                        && script.seen[2].messages.back().text.contains ("\"flt1_cutoff\": 900") && script.seen[2].messages.back().text.contains ("measured when played"),
                    "the follow-up request holds the new words, the earlier ones, the sound as it stands and its measurements");
            expect (script.seen[3].messages.back().text.contains ("no oscillator, sub or noise is switched on") && script.seen[3].messages.back().text.contains ("silent"),
                    "the silent sound's repair request says why");
        }
        expect (designer.hasSound() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], 400.0f, 0.5f)
                    && second.heard.centreHz < first.heard.centreHz,
                "darker lowers the cutoff and the measured energy centre (" + juce::String (juce::roundToInt (first.heard.centreHz)) + " to " + juce::String (juce::roundToInt (second.heard.centreHz)) + " Hz)");

        expect (designer.undo() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], cutoffBefore, 0.5f) && ! designer.undo(),
                "undo goes back to the sound before the last request, and no further");

        // a reply that was cut off, three times: the turn fails and the sound stays as it was
        script.replies.push_back ("{\"plan\": \"Half a rep");
        script.replies.push_back ("{\"plan\": \"Half a rep");
        script.replies.push_back ("{\"plan\": \"Half a rep");
        const assist::Turn broken = designer.ask ("something else");
        expect (! broken.ok && broken.error.isNotEmpty() && designer.hasSound() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], cutoffBefore, 0.5f),
                "a reply that cannot be read fails the request and leaves the sound alone");

        const assist::Turn none = designer.ask ("and again");
        expect (! none.ok && none.error.isNotEmpty(), "a model that does not answer fails the request with a reason");
    }

    // ---- the aim: what a reply says the sound should measure as, and what is done when it does not
    {
        const juce::String grammar = assist::replyGrammar();
        expect (grammar.contains ("aim ::=") && grammar.indexOf ("\\\"aim\\\":") < grammar.indexOf ("\\\"plan\\\":"),
                "a reply has to give its aim, and before anything else");
        expect (grammarRule (grammar, "root").contains ("titles ") && ! grammarRule (grammar, "root").contains ("titles?")
                    && grammarRule (assist::replyGrammar (false), "root").contains ("titles?"),
                "a new sound has to be given a name and notes; a change to one may leave them out");

        assist::Sound blank;
        assist::ApplyReport report;
        juce::String error;
        expect (assist::applyReply ("{\"aim\": {\"attack_ms\": 5, \"held_db\": -30, \"tail_s\": 0.25, \"bright\": \"much brighter\"}, \"plan\": \"p\", \"name\": \"n\", \"category\": \"Pluck\", \"notes\": \"x\", \"set\": {}}",
                                    blank, report, error)
                    && report.aim.given && near ((float) report.aim.attackMs, 5.0f, 0.01f) && near ((float) report.aim.heldDb, -30.0f, 0.01f)
                    && near ((float) report.aim.tailSeconds, 0.25f, 0.001f) && report.aim.brighter == 2,
                "the aim of a reply is read");

        // every setting the reference's advice names is a real one
        const juce::String reference = assist::referenceText();
        const juce::String advice = reference.fromFirstOccurrenceOf ("HOW SOUNDS ARE BUILT", false, false).upToFirstOccurrenceOf ("HOW TO REPLY", false, false);
        juce::StringArray unknown;
        for (auto word : juce::StringArray::fromTokens (advice, " \n.,;:()\"", ""))
        {
            if (! word.containsChar ('_')) continue;
            word = word.replace ("osc?", "oscA").replace ("flt?", "flt1").replace ("env?", "env1").replace ("lfo?", "lfo1");
            if (cno::findParam (word.toStdString()) < 0) unknown.addIfNotAlreadyThere (word);
        }
        expect (advice.length() > 1000 && unknown.isEmpty(), "the reference's advice on building sounds names only settings that exist"
                                                                 + (unknown.isEmpty() ? juce::String() : " (not " + unknown.joinIntoString (", ") + ")"));

        // what counts as a miss
        assist::Aim aim;
        aim.given = true; aim.attackMs = 5.0; aim.heldDb = 0.0; aim.tailSeconds = 0.3; aim.brighter = 0;
        assist::Heard was, is;
        was.played = is.played = true;
        was.centreHz = is.centreHz = 1000.0;
        is.speakMs = 30.0; is.heldDb = -3.0; is.tailSeconds = 0.5;
        const auto missing = [&] { juce::StringArray all; for (const auto& m : assist::aimMisses (aim, was, is, blank)) all.add (m.what); return all.joinIntoString ("; "); };
        expect (missing().isEmpty(), "a sound near its aim is not a miss" + (missing().isEmpty() ? juce::String() : " (" + missing() + ")"));
        is.speakMs = 300.0; is.heldDb = -30.0; is.tailSeconds = 2.8;
        expect (missing().contains ("starts more slowly") && missing().contains ("dies away under the key") && missing().contains ("rings longer"),
                "one that starts late, dies away and rings on where it was to start at once, hold and stop is three");
        is.speakMs = 5.0; is.heldDb = 0.0; is.tailSeconds = 0.3;
        aim.heldDb = -30.0;
        expect (missing().contains ("holds under the key"), "one that holds where it was to die away is a miss");
        aim.heldDb = 0.0; aim.brighter = 1;
        expect (missing().contains ("no brighter than before"), "one that was to get brighter and did not move is a miss");
        was.root = 36;
        expect (missing().isEmpty(), "brightness is not compared between notes on different keys");
        was.root = is.root; was.startHz = 1000.0; is.startHz = 1400.0;
        expect (missing().isEmpty(), "a note that starts brighter counts as brighter, whatever its average does");
        aim.brighter = 0; is.centreHz = 2500.0;
        expect (missing().isEmpty(), "a sound that got brighter without that being the aim is left alone");
        is.centreHz = 1000.0; aim.given = false; is.tailSeconds = 9.0;
        expect (missing().isEmpty(), "a reply with no aim is held to none");

        // a tail that was to change from the one before: aimed at 0 s ("dry"), any tail too short to
        // be called one is not "only a little less", however long the tail before it was
        aim.given = true; aim.attackMs = 5.0; aim.heldDb = 0.0; aim.brighter = 0; aim.tailSeconds = 0.0;
        was.tailSeconds = 3.0; was.heldDb = 0.0; is.speakMs = 5.0; is.heldDb = 0.0;
        for (const double m : { 0.05, 0.2, 0.35, 0.4 })
        {
            is.tailSeconds = m;
            expect (missing().isEmpty(), "a tail of " + juce::String (m, 2) + " s, from 3 s, meets an aim of 0 s (" + missing() + ")");
        }
        is.tailSeconds = 0.6;
        expect (missing().contains ("rings longer after the key"), "one of 0.6 s rings longer than that aim");
        aim.tailSeconds = 1.0; is.tailSeconds = 2.0;
        expect (missing().contains ("rings on only a little less than before"), "a tail cut from 3 s to 2 s, aimed at 1 s, is only a little less (" + missing() + ")");
        aim.tailSeconds = 6.0; is.tailSeconds = 3.5;
        expect (missing().contains ("rings on only a little longer than before"), "and one lengthened to 3.5 s, aimed at 6 s, only a little longer (" + missing() + ")");

        // a note that dies away under the key both times is held to how long it rings from the
        // strike: "more reverb" on a music box that left the reverb switched off (0 s after the key
        // both times) is a miss, and so is one whose reverb barely moved
        aim.heldDb = was.heldDb = is.heldDb = -40.0;
        aim.tailSeconds = 1.5; was.tailSeconds = is.tailSeconds = 0.0; was.ringSeconds = is.ringSeconds = 0.7;
        expect (missing().contains ("rings on only a little longer than before") && missing().contains ("from the strike"),
                "a music box that was to ring on and rings 0.7 s from the strike as before is a miss (" + missing() + ")");
        is.tailSeconds = 1.2; is.ringSeconds = 2.2;
        expect (missing().isEmpty(), "one that rings 2.2 s from the strike, its reverb on, is not (" + missing() + ")");
        aim.tailSeconds = 0.5; is.tailSeconds = 0.0; is.ringSeconds = 0.7;
        expect (missing().isEmpty(), "an aim of half a second where there was no tail after the key is too loose to hold it to (" + missing() + ")");
        aim.tailSeconds = 1.8; was.tailSeconds = is.tailSeconds = 0.9; was.ringSeconds = is.ringSeconds = 1.9;
        expect (missing().contains ("rings on only a little longer than before"), "and one whose reverb tail stayed at 0.9 s, aimed at twice that, is a miss (" + missing() + ")");
        aim.tailSeconds = 1.5; was.tailSeconds = 3.0; was.ringSeconds = 4.0; is.tailSeconds = 2.5; is.ringSeconds = 3.5;
        expect (missing().contains ("rings on only a little less than before"), "as is one cut from 4 s to 3.5 s from the strike, aimed at half the tail (" + missing() + ")");
        is.tailSeconds = 1.5; is.ringSeconds = 2.5;
        expect (missing().isEmpty(), "but not one cut to 2.5 s (" + missing() + ")");
        aim.heldDb = was.heldDb = is.heldDb = 0.0; was.ringSeconds = is.ringSeconds = 0.0;
        was.tailSeconds = 0.0; is.tailSeconds = 0.3; aim.tailSeconds = 0.3;

        // a change that moves the settings of a module it leaves switched off is sent back: none of it is heard
        {
            assist::Sound off = blank;
            off.values[cno::pid::ReverbOn] = 0.0f; off.values[cno::pid::ReverbMix] = 0.3f; off.values[cno::pid::ReverbDecay] = 2.8f;
            assist::Sound more = off;
            more.values[cno::pid::ReverbMix] = 0.6f; more.values[cno::pid::ReverbDecay] = 5.6f;
            const juce::StringArray unheard = assist::unheardChanges (off.patch, off.values, more.patch, more.values);
            expect (unheard.size() == 1 && unheard[0].contains ("reverb_mix") && unheard[0].contains ("reverb_decay") && unheard[0].contains ("reverb_on is false"),
                    "more reverb on a reverb left switched off is not heard (" + unheard.joinIntoString ("; ") + ")");
            more.values[cno::pid::ReverbOn] = 1.0f;
            expect (assist::unheardChanges (off.patch, off.values, more.patch, more.values).isEmpty(), "switched on with them, they are");
            assist::Sound dry = more;
            dry.values[cno::pid::ReverbOn] = 0.0f; dry.values[cno::pid::ReverbMix] = 0.1f;
            expect (assist::unheardChanges (more.patch, more.values, dry.patch, dry.values).isEmpty(), "and what moves as it is switched off is not counted");
            expect (assist::unheardChanges (off.patch, off.values, off.patch, off.values).isEmpty(), "nothing changed is nothing unheard");
        }

        // a reply that misses its aim is sent back once, with the figures, and held to the aim it gave first
        const auto init = std::find_if (catalog.begin(), catalog.end(), [] (const assist::CatalogEntry& e) { return e.name == "Init"; });
        expect (init != catalog.end(), "the factory bank has the Init these checks start from");
        if (init != catalog.end())
        {
            assist::Sound roomy = init->sound;
            roomy.values[cno::pid::ReverbOn] = 1.0f;
            roomy.values[cno::pid::ReverbDecay] = 4.0f;
            roomy.values[cno::pid::ReverbMix] = 0.4f;
            roomy.values[cno::envParam (0, cno::EnvP::Release)] = 1.5f;

            const auto reply = [] (const char* settings, double tail = 0.2)
            {
                return "{\"aim\": {\"attack_ms\": 5, \"held_db\": 0, \"tail_s\": " + juce::String (tail, 2) + ", \"bright\": \"as it is\"}, "
                       "\"plan\": \"Shorter.\", \"name\": \"Init\", \"category\": \"Pluck\", \"notes\": \"A test.\", \"set\": {" + settings + "}}";
            };

            assist::ScriptedClient script;
            assist::SoundDesigner designer (script, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
            designer.startFrom (roomy);
            const double ringsFor = designer.heard().tailSeconds;                 // (heard as the request starts, before any repair)
            expect (ringsFor > 1.5, "the sound these checks start from rings on after the key (" + juce::String (ringsFor, 1) + " s)");
            script.replies = { reply ("\"env1_release\": 0.1"),                       // the reverb rings on
                               reply ("\"reverb_on\": false", 9.0) };                  // and the repair moves its aim, which is ignored
            const assist::Turn shorter = designer.ask ("much shorter release");
            expect (shorter.ok && shorter.calls == 2 && shorter.repairs == 1 && shorter.missed.isEmpty() && shorter.problems.isEmpty()
                        && near ((float) shorter.aim.tailSeconds, 0.2f, 0.001f) && shorter.heard.tailSeconds < 0.6
                        && designer.sound().values[cno::pid::ReverbOn] < 0.5f,
                    "a reply that leaves the reverb ringing past its aim is sent back, and the repair is held to the first aim ("
                        + juce::String (shorter.heard.tailSeconds, 1) + " s, " + juce::String (shorter.calls) + " calls, missed: " + shorter.missed.joinIntoString ("; ") + ")");
            expect (shorter.repaired.joinIntoString ("\n").contains ("rings longer after the key"), "what it was sent back for is kept for the report");
            if (script.seen.size() >= 2)
                expect (script.seen[0].grammar == assist::replyGrammar (false) && script.seen[1].grammar == assist::replyGrammar (false),
                        "a change to a sound, and its repair, are asked for with the grammar that lets the name be left out");
            if (script.seen.size() >= 2)
                expect (script.seen[1].messages.back().text.contains ("tail_s measures") && script.seen[1].messages.back().text.contains ("the reverb is on")
                            && script.seen[1].messages.back().text.contains ("Repeat the aim you gave"),
                        "the repair request gives the measured figure, the aim, and where the settings behind it stand");

            // a request has one time limit, for its calls and its listening together
            {
                assist::ScriptedClient slow;
                assist::SoundDesigner patient (slow, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                patient.timeLimitSeconds = 1.0;
                patient.startFrom (roomy);
                slow.delayMs = 700;
                slow.replies = { reply ("\"env1_release\": 0.1"), reply ("\"reverb_on\": false") };
                const double begun = juce::Time::getMillisecondCounterHiRes();
                const assist::Turn late = patient.ask ("much shorter release");
                const double took = juce::Time::getMillisecondCounterHiRes() - begun;
                // (no limit on how long it took here: a listening under way is finished first, and under the
                // thread sanitizer that alone takes seconds)
                expect (! late.ok && late.error.contains ("took longer than 1 second") && late.error.contains ("left as it is")
                            && slow.seen.size() <= 2 && (slow.seen.size() < 2 || slow.seen[1].timeLimitMs < 1000),
                        "a request that runs past its time limit is given up on, and its last call gets only what time is left ("
                            + late.error + ", " + juce::String (juce::roundToInt (took)) + " ms, " + juce::String ((int) slow.seen.size()) + " calls)");
                expect (near (patient.sound().values[cno::envParam (0, cno::EnvP::Release)], roomy.values[cno::envParam (0, cno::EnvP::Release)], 1.0e-6f),
                        "... and nothing of it is kept");
            }

            // still off after the one repair: reported, not sent back again
            // (the script hands out its replies by the number of requests it has seen, so each scene starts a new one)
            {
                assist::ScriptedClient again;
                assist::SoundDesigner stubborn (again, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                stubborn.startFrom (roomy);
                again.replies = { reply ("\"env1_release\": 0.1"), reply ("\"env1_release\": 0.05"), reply ("\"reverb_on\": false") };
                const assist::Turn stuck = stubborn.ask ("much shorter release");
                expect (stuck.ok && stuck.calls == 2 && again.seen.size() == 2 && stuck.missed.joinIntoString ("; ").contains ("rings longer after the key"),
                        "a sound that still misses after one repair is kept, and the miss is reported");
            }

            // a route the change leaves with nothing to move goes without a repair; one the reply wrote itself is asked about
            assist::Sound layered = init->sound;
            layered.values[cno::oscParam (1, cno::OscP::On)] = 1.0f;
            layered.patch.matrix.add (cno::ModSrc::Lfo1, cno::oscParam (1, cno::OscP::Level), 0.3f, true);
            layered.values[cno::pid::DelayOn] = 1.0f;
            layered.patch.matrix.add (cno::ModSrc::Macro2, cno::pid::DelayMix, 0.4f, false);
            layered.patch.matrix.add (cno::ModSrc::Macro1, cno::oscParam (0, cno::OscP::Pos), 0.5f, false);
            layered.patch.macroName[0] = "SHAPE";
            layered.patch.macroName[1] = "ECHO";
            layered.patch.notes = "A test. M1 shape, M2 echo.";
            {
                assist::ScriptedClient once;
                assist::SoundDesigner tidy (once, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                tidy.startFrom (layered);
                once.replies = { "{\"plan\": \"One oscillator, dry.\", \"set\": {\"oscB_on\": false, \"delay_on\": false}}" };
                const assist::Turn single = tidy.ask ("only one oscillator, and dry");
                const auto& patch = tidy.sound().patch;
                expect (single.ok && single.calls == 1 && single.repairs == 0 && single.problems.isEmpty() && patch.matrix.count == 1
                            && single.report.changes.joinIntoString ("\n").contains ("lfo1 -> oscB_level: removed"),
                        "routes into an oscillator and an effect the reply switched off are taken out without asking the model again"
                            + (single.problems.isEmpty() ? juce::String() : " (" + single.problems.joinIntoString ("; ") + ")"));
                expect (patch.macroName[0] == "SHAPE" && patch.macroName[1] == "MACRO 2" && patch.notes == "A test. M1 shape.",
                        "the macro that only moved the echo is unnamed again and gone from the notes (\"" + patch.notes + "\")");
            }
            {
                assist::ScriptedClient twice;
                assist::SoundDesigner wobbler (twice, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                wobbler.startFrom (init->sound);
                twice.replies = { "{\"plan\": \"Wobble.\", \"set\": {}, \"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.2, \"bi\": true}]}",
                                  "{\"plan\": \"Filter on.\", \"set\": {\"flt1_on\": true}}" };
                const assist::Turn wobble = wobbler.ask ("a wobble");
                expect (wobble.ok && wobble.calls == 2 && wobble.repairs == 1 && wobbler.sound().patch.matrix.count == 1
                            && wobbler.sound().values[cno::filterParam (0, cno::FltP::On)] > 0.5f,
                        "a route the reply itself wrote into a filter that is off is sent back, so that the filter can be switched on");
            }

            // a sound too quiet to reach the bank's level, even with master_volume at its top, is sent
            // back (a rimshot made as a faint tick); none of the factory sounds is
            {
                assist::ScriptedClient faintly;
                assist::SoundDesigner faint (faintly, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                faint.startFrom (init->sound);
                faintly.replies = { "{\"plan\": \"Almost nothing.\", \"set\": {\"amp_level\": 0.1}}",
                                    "{\"plan\": \"Level back up.\", \"set\": {\"amp_level\": 0.8}}" };
                const assist::Turn quiet = faint.ask ("much quieter");
                const juce::String sentBack = quiet.repaired.joinIntoString ("; ");
                expect (quiet.ok && quiet.calls == 2 && quiet.repairs == 1 && sentBack.contains ("dB quieter than the other sounds")
                            && quiet.problems.isEmpty() && faint.sound().values[cno::pid::AmpLevel] > 0.5f,
                        "a sound too quiet to be levelled up to the others is sent back, and the repair kept (" + sentBack + ")");

                // the rimshot of listening round 2 as ASK made it: the Rim sample and white noise through a
                // band-pass at 3000 Hz, resonance 0.5, cut off after 50 ms ("way too soft")
                {
                    assist::Sound rim = init->sound;
                    rim.patch.category = "Drums";
                    rim.values[cno::oscParam (0, cno::OscP::On)] = 0.0f;
                    rim.values[cno::oscParam (1, cno::OscP::On)] = 1.0f;
                    rim.values[cno::oscParam (1, cno::OscP::Type)] = (float) cno::OscType::Sample;
                    rim.values[cno::oscParam (1, cno::OscP::Level)] = 0.8f;
                    rim.values[cno::oscParam (1, cno::OscP::SmpLoop)] = 0.0f;
                    rim.patch.osc[1].sample = "factory:Rim";
                    rim.values[cno::pid::NoiseOn] = 1.0f;
                    rim.values[cno::pid::NoiseLevel] = 0.4f;
                    rim.values[cno::filterParam (0, cno::FltP::On)] = 1.0f;
                    rim.values[cno::filterParam (0, cno::FltP::Type)] = (float) cno::FilterType::BP24;
                    rim.values[cno::filterParam (0, cno::FltP::Cutoff)] = 3000.0f;
                    rim.values[cno::filterParam (0, cno::FltP::Res)] = 0.5f;
                    rim.values[cno::envParam (0, cno::EnvP::Decay)] = 0.05f;
                    rim.values[cno::envParam (0, cno::EnvP::Sustain)] = 0.0f;
                    rim.values[cno::envParam (0, cno::EnvP::Release)] = 0.01f;
                    const assist::Heard heardRim = hear (host, rim);
                    expect (heardRim.played && ! heardRim.silent && assist::tooQuiet (heardRim, rim).isNotEmpty(),
                            "the faint rimshot of listening round 2 is too quiet (" + juce::String (heardRim.loudDb, 1) + " dB, peaks "
                                + juce::String (heardRim.peakDb, 1) + " dB, master " + juce::String (rim.values[cno::pid::MasterVolume], 1) + " dB)");
                }

                // the factory sounds the bank itself levels nearest the top (a reverse snare, a whoosh): none is
                // too quiet, so a change to one of them is not sent back for a level it came with
                const float top = cno::paramInfo (cno::pid::MasterVolume).max;
                juce::StringArray flagged, nearTop;
                for (const auto& entry : catalog)
                {
                    if (entry.sound.values[cno::pid::MasterVolume] < top - 1.0f) continue;
                    assist::Sound loudest = entry.sound;
                    const assist::Heard h = hear (host, loudest);
                    const juce::String figures = entry.name + " " + juce::String (h.loudDb, 1) + " dB, peaks " + juce::String (h.peakDb, 1) + " dB, master "
                                               + juce::String (loudest.values[cno::pid::MasterVolume], 1);
                    nearTop.add (figures);
                    if (assist::tooQuiet (h, loudest).isNotEmpty()) flagged.add (figures);
                }
                expect (! nearTop.isEmpty() && flagged.isEmpty(), "no factory sound levelled within 1 dB of the top is too quiet ("
                            + (flagged.isEmpty() ? nearTop.joinIntoString ("; ") : "too quiet: " + flagged.joinIntoString ("; ")) + ")");
                assist::Sound plain = init->sound;
                const assist::Heard heardPlain = hear (host, plain);
                expect (plain.values[cno::pid::MasterVolume] < top && assist::tooQuiet (heardPlain, plain).isEmpty(), "nor is Init");
            }

            // names, through a whole request: a word no name may use is sent back once and the new
            // name kept; a name the musician asks for is kept as it is, with no correction; and a
            // change that takes away the sample a name was true of is sent back for its titles
            {
                assist::ScriptedClient naming;
                assist::SoundDesigner namer (naming, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                namer.startNewFrom ("Init");
                naming.replies = { "{\"plan\": \"Soft.\", \"name\": \"Velvet Ensemble\", \"category\": \"Pad\", \"notes\": \"A soft pad.\", \"set\": {\"env1_attack\": 0.3}}",
                                   "{\"plan\": \"Renamed.\", \"name\": \"Velvet Drift\", \"category\": \"Pad\", \"notes\": \"A soft pad.\", \"set\": {}}" };
                const assist::Turn named = namer.ask ("a soft pad");
                expect (named.ok && named.calls == 2 && named.repairs == 1 && named.problems.isEmpty() && namer.hasSound() && namer.sound().patch.name == "Velvet Drift"
                            && named.repaired.joinIntoString ("\n").contains ("\"ensemble\""),
                        "a reply that names its sound \"Velvet Ensemble\" is sent back once, and the new name is kept (" + juce::String (named.repairs) + " corrections, \""
                            + (namer.hasSound() ? namer.sound().patch.name : juce::String()) + "\")");
            }
            {
                assist::ScriptedClient obeying;
                assist::SoundDesigner obedient (obeying, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                obedient.startNewFrom ("Init");
                obeying.replies = { "{\"plan\": \"Dark.\", \"name\": \"Midnight Piano\", \"category\": \"Pad\", \"notes\": \"A soft dark pad.\", \"set\": {\"env1_attack\": 0.3}}" };
                const assist::Turn own = obedient.ask ("a soft dark pad, call it \"Midnight Piano\"");
                expect (own.ok && own.calls == 1 && own.repairs == 0 && own.problems.isEmpty() && obedient.hasSound() && obedient.sound().patch.name == "Midnight Piano",
                        "a name the musician asks for (call it \"Midnight Piano\") is kept without a correction (" + juce::String (own.calls) + " calls, "
                            + juce::String (own.repairs) + " corrections" + (own.error.isNotEmpty() ? ", " + own.error : juce::String()) + ")");
            }
            {
                assist::Sound organ = init->sound;
                organ.values[cno::oscParam (0, cno::OscP::Type)] = (float) cno::OscType::Sample;
                organ.patch.osc[0].sample = "factory:Organ Hall";
                organ.patch.name = "Hall Organ"; organ.patch.category = "Keys"; organ.patch.notes = "A church organ in a hall.";
                assist::ScriptedClient changing;
                assist::SoundDesigner changer (changing, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                changer.startFrom (organ);
                changing.replies = { "{\"plan\": \"A saw.\", \"set\": {\"oscA_type\": \"Wavetable\"}}",
                                     "{\"plan\": \"Renamed.\", \"name\": \"Plain Saw\", \"category\": \"Pad\", \"notes\": \"A plain saw pad.\", \"set\": {}}" };
                const assist::Turn plain = changer.ask ("make it a plain saw pad instead");
                expect (plain.ok && plain.calls == 2 && plain.repairs == 1 && plain.problems.isEmpty() && changer.sound().patch.name == "Plain Saw" && changer.sound().patch.category == "Pad",
                        "a change that takes the organ sample away from \"Hall Organ\" is sent back for its name, notes and category (" + juce::String (plain.repairs)
                            + " corrections, now \"" + changer.sound().patch.name + "\" in " + changer.sound().patch.category + ")");
            }
            // "more reverb" written as a longer decay and a higher mix, with the reverb left off, changed
            // nothing (listening round 2, part B): the reverb is switched on without asking again
            {
                assist::ScriptedClient wetter;
                assist::SoundDesigner roomier (wetter, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
                assist::Sound dry = init->sound;
                dry.values[cno::pid::ReverbOn] = 0.0f;
                dry.values[cno::pid::ReverbDecay] = 1.4f;                         // (as the Simple Pluck of part B had them)
                dry.values[cno::pid::ReverbMix] = 0.12f;
                roomier.startFrom (dry);
                const double dryTail = roomier.heard().tailSeconds;
                wetter.replies = { "{\"plan\": \"More reverb.\", \"set\": {\"reverb_decay\": 2.8, \"reverb_mix\": 0.4}}" };
                const assist::Turn more = roomier.ask ("more reverb");
                expect (more.ok && more.calls == 1 && more.repairs == 0 && roomier.sound().values[cno::pid::ReverbOn] > 0.5f
                            && roomier.sound().patch.fxRack.contains (cno::Fx::Reverb)
                            && more.report.changes.joinIntoString ("\n").contains ("reverb_on: switched on, because the change set reverb_decay, reverb_mix"),
                        "settings a reply moved in a reverb that is off switch the reverb on, without asking the model again ("
                            + more.report.changes.joinIntoString ("; ") + ")");
                expect (more.heard.tailSeconds > dryTail + 0.5, "and the sound rings on longer for it (" + juce::String (dryTail, 1) + " s to "
                                                                    + juce::String (more.heard.tailSeconds, 1) + " s)");
            }
        }

        // ---- switchOnEdited, case by case
        {
            namespace Fx = cno::Fx;
            assist::Sound prior;
            prior.patch.fxRack = cno::FxRack();                                  // distortion, filter, chorus, phaser, delay, reverb, EQ, compressor
            for (int fx = 0; fx < Fx::Count; ++fx) prior.values[cno::fxOnParam (fx)] = 0.0f;
            prior.values[cno::filterParam (1, cno::FltP::On)] = 0.0f;

            assist::Sound now = prior;
            now.values[cno::filterParam (1, cno::FltP::Cutoff)] = 500.0f;
            auto lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (now.values[cno::filterParam (1, cno::FltP::On)] > 0.5f && lines.size() == 1 && lines[0].startsWith ("flt2_on: switched on"),
                    "a filter that is off whose cutoff a change raised is switched on (" + lines.joinIntoString ("; ") + ")");

            now = prior;
            now.values[cno::pid::ReverbMix] = 0.1f;                                 // (from 0.25) "less reverb" on a sound with none
            lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (now.values[cno::pid::ReverbOn] < 0.5f && lines.isEmpty(), "a change that turned a setting of a module that is off down leaves it off");
            now = prior;
            now.values[cno::pid::ReverbDecay] = 5.0f;
            now.values[cno::pid::ReverbMix] = 0.1f;
            lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (now.values[cno::pid::ReverbOn] < 0.5f && lines.isEmpty(), "and so does one that turned one up and another down");

            now = prior;
            now.values[cno::pid::TapeWow] = 0.6f;
            lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (now.values[cno::pid::TapeOn] > 0.5f && now.patch.fxRack.contains (Fx::Tape) && now.patch.fxRack.count == cno::kRackSlots && lines.size() == 1,
                    "an effect outside the rack goes into it, in place of one that is off (" + lines.joinIntoString ("; ") + ")");

            now = prior;
            for (int fx : { Fx::Distortion, Fx::Filter, Fx::Chorus, Fx::Phaser, Fx::Delay, Fx::Reverb, Fx::Eq, Fx::Compressor })
                now.values[cno::fxOnParam (fx)] = 1.0f;
            assist::Sound full = now;
            full.values[cno::pid::TapeWow] = 0.6f;
            lines = assist::switchOnEdited (full.patch, full.values, now.values);
            expect (full.values[cno::pid::TapeOn] < 0.5f && full.patch.fxRack == now.patch.fxRack && lines.isEmpty(),
                    "with every slot holding an effect that is on, there is no room: the effect stays off and the rack as it was");

            assist::Sound on = prior;
            on.values[cno::pid::ReverbOn] = 1.0f;
            now = on;
            now.values[cno::pid::ReverbOn] = 0.0f;
            now.values[cno::pid::ReverbMix] = 0.6f;
            lines = assist::switchOnEdited (now.patch, now.values, on.values);
            expect (now.values[cno::pid::ReverbOn] < 0.5f && lines.isEmpty(), "a module the change switched off itself stays off");

            now = prior;
            now.values[cno::pid::ReverbMix] = 0.6f;
            now.values[cno::pid::ReverbOn] = 1.0f;
            lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (lines.isEmpty(), "one the change switched on is not reported again");

            now = prior;
            lines = assist::switchOnEdited (now.patch, now.values, prior.values);
            expect (lines.isEmpty() && now.patch.fxRack == prior.patch.fxRack, "a change that moves nothing switches nothing on");
        }

        const assist::Heard told = catalog.empty() ? assist::Heard() : [&] { assist::Sound s = catalog.front().sound; return hear (host, s); }();
        expect (told.asText().contains ("attack_ms ") && told.asText().contains ("held_db ") && told.asText().contains ("tail_s ") && told.asText().contains ("bright_hz "),
                "a measurement is told in the words an aim is written in");
    }

    // ---- a sound that takes longer to arrive than the bank's phrase holds a note is levelled on a longer one
    {
        const auto riser = std::find_if (catalog.begin(), catalog.end(), [] (const assist::CatalogEntry& e) { return e.name == "Riser"; });
        expect (riser != catalog.end(), "the factory bank has the Riser this check starts from");
        if (riser != catalog.end())
        {
            assist::Sound slow = riser->sound;
            slow.values[cno::envParam (0, cno::EnvP::Attack)] = 8.0f;                  // the amp envelope: eight seconds to full level
            const assist::Heard heard = hear (host, slow);

            // played for its whole rise, the way it is meant to be used
            float loudest = 0.0f, peak = 0.0f;
            if (heard.played && host.proc.applyState (slow.toVar(), true).isEmpty())
            {
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                std::vector<float> l, r;
                host.proc.reset();
                host.run (8);
                host.noteOn (48, 0.8f);
                host.run ((int) (9.0 * kRate / kBlock), &l, &r);
                host.noteOff (48);
                host.run ((int) (1.0 * kRate / kBlock), &l, &r);

                loudest = juce::Decibels::gainToDecibels (assist::loudness (l, r));
                peak = juce::Decibels::gainToDecibels (measure (l, r).peak);
            }
            expect (slowStart (slow) > 8.0 && slowStart (catalog.front().sound) == 0.0 && heard.played && ! heard.silent
                        && loudest < kTargetLoudness + 1.0f && loudest > kTargetLoudness - 8.0f && peak < kTargetPeak + 0.5f,
                    "a riser with an eight second attack, held to its top, sits at the bank's level (" + juce::String (loudest, 1) + " dB, peaks "
                        + juce::String (peak, 1) + " dB)");
        }
    }

    // ---- a swell filed under a category the bank plays in short notes (Chords, here) is levelled on
    //      held notes too, so held it sits at the bank's level, not far above it; one that speaks at
    //      once is levelled on the short notes alone, exactly as the bank levels such a sound
    {
        const auto init = std::find_if (catalog.begin(), catalog.end(), [] (const assist::CatalogEntry& e) { return e.name == "Init"; });
        expect (init != catalog.end(), "the factory bank has the Init this check starts from");
        if (init != catalog.end())
        {
            assist::Sound swell = init->sound;
            swell.patch.category = "Chords";
            swell.values[cno::envParam (0, cno::EnvP::Attack)] = 0.8f;
            swell.values[cno::envParam (0, cno::EnvP::Sustain)] = 1.0f;
            swell.values[cno::envParam (0, cno::EnvP::Release)] = 0.3f;
            const assist::Heard heard = hear (host, swell);

            // played as a swell is: a chord held for four seconds
            float loudest = 0.0f, peak = 0.0f;
            if (heard.played && host.proc.applyState (swell.toVar(), true).isEmpty())
            {
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                std::vector<float> l, r;
                host.proc.reset();
                host.run (8);
                for (int n : { 48, 55, 60, 64 }) host.noteOn (n, 0.8f);
                host.run ((int) (4.0 * kRate / kBlock), &l, &r);
                for (int n : { 48, 55, 60, 64 }) host.noteOff (n);
                host.run ((int) (1.0 * kRate / kBlock), &l, &r);
                loudest = juce::Decibels::gainToDecibels (assist::loudness (l, r));
                peak = juce::Decibels::gainToDecibels (measure (l, r).peak);
            }
            expect (heard.played && ! heard.silent && loudest < kTargetLoudness + 1.5f && loudest > kTargetLoudness - 3.0f && peak < kTargetPeak + 0.5f
                        && std::abs (heard.loudDb - loudest) < 1.5f,
                    "a Chords sound with a 0.8 s attack, held, sits at the bank's level, and its level reads what it plays at ("
                        + juce::String (loudest, 1) + " dB, peaks " + juce::String (peak, 1) + " dB, read as " + juce::String (heard.loudDb, 1) + " dB)");

            assist::Sound quick = swell;
            quick.values[cno::envParam (0, cno::EnvP::Attack)] = 0.005f;
            hear (host, quick);
            float bankMaster = 99.0f;
            if (host.proc.applyState (quick.toVar(), true).isEmpty())
            {
                host.proc.setValue (cno::pid::MasterVolume, 0.0f);
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                const Audition a = audition (host, "Chords");
                const float wanted = juce::Decibels::gainToDecibels (juce::jmin (juce::Decibels::decibelsToGain (kTargetLoudness) / a.loud,
                                                                                  juce::Decibels::decibelsToGain (kTargetPeak) / a.peak));
                bankMaster = std::round (juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, wanted) * 10.0f) / 10.0f;
            }
            expect (juce::exactlyEqual (quick.values[cno::pid::MasterVolume], bankMaster),
                    "the same sound with a quick attack is levelled as the bank levels a Chords sound (" + juce::String (quick.values[cno::pid::MasterVolume], 1)
                        + " dB, the bank's way " + juce::String (bankMaster, 1) + " dB)");

            // What a sound plays at with the level hear() gave it, as a chord (or, for a Lead, a note) held four seconds.
            const auto heldFor4 = [&host] (const assist::Sound& s, bool chord = true)
            {
                std::pair<float, float> level { 0.0f, 0.0f };           // loudness and peak, dB
                if (! host.proc.applyState (s.toVar(), true).isEmpty())
                    return level;
                const std::vector<int> notes = chord ? std::vector<int> { 48, 55, 60, 64 } : std::vector<int> { 60 };
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                std::vector<float> l, r;
                host.proc.reset();
                host.run (8);
                for (int n : notes) host.noteOn (n, 0.8f);
                host.run ((int) (4.0 * kRate / kBlock), &l, &r);
                for (int n : notes) host.noteOff (n);
                host.run ((int) (1.0 * kRate / kBlock), &l, &r);
                level.first = juce::Decibels::gainToDecibels (assist::loudness (l, r));
                level.second = juce::Decibels::gainToDecibels (measure (l, r).peak);
                return level;
            };
            // The level the bank's own way gives a sound: its category's phrase alone.
            const auto bankWay = [&host] (const assist::Sound& s)
            {
                if (! host.proc.applyState (s.toVar(), true).isEmpty())
                    return 99.0f;
                host.proc.setValue (cno::pid::MasterVolume, 0.0f);
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                const Audition a = audition (host, s.patch.category);
                const float wanted = juce::Decibels::gainToDecibels (juce::jmin (juce::Decibels::decibelsToGain (kTargetLoudness) / a.loud,
                                                                                  juce::Decibels::decibelsToGain (kTargetPeak) / a.peak));
                return std::round (juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, wanted) * 10.0f) / 10.0f;
            };

            // a note that starts after the short notes are let go (the amp envelope waits half a
            // second, or rises late on a bent attack) is silent on them: it is heard on the held
            // notes and levelled there, not refused as a sound that is silent
            for (const bool bent : { false, true })
            {
                assist::Sound late = swell;
                late.values[cno::envParam (0, cno::EnvP::Delay)] = bent ? 0.0f : 0.5f;
                late.values[cno::envParam (0, cno::EnvP::Attack)] = bent ? 1.5f : 0.05f;
                late.values[cno::envParam (0, cno::EnvP::AtkCurve)] = bent ? 1.0f : 0.0f;
                const assist::Heard heardLate = hear (host, late);
                const auto [loud, top] = heardLate.played && ! heardLate.silent ? heldFor4 (late) : std::pair<float, float> { -99.0f, -99.0f };
                expect (heardLate.played && ! heardLate.silent && heardLate.finite && loud < kTargetLoudness + 1.5f && loud > kTargetLoudness - 3.0f && top < kTargetPeak + 0.5f,
                        juce::String ("a Chords sound that ") + (bent ? "rises late on a bent 1.5 s attack" : "starts half a second after the key")
                            + " is heard, and held it sits at the bank's level (" + (heardLate.silent ? heardLate.asText() : juce::String (loud, 1) + " dB, peaks " + juce::String (top, 1) + " dB") + ")");
            }
            {
                assist::Sound nothing = swell;                          // (a sound that makes none: still silent, however it is played)
                for (int o = 0; o < cno::kNumOscs; ++o) nothing.values[cno::oscParam (o, cno::OscP::On)] = 0.0f;
                nothing.values[cno::pid::SubOn] = 0.0f;
                nothing.values[cno::pid::NoiseOn] = 0.0f;
                const assist::Heard none = hear (host, nothing);
                expect (none.played && none.silent, "a Chords sound with a 0.8 s attack and nothing switched on is still called silent");
            }

            // a swell that no envelope makes: an LFO that runs once (One Shot) with the swell shape, or
            // one that starts late, into the level or a filter. It is levelled on held notes too
            const auto lfoSwell = [&swell] (const char* category, int dest, float base, float depth, bool oneShot)
            {
                assist::Sound s = swell;
                s.patch.category = category;
                s.values[cno::envParam (0, cno::EnvP::Attack)] = 0.001f;
                s.values[cno::lfoParam (0, cno::LfoP::Mode)] = (float) (oneShot ? cno::LfoMode::OneShot : cno::LfoMode::Trigger);
                s.values[cno::lfoParam (0, cno::LfoP::Sync)] = 0.0f;
                s.values[cno::lfoParam (0, cno::LfoP::Rate)] = oneShot ? 1.0f : 0.25f;
                s.values[cno::lfoParam (0, cno::LfoP::Delay)] = oneShot ? 0.0f : 1.0f;
                if (oneShot) s.patch.lfos.shape[0] = cno::LfoShape::attackSwell();
                s.values[dest] = base;
                s.patch.matrix.add (cno::ModSrc::Lfo1, dest, depth, false);
                return s;
            };
            const int cutoff = cno::filterParam (0, cno::FltP::Cutoff);
            struct Swell { const char* what; assist::Sound sound; };
            std::vector<Swell> swells { { "a Chords sound whose level an LFO swells once, over a second", lfoSwell ("Chords", cno::pid::AmpLevel, 0.05f, 0.95f, true) },
                                        { "a Lead whose level an LFO swells once, over a second", lfoSwell ("Lead", cno::pid::AmpLevel, 0.05f, 0.95f, true) },
                                        { "a Chords sound whose level an LFO raises from a second after the key", lfoSwell ("Chords", cno::pid::AmpLevel, 0.1f, 0.9f, false) },
                                        { "a Chords sound whose filter an LFO opens once, over a second", lfoSwell ("Chords", cutoff, 100.0f, 0.6f, true) } };
            swells.back().sound.values[cno::filterParam (0, cno::FltP::On)] = 1.0f;
            for (auto& s : swells)
            {
                const assist::Heard heardSwell = hear (host, s.sound);
                const auto [loud, top] = heldFor4 (s.sound, s.sound.patch.category != "Lead");
                expect (heardSwell.played && ! heardSwell.silent && loud < kTargetLoudness + 1.5f && loud > kTargetLoudness - 3.0f && top < kTargetPeak + 0.5f
                            && std::abs (heardSwell.loudDb - loud) < 1.5f,
                        juce::String (s.what) + ", held, sits at the bank's level, and its level reads what it plays at (" + juce::String (loud, 1) + " dB, peaks "
                            + juce::String (top, 1) + " dB, read as " + juce::String (heardSwell.loudDb, 1) + " dB, master " + juce::String (s.sound.values[cno::pid::MasterVolume], 1) + " dB)");
            }

            // ... and nothing else moves: a Lead whose vibrato comes in late (an LFO into pitch alone,
            // as on fourteen of the bank's leads) cannot swell, and is levelled as the bank levels it
            {
                assist::Sound vibrato = swell;
                vibrato.patch.category = "Lead";
                vibrato.values[cno::envParam (0, cno::EnvP::Attack)] = 0.005f;
                vibrato.values[cno::lfoParam (2, cno::LfoP::Mode)] = (float) cno::LfoMode::Trigger;
                vibrato.values[cno::lfoParam (2, cno::LfoP::Sync)] = 0.0f;
                vibrato.values[cno::lfoParam (2, cno::LfoP::Rate)] = 5.5f;
                vibrato.values[cno::lfoParam (2, cno::LfoP::Delay)] = 0.5f;
                vibrato.values[cno::lfoParam (2, cno::LfoP::Fade)] = 0.3f;
                vibrato.patch.matrix.add (cno::ModSrc::Lfo3, cno::oscParam (0, cno::OscP::Fine), 0.09f, true);
                const float bank = bankWay (vibrato);
                hear (host, vibrato);
                expect (juce::exactlyEqual (vibrato.values[cno::pid::MasterVolume], bank),
                        "a Lead with a vibrato that comes in late is levelled as the bank levels a Lead (" + juce::String (vibrato.values[cno::pid::MasterVolume], 1)
                            + " dB, the bank's way " + juce::String (bank, 1) + " dB)");
            }
            // (the bank's own two short-note sounds with a late or one-shot LFO into a level)
            for (const char* name : { "Tremble Pluck", "Clap" })
            {
                const auto entry = std::find_if (catalog.begin(), catalog.end(), [name] (const assist::CatalogEntry& e) { return e.name == name; });
                expect (entry != catalog.end(), juce::String ("the factory bank has ") + name);
                if (entry == catalog.end()) continue;
                assist::Sound s = entry->sound;
                const float bank = bankWay (s);
                hear (host, s);
                expect (juce::exactlyEqual (s.values[cno::pid::MasterVolume], bank),
                        juce::String (name) + " is levelled as the bank levels it (" + juce::String (s.values[cno::pid::MasterVolume], 1) + " dB, the bank's way "
                            + juce::String (bank, 1) + " dB)");
            }
        }
    }

    // ---- the engine alone (what the plug-in listens with, in the background) plays what the whole plug-in plays
    {
        assist::EnginePlayer alone;
        int compared = 0;
        float master = 0.0f, level = 0.0f, peak = 0.0f, difference = 0.0f;
        double centre = 0.0, speak = 0.0;
        for (size_t i = 0; i < catalog.size(); i += 9)
        {
            assist::Sound viaPlugin = catalog[i].sound, viaEngine = catalog[i].sound;
            const assist::Heard a = hear (host, viaPlugin), b = hear (alone, viaEngine);
            if (! a.played || ! b.played || a.silent != b.silent)
            {
                expect (false, catalog[i].name + " plays on both");
                continue;
            }
            ++compared;
            master = juce::jmax (master, std::abs (viaPlugin.values[cno::pid::MasterVolume] - viaEngine.values[cno::pid::MasterVolume]));
            level = juce::jmax (level, std::abs (a.loudDb - b.loudDb));
            peak = juce::jmax (peak, std::abs (a.peakDb - b.peakDb));
            centre = juce::jmax (centre, std::abs (a.centreHz - b.centreHz) / juce::jmax (1.0, a.centreHz));
            speak = juce::jmax (speak, std::abs (a.speakMs - b.speakMs));

            // the same note, sample by sample
            std::vector<float> l1, r1, l2, r2;
            for (assist::Player* player : { static_cast<assist::Player*> (&host), static_cast<assist::Player*> (&alone) })
            {
                auto& l = player == &host ? l1 : l2;
                auto& r = player == &host ? r1 : r2;
                player->load (player == &host ? viaPlugin : viaEngine);
                player->reset();
                player->run (8);
                player->noteOn (55, 0.8f);
                player->run (120, &l, &r);
                player->noteOff (55);
                player->run (40, &l, &r);
            }
            for (size_t k = 0; k < l1.size() && k < l2.size(); ++k)
                difference = juce::jmax (difference, std::abs (l1[k] - l2[k]), std::abs (r1[k] - r2[k]));
        }
        expect (compared >= 15 && master <= 0.1001f && level < 0.1f && peak < 0.1f && centre < 0.01 && speak < 1.0,
                juce::String (compared) + " factory sounds are levelled and measured the same by both: master volume within " + juce::String (master, 2)
                    + " dB, level within " + juce::String (level, 3) + " dB, peaks within " + juce::String (peak, 3) + " dB");
        expect (difference == 0.0f, "and a note comes out of both the same, sample for sample (largest difference "
                                        + juce::String (juce::Decibels::gainToDecibels (difference, -200.0f), 0) + " dB)");
    }

    // ---- the model's program: how it is started, and which state it is said to be in
    {
        using State = assist::ModelServer::State;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-check-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));

        // the options are the script's own, so the two start the same server
        {
            // made-up whole paths with no space in them (the command line below is split at spaces);
            // on Windows a path needs a drive letter to be whole, or JUCE's File fails a check
            const auto somewhere = [] (const juce::String& rest)
            {
               #if JUCE_WINDOWS
                return juce::File ("C:\\somewhere\\" + rest.replaceCharacter ('/', '\\'));
               #else
                return juce::File ("/somewhere/" + rest);
               #endif
            };
            assist::ModelServer::Config config;
            config.program = somewhere ("llama-server");
            config.model = somewhere ("model.gguf");
            config.pidFile = somewhere ("run/cnoidal-ai-server.pid");
            const juce::String script = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("scripts/ai-server.sh").loadFileAsString();
            const juce::String line = script.fromFirstOccurrenceOf ("nohup llama-server", false, false).upToFirstOccurrenceOf (">", false, false)
                                            .replace ("\\\n", " ").replace ("\"$MODEL\"", config.model.getFullPathName())
                                            .replace ("\"$PORT\"", juce::String (config.port)).replace ("\"$CONTEXT\"", juce::String (config.context))
                                            .replace ("\"$SLEEP_AFTER\"", juce::String (config.idleSeconds))
                                            .replace ("\"$KEYFILE\"", config.keyFile().getFullPathName())
                                            .replace ("\"$RUN/Reads\"", config.readsFolder().getFullPathName());
            juce::StringArray words;
            words.addTokens (line, " \t\n", {});
            words.removeEmptyStrings();
            words.insert (0, config.program.getFullPathName());      // (on Windows these paths start with a drive letter)
            expect (script.isNotEmpty() && words.size() > 10 && words == config.command(), "START runs the model's program with the options scripts/ai-server.sh uses");
            expect (script.contains ("CNOIDAL_AI_PORT:-" + juce::String (config.port) + "}") && script.contains ("CNOIDAL_AI_CONTEXT:-" + juce::String (config.context) + "}")
                        && script.contains ("CNOIDAL_AI_IDLE_SECONDS:-" + juce::String (config.idleSeconds) + "}"),
                    "on the same port, with the same room for text, letting go of the model after the same time without a request");
            config.idleSeconds = 0;
            const juce::StringArray never = config.command();
            expect (never.size() == words.size() - 2 && ! never.contains ("--sleep-idle-seconds"), "told never to let go of the model, START leaves that option out");
            expect (words.contains ("--api-key-file") && words[words.indexOf ("--api-key-file") + 1] == config.pidFile.getSiblingFile ("cnoidal-ai-server.key").getFullPathName(),
                    "and both give it a key in a file beside the process file");
        }

        // Only a development build lets the environment choose the program START runs, the model
        // file it gives it to read or how much room for text it asks for: in the product, whatever
        // can set a variable for the host could otherwise choose them. These tools are a development
        // build, so what the product leaves out cannot run here: the code is read instead.
        {
            const juce::String code = juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Source/Assist/ModelServer.cpp").loadFileAsString();
            juce::StringArray ungated;
            for (const char* name : { "CNOIDAL_AI_SERVER", "CNOIDAL_AI_MODEL", "CNOIDAL_AI_CONTEXT" })
            {
                const juce::String quoted = juce::String (name).quoted();
                const int at = code.indexOf (quoted);
                const juce::String before = code.substring (0, at);
                const int gate = before.lastIndexOf ("#if CNOIDAL_DEVELOPMENT");
                if (at < 0 || gate < 0 || before.substring (gate).contains ("#endif") || before.substring (gate).contains ("#else")
                    || code.indexOf (at + 1, quoted) >= 0)
                    ungated.add (name);
            }
            expect (code.contains ("Config::fromEnvironment()") && ungated.isEmpty(),
                    "only a development build reads the model's program, its model file and its room for text from the environment"
                        + (ungated.isEmpty() ? juce::String() : " (not so: " + ungated.joinIntoString (", ") + ")"));
        }

        if (! assist::ModelServer::canStart()) std::cout << "SKIP  START with a stand-in model: this system cannot start the model's program" << std::endl;
        if (assist::ModelServer::canStart())
        {
            auto config = standInModel (folder);
            {
                auto nothing = config;
                nothing.program = folder.getChildFile ("no-such-program");
                assist::ModelServer missing (nothing);
                expect (missing.check().state == State::notInstalled, "with no program to run the model, it is said to be not installed");
                nothing = config;
                nothing.model = folder.getChildFile ("no-such-model.gguf");
                assist::ModelServer noModel (nothing);
                expect (noModel.check().state == State::noModel && noModel.check().detail == nothing.model.getFullPathName(), "with no model file, it says which file it looked for");
            }
            {
                // a stand-in that takes the options and never answers, like a model that is still loading
                assist::ModelServer server (config);
                expect (server.check().state == State::stopped, "with both in place and nothing running, it is stopped");
                const juce::String error = server.start();
                const auto started = server.check();
                expect (error.isEmpty() && started.state == State::loading && started.pid > 0 && started.canStop && config.pidFile.existsAsFile()
                            && started.idleSeconds == config.idleSeconds,
                        "START runs it, and it counts as loading until it answers" + (error.isEmpty() ? juce::String() : " (" + error + ")"));
                expect (server.start().isEmpty() && server.check().pid == started.pid, "START again leaves the one that is running alone");
                const juce::String stopError = server.stop();
                expect (stopError.isEmpty() && server.check().state == State::stopped && ! config.pidFile.existsAsFile(), "STOP ends it" + (stopError.isEmpty() ? juce::String() : " (" + stopError + ")"));
            }
            {
                // one that gives up by itself
                assist::ModelServer server (standInModel (folder, "echo 'error: failed to load the model'\nexit 3"));
                server.start();
                assist::ModelServer::Status status;
                for (int waited = 0; waited < test::timeLimit (5000.0); waited += 50)
                {
                    status = server.check();
                    if (status.state != State::loading) break;
                    juce::Thread::sleep (50);
                }
                expect (status.state == State::failed && status.detail.contains ("failed to load the model"), "a program that ends by itself is reported as failed, with the last thing it said");
                server.stop();
                expect (server.check().state == State::stopped, "and STOP clears that");
            }
        }
        folder.deleteRecursively();
    }

    // ---- a session: the conversation on a thread of its own, as the ASK page uses it
    {
        using Kind = assist::Session::Entry::Kind;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-session-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        assist::Session session (host.proc.presets);
        auto script = std::make_unique<assist::ScriptedClient>();
        auto* replies = script.get();
        replies->replies = { prepared::start, prepared::pad, prepared::brighter, prepared::longerTail };
        session.useForTests (std::move (script), standInModel (folder));

        std::optional<assist::Sound> got;
        juce::StringArray steps, loaded;                // the undo steps begun, and every sound handed over
        session.onSound = [&] (const assist::Sound& sound, const juce::String& step, bool sameStep)
        {
            got = sound;
            loaded.add (sound.patch.name + (sameStep ? " (same step)" : ""));
            if (! sameStep)
                steps.add (step);
        };

        const assist::Sound init = catalog.front().sound;
        const juce::String startName = prepared::startName;
        replies->delayMs = 300;                         // (the starting sound is handed over while the changes are "written")
        expect (session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, init), "a session takes a request");
        expect (! session.ask ("and another", assist::Session::Mode::newSound, init), "and only one at a time");
        bool playingShown = false;
        waitWhileWorking ([&]
        {
            playingShown = playingShown || session.view().playing == startName;
            return ! session.view().busy;
        }, test::timeLimit (20000.0));
        expect (waitUntilIdle (session), "it finishes");
        replies->delayMs = 0;

        auto view = session.view();
        expect (steps.size() == 1 && steps[0] == "Ask: warm pad that opens slowly" && got.has_value() && got->patch.name == "Slow Harbour",
                "the finished sound is handed over on the message thread, with a name for the undo step");
        expect (loaded.joinIntoString (", ") == startName + ", Slow Harbour (same step)" && playingShown && view.playing.isEmpty(),
                "the starting sound is handed over first, as soon as it is chosen, and the finished sound replaces it in the same step ("
                    + loaded.joinIntoString (", ") + ")");
        expect (view.log.size() == 2 && view.log[0].kind == Kind::request && view.log[1].kind == Kind::reply && view.log[1].startedFrom == startName
                    && view.log[1].text.startsWith ("Slowed the attack") && view.log[1].repairs == 0 && view.log[1].problems.isEmpty() && ! view.busy,
                "the conversation holds the request and the reply: where it began and what the model says it did");
        bool levelListed = false, attackListed = false, routeListed = false;
        for (const auto& c : view.changes)
        {
            levelListed = levelListed || (c.kind == assist::Change::Kind::Setting && c.param == cno::pid::MasterVolume);
            attackListed = attackListed || (c.kind == assist::Change::Kind::Setting && c.param == cno::envParam (0, cno::EnvP::Attack) && c.before != c.after);
            routeListed = routeListed || (c.kind == assist::Change::Kind::Route && c.source == cno::ModSrc::Env2);
        }
        expect ((int) view.changes.size() == view.log[1].changes && attackListed && routeListed && ! levelListed,
                "what changed is listed against the sound it began from (" + juce::String ((int) view.changes.size()) + " changes), without the level, which is set by measurement");
        expect (view.heard.played && ! view.heard.silent && view.heardName == "Slow Harbour" && view.heard.speakMs > 300.0,
                "and the sound's measurements are there to show (speaks after " + juce::String (juce::roundToInt (view.heard.speakMs)) + " ms)");

        if (got.has_value())
        {
            // a change to that very sound
            expect (session.ask ("brighter", assist::Session::Mode::changeSound, *got) && waitUntilIdle (session) && steps.size() == 2, "a follow-up is a second step");
            expect (replies->seen.size() == 3 && replies->seen.back().messages.back().text.contains ("- warm pad that opens slowly")
                        && replies->seen.back().messages.back().text.contains ("\"brighter\""),
                    "and the model is told what was asked for before");

            // the same sound after it was changed by hand: still that conversation, and the hand's change is kept
            assist::Sound byHand = *got;
            byHand.values[cno::pid::ReverbMix] = 0.11f;
            replies->delayMs = 300;
            expect (session.ask ("less reverb, longer tail", assist::Session::Mode::changeSound, byHand), "a request about a sound that was changed by hand since");
            bool listening = false, writing = false;
            waitWhileWorking ([&]
            {
                view = session.view();
                if (! view.busy) return true;
                listening = listening || view.stage == "listen";
                writing = view.stage == "write";
                return writing;
            }, test::timeLimit (20000.0));
            expect (listening && writing, "while it works the session says what it is doing: playing the sound it was given, then writing");
            expect (waitUntilIdle (session) && steps.size() == 3 && got->patch.name == "Slow Harbour" && near (got->values[cno::pid::ReverbMix], 0.11f, 1.0e-3f)
                        && replies->seen.back().messages.back().text.contains ("- brighter"),
                    "starts from the sound as it is now, and still knows the earlier requests");

            // called off: nothing is handed over
            replies->replies.push_back (prepared::longerTail);
            replies->delayMs = 800;
            session.ask ("something else", assist::Session::Mode::changeSound, *got);
            pump (120);
            session.cancel();
            expect (waitUntilIdle (session) && steps.size() == 3 && session.view().log.back().kind == Kind::note && session.view().log.back().text.startsWith ("Cancelled"),
                    "a request that is cancelled hands nothing over and says so");

            // a model that has nothing to say
            replies->delayMs = 0;
            replies->replies.clear();
            replies->seen.clear();
            session.ask ("and again", assist::Session::Mode::changeSound, *got);
            expect (waitUntilIdle (session) && steps.size() == 3 && session.view().log.back().kind == Kind::error, "a request that fails hands nothing over and says why");

            // a model whose sound cannot be heard, however often it is asked to put that right
            {
                const char* const silence = "{\"plan\": \"Switched every source off.\", "
                                            "\"set\": {\"oscA_on\": false, \"oscB_on\": false, \"oscC_on\": false, \"sub_on\": false, \"noise_on\": false}}";
                replies->replies = { silence, silence, silence, silence, silence };
                replies->seen.clear();
                session.ask ("take everything out", assist::Session::Mode::changeSound, *got);
                const bool idle = waitUntilIdle (session);
                const auto last = session.view().log.back();
                expect (idle && steps.size() == 3 && last.kind == Kind::error && last.text.contains ("was not loaded") && last.text.contains ("silent"),
                        "a sound that plays as silence is not handed over, and the conversation says why (" + last.text + ")");
                expect (replies->seen.size() == 3 && replies->seen.back().messages.back().text.contains ("silent"),
                        "... after the model was asked twice to put it right (" + juce::String ((int) replies->seen.size()) + " replies were used)");

                replies->replies = { prepared::longerTail };
                replies->seen.clear();
                session.ask ("longer tail", assist::Session::Mode::changeSound, *got);
                expect (waitUntilIdle (session) && steps.size() == 4 && got->patch.name == "Slow Harbour" && ! replies->seen.back().messages.back().text.contains ("take everything out"),
                        "... and the next request goes on from the sound in the synth, not from the silent one");
            }

            // the sound in the synth is changed while a request is on its way
            {
                using Mode = assist::Session::Mode;
                juce::int64 revision = 7;
                session.soundRevision = [&revision] { return revision; };
                const int before = steps.size();
                const auto askSlowly = [&] (const char* request)
                {
                    replies->replies = { prepared::longerTail };
                    replies->seen.clear();
                    replies->delayMs = 300;
                    const bool taken = session.ask (request, Mode::changeSound, *got);
                    pump (100);
                    return taken;
                };

                askSlowly ("more hall");
                expect (waitUntilIdle (session) && steps.size() == before + 1 && ! session.view().held, "with the synth's sound as it was, the finished sound is loaded at once");

                askSlowly ("more hall still");
                ++revision;                                             // a knob is turned, a preset chosen, a project's state comes back
                bool idle = waitUntilIdle (session);
                auto now = session.view();
                expect (idle && steps.size() == before + 1 && now.held && now.heldName == "Slow Harbour" && now.log.back().kind == Kind::note
                            && now.log.back().text.contains ("LOAD IT") && now.log[now.log.size() - 2].kind == Kind::reply,
                        "with the synth's sound changed meanwhile, the finished sound is held: not loaded, and the conversation says so");
                session.loadHeld();
                expect (steps.size() == before + 2 && steps[steps.size() - 1] == "Ask: more hall still" && ! session.view().held, "LOAD IT puts it in the synth, as one step to undo");
                session.loadHeld();
                expect (steps.size() == before + 2, "... once");

                askSlowly ("and more");
                ++revision;
                idle = waitUntilIdle (session);
                expect (idle && session.view().held, "(held again)");
                session.keepMine();
                now = session.view();
                expect (steps.size() == before + 2 && ! now.held && now.log.back().kind == Kind::note && now.log.back().text.startsWith ("Kept"),
                        "KEEP MINE drops it and leaves the synth alone");
                session.loadHeld();
                expect (steps.size() == before + 2, "... for good");

                askSlowly ("and more");
                ++revision;
                idle = waitUntilIdle (session);
                expect (idle && session.view().held, "(held a third time)");
                const bool taken = askSlowly ("something else");
                expect (taken && ! session.view().held, "asking for something else leaves a held sound behind");
                expect (waitUntilIdle (session) && steps.size() == before + 3 && ! session.view().held, "... and that request's own sound is loaded as usual");

                // a new sound's starting sound goes in at once, and is the synth's sound from then on
                juce::String startedAs;
                const auto startGoesIn = [&]
                {
                    return waitWhileWorking ([&]
                    {
                        const auto v = session.view();
                        startedAs = v.playing;
                        return v.playing.isNotEmpty() && v.playing == v.candidateChosen;
                    }, test::timeLimit (20000.0));
                };
                {
                    replies->replies = { prepared::start, prepared::pad };
                    replies->seen.clear();
                    replies->delayMs = 300;
                    const int stepsBefore = steps.size();
                    session.ask ("warm pad, once more", Mode::newSound, *got);
                    const bool startIn = startGoesIn();
                    ++revision;                                         // a knob turned on the starting sound while the changes are written
                    idle = waitUntilIdle (session);
                    now = session.view();
                    expect (startIn && idle && steps.size() == stepsBefore + 1 && now.held && now.heldName == "Slow Harbour",
                            "a starting sound changed by hand while the changes are written is not replaced: the finished sound is held");
                    session.keepMine();
                }
                {
                    replies->replies = { prepared::start, prepared::pad };
                    replies->seen.clear();
                    replies->delayMs = 800;
                    session.ask ("warm pad, called off", Mode::newSound, *got);
                    const bool startIn = startGoesIn();
                    session.cancel();
                    idle = waitUntilIdle (session);
                    const auto last = session.view().log.back();
                    expect (startIn && idle && last.kind == Kind::note && last.text.contains ("The starting sound, " + startedAs + ", stays in the synth"),
                            "a new sound called off after its starting sound went in says that sound stays, and how to go back (" + last.text + ")");
                }
                replies->delayMs = 0;
                session.soundRevision = nullptr;                        // (`revision` is about to go)
            }

            // a long conversation about one sound: the model is told the most recent requests, not all of them
            {
                for (int i = 1; i <= 14; ++i)
                {
                    replies->replies = { prepared::brighter };
                    replies->seen.clear();
                    session.ask ("brighter, step " + juce::String (i), assist::Session::Mode::changeSound, *got);
                    waitUntilIdle (session);
                }
                const juce::String last = replies->seen.empty() ? juce::String() : replies->seen.back().messages.back().text;
                const juce::String earlier = last.fromFirstOccurrenceOf ("earlier in this conversation", false, false);
                int listed = 0;
                for (const auto& line : juce::StringArray::fromLines (earlier))
                    listed += line.startsWith ("- ") ? 1 : 0;
                expect (listed == assist::SoundDesigner::kMaxEarlier && earlier.contains ("- brighter, step 13\n") && ! earlier.contains ("- brighter, step 1\n"),
                        "after many requests about one sound the model is told the last " + juce::String (assist::SoundDesigner::kMaxEarlier) + " of them ("
                            + juce::String (listed) + " were listed)");
            }
        }
        folder.deleteRecursively();
    }

    // ---- a session closed while its first request is still reading the factory sounds: its thread
    //      stops reading and has ended before the session is gone, so the model is never asked.
    //      (It used to read all 510 to the end, and the session waited 30 s for it and then went
    //      anyway: on a machine slow enough, the thread ran on in a session that was no more.)
    {
        struct Counting final : assist::ModelClient
        {
            explicit Counting (std::atomic<int>& n) : asked (n) {}
            assist::ModelReply complete (const assist::ModelRequest&, const OnText&) override
            {
                ++asked;
                assist::ModelReply reply;
                reply.cancelled = true;
                reply.error = "Cancelled.";
                return reply;
            }
            juce::String name() const override          { return "counts what it is asked"; }
            std::atomic<int>& asked;
        };
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-closing-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        const assist::Sound init = catalog.front().sound;
        bool neverAsked = false, reached = true;
        int tries = 0;
        // (closed a moment too late, the thread has read them all and asks: so up to five tries)
        for (; tries < 5 && ! neverAsked && reached; ++tries)
        {
            std::atomic<int> asked { 0 };
            {
                // The thread's first step with a request is to take back an earlier CANCEL of the
                // client's: so the client is cancelled here, and when it no longer is, the thread
                // has the request and is about to read the factory sounds. (The session's stage
                // says "prepare" from the moment it is asked, before its thread has seen anything.)
                auto counting = std::make_unique<Counting> (asked);
                const Counting* const client = counting.get();
                counting->cancel();
                assist::Session closing (host.proc.presets);
                closing.useForTests (std::move (counting), standInModel (folder));
                closing.ask ("warm pad", assist::Session::Mode::newSound, init);
                reached = waitWhileWorking ([client] { return ! client->isCancelled(); }, test::timeLimit (20000.0), [] { juce::Thread::sleep (1); });
            }
            neverAsked = asked.load() == 0;
        }
        folder.deleteRecursively();
        expect (reached && neverAsked, "a session closed while it reads the factory sounds stops reading them, and never asks the model ("
                                           + juce::String (tries) + (tries == 1 ? " try" : " tries") + (reached ? "" : ", the request never began") + ")");
    }

    // ---- STOP while another Cnoidal is using the model too
    if (! assist::ModelServer::canStart()) std::cout << "SKIP  STOP while another Cnoidal uses the model: this system cannot start the model's program" << std::endl;
    if (assist::ModelServer::canStart())
    {
        using Kind = assist::Session::Entry::Kind;
        using State = assist::ModelServer::State;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-stop-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        const auto config = standInModel (folder, "exec sleep 300");
        assist::Session session (host.proc.presets);
        session.useForTests (std::make_unique<assist::ScriptedClient>(), config);
        session.watchModel (true);
        session.startModel();
        const auto until = [&] (const std::function<bool (const assist::Session::View&)>& done)
        {
            return waitWhileWorking ([&] { return done (session.view()); }, test::timeLimit (10000.0), [] { pump (20); });
        };
        expect (until ([] (const auto& v) { return v.modelKnown && v.model.state == State::loading; }), "(START runs a stand-in that never answers)");

        assist::ModelServer elsewhere (config);                         // another window, using the same model
        elsewhere.holdLease();
        session.stopModel();
        until ([] (const auto& v) { return v.stopNeedsConfirm; });      // (its answer, then time for a stop that should not happen)
        pump (300);
        auto view = session.view();
        expect (view.stopNeedsConfirm && view.log.back().kind == Kind::note && view.log.back().text.contains ("STOP FOR ALL") && elsewhere.check().state == State::loading,
                "STOP while another Cnoidal is using the model says so, and stops nothing yet");
        session.stopModel (true);
        expect (waitUntilIdle (session) && elsewhere.check().state == State::stopped && ! session.view().stopNeedsConfirm, "STOP FOR ALL stops it");
        elsewhere.leave();
        folder.deleteRecursively();
    }

    // ---- CANCEL reaches a request wherever it is: waiting behind START, or being played and measured
    if (! assist::ModelServer::canStart()) std::cout << "SKIP  CANCEL behind START: this system cannot start the model's program" << std::endl;
    if (assist::ModelServer::canStart())
    {
        using Kind = assist::Session::Entry::Kind;
        using State = assist::ModelServer::State;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-cancel-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        auto script = std::make_unique<assist::ScriptedClient>();
        auto* replies = script.get();
        assist::Session session (host.proc.presets);
        session.useForTests (std::move (script), standInModel (folder, "exec sleep 300"));
        session.watchModel (true);
        const auto until = [&] (const std::function<bool (const assist::Session::View&)>& done, int ms = 10000)
        {
            return waitWhileWorking ([&] { return done (session.view()); }, test::timeLimit (ms), [] { pump (10); });
        };

        // waiting behind a START that is still loading the model
        session.startModel();
        expect (until ([] (const auto& v) { return v.modelKnown && v.model.state == State::loading && v.modelBusy; }), "(START is loading a stand-in that never answers)");
        session.ask ("warm pad", assist::Session::Mode::newSound, catalog.front().sound);
        pump (100);
        const double cancelledAt = juce::Time::getMillisecondCounterHiRes();
        session.cancel();
        const bool gone = until ([] (const auto& v) { return ! v.busy; }, 1000);
        const double took = juce::Time::getMillisecondCounterHiRes() - cancelledAt;
        auto view = session.view();
        expect (gone && took < test::timeLimit (500.0) && view.log.back().kind == Kind::note && view.log.back().text.startsWith ("Cancelled") && view.modelBusy,
                "CANCEL on a request waiting behind START takes it back at once (" + juce::String (juce::roundToInt (took)) + " ms), and the start goes on");
        session.stopModel();
        expect (waitUntilIdle (session) && session.view().model.state == State::stopped, "(STOP)");

        // being played and measured: a sound that rings for a long time takes a while to measure
        const juce::String endless = "{\"plan\": \"Very long.\", \"name\": \"Endless\", \"category\": \"Pad\", \"notes\": \"A test.\", "
                                     "\"set\": {\"env1_attack\": 10.0, \"env1_release\": 20.0, \"reverb_on\": true, \"reverb_decay\": 30.0, \"reverb_mix\": 0.5, "
                                     "\"delay_on\": true, \"delay_feedback\": 0.95, "
                                     "\"oscA_uni_voices\": 16, \"oscB_on\": true, \"oscB_uni_voices\": 16, \"oscC_on\": true, \"oscC_uni_voices\": 16}}";
        // how long measuring it takes in full, here and now
        double fullMs = 0.0;
        {
            assist::Sound sound = catalog.front().sound;
            assist::ApplyReport report;
            juce::String error;
            assist::applyReply (endless, sound, report, error);
            assist::EnginePlayer player;
            const double start = juce::Time::getMillisecondCounterHiRes();
            assist::hear (player, sound);
            fullMs = juce::Time::getMillisecondCounterHiRes() - start;
        }
        replies->replies = { prepared::start, endless, endless, endless };
        session.ask ("a pad that never ends", assist::Session::Mode::newSound, catalog.front().sound);
        expect (until ([] (const auto& v) { return v.stage == "listen"; }) , "(the request reaches the listening)");
        juce::Thread::sleep (30);
        const double cancelledAt2 = juce::Time::getMillisecondCounterHiRes();
        session.cancel();
        const bool stopped = until ([] (const auto& v) { return ! v.busy; }, 30000);
        const double took2 = juce::Time::getMillisecondCounterHiRes() - cancelledAt2;
        view = session.view();
        expect (stopped && took2 < 0.25 * fullMs && fullMs > 200.0 && view.log.back().text.startsWith ("Cancelled"),
                "CANCEL while a sound is being played and measured ends it at once (" + juce::String (juce::roundToInt (took2)) + " ms, where measuring it takes "
                    + juce::String (juce::roundToInt (fullMs)) + " ms)");
        folder.deleteRecursively();
    }

    // ---- 3 MORE: a new sound's other candidates, each a click away
    {
        using Kind = assist::Session::Entry::Kind;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-more-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        assist::Session session (host.proc.presets);
        auto script = std::make_unique<assist::ScriptedClient>();
        auto* replies = script.get();
        session.useForTests (std::move (script), standInModel (folder));
        std::optional<assist::Sound> got;
        juce::StringArray loaded;
        session.onSound = [&] (const assist::Sound& sound, const juce::String&, bool sameStep)
        {
            got = sound;
            loaded.add (sound.patch.name + (sameStep ? " (same step)" : ""));
        };
        const juce::String request = "warm pad that opens slowly";
        const juce::String best = prepared::startName;      // the model's pick

        replies->replies = { prepared::start, prepared::pad };
        session.ask (request, assist::Session::Mode::newSound, catalog.front().sound);
        expect (waitUntilIdle (session), "(a new sound)");
        auto view = session.view();
        expect ((int) view.candidates.size() == assist::SoundDesigner::kCandidates && view.candidates[0].name == best && view.candidateChosen == best
                    && view.candidateRequest == request && view.candidates[0].made && ! view.candidates[1].made,
                "a new sound keeps its candidates: the model's pick, which it began as and which is made, and the best three word matches besides it");

        if ((int) view.candidates.size() == assist::SoundDesigner::kCandidates)
        {
            const juce::String second = view.candidates[1].name, third = view.candidates[2].name, fourth = view.candidates[3].name;
            expect (! session.tryCandidate ("No Such Sound") && ! session.tryCandidate (best), "only another of the candidates can be tried");

            // another candidate: into the synth at once as it is, then written
            loaded.clear();
            replies->seen.clear();
            replies->replies = { prepared::pad };
            expect (session.tryCandidate (second) && waitUntilIdle (session), "another candidate can be tried");
            view = session.view();
            expect (loaded.joinIntoString (", ") == second + ", Slow Harbour (same step)" && view.candidateChosen == second && view.candidates[1].made,
                    "trying another candidate puts it in the synth as it is, then the sound made from it in the same step (" + loaded.joinIntoString (", ") + ")");
            const auto asked = view.log.size() >= 2 ? view.log[view.log.size() - 2] : assist::Session::Entry();
            expect (asked.kind == Kind::request && asked.text == request && asked.startedFrom == second
                        && view.log.back().kind == Kind::reply && view.log.back().startedFrom == second,
                    "the conversation shows the same request again, begun from that candidate");
            expect (replies->seen.size() == 1 && replies->seen[0].messages.back().text.contains ("\"" + second + "\", which the musician chose"),
                    "the model is asked once, and told that the musician chose where it begins");

            // back to one made already: at once, with no model
            loaded.clear();
            replies->seen.clear();
            expect (session.tryCandidate (best) && waitUntilIdle (session), "a candidate made already can be tried again");
            view = session.view();
            expect (loaded.joinIntoString (", ") == "Slow Harbour" && replies->seen.empty() && view.candidateChosen == best
                        && view.log.back().kind == Kind::note && view.log.back().text == "Back to Slow Harbour, made from " + best + ".",
                    "... which puts its sound back at once, without the model (" + loaded.joinIntoString (", ") + ")");

            // one chosen while another is still being written: that one is given up on for it
            loaded.clear();
            replies->seen.clear();
            replies->replies = { prepared::pad, prepared::pad };
            replies->delayMs = 20000;                   // (far longer than the rest of the request takes, even on a busy machine)
            expect (session.tryCandidate (third), "(a third candidate)");
            expect (waitWhileWorking ([&] { return session.view().stage == "write"; }, test::timeLimit (20000.0)), "(its sound is being written)");
            replies->delayMs = 0;
            const double switchedAt = juce::Time::getMillisecondCounterHiRes();
            expect (session.tryCandidate (fourth), "a candidate can be chosen while another is being written");
            expect (waitUntilIdle (session), "(the fourth is made)");
            const double tookMs = juce::Time::getMillisecondCounterHiRes() - switchedAt;
            view = session.view();
            expect (loaded.joinIntoString (", ") == third + ", " + fourth + ", Slow Harbour (same step)" && view.candidateChosen == fourth
                        && view.candidates[3].made && ! view.candidates[2].made && replies->seen.size() == 2 && tookMs < 15000.0,
                    "choosing another while one is being written gives that one up at once, and makes the new choice ("
                        + loaded.joinIntoString (", ") + ", " + juce::String (juce::roundToInt (tookMs)) + " ms)");
            bool toldStopped = false, toldCancelled = false;
            for (const auto& e : view.log)
            {
                toldStopped = toldStopped || e.text == "Stopped, to begin from " + fourth + " instead.";
                toldCancelled = toldCancelled || e.text.startsWith ("Cancelled");
            }
            expect (toldStopped && ! toldCancelled && view.log.back().kind == Kind::reply && view.log.back().startedFrom == fourth,
                    "the conversation says the one was stopped for the other, not that the request was cancelled");

            // CANCEL while a candidate waits to take over calls both off
            replies->seen.clear();
            replies->replies = { prepared::pad, prepared::pad };
            replies->delayMs = 3000;
            expect (session.tryCandidate (third), "(the third again)");
            expect (waitWhileWorking ([&] { return session.view().stage == "write"; }, test::timeLimit (20000.0)), "(being written)");
            session.tryCandidate (second);
            session.cancel();
            expect (waitUntilIdle (session) && replies->seen.size() == 1 && session.view().log.back().text.startsWith ("Cancelled"),
                    "CANCEL while one candidate is given up for another calls off both");
            replies->delayMs = 0;

            // asking for anything else ends them
            replies->seen.clear();
            replies->replies = { prepared::brighter };
            expect (got.has_value() && session.ask ("brighter", assist::Session::Mode::changeSound, *got) && session.view().candidates.empty(),
                    "asking for a change ends the candidates");
            expect (waitUntilIdle (session) && ! session.tryCandidate (second), "... so none can be tried after it");
        }
        folder.deleteRecursively();
    }

    // ---- a server on the usual port that Cnoidal did not start: told nothing until USE IT
    {
        using Kind = assist::Session::Entry::Kind;
        const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("cnoidal-assist-stranger-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
        std::mutex scriptLock;
        std::vector<juce::String> script { prepared::start, prepared::pad };
        size_t next = 0;
        test::FakeServer stranger ([&] (const test::FakeServer::Request& r, test::FakeServer::Conn& c)
        {
            if (r.path == "/health") { c.respond (200, "{\"status\":\"ok\"}"); return; }
            if (r.path == "/props")  { c.respond (200, "{\"model_path\":\"/models/Something-Else.gguf\",\"is_sleeping\":false}"); return; }
            if (r.body.contains ("Reply with the single word")) { test::streamReply (c, "ready"); return; }
            juce::String text = "{}";
            {
                const std::lock_guard<std::mutex> g (scriptLock);
                if (next < script.size()) text = script[next++];
            }
            test::streamReply (c, text);
        });

        auto config = standInModel (folder);
        config.port = stranger.port();
        assist::Session session (host.proc.presets);
        session.useForTests (nullptr, config);                          // the real client, against whatever answers on the port
        std::optional<assist::Sound> got;
        session.onSound = [&] (const assist::Sound& sound, const juce::String&, bool) { got = sound; };
        const assist::Sound init = catalog.front().sound;
        const auto posted = [&stranger]
        {
            int n = 0;
            for (const auto& r : stranger.requests()) n += r.method == "POST" ? 1 : 0;
            return n;
        };

        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, init);
        expect (waitUntilIdle (session) && ! got.has_value() && session.view().log.back().kind == Kind::error
                    && session.view().log.back().text.contains ("not started by Cnoidal") && session.view().log.back().text.contains ("USE IT") && posted() == 0,
                "a request finds a server on the usual port that Cnoidal did not start, sends it nothing, and says what USE IT would do");

        session.useStranger();
        session.ask ("warm pad that opens slowly", assist::Session::Mode::newSound, init);
        bool keyless = true;
        const bool idle = waitUntilIdle (session);
        for (const auto& r : stranger.requests()) keyless = keyless && ! r.headers.containsKey ("authorization");
        expect (idle && got.has_value() && got->patch.name == "Slow Harbour" && posted() >= 2 && keyless && session.view().model.trusted,
                "after USE IT the request goes to it, without a key of Cnoidal's, and its sound comes back (" + juce::String (posted()) + " requests)");
        folder.deleteRecursively();
    }

    std::cout << checks << " checks, " << problems << " problem(s)" << std::endl;
    return problems == 0 ? 0 : 1;
}

// =============================================================================================
// The factory bank at scale (docs/preset-style-guide.md): what it covers, what sounds alike, and
// a page to listen to a pack on.
// =============================================================================================
// Each factory sound with its settings, read from the bank.
struct BankSound
{
    PresetInfo info;
    Patch patch;
    cno::ParamValues values;
};

std::vector<BankSound> bankSounds (CnoidalProcessor& proc, const juce::String& onlyPack = {})
{
    std::vector<BankSound> sounds;
    for (const auto& info : proc.presets.presets())
    {
        if (! info.factory || (onlyPack.isNotEmpty() && info.pack != onlyPack))
            continue;
        BankSound s;
        s.info = info;
        juce::String error;
        if (Patch::fromVar (proc.presets.load (info, error), s.patch, s.values.v, error))
            sounds.push_back (std::move (s));
        else
            std::cout << "FAIL " << info.name << ": " << error << std::endl;
    }
    return sounds;
}

bool routedFrom (const Patch& patch, int source)
{
    for (int i = 0; i < patch.matrix.count; ++i)
        if (patch.matrix.c[i].source == source || patch.matrix.c[i].via == source)
            return true;
    return false;
}

// ---------------------------------------------------------------------------------------------
// How many factory sounds use each part of the engine: every wavetable, sample, filter type, warp
// mode, effect, modulation source and so on, each tag and category, and how many answer velocity,
// the mod wheel, aftertouch and MPE. A part no sound uses is a gap, and so is an expression
// target missed. With --allowed <file>, only gaps that are not in the file fail (and gaps in it
// that are filled, so that the list keeps up); --write-allowed <file> records today's gaps.
// --report prints and never fails.
int coverage (const juce::StringArray& args)
{
    Host host;
    const auto sounds = bankSounds (host.proc);
    const auto choices = [] (int param) { juce::StringArray c; for (const auto& s : cno::paramInfo (param).choices) c.add (toJuce (s)); return c; };

    std::map<juce::String, std::map<juce::String, int>> groups;          // group -> feature -> sounds using it
    const auto feature = [&groups] (const juce::String& group, const juce::String& name) { groups[group].emplace (name, 0); };
    const auto use = [&groups] (const juce::String& group, const juce::String& name, std::set<juce::String>& seen)
    {
        if (seen.insert (group + "/" + name).second) ++groups[group][name];
    };

    for (int t = 0; t < cno::numFactoryTables(); ++t)        feature ("wavetable", cno::factoryTableInfo (t).name);
    for (int t = 0; t < cno::numFactorySamples(); ++t)       feature ("sample", cno::factorySampleInfo (t).name);
    for (const auto& c : choices (cno::filterParam (0, cno::FltP::Type)))   feature ("filter", c);
    for (const auto& c : choices (cno::oscParam (0, cno::OscP::WarpMode)))  if (c != "None" && c != "Off") feature ("warp", c);
    for (const auto& c : choices (cno::oscParam (0, cno::OscP::Type)))      feature ("oscillator", c);
    for (const auto& c : choices (cno::oscParam (0, cno::OscP::XmodMode)))  if (c != "Off") feature ("cross-mod", c);
    for (const auto& c : choices (cno::pid::DistType))                      feature ("distortion", c);
    for (const auto& c : choices (cno::pid::NoiseType))                     feature ("noise", c);
    for (const auto& c : choices (cno::pid::VoiceMode))                     feature ("voice", c);
    for (const auto& c : choices (cno::pid::ArpMode))                       feature ("arp", c);
    for (int fx = 0; fx < cno::Fx::Count; ++fx)               feature ("effect", cno::fxName (fx));
    for (int src = 1; src < cno::ModSrc::Count; ++src)        // (macros 5 to 8 are the player's: factory sounds leave them free)
        if (src < cno::ModSrc::Macro5 || src > cno::ModSrc::Macro8)
            feature ("source", cno::modSourceName (src));
    for (const char* r : { "serial", "parallel", "between" }) feature ("routing", r);
    for (const auto& g : bank::tagGroups())
        for (const auto& t : g.tags)                          feature ("tag", t);
    static const char* const categories[] = { "Bass", "Lead", "Pad", "Keys", "Pluck", "Bells", "Brass", "Strings", "Arp", "Sequence",
                                              "Texture", "FX", "Drums", "Vocal", "Chords", "Cinematic" };
    for (const char* c : categories)                          feature ("category", c);

    int velocity = 0, wheel = 0, aftertouch = 0, mpe = 0;
    for (const auto& s : sounds)
    {
        std::set<juce::String> seen;
        const auto& v = s.values;
        const auto on = [&v] (int param) { return v[param] > 0.5f; };
        const auto pick = [&v, &choices] (int param) { return choices (param)[juce::roundToInt (v[param])]; };
        for (int o = 0; o < cno::kNumOscs; ++o)
        {
            if (! on (cno::oscParam (o, cno::OscP::On)))
                continue;
            const int type = juce::roundToInt (v[cno::oscParam (o, cno::OscP::Type)]);
            use ("oscillator", pick (cno::oscParam (o, cno::OscP::Type)), seen);
            const auto& source = type == cno::OscType::Wavetable ? s.patch.osc[o].table : s.patch.osc[o].sample;
            if (source.startsWith ("factory:"))
                use (type == cno::OscType::Wavetable ? "wavetable" : "sample", source.substring (8), seen);
            if (juce::roundToInt (v[cno::oscParam (o, cno::OscP::WarpMode)]) != cno::WarpMode::None && type == cno::OscType::Wavetable)
                use ("warp", pick (cno::oscParam (o, cno::OscP::WarpMode)), seen);
            if (juce::roundToInt (v[cno::oscParam (o, cno::OscP::XmodMode)]) != cno::XmodMode::Off)
                use ("cross-mod", pick (cno::oscParam (o, cno::OscP::XmodMode)), seen);
        }
        for (int f = 0; f < cno::kNumFilters; ++f)
            if (on (cno::filterParam (f, cno::FltP::On)))
                use ("filter", pick (cno::filterParam (f, cno::FltP::Type)), seen);
        if (on (cno::filterParam (0, cno::FltP::On)) && on (cno::filterParam (1, cno::FltP::On)))
            use ("routing", v[cno::pid::FilterRouting] >= 0.99f ? "serial" : (v[cno::pid::FilterRouting] <= 0.01f ? "parallel" : "between"), seen);
        if (on (cno::pid::DistOn))  use ("distortion", pick (cno::pid::DistType), seen);
        if (on (cno::pid::NoiseOn)) use ("noise", pick (cno::pid::NoiseType), seen);
        use ("voice", pick (cno::pid::VoiceMode), seen);
        if (on (cno::pid::ArpOn))   use ("arp", pick (cno::pid::ArpMode), seen);
        for (int fx = 0; fx < cno::Fx::Count; ++fx)
            if (on (cno::fxOnParam (fx))) use ("effect", cno::fxName (fx), seen);
        for (int i = 0; i < s.patch.matrix.count; ++i)
        {
            use ("source", cno::modSourceName (s.patch.matrix.c[i].source), seen);
            if (s.patch.matrix.c[i].via != cno::ModSrc::None)
                use ("source", cno::modSourceName (s.patch.matrix.c[i].via), seen);
        }
        for (const auto& t : s.patch.tags) use ("tag", t, seen);
        if (groups["category"].count (s.info.category) > 0) use ("category", s.info.category, seen);

        velocity   += routedFrom (s.patch, cno::ModSrc::Velocity) ? 1 : 0;
        wheel      += routedFrom (s.patch, cno::ModSrc::ModWheel) ? 1 : 0;
        aftertouch += routedFrom (s.patch, cno::ModSrc::Aftertouch) ? 1 : 0;
        mpe        += on (cno::pid::MpeOn) ? 1 : 0;
    }

    // ---- the report, and the gaps
    std::set<juce::String> gaps;
    std::cout << sounds.size() << " factory sounds." << std::endl;
    for (const auto& [group, features] : groups)
    {
        juce::StringArray used, unused;
        for (const auto& [name, count] : features)
        {
            if (count > 0) used.add (name + " " + juce::String (count));
            else { unused.add (name); gaps.insert (group + "/" + name); }
        }
        std::cout << "\n" << group << " (" << used.size() << " of " << (int) features.size() << " used): " << used.joinIntoString (", ") << std::endl;
        if (! unused.isEmpty())
            std::cout << "  used by none: " << unused.joinIntoString (", ") << std::endl;
    }
    // Shares of the whole bank. Velocity and the mod wheel were aimed at 90 % and 70 % for a bank of
    // about 1,160; at about 500 the 158 Core sounds weigh more, and meeting those would mean editing
    // sounds people may already use, so they are 65 % and 55 %.
    struct Target { const char* name; int count; double share; };
    const Target targets[] = { { "velocity", velocity, 0.65 }, { "mod-wheel", wheel, 0.55 }, { "aftertouch", aftertouch, 0.20 }, { "mpe", mpe, 0.05 } };
    std::cout << "\nexpression:";
    for (const auto& t : targets)
    {
        const double share = sounds.empty() ? 0.0 : (double) t.count / (double) sounds.size();
        std::cout << " " << t.name << " " << t.count << " (" << juce::roundToInt (share * 100.0) << " %, aim " << juce::roundToInt (t.share * 100.0) << " %)";
        if (share < t.share) gaps.insert (juce::String ("expression/") + t.name);
    }
    std::cout << std::endl << std::endl << gaps.size() << " gaps." << std::endl;

    if (const juce::String out = option (args, "--write-allowed"); out.isNotEmpty())
    {
        juce::String text = "# Parts of the engine no factory sound uses yet, and expression targets the bank misses.\n"
                            "# Written by `CnoidalTool coverage --write-allowed`; the presets-coverage test fails on any gap not\n"
                            "# listed here, and on any listed gap that has been filled.\n";
        for (const auto& g : gaps) text << g << "\n";
        return juce::File::getCurrentWorkingDirectory().getChildFile (out).replaceWithText (text) ? 0 : 1;
    }
    if (args.contains ("--report"))
        return 0;

    std::set<juce::String> allowed;
    if (const juce::String file = option (args, "--allowed"); file.isNotEmpty())
        for (const auto& line : juce::StringArray::fromLines (juce::File::getCurrentWorkingDirectory().getChildFile (file).loadFileAsString()))
            if (line.trim().isNotEmpty() && ! line.startsWith ("#"))
                allowed.insert (line.trim());
    int problems = 0;
    for (const auto& g : gaps)
        if (allowed.count (g) == 0) { ++problems; std::cout << "FAIL a new gap: " << g << std::endl; }
    for (const auto& a : allowed)
        if (gaps.count (a) == 0) { ++problems; std::cout << "FAIL " << a << " is filled now: take it off the list of allowed gaps" << std::endl; }
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// Which factory sounds sound alike, or are built alike. Each sound is heard as a chord (the
// phrase `repeat` plays) for its spectrum in 24 bands, and as one note (measureNote) for how it
// speaks and rings; its settings are compared too, as fractions of each control's range. A pair
// closer than the bank's thresholds is a near-copy and fails. Features are kept in --cache <file>
// by each preset's text, so a pass after a change hears only the sounds that changed.
struct Heard24
{
    static constexpr int kBands = 24;
    float band[kBands] {};                       // dB against the loudest band, floored at -60
    float speak = 0.0f, tail = 0.0f;             // seconds
    float centre = 0.0f, balance = 0.0f, clarity = 0.0f;
    // How one note held for four seconds moves (quality::playLongNote): the spectrum's change every
    // quarter second (dB), the pitch's spread (semitones), the stereo width (0 mono, 1 unrelated)
    // and how far the balance wanders (dB), and how strongly the level repeats (0 to 1).
    float flux = 0.0f, pitchMove = 0.0f, width = 0.0f, stereoMove = 0.0f, rhythm = 0.0f;

    juce::var toVar() const
    {
        juce::Array<juce::var> b;
        for (float x : band) b.add (x);
        juce::var v (new juce::DynamicObject());
        auto* o = v.getDynamicObject();
        o->setProperty ("bands", b); o->setProperty ("speak", speak); o->setProperty ("tail", tail);
        o->setProperty ("centre", centre); o->setProperty ("balance", balance); o->setProperty ("clarity", clarity);
        o->setProperty ("flux", flux); o->setProperty ("pitchMove", pitchMove); o->setProperty ("width", width);
        o->setProperty ("stereoMove", stereoMove); o->setProperty ("rhythm", rhythm);
        return v;
    }
    static bool fromVar (const juce::var& v, Heard24& h)
    {
        const auto* b = v["bands"].getArray();
        if (b == nullptr || b->size() != kBands || ! v.hasProperty ("rhythm")) return false;      // (heard before movement was)
        for (int i = 0; i < kBands; ++i) h.band[i] = (float) (double) b->getReference (i);
        h.speak = (float) (double) v["speak"]; h.tail = (float) (double) v["tail"];
        h.centre = (float) (double) v["centre"]; h.balance = (float) (double) v["balance"]; h.clarity = (float) (double) v["clarity"];
        h.flux = (float) (double) v["flux"]; h.pitchMove = (float) (double) v["pitchMove"]; h.width = (float) (double) v["width"];
        h.stereoMove = (float) (double) v["stereoMove"]; h.rhythm = (float) (double) v["rhythm"];
        return true;
    }
};

// Whether two sounds move alike while a note is held, and if not, how they differ (empty: alike).
// Each measure has to differ by more than a listener would put down to chance: a spread of pitch
// half a semitone wider (a vibrato against none, a slide against a held note), a repeat in the
// level 0.3 stronger (a gate against a steady note), a width 0.3 apart or a balance that wanders
// 2 dB more (auto-pan), or a spectrum that changes more than twice as much (plus 1 dB).
juce::String movesApart (const Heard24& x, const Heard24& y)
{
    juce::StringArray how;
    if (std::abs (x.pitchMove - y.pitchMove) >= 0.5f)
        how.add ("pitch moves " + juce::String (x.pitchMove, 2) + " st against " + juce::String (y.pitchMove, 2));
    if (std::abs (x.rhythm - y.rhythm) >= 0.3f)
        how.add ("level repeats " + juce::String (x.rhythm, 2) + " against " + juce::String (y.rhythm, 2));
    if (std::abs (x.width - y.width) >= 0.3f)
        how.add ("width " + juce::String (x.width, 2) + " against " + juce::String (y.width, 2));
    if (std::abs (x.stereoMove - y.stereoMove) >= 2.0f)
        how.add ("balance wanders " + juce::String (x.stereoMove, 1) + " dB against " + juce::String (y.stereoMove, 1));
    if (std::abs (std::log2 ((x.flux + 1.0f) / (y.flux + 1.0f))) >= 1.0f)
        how.add ("spectrum changes " + juce::String (x.flux, 1) + " dB against " + juce::String (y.flux, 1));
    return how.joinIntoString ("; ");
}

Heard24 hear24 (Host& host, const juce::String& category)
{
    Heard24 h;
    std::vector<float> l, r;
    playPhrase (host, l, r);

    // the spectrum while the chord is held: frames of 4096 from 0.1 s, both channels, power summed
    constexpr int size = 4096;
    const size_t from = (size_t) (0.1 * kRate), until = juce::jmin (l.size(), (size_t) (kPhraseHeld * kRate));
    double power[Heard24::kBands] {};
    std::vector<std::complex<float>> buffer ((size_t) size);
    for (size_t start = from; start + size <= until; start += size)
        for (const auto* channel : { &l, &r })
        {
            for (int i = 0; i < size; ++i)
                buffer[(size_t) i] = { (*channel)[start + (size_t) i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size)), 0.0f };
            cno::fft (buffer.data(), size, false);
            for (int k = 1; k < size / 2; ++k)
            {
                const double hz = (double) k * kRate / (double) size;
                if (hz < 40.0 || hz >= 16000.0) continue;
                const int b = juce::jlimit (0, Heard24::kBands - 1, (int) (std::log2 (hz / 40.0) / std::log2 (400.0) * Heard24::kBands));
                power[b] += std::norm (buffer[(size_t) k]);
            }
        }
    double loudest = 1.0e-30;
    for (double p : power) loudest = juce::jmax (loudest, p);
    for (int b = 0; b < Heard24::kBands; ++b)
        h.band[b] = (float) juce::jmax (-60.0, 10.0 * std::log10 (juce::jmax (power[b], 1.0e-30) / loudest));

    const Measured m = measureNote (host, category, -1);
    h.speak = (float) m.speak; h.tail = (float) m.tail; h.centre = (float) m.centre; h.balance = (float) m.balance; h.clarity = (float) m.clarity;

    const auto held = quality::playLongNote (host, category, false);
    h.flux = (float) held.flux; h.pitchMove = (float) held.pitchMove; h.width = (float) held.width;
    h.stereoMove = (float) held.stereoMove; h.rhythm = (float) held.rhythm;
    return h;
}

// Every sound heard, on several threads (one player each), or taken from the cache file, which is
// then written again with all of them. Sounds that do not load are left as heard silence.
std::vector<Heard24> hearAll (const std::vector<BankSound>& sounds, const juce::File& cacheFile, int jobs, size_t* heardNow = nullptr)
{
    std::map<juce::String, juce::var> cached;
    if (cacheFile.existsAsFile())
        if (juce::var c; parseJsonFile (cacheFile, c, kMaxPresetBytes).wasOk())
            if (auto* o = c.getDynamicObject())
                for (const auto& p : o->getProperties()) cached[p.name.toString()] = p.value;

    std::vector<Heard24> heard (sounds.size());
    std::vector<juce::String> keys (sounds.size());
    std::vector<size_t> toHear;
    for (size_t i = 0; i < sounds.size(); ++i)
    {
        keys[i] = juce::String::toHexString (juce::JSON::toString (sounds[i].patch.toVar (sounds[i].values.v), true).hashCode64());
        if (const auto it = cached.find (keys[i]); it == cached.end() || ! Heard24::fromVar (it->second, heard[i]))
            toHear.push_back (i);
    }
    {
        std::vector<std::unique_ptr<Host>> hosts;
        for (int j = 0; j < juce::jmin (jobs, (int) toHear.size()); ++j) hosts.push_back (std::make_unique<Host>());
        std::atomic<size_t> next { 0 };
        std::vector<std::thread> workers;
        for (auto& h : hosts)
            workers.emplace_back ([&, host = h.get()]
            {
                for (size_t k = next++; k < toHear.size(); k = next++)
                {
                    const auto& s = sounds[toHear[k]];
                    if (host->proc.applyState (s.patch.toVar (s.values.v), true).isEmpty())
                        heard[toHear[k]] = hear24 (*host, s.info.category);
                }
            });
        for (auto& w : workers) w.join();
    }
    if (cacheFile != juce::File())
    {
        juce::var c (new juce::DynamicObject());
        for (size_t i = 0; i < sounds.size(); ++i) c.getDynamicObject()->setProperty (juce::Identifier (keys[i]), heard[i].toVar());
        cacheFile.replaceWithText (juce::JSON::toString (c, true));
    }
    if (heardNow != nullptr) *heardNow = toHear.size();
    return heard;
}

// The root mean square of the 24 bands' differences, in dB: how far apart two spectra sound.
double spectrumDistance (const Heard24& x, const Heard24& y)
{
    double sum = 0.0;
    for (int k = 0; k < Heard24::kBands; ++k) sum += juce::square ((double) x.band[k] - y.band[k]);
    return std::sqrt (sum / Heard24::kBands);
}

// A pair sounds alike when its spectra differ by under kSoundAlikeDb (the root mean square of the
// 24 bands' differences, in dB) and it also speaks, rings, sits in brightness and moves alike
// (movesApart). The closest pair of the first 158 sounds, each designed on its own, is 3.8 dB apart.
constexpr double kSoundAlikeDb = 2.5;

// How far apart two sounds are by ear, as `similar` judges a pair: their spectra's distance in dB,
// or 1e9 when they do not also speak, ring, sit in brightness and move alike.
double apartByEar (const Heard24& x, const Heard24& y)
{
    const bool behaveAlike = std::abs (std::log2 ((x.speak + 0.005) / (y.speak + 0.005))) < 1.0 && std::abs (std::log2 ((x.tail + 0.05) / (y.tail + 0.05))) < 1.0
                          && std::abs (std::log2 ((x.centre + 50.0) / (y.centre + 50.0))) < 0.25 && std::abs (x.clarity - y.clarity) < 0.2
                          && movesApart (x, y).isEmpty();
    return behaveAlike ? spectrumDistance (x, y) : 1.0e9;
}

// How far two sounds' settings are, as an average fraction of each control's range; 1 when they
// differ in their sources, routes, shapes or effect order (not built from the same parts).
double settingsDistance (const BankSound& x, const BankSound& y)
{
    if (! x.patch.sameAs (y.patch))
    {
        Patch px = x.patch, py = y.patch;              // the same but for their words
        for (auto* p : { &px, &py }) { p->name.clear(); p->notes.clear(); p->category.clear(); p->pack.clear(); p->tags.clear(); p->author.clear(); }
        if (! px.sameAs (py)) return 1.0;
    }
    double sum = 0.0;
    for (int p = 0; p < cno::kNumParams; ++p)
        if (p != cno::pid::MasterVolume)
            sum += std::abs (cno::paramInfo (p).toNorm (x.values[p]) - cno::paramInfo (p).toNorm (y.values[p]));
    return sum / (double) (cno::kNumParams - 1);
}

// The plan's gate for a new sound (docs/presets-500-plan.md, "How distinctness is checked"): its
// nearest sound among those that predate the plan, by ear and by settings. It fails when an old
// sound is under kNoveltyDb away by ear and also moves alike; a sound that is near in spectrum but
// moves apart (a slide, a gate, a pan) passes, and says why.
constexpr double kNoveltyDb = 4.0;

struct Novelty
{
    size_t sound = 0;
    size_t nearest = 0, nearestBuilt = 0;          // indices into the sounds; nearest by ear and by settings
    double distance = 1.0e9, built = 1.0;
    size_t blocking = 0;                           // the nearest old sound that is too close and moves alike
    double blockingDistance = 1.0e9;
    juce::String apart;                            // how the nearest by ear moves differently, if it does
    juce::String allowed;                          // the allowance that lets it pass, if one does
    bool fails() const noexcept                    { return blockingDistance < kNoveltyDb && allowed.isEmpty(); }
};

Novelty noveltyOf (size_t i, const std::vector<BankSound>& sounds, const std::vector<Heard24>& heard, const std::vector<size_t>& old)
{
    Novelty n;
    n.sound = i;
    for (size_t j : old)
    {
        if (j == i) continue;
        const double d = spectrumDistance (heard[i], heard[j]);
        if (d < n.distance) { n.distance = d; n.nearest = j; }
        if (d < kNoveltyDb && d < n.blockingDistance && movesApart (heard[i], heard[j]).isEmpty()) { n.blockingDistance = d; n.blocking = j; }
        const double b = settingsDistance (sounds[i], sounds[j]);
        if (b < n.built) { n.built = b; n.nearestBuilt = j; }
    }
    if (n.distance < 1.0e8)
        n.apart = movesApart (heard[i], heard[n.nearest]);
    n.allowed = quality::allowance (sounds[i].info.name, "novelty");
    return n;
}

int similar (const juce::StringArray& args)
{
    // For sounding alike see kSoundAlikeDb and apartByEar.
    // A pair is built alike when it has the same sources, routes, shapes and effect order and its
    // settings differ by under kBuiltAlike of their ranges on average (three controls moved by 40 %
    // of their range come to about 0.35 %): a copy with a few knobs turned.
    // A sound made after docs/presets-500-plan.md (not in Tests/reference/pre-plan-sounds.txt) is
    // held to the plan's stricter gate against the sounds that predate it as well (noveltyOf).
    constexpr double kBuiltAlike = 0.004;
    const int show = option (args, "--show", "12").getIntValue();
    const juce::File cacheFile = args.contains ("--cache") ? juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--cache")) : juce::File();
    const int jobs = juce::jlimit (1, 16, option (args, "--jobs", juce::String (juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2))).getIntValue());

    Host first;
    const auto sounds = bankSounds (first.proc);
    size_t heardNow = 0;
    const auto heard = hearAll (sounds, cacheFile, jobs, &heardNow);

    // ---- every pair

    struct Pair { double sound, built; size_t a, b; };
    std::vector<Pair> pairs;
    pairs.reserve (sounds.size() * sounds.size() / 2);
    for (size_t a = 0; a < sounds.size(); ++a)
        for (size_t b = a + 1; b < sounds.size(); ++b)
            pairs.push_back ({ apartByEar (heard[a], heard[b]), settingsDistance (sounds[a], sounds[b]), a, b });

    const auto name = [&] (size_t i) { return sounds[i].info.category + " / " + sounds[i].info.name; };
    int problems = 0;
    std::sort (pairs.begin(), pairs.end(), [] (const Pair& x, const Pair& y) { return x.sound < y.sound; });
    std::cout << sounds.size() << " sounds (" << heardNow << " heard, the rest from the cache). The closest by ear:" << std::endl;
    for (size_t k = 0; k < pairs.size() && (int) k < show; ++k)
        if (pairs[k].sound < 1.0e8)
            std::cout << "  " << juce::String (pairs[k].sound, 2).paddedLeft (' ', 6) << " dB  " << name (pairs[k].a) << "  ~  " << name (pairs[k].b) << std::endl;
    for (const auto& p : pairs)
        if (p.sound < kSoundAlikeDb) { ++problems; std::cout << "FAIL " << name (p.a) << " and " << name (p.b) << " sound alike (" << juce::String (p.sound, 2) << " dB apart)" << std::endl; }

    std::sort (pairs.begin(), pairs.end(), [] (const Pair& x, const Pair& y) { return x.built < y.built; });
    std::cout << "The closest by settings" << (pairs.empty() || pairs.front().built >= 1.0 ? " (none share their sources and routes)" : "") << ":" << std::endl;
    for (size_t k = 0; k < pairs.size() && (int) k < show; ++k)
        if (pairs[k].built < 1.0)
            std::cout << "  " << juce::String (pairs[k].built * 100.0, 2).paddedLeft (' ', 6) << " %   " << name (pairs[k].a) << "  ~  " << name (pairs[k].b) << std::endl;
    for (const auto& p : pairs)
        if (p.built < kBuiltAlike) { ++problems; std::cout << "FAIL " << name (p.a) << " and " << name (p.b) << " are built alike (" << juce::String (p.built * 100.0, 2) << " % apart)" << std::endl; }

    // ---- the plan's gate for new sounds
    std::vector<size_t> old, fresh;
    for (size_t i = 0; i < sounds.size(); ++i)
        (quality::predatesPlan (sounds[i].info.name) ? old : fresh).push_back (i);
    if (quality::prePlanNames().empty())
    {
        ++problems;
        std::cout << "FAIL " << quality::prePlanFile().getFullPathName() << " lists no sounds: write it with CnoidalTool pre-plan --write" << std::endl;
    }
    else
    {
        int near = 0;
        for (size_t i : fresh)
        {
            const Novelty n = noveltyOf (i, sounds, heard, old);
            if (n.fails())
            {
                ++problems; ++near;
                std::cout << "FAIL " << name (i) << " is " << juce::String (n.blockingDistance, 2) << " dB from " << name (n.blocking)
                          << ", which predates the plan and moves alike: new sounds keep " << kNoveltyDb << " dB from the old ones" << std::endl;
            }
        }
        std::cout << fresh.size() << " sounds made after the plan, " << near << " too close to an older one." << std::endl;
    }

    std::cout << problems << " near-copies." << std::endl;
    return problems == 0 && ! sounds.empty() ? 0 : 1;
}

// The plan's distinctness gate for one pack (or --new: every sound made after the plan): each
// sound's nearest older sound by ear and by settings, and whether it keeps kNoveltyDb from the old
// ones. --as-new treats the pack's own sounds as new, so that the gate can be tried on a shipped
// pack (each is then measured against every older sound outside the pack). --json <file> writes
// the pairs for the audition page. Fails when a sound is too close.
int novelty (const juce::StringArray& args)
{
    const bool everyNew = args.contains ("--new"), asNew = args.contains ("--as-new");
    const juce::String pack = args.size() > 1 && ! args[1].startsWith ("--") ? args[1] : juce::String();
    if (pack.isEmpty() && ! everyNew)
    {
        std::cout << "usage: CnoidalTool novelty \"<Pack>\" [--as-new] [--cache <file>] [--json <file>] | novelty --new" << std::endl;
        return 2;
    }
    const juce::File cacheFile = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--cache", "build/similar-cache.json"));
    const int jobs = juce::jlimit (1, 16, option (args, "--jobs", juce::String (juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2))).getIntValue());

    Host first;
    const auto sounds = bankSounds (first.proc);
    if (quality::prePlanNames().empty())
    {
        std::cout << quality::prePlanFile().getFullPathName() << " lists no sounds: write it with CnoidalTool pre-plan --write" << std::endl;
        return 1;
    }
    std::vector<size_t> old, chosen;
    for (size_t i = 0; i < sounds.size(); ++i)
    {
        const bool inPack = pack.isNotEmpty() && sounds[i].info.pack == pack;
        const bool isNew = ! quality::predatesPlan (sounds[i].info.name) || (asNew && inPack);
        if (! isNew) old.push_back (i);
        if (isNew && (everyNew || inPack)) chosen.push_back (i);
    }
    if (chosen.empty())
    {
        std::cout << (pack.isNotEmpty() ? "No sound of " + pack + " is new" + (asNew ? juce::String() : juce::String (" (add --as-new to treat a shipped pack's sounds as new)"))
                                        : juce::String ("No sound in the bank was made after the plan")) << "." << std::endl;
        return pack.isNotEmpty() && ! asNew && std::none_of (sounds.begin(), sounds.end(), [&] (const BankSound& s) { return s.info.pack == pack; }) ? 1 : 0;
    }
    size_t heardNow = 0;
    const auto heard = hearAll (sounds, cacheFile, jobs, &heardNow);

    const auto name = [&] (size_t i) { return sounds[i].info.category + " / " + sounds[i].info.name; };
    std::cout << chosen.size() << " new sounds against " << old.size() << " older ones (" << heardNow << " heard, the rest from "
              << cacheFile.getFileName() << "). Each must keep " << kNoveltyDb << " dB from every older sound that moves alike." << std::endl;
    int problems = 0;
    juce::Array<juce::var> pairs;
    for (size_t i : chosen)
    {
        const Novelty n = noveltyOf (i, sounds, heard, old);
        const juce::String verdict = n.fails() ? "FAIL" : (n.allowed.isNotEmpty() && n.blockingDistance < kNoveltyDb ? "allowed" : "ok");
        if (n.fails()) ++problems;
        std::cout << verdict.paddedRight (' ', 8) << name (i) << ": nearest by ear " << name (n.nearest) << " at " << juce::String (n.distance, 2) << " dB";
        if (n.apart.isNotEmpty() && n.distance < kNoveltyDb) std::cout << " (moves apart: " << n.apart << ")";
        if (n.fails() && n.blocking != n.nearest) std::cout << "; too close to " << name (n.blocking) << " at " << juce::String (n.blockingDistance, 2) << " dB";
        if (n.allowed.isNotEmpty() && n.blockingDistance < kNoveltyDb) std::cout << " [allowed: " << n.allowed << "]";
        std::cout << "; by settings " << (n.built < 1.0 ? name (n.nearestBuilt) + " at " + juce::String (n.built * 100.0, 2) + " %" : juce::String ("none built from the same parts"))
                  << std::endl;
        juce::var o (new juce::DynamicObject());
        o.getDynamicObject()->setProperty ("name", sounds[i].info.name);
        o.getDynamicObject()->setProperty ("category", sounds[i].info.category);
        o.getDynamicObject()->setProperty ("nearest", sounds[n.nearest].info.name);
        o.getDynamicObject()->setProperty ("nearestCategory", sounds[n.nearest].info.category);
        o.getDynamicObject()->setProperty ("distance", std::round (n.distance * 100.0) / 100.0);
        o.getDynamicObject()->setProperty ("fails", n.fails());
        pairs.add (o);
    }
    if (const juce::String out = option (args, "--json"); out.isNotEmpty())
        juce::File::getCurrentWorkingDirectory().getChildFile (out).replaceWithText (juce::JSON::toString (juce::var (pairs), false));
    std::cout << problems << " of " << chosen.size() << " too close to an older sound." << std::endl;
    return problems == 0 ? 0 : 1;
}

// How many sounds the bank held when the plan was made, which is how many the list names. The
// list is matched by name alone and `pre-plan --write` records whatever the bank holds: run once
// more after new sounds have gone in, it would list them too, and every check for new sounds
// (solid, polished, novel, the name rules) would pass them over without a word. So the number is
// held here. A listed sound that is dropped or renamed is taken off the list by hand, and this
// number goes down with it.
constexpr int kPrePlanSounds = 510;

juce::String prePlanCountProblem (int listed)
{
    if (listed == kPrePlanSounds)
        return {};
    return quality::prePlanFile().getFileName() + " lists " + juce::String (listed) + " sounds as predating the plan, and the bank held " + juce::String (kPrePlanSounds)
         + " when it was made. " + (listed > kPrePlanSounds ? "A sound made since has been listed (pre-plan --write run again?): take it off, or it is held to none of the plan's checks."
                                                             : "If a listed sound was dropped or renamed on purpose, lower kPrePlanSounds in Tools/CnoidalTool.cpp to match.");
}

// The sounds that predate docs/presets-500-plan.md, which keep the bank's older rules: --write
// records today's bank in Tests/reference/pre-plan-sounds.txt (do it once, before the first new
// sound goes in); with no option, lists any recorded sound that is no longer in the bank, and
// fails if the list is not as long as it was when the plan was made.
int prePlan (const juce::StringArray& args)
{
    Host host;
    const auto sounds = bankSounds (host.proc);
    if (args.contains ("--write"))
    {
        juce::StringArray lines;
        for (const auto& s : sounds) lines.add (s.info.category + " / " + s.info.name);
        lines.sort (true);
        juce::String text = "# The factory sounds that predate docs/presets-500-plan.md: the plan's solid, polished, novelty and\n"
                            "# name rules hold every other sound. Written by `CnoidalTool pre-plan --write`; only the name after\n"
                            "# \" / \" is matched. A sound renamed or dropped later is taken off by hand, or the bank test fails.\n";
        text << lines.joinIntoString ("\n") << "\n";
        if (! quality::prePlanFile().replaceWithText (text))
            return 1;
        std::cout << sounds.size() << " sounds written to " << quality::prePlanFile().getFullPathName() << std::endl;
        return 0;
    }
    int missing = 0;
    std::set<juce::String> inBank;
    for (const auto& s : sounds) inBank.insert (s.info.name);
    for (const auto& n : quality::prePlanNames())
        if (inBank.count (n) == 0) { ++missing; std::cout << "FAIL " << n << " is listed as predating the plan and is not in the bank" << std::endl; }
    if (const juce::String problem = prePlanCountProblem ((int) quality::prePlanNames().size()); problem.isNotEmpty())
    {
        ++missing;
        std::cout << "FAIL " << problem << std::endl;
    }
    std::cout << quality::prePlanNames().size() << " sounds predate the plan; " << (sounds.size() - juce::jmin (sounds.size(), quality::prePlanNames().size()))
              << " in the bank were made after it." << std::endl;
    // (reported, never failed: names from before the plan stay, by rule R3)
    juce::StringArray scenes;
    for (const auto& s : sounds)
        if (quality::predatesPlan (s.info.name))
            if (const juce::String word = genreWordIn (s.info.name); word.isNotEmpty())
                scenes.add (s.info.name + " (" + word + ")");
    if (! scenes.isEmpty())
        std::cout << scenes.size() << " of them carry a genre or scene word, which a new name may not: " << scenes.joinIntoString (", ") << std::endl;
    return missing == 0 && ! quality::prePlanNames().empty() ? 0 : 1;
}

// New factory samples and wavetables (docs/design-new-material.md): each one made after the plan
// has to sound at least kNoveltyDb apart from every other factory sample, or every other factory
// table, by the same 24 bands and distance that `similar` hears sounds by. A sample is taken over
// the whole of it as it plays at its root note; a table as it plays at C3 with its position swept
// evenly from the first frame to the last. The samples and tables that predate the plan are listed
// in Tests/reference/pre-plan-material.txt and only reported. --as-new <name> holds a listed one to
// the rule as well, to see the check fail; --all lists the older ones' nearest too; --bands prints a
// new one's bands beside its nearest's. Fails, too, when the list names no samples or no tables, or
// names one that is gone.
juce::File prePlanMaterialFile() { return juce::File (CNOIDAL_SOURCE_DIR).getChildFile ("Tests/reference/pre-plan-material.txt"); }

Heard24 heardFromPower (const double* power)
{
    Heard24 h;
    double loudest = 1.0e-30;
    for (int b = 0; b < Heard24::kBands; ++b) loudest = juce::jmax (loudest, power[b]);
    for (int b = 0; b < Heard24::kBands; ++b)
        h.band[b] = (float) juce::jmax (-60.0, 10.0 * std::log10 (juce::jmax (power[b], 1.0e-30) / loudest));
    return h;
}

int heardBand (double hz) { return juce::jlimit (0, Heard24::kBands - 1, (int) (std::log2 (hz / 40.0) / std::log2 (400.0) * Heard24::kBands)); }

Heard24 sampleSpectrum (const cno::SampleData& s)
{
    constexpr int size = 4096;
    double power[Heard24::kBands] {};
    std::vector<std::complex<float>> buffer ((size_t) size);
    for (int start = 0; start == 0 || start + size <= s.numFrames; start += size)        // (one frame, padded, if shorter)
        for (int c = 0; c < s.numChannels; ++c)
        {
            const float* x = s.data (c);
            for (int i = 0; i < size; ++i)
                buffer[(size_t) i] = { (start + i < s.numFrames ? x[start + i] : 0.0f) * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size)), 0.0f };
            cno::fft (buffer.data(), size, false);
            for (int k = 1; k < size / 2; ++k)
            {
                const double hz = (double) k * s.sampleRate / (double) size;
                if (hz < 40.0 || hz >= 16000.0) continue;
                power[heardBand (hz)] += std::norm (buffer[(size_t) k]);
            }
        }
    return heardFromPower (power);
}

// Each frame's harmonics as they sound at C3, every frame weighing as it plays (the table's own
// levels, after its normalising), summed as power into the bands.
Heard24 tableSpectrum (const cno::Wavetable& t)
{
    constexpr double root = 130.8128;                                   // C3
    double power[Heard24::kBands] {};
    std::vector<float> magnitude (1023);
    for (int f = 0; f < t.numFrames(); ++f)
    {
        cno::wave::harmonics (t.sourceFrame (f), magnitude.data(), (int) magnitude.size());
        for (int h = 1; h <= (int) magnitude.size() && root * h < 16000.0; ++h)
            power[heardBand (root * h)] += juce::square ((double) magnitude[(size_t) h - 1]);
    }
    return heardFromPower (power);
}

int material (const juce::StringArray& args)
{
    std::set<juce::String> oldSamples, oldTables;
    for (const auto& line : juce::StringArray::fromLines (prePlanMaterialFile().loadFileAsString()))
    {
        const juce::String t = line.trim();
        if (t.startsWith ("sample/")) oldSamples.insert (t.fromFirstOccurrenceOf ("sample/", false, false));
        if (t.startsWith ("table/"))  oldTables.insert (t.fromFirstOccurrenceOf ("table/", false, false));
    }
    const juce::String asNew = option (args, "--as-new");

    const int n = cno::numFactorySamples();
    std::vector<juce::String> names;
    std::vector<Heard24> heard;
    // A seamless loop is halved for each reduced copy the oscillator reads when it plays high
    // (SampleData::create). A length the copies cannot all halve evenly puts a step of half a frame
    // at the smallest copy's seam, so every seamless sample is a multiple of 2^5 frames.
    constexpr int kHalvesEvenly = 1 << (cno::SampleData::kMaxMips - 1);
    juce::StringArray oddLoops;
    for (int i = 0; i < n; ++i)
    {
        names.push_back (cno::factorySampleInfo (i).name);
        const auto sample = cno::buildFactorySample (i);
        heard.push_back (sample != nullptr ? sampleSpectrum (*sample) : Heard24 {});
        if (sample != nullptr && sample->seamless && sample->numFrames % kHalvesEvenly != 0)
            oddLoops.add (names.back() + " is a seamless loop of " + juce::String (sample->numFrames) + " frames, not a multiple of "
                          + juce::String (kHalvesEvenly) + ": played high, its smallest copy meets its start half a frame early");
    }
    std::vector<juce::String> tableNames;
    std::vector<Heard24> tableHeard;
    for (int i = 0; i < cno::numFactoryTables(); ++i)
    {
        tableNames.push_back (cno::factoryTableInfo (i).name);
        const auto table = cno::buildFactoryTable (i);
        tableHeard.push_back (table != nullptr ? tableSpectrum (*table) : Heard24 {});
    }

    int problems = oddLoops.size();
    for (const auto& line : oddLoops)
        std::cout << "FAIL " << line << std::endl;

    // one kind at a time: samples against samples, tables against tables
    const auto compare = [&] (const char* kind, const std::vector<juce::String>& all, const std::vector<Heard24>& spectra, const std::set<juce::String>& old)
    {
        for (const auto& o : old)
            if (std::find (all.begin(), all.end(), o) == all.end())
            {
                ++problems;
                std::cout << "FAIL " << o << " is listed in " << prePlanMaterialFile().getFileName() << " and is not a factory " << kind << std::endl;
            }
        if (old.empty())
        {
            ++problems;
            std::cout << "FAIL " << prePlanMaterialFile().getFullPathName() << " lists no " << kind << "s, so every one would count as new" << std::endl;
        }

        const int count = (int) all.size();
        double closestOld = 1.0e9;
        juce::String closestOldPair;
        for (int i = 0; i < count; ++i)
        {
            const bool isNew = old.count (all[(size_t) i]) == 0 || all[(size_t) i] == asNew;
            int nearest = -1;
            double distance = 1.0e9;
            for (int j = 0; j < count; ++j)
                if (j != i)
                    if (const double d = spectrumDistance (spectra[(size_t) i], spectra[(size_t) j]); d < distance) { distance = d; nearest = j; }
            if (nearest < 0) continue;
            if (! isNew && old.count (all[(size_t) nearest]) > 0 && distance < closestOld)
            {
                closestOld = distance;
                closestOldPair = all[(size_t) i] + " and " + all[(size_t) nearest];
            }
            if (! isNew && ! args.contains ("--all"))
                continue;
            const bool fails = isNew && distance < kNoveltyDb;
            problems += fails ? 1 : 0;
            std::cout << (fails ? "FAIL " : (isNew ? "ok   " : "     ")) << kind << " " << all[(size_t) i] << (isNew ? " (new)" : "") << ": nearest "
                      << all[(size_t) nearest] << ", " << juce::String (distance, 2) << " dB apart"
                      << (fails ? " (under " + juce::String (kNoveltyDb, 1) + " dB)" : juce::String()) << std::endl;
            if (isNew && args.contains ("--bands"))              // where the two differ, to steer the new one
                for (int b = 0; b < Heard24::kBands; ++b)
                    std::cout << "       " << juce::String (juce::roundToInt (40.0 * std::pow (400.0, (double) b / Heard24::kBands))).paddedLeft (' ', 6) << " Hz  "
                              << juce::String (spectra[(size_t) i].band[b], 1).paddedLeft (' ', 6) << juce::String (spectra[(size_t) nearest].band[b], 1).paddedLeft (' ', 7) << " dB" << std::endl;
        }
        std::cout << count << " factory " << kind << "s, " << count - (int) old.size() << " made after the plan; the closest two from before it are "
                  << closestOldPair << ", " << juce::String (closestOld, 2) << " dB apart. A new one keeps " << kNoveltyDb << " dB from every other." << std::endl;
    };
    compare ("sample", names, heard, oldSamples);
    compare ("table", tableNames, tableHeard, oldTables);
    return problems == 0 ? 0 : 1;
}

// The solid and polished checks (BankQuality.h) over the factory bank as a report: each sound's
// numbers and misses, then each category's counts and spreads. The shipped sounds are only
// reported here, never held to the limits. --pack / --category narrow it; --files <folder> adds the
// .cnopreset files in a folder (sounds no longer in the bank, such as dropped ones); --csv <file>
// writes every number; --jobs <n> plays on n threads. Always 0 unless nothing could be played.
int qualityReport (const juce::StringArray& args)
{
    struct Item { juce::String name, category, pack, source; Patch patch; cno::ParamValues values; };
    std::vector<Item> items;
    Host loader;
    const juce::String onlyPack = option (args, "--pack"), onlyCategory = option (args, "--category");
    for (auto& s : bankSounds (loader.proc))
        if ((onlyPack.isEmpty() || s.info.pack == onlyPack) && (onlyCategory.isEmpty() || s.info.category == onlyCategory))
            items.push_back ({ s.info.name, s.info.category, s.info.pack, quality::predatesPlan (s.info.name) ? "shipped" : "new", s.patch, s.values });
    if (const juce::String folder = option (args, "--files"); folder.isNotEmpty())
        for (const auto& file : juce::File::getCurrentWorkingDirectory().getChildFile (folder).findChildFiles (juce::File::findFiles, false, "*" + PresetManager::fileExtension()))
        {
            if (const auto error = loader.proc.loadPresetFile (file); error.isNotEmpty())
            {
                std::cout << "FAIL " << file.getFileName() << ": " << error << std::endl;
                continue;
            }
            Item item { {}, {}, {}, "file", loader.proc.patch(), {} };
            for (int p = 0; p < cno::kNumParams; ++p) item.values[p] = loader.proc.value (p);
            item.name = item.patch.name; item.category = item.patch.category; item.pack = item.patch.pack;
            if (onlyCategory.isEmpty() || item.category == onlyCategory)
                items.push_back (std::move (item));
        }
    if (items.empty())
        return 1;

    std::vector<quality::Verdict> verdicts (items.size());
    {
        const int jobs = juce::jlimit (1, 16, option (args, "--jobs", juce::String (juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2))).getIntValue());
        std::vector<std::unique_ptr<Host>> hosts;
        for (int j = 0; j < juce::jmin (jobs, (int) items.size()); ++j) hosts.push_back (std::make_unique<Host>());
        std::atomic<size_t> next { 0 };
        std::vector<std::thread> workers;
        for (auto& h : hosts)
            workers.emplace_back ([&, host = h.get()]
            {
                for (size_t k = next++; k < items.size(); k = next++)
                    if (host->proc.applyState (items[k].patch.toVar (items[k].values.v), true).isEmpty())
                        verdicts[k] = quality::judge (*host, items[k].patch, items[k].values);
            });
        for (auto& w : workers) w.join();
    }

    const auto& t = quality::thresholds();
    std::cout << "Solid limits at M3 = M4 = 0, and polish at today's thresholds (body >= " << t.body << " dB, a bass's >= " << t.bodyBass << " dB, moving >= " << t.moving
              << " oct or flux >= " << t.movingFlux << " dB, twice >= " << t.twice << " dB or " << t.twiceCents << " cents, fizz <= " << t.fizz << " dB, mono loss <= "
              << t.monoLoss << " dB, side below 200 Hz <= " << t.lowSide << " dB). Shipped sounds are only reported." << std::endl;
    juce::String csv = "name,category,pack,source,speak_ms,stop_s,hold_db,solid_ok,body_db,centre_start_hz,centre_end_hz,centre_move_oct,flux_db,"
                       "pitch_move_st,width,stereo_move_db,rhythm,twice_db,twice_cents,fizz_db,mono_loss_db,low_side_db,sources,unison,saturation,recorded,bare,"
                       "layers,variation,solid_misses,polish_misses\n";
    const auto quoted = [] (const juce::String& x) { return "\"" + x.replace ("\"", "\"\"") + "\""; };
    struct Tally { int n = 0, solidApplies = 0, solidOk = 0; std::map<juce::String, int> misses; std::map<juce::String, std::vector<double>> values; };
    std::map<juce::String, Tally> byCategory;
    for (size_t k = 0; k < items.size(); ++k)
    {
        const auto& item = items[k];
        const auto& v = verdicts[k];
        const auto& h = v.held;
        auto& tally = byCategory[item.category];
        ++tally.n;
        if (quality::solidLimits (item.category).applies) { ++tally.solidApplies; tally.solidOk += v.solid.isEmpty() ? 1 : 0; }
        for (const auto& miss : v.polish) ++tally.misses[miss.upToFirstOccurrenceOf (":", false, false)];
        for (const auto& [key, value] : std::initializer_list<std::pair<const char*, double>> {
                 { "body", h.body }, { "move", h.centreMove }, { "flux", h.flux }, { "twice", h.twice }, { "fizz", h.fizz },
                 { "mono", h.monoLoss }, { "lowside", h.lowSide } })
            tally.values[key].push_back (value);
        csv << quoted (item.name) << "," << quoted (item.category) << "," << quoted (item.pack) << "," << item.source << ","
            << juce::String (v.note.speak * 1000.0, 0) << "," << juce::String (v.note.tail, 2) << "," << juce::String (v.note.fade, 1) << ","
            << (v.solid.isEmpty() ? 1 : 0) << "," << juce::String (h.body, 2) << "," << juce::String (h.centreStart, 0) << ","
            << juce::String (h.centreEnd, 0) << "," << juce::String (h.centreMove, 3) << "," << juce::String (h.flux, 2) << ","
            << juce::String (h.pitchMove, 2) << "," << juce::String (h.width, 3) << "," << juce::String (h.stereoMove, 2) << ","
            << juce::String (h.rhythm, 2) << "," << juce::String (h.twice, 3) << "," << juce::String (h.twiceCents, 2) << "," << juce::String (h.fizz, 2) << ","
            << juce::String (h.monoLoss, 2) << "," << juce::String (h.lowSide, 1) << "," << v.layers.sources << "," << (v.layers.unison ? 1 : 0) << ","
            << (v.layers.saturation ? 1 : 0) << "," << (v.layers.recorded ? 1 : 0) << "," << (v.layers.bare() ? 1 : 0) << ","
            << quoted (v.layers.text) << "," << quoted (v.variation) << "," << quoted (v.solid.joinIntoString ("; ")) << ","
            << quoted (v.polish.joinIntoString ("; ")) << "\n";
        if (args.contains ("--each"))
        {
            std::cout << item.category << " / " << item.name << " (" << item.source << "): speaks " << juce::String (v.note.speak * 1000.0, 0) << " ms, stops "
                      << juce::String (v.note.tail, 2) << " s";
            for (const auto& miss : v.solid) std::cout << "\n    solid  " << miss;
            for (const auto& miss : v.polish) std::cout << "\n    polish " << miss;
            std::cout << std::endl;
        }
    }

    const auto spread = [] (std::vector<double> v)
    {
        if (v.empty()) return juce::String ("-");
        std::sort (v.begin(), v.end());
        const auto at = [&v] (double p) { return v[(size_t) juce::roundToInt (p * (double) (v.size() - 1))]; };
        return juce::String (at (0.1), 1) + " / " + juce::String (at (0.5), 1) + " / " + juce::String (at (0.9), 1);
    };
    std::cout << "\ncategory     n   solid    body  moving  twice   fizz   mono   bare   | 10th / median / 90th: body dB, fizz dB, mono loss dB, twice dB" << std::endl;
    for (const auto& [category, tally] : byCategory)
    {
        const auto count = [&tally] (const char* check) { const auto it = tally.misses.find (check); return juce::String (it == tally.misses.end() ? 0 : it->second); };
        std::cout << category.paddedRight (' ', 11) << juce::String (tally.n).paddedLeft (' ', 4)
                  << (tally.solidApplies > 0 ? juce::String (tally.solidOk) + " of " + juce::String (tally.solidApplies) : juce::String ("-")).paddedLeft (' ', 10)
                  << count ("body").paddedLeft (' ', 6) << count ("moving").paddedLeft (' ', 8) << count ("twice").paddedLeft (' ', 7)
                  << count ("fizz").paddedLeft (' ', 7) << count ("mono").paddedLeft (' ', 7) << count ("bare").paddedLeft (' ', 7) << "   | "
                  << spread (tally.values.at ("body")) << ";  " << spread (tally.values.at ("fizz")) << ";  " << spread (tally.values.at ("mono"))
                  << ";  " << spread (tally.values.at ("twice")) << std::endl;
    }
    std::cout << "(solid: sounds within their category's limits; the polish columns count misses where the check applies)" << std::endl;
    if (const juce::String out = option (args, "--csv"); out.isNotEmpty())
        juce::File::getCurrentWorkingDirectory().getChildFile (out).replaceWithText (csv);
    return 0;
}

// The checks of the plan for new sounds, each shown to catch a sound built to miss it and to pass a
// sound built to meet it: the solid limits, the polish checks, the novelty gate, and the name rules
// (genre words, and the instrument and maker words, for a sound made after the plan). --verbose
// lists the checks that pass as well.
int qualityChecks (const juce::StringArray& args)
{
    int checks = 0, problems = 0;
    const bool verbose = args.contains ("--verbose");
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok) { ++problems; std::cout << "FAIL " << what << std::endl; }
        else if (verbose) std::cout << "ok   " << what << std::endl;
    };
    const auto has = [] (const juce::StringArray& misses, const juce::String& check)
    {
        for (const auto& m : misses) if (m.startsWith (check + ":")) return true;
        return false;
    };
    Host host;
    const auto judged = [&host] (bank::Sound sound)
    {
        sound.finishRack();
        if (const auto error = host.proc.applyState (sound.p.patch.toVar (sound.p.values.v), true); error.isNotEmpty())
            std::cout << "FAIL " << sound.p.patch.name << " does not load: " << error << std::endl;
        return quality::judge (host, sound.p.patch, sound.p.values);
    };
    // A full, moving, finished pad: saw and a sine an octave down, through a low-pass that an LFO moves,
    // a per-note random on the cutoff, a little Tube drive, mono below 200 Hz.
    const auto goodPad = [] (const char* category, const char* name)
    {
        bank::Sound s (category, name, "A test sound.");
        s.wave (bank::A, "Saw", 0.0f, 0.7f).wave (bank::B, "Sine", 0.0f, 0.6f).tune (bank::B, -1).off (bank::C)
         .filter (0, cno::FilterType::LP24, 2200.0f, 0.15f).env (0, 0.004f, 0.3f, 1.0f, 0.25f)
         .lfoHz (0, cno::LfoShape::sine(), 0.7f).mod (cno::ModSrc::Lfo1, bank::cut (0), bank::oct (1.0f))
         .mod (cno::ModSrc::Random, bank::cut (0), bank::oct (0.3f)).dist (cno::DistType::Tube, 0.2f, 0.6f);
        return s;
    };

    // ---- solid
    {
        const auto good = judged (goodPad ("Pad", "Test Good Pad"));
        expect (good.solid.isEmpty(), "a quick pad is solid (" + good.solid.joinIntoString ("; ") + ")");
        expect (good.polish.isEmpty(), "a full, moving, varied pad is polished (" + good.polish.joinIntoString ("; ") + ")");
        auto slow = goodPad ("Pad", "Test Slow Pad");
        slow.env (0, 0.8f, 0.3f, 1.0f, 2.5f).set (cno::pid::ReverbOn, 1.0f).set (cno::pid::ReverbMix, 0.4f).set (cno::pid::ReverbDecay, 4.0f);
        const auto washed = judged (slow);
        expect (has (washed.solid, "speaks") && has (washed.solid, "stops"),
                "a pad with a 0.8 s attack, a 2.5 s release and a 4 s reverb is not solid (" + washed.solid.joinIntoString ("; ") + ")");
        auto fading = goodPad ("Pad", "Test Fading Pad");
        fading.env (0, 0.004f, 0.8f, 0.0f, 0.25f);
        expect (has (judged (fading).solid, "holds"), "a pad that dies away under the key does not hold");
        auto bass = goodPad ("Bass", "Test Long Bass");
        bass.env (0, 0.002f, 0.3f, 1.0f, 1.5f);
        expect (has (judged (bass).solid, "stops"), "a bass with a 1.5 s release does not stop within 0.8 s");
        auto riser = goodPad ("FX", "Test Riser");
        riser.env (0, 2.0f, 0.3f, 1.0f, 3.0f);
        expect (judged (riser).solid.isEmpty(), "an effect's slow rise is its gesture: FX has no solid limits");

        // M3 (TIME) and M4 (SPACE) are put at zero before a sound is judged, as the plan measures it:
        // a pad saved with both at full, a slow attack and release and a long reverb behind them
        auto dialled = goodPad ("Pad", "Test Dialled Pad");
        dialled.macro (2, "TIME", 1.0f).mod (cno::ModSrc::Macro3, bank::envP (0, cno::EnvP::Attack), 0.5f).mod (cno::ModSrc::Macro3, bank::envP (0, cno::EnvP::Release), 0.6f)
               .macro (3, "SPACE", 1.0f).reverb (0.0f, 6.0f).mod (cno::ModSrc::Macro4, cno::pid::ReverbMix, 0.6f);
        const auto atZero = judged (dialled);
        dialled.finishRack();
        host.proc.applyState (dialled.p.patch.toVar (dialled.p.values.v), true);
        const auto asSaved = assist::measureNote (host, "Pad", -1);
        expect (atZero.solid.isEmpty() && asSaved.speak > 0.5 && asSaved.tail > 3.0,
                "a pad is judged with M3 and M4 at zero: one that speaks after " + juce::String (juce::roundToInt (asSaved.speak * 1000.0)) + " ms and rings "
                    + juce::String (asSaved.tail, 1) + " s as saved, with both at full, is solid at zero (" + atZero.solid.joinIntoString ("; ") + ")");

        // the plan's table, category by category: the limit itself is met, one step past it is a miss
        struct Row { const char* category; double speakMs, stopSeconds; bool holds; };
        for (const Row& row : { Row { "Pad", 60.0, 1.5, true }, Row { "Vocal", 60.0, 1.5, true }, Row { "Strings", 60.0, 1.5, true }, Row { "Brass", 60.0, 1.5, true },
                                Row { "Chords", 20.0, 1.5, false }, Row { "Lead", 20.0, 1.5, false }, Row { "Arp", 20.0, 1.5, false },
                                Row { "Sequence", 20.0, 1.5, false }, Row { "Keys", 20.0, 1.5, false }, Row { "Pluck", 10.0, 1.2, false },
                                Row { "Bells", 10.0, 2.5, false }, Row { "Bass", 10.0, 0.8, false }, Row { "Texture", 150.0, 2.5, true } })
        {
            assist::Measured met;
            met.speak = row.speakMs / 1000.0;
            met.tail = row.stopSeconds;
            met.fade = -6.0;
            auto late = met, ringing = met, sinking = met, broken = met;
            late.speak += 0.005;                    // (the next point of the grid the speaking moment is found on)
            ringing.tail += 0.05;
            sinking.fade = -6.5;
            broken.finite = false;
            const auto misses = [&row] (const assist::Measured& m) { return quality::solidMisses (row.category, m).joinIntoString ("; "); };
            const juce::String said = misses (met) + " | " + misses (late) + " | " + misses (ringing) + " | " + misses (sinking) + " | " + misses (broken);
            expect (misses (met).isEmpty() && misses (late).startsWith ("speaks:") && misses (ringing).startsWith ("stops:")
                        && misses (sinking).startsWith ("holds:") == row.holds && (row.holds || misses (sinking).isEmpty()) && misses (broken).startsWith ("solid:"),
                    juce::String (row.category) + " is solid when it speaks within " + juce::String (row.speakMs, 0) + " ms and stops within "
                        + juce::String (row.stopSeconds, 1) + " s" + (row.holds ? ", and holds within 6 dB" : "") + ", and not a step past either, nor when it plays what is not a number ("
                        + said + ")");
        }
        assist::Measured gesture;
        gesture.speak = 2.0; gesture.tail = 10.0; gesture.fade = -40.0;
        expect (quality::solidMisses ("Drums", gesture).isEmpty() && quality::solidMisses ("FX", gesture).isEmpty() && quality::solidMisses ("Cinematic", gesture).isEmpty(),
                "Drums, FX and Cinematic have no solid limits");

        // a category the table has no row for is held to something: a template to its role, named in
        // the allowances file, and any other (a misspelt one) is not solid
        assist::Measured fine;
        fine.speak = 0.005; fine.tail = 0.2; fine.fade = 0.0;
        quality::allowForTests ("Test Template Sub: role: Bass");
        const auto asTemplate = quality::solidMisses ("Templates", fine), asTypo = quality::solidMisses ("Pads", fine);
        expect (quality::judgedAs ("Test Template Sub", "Templates") == "Bass" && quality::judgedAs ("Test Template Other", "Templates") == "Templates"
                    && quality::judgedAs ("Test Template Sub", "Pad") == "Pad",
                "a template is judged as the role its allowance line names, and only a template");
        expect (asTemplate.size() == 1 && asTemplate[0].contains ("role") && asTypo.size() == 1 && asTypo[0].startsWith ("solid:")
                    && quality::solidMisses ("Bass", fine).isEmpty(),
                "a new sound in a category with no row of limits (Templates with no role, or \"Pads\") is not solid ("
                    + asTemplate.joinIntoString ("; ") + " | " + asTypo.joinIntoString ("; ") + ")");
    }

    // ---- polish
    {
        auto thin = goodPad ("Pad", "Test Thin Pad");
        thin.off (bank::B).filter (0, cno::FilterType::HP24, 1500.0f, 0.1f);
        expect (has (judged (thin).polish, "body"), "a pad high-passed at 1.5 kHz has no body");

        bank::Sound bare ("Lead", "Test Bare Lead", "A test sound.");
        bare.wave (bank::A, "Saw", 0.0f, 0.8f).off (bank::B).off (bank::C).filter (0, cno::FilterType::LP24, 3000.0f, 0.1f).env (0, 0.002f, 0.3f, 1.0f, 0.2f);
        const auto plain = judged (bare);
        expect (has (plain.polish, "bare"), "one saw with nothing on it is a bare oscillator");
        expect (has (plain.polish, "moving"), "a saw held through a fixed filter does not move (" + plain.polish.joinIntoString ("; ") + ")");
        expect (has (plain.polish, "twice"), "with no drift and no per-note random, two takes of a note are the same");
        auto warmed = bare;
        warmed.dist (cno::DistType::Tube, 0.3f, 0.7f);
        expect (! has (judged (warmed).polish, "bare"), "the same saw through Tube drive is not bare");
        auto drifting = bare;
        drifting.lfoHz (1, cno::LfoShape::sine(), 0.3f).lfoRandom (1, true).mod (cno::ModSrc::Lfo2, bank::fine (bank::A), bank::ct (3.0f));
        const auto drifted = judged (drifting);
        expect (! has (drifted.polish, "twice"), "a smooth random LFO on the pitch makes two takes differ (" + juce::String (drifted.held.twice, 3) + " dB, "
                                                 + juce::String (drifted.held.twiceCents, 2) + " cents)");
        expect (has (plain.polish, "twice") && plain.held.twice < 0.05 && plain.held.twiceCents < 0.2,
                "a bare saw's two takes, which only start at another phase, sound the same (" + juce::String (plain.held.twice, 3) + " dB, "
                + juce::String (plain.held.twiceCents, 2) + " cents)");

        bank::Sound fizzy ("Lead", "Test Fizzy Lead", "A test sound.");
        fizzy.wave (bank::A, "Saw", 0.0f, 0.8f).off (bank::B).off (bank::C).filter (0, cno::FilterType::HP24, 3500.0f, 0.3f)
             .env (0, 0.002f, 0.3f, 1.0f, 0.2f);
        expect (has (judged (fizzy).polish, "fizz"), "a saw high-passed at 3.5 kHz fizzes");

        bank::Sound wide ("Bass", "Test Wide Bass", "A test sound.");
        wide.wave (bank::A, "Sine", 0.0f, 0.8f).pan (bank::A, -1.0f).phase (bank::A, 0.0f, 0.0f)
            .wave (bank::B, "Sine", 0.0f, 0.8f).pan (bank::B, 1.0f).phase (bank::B, 0.5f, 0.0f).off (bank::C).env (0, 0.002f, 0.3f, 1.0f, 0.1f);
        const auto opposed = judged (wide);
        int monoMisses = 0;
        for (const auto& m : opposed.polish) monoMisses += m.startsWith ("mono:") ? 1 : 0;
        expect (monoMisses == 2, "a bass whose two sides cancel loses itself in mono and is not mono below 200 Hz (" + opposed.polish.joinIntoString ("; ") + ")");
        const auto goodBass = judged (goodPad ("Bass", "Test Good Bass"));
        expect (! has (goodBass.polish, "mono"), "a centred bass survives the mono sum");
        bank::Sound sub ("Bass", "Test Plain Sub", "A test sound.");
        sub.wave (bank::A, "Saw", 0.0f, 0.8f).phase (bank::A, 0.0f, 0.0f).wave (bank::B, "Sine", 0.0f, 0.7f).phase (bank::B, 0.0f, 0.0f).tune (bank::B, -1).off (bank::C)
           .filter (0, cno::FilterType::LP24, 900.0f, 0.1f).env (0, 0.002f, 0.3f, 1.0f, 0.1f);
        const auto same = judged (sub);
        expect (same.held.twice < 0.1 && same.held.twiceCents < 0.5 && ! has (same.polish, "twice"),
                "a bass whose takes are the same is not held to \"not identical twice\" (" + same.polish.joinIntoString ("; ") + ")");
        auto widePad = goodPad ("Pad", "Test Wide Pad");
        widePad.unison (bank::A, 5, 0.3f, 0.7f, 1.0f).unison (bank::B, 3, 0.25f, 0.7f, 1.0f);
        const auto spread = judged (widePad);
        expect (has (spread.polish, "mono"), "a pad spread by unison down to its root is not mono below 200 Hz (side " + juce::String (spread.held.lowSide, 1) + " dB)");
        auto narrowed = widePad;
        narrowed.set (cno::pid::StereoOn, 1.0f).set (cno::pid::StereoMono, 200.0f);
        const auto centred = judged (narrowed);
        expect (! has (centred.polish, "mono"), "the same pad with the Stereo effect mono below 200 Hz passes (side " + juce::String (centred.held.lowSide, 1)
                                                + " dB, mono loss " + juce::String (centred.held.monoLoss, 1) + " dB)");

        bank::Sound bell ("Bells", "Test Bright Bell", "A test sound.");
        bell.wave (bank::A, "Saw", 0.0f, 0.8f).off (bank::B).off (bank::C).filter (0, cno::FilterType::HP24, 3500.0f, 0.3f)
            .env (0, 0.002f, 1.0f, 0.0f, 0.5f);
        expect (! has (judged (bell).polish, "fizz"), "a bell's bright partials are its sound: Bells are not held to the fizz check");

        // a short sound: its tone at the start and at the end is taken inside the part of the note it sounds for
        const auto shortPluck = [] (const char* name, float decay, bool falling)
        {
            bank::Sound s ("Pluck", name, "A test sound.");
            s.wave (bank::A, "Saw", 0.0f, 0.7f).wave (bank::B, "Sine", 0.0f, 0.6f).tune (bank::B, -1).off (bank::C)
             .filter (0, cno::FilterType::LP24, falling ? 300.0f : 2000.0f, 0.2f).env (0, 0.002f, decay, 0.0f, 0.08f).env (1, 0.001f, 0.08f, 0.0f, 0.08f);
            if (falling) s.mod (cno::ModSrc::Env2, bank::cut (0), bank::oct (5.0f));
            return s;
        };
        const auto centres = [] (const quality::Verdict& v)
        {
            return "centre " + juce::String (juce::roundToInt (v.held.centreStart)) + " to " + juce::String (juce::roundToInt (v.held.centreEnd)) + " Hz, "
                 + juce::String (v.held.soundingFrames) + " frames";
        };
        const auto falling = judged (shortPluck ("Test Falling Pluck", 0.12f, true)), steady = judged (shortPluck ("Test Steady Pluck", 0.12f, false));
        expect (! has (falling.polish, "moving") && falling.held.centreMove > 1.0,
                "a pluck that is over in an eighth of a second, its filter falling five octaves on the way, moves (" + centres (falling) + ")");
        expect (has (steady.polish, "moving"), "the same pluck through a filter that stays where it is does not (" + centres (steady) + ")");

        // which check holds which category (BankQuality.h), on numbers that miss one check and no other.
        // FX and Cinematic against the mono check are left out: the code lets them off and its two
        // descriptions hold them to it (the audit of 2027-01-01, NT5), and which is meant is not settled.
        const juce::StringArray categories { "Pad", "Vocal", "Strings", "Brass", "Chords", "Lead", "Arp", "Sequence", "Keys", "Pluck", "Bells", "Bass", "Texture",
                                             "Drums", "FX", "Cinematic" };
        quality::LongNote fine;
        fine.body = -5.0; fine.centreMove = 0.2; fine.flux = 3.0; fine.twice = 1.0; fine.twiceCents = 2.0; fine.fizz = -10.0; fine.monoLoss = 0.5; fine.lowSide = -40.0;
        fine.centreStart = 1000.0; fine.centreEnd = 1150.0; fine.soundingFrames = 40;
        quality::Layers two, one;
        two.sources = 2; two.text = "osc A Saw, osc B Sine";
        one.sources = 1; one.text = "osc A Saw";
        juce::StringArray wrong;
        for (const auto& c : categories)
            if (const auto m = quality::polishMisses (c, "Test Table Sound", fine, two); ! m.isEmpty()) wrong.add (c + ": " + m.joinIntoString ("; "));
        expect (wrong.isEmpty(), "numbers that miss nothing miss nothing in any category (" + wrong.joinIntoString (" | ") + ")");
        struct Check { const char* name; juce::StringArray held; std::function<void (quality::LongNote&, const juce::String&)> spoil; };
        const juce::StringArray tonal { "Pad", "Vocal", "Strings", "Brass", "Chords", "Lead", "Arp", "Sequence", "Keys", "Pluck", "Bells", "Bass", "Texture" };
        const auto without = [&tonal] (const char* c) { auto t = tonal; t.removeString (c); return t; };
        auto everyOne = categories;
        everyOne.removeString ("FX");
        everyOne.removeString ("Cinematic");
        for (const Check& check : { Check { "body",   { "Pad", "Chords", "Bass", "Vocal" }, [] (quality::LongNote& h, const juce::String& c) { h.body = c == "Bass" ? -21.0 : -13.0; } },
                                    Check { "moving", tonal,            [] (quality::LongNote& h, const juce::String&) { h.centreMove = 0.01; h.flux = 0.5; } },
                                    Check { "twice",  without ("Bass"), [] (quality::LongNote& h, const juce::String&) { h.twice = 0.05; h.twiceCents = 0.2; } },
                                    Check { "fizz",   without ("Bells"), [] (quality::LongNote& h, const juce::String&) { h.fizz = 1.0; } },
                                    Check { "mono",   everyOne,         [] (quality::LongNote& h, const juce::String&) { h.monoLoss = 4.0; } },
                                    Check { "bare",   tonal,            [] (quality::LongNote&, const juce::String&) {} } })
        {
            wrong.clear();
            for (const auto& c : categories)
            {
                if (juce::String (check.name) == "mono" && (c == "FX" || c == "Cinematic"))
                    continue;
                auto spoiled = fine;
                check.spoil (spoiled, c);
                const auto m = quality::polishMisses (c, "Test Table Sound", spoiled, juce::String (check.name) == "bare" ? one : two);
                const bool held = check.held.contains (c);
                if (held ? ! (m.size() == 1 && m[0].startsWith (juce::String (check.name) + ":")) : ! m.isEmpty())
                    wrong.add (c + (held ? " is not held to it" : " is held to it") + (m.isEmpty() ? juce::String() : " (" + m.joinIntoString ("; ") + ")"));
            }
            expect (wrong.isEmpty(), "a sound that misses the " + juce::String (check.name) + " check alone is failed for it in " + check.held.joinIntoString (", ")
                                         + ", and nowhere else (" + wrong.joinIntoString (" | ") + ")");
        }
        auto still = fine, oneFrame = fine;
        still.centreMove = 0.0; still.flux = 0.0;
        oneFrame = still;
        oneFrame.soundingFrames = 1;
        expect (has (quality::polishMisses ("Pluck", "Test Table Sound", still, two), "moving") && quality::polishMisses ("Pluck", "Test Table Sound", oneFrame, two).isEmpty(),
                "a sound that is loud in one frame alone has no start and end to compare, and is not held to the moving check");
        auto lowSided = fine;
        lowSided.lowSide = -10.0;
        auto thinBass = fine, roundBass = fine;
        thinBass.body = -21.0;
        roundBass.body = -19.0;
        expect (has (quality::polishMisses ("Pad", "Test Table Sound", lowSided, two), "mono") && has (quality::polishMisses ("Drums", "Test Table Sound", lowSided, two), "mono"),
                "a side 10 dB under the middle below 200 Hz is a miss of the mono check too");
        expect (has (quality::polishMisses ("Bass", "Test Table Sound", thinBass, two), "body") && quality::polishMisses ("Bass", "Test Table Sound", roundBass, two).isEmpty()
                    && has (quality::polishMisses ("Pad", "Test Table Sound", roundBass, two), "body"),
                "a bass has body down to -20 dB at 100-500 Hz, where a pad's ends at -12 dB");

        // an exception written in Tests/reference/new-sound-allowances.txt lets that sound off that check, and nothing else
        expect (quality::allowance ("Test Bare Lead", "bare").isEmpty() && has (quality::polishMisses ("Lead", "Test Bare Lead", plain.held, plain.layers), "bare"),
                "(the file lets the test's bare lead off nothing)");
        quality::allowForTests ("Test Bare Lead: bare: a deliberate pure role, says its brief");
        const auto letOff = quality::polishMisses ("Lead", "Test Bare Lead", plain.held, plain.layers);
        expect (! has (letOff, "bare") && has (letOff, "moving") && has (letOff, "twice") && quality::allowance ("Test Bare Lead", "bare") == "a deliberate pure role, says its brief"
                    && has (quality::polishMisses ("Lead", "Test Other Lead", plain.held, plain.layers), "bare"),
                "a line \"Test Bare Lead: bare: ...\" lets that sound off the bare check, not off the others, and lets no other sound off (" + letOff.joinIntoString ("; ") + ")");
    }

    // ---- novelty
    {
        const auto sounds = bankSounds (host.proc);
        const auto find = [&sounds] (const juce::String& n) { for (size_t i = 0; i < sounds.size(); ++i) if (sounds[i].info.name == n) return i; return sounds.size(); };
        const size_t pad = find ("Warm Saw Pad"), kick = find ("Hard Kick");
        expect (pad < sounds.size() && kick < sounds.size(), "the bank has Warm Saw Pad and Hard Kick to test the gate with");
        if (pad < sounds.size() && kick < sounds.size())
        {
            std::vector<BankSound> trial { sounds[pad], sounds[pad], sounds[kick] };
            trial[1].info.name = "Test Near Copy";
            trial[1].values[cno::oscParam (0, cno::OscP::Fine)] += 4.0f;
            std::vector<Heard24> heard;
            for (const auto& s : trial)
            {
                host.proc.applyState (s.patch.toVar (s.values.v), true);
                heard.push_back (hear24 (host, s.info.category));
            }
            const std::vector<size_t> old { 0 };
            expect (noveltyOf (1, trial, heard, old).fails(), "a copy of Warm Saw Pad tuned 4 cents up is too close to it");
            expect (! noveltyOf (2, trial, heard, old).fails(), "a kick is far from a pad");
            auto moving = heard[1];
            moving.pitchMove = heard[0].pitchMove + 2.0f;
            heard[1] = moving;
            expect (! noveltyOf (1, trial, heard, old).fails(), "a near copy that slides two semitones while the pad holds still moves apart, and passes");
        }
    }

    // ---- names
    {
        for (const auto& [name, word] : std::initializer_list<std::pair<const char*, const char*>> {
                 { "Phonk Lead", "phonk" }, { "Lo-Fi Keys", "lo-fi" }, { "R&B Chords", "r&b" }, { "Deep House Chord", "house" }, { "UK Funky Bass", "uk funky" },
                 { "Dub Siren", "dub" }, { "Two-Step Chord", "two-step" }, { "Hyperpop Squeal", "hyperpop" }, { "Exotic Flute", "exotic" },
                 { "Reverse Pop", "" }, { "Housefly", "" }, { "Noise Wall", "" }, { "Hex Drone", "" }, { "Ping Glitch", "" }, { "Metal Clank", "" },
                 { "Tracker Lead", "" }, { "Dubious Pad", "" } })
            expect (genreWordIn (name) == juce::String (word), juce::String (name) + ": the genre word found is \"" + genreWordIn (name) + "\", not \"" + word + "\"");

        bank::Sound named ("Lead", "Phonk Lead", "A test sound.");
        named.wave (bank::A, "Saw").p.patch.pack = "Test";
        const auto ruleSays = [&named] (const char* name, const char* word)
        {
            named.p.patch.name = name;
            for (const auto& problem : factoryRuleProblems (named.p.patch, named.p.values))
                if (problem.contains (word)) return true;
            return false;
        };
        expect (ruleSays ("Phonk Lead", "phonk"), "a new sound called Phonk Lead breaks the genre rule");
        expect (quality::predatesPlan ("Rage Lead") && ! ruleSays ("Rage Lead", "rage"), "Rage Lead predates the plan and keeps its name");
        expect (ruleSays ("Cello Lead", "cello"), "a new synth sound called Cello Lead promises an instrument it is not");
        expect (! ruleSays ("Cellar Lead", "cello") && ! ruleSays ("Cellar Lead", "genre"), "Cellar Lead breaks no name rule");
    }

    std::cout << checks << " checks, " << problems << " problem(s)" << std::endl;
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// A page to listen to one pack on: every sound played the way its category is played (a line for
// basses and leads, chords for keys and pads, a held chord for arps and sequences, hits at four
// strengths for drums, one long note for effects, or a long chord for an effect meant to be played
// as one), with the mod wheel swept over a last held note or chord, as the sound was played,
// where the sound has a mod wheel route. Each has keep / fix / drop and a note; "Save verdicts"
// downloads verdicts.json. Writes build/audition/<pack>/ (or --out <folder>). Opens nothing.
void playForAudition (Host& host, const BankSound& s, std::vector<float>& l, std::vector<float>& r)
{
    const juce::String& c = s.info.category;
    const auto blocks = [] (double seconds) { return (int) (seconds * kRate / kBlock); };
    const auto play = [&] (std::initializer_list<int> notes, int root, double down, double gap, float velocity = 0.8f)
    {
        for (int n : notes) host.noteOn (root + n, velocity);
        host.run (blocks (down), &l, &r);
        for (int n : notes) host.noteOff (root + n);
        host.run (blocks (gap), &l, &r);
    };
    const bool low = c == "Bass";
    const int root = low ? 36 : (c == "Lead" || c == "Bells" || c == "Pluck" ? 60 : 48);
    const bool effect = c == "FX" || c == "Cinematic";
    const bool asChord = effect && playedAsChord (s.info.name);

    host.proc.reset();
    host.controller (1, 0);
    host.run (8);
    if (c == "Drums")
        for (float v : { 0.4f, 0.6f, 0.8f, 1.0f }) play ({ 0 }, 60, 0.25, 0.35, v);
    else if (asChord)
        play ({ 0, 7, 12, 16 }, 48, 3.0, 0.0);
    else if (effect)
        play ({ 0 }, 48, 3.0, 0.0);
    else if (low || c == "Lead")
    {
        int k = 0;
        for (int n : { 0, 0, 12, 0, 3, 5, 7, 3 }) play ({ n }, root, 0.2, 0.05, k++ % 2 == 0 ? 0.95f : 0.6f);
    }
    else if (c == "Arp" || c == "Sequence")
        play ({ 0, 7, 12, 16 }, root, 4.0, 0.0);
    else if (c == "Pad" || c == "Strings" || c == "Texture" || c == "Vocal" || c == "Brass")
    {
        play ({ 0, 7, 12, 16 }, root, 2.6, 0.1);
        play ({ -3, 4, 9, 12 }, root, 2.6, 0.0);
    }
    else
        for (const auto& chord : { std::vector<int> { 0, 4, 7, 12 }, { -3, 0, 4, 9 }, { -7, -3, 0, 5 }, { -5, -1, 2, 7 } })
        {
            for (int n : chord) host.noteOn (root + n, 0.75f);
            host.run (blocks (0.9), &l, &r);
            for (int n : chord) host.noteOff (root + n);
            host.run (blocks (0.1), &l, &r);
        }

    if (routedFrom (s.patch, cno::ModSrc::ModWheel) && c != "Drums")
    {
        const bool mono = low || c == "Lead" || (effect && ! asChord);
        host.run (blocks (0.5), &l, &r);
        const std::vector<int> notes = mono ? std::vector<int> { 0 } : std::vector<int> { 0, 7, 12, 16 };
        for (int n : notes) host.noteOn (root + n, 0.8f);
        for (int step = 0; step <= 40; ++step)                      // the wheel from 0 to full over 2 s
        {
            host.controller (1, juce::roundToInt (127.0 * step / 40.0));
            host.run (blocks (0.05), &l, &r);
        }
        host.run (blocks (0.5), &l, &r);
        for (int n : notes) host.noteOff (root + n);
        host.controller (1, 0);
    }
    host.run (blocks (2.5), &l, &r);
}

int auditionPage (const juce::StringArray& args)
{
    if (args.size() < 2 || args[1].startsWith ("--"))
        return 2;
    const juce::String pack = args[1];
    // --only "A, B, C" lists just those sounds of the pack, for listening again after fixes. The page
    // then keeps its choices and saves its file apart from the full pack's (verdicts-again.json).
    juce::StringArray only = juce::StringArray::fromTokens (option (args, "--only", ""), ",", "");
    only.trim();
    only.removeEmptyStrings();
    const bool again = ! only.isEmpty();
    const juce::String title = again ? pack + ", again" : pack;
    const juce::String slug = title.replace (", ", "_").replaceCharacters (" /\\:", "____");
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--out", "build/audition/" + slug));

    Host host;
    auto sounds = bankSounds (host.proc, pack);
    if (sounds.empty())
    {
        std::cerr << "no factory sound is in a pack called " << pack << " (packs: " << host.proc.presets.packs().joinIntoString (", ") << ")" << std::endl;
        return 1;
    }
    if (again)
    {
        for (const auto& name : only)
            if (std::none_of (sounds.begin(), sounds.end(), [&] (const BankSound& s) { return s.info.name == name; }))
            {
                std::cerr << "no sound called " << name << " is in " << pack << std::endl;
                return 1;
            }
        sounds.erase (std::remove_if (sounds.begin(), sounds.end(), [&] (const BankSound& s) { return ! only.contains (s.info.name); }), sounds.end());
    }
    folder.createDirectory();

    // A sound made after docs/presets-500-plan.md is played beside its nearest older sound (by ear,
    // as `novelty` finds it), with two more verdicts: too close, and thin or plastic. --paired does
    // the same for a shipped pack, against the older sounds outside it. The bank is heard through
    // the cache `similar` keeps (--cache, build/similar-cache.json by default).
    const bool paired = args.contains ("--paired")
                     || std::any_of (sounds.begin(), sounds.end(), [] (const BankSound& s) { return ! quality::predatesPlan (s.info.name); });
    std::map<juce::String, std::pair<BankSound, double>> nearestOf;          // a sound's name -> its nearest older sound and how far
    if (paired)
    {
        const auto all = bankSounds (host.proc);
        const juce::File cacheFile = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--cache", "build/similar-cache.json"));
        const auto heard = hearAll (all, cacheFile, juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2));
        std::vector<size_t> old;
        for (size_t i = 0; i < all.size(); ++i)
            if (quality::predatesPlan (all[i].info.name) && all[i].info.pack != pack) old.push_back (i);
        for (size_t i = 0; i < all.size(); ++i)
            if (all[i].info.pack == pack)
            {
                const Novelty near = noveltyOf (i, all, heard, old);
                if (near.distance < 1.0e8) nearestOf.emplace (all[i].info.name, std::make_pair (all[near.nearest], near.distance));
            }
    }

    juce::String rows;
    int n = 0;
    for (const auto& s : sounds)
    {
        if (const auto error = host.proc.applyState (s.patch.toVar (s.values.v), true); error.isNotEmpty())
        {
            std::cerr << s.info.name << ": " << error << std::endl;
            return 1;
        }
        std::vector<float> l, r;
        playForAudition (host, s, l, r);
        const juce::String file = juce::String (++n).paddedLeft ('0', 3) + " " + PresetManager::legalName (s.info.name) + ".wav";
        if (! writeWav (folder.getChildFile (file), l, r))
        {
            std::cerr << "could not write " << file << std::endl;
            return 1;
        }
        juce::String beside;                       // the nearest older sound, played the same way
        if (const auto it = nearestOf.find (s.info.name); it != nearestOf.end())
        {
            const auto& [near, distance] = it->second;
            std::vector<float> nl, nr;
            if (host.proc.applyState (near.patch.toVar (near.values.v), true).isEmpty())
            {
                playForAudition (host, near, nl, nr);
                const juce::String nearFile = juce::String (n).paddedLeft ('0', 3) + " nearest " + PresetManager::legalName (near.info.name) + ".wav";
                if (writeWav (folder.getChildFile (nearFile), nl, nr))
                    beside << "<p class=meta>Nearest older sound: <b>" << htmlText (near.info.category + " / " + near.info.name) << "</b>, "
                           << juce::String (distance, 1) << " dB apart by ear" << (distance < kNoveltyDb ? " (under the plan's " + juce::String (kNoveltyDb, 1) + " dB)" : juce::String())
                           << "</p><audio class=near controls preload=none src=\"" << juce::URL::addEscapeChars (nearFile, false) << "\"></audio>";
            }
        }

        juce::StringArray macros;
        for (int m = 0; m < cno::kNumMacros; ++m)
            for (int i = 0; i < s.patch.matrix.count; ++i)
                if (s.patch.matrix.c[i].source == cno::ModSrc::Macro1 + m) { macros.add ("M" + juce::String (m + 1) + " " + s.patch.macroName[m]); break; }
        const juce::String id = juce::String (n);
        const auto nearIt = nearestOf.find (s.info.name);
        rows << "<section data-name=\"" << htmlText (s.info.name) << "\" data-category=\"" << htmlText (s.info.category) << "\""
             << (nearIt != nearestOf.end() ? " data-nearest=\"" + htmlText (nearIt->second.first.info.name) + "\" data-distance=\"" + juce::String (nearIt->second.second, 2) + "\""
                                          : juce::String()) << ">"
             << "<h2><span class=n>" << n << "</span> " << htmlText (s.info.name) << " <span class=c>" << htmlText (s.info.category) << "</span></h2>"
             << "<p>" << htmlText (s.info.notes) << "</p>"
             << "<p class=meta>" << htmlText (s.info.tags.joinIntoString (" \xc2\xb7 ")) << (macros.isEmpty() ? juce::String() : "  |  " + htmlText (macros.joinIntoString (", "))) << "</p>"
             << "<audio controls preload=none src=\"" << juce::URL::addEscapeChars (file, false) << "\"></audio>"
             << beside
             << "<div class=v>";
        for (const char* v : { "keep", "fix", "drop" })
            rows << "<label><input type=radio name=v" << id << " value=" << v << "> " << v << "</label>";
        if (paired)
            for (const auto& [v, label] : { std::pair<const char*, const char*> { "too-close", "too close" }, { "thin-plastic", "thin / plastic" } })
                rows << "<label><input type=radio name=v" << id << " value=" << v << "> " << label << "</label>";
        rows << "<input class=note placeholder=\"note (what to fix)\"></div></section>\n";
        std::cout << "  " << file << std::endl;
    }

    juce::String html;
    html << "<!DOCTYPE html><html><head><meta charset=utf-8><title>Cnoidal: " << htmlText (title) << "</title><style>"
            "body{font:14px -apple-system,system-ui,sans-serif;margin:24px auto;max-width:860px;padding:0 16px}"
            "section{border-top:1px solid #ddd;padding:10px 0}h2{font-size:16px;margin:4px 0}.n{color:#999;font-weight:400;margin-right:6px}"
            ".c{color:#777;font-weight:400;font-size:13px;margin-left:8px}p{margin:4px 0}.meta{color:#777;font-size:12px}audio{width:100%;margin:6px 0}"
            ".v{display:flex;gap:14px;align-items:center}.note{flex:1;padding:4px 6px}#bar{position:sticky;top:0;background:#fff;padding:8px 0;"
            "display:flex;gap:12px;align-items:center;border-bottom:1px solid #ddd}button{font:inherit;padding:4px 12px}</style></head><body>"
         << "<h1>" << htmlText (title) << "</h1><p>" << sounds.size() << " sounds. Mark each one keep, fix or drop, add a note for anything to fix, "
            "then save the verdicts. Choices are kept in this browser until then.</p>"
         << (paired ? "<p>Each sound is played, then the older sound nearest to it by ear. Mark <b>too close</b> when the two do the same job, and "
                      "<b>thin / plastic</b> when it sounds small, frozen or cheap. Both count as drops toward the plan's 20 % stop rule.</p>"
                    : "")
         << "<div id=bar><button id=save>Save verdicts</button><span id=count></span></div>\n" << rows
         << "<script>\n"
            "const pack=" << juce::JSON::toString (pack) << ", key='cnoidal-verdicts-'+" << juce::JSON::toString (title) << ";\n"
            "const all=[...document.querySelectorAll('section')];\n"
            "const saved=JSON.parse(localStorage.getItem(key)||'{}');\n"
            "function collect(){return all.map(s=>{const c=s.querySelector('input[type=radio]:checked');return {name:s.dataset.name,category:s.dataset.category,"
            "verdict:c?c.value:'',note:s.querySelector('.note').value,nearest:s.dataset.nearest||'',distance:s.dataset.distance?+s.dataset.distance:null};});}\n"
            "function update(){const v=collect();localStorage.setItem(key,JSON.stringify(Object.fromEntries(v.map(x=>[x.name,x]))));"
            "document.getElementById('count').textContent=v.filter(x=>x.verdict).length+' of '+v.length+' marked';}\n"
            "all.forEach(s=>{const was=saved[s.dataset.name];if(was){const r=s.querySelector('input[value='+was.verdict+']');if(r)r.checked=true;"
            "s.querySelector('.note').value=was.note||'';}s.addEventListener('input',update);});\n"
            "document.getElementById('save').onclick=()=>{const a=document.createElement('a');"
            "a.href=URL.createObjectURL(new Blob([JSON.stringify({pack,verdicts:collect()},null,1)],{type:'application/json'}));"
            "a.download='" << (again ? "verdicts-again.json" : "verdicts.json") << "';a.click();};\n"
            "update();\n"
            "</script></body></html>\n";
    if (! folder.getChildFile ("index.html").replaceWithText (html))
        return 1;
    std::cout << sounds.size() << " sounds of " << title << " written to " << folder.getFullPathName() << ". Open index.html in a browser to listen." << std::endl;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The bench: a score for ASK that a change to the model, the prompts, the reference or the bank
// can be held to (docs/ask-plan.md, step 1).
//
//   CnoidalTool ask-bench run <out folder> [--seeds 1,2] [--round-trip <file>] [--held-out <file>]
//                         [--only round-trip|held-out] [--all] [--limit <n>] [--server <url>]
//   CnoidalTool ask-bench report <run folder> [<another run folder>]
//   CnoidalTool ask-bench listen <out folder> <run folder> [<another run folder>]
//   CnoidalTool ask-bench tally <listening folder> <ratings.json> [--csv <table.csv>]
//   CnoidalTool ask-bench check
//   CnoidalTool ask-bench pick [--per 4]
//
// Round trip: each line of Tests/ask-bench/round-trip.txt is a factory sound and a request written
// from it. ASK answers the request with that sound left out of its starting points, the answer is
// played, and the whole bank is ranked by how near each sound measures to it. The score is where
// the sound the request was written from comes: 1 is nearest. Held out: the requests of
// Tests/ask-bench/held-out.txt, scored on the expectations written after their "|", with sounds to
// listen to. Every request runs once per seed.
namespace bench
{
    juce::File sourceFile (const juce::String& path)        { return juce::File (CNOIDAL_SOURCE_DIR).getChildFile (path); }

    // FNV-1a over the text's bytes: a short, stable name for "the same bank, file or reference".
    juce::String hashOf (const juce::String& text)
    {
        juce::uint64 h = 1469598103934665603ull;
        for (const char* p = text.toRawUTF8(); *p != 0; ++p)
        {
            h ^= (juce::uint8) *p;
            h *= 1099511628211ull;
        }
        return juce::String::toHexString ((juce::int64) h).paddedLeft ('0', 16).substring (0, 12);
    }

    juce::var newObject()                                   { return juce::var (new juce::DynamicObject()); }
    void put (juce::var& o, const juce::String& key, const juce::var& value)    { o.getDynamicObject()->setProperty (key, value); }

    template <typename T>
    void shuffle (std::vector<T>& v, juce::Random& random)
    {
        for (int i = (int) v.size() - 1; i > 0; --i)
            std::swap (v[(size_t) i], v[(size_t) random.nextInt (i + 1)]);
    }

    double median (std::vector<double> v)
    {
        if (v.empty()) return 0.0;
        std::sort (v.begin(), v.end());
        const size_t n = v.size();
        return n % 2 == 1 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
    }


    // ---- how a sound measures ---------------------------------------------------------------
    // One probe for every sound, whatever its category, so that any two can be compared: C3 held
    // for two seconds at velocity 0.8, then three seconds to ring out.
    constexpr int kProbeNote = 48;
    constexpr double kProbeHeld = 2.0, kProbeAfter = 3.0;

    struct Features
    {
        static constexpr int kBands = 8;
        bool audible = false;
        double attack = 0.0;        // log10 of the ms until the 10 ms level first reaches half its loudest
        double held = 0.0;          // dB: the last 0.1 s under the key against the loudest 10 ms (-60 to 0)
        double tail = 0.0;          // log10 of 0.05 + the seconds it rings after the key, down to -40 dB of the loudest
        double bright = 0.0;        // log2 of the centre of the spectrum while held, in Hz, every part weighted by its level
        double motion = 0.0;        // log2 of that centre late in the held note against early in it
        double noise = 0.0;         // spectral flatness while held: 0 a few pure tones, 1 white noise
        double width = 0.0;         // 1 - the correlation of left and right while held: 0 mono, 1 unrelated
        double band[kBands] {};     // dB of the whole while held: below 100 Hz, then octaves, then above 6.4 kHz (-60 to 0)

        // In the order of kWeights.
        std::vector<double> values() const
        {
            std::vector<double> v { attack, held, tail, bright, motion, noise, width };
            for (double b : band) v.push_back (b);
            return v;
        }
    };

    // How much each figure counts once it is scaled by its spread across the bank. The eight bands
    // count together as much as two figures, so the shape of the spectrum cannot outvote the rest.
    const std::vector<double> kWeights { 1.0, 1.0, 1.0, 1.0, 0.5, 1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 };
    const juce::StringArray kFigureNames { "attack", "held", "tail", "bright", "motion", "noise", "width",
                                           "band <100", "band 100", "band 200", "band 400", "band 800", "band 1.6k", "band 3.2k", "band >6.4k" };

    Features measureProbe (const std::vector<float>& l, const std::vector<float>& r, size_t held)
    {
        Features f;
        const auto rmsOf = [&l, &r] (size_t from, size_t to)
        {
            double sum = 0.0;
            for (size_t k = from; k < to; ++k) sum += 0.5 * ((double) l[k] * l[k] + (double) r[k] * r[k]);
            return to > from ? std::sqrt (sum / (double) (to - from)) : 0.0;
        };

        const size_t frame = (size_t) (0.010 * kRate), hop = frame / 2;
        double loudest = 0.0;
        for (size_t k = 0; k + frame <= held; k += hop) loudest = juce::jmax (loudest, rmsOf (k, k + frame));
        if (loudest < 1.0e-5)                                       // under -100 dB: nothing to measure
            return f;
        f.audible = true;

        double attackMs = 1000.0 * kProbeHeld;
        for (size_t k = 0; k + frame <= held; k += hop)
            if (rmsOf (k, k + frame) >= 0.5 * loudest) { attackMs = 1000.0 * (double) k / kRate; break; }
        f.attack = std::log10 (juce::jmax (1.0, attackMs));

        const size_t last = (size_t) (0.1 * kRate);
        f.held = juce::jlimit (-60.0, 0.0, 20.0 * std::log10 (juce::jmax (1.0e-9, rmsOf (held - last, held)) / loudest));

        const size_t step = (size_t) (0.05 * kRate);
        double tail = 0.0;
        for (size_t k = held; k + step <= l.size(); k += step)
            if (rmsOf (k, k + step) > 0.01 * loudest) tail = (double) (k + step - held) / kRate;
        f.tail = std::log10 (tail + 0.05);

        double lr = 0.0, ll = 0.0, rr = 0.0;
        for (size_t k = 0; k < held; ++k) { lr += (double) l[k] * r[k]; ll += (double) l[k] * l[k]; rr += (double) r[k] * r[k]; }
        f.width = ll > 0.0 && rr > 0.0 ? juce::jlimit (0.0, 2.0, 1.0 - lr / std::sqrt (ll * rr)) : 1.0;

        // the spectrum: frames of 8192 samples every 0.15 s of the held note, from 0.15 s
        constexpr int order = 13, size = 1 << order;
        std::vector<double> total ((size_t) size / 2, 0.0), one ((size_t) size / 2, 0.0);
        std::vector<std::complex<float>> buffer ((size_t) size);
        const auto centre = [] (const std::vector<double>& power)
        {
            double top = 0.0;
            for (size_t k = 1; k < power.size(); ++k) top = juce::jmax (top, power[k]);
            double sum = 0.0, weight = 0.0;
            for (size_t k = 1; k < power.size(); ++k)
                if (power[k] > top * 1.0e-6)                                    // within 60 dB of the strongest part
                {
                    const double level = std::sqrt (power[k]);
                    sum += level * (double) k * kRate / (double) size;
                    weight += level;
                }
            return weight > 0.0 ? sum / weight : 20.0;
        };
        double firstCentre = 0.0, lastCentre = 0.0;
        int frames = 0;
        for (size_t from = (size_t) (0.15 * kRate); from + (size_t) size <= held; from += (size_t) (0.15 * kRate))
        {
            for (int i = 0; i < size; ++i)
            {
                const float window = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size);
                buffer[(size_t) i] = { 0.5f * (l[from + (size_t) i] + r[from + (size_t) i]) * window, 0.0f };
            }
            cno::fft (buffer.data(), size, false);
            for (int k = 1; k < size / 2; ++k)
            {
                one[(size_t) k] = std::norm (buffer[(size_t) k]);
                total[(size_t) k] += one[(size_t) k];
            }
            const double c = centre (one);
            if (frames == 0) firstCentre = c;
            lastCentre = c;
            ++frames;
        }
        if (frames == 0)
            return f;

        f.bright = std::log2 (juce::jmax (20.0, centre (total)));
        f.motion = frames > 1 ? std::log2 (juce::jmax (20.0, lastCentre) / juce::jmax (20.0, firstCentre)) : 0.0;

        double top = 0.0, all = 0.0, bands[Features::kBands] {};
        for (int k = 1; k < size / 2; ++k)
        {
            const double hz = (double) k * kRate / (double) size, power = total[(size_t) k];
            const int b = hz < 100.0 ? 0 : juce::jmin (Features::kBands - 1, 1 + (int) std::floor (std::log2 (hz / 100.0)));
            bands[b] += power;
            all += power;
            top = juce::jmax (top, power);
        }
        for (int b = 0; b < Features::kBands; ++b)
            f.band[b] = all > 0.0 ? juce::jlimit (-60.0, 0.0, 10.0 * std::log10 (juce::jmax (bands[b] / all, 1.0e-12))) : -60.0;

        double logSum = 0.0, sum = 0.0;
        int n = 0;
        for (int k = 1; k < size / 2; ++k)
        {
            const double hz = (double) k * kRate / (double) size;
            if (hz < 50.0 || hz > 16000.0) continue;
            const double power = total[(size_t) k] + top * 1.0e-12 + 1.0e-30;
            logSum += std::log (power);
            sum += power;
            ++n;
        }
        f.noise = n > 0 && sum > 0.0 ? juce::jlimit (0.0, 1.0, std::exp (logSum / n) / (sum / n)) : 0.0;
        return f;
    }

    Features probe (assist::Player& player, const assist::Sound& sound)
    {
        if (! player.load (sound))
            return {};
        player.reset();
        player.run (8);
        std::vector<float> l, r;
        player.noteOn (kProbeNote, 0.8f);
        player.run ((int) (kProbeHeld * kRate / kBlock), &l, &r);
        player.noteOff (kProbeNote);
        const size_t held = l.size();
        player.run ((int) (kProbeAfter * kRate / kBlock), &l, &r);
        return measureProbe (l, r, held);
    }

    // ---- the bank, and where a sound falls in it ---------------------------------------------
    struct BankEntry
    {
        juce::String name, category, pack, notes;
        assist::Sound sound;
        bool eligible = false;      // can be a round-trip sound: not a template, and no step sequencer (ASK is not taught them)
        Features features;
        std::vector<double> values;
    };

    struct Bank
    {
        std::vector<BankEntry> sounds;
        std::vector<double> spread;                 // each figure's standard deviation across the bank
        juce::String hash;

        int indexOf (const juce::String& name) const
        {
            for (size_t i = 0; i < sounds.size(); ++i)
                if (sounds[i].name == name) return (int) i;
            return -1;
        }

        double distance (const std::vector<double>& a, const std::vector<double>& b) const
        {
            double sum = 0.0;
            for (size_t k = 0; k < a.size(); ++k)
            {
                const double d = kWeights[k] * (a[k] - b[k]) / spread[k];
                sum += d * d;
            }
            return std::sqrt (sum);
        }

        // Where `target` comes among the whole bank by how near each sound is to `values`: 1 is
        // nearest. Ties count in the target's favour. `nearest` gets the nearest sound of all.
        int rank (const std::vector<double>& values, int target, int* nearest = nullptr) const
        {
            const double own = distance (values, sounds[(size_t) target].values);
            int closer = 0, best = -1;
            double bestDistance = 1.0e300;
            for (size_t i = 0; i < sounds.size(); ++i)
            {
                const double d = distance (values, sounds[i].values);
                if ((int) i != target && d < own) ++closer;
                if (d < bestDistance) { bestDistance = d; best = (int) i; }
            }
            if (nearest != nullptr) *nearest = best;
            return closer + 1;
        }
    };

    Bank loadBank (Host& host)
    {
        Bank bank;
        juce::String everything;
        for (const auto& info : host.proc.presets.presets())
        {
            if (! info.factory) continue;
            juce::String error;
            const juce::var data = host.proc.presets.load (info, error);
            BankEntry e;
            if (! assist::Sound::fromVar (data, e.sound, error))
            {
                std::cout << "Cannot read the factory sound " << info.name << ": " << error << std::endl;
                continue;
            }
            e.name = info.name;
            e.category = info.category;
            e.pack = info.pack;
            e.notes = info.notes;
            e.eligible = info.category != "Templates" && ! assist::usesSequencers (e.sound);
            e.features = probe (host, e.sound);
            e.values = e.features.values();
            everything << info.category << "/" << info.name << "\n" << juce::JSON::toString (data, true) << "\n";
            bank.sounds.push_back (std::move (e));
        }
        bank.hash = hashOf (everything);

        const size_t dims = kWeights.size();
        bank.spread.assign (dims, 1.0);
        std::vector<double> mean (dims, 0.0), square (dims, 0.0);
        int n = 0;
        for (const auto& e : bank.sounds)
            if (e.features.audible)
            {
                ++n;
                for (size_t k = 0; k < dims; ++k) { mean[k] += e.values[k]; square[k] += e.values[k] * e.values[k]; }
            }
        for (size_t k = 0; k < dims && n > 1; ++k)
        {
            const double m = mean[k] / n;
            bank.spread[k] = juce::jmax (1.0e-3, std::sqrt (juce::jmax (0.0, square[k] / n - m * m)));
        }
        return bank;
    }

    // ---- the requests ------------------------------------------------------------------------
    struct Line
    {
        juce::String kind;          // "rt" (round trip) or "ho" (held out)
        int number = 0;             // within its kind, from 1
        juce::String preset;        // round trip: the factory sound the request was written from
        juce::String request, expect;
        bool follow = false;        // held out: changes the sound of the line before
    };

    // `name | request` per line; # starts a comment.
    std::vector<Line> roundTripLines (const juce::File& file)
    {
        std::vector<Line> lines;
        for (const auto& raw : juce::StringArray::fromLines (file.loadFileAsString()))
        {
            const juce::String line = raw.trim();
            if (line.isEmpty() || line.startsWith ("#") || ! line.containsChar ('|')) continue;
            Line l;
            l.kind = "rt";
            l.number = (int) lines.size() + 1;
            l.preset = line.upToFirstOccurrenceOf ("|", false, false).trim();
            l.request = line.fromFirstOccurrenceOf ("|", false, false).trim();
            lines.push_back (l);
        }
        return lines;
    }

    // One request per line, > for a change to the sound before, expectations after a |, as in
    // Tests/ai-expectations.txt.
    std::vector<Line> heldOutLines (const juce::File& file)
    {
        std::vector<Line> lines;
        for (const auto& raw : juce::StringArray::fromLines (file.loadFileAsString()))
        {
            juce::String line = raw.trim();
            if (line.isEmpty() || line.startsWith ("#")) continue;
            Line l;
            l.kind = "ho";
            l.number = (int) lines.size() + 1;
            l.follow = line.startsWith (">");
            if (l.follow) line = line.substring (1).trim();
            l.expect = line.fromFirstOccurrenceOf ("|", false, false).trim();
            l.request = line.upToFirstOccurrenceOf ("|", false, false).trim();
            lines.push_back (l);
        }
        return lines;
    }

    // About `most` of the lines, spread evenly through the file and kept in whole groups: a
    // round-trip sound with all its requests, a held-out sound with the changes made to it. The
    // files are in category order, so the first lines alone would test only the first categories.
    std::vector<Line> spread (const std::vector<Line>& lines, int most)
    {
        std::vector<std::vector<Line>> groups;
        for (const auto& l : lines)
        {
            const bool joins = ! groups.empty() && (l.kind == "rt" ? groups.back().front().preset == l.preset : l.follow);
            if (! joins) groups.emplace_back();
            groups.back().push_back (l);
        }
        const auto take = [&groups] (size_t count)
        {
            std::vector<Line> out;
            for (size_t i = 0; i < count; ++i)
                for (const auto& l : groups[i * groups.size() / count]) out.push_back (l);
            return out;
        };
        if (most <= 0 || groups.empty() || (int) lines.size() <= most)
            return lines;
        std::vector<Line> best = take (1);
        for (size_t count = 2; count <= groups.size(); ++count)
        {
            auto candidate = take (count);
            if ((int) candidate.size() > most) break;
            best = std::move (candidate);
        }
        return best;
    }

    // A request from every round-trip sound of the bank: the first sentence of its notes (--all).
    std::vector<Line> wholeBankLines (const Bank& bank)
    {
        std::vector<Line> lines;
        for (const auto& e : bank.sounds)
            if (e.eligible && firstSentence (e.notes).isNotEmpty())
            {
                Line l;
                l.kind = "rt";
                l.number = (int) lines.size() + 1;
                l.preset = e.name;
                l.request = firstSentence (e.notes);
                lines.push_back (l);
            }
        return lines;
    }

    // ---- one request -------------------------------------------------------------------------
    struct Runner
    {
        Runner (assist::SoundDesigner& d, Host& h, const Bank& b, const juce::File& f) : designer (d), host (h), bank (b), folder (f) {}

        // Asks, measures and writes one request. `audio` also writes a sound to listen to.
        juce::var run (const Line& line, int seed, bool audio, ProgressDots* dots)
        {
            const bool roundTrip = line.kind == "rt";
            designer.seed = seed;
            designer.leaveOut.clear();
            if (roundTrip) designer.leaveOut.add (line.preset);
            const bool follow = line.follow && designer.hasSound();
            if (! follow) designer.startNew();
            const assist::Heard before = follow ? designer.heard() : assist::Heard();

            const assist::Turn turn = dots != nullptr ? designer.ask (line.request, std::ref (*dots)) : designer.ask (line.request);
            if (dots != nullptr) dots->end();

            juce::var r = newObject();
            const juce::String stem = line.kind + "-" + juce::String (line.number).paddedLeft ('0', 3) + "-s" + juce::String (seed);
            put (r, "kind", line.kind);
            put (r, "line", line.number);
            put (r, "seed", seed);
            put (r, "request", line.request);
            put (r, "follow", follow);
            put (r, "ok", turn.ok);
            put (r, "error", turn.error);
            put (r, "startedFrom", turn.startedFrom);
            put (r, "candidates", turn.candidates.joinIntoString ("|"));
            put (r, "seconds", turn.seconds);
            put (r, "modelSeconds", turn.modelSeconds);
            put (r, "calls", turn.calls);
            put (r, "repairs", turn.repairs);
            put (r, "replyTokens", turn.replyTokens);
            put (r, "changes", (int) turn.changes.size());
            put (r, "missedAim", turn.missed.size());
            put (r, "problems", turn.problems.size());

            const int target = roundTrip ? bank.indexOf (line.preset) : -1;
            if (roundTrip)
            {
                put (r, "preset", line.preset);
                put (r, "presetCategory", target >= 0 ? bank.sounds[(size_t) target].category : juce::String());
                put (r, "bankSize", (int) bank.sounds.size());
            }

            if (! turn.ok || ! designer.hasSound())
            {
                if (roundTrip) put (r, "rank", (int) bank.sounds.size());
                else
                {
                    // A request that failed met none of its expectations. (They used to be left
                    // out of the count on both sides, so a version that failed its hard requests
                    // met a larger share of what was left than one that answered them.)
                    put (r, "expectations", scoredCount (scoreExpectations (line.expect, before, {}, {})));
                    put (r, "met", 0);
                }
                return r;
            }

            const assist::Sound sound = designer.sound();
            put (r, "name", sound.patch.name);
            put (r, "category", sound.patch.category);
            put (r, "file", stem);
            folder.getChildFile ("sounds").createDirectory();
            folder.getChildFile ("sounds").getChildFile (stem + PresetManager::fileExtension()).replaceWithText (juce::JSON::toString (sound.toVar(), false));

            if (roundTrip && target >= 0)
            {
                const Features f = probe (host, sound);
                int nearest = -1;
                const int rank = f.audible ? bank.rank (f.values(), target, &nearest) : (int) bank.sounds.size();
                put (r, "rank", rank);
                if (nearest >= 0)
                {
                    put (r, "nearest", bank.sounds[(size_t) nearest].name);
                    put (r, "nearestCategory", bank.sounds[(size_t) nearest].category);
                }
                if (const int start = bank.indexOf (turn.startedFrom); start >= 0)
                    put (r, "startRank", bank.rank (bank.sounds[(size_t) start].values, target));
                // the nearest of the candidates as they are, before any edit: what 3 MORE offers at once
                int bestCandidate = -1;
                for (const auto& c : turn.candidates)
                    if (const int i = bank.indexOf (c); i >= 0)
                    {
                        const int k = bank.rank (bank.sounds[(size_t) i].values, target);
                        bestCandidate = bestCandidate < 0 ? k : juce::jmin (bestCandidate, k);
                    }
                if (bestCandidate >= 0)
                    put (r, "bestCandidateRank", bestCandidate);
            }
            else if (! roundTrip)
            {
                int met = 0;
                const auto scored = scoreExpectations (line.expect, before, turn.heard, sound);
                const juce::String scoredText = expectationsText (scored, met);
                put (r, "expectations", scoredCount (scored));
                put (r, "met", met);
                put (r, "expected", scoredText);
            }

            if (audio)
            {
                std::vector<float> l, rr;
                if (host.proc.applyState (sound.toVar(), true).isEmpty())
                {
                    playDemo (host, sound.patch.category, l, rr, slowStart (sound), demoGlides (sound));
                    writeWav (folder.getChildFile ("sounds").getChildFile (stem + ".wav"), l, rr);
                    put (r, "audio", stem + ".wav");
                }
            }
            return r;
        }

        assist::SoundDesigner& designer;
        Host& host;
        const Bank& bank;
        juce::File folder;
    };

    // ---- scores ------------------------------------------------------------------------------
    std::vector<juce::var> readResults (const juce::File& folder)
    {
        std::vector<juce::var> out;
        for (const auto& line : juce::StringArray::fromLines (folder.getChildFile ("results.jsonl").loadFileAsString()))
            if (line.trim().isNotEmpty())
            {
                const juce::var v = juce::JSON::parse (line);
                if (v.isObject()) out.push_back (v);
            }
        return out;
    }

    struct Score
    {
        int seed = 0;
        int roundTrip = 0, heldOut = 0, failed = 0;
        double top1 = 0.0, top5 = 0.0, medianRank = 0.0;
        double startTop5 = 0.0, startMedian = 0.0;
        double candidateMedian = 0.0;   // the nearest of a new sound's candidates, unedited
        double sameCategory = 0.0;      // the answer was filed in the category of the sound the request came from
        int expectations = 0, met = 0;
        double newSeconds = 0.0, changeSeconds = 0.0;
    };

    Score scoreOf (const std::vector<juce::var>& results, int seed)
    {
        Score s;
        s.seed = seed;
        std::vector<double> ranks, startRanks, candidateRanks, fresh, changes;
        int top1 = 0, top5 = 0, startTop5 = 0, same = 0;
        for (const auto& r : results)
        {
            if ((int) r["seed"] != seed) continue;
            if (! (bool) r["ok"]) ++s.failed;
            ((bool) r["follow"] ? changes : fresh).push_back ((double) r["seconds"]);
            if (r["kind"].toString() == "rt")
            {
                ++s.roundTrip;
                const int rank = (int) r["rank"];
                ranks.push_back (rank);
                top1 += rank == 1 ? 1 : 0;
                top5 += rank <= 5 ? 1 : 0;
                same += (bool) r["ok"] && r["category"].toString() == r["presetCategory"].toString() ? 1 : 0;
                if (r.hasProperty ("startRank"))
                {
                    const int start = (int) r["startRank"];
                    startRanks.push_back (start);
                    startTop5 += start <= 5 ? 1 : 0;
                }
                if (r.hasProperty ("bestCandidateRank"))
                    candidateRanks.push_back ((int) r["bestCandidateRank"]);
            }
            else
            {
                ++s.heldOut;
                s.expectations += (int) r["expectations"];
                s.met += (int) r["met"];
            }
        }
        if (s.roundTrip > 0)
        {
            s.top1 = 100.0 * top1 / s.roundTrip;
            s.top5 = 100.0 * top5 / s.roundTrip;
            s.medianRank = median (ranks);
            s.sameCategory = 100.0 * same / s.roundTrip;
        }
        if (! startRanks.empty())
        {
            s.startTop5 = 100.0 * startTop5 / (double) startRanks.size();
            s.startMedian = median (startRanks);
        }
        if (! candidateRanks.empty())
            s.candidateMedian = median (candidateRanks);
        const auto mean = [] (const std::vector<double>& v) { double t = 0.0; for (double x : v) t += x; return v.empty() ? 0.0 : t / (double) v.size(); };
        s.newSeconds = mean (fresh);
        s.changeSeconds = mean (changes);
        return s;
    }

    std::vector<int> seedsIn (const std::vector<juce::var>& results)
    {
        std::set<int> seeds;
        for (const auto& r : results) seeds.insert ((int) r["seed"]);
        return { seeds.begin(), seeds.end() };
    }

    // One figure of a run across its seeds: every seed's value, their mean and their range.
    struct Figure
    {
        juce::String name, unit;
        std::vector<double> values;
        bool higherIsBetter = true;
        double mean() const          { double t = 0.0; for (double v : values) t += v; return values.empty() ? 0.0 : t / (double) values.size(); }
        double low() const           { return values.empty() ? 0.0 : *std::min_element (values.begin(), values.end()); }
        double high() const          { return values.empty() ? 0.0 : *std::max_element (values.begin(), values.end()); }
    };

    std::vector<Figure> figuresOf (const std::vector<juce::var>& results)
    {
        std::vector<Figure> f {
            { "Round trip: the sound itself is nearest", "%", {}, true },
            { "Round trip: the sound itself among the nearest 5", "%", {}, true },
            { "Round trip: its median rank", "", {}, false },
            { "Round trip: filed in the sound's own category", "%", {}, true },
            { "Its starting point alone: among the nearest 5", "%", {}, true },
            { "Its starting point alone: median rank", "", {}, false },
            { "Best of its candidates, unedited: median rank", "", {}, false },
            { "Held out: expectations met", "%", {}, true },
            { "Requests that failed", "", {}, false },
            { "Seconds per new sound", "s", {}, false },
            { "Seconds per change", "s", {}, false },
        };
        for (int seed : seedsIn (results))
        {
            const Score s = scoreOf (results, seed);
            const bool rt = s.roundTrip > 0, ho = s.heldOut > 0;
            if (rt) { f[0].values.push_back (s.top1); f[1].values.push_back (s.top5); f[2].values.push_back (s.medianRank); f[3].values.push_back (s.sameCategory);
                      f[4].values.push_back (s.startTop5); f[5].values.push_back (s.startMedian);
                      if (s.candidateMedian > 0.0) f[6].values.push_back (s.candidateMedian); }
            if (ho && s.expectations > 0) f[7].values.push_back (100.0 * s.met / s.expectations);
            f[8].values.push_back (s.failed);
            if (s.newSeconds > 0.0) f[9].values.push_back (s.newSeconds);
            if (s.changeSeconds > 0.0) f[10].values.push_back (s.changeSeconds);
        }
        return f;
    }

    juce::String figureText (double v, const juce::String& unit)
    {
        const bool whole = std::abs (v - std::round (v)) < 0.05;
        const juce::String digits = std::abs (v) < 10.0 && unit != "%" && ! whole ? juce::String (v, 1) : juce::String (juce::roundToInt (v));
        return digits + (unit == "%" ? "%" : (unit.isNotEmpty() ? " " + unit : juce::String()));
    }

    juce::String describe (const Figure& f)
    {
        if (f.values.empty()) return "-";
        juce::String text = figureText (f.mean(), f.unit);
        if (f.values.size() > 1)
            text << " (seeds: " << figureText (f.low(), f.unit) << " to " << figureText (f.high(), f.unit) << ")";
        return text;
    }

    juce::var readRun (const juce::File& folder)        { return juce::JSON::parse (folder.getChildFile ("run.json")); }
    int scorerOf (const juce::var& run)                 { return run.hasProperty ("scorer") ? (int) run["scorer"] : 1; }

    juce::String runHeading (const juce::File& folder)
    {
        const juce::var run = readRun (folder);
        juce::String text = folder.getFileName() + ": " + run["model"].toString() + ", commit " + run["commit"].toString()
                          + ", bank of " + run["bankSize"].toString() + " sounds (" + run["bank"].toString() + "), reference " + run["reference"].toString()
                          + ", synonyms " + (run.hasProperty ("synonyms") ? run["synonyms"].toString() : juce::String ("none"));
        if ((bool) run["all"]) text << ", the whole bank";
        text << ", expectations scored by version " << scorerOf (run) << (run.hasProperty ("rescoredFrom") ? " (rescored)" : "");
        return text;
    }

    // The scores of one run, or of two side by side. Returns the text it printed.
    juce::String report (const juce::File& a, const juce::File& b = {})
    {
        juce::String text;
        const auto resultsA = readResults (a);
        if (resultsA.empty())
            return "No results in " + a.getFullPathName() + "\n";
        const auto figuresA = figuresOf (resultsA);
        const juce::var runA = readRun (a);
        const int bankSize = (int) runA["bankSize"];
        int roundTrip = 0, heldOut = 0;
        if (const auto seeds = seedsIn (resultsA); ! seeds.empty())
        {
            const Score s = scoreOf (resultsA, seeds.front());
            roundTrip = s.roundTrip;
            heldOut = s.heldOut;
        }

        if (b == juce::File())
        {
            text << runHeading (a) << "\n" << "Seeds: " << juce::String (seedsIn (resultsA).size()) << ". Per seed: "
                 << roundTrip << " round-trip and " << heldOut << " held-out requests.\n\n";
            for (const auto& f : figuresA)
                if (! f.values.empty())
                    text << "  " << f.name.paddedRight (' ', 52) << describe (f) << "\n";
            if (bankSize > 0 && roundTrip > 0)
                text << "\n  By chance the sound would be among the nearest 5 " << juce::String (500.0 / bankSize, 1) << "% of the time, at a median rank of "
                     << bankSize / 2 << ".\n";
            return text;
        }

        const auto resultsB = readResults (b);
        const auto figuresB = figuresOf (resultsB);
        const juce::var runB = readRun (b);
        text << "A  " << runHeading (a) << "\nB  " << runHeading (b) << "\n";
        if (runA["bank"] != runB["bank"])
            text << "\nThe two runs used different banks, so their round-trip ranks are not comparable.\n";
        if (runA["roundTripFile"] != runB["roundTripFile"] || runA["heldOutFile"] != runB["heldOutFile"] || runA["limit"] != runB["limit"])
            text << "\nThe two runs asked different requests (another file, --only or --limit), so their scores are not comparable.\n";
        if (scorerOf (runA) != scorerOf (runB))
            text << "\nThe two runs' expectations were scored by different versions of the scorer, so their held-out figures are not comparable:"
                    " rescore the older one first (ask-bench rescore).\n";
        text << "\n  " << juce::String().paddedRight (' ', 52) << juce::String ("A").paddedRight (' ', 30) << juce::String ("B").paddedRight (' ', 30) << "B - A\n";
        for (size_t i = 0; i < figuresA.size(); ++i)
        {
            const auto& fa = figuresA[i];
            const auto& fb = figuresB[i];
            if (fa.values.empty() && fb.values.empty()) continue;
            text << "  " << fa.name.paddedRight (' ', 52) << describe (fa).paddedRight (' ', 30) << describe (fb).paddedRight (' ', 30);
            if (! fa.values.empty() && ! fb.values.empty())
            {
                const double change = fb.mean() - fa.mean();
                const double spread = juce::jmax (fa.high() - fa.low(), fb.high() - fb.low());
                text << (change >= 0.0 ? "+" : "") << figureText (change, fa.unit);
                if (fa.values.size() < 2 || fb.values.size() < 2)
                    text << "  (one seed: no spread to judge by)";
                else if (std::abs (change) <= spread)
                    text << "  within the spread";
                else
                    text << "  beyond the spread, " << ((change > 0.0) == fa.higherIsBetter ? "better" : "worse");
            }
            text << "\n";
        }
        return text;
    }

    // ---- run ---------------------------------------------------------------------------------
    juce::String commitHere()
    {
        juce::ChildProcess git;
        if (! git.start (juce::StringArray { "git", "-C", CNOIDAL_SOURCE_DIR, "rev-parse", "--short", "HEAD" })) return "unknown";
        juce::String commit = git.readAllProcessOutput().trim();
        juce::ChildProcess status;
        if (status.start (juce::StringArray { "git", "-C", CNOIDAL_SOURCE_DIR, "status", "--porcelain", "--untracked-files=no" })
            && status.readAllProcessOutput().trim().isNotEmpty())
            commit << " with uncommitted changes";
        return commit.isNotEmpty() ? commit : "unknown";
    }

    std::vector<int> seedsFrom (const juce::String& text)
    {
        std::vector<int> seeds;
        for (const auto& t : juce::StringArray::fromTokens (text, ",", ""))
            if (t.trim().containsOnly ("0123456789") && t.trim().isNotEmpty()) seeds.push_back (t.trim().getIntValue());
        return seeds;
    }

    int run (const juce::StringArray& args)
    {
        if (args.size() < 3 || args[2].startsWith ("--"))
        {
            std::cout << "usage: CnoidalTool ask-bench run <out folder> [--seeds 1,2] [--round-trip <file>] [--held-out <file>] "
                         "[--only round-trip|held-out] [--all] [--limit <n>] [--server <url>]" << std::endl;
            return 2;
        }
        const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
        if (folder.getChildFile ("results.jsonl").exists())
        {
            std::cout << folder.getFullPathName() << " already holds a run. Name a new folder." << std::endl;
            return 2;
        }
        const std::vector<int> seeds = seedsFrom (option (args, "--seeds", "1,2"));
        const juce::String only = option (args, "--only");
        const bool all = args.contains ("--all");
        const int limit = option (args, "--limit", "0").getIntValue();
        const juce::File roundTripFile = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--round-trip", sourceFile ("Tests/ask-bench/round-trip.txt").getFullPathName()));
        const juce::File heldOutFile = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--held-out", sourceFile ("Tests/ask-bench/held-out.txt").getFullPathName()));
        if (seeds.empty() || (only.isNotEmpty() && only != "round-trip" && only != "held-out"))
        {
            std::cout << "--seeds takes numbers such as 1,2 and --only takes round-trip or held-out." << std::endl;
            return 2;
        }

        juce::StringArray studioArgs (args);
        studioArgs.add ("--out");
        studioArgs.add (folder.getFullPathName());
        Studio studio (studioArgs);
        if (! modelIsReady (studio))
            return 1;

        std::cout << "Measuring the factory bank ... " << std::flush;
        const Bank bank = loadBank (studio.host);
        std::cout << bank.sounds.size() << " sounds." << std::endl;

        std::vector<Line> roundTrip, heldOut;
        if (only != "held-out")  roundTrip = all ? wholeBankLines (bank) : roundTripLines (roundTripFile);
        if (only != "round-trip") heldOut = heldOutLines (heldOutFile);
        if (limit > 0)
        {
            roundTrip = spread (roundTrip, limit);
            heldOut = spread (heldOut, limit);
        }
        for (const auto& l : roundTrip)
            if (bank.indexOf (l.preset) < 0)
            {
                std::cout << "The round-trip file names " << l.preset << ", which is not in the bank. CnoidalTool ask-bench check lists every such line." << std::endl;
                return 2;
            }
        if (roundTrip.empty() && heldOut.empty())
        {
            std::cout << "No requests to run." << std::endl;
            return 2;
        }

        folder.createDirectory();
        juce::var meta = newObject();
        put (meta, "date", juce::Time::getCurrentTime().toISO8601 (true));
        put (meta, "commit", commitHere());
        put (meta, "model", studio.client.name());
        juce::Array<juce::var> seedList;
        for (int s : seeds) seedList.add (s);
        put (meta, "seeds", seedList);
        put (meta, "bank", bank.hash);
        put (meta, "bankSize", (int) bank.sounds.size());
        put (meta, "reference", hashOf (assist::referenceText()));
        put (meta, "synonyms", hashOf (assist::SynonymTable::factoryText()));
        put (meta, "scorer", expectationScorer);
        put (meta, "all", all);
        put (meta, "limit", limit);
        put (meta, "roundTripFile", only == "held-out" ? juce::String() : (all ? juce::String ("whole bank") : roundTripFile.getFileName() + " " + hashOf (roundTripFile.loadFileAsString())));
        put (meta, "heldOutFile", only == "round-trip" ? juce::String() : heldOutFile.getFileName() + " " + hashOf (heldOutFile.loadFileAsString()));
        folder.getChildFile ("run.json").replaceWithText (juce::JSON::toString (meta, false));

        const size_t total = (roundTrip.size() + heldOut.size()) * seeds.size();
        int changes = 0;
        for (auto& line : heldOut)
            changes += line.follow ? 1 : 0;
        // the first two-hour run, on an M5 Pro: 43 s for a new sound (a third needed a repair), 12 s for a change
        const double minutes = ((double) (total - (size_t) changes * seeds.size()) * 43.0 + (double) changes * (double) seeds.size() * 12.0) / 60.0;
        std::cout << total << " requests (" << roundTrip.size() << " round trip and " << heldOut.size() << " held out, " << seeds.size()
                  << " seed(s)); at about 43 s for a new sound and 12 s for a change that is about "
                  << (minutes < 90.0 ? juce::String (juce::roundToInt (minutes)) + " minutes." : juce::String (minutes / 60.0, 1) + " hours.") << std::endl;
        if (! readReference (studio))
            return 1;

        Runner runner (studio.designer, studio.host, bank, folder);
        const juce::File results = folder.getChildFile ("results.jsonl");
        size_t done = 0;
        for (size_t s = 0; s < seeds.size(); ++s)
            for (const auto* list : { &roundTrip, &heldOut })
                for (const auto& line : *list)
                {
                    ++done;
                    std::cout << "\n[" << done << "/" << total << ", seed " << seeds[s] << "] " << (line.kind == "rt" ? line.preset + ": " : juce::String (line.follow ? "  then: " : ""))
                              << line.request << std::endl;
                    ProgressDots dots;
                    const juce::var r = runner.run (line, seeds[s], line.kind == "ho" && s == 0, &dots);
                    results.appendText (juce::JSON::toString (r, true) + "\n");
                    if (! (bool) r["ok"])
                        std::cout << "Failed: " << r["error"].toString() << std::endl;
                    else
                    {
                        std::cout << "-> " << r["name"].toString() << " (" << r["category"].toString() << ")";
                        if (r["startedFrom"].toString().isNotEmpty()) std::cout << ", started from " << r["startedFrom"].toString();
                        if (line.kind == "rt") std::cout << ": rank " << r["rank"].toString() << " of " << bank.sounds.size()
                                                         << (r.hasProperty ("startRank") ? " (its starting point " + r["startRank"].toString() + ")" : juce::String());
                        else if ((int) r["expectations"] > 0) std::cout << ": " << r["expected"].toString();
                        std::cout << ", " << juce::String ((double) r["seconds"], 1) << " s" << std::endl;
                    }
                }

        const juce::String summary = report (folder);
        folder.getChildFile ("summary.txt").replaceWithText (summary);
        std::cout << "\n" << summary << "\nResults in " << folder.getFullPathName() << std::endl;
        return 0;
    }

    // ---- rescoring ---------------------------------------------------------------------------
    // Holds the held-out sounds a run saved to the expectations as scoreExpectations reads them now,
    // by playing them again: no model. Writes a new run folder whose results differ from the old
    // one's only in the expectations; the old folder stays as it was, since another run may be
    // compared with it. The new folder's sounds/ is a link to the old one's. Returns how many
    // results scored differently, or -1 (with `error` set) when it could not rescore.
    int rescoreRun (const juce::File& from, const juce::File& to, const juce::File& heldOutFile, juce::String& error)
    {
        auto results = readResults (from);
        if (results.empty()) { error = "No results in " + from.getFullPathName(); return -1; }
        if (to.exists()) { error = to.getFullPathName() + " already exists."; return -1; }
        juce::var run = readRun (from);
        const juce::String asked = run["heldOutFile"].toString();
        const juce::String have = heldOutFile.getFileName() + " " + hashOf (heldOutFile.loadFileAsString());
        if (asked != have)
        {
            error = "The run asked the held-out requests of \"" + asked + "\", and " + heldOutFile.getFullPathName() + " is \"" + have + "\".";
            return -1;
        }
        std::map<int, Line> lines;
        for (const auto& l : heldOutLines (heldOutFile)) lines[l.number] = l;

        Host host;
        std::map<int, assist::Heard> last;          // per seed: the sound a change was asked of, as the run had it
        int changed = 0;
        juce::String out;
        for (auto& r : results)
        {
            if (r["kind"].toString() == "ho" && (bool) r["ok"] && r["file"].toString().isNotEmpty())
            {
                const int seed = (int) r["seed"];
                const juce::File preset = from.getChildFile ("sounds").getChildFile (r["file"].toString() + PresetManager::fileExtension());
                assist::Sound sound;
                juce::String why;
                if (! assist::Sound::fromVar (juce::JSON::parse (preset), sound, why))
                {
                    error = preset.getFileName() + " cannot be read: " + why;
                    return -1;
                }
                const assist::Heard heard = hear (host, sound);
                const assist::Heard before = (bool) r["follow"] ? last[seed] : assist::Heard();
                last[seed] = heard;

                int met = 0;
                const auto scored = scoreExpectations (lines[(int) r["line"]].expect, before, heard, sound);
                const juce::String text = expectationsText (scored, met);
                if (met != (int) r["met"] || text != r["expected"].toString()) ++changed;
                put (r, "expectations", scoredCount (scored));
                put (r, "met", met);
                put (r, "expected", text);
            }
            else if (r["kind"].toString() == "ho" && lines.count ((int) r["line"]) > 0)
            {
                // a request that failed: its expectations count, none of them met (see Runner::run)
                const assist::Heard before = (bool) r["follow"] ? last[(int) r["seed"]] : assist::Heard();
                const int count = scoredCount (scoreExpectations (lines[(int) r["line"]].expect, before, {}, {}));
                if (! r.hasProperty ("expectations") || (int) r["expectations"] != count || (int) r["met"] != 0) ++changed;
                put (r, "expectations", count);
                put (r, "met", 0);
            }
            out << juce::JSON::toString (r, true) << "\n";
        }

        to.createDirectory();
        put (run, "rescoredFrom", from.getFullPathName());
        put (run, "rescored", juce::Time::getCurrentTime().toISO8601 (true));
        put (run, "scorer", expectationScorer);
        to.getChildFile ("run.json").replaceWithText (juce::JSON::toString (run, false));
        to.getChildFile ("results.jsonl").replaceWithText (out);
        if (from.getChildFile ("sounds").isDirectory())
            from.getChildFile ("sounds").createSymbolicLink (to.getChildFile ("sounds"), false);
        return changed;
    }

    int rescore (const juce::StringArray& args)
    {
        if (args.size() < 4)
        {
            std::cout << "usage: CnoidalTool ask-bench rescore <run folder> <new folder> [--held-out <file>]" << std::endl;
            return 2;
        }
        const juce::File from = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
        const juce::File to = juce::File::getCurrentWorkingDirectory().getChildFile (args[3]);
        const juce::File heldOutFile = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--held-out", sourceFile ("Tests/ask-bench/held-out.txt").getFullPathName()));
        juce::String error;
        const int changed = rescoreRun (from, to, heldOutFile, error);
        if (changed < 0)
        {
            std::cout << error << std::endl;
            return 1;
        }
        std::cout << changed << " held-out results scored differently from " << from.getFileName() << ".\n\n" << report (to) << std::endl;
        return 0;
    }

    // ---- listening ---------------------------------------------------------------------------
    // Why a sound falls short, ticked on the listening page under its rating: a fixed list, so that
    // a few hundred verdicts can be counted and set against what the run measured. ratings.json
    // keeps the ids, so an id is never changed; reasons may be added.
    struct Reason { juce::String id, label, hint; };
    const std::vector<Reason> kReasons {
        { "too-subtle",      "too subtle / no audible change", {} },
        { "wrong-setting",   "wrong setting changed",          {} },
        { "no-body",         "lacks body or low end",          {} },
        { "wrong-kind",      "wrong kind of sound",            "for example a hat when a kick was asked for" },
        { "fake-instrument", "fake-sounding real instrument",  {} },
        { "artifact",        "unwanted artifact",              "extra stacked notes, ringing" },
        { "mood-missed",     "mood or style missed",           {} },
        { "other",           "other",                          "say what in the note" },
    };

    bool knownReason (const juce::String& id)
    {
        return std::any_of (kReasons.begin(), kReasons.end(), [&id] (const Reason& r) { return r.id == id; });
    }

    juce::String reasonLabel (const juce::String& id)
    {
        for (const auto& r : kReasons)
            if (r.id == id) return r.label;
        return id;
    }

    // A run's held-out results of one seed by line, and for each change the requests that made the
    // sound it changed ("warm pad / brighter").
    struct HeldOut
    {
        std::map<int, juce::var> byLine;
        std::map<int, juce::String> previous;
    };

    HeldOut heldOutOf (const std::vector<juce::var>& results, int seed)
    {
        HeldOut h;
        juce::String made;
        for (const auto& r : results)
        {
            if ((int) r["seed"] != seed || r["kind"].toString() != "ho") continue;
            const int line = (int) r["line"];
            h.byLine[line] = r;
            if ((bool) r["follow"]) h.previous[line] = made;
            // (a request that failed made nothing: the next change starts from what there was before it, or from nothing)
            if ((bool) r["ok"])              made = (bool) r["follow"] ? made + " / " + r["request"].toString() : r["request"].toString();
            else if (! (bool) r["follow"])   made.clear();
        }
        return h;
    }

    // A page of the held-out sounds of one or two runs (the first seed of each), in an order of its
    // own and with nothing that says which run made which. key.json says; the page does not read it.
    // Returns 0, or 1 or 2 with `message` saying why not.
    int writeListeningPage (const juce::File& out, const std::vector<juce::File>& runs, juce::String& message)
    {
        if (out.getChildFile ("key.json").exists())
        {
            message = out.getFullPathName() + " already holds a listening page. Name a new folder.";
            return 2;
        }

        // line -> what each run made of it (its first seed's held-out result)
        std::map<int, std::vector<juce::var>> byLine;
        std::map<int, juce::String> requestOf, previousOf;
        for (size_t k = 0; k < runs.size(); ++k)
        {
            const auto results = readResults (runs[k]);
            const auto seeds = seedsIn (results);
            if (seeds.empty())
            {
                message = "No results in " + runs[k].getFullPathName();
                return 2;
            }
            const HeldOut held = heldOutOf (results, seeds.front());
            for (const auto& [line, r] : held.byLine)
            {
                requestOf[line] = r["request"].toString();
                if (const auto p = held.previous.find (line); p != held.previous.end()) previousOf[line] = p->second;
                if (! r.hasProperty ("audio")) continue;
                juce::var entry = r.clone();
                put (entry, "run", (int) k);
                put (entry, "path", runs[k].getChildFile ("sounds").getChildFile (r["audio"].toString()).getFullPathName());
                byLine[line].push_back (entry);
            }
        }
        std::vector<int> lines;
        for (const auto& [line, entries] : byLine)
            if (entries.size() == runs.size()) lines.push_back (line);
        if (lines.empty())
        {
            message = "No held-out request has a sound in every run.";
            return 2;
        }

        juce::Random random;
        const juce::String page = juce::String::toHexString (random.nextInt64()).substring (0, 8);
        shuffle (lines, random);
        out.getChildFile ("audio").createDirectory();

        juce::var key = newObject();
        put (key, "page", page);
        juce::Array<juce::var> runNames;
        for (const auto& r : runs) runNames.add (r.getFullPathName());
        put (key, "runs", runNames);
        juce::var sounds = newObject();

        juce::String rows;
        int item = 0, count = 0;
        for (int line : lines)
        {
            auto entries = byLine[line];
            shuffle (entries, random);
            ++item;
            const bool edit = previousOf.count (line) > 0;
            rows << "<section><h2><span class=n>" << item << "</span> " << htmlText (requestOf[line]) << "</h2>";
            if (edit)
                rows << "<p class=meta>A change to the sound made for: " << htmlText (previousOf[line]) << "</p>";
            for (size_t k = 0; k < entries.size(); ++k)
            {
                const juce::String id = juce::String::toHexString (random.nextInt64()).substring (0, 10);
                if (! juce::File (entries[k]["path"].toString()).copyFileTo (out.getChildFile ("audio").getChildFile (id + ".wav")))
                {
                    message = "Could not copy " + entries[k]["path"].toString();
                    return 1;
                }
                juce::var s = newObject();
                put (s, "run", entries[k]["run"]);
                put (s, "line", line);
                put (s, "seed", entries[k]["seed"]);
                put (s, "request", requestOf[line]);
                put (s, "name", entries[k]["name"]);
                put (s, "item", item);
                put (s, "choice", (int) k + 1);
                put (s, "edit", edit);
                put (s, "previous", edit ? previousOf[line] : juce::String());
                put (sounds, id, s);
                ++count;
                rows << "<div class=s data-id=" << id << ">" << (entries.size() > 1 ? "<b>" + juce::String ((int) k + 1) + "</b>" : juce::String())
                     << "<audio controls preload=none src=\"audio/" << id << ".wav\"></audio><span class=v>";
                for (int score = 1; score <= 5; ++score)
                    rows << "<label><input type=radio name=r" << id << " value=" << score << "> " << score << "</label>";
                rows << "</span><input class=note placeholder=\"note\"><div class=why>";
                for (const auto& reason : kReasons)
                    rows << "<label" << (reason.hint.isNotEmpty() ? " title=\"" + htmlText (reason.hint) + "\"" : juce::String())
                         << "><input type=checkbox value=" << reason.id << ">" << htmlText (reason.label) << "</label>";
                rows << "</div></div>";
            }
            rows << "</section>\n";
        }
        put (key, "sounds", sounds);
        out.getChildFile ("key.json").replaceWithText (juce::JSON::toString (key, false));

        juce::Array<juce::var> reasonList;
        juce::StringArray reasonWords;
        for (const auto& reason : kReasons)
        {
            juce::var r = newObject();
            put (r, "id", reason.id);
            put (r, "label", reason.label);
            reasonList.add (r);
            reasonWords.add ("<i>" + htmlText (reason.label) + "</i>" + (reason.hint.isNotEmpty() ? " (" + htmlText (reason.hint) + ")" : juce::String()));
        }

        juce::String html;
        html << "<!DOCTYPE html><html><head><meta charset=utf-8><title>ASK, by ear</title><style>"
                "body{font:14px -apple-system,system-ui,sans-serif;margin:24px auto;max-width:860px;padding:0 16px}"
                "section{border-top:1px solid #ddd;padding:10px 0}h2{font-size:16px;margin:4px 0}.n{color:#999;font-weight:400;margin-right:6px}"
                "p{margin:4px 0}.meta{color:#777;font-size:12px}.s{display:flex;flex-wrap:wrap;gap:6px 10px;align-items:center;margin:6px 0}audio{flex:1}"
                ".v{display:flex;gap:8px}.note{width:180px;padding:4px 6px}"
                ".why{flex-basis:100%;display:flex;flex-wrap:wrap;gap:4px 6px}.why label{font-size:12px;color:#555;border:1px solid #ddd;"
                "border-radius:12px;padding:1px 8px 1px 4px;cursor:pointer}.why input{margin:0 4px 0 0;vertical-align:-2px}"
                ".why label:has(input:checked){background:#fbe3d9;border-color:#d99a80;color:#000}"
                "#bar{position:sticky;top:0;background:#fff;padding:8px 0;z-index:1;"
                "display:flex;gap:12px;align-items:center;border-bottom:1px solid #ddd}button{font:inherit;padding:4px 12px}</style></head><body>"
             << "<h1>ASK, by ear</h1><p>" << count << " sounds for " << item << " requests, in no particular order. Rate how well each sound answers its "
                "request, 1 (not at all) to 5 (exactly), then save the ratings. Choices are kept in this browser until then.</p>"
             << "<p>Under a sound that falls short, tick every reason that applies: " << reasonWords.joinIntoString ("; ")
             << ". The note is for anything the reasons leave out.</p>"
             << "<div id=bar><button id=save>Save ratings</button><span id=count></span></div>\n" << rows
             << "<script>\n"
                "const page=" << juce::JSON::toString (page) << ", key='cnoidal-ask-ratings-'+page, reasons=" << juce::JSON::toString (reasonList, true) << ";\n"
                "const all=[...document.querySelectorAll('.s')];\n"
                "const saved=JSON.parse(localStorage.getItem(key)||'{}');\n"
                "function collect(){return all.map(s=>{const c=s.querySelector('input[type=radio]:checked');return {sound:s.dataset.id,"
                "score:c?Number(c.value):0,reasons:[...s.querySelectorAll('.why input:checked')].map(x=>x.value),note:s.querySelector('.note').value};});}\n"
                "function update(){const v=collect();localStorage.setItem(key,JSON.stringify(Object.fromEntries(v.map(x=>[x.sound,x]))));"
                "document.getElementById('count').textContent=v.filter(x=>x.score).length+' of '+v.length+' rated, '"
                "+v.filter(x=>x.reasons.length).length+' with reasons';}\n"
                "all.forEach(s=>{const was=saved[s.dataset.id];if(was){const r=s.querySelector('input[type=radio][value=\"'+was.score+'\"]');if(r)r.checked=true;"
                "(was.reasons||[]).forEach(v=>{const x=s.querySelector('.why input[value=\"'+v+'\"]');if(x)x.checked=true;});"
                "s.querySelector('.note').value=was.note||'';}s.addEventListener('input',update);s.addEventListener('change',update);});\n"
                "document.getElementById('save').onclick=()=>{const a=document.createElement('a');"
                "a.href=URL.createObjectURL(new Blob([JSON.stringify({page,reasons,ratings:collect()},null,1)],{type:'application/json'}));"
                "a.download='ratings.json';document.body.appendChild(a);a.click();a.remove();};\n"
                "update();\n"
                "</script></body></html>\n";
        if (! out.getChildFile ("index.html").replaceWithText (html))
        {
            message = "Could not write " + out.getChildFile ("index.html").getFullPathName();
            return 1;
        }
        message = juce::String (count) + " sounds for " + juce::String (item) + " requests written to " + out.getFullPathName()
                + ". Open index.html in a browser to listen; then CnoidalTool ask-bench tally " + out.getFullPathName() + " <ratings.json> [--csv <table.csv>].";
        return 0;
    }

    int listen (const juce::StringArray& args)
    {
        if (args.size() < 4)
        {
            std::cout << "usage: CnoidalTool ask-bench listen <out folder> <run folder> [<another run folder>]" << std::endl;
            return 2;
        }
        std::vector<juce::File> runs;
        for (int i = 3; i < args.size() && i < 5; ++i)
            runs.push_back (juce::File::getCurrentWorkingDirectory().getChildFile (args[i]));
        juce::String message;
        const int result = writeListeningPage (juce::File::getCurrentWorkingDirectory().getChildFile (args[2]), runs, message);
        std::cout << message << std::endl;
        return result;
    }

    // ---- what the ears said ------------------------------------------------------------------
    struct Rating
    {
        juce::String sound, note;
        int score = 0;                  // 1 to 5; 0 not rated
        juce::StringArray reasons;      // ids from kReasons
    };

    // ratings.json as the page saves it: {"page", "reasons": [{"id", "label"}], "ratings": [{"sound",
    // "score", "reasons", "note"}]}. A file saved before the page had reasons has none in its
    // ratings, and reads as ratings with no reason given.
    std::vector<Rating> readRatings (const juce::var& file)
    {
        std::vector<Rating> out;
        if (const auto* list = file["ratings"].getArray())
            for (const auto& r : *list)
            {
                Rating x;
                x.sound = r["sound"].toString();
                x.score = juce::isPositiveAndNotGreaterThan ((int) r["score"], 5) ? (int) r["score"] : 0;
                x.note = r["note"].toString();
                if (const auto* reasons = r["reasons"].getArray())
                    for (const auto& id : *reasons) x.reasons.addIfNotAlreadyThere (id.toString());
                out.push_back (x);
            }
        return out;
    }

    // One sound of a listening page: its rating and, while the run that made it is where key.json
    // says, its result from that run's results.jsonl.
    struct Verdict
    {
        juce::String sound, request, previous;
        int run = 0, line = 0, seed = 0, item = 0, choice = 0;
        bool edit = false;              // a change to the sound before (a > line of the requests)
        Rating rating;
        juce::var result;               // void when the run cannot be read
    };

    // Every sound on the page, in the page's order.
    std::vector<Verdict> verdictsOf (const juce::var& key, const std::vector<Rating>& ratings, juce::StringArray& warnings)
    {
        std::map<juce::String, Rating> rated;
        for (const auto& r : ratings) rated[r.sound] = r;

        std::vector<std::vector<juce::var>> results;
        if (const auto* runs = key["runs"].getArray())
            for (const auto& run : *runs)
                results.push_back (readResults (juce::File (run.toString())));

        std::map<std::pair<int, int>, HeldOut> held;        // (run, seed) ->
        std::set<int> unread;
        bool keySaysEdits = true;
        std::vector<Verdict> out;
        if (auto* sounds = key["sounds"].getDynamicObject())
            for (const auto& p : sounds->getProperties())
            {
                const juce::var& s = p.value;
                Verdict v;
                v.sound = p.name.toString();
                v.run = (int) s["run"];
                v.line = (int) s["line"];
                v.seed = (int) s["seed"];
                v.item = (int) s["item"];
                v.choice = (int) s["choice"];
                v.request = s["request"].toString();
                if (const auto r = rated.find (v.sound); r != rated.end()) v.rating = r->second;
                if (juce::isPositiveAndBelow (v.run, (int) results.size()) && ! results[(size_t) v.run].empty())
                {
                    auto h = held.find ({ v.run, v.seed });
                    if (h == held.end()) h = held.emplace (std::make_pair (v.run, v.seed), heldOutOf (results[(size_t) v.run], v.seed)).first;
                    if (const auto r = h->second.byLine.find (v.line); r != h->second.byLine.end()) v.result = r->second;
                    if (const auto q = h->second.previous.find (v.line); q != h->second.previous.end()) { v.edit = true; v.previous = q->second; }
                }
                else
                    unread.insert (v.run);
                if (s.hasProperty ("edit"))                         // pages written before 31 December 2026 do not say
                {
                    v.edit = (bool) s["edit"];
                    v.previous = s["previous"].toString();
                }
                else
                    keySaysEdits = false;
                out.push_back (v);
            }

        const auto* runs = key["runs"].getArray();
        for (int run : unread)
            warnings.add ("No results in " + (runs != nullptr ? (*runs)[run].toString() : juce::String ("run ") + juce::String (run))
                          + ", so its sounds have no measurements" + (keySaysEdits ? juce::String() : juce::String (", and its changes count as new sounds")) + ".");
        std::stable_sort (out.begin(), out.end(), [] (const Verdict& a, const Verdict& b)
                          { return std::tie (a.item, a.choice, a.run, a.line) < std::tie (b.item, b.choice, b.run, b.line); });
        return out;
    }

    struct Counts
    {
        int rated = 0, total = 0;
        int byScore[6] {};
        std::map<juce::String, std::array<int, 6>> reasons;     // id -> how many sounds were given it, by rating 1 to 5
        std::array<int, 6> none {};                             // sounds rated with no reason ticked, by rating
        int reasonsUnrated = 0;                                 // sounds with reasons ticked and no rating

        int reason (const juce::String& id, int score) const
        {
            const auto r = reasons.find (id);
            return r != reasons.end() && juce::isPositiveAndNotGreaterThan (score, 5) ? r->second[(size_t) score] : 0;
        }
    };

    // Per run: [0] every sound, [1] new sounds, [2] changes to the sound before.
    std::vector<std::array<Counts, 3>> countsOf (const std::vector<Verdict>& verdicts, int numRuns)
    {
        std::vector<std::array<Counts, 3>> out ((size_t) juce::jmax (0, numRuns));
        for (const auto& v : verdicts)
        {
            if (! juce::isPositiveAndBelow (v.run, numRuns)) continue;
            for (auto* c : { &out[(size_t) v.run][0], &out[(size_t) v.run][v.edit ? 2 : 1] })
            {
                const int score = v.rating.score;
                if (score < 1)
                {
                    c->reasonsUnrated += v.rating.reasons.isEmpty() ? 0 : 1;
                    continue;
                }
                ++c->rated;
                c->total += score;
                ++c->byScore[score];
                for (const auto& id : v.rating.reasons) ++c->reasons[id][(size_t) score];
                if (v.rating.reasons.isEmpty()) ++c->none[(size_t) score];
            }
        }
        return out;
    }

    juce::String runLetter (int run)                { return juce::String::charToString ((juce::juce_wchar) ('A' + run)); }

    // The ratings per run, and for new sounds and changes apart, the reasons given at each rating.
    juce::String tallyText (const juce::var& key, const std::vector<Verdict>& verdicts)
    {
        const auto* runs = key["runs"].getArray();
        const int numRuns = runs != nullptr ? runs->size() : 0;
        const auto counts = countsOf (verdicts, numRuns);
        const auto scores = [] (const Counts& c)
        {
            juce::String t;
            t << c.rated << " rated, average " << (c.rated == 0 ? juce::String ("-") : juce::String ((double) c.total / c.rated, 2))
              << "  (1: " << c.byScore[1] << ", 2: " << c.byScore[2] << ", 3: " << c.byScore[3] << ", 4: " << c.byScore[4] << ", 5: " << c.byScore[5] << ")";
            return t;
        };
        const auto columns = [] (const std::array<int, 6>& n)
        {
            juce::String t;
            int all = 0;
            for (int score = 1; score <= 5; ++score) { t << juce::String (n[(size_t) score]).paddedLeft (' ', 4); all += n[(size_t) score]; }
            return t + juce::String (all).paddedLeft (' ', 5);
        };

        juce::String text;
        for (int k = 0; k < numRuns; ++k)
        {
            const auto& c = counts[(size_t) k];
            text << (numRuns > 1 ? runLetter (k) + "  " : juce::String()) << (*runs)[k].toString() << "\n"
                 << "   " << scores (c[0]) << "\n"
                 << "   new sounds: " << scores (c[1]) << "\n"
                 << "   changes:    " << scores (c[2]) << "\n\n";

            juce::StringArray ids;
            for (const auto& r : kReasons) ids.add (r.id);
            for (const auto& [id, n] : c[0].reasons) ids.addIfNotAlreadyThere (id);
            const juce::String scale = "   1   2   3   4   5  all";
            text << "   " << juce::String ("Reasons, by rating").paddedRight (' ', 34) << juce::String ("new sounds").paddedRight (' ', 28) << "changes\n"
                 << "   " << juce::String().paddedRight (' ', 31) << scale << "   " << scale << "\n";
            for (const auto& id : ids)
            {
                std::array<int, 6> fresh {}, changed {};
                for (int score = 1; score <= 5; ++score) { fresh[(size_t) score] = c[1].reason (id, score); changed[(size_t) score] = c[2].reason (id, score); }
                text << "   " << reasonLabel (id).paddedRight (' ', 31) << columns (fresh) << "   " << columns (changed) << "\n";
            }
            text << "   " << juce::String ("no reason given").paddedRight (' ', 31) << columns (c[1].none) << "   " << columns (c[2].none) << "\n";
            if (c[0].reasonsUnrated > 0)
                text << "   " << c[0].reasonsUnrated << " sound(s) have reasons ticked but no rating, and are not counted.\n";
            text << "\n";
        }
        if (numRuns == 2)
        {
            std::map<int, std::map<int, int>> byLine;           // line -> run -> score
            for (const auto& v : verdicts)
                if (v.rating.score > 0) byLine[v.line][v.run] = v.rating.score;
            int a = 0, b = 0, same = 0;
            for (const auto& [line, perRun] : byLine)
                if (perRun.size() == 2)
                {
                    const int x = perRun.at (0), y = perRun.at (1);
                    (x > y ? a : (y > x ? b : same))++;
                }
            text << "Requests rated in both: A better " << a << ", B better " << b << ", the same " << same << ".\n";
        }
        return text;
    }

    // The figures a held-out result's expectations were scored on, read back from the text that
    // expectationsText wrote ("brighter NO (1000 to 1150), attack>250 yes (312)"), one column per
    // quantity, so that what was heard can be set against how far the sound moved.
    const juce::StringArray kMeasured { "expectations missed", "brightness Hz before", "brightness Hz", "brightness change oct",
                                        "note start Hz", "note end Hz", "opening oct", "tail s before", "tail s", "tail change x",
                                        "speak ms before", "speak ms", "speak change x", "held dB", "pitch off st" };

    std::map<juce::String, juce::String> measuredOf (const juce::String& expected)
    {
        std::map<juce::String, juce::String> m;
        juce::StringArray missed;
        juce::String rest = expected.trim();
        while (rest.isNotEmpty())
        {
            const int open = rest.indexOf (" (");
            const int close = open < 0 ? -1 : rest.indexOfChar (open, ')');
            if (close < 0) break;
            const juce::String head = rest.substring (0, open), got = rest.substring (open + 2, close);
            rest = rest.substring (close + 1).trimCharactersAtStart (", ");
            const juce::String word = head.upToLastOccurrenceOf (" ", false, false);
            if (head.endsWith (" NO")) missed.add (word);           // (not " yes", and not " unscored")

            const auto pair = [&m, &got] (const juce::String& before, const juce::String& after, const juce::String& change, bool octaves)
            {
                if (! got.contains (" to ")) return;
                const juce::String from = got.upToFirstOccurrenceOf (" to ", false, false), to = got.fromFirstOccurrenceOf (" to ", false, false);
                m[before] = from;
                m[after] = to;
                const double a = from.getDoubleValue(), b = to.getDoubleValue();
                if (a > 0.0 && b > 0.0) m[change] = juce::String (octaves ? std::log2 (b / a) : b / a, 2);
            };
            if (word.containsAnyOf ("<>"))
            {
                const juce::String what = word.substring (0, word.indexOfAnyOf ("<>"));
                if (what == "attack" || what == "held" || what == "tail" || what == "bright")
                    m[what == "attack" ? "speak ms" : (what == "held" ? "held dB" : (what == "tail" ? "tail s" : "brightness Hz"))] = got;
            }
            else if (word == "brighter" || word == "darker")    pair ("brightness Hz before", "brightness Hz", "brightness change oct", true);
            else if (word == "opens" || word == "closes")       pair ("note start Hz", "note end Hz", "opening oct", true);
            else if (word == "longer" || word == "shorter")     pair ("tail s before", "tail s", "tail change x", false);
            else if (word == "slower" || word == "faster")      pair ("speak ms before", "speak ms", "speak change x", false);
            else if (word == "tuned")                           m["pitch off st"] = got.upToFirstOccurrenceOf (" st", false, false);
            else if (word.startsWith ("on:") || word.startsWith ("off:"))   m["switch " + word.fromFirstOccurrenceOf (":", false, false)] = got;
        }
        if (expected.trim().isNotEmpty()) m["expectations missed"] = missed.joinIntoString (" ");
        return m;
    }

    juce::String cellOf (const juce::var& v)
    {
        if (v.isVoid() || v.isUndefined()) return {};
        if (v.isBool()) return (bool) v ? "yes" : "no";
        if (v.isArray() || v.isObject()) return juce::JSON::toString (v, true);
        return v.toString();
    }

    // A result's fields as columns; an object inside it gives "name.field" columns.
    void flatten (const juce::var& v, const juce::String& prefix, std::vector<std::pair<juce::String, juce::String>>& out)
    {
        if (auto* o = v.getDynamicObject())
            for (const auto& p : o->getProperties())
            {
                if (p.value.getDynamicObject() != nullptr) flatten (p.value, prefix + p.name.toString() + ".", out);
                else out.emplace_back (prefix + p.name.toString(), cellOf (p.value));
            }
    }

    juce::String csvField (const juce::String& s)
    {
        return s.containsAnyOf (",\"\r\n") || s != s.trim() ? "\"" + s.replace ("\"", "\"\"") + "\"" : s;
    }

    // One row per sound on the page: which it was, the verdict, and what the run measured of it.
    juce::String tableOf (const juce::var& key, const std::vector<Verdict>& verdicts)
    {
        const auto* runs = key["runs"].getArray();
        const juce::StringArray asked { "kind", "line", "seed", "request", "follow", "audio" };     // in the first columns already, or of no use
        std::vector<std::map<juce::String, juce::String>> measured;
        std::vector<std::vector<std::pair<juce::String, juce::String>>> fields;
        juce::StringArray measuredColumns, fieldColumns;
        for (const auto& v : verdicts)
        {
            measured.push_back (measuredOf (v.result["expected"].toString()));
            fields.emplace_back();
            flatten (v.result, {}, fields.back());
            for (const auto& [name, value] : fields.back())
                if (! asked.contains (name)) fieldColumns.addIfNotAlreadyThere (name);
        }
        for (const auto& name : kMeasured)
            if (std::any_of (measured.begin(), measured.end(), [&name] (const auto& m) { return m.count (name) > 0; })) measuredColumns.add (name);
        for (const auto& m : measured)
            for (const auto& [name, value] : m)
                if (name.startsWith ("switch ")) measuredColumns.addIfNotAlreadyThere (name);

        juce::StringArray columns { "item", "choice", "run", "run folder", "line", "seed", "request", "edit", "edits the sound for", "rating", "reasons" };
        for (const auto& r : kReasons) columns.add (r.label);
        columns.add ("note");
        columns.addArray (measuredColumns);
        for (const auto& name : fieldColumns) columns.addIfNotAlreadyThere (name);

        juce::StringArray lines;
        juce::StringArray header;
        for (const auto& c : columns) header.add (csvField (c));
        lines.add (header.joinIntoString (","));
        for (size_t i = 0; i < verdicts.size(); ++i)
        {
            const auto& v = verdicts[i];
            std::map<juce::String, juce::String> cell;
            cell["item"] = v.item > 0 ? juce::String (v.item) : juce::String();
            cell["choice"] = v.choice > 0 ? juce::String (v.choice) : juce::String();
            cell["run"] = runLetter (v.run);
            cell["run folder"] = runs != nullptr && juce::isPositiveAndBelow (v.run, runs->size()) ? juce::File ((*runs)[v.run].toString()).getFileName() : juce::String();
            cell["line"] = juce::String (v.line);
            cell["seed"] = juce::String (v.seed);
            cell["request"] = v.request;
            cell["edit"] = v.edit ? "yes" : "no";
            cell["edits the sound for"] = v.previous;
            cell["rating"] = v.rating.score > 0 ? juce::String (v.rating.score) : juce::String();
            juce::StringArray labels;
            for (const auto& r : kReasons)
            {
                const bool ticked = v.rating.reasons.contains (r.id);
                cell[r.label] = ticked ? "1" : "0";
                if (ticked) labels.add (r.label);
            }
            for (const auto& id : v.rating.reasons)
                if (! knownReason (id)) labels.add (id);                    // a reason this version does not know
            cell["reasons"] = labels.joinIntoString ("; ");
            cell["note"] = v.rating.note;
            for (const auto& [name, value] : measured[i]) cell.emplace (name, value);
            for (const auto& [name, value] : fields[i]) cell.emplace (name, value);

            juce::StringArray row;
            for (const auto& c : columns) row.add (csvField (cell[c]));
            lines.add (row.joinIntoString (","));
        }
        return lines.joinIntoString ("\n") + "\n";
    }

    // Reads a listening page's key and the ratings saved from it, and puts the counts in `text`;
    // writes the table to `csv` too unless it is File(). Returns 0, or 1 or 2 with the reason in
    // `text`.
    int tallyFiles (const juce::File& folder, const juce::File& ratingsFile, const juce::File& csv, juce::String& text)
    {
        const juce::var key = juce::JSON::parse (folder.getChildFile ("key.json"));
        const juce::var file = juce::JSON::parse (ratingsFile);
        if (! key.isObject() || ! file.isObject())
        {
            text = "Needs the folder a listening page was written to and the ratings it saved.\n";
            return 2;
        }
        if (key["page"] != file["page"])
        {
            text = "These ratings were saved from another listening page.\n";
            return 2;
        }
        juce::StringArray warnings;
        const auto verdicts = verdictsOf (key, readRatings (file), warnings);
        text = tallyText (key, verdicts);
        for (const auto& w : warnings) text << w << "\n";
        if (csv != juce::File())
        {
            if (! csv.replaceWithText (tableOf (key, verdicts)))
            {
                text << "Could not write " << csv.getFullPathName() << "\n";
                return 1;
            }
            text << (int) verdicts.size() << " sounds, one a row, with what the run measured of each, written to " << csv.getFullPathName() << "\n";
        }
        return 0;
    }

    int tally (const juce::StringArray& args)
    {
        if (args.size() < 4 || args[2].startsWith ("--") || args[3].startsWith ("--") || (args.contains ("--csv") && option (args, "--csv").isEmpty()))
        {
            std::cout << "usage: CnoidalTool ask-bench tally <listening folder> <ratings.json> [--csv <table.csv>]" << std::endl;
            return 2;
        }
        const juce::File here = juce::File::getCurrentWorkingDirectory();
        const juce::String table = option (args, "--csv");
        juce::String text;
        const int result = tallyFiles (here.getChildFile (args[2]), here.getChildFile (args[3]), table.isNotEmpty() ? here.getChildFile (table) : juce::File(), text);
        std::cout << text << std::flush;
        return result;
    }

    // The listening page and what comes back from it, on a run made up here, with no model: every
    // sound offers the reasons, ratings.json is read back with them and without them (as the page
    // saved it before it had any), they are counted by rating for new sounds and changes apart,
    // and the table sets each verdict beside what the run measured.
    void checkListening (const std::function<void (bool, const juce::String&)>& expect)
    {
        const juce::File scratch = juce::File::createTempFile ("ask-bench-listen");
        const juce::File runFolder = scratch.getChildFile ("run"), page = scratch.getChildFile ("page");
        runFolder.getChildFile ("sounds").createDirectory();

        // seed 1: a new sound, a change to it, and a request that failed (no sound, so not on the
        // page); seed 2 is not on the page either
        assist::Heard pad;
        pad.played = true;
        pad.root = 48;
        pad.speakMs = 312.0;
        pad.startHz = 217.0;
        pad.endHz = 1975.0;
        pad.centreHz = 1000.0;
        pad.tailSeconds = 5.9;
        assist::Heard brighter = pad;
        brighter.centreHz = 1150.0;
        brighter.tailSeconds = 2.5;
        juce::String results;
        const auto add = [&] (int line, int seed, bool follow, const juce::String& request, const juce::String& words, const assist::Heard& before, const assist::Heard& after, bool ok)
        {
            juce::var r = newObject();
            const juce::String stem = "ho-" + juce::String (line).paddedLeft ('0', 3) + "-s" + juce::String (seed);
            put (r, "kind", "ho");
            put (r, "line", line);
            put (r, "seed", seed);
            put (r, "request", request);
            put (r, "follow", follow);
            put (r, "ok", ok);
            put (r, "seconds", 12.5);
            put (r, "changes", 3);
            if (ok)
            {
                int met = 0;
                const auto scored = scoreExpectations (words, before, after, assist::Sound());
                const juce::String text = expectationsText (scored, met);
                put (r, "name", "Test Pad");
                put (r, "category", "Pad");
                put (r, "file", stem);
                put (r, "expectations", scoredCount (scored));
                put (r, "met", met);
                put (r, "expected", text);
                writeWav (runFolder.getChildFile ("sounds").getChildFile (stem + ".wav"), std::vector<float> (64, 0.0f), std::vector<float> (64, 0.0f));
                put (r, "audio", stem + ".wav");
            }
            results << juce::JSON::toString (r, true) << "\n";
        };
        add (1, 1, false, "warm pad that opens slowly", "attack>250 opens", {}, pad, true);
        add (2, 1, true, "brighter and less reverb", "brighter shorter", pad, brighter, true);
        add (3, 1, false, "tom drum", {}, {}, {}, false);
        add (1, 2, false, "warm pad that opens slowly", "attack>250 opens", {}, pad, true);
        runFolder.getChildFile ("results.jsonl").replaceWithText (results);

        juce::String message;
        const int written = writeListeningPage (page, { runFolder }, message);
        const juce::String html = page.getChildFile ("index.html").loadFileAsString();
        const juce::var key = juce::JSON::parse (page.getChildFile ("key.json"));
        expect (written == 0 && html.isNotEmpty() && key.isObject(), "the listening page is not written: " + message);

        const auto occurrences = [] (const juce::String& text, const juce::String& what)
        {
            int n = 0;
            for (int i = text.indexOf (what); i >= 0; i = text.indexOf (i + what.length(), what)) ++n;
            return n;
        };
        expect (occurrences (html, "<div class=why>") == 2, "the listening page has reasons under " + juce::String (occurrences (html, "<div class=why>")) + " sounds, not 2");
        for (const auto& r : kReasons)
            expect (occurrences (html, "<input type=checkbox value=" + r.id + ">" + htmlText (r.label) + "</label>") == 2,
                    "a sound on the listening page does not offer the reason \"" + r.label + "\"");
        expect (html.contains ("a hat when a kick was asked for") && html.contains ("extra stacked notes, ringing"), "the listening page does not say what two of the reasons mean");
        expect (html.contains ("reasons:[...s.querySelectorAll('.why input:checked')].map(x=>x.value)") && html.contains ("JSON.stringify({page,reasons,ratings:collect()}"),
                "the listening page does not save the reasons ticked");

        juce::String newId, changeId;
        if (auto* sounds = key["sounds"].getDynamicObject())
            for (const auto& p : sounds->getProperties())
                ((int) p.value["line"] == 2 ? changeId : newId) = p.name.toString();
        const juce::var change = changeId.isNotEmpty() ? key["sounds"][juce::Identifier (changeId)] : juce::var();
        expect (newId.isNotEmpty() && changeId.isNotEmpty() && (bool) change["edit"] && change["previous"].toString() == "warm pad that opens slowly",
                "key.json does not say which sound is a change, and to what");
        if (newId.isEmpty() || changeId.isEmpty())
        {
            scratch.deleteRecursively();
            return;
        }

        // ratings.json in the shape the page saves it
        const auto rating = [] (const juce::String& sound, int score, const juce::StringArray& reasons, const juce::String& note)
        {
            juce::var r = newObject();
            put (r, "sound", sound);
            put (r, "score", score);
            juce::Array<juce::var> ids;
            for (const auto& id : reasons) ids.add (id);
            put (r, "reasons", ids);
            put (r, "note", note);
            return r;
        };
        juce::var saved = newObject();
        put (saved, "page", key["page"]);
        juce::Array<juce::var> offered, list;
        for (const auto& reason : kReasons)
        {
            juce::var r = newObject();
            put (r, "id", reason.id);
            put (r, "label", reason.label);
            offered.add (r);
        }
        put (saved, "reasons", offered);
        list.add (rating (newId, 2, { "no-body", "too-subtle" }, "thin, \"small\""));
        list.add (rating (changeId, 4, { "too-subtle", "other" }, {}));
        put (saved, "ratings", list);
        const juce::File ratingsFile = scratch.getChildFile ("ratings.json");
        ratingsFile.replaceWithText (juce::JSON::toString (saved, false));

        const auto back = readRatings (juce::JSON::parse (ratingsFile));
        expect (back.size() == 2 && back[0].sound == newId && back[0].score == 2 && back[0].reasons == juce::StringArray { "no-body", "too-subtle" }
                    && back[0].note == "thin, \"small\"" && back[1].reasons == juce::StringArray { "too-subtle", "other" },
                "the reasons do not come back from ratings.json as they were saved");

        juce::StringArray warnings;
        const auto verdicts = verdictsOf (key, back, warnings);
        const auto counts = countsOf (verdicts, 1);
        expect (verdicts.size() == 2 && warnings.isEmpty() && counts.size() == 1, "tally does not find the page's two sounds in their run: " + warnings.joinIntoString (" "));
        if (counts.size() == 1)
        {
            const auto& all = counts[0][0];
            const auto& fresh = counts[0][1];
            const auto& changes = counts[0][2];
            expect (fresh.rated == 1 && changes.rated == 1 && all.rated == 2, "tally does not tell the change from the new sound");
            expect (fresh.reason ("no-body", 2) == 1 && fresh.reason ("too-subtle", 2) == 1 && fresh.reason ("too-subtle", 4) == 0
                        && changes.reason ("too-subtle", 4) == 1 && changes.reason ("no-body", 4) == 0 && all.reason ("too-subtle", 2) + all.reason ("too-subtle", 4) == 2
                        && fresh.none[2] == 0 && changes.none[4] == 0,
                    "tally miscounts the reasons by rating");
        }

        // a file saved before the page had reasons
        juce::var old = newObject();
        put (old, "page", key["page"]);
        juce::Array<juce::var> oldList;
        juce::var oldRating = newObject();
        put (oldRating, "sound", newId);
        put (oldRating, "score", 3);
        put (oldRating, "note", "fine");
        oldList.add (oldRating);
        put (old, "ratings", oldList);
        const auto oldBack = readRatings (old);
        const auto oldCounts = countsOf (verdictsOf (key, oldBack, warnings), 1);
        expect (oldBack.size() == 1 && oldBack[0].score == 3 && oldBack[0].reasons.isEmpty() && oldBack[0].note == "fine"
                    && oldCounts.size() == 1 && oldCounts[0][1].none[3] == 1 && oldCounts[0][0].rated == 1,
                "ratings.json saved before the page had reasons cannot be read");

        // the counts as printed, and the table
        const juce::File table = scratch.getChildFile ("table.csv");
        juce::String text;
        expect (tallyFiles (page, ratingsFile, table, text) == 0 && text.contains ("lacks body or low end") && text.contains ("new sounds: 1 rated")
                    && text.contains ("changes:    1 rated"),
                "tally does not print the ratings for new sounds and changes, and the reasons: " + text);

        const auto rowsOf = [] (const juce::String& csv)           // RFC 4180
        {
            std::vector<juce::StringArray> rows (1);
            juce::String field;
            bool quoted = false;
            for (int i = 0; i < csv.length(); ++i)
            {
                const juce::juce_wchar c = csv[i];
                if (quoted && c == '"' && csv[i + 1] == '"') { field += "\""; ++i; }
                else if (c == '"') quoted = ! quoted;
                else if (! quoted && c == ',') { rows.back().add (field); field.clear(); }
                else if (! quoted && c == '\n') { rows.back().add (field); field.clear(); rows.emplace_back(); }
                else if (quoted || c != '\r') field += juce::String::charToString (c);
            }
            if (field.isNotEmpty() || rows.back().size() > 0) rows.back().add (field);
            else rows.pop_back();
            return rows;
        };
        const auto rows = rowsOf (table.loadFileAsString());
        expect (rows.size() == 3, "the table has " + juce::String ((int) rows.size()) + " lines, not a header and 2 sounds");
        if (rows.size() == 3)
        {
            const auto& header = rows[0];
            juce::StringArray first { "item", "choice", "run", "run folder", "line", "seed", "request", "edit", "edits the sound for", "rating", "reasons" };
            for (const auto& r : kReasons) first.add (r.label);
            first.add ("note");
            bool leading = header.size() >= first.size();
            for (int i = 0; leading && i < first.size(); ++i) leading = header[i] == first[i];
            expect (leading, "the table's first columns are not " + first.joinIntoString (", ") + " but " + header.joinIntoString (", "));
            for (const auto* column : { "expectations missed", "speak ms", "note start Hz", "note end Hz", "opening oct", "brightness Hz before", "brightness Hz",
                                        "brightness change oct", "tail s before", "tail s", "tail change x", "name", "category", "expected", "met", "seconds", "changes" })
                expect (header.contains (column), "the table has no column \"" + juce::String (column) + "\"");
            expect (! header.contains ("kind") && ! header.contains ("follow") && ! header.contains ("audio") && header.indexOf ("request", false, header.indexOf ("request") + 1) < 0,
                    "the table repeats the result's own fields");
            for (const auto& row : rows)
                expect (row.size() == header.size(), "a line of the table has " + juce::String (row.size()) + " cells under " + juce::String (header.size()) + " columns");

            const auto cell = [&rows, &header] (size_t row, const juce::String& column)
            {
                const int i = header.indexOf (column);
                return i >= 0 && i < rows[row].size() ? rows[row][i] : juce::String ("(none)");
            };
            const size_t n = cell (1, "line") == "1" ? 1 : 2, c = 3 - n;
            expect (cell (n, "edit") == "no" && cell (n, "rating") == "2" && cell (n, "note") == "thin, \"small\""
                        && cell (n, "reasons") == "too subtle / no audible change; lacks body or low end"
                        && cell (n, "lacks body or low end") == "1" && cell (n, "wrong kind of sound") == "0" && cell (n, "run folder") == "run",
                    "the table does not carry the new sound's verdict: " + rows[n].joinIntoString (" | "));
            expect (cell (n, "speak ms") == "312" && cell (n, "note start Hz") == "217" && cell (n, "note end Hz") == "1975"
                        && cell (n, "opening oct") == juce::String (std::log2 (1975.0 / 217.0), 2) && cell (n, "expectations missed").isEmpty()
                        && cell (n, "brightness Hz").isEmpty(),
                    "the table does not carry what was measured of the new sound: " + rows[n].joinIntoString (" | "));
            expect (cell (c, "edit") == "yes" && cell (c, "edits the sound for") == "warm pad that opens slowly" && cell (c, "rating") == "4"
                        && cell (c, "reasons") == "too subtle / no audible change; other" && cell (c, "other") == "1" && cell (c, "note").isEmpty(),
                    "the table does not carry the change's verdict: " + rows[c].joinIntoString (" | "));
            expect (cell (c, "brightness Hz before") == "1000" && cell (c, "brightness Hz") == "1150" && cell (c, "brightness change oct") == juce::String (std::log2 (1.15), 2)
                        && cell (c, "tail s before") == "5.9" && cell (c, "tail s") == "2.5" && cell (c, "tail change x") == juce::String (2.5 / 5.9, 2)
                        && cell (c, "expectations missed") == "brighter" && cell (c, "met") == "1" && cell (c, "seconds") == "12.5",
                    "the table does not carry what was measured of the change: " + rows[c].joinIntoString (" | "));
        }
        scratch.deleteRecursively();
    }

    // ---- retrieval: the shortlist alone, with no model ------------------------------------------
    // ASK starts every new sound from a factory sound on the shortlist (SoundDesigner::shortlist),
    // and that start does most of the work (docs/ask-plan.md). This scores the shortlist alone, in
    // minutes: for each round-trip request, with its sound left out, where that sound ranks by
    // nearness to each listed sound, which is what a run's startRank is for the one sound the
    // model picks.

    // Ranks gathered over many requests: their median, and the share at 5 or better.
    struct Ranks
    {
        std::vector<double> v;
        void add (int rank)                 { v.push_back ((double) rank); }
        double top5() const
        {
            int n = 0;
            for (double r : v) n += r <= 5.0 ? 1 : 0;
            return v.empty() ? 0.0 : 100.0 * n / (double) v.size();
        }
        juce::var toVar() const
        {
            juce::var o = newObject();
            put (o, "median", median (v));
            put (o, "top5", top5());
            put (o, "count", (int) v.size());
            return o;
        }
    };

    juce::String number (double x)          { return std::abs (x - std::round (x)) < 1.0e-9 ? juce::String (juce::roundToInt (x)) : juce::String (x, 1); }

    juce::String ranksText (const juce::var& r)
    {
        return r.isObject() && (int) r["count"] > 0 ? "median " + number ((double) r["median"]) + ", " + juce::String (juce::roundToInt ((double) r["top5"])) + "% at 5 or better"
                                                   : juce::String ("-");
    }

    // Sounds too like a request's own for leaving that one out to mean much: those whose names
    // share a stem (the same first word in the same category, as Choir Aah and Choir Ooh, or one
    // name the whole start of the other, as Zap and Zap Bass), and with `alikeDb` above 0 those
    // `CnoidalTool similar` hears as alike within that many dB.
    using Siblings = std::map<juce::String, juce::StringArray>;

    Siblings nameSiblings (const std::vector<assist::CatalogEntry>& catalog)
    {
        Siblings out;
        for (const auto& a : catalog)
            for (const auto& b : catalog)
            {
                if (a.name == b.name) continue;
                const juce::String x = a.name.toLowerCase(), y = b.name.toLowerCase();
                const bool stem = x.upToFirstOccurrenceOf (" ", false, false) == y.upToFirstOccurrenceOf (" ", false, false) && a.category == b.category;
                if (stem || x.startsWith (y + " ") || y.startsWith (x + " "))
                    out[a.name].addIfNotAlreadyThere (b.name);
            }
        return out;
    }

    // Adds the pairs `similar` hears as alike within `alikeDb`; returns how many pairs that was.
    int addAlikeByEar (Siblings& siblings, CnoidalProcessor& proc, double alikeDb, int jobs, const juce::File& cache)
    {
        const auto sounds = bankSounds (proc);
        const auto heard = hearAll (sounds, cache, jobs);
        int pairs = 0;
        for (size_t a = 0; a < sounds.size(); ++a)
            for (size_t b = a + 1; b < sounds.size(); ++b)
                if (apartByEar (heard[a], heard[b]) < alikeDb)
                {
                    siblings[sounds[a].info.name].addIfNotAlreadyThere (sounds[b].info.name);
                    siblings[sounds[b].info.name].addIfNotAlreadyThere (sounds[a].info.name);
                    ++pairs;
                }
        return pairs;
    }

    // One pass of the round trip: the shortlist for every request with its sound left out, and with
    // `siblings` the sounds too like it as well. Each request's own figures go to `out`; returns
    // the pass's summary. Everything in it is decided by its inputs: the chance figures draw from a
    // generator with a fixed seed.
    // --clap-port: the sound search's server (a llama-server with CLAP's text half), so that the
    // shortlist is the blend of words and sound (SoundDesigner::blend) instead of words alone.
    int clapPort = 0;

    // The shortlist as `listed` gives it, or with the sound search, the blend's offer in its place.
    std::vector<assist::SoundDesigner::Listed> offeredFor (const assist::SoundDesigner& designer, const juce::String& request)
    {
        auto words = designer.listed (request);
        if (! designer.hearRequest) return words;
        const auto b = designer.blend (request);
        if (! b.bySound) return words;
        std::vector<assist::SoundDesigner::Listed> list;
        for (const auto* e : b.offered)
        {
            assist::SoundDesigner::Listed l { e, 0, 0, {} };
            for (const auto& w : words) if (w.entry == e) l = w;
            if (l.words + l.synonyms == 0) l.words = 1;         // (found by sound: not a filler)
            list.push_back (l);
        }
        return list;
    }

    juce::var retrievalPass (const std::vector<assist::CatalogEntry>& catalog, const Bank& bank, const std::vector<Line>& lines,
                             const Siblings* siblings, const assist::SynonymTable* synonyms, std::vector<juce::var>& out)
    {
        assist::ScriptedClient nobody;
        assist::SoundDesigner designer (nobody, catalog, {});
        designer.synonyms = synonyms;
        useSoundSearch (designer, clapPort);
        std::map<juce::String, int> inBank;
        for (size_t i = 0; i < bank.sounds.size(); ++i) inBank[bank.sounds[i].name] = (int) i;

        // where each target ranks by nearness to every sound of the bank (a startRank for each)
        std::map<int, std::vector<int>> startRanks;
        const auto ranksFor = [&] (int target) -> const std::vector<int>&
        {
            auto& r = startRanks[target];
            if (r.empty())
                for (const auto& s : bank.sounds) r.push_back (bank.rank (s.values, target));
            return r;
        };

        const std::vector<int> ks { 5, 10, 15, 30 }, chanceKs { 1, 5, 30 };
        Ranks top1, ceiling, best[4], chance[3];
        int sameAny = 0, fell = 0, counted = 0;
        double sameShare = 0.0, leftOut = 0.0;
        juce::Random random (20261231);
        for (const auto& line : lines)
        {
            const auto found = inBank.find (line.preset);
            if (found == inBank.end()) continue;
            const int target = found->second;
            const juce::String category = bank.sounds[(size_t) target].category;
            designer.leaveOut.clear();
            designer.leaveOut.add (line.preset);
            if (siblings != nullptr)
                if (const auto it = siblings->find (line.preset); it != siblings->end()) designer.leaveOut.addArray (it->second);
            const auto& ranks = ranksFor (target);

            const auto list = offeredFor (designer, line.request);
            std::vector<int> listRanks;
            juce::Array<juce::var> listed;
            int matched = 0, same5 = 0;
            for (size_t i = 0; i < list.size(); ++i)
            {
                const auto& l = list[i];
                const auto at = inBank.find (l.entry->name);
                const int rank = at != inBank.end() ? ranks[(size_t) at->second] : (int) bank.sounds.size();
                listRanks.push_back (rank);
                matched += l.words + l.synonyms > 0 ? 1 : 0;
                same5 += i < 5 && l.entry->category == category ? 1 : 0;
                juce::var e = newObject();
                put (e, "name", l.entry->name);
                put (e, "category", l.entry->category);
                put (e, "words", l.words);
                put (e, "synonyms", l.synonyms);
                put (e, "startRank", rank);
                listed.add (e);
            }
            const auto bestOfFirst = [&listRanks] (int k)
            {
                int b = std::numeric_limits<int>::max();
                for (size_t i = 0; i < listRanks.size() && (int) i < k; ++i) b = juce::jmin (b, listRanks[i]);
                return b;
            };

            // for comparison: the best any sound that could be listed would give, and sounds at random
            std::vector<int> open;
            for (const auto& e : catalog)
                if (! designer.leaveOut.contains (e.name))
                    if (const auto at = inBank.find (e.name); at != inBank.end()) open.push_back (ranks[(size_t) at->second]);
            int bestOpen = std::numeric_limits<int>::max();
            for (int r : open) bestOpen = juce::jmin (bestOpen, r);
            for (size_t c = 0; c < chanceKs.size() && ! open.empty(); ++c)
                for (int draw = 0; draw < 100; ++draw)
                {
                    std::vector<int> pool = open;
                    int b = std::numeric_limits<int>::max();
                    for (int j = 0; j < chanceKs[c] && j < (int) pool.size(); ++j)
                    {
                        std::swap (pool[(size_t) j], pool[(size_t) (j + random.nextInt ((int) pool.size() - j))]);
                        b = juce::jmin (b, pool[(size_t) j]);
                    }
                    chance[c].add (b);
                }

            ++counted;
            if (! listRanks.empty()) top1.add (listRanks.front());
            for (size_t k = 0; k < ks.size(); ++k) best[k].add (bestOfFirst (ks[k]));
            if (! open.empty()) ceiling.add (bestOpen);
            sameAny += same5 > 0 ? 1 : 0;
            sameShare += same5 / (double) juce::jmin (5, juce::jmax (1, (int) list.size()));
            fell += matched < 5 ? 1 : 0;
            leftOut += (double) designer.leaveOut.size();

            juce::var r = newObject();
            put (r, "pass", siblings != nullptr ? "near" : "plain");
            put (r, "line", line.number);
            put (r, "request", line.request);
            put (r, "preset", line.preset);
            put (r, "presetCategory", category);
            put (r, "leftOut", designer.leaveOut.joinIntoString (", "));
            put (r, "matched", matched);
            put (r, "fellToFiller", matched < 5);
            put (r, "top1", listRanks.empty() ? (int) bank.sounds.size() : listRanks.front());
            for (int k : ks) put (r, "best" + juce::String (k), bestOfFirst (k));
            put (r, "sameCategory5", same5);
            put (r, "ceiling", bestOpen);
            put (r, "listed", listed);
            out.push_back (r);
        }

        juce::var s = newObject();
        put (s, "requests", counted);
        put (s, "leftOutMean", counted > 0 ? leftOut / counted : 0.0);
        put (s, "top1", top1.toVar());
        for (size_t k = 0; k < ks.size(); ++k) put (s, "best" + juce::String (ks[k]), best[k].toVar());
        put (s, "sameCategoryAny5", counted > 0 ? 100.0 * sameAny / counted : 0.0);
        put (s, "sameCategoryShare5", counted > 0 ? 100.0 * sameShare / counted : 0.0);
        put (s, "fellToFiller", counted > 0 ? 100.0 * fell / counted : 0.0);
        put (s, "ceiling", ceiling.toVar());
        for (size_t c = 0; c < chanceKs.size(); ++c) put (s, "chance" + juce::String (chanceKs[c]), chance[c].toVar());
        return s;
    }

    // The two passes side by side.
    juce::String retrievalTable (const juce::var& plain, const juce::var& near)
    {
        juce::String text;
        const auto row = [&text] (const juce::String& what, const juce::String& a, const juce::String& b)
        {
            text << "  " << what.paddedRight (' ', 46) << a.paddedRight (' ', 32) << b << "\n";
        };
        const auto percent = [] (const juce::var& v) { return juce::String (juce::roundToInt ((double) v)) + "%"; };
        row ("", "its sound left out", near.isObject() ? "near-duplicates left out too" : "");
        const auto both = [&] (const juce::String& what, const juce::String& key, bool asPercent)
        {
            const auto cell = [&] (const juce::var& pass) { return ! pass.isObject() ? juce::String() : (asPercent ? percent (pass[juce::Identifier (key)]) : ranksText (pass[juce::Identifier (key)])); };
            row (what, cell (plain), cell (near));
        };
        row ("Requests", plain["requests"].toString(), near.isObject() ? near["requests"].toString() : juce::String());
        row ("Sounds left out per request", number ((double) plain["leftOutMean"]), near.isObject() ? number ((double) near["leftOutMean"]) : juce::String());
        both ("Start rank of the first listed sound", "top1", false);
        both ("Best start rank within the first 5", "best5", false);
        both ("Best start rank within the first 10", "best10", false);
        both ("Best start rank within the first 15", "best15", false);
        both ("Best start rank within the first 30", "best30", false);
        both ("Same category among the first 5: any", "sameCategoryAny5", true);
        both ("Same category among the first 5: share", "sameCategoryShare5", true);
        both ("Fell to filler (under 5 sounds matched)", "fellToFiller", true);
        text << "  For comparison:\n";
        both ("Best of every sound it could list", "ceiling", false);
        both ("Chance: one sound at random", "chance1", false);
        both ("Chance: best of 5 at random", "chance5", false);
        both ("Chance: best of 30 at random", "chance30", false);
        return text;
    }

    // The requests of a held-out style file that start a new sound (a change keeps its sound, and
    // so has no shortlist): which ones the words find nothing for, the first 5 sounds offered for
    // each, and where the line has expectations, how many of those 5 already meet them as they
    // are. Appends the first 5 to `firstFive`; returns the file's summary.
    juce::var requestsPass (const std::vector<assist::CatalogEntry>& catalog, const assist::SynonymTable* synonyms, Host& host, const juce::File& file,
                            std::map<juce::String, assist::Heard>& heard, juce::String& firstFive, std::vector<juce::var>& out)
    {
        assist::ScriptedClient nobody;
        assist::SoundDesigner designer (nobody, catalog, {});
        designer.synonyms = synonyms;
        int requests = 0, fell = 0, withExpect = 0, soundsMeeting = 0, soundsScored = 0, linesWithOne = 0;
        juce::StringArray fellList;
        firstFive << "# " << file.getFileName() << "\n";
        for (const auto& line : heldOutLines (file))
        {
            if (line.follow) continue;
            ++requests;
            const auto list = designer.listed (line.request);
            int matched = 0;
            for (const auto& l : list) matched += l.words + l.synonyms > 0 ? 1 : 0;
            if (matched < 5) { ++fell; fellList.add (line.request); }
            firstFive << "\n" << line.request << (line.expect.isNotEmpty() ? "   | " + line.expect : juce::String()) << (matched < 5 ? "   (fell to filler)" : juce::String()) << "\n";

            juce::Array<juce::var> five;
            int meeting = 0;
            for (size_t i = 0; i < list.size() && i < 5; ++i)
            {
                const auto& e = *list[i].entry;
                juce::String verdict;
                if (line.expect.isNotEmpty())
                {
                    auto it = heard.find (e.name);
                    if (it == heard.end())
                    {
                        assist::Sound sound = e.sound;
                        it = heard.emplace (e.name, hear (host, sound)).first;
                    }
                    int met = 0;
                    const auto scored = scoreExpectations (line.expect, {}, it->second, e.sound);
                    const juce::String said = expectationsText (scored, met);
                    const bool all = met == (int) scored.size();
                    meeting += all ? 1 : 0;
                    ++soundsScored;
                    verdict = "   " + said;
                }
                firstFive << "    " << (int) i + 1 << ". " << e.name << " (" << e.category << "), words " << list[i].words << ", synonyms " << list[i].synonyms << verdict << "\n";
                five.add (e.name);
            }
            if (line.expect.isNotEmpty())
            {
                ++withExpect;
                soundsMeeting += meeting;
                linesWithOne += meeting > 0 ? 1 : 0;
            }
            juce::var r = newObject();
            put (r, "pass", "requests");
            put (r, "file", file.getFileName());
            put (r, "line", line.number);
            put (r, "request", line.request);
            put (r, "expect", line.expect);
            put (r, "matched", matched);
            put (r, "fellToFiller", matched < 5);
            put (r, "firstFive", five);
            if (line.expect.isNotEmpty()) put (r, "firstFiveMeeting", meeting);
            out.push_back (r);
        }
        firstFive << "\n";

        juce::var s = newObject();
        put (s, "file", file.getFileName() + " " + hashOf (file.loadFileAsString()));
        put (s, "requests", requests);
        put (s, "fellToFiller", requests > 0 ? 100.0 * fell / requests : 0.0);
        put (s, "fellToFillerRequests", fellList);
        put (s, "withExpectations", withExpect);
        put (s, "firstFiveMeetingAll", soundsScored > 0 ? 100.0 * soundsMeeting / soundsScored : 0.0);
        put (s, "linesWithOneMeetingAll", withExpect > 0 ? 100.0 * linesWithOne / withExpect : 0.0);
        return s;
    }

    // Every value given for an option that may be given more than once.
    juce::StringArray options (const juce::StringArray& args, const juce::String& name)
    {
        juce::StringArray values;
        for (int i = 0; i + 1 < args.size(); ++i)
            if (args[i] == name) values.add (args[i + 1]);
        return values;
    }


    // ---- the CLAP hybrid prototype (reports/ask-clap-hybrid): everything it needs, dumped -------
    // ask-bench clapdump <out> --requests <file>...: bank.jsonl (each sound ASK can start from, its
    // category and 15 figures), wav/<n>-{c3,low,chord}.wav, and words.jsonl (for every request that
    // starts a new sound: the real shortlist, the whole word ranking, and each sound's expectations
    // met as it is). Development only; ASK itself is unchanged.
    std::vector<float> playNotes (Host& host, const assist::Sound& sound, std::initializer_list<int> notes, double down, double after, std::vector<float>& r)
    {
        std::vector<float> l;
        r.clear();
        if (! host.load (sound)) return l;
        host.reset();
        host.run (8);
        for (int n : notes) host.noteOn (n, 0.8f);
        host.run ((int) (down * kRate / kBlock), &l, &r);
        for (int n : notes) host.noteOff (n);
        host.run ((int) (after * kRate / kBlock), &l, &r);
        return l;
    }

    int clapDump (const juce::StringArray& args)
    {
        if (args.size() < 3) { std::cout << "usage: CnoidalTool ask-bench clapdump <out> --requests <file>... [--no-wav]" << std::endl; return 2; }
        const auto here = [] (const juce::String& path) { return juce::File::getCurrentWorkingDirectory().getChildFile (path); };
        const juce::File out = here (args[2]);
        out.getChildFile ("wav").createDirectory();
        const bool wavs = ! args.contains ("--no-wav");
        Host host;
        const Bank bank = loadBank (host);
        const auto catalog = factoryCatalog (host.proc);
        std::map<juce::String, int> index;
        {
            juce::String text;
            for (size_t i = 0; i < catalog.size(); ++i)
            {
                const auto& e = catalog[i];
                index[e.name] = (int) i;
                juce::var o = newObject();
                put (o, "i", (int) i); put (o, "name", e.name); put (o, "category", e.category); put (o, "pack", e.pack);
                put (o, "notes", e.notes);
                put (o, "fingerprint", assist::soundFingerprint (e.sound));
                juce::Array<juce::var> tags;
                for (const auto& t : e.tags) tags.add (t);
                put (o, "tags", tags);
                const int b = bank.indexOf (e.name);
                juce::Array<juce::var> v;
                if (b >= 0) for (double x : bank.sounds[(size_t) b].values) v.add (x);
                put (o, "values", v);
                put (o, "audible", b >= 0 && bank.sounds[(size_t) b].features.audible);
                text << juce::JSON::toString (o, true) << "\n";
                if (wavs)
                {
                    std::vector<float> r;
                    auto l = playNotes (host, e.sound, { 48 }, 2.0, 3.0, r);
                    writeWav (out.getChildFile ("wav/" + juce::String (i) + "-c3.wav"), l, r);
                    l = playNotes (host, e.sound, { 36 }, 1.5, 1.5, r);
                    writeWav (out.getChildFile ("wav/" + juce::String (i) + "-low.wav"), l, r);
                    l = playNotes (host, e.sound, { 48, 55, 58, 62 }, 1.5, 1.5, r);
                    writeWav (out.getChildFile ("wav/" + juce::String (i) + "-chord.wav"), l, r);
                }
            }
            juce::Array<juce::var> sp;
            for (double x : bank.spread) sp.add (x);
            juce::var meta = newObject();
            put (meta, "spread", sp);
            juce::Array<juce::var> w;
            for (double x : kWeights) w.add (x);
            put (meta, "weights", w);
            put (meta, "bank", bank.hash);
            out.getChildFile ("bank.jsonl").replaceWithText (text);
            out.getChildFile ("bank-meta.json").replaceWithText (juce::JSON::toString (meta));
        }
        std::cout << catalog.size() << " sounds written." << std::endl;

        std::map<juce::String, assist::Heard> heard;
        juce::String text;
        int n = 0;
        for (const auto& f : options (args, "--requests"))
            for (const auto& line : heldOutLines (here (f)))
            {
                if (line.follow) continue;
                assist::ScriptedClient nobody;
                assist::SoundDesigner designer (nobody, catalog, {});
                juce::var o = newObject();
                put (o, "file", here (f).getFileName()); put (o, "request", line.request); put (o, "expect", line.expect);
                juce::Array<juce::var> shortlist, ranked, scores;
                for (const auto& l : designer.listed (line.request)) shortlist.add (index[l.entry->name]);
                for (bool more = true; more;)       // the whole ranking: a page of 30 at a time, each left out of the next
                {
                    more = false;
                    for (const auto& l : designer.listed (line.request))
                        if (l.words + l.synonyms > 0 && ! designer.leaveOut.contains (l.entry->name))
                        {
                            ranked.add (index[l.entry->name]);
                            scores.add (l.words + l.synonyms);
                            designer.leaveOut.add (l.entry->name);
                            more = true;
                        }
                }
                put (o, "shortlist", shortlist); put (o, "ranked", ranked); put (o, "scores", scores);
                if (line.expect.isNotEmpty())
                {
                    juce::Array<juce::var> met, total;
                    for (const auto& e : catalog)
                    {
                        auto it = heard.find (e.name);
                        if (it == heard.end()) { assist::Sound s = e.sound; it = heard.emplace (e.name, hear (host, s)).first; }
                        int m = 0;
                        const auto scored = scoreExpectations (line.expect, {}, it->second, e.sound);
                        for (const auto& x : scored) m += x.met && x.scored ? 1 : 0;
                        met.add (m); total.add (scoredCount (scored));
                    }
                    put (o, "met", met); put (o, "total", total);
                }
                text << juce::JSON::toString (o, true) << "\n";
                ++n;
            }
        out.getChildFile ("words.jsonl").replaceWithText (text);
        std::cout << n << " requests written." << std::endl;

        // --round-trip <file>: each round trip's request with its own sound left out (as the retrieval
        // bench does, without the near-duplicates), for a distance to the sound it was written from
        if (args.contains ("--round-trip"))
        {
            juce::String rt;
            int m = 0;
            for (const auto& line : roundTripLines (here (option (args, "--round-trip"))))
            {
                if (index.count (line.preset) == 0) continue;
                assist::ScriptedClient nobody;
                assist::SoundDesigner designer (nobody, catalog, {});
                designer.leaveOut.add (line.preset);
                juce::var o = newObject();
                put (o, "request", line.request); put (o, "target", index[line.preset]);
                juce::Array<juce::var> shortlist, ranked, scores;
                for (const auto& l : designer.listed (line.request)) shortlist.add (index[l.entry->name]);
                for (bool more = true; more;)
                {
                    more = false;
                    for (const auto& l : designer.listed (line.request))
                        if (l.words + l.synonyms > 0 && ! designer.leaveOut.contains (l.entry->name))
                        {
                            ranked.add (index[l.entry->name]); scores.add (l.words + l.synonyms);
                            designer.leaveOut.add (l.entry->name);
                            more = true;
                        }
                }
                put (o, "shortlist", shortlist); put (o, "ranked", ranked); put (o, "scores", scores);
                rt << juce::JSON::toString (o, true) << "\n";
                ++m;
            }
            out.getChildFile ("roundtrip.jsonl").replaceWithText (rt);
            std::cout << m << " round trips written." << std::endl;
        }
        return 0;
    }

    int retrieval (const juce::StringArray& args)
    {
        if (args.size() < 3 || args[2].startsWith ("--"))
        {
            std::cout << "usage: CnoidalTool ask-bench retrieval <out folder> [--round-trip <file> | --all] [--requests <file>]... [--limit <n>]\n"
                         "                                     [--no-synonyms] [--alike-db 2.5] [--cache <file>] [--jobs <n>]\n"
                         "The shortlist alone, with no model: round trips from Tests/ask-bench/round-trip.txt unless --requests\n"
                         "is given alone. --alike-db 0 leaves out near-duplicates by name only; --cache is similar's." << std::endl;
            return 2;
        }
        const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
        if (folder.getChildFile ("results.jsonl").exists())
        {
            std::cout << folder.getFullPathName() << " already holds a run. Name a new folder." << std::endl;
            return 2;
        }
        const auto here = [] (const juce::String& path) { return juce::File::getCurrentWorkingDirectory().getChildFile (path); };
        const bool all = args.contains ("--all");
        const juce::StringArray requestFiles = options (args, "--requests");
        const bool roundTrips = all || args.contains ("--round-trip") || requestFiles.isEmpty();
        const juce::File roundTripFile = here (option (args, "--round-trip", sourceFile ("Tests/ask-bench/round-trip.txt").getFullPathName()));
        const int limit = option (args, "--limit", "0").getIntValue();
        const double alikeDb = option (args, "--alike-db", juce::String (kSoundAlikeDb)).getDoubleValue();
        const juce::File cache = args.contains ("--cache") ? here (option (args, "--cache")) : juce::File();
        const assist::SynonymTable* synonyms = args.contains ("--no-synonyms") ? nullptr : &assist::SynonymTable::factory();
        clapPort = option (args, "--clap-port", "0").getIntValue();
        if (clapPort > 0 && assist::SoundMap::factory() == nullptr) { std::cout << "--clap-port: this build has no sound map." << std::endl; return 2; }
        for (const auto& f : requestFiles)
            if (! here (f).existsAsFile()) { std::cout << "No file " << here (f).getFullPathName() << std::endl; return 2; }

        Host host;
        const double started = juce::Time::getMillisecondCounterHiRes();
        const auto seconds = [started] { return juce::String ((juce::Time::getMillisecondCounterHiRes() - started) / 1000.0, 1) + " s"; };
        std::cout << "Measuring the factory bank ... " << std::flush;
        const Bank bank = loadBank (host);
        const auto catalog = factoryCatalog (host.proc);
        std::cout << bank.sounds.size() << " sounds, " << catalog.size() << " of them ASK can start from (" << seconds() << ")." << std::endl;

        std::vector<Line> lines;
        if (roundTrips)
        {
            lines = all ? wholeBankLines (bank) : roundTripLines (roundTripFile);
            if (limit > 0) lines = spread (lines, limit);
            for (const auto& l : lines)
                if (bank.indexOf (l.preset) < 0)
                {
                    std::cout << "The round-trip file names " << l.preset << ", which is not in the bank." << std::endl;
                    return 2;
                }
        }

        Siblings siblings = nameSiblings (catalog);
        int byName = 0;
        for (const auto& [name, list] : siblings) byName += list.size();
        int byEar = 0;
        if (roundTrips && alikeDb > 0.0)
        {
            std::cout << "Hearing the bank as similar does ... " << std::flush;
            byEar = addAlikeByEar (siblings, host.proc, alikeDb, juce::jlimit (1, 16, option (args, "--jobs", juce::String (juce::jmax (1, juce::SystemStats::getNumPhysicalCpus() / 2))).getIntValue()), cache);
            std::cout << byEar << " pairs within " << number (alikeDb) << " dB (" << seconds() << ")." << std::endl;
        }

        folder.createDirectory();
        juce::var meta = newObject();
        put (meta, "date", juce::Time::getCurrentTime().toISO8601 (true));
        put (meta, "commit", commitHere());
        put (meta, "bank", bank.hash);
        put (meta, "bankSize", (int) bank.sounds.size());
        put (meta, "catalogSize", (int) catalog.size());
        put (meta, "shortlist", assist::SoundDesigner::kShortlist);
        put (meta, "search", synonyms != nullptr ? "words+synonyms" : "words");
        put (meta, "synonyms", synonyms != nullptr ? hashOf (assist::SynonymTable::factoryText()) : juce::String ("none"));
        put (meta, "embedding", "none");
        put (meta, "recipe", 0);
        put (meta, "limit", limit);
        put (meta, "all", all);
        put (meta, "roundTripFile", ! roundTrips ? juce::String() : (all ? juce::String ("whole bank") : roundTripFile.getFileName() + " " + hashOf (roundTripFile.loadFileAsString())));
        juce::StringArray named;
        for (const auto& f : requestFiles) named.add (here (f).getFileName() + " " + hashOf (here (f).loadFileAsString()));
        put (meta, "requestFiles", named);
        put (meta, "alikeDb", alikeDb);
        put (meta, "siblingsByName", byName / 2);
        put (meta, "pairsAlikeByEar", byEar);

        std::vector<juce::var> results;
        juce::String report;
        report << "Retrieval: " << folder.getFileName() << ", commit " << meta["commit"].toString() << ", bank of " << (int) bank.sounds.size() << " sounds ("
               << bank.hash << "), " << (int) catalog.size() << " ASK can start from, a shortlist of " << assist::SoundDesigner::kShortlist
               << " and Init, " << (synonyms != nullptr ? "by words and synonyms (synonyms.txt " + meta["synonyms"].toString() + ")" : juce::String ("by words only (--no-synonyms)"))
               << (clapPort > 0 ? ", blended with the sound search on port " + juce::String (clapPort) + " (the sound map's adapter was trained on every factory sound, these targets too)"
                                : juce::String (", no sound search")) << ".\n";
        put (meta, "clapPort", clapPort);
        if (roundTrips)
        {
            const juce::var plain = retrievalPass (catalog, bank, lines, nullptr, synonyms, results);
            const juce::var near = retrievalPass (catalog, bank, lines, &siblings, synonyms, results);
            put (meta, "plain", plain);
            put (meta, "near", near);
            report << "\nRound trips: " << (all ? juce::String ("the first sentence of every sound's notes (--all)") : roundTripFile.getFileName())
                   << (limit > 0 ? ", --limit " + juce::String (limit) : juce::String()) << ". A start rank is where the request's own sound ranks"
                   << " by nearness to a listed sound (as a run's startRank): 1 is nearest.\nNear-duplicates: names that share a stem ("
                   << byName / 2 << " pairs) and sounds within " << number (alikeDb) << " dB by ear (" << byEar << " pairs).\n\n"
                   << retrievalTable (plain, near);
        }
        juce::String firstFive;
        std::map<juce::String, assist::Heard> heard;
        juce::Array<juce::var> requestSummaries;
        for (const auto& f : requestFiles)
        {
            const juce::var s = requestsPass (catalog, synonyms, host, here (f), heard, firstFive, results);
            requestSummaries.add (s);
            report << "\n" << here (f).getFileName() << ": " << s["requests"].toString() << " requests start a new sound; "
                   << juce::roundToInt ((double) s["fellToFiller"]) << "% fell to filler (under 5 sounds matched).";
            if ((int) s["withExpectations"] > 0)
                report << " Of the first 5 sounds offered for the " << s["withExpectations"].toString() << " with expectations, "
                       << juce::roundToInt ((double) s["firstFiveMeetingAll"]) << "% already meet all of them as they are, and "
                       << juce::roundToInt ((double) s["linesWithOneMeetingAll"]) << "% of those requests have at least one such sound.";
            report << "\n";
            if (const auto* list = s["fellToFillerRequests"].getArray(); list != nullptr && ! list->isEmpty())
            {
                report << "  Fell to filler:\n";
                for (const auto& r : *list) report << "    " << r.toString() << "\n";
            }
        }
        put (meta, "requests", requestSummaries);
        put (meta, "seconds", (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0);

        folder.getChildFile ("run.json").replaceWithText (juce::JSON::toString (meta, false));
        juce::String jsonl;
        for (const auto& r : results) jsonl << juce::JSON::toString (r, true) << "\n";
        folder.getChildFile ("results.jsonl").replaceWithText (jsonl);
        if (firstFive.isNotEmpty()) folder.getChildFile ("first5.txt").replaceWithText (firstFive);
        folder.getChildFile ("report.txt").replaceWithText (report);
        std::cout << "\n" << report << "\nWritten to " << folder.getFullPathName() << " in " << seconds() << "." << std::endl;
        return 0;
    }

    // ---- check, with no model ----------------------------------------------------------------
    // How many categories the round-trip file's sounds come from.
    size_t perCategoryCount (const std::vector<Line>& lines, const Bank& bank)
    {
        std::set<juce::String> categories;
        for (const auto& l : lines)
            if (const int i = bank.indexOf (l.preset); i >= 0) categories.insert (bank.sounds[(size_t) i].category);
        return categories.size();
    }

    int check (const juce::StringArray&)
    {
        int failures = 0;
        const auto expect = [&failures] (bool ok, const juce::String& what)
        {
            if (! ok) { ++failures; std::cout << "FAIL " << what << std::endl; }
        };

        Host host;
        const double started = juce::Time::getMillisecondCounterHiRes();
        const Bank bank = loadBank (host);
        std::cout << "Measured " << bank.sounds.size() << " factory sounds in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - started) / 1000.0, 1) << " s." << std::endl;

        // the round-trip file: real, eligible sounds, three requests each
        const auto roundTrip = roundTripLines (sourceFile ("Tests/ask-bench/round-trip.txt"));
        std::map<juce::String, int> perSound;
        std::set<juce::String> requests;
        for (const auto& l : roundTrip)
        {
            const int i = bank.indexOf (l.preset);
            expect (i >= 0, "round-trip.txt line " + juce::String (l.number) + " names " + l.preset + ", which is not in the bank");
            if (i >= 0) expect (bank.sounds[(size_t) i].eligible, "round-trip.txt names " + l.preset + ", a template or a sound with a step sequencer, which ASK does not start from");
            expect (l.request.length() >= 4, "round-trip.txt line " + juce::String (l.number) + " has no request");
            expect (requests.insert (l.request.toLowerCase()).second, "round-trip.txt has the request \"" + l.request + "\" twice");
            ++perSound[l.preset];
        }
        expect (perSound.size() >= 50, "round-trip.txt names " + juce::String ((int) perSound.size()) + " sounds; the bench needs at least 50");
        for (const auto& [name, n] : perSound)
            expect (n == 3, "round-trip.txt has " + juce::String (n) + " requests for " + name + ", not 3 (its description and two rewordings)");
        std::cout << "round-trip.txt: " << roundTrip.size() << " requests for " << perSound.size() << " sounds." << std::endl;

        // the held-out file: enough requests, every expectation one the scorer understands
        const auto heldOut = heldOutLines (sourceFile ("Tests/ask-bench/held-out.txt"));
        int withExpectations = 0, followUps = 0;
        for (const auto& l : heldOut)
        {
            followUps += l.follow ? 1 : 0;
            if (l.expect.isEmpty()) continue;
            ++withExpectations;
            assist::Sound blank;
            for (const auto& e : scoreExpectations (l.expect, {}, {}, blank))
                expect (e.got != "not a word this understands" && e.got != "no such setting",
                        "held-out.txt line " + juce::String (l.number) + ": the scorer does not understand \"" + e.word + "\"");
        }
        {
            const auto someRoundTrip = spread (roundTrip, 60);
            const auto someHeldOut = spread (heldOut, 60);
            std::map<juce::String, int> kept;
            std::set<juce::String> categories;
            for (const auto& l : someRoundTrip)
            {
                ++kept[l.preset];
                if (const int i = bank.indexOf (l.preset); i >= 0) categories.insert (bank.sounds[(size_t) i].category);
            }
            bool whole = true;
            for (const auto& [name, n] : kept) whole = whole && n == perSound[name];
            expect (whole && someRoundTrip.size() <= 60 && someRoundTrip.size() >= 50, "--limit 60 does not keep whole round-trip sounds, about 60 lines");
            expect (categories.size() * 10 >= perCategoryCount (roundTrip, bank) * 8, "--limit 60 reaches only " + juce::String ((int) categories.size()) + " categories");
            bool parents = ! someHeldOut.empty() && ! someHeldOut.front().follow;
            for (size_t i = 1; i < someHeldOut.size(); ++i)
                if (someHeldOut[i].follow) parents = parents && someHeldOut[i].number == someHeldOut[i - 1].number + 1;
            expect (parents && someHeldOut.size() <= 60 && someHeldOut.size() >= 50, "--limit 60 splits a held-out sound from its changes, or is far from 60 lines");
            std::cout << "--limit 60: " << someRoundTrip.size() << " round-trip requests from " << kept.size() << " sounds in " << categories.size()
                      << " categories, " << someHeldOut.size() << " held-out requests." << std::endl;
        }
        expect (heldOut.size() >= 90, "held-out.txt holds " + juce::String ((int) heldOut.size()) + " requests; the bench needs about 100");
        expect (heldOut.empty() || ! heldOut.front().follow, "held-out.txt starts with a change, which has no sound to change");
        std::cout << "held-out.txt: " << heldOut.size() << " requests, " << followUps << " of them changes, " << withExpectations << " with expectations." << std::endl;

        // leaving out: the sound a request came from is never offered, and without that it often would be
        {
            assist::ScriptedClient nobody;
            assist::SoundDesigner designer (nobody, factoryCatalog (host.proc), {});
            int offeredItself = 0;
            for (const auto& l : roundTrip)
            {
                designer.leaveOut.clear();
                const auto open = designer.shortlist (l.request);
                offeredItself += std::any_of (open.begin(), open.end(), [&l] (const auto* e) { return e->name == l.preset; }) ? 1 : 0;
                designer.leaveOut.add (l.preset);
                const auto closed = designer.shortlist (l.request);
                expect (std::none_of (closed.begin(), closed.end(), [&l] (const auto* e) { return e->name == l.preset; }),
                        "the shortlist still offers " + l.preset + " when it is left out");
            }
            std::cout << "Without leaving it out, the shortlist would offer the sound itself for " << offeredItself << " of " << roundTrip.size() << " requests." << std::endl;
        }

        // the retrieval bench, on a small made-up catalog: the same figures every time, a request's
        // own sound never listed, its near-duplicates left out in the second pass, and a request
        // in words no sound uses counted as falling to filler
        {
            const std::vector<std::array<const char*, 3>> made {
                { "Warm Pad", "Pad", "A warm pad that drifts slowly." },   { "Warm Drift", "Pad", "A warm pad, wide and slow." },
                { "Glass Pad", "Pad", "A bright pad with shimmer." },      { "Silk Pad", "Pad", "A soft warm pad." },
                { "Sub Bass", "Bass", "A deep sub bass for trap." },        { "Sub Rumble", "Bass", "A deep rumbling sub." },
                { "Grit Bass", "Bass", "A dirty bass with drive." },        { "Velvet Keys", "Keys", "Soft keys for a ballad." },
                { "Bell Keys", "Keys", "Bright keys with a bell tone." },   { "Init", "Templates", "Start here." } };
            std::vector<assist::CatalogEntry> toy;
            Bank small;
            for (size_t i = 0; i < made.size(); ++i)
            {
                assist::CatalogEntry e;
                e.name = made[i][0];
                e.category = made[i][1];
                e.notes = made[i][2];
                toy.push_back (e);
                BankEntry b;
                b.name = e.name;
                b.category = e.category;
                b.notes = e.notes;
                b.eligible = true;
                for (size_t k = 0; k < kWeights.size(); ++k) b.values.push_back (std::sin (1.0 + 1.7 * (double) i + 0.9 * (double) k));
                small.sounds.push_back (b);
            }
            small.spread.assign (kWeights.size(), 1.0);
            small.hash = "toy";
            std::vector<Line> toyLines;
            for (const auto& [preset, request] : std::vector<std::pair<const char*, const char*>> {
                     { "Warm Pad", "a warm pad that drifts" }, { "Sub Bass", "deep sub for trap" }, { "Bell Keys", "zzz qqq" } })
            {
                Line l;
                l.kind = "rt";
                l.number = (int) toyLines.size() + 1;
                l.preset = preset;
                l.request = request;
                toyLines.push_back (l);
            }
            const Siblings near = nameSiblings (toy);
            const auto toyTable = assist::SynonymTable::parse ("sub = bass\n");
            const auto both = [&] (std::vector<juce::var>& lines)
            {
                juce::String text = juce::JSON::toString (retrievalPass (toy, small, toyLines, nullptr, &toyTable, lines), true)
                                  + juce::JSON::toString (retrievalPass (toy, small, toyLines, &near, &toyTable, lines), true);
                for (const auto& r : lines) text << juce::JSON::toString (r, true);
                return text;
            };
            std::vector<juce::var> once, twice;
            expect (both (once) == both (twice), "the retrieval bench gives other figures the second time on the same catalog");
            expect (near.count ("Warm Pad") == 1 && near.at ("Warm Pad").contains ("Warm Drift") && near.count ("Bell Keys") == 0
                        && near.count ("Sub Bass") == 1 && near.at ("Sub Bass").contains ("Sub Rumble"),
                    "near-duplicates by name are not the sounds that share a first word and a category");
            bool ownListed = false, siblingListed = false;
            juce::String firstFor[2];
            for (const auto& r : once)
            {
                const bool second = r["pass"].toString() == "near";
                for (const auto& e : *r["listed"].getArray())
                {
                    ownListed = ownListed || e["name"] == r["preset"];
                    if (second && near.count (r["preset"].toString()) == 1)
                        siblingListed = siblingListed || near.at (r["preset"].toString()).contains (e["name"].toString());
                }
                if ((int) r["line"] == 2) firstFor[second ? 1 : 0] = (*r["listed"].getArray())[0]["name"].toString();
                if ((int) r["line"] == 3)
                    expect ((bool) r["fellToFiller"] && (int) r["matched"] == 0, "a request in no word of the catalog does not count as falling to filler");
            }
            expect (! ownListed, "the retrieval bench lists a request's own sound");
            expect (! siblingListed, "the retrieval bench's second pass lists a near-duplicate of the request's sound");
            expect (firstFor[0] == "Sub Rumble" && firstFor[1] == "Grit Bass",
                    "\"deep sub for trap\" is not offered Sub Rumble first, then with it left out Grit Bass (" + firstFor[0] + ", " + firstFor[1] + ")");
        }

        // ranking: a sound played again ranks itself first; Init seldom comes near any of them
        {
            int initFar = 0, n = 0;
            const int init = bank.indexOf ("Init");
            for (const auto& [name, count] : perSound)
            {
                const int i = bank.indexOf (name);
                if (i < 0) continue;
                ++n;
                const Features again = probe (host, bank.sounds[(size_t) i].sound);
                expect (again.audible && bank.rank (again.values(), i) == 1, name + " played again does not rank itself first");
                if (init >= 0) initFar += bank.rank (bank.sounds[(size_t) init].values, i) > 5 ? 1 : 0;
            }
            expect (n == 0 || initFar * 10 >= n * 9, "Init comes among the nearest 5 of " + juce::String (n - initFar) + " of " + juce::String (n) + " round-trip sounds");
            int silent = 0;
            for (const auto& e : bank.sounds) silent += e.features.audible ? 0 : 1;
            expect (silent == 0, juce::String (silent) + " factory sounds measure as silent on the bench's probe");

            // how much "near" means: a sound's nearest other sound shares its category how often,
            // against how often a sound picked at random would
            std::map<juce::String, int> perCategory;
            for (const auto& e : bank.sounds) ++perCategory[e.category];
            int same = 0;
            double chance = 0.0;
            for (size_t i = 0; i < bank.sounds.size(); ++i)
            {
                int best = -1;
                double bestDistance = 1.0e300;
                for (size_t j = 0; j < bank.sounds.size(); ++j)
                    if (j != i)
                        if (const double d = bank.distance (bank.sounds[i].values, bank.sounds[j].values); d < bestDistance) { bestDistance = d; best = (int) j; }
                same += best >= 0 && bank.sounds[(size_t) best].category == bank.sounds[i].category ? 1 : 0;
                chance += (perCategory[bank.sounds[i].category] - 1) / (double) (bank.sounds.size() - 1);
            }
            const double sharePercent = 100.0 * same / (double) bank.sounds.size(), chancePercent = 100.0 * chance / (double) bank.sounds.size();
            std::cout << "A sound's nearest other sound is of its own category for " << juce::roundToInt (sharePercent) << "% of the bank (by chance "
                      << juce::roundToInt (chancePercent) << "%)." << std::endl;
            expect (sharePercent > 2.0 * chancePercent, "the bench's measurements barely tell one kind of sound from another");
        }

        // one request through the whole path, with prepared replies: the seed goes with every call
        {
            const juce::File scratch = juce::File::createTempFile ("ask-bench");
            assist::ScriptedClient replies;
            replies.replies = { prepared::start, prepared::pad };
            assist::SoundDesigner designer (replies, factoryCatalog (host.proc), [&host] (assist::Sound& s) { return hear (host, s); });
            Runner runner (designer, host, bank, scratch);
            Line line;
            line.kind = "rt";
            line.number = 1;
            line.preset = "Late Vibrato";
            line.request = "warm pad that opens slowly";
            const juce::var r = runner.run (line, 7, true, nullptr);
            expect ((bool) r["ok"], "a prepared round trip fails: " + r["error"].toString());
            expect ((int) r["rank"] >= 1 && (int) r["rank"] <= (int) bank.sounds.size(), "a prepared round trip has no rank");
            expect (r["startedFrom"].toString() == prepared::startName && r.hasProperty ("startRank"), "a prepared round trip does not say where it started");
            expect (r["candidates"].toString().startsWith (juce::String (prepared::startName) + "|") && r.hasProperty ("bestCandidateRank")
                        && (int) r["bestCandidateRank"] <= (int) r["startRank"],
                    "a prepared round trip does not list its candidates, or the nearest of them");
            expect (scratch.getChildFile ("sounds").getChildFile ("rt-001-s7.wav").existsAsFile(), "a prepared round trip writes no sound to listen to");
            expect (replies.seen.size() == 2, "a prepared round trip asked the model " + juce::String ((int) replies.seen.size()) + " times, not twice");
            for (const auto& q : replies.seen)
                expect (q.seed == 7, "a request went to the model without the bench's seed");

            Line ho;
            ho.kind = "ho";
            ho.number = 1;
            ho.request = "warm pad that opens slowly";
            ho.expect = "attack>250 opens";
            replies.replies.insert (replies.replies.end(), { prepared::start, prepared::pad });
            const juce::var h = runner.run (ho, 7, false, nullptr);
            expect ((bool) h["ok"] && (int) h["expectations"] == 2, "a prepared held-out request is not scored on its expectations");

            // rescoring a run's saved sound gives what the run gave, with the scorer unchanged
            const juce::File heldOutFile = scratch.getChildFile ("held-out.txt");
            heldOutFile.replaceWithText (ho.request + " | " + ho.expect + "\n");
            juce::var meta = newObject();
            put (meta, "heldOutFile", heldOutFile.getFileName() + " " + hashOf (heldOutFile.loadFileAsString()));
            scratch.getChildFile ("run.json").replaceWithText (juce::JSON::toString (meta, false));
            scratch.getChildFile ("results.jsonl").replaceWithText (juce::JSON::toString (h, true) + "\n");
            juce::String error;
            const juce::File again = scratch.getSiblingFile (scratch.getFileName() + "-rescored");
            const int differ = rescoreRun (scratch, again, heldOutFile, error);
            const auto rescored = readResults (again);
            expect (differ == 0 && rescored.size() == 1 && rescored.front()["expected"] == h["expected"],
                    "rescoring a run's own sound scores it differently: " + (error.isNotEmpty() ? error : (rescored.empty() ? juce::String ("nothing") : rescored.front()["expected"].toString()) + " against " + h["expected"].toString()));
            heldOutFile.replaceWithText ("another request | tuned\n");
            expect (rescoreRun (scratch, again.getSiblingFile (again.getFileName() + "2"), heldOutFile, error) < 0, "a run is rescored against requests it did not ask");
            again.deleteRecursively();
            scratch.deleteRecursively();
        }

        // the sizes a comparison needs before it counts: the cases the first listening settled
        {
            const auto passes = [] (const juce::String& word, double startHz, double endHz, double wasHz, double isHz, double wasTail, double isTail, double wasMs, double isMs)
            {
                assist::Heard before, after;
                for (auto* h : { &before, &after }) { h->played = true; h->root = 48; }
                before.centreHz = wasHz;  after.centreHz = isHz;
                before.tailSeconds = wasTail;  after.tailSeconds = isTail;
                before.speakMs = wasMs;  after.speakMs = isMs;
                after.startHz = startHz;  after.endHz = endHz;
                return scoreExpectations (word, before, after, assist::Sound()).front().met;
            };
            expect (! passes ("opens", 175, 230, 0, 0, 0, 0, 0, 0), "a pad that brightens from 175 to 230 Hz (unheard) still counts as opening");
            expect (passes ("opens", 217, 1975, 0, 0, 0, 0, 0, 0), "a pad that opens from 217 to 1975 Hz does not count as opening");
            expect (passes ("closes", 2000, 900, 0, 0, 0, 0, 0, 0) && ! passes ("closes", 2000, 1500, 0, 0, 0, 0, 0, 0), "closing is not sized like opening");
            expect (passes ("darker", 0, 0, 615, 395, 0, 0, 0, 0) && passes ("brighter", 0, 0, 1116, 1624, 0, 0, 0, 0), "a change heard as darker or brighter does not count");
            expect (! passes ("brighter", 0, 0, 1000, 1150, 0, 0, 0, 0), "a fifth of an octave counts as brighter");
            expect (! passes ("shorter", 0, 0, 0, 0, 5.9, 3.7, 0, 0), "a tail cut from 5.9 to 3.7 s (unheard) still counts as shorter");
            expect (passes ("shorter", 0, 0, 0, 0, 5.9, 2.5, 0, 0) && passes ("longer", 0, 0, 0, 0, 0.6, 1.5, 0, 0), "a halved or doubled tail does not count");
            expect (! passes ("longer", 0, 0, 0, 0, 0.0, 0.2, 0, 0), "a tail of 0.2 s after none counts as longer");
            expect (passes ("slower", 0, 0, 0, 0, 0, 0, 400, 700) && ! passes ("slower", 0, 0, 0, 0, 0, 0, 400, 500), "speaking half as long again is not what slower means");
        }

        // what the held-out figure is made of: a request that failed met none of its expectations
        // (left out of the count, a version that failed its hard requests scored higher than one
        // that answered them); a quantity nobody knows is not read as brightness; "longer" is not
        // scored where the tail before leaves no room to double within what is measured; and a
        // request that failed is not among those that made the sound a later change starts from
        {
            const juce::File scratch = juce::File::createTempFile ("ask-bench-failed");
            assist::ScriptedClient silent;                                  // (it has no replies: every request fails)
            assist::SoundDesigner designer (silent, factoryCatalog (host.proc), [&host] (assist::Sound& s) { return hear (host, s); });
            Runner runner (designer, host, bank, scratch);
            Line ho;
            ho.kind = "ho";
            ho.number = 1;
            ho.request = "warm pad that opens slowly";
            ho.expect = "attack>250 opens";
            const juce::var failed = runner.run (ho, 7, false, nullptr);
            expect (! (bool) failed["ok"] && (int) failed["expectations"] == 2 && (int) failed["met"] == 0,
                    "a held-out request that failed carries " + juce::String ((int) failed["expectations"]) + " expectations, not its 2, none of them met");
            juce::var answered = newObject();
            put (answered, "kind", "ho");
            put (answered, "seed", 7);
            put (answered, "ok", true);
            put (answered, "follow", false);
            put (answered, "seconds", 10.0);
            put (answered, "expectations", 2);
            put (answered, "met", 2);
            const Score both = scoreOf ({ answered, failed }, 7);
            expect (both.failed == 1 && both.expectations == 4 && both.met == 2,
                    "a run of one request that met its 2 expectations and one that failed scores " + juce::String (both.met) + " of " + juce::String (both.expectations) + ", not 2 of 4");
            scratch.deleteRecursively();

            // a run from before that: rescoring gives its failed results their expectations
            const juce::File old = juce::File::createTempFile ("ask-bench-old"), again = old.getSiblingFile (old.getFileName() + "-rescored");
            const juce::File heldOutFile = old.getChildFile ("held-out.txt");
            old.createDirectory();
            heldOutFile.replaceWithText (ho.request + " | " + ho.expect + "\n");
            juce::var meta = newObject(), before = failed.clone();
            put (meta, "heldOutFile", heldOutFile.getFileName() + " " + hashOf (heldOutFile.loadFileAsString()));
            before.getDynamicObject()->removeProperty ("expectations");
            before.getDynamicObject()->removeProperty ("met");
            old.getChildFile ("run.json").replaceWithText (juce::JSON::toString (meta, false));
            old.getChildFile ("results.jsonl").replaceWithText (juce::JSON::toString (before, true) + "\n");
            juce::String error;
            const int differ = rescoreRun (old, again, heldOutFile, error);
            const auto rescored = readResults (again);
            expect (differ == 1 && rescored.size() == 1 && (int) rescored.front()["expectations"] == 2 && (int) rescored.front()["met"] == 0,
                    "rescoring an older run does not give its failed request the 2 expectations it missed" + (error.isNotEmpty() ? ": " + error : juce::String()));
            again.deleteRecursively();
            old.deleteRecursively();

            assist::Heard pad;
            pad.played = true;
            pad.speakMs = 312.0;
            pad.centreHz = 1000.0;
            const auto misspelt = scoreExpectations ("atack>250 brightness<2000 bright<2000 attack>250", {}, pad, assist::Sound());
            expect (misspelt.size() == 4 && misspelt[0].got == "not a word this understands" && ! misspelt[0].met && misspelt[1].got == "not a word this understands"
                        && ! misspelt[1].met && misspelt[2].met && misspelt[3].met,
                    "\"atack>250\" and \"brightness<2000\" are scored (as brightness) though no such quantity is known: " + (misspelt.empty() ? juce::String() : misspelt[0].got));

            assist::Heard was = pad, is = pad;
            was.tailSeconds = 9.0;
            is.tailSeconds = assist::kLongestTail;
            int met = 0;
            const auto capped = scoreExpectations ("longer", was, is, assist::Sound());
            const juce::String cappedText = expectationsText (capped, met);
            expect (capped.size() == 1 && ! capped[0].scored && scoredCount (capped) == 0 && met == 0 && cappedText == "longer unscored (9.0 to " + juce::String (assist::kLongestTail, 1) + ")"
                        && measuredOf (cappedText)["expectations missed"].isEmpty() && measuredOf (cappedText)["tail s before"] == "9.0",
                    "\"longer\" after a tail of 9 s, which cannot double within the " + juce::String (assist::kLongestTail, 0) + " s a tail is measured for, is scored all the same: " + cappedText);
            was.tailSeconds = 7.5;
            const auto room = scoreExpectations ("longer", was, is, assist::Sound());
            expect (room.size() == 1 && room[0].scored && room[0].met, "\"longer\" after a tail of 7.5 s, met by one of " + juce::String (assist::kLongestTail, 0) + " s, is not scored");

            const auto result = [] (int line, bool follow, bool ok, const char* request)
            {
                juce::var r = newObject();
                put (r, "kind", "ho");
                put (r, "line", line);
                put (r, "seed", 1);
                put (r, "follow", follow);
                put (r, "ok", ok);
                put (r, "request", request);
                return r;
            };
            // (a change asked of no sound, as after a new sound that failed, is run as a new sound: "follow" is false)
            const HeldOut held = heldOutOf ({ result (1, false, true, "warm pad"), result (2, true, false, "brighter"), result (3, true, true, "longer tail"),
                                              result (4, false, false, "tom drum"), result (5, false, true, "shorter"), result (6, true, true, "darker") }, 1);
            const auto previous = [&held] (int line) { const auto p = held.previous.find (line); return p != held.previous.end() ? p->second : juce::String ("(none)"); };
            expect (previous (2) == "warm pad" && previous (3) == "warm pad" && previous (5) == "(none)" && previous (6) == "shorter",
                    "a change is said to start from requests that failed: line 3 from \"" + previous (3) + "\", line 6 from \"" + previous (6) + "\"");
        }

        checkListening (expect);

        std::cout << (failures == 0 ? "ask-bench: all checks pass" : "ask-bench: " + juce::String (failures) + " checks fail") << std::endl;
        return failures == 0 ? 0 : 1;
    }

    // ---- pick --------------------------------------------------------------------------------
    // A sample for the round-trip file: --per sounds of every category, from the packs that have
    // been listened to (the first bank and Core II), each with the first sentence of its notes.
    int pick (const juce::StringArray& args)
    {
        const int per = option (args, "--per", "4").getIntValue();
        Host host;
        std::map<juce::String, std::vector<juce::String>> byCategory;
        std::map<juce::String, juce::String> sentence;
        for (const auto& info : host.proc.presets.presets())
        {
            if (! info.factory || info.category == "Templates" || (info.pack.isNotEmpty() && info.pack != "Core" && info.pack != "Core II")) continue;
            juce::String error;
            assist::Sound sound;
            if (! assist::Sound::fromVar (host.proc.presets.load (info, error), sound, error) || assist::usesSequencers (sound)) continue;
            byCategory[info.category].push_back (info.name);
            sentence[info.name] = firstSentence (info.notes);
        }
        juce::Random random (20261230);
        for (auto& [category, names] : byCategory)
        {
            shuffle (names, random);
            std::cout << "# " << category << std::endl;
            for (int i = 0; i < per && i < (int) names.size(); ++i)
                std::cout << names[(size_t) i] << " | " << sentence[names[(size_t) i]] << std::endl;
        }
        return 0;
    }

    int command (const juce::StringArray& args)
    {
        const juce::String what = args[1];
        if (what == "run")    return run (args);
        if (what == "report")
        {
            if (args.size() < 3) { std::cout << "usage: CnoidalTool ask-bench report <run folder> [<another run folder>]" << std::endl; return 2; }
            const juce::File a = juce::File::getCurrentWorkingDirectory().getChildFile (args[2]);
            const juce::File b = args.size() > 3 ? juce::File::getCurrentWorkingDirectory().getChildFile (args[3]) : juce::File();
            std::cout << report (a, b);
            return readResults (a).empty() ? 1 : 0;
        }
        if (what == "listen") return listen (args);
        if (what == "tally")  return tally (args);
        if (what == "check")  return check (args);
        if (what == "pick")   return pick (args);
        if (what == "rescore") return rescore (args);
        if (what == "retrieval") return retrieval (args);
        if (what == "clapdump") return clapDump (args);
        std::cout << "usage: CnoidalTool ask-bench run|report|rescore|listen|tally|check|pick|retrieval ..." << std::endl;
        return 2;
    }
}

int askBench (const juce::StringArray& args)       { return bench::command (args); }

// CnoidalTool vocab [--check <synonyms file>]
int vocab (const juce::StringArray& args)
{
    Host host;
    const auto catalog = factoryCatalog (host.proc);
    const Vocabulary v = vocabularyOf (catalog);

    if (args.contains ("--check"))
    {
        const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--check"));
        if (! file.existsAsFile()) { std::cout << "No file " << file.getFullPathName() << std::endl; return 2; }
        assist::SynonymTable table;
        const auto problems = synonymProblems (file.loadFileAsString(), v, &table);
        int said = 0, means = 0;
        for (const auto& g : table.groups()) { said += (int) g.said.size(); means += g.means.size(); }
        for (const auto& p : problems) std::cout << "FAIL " << p << std::endl;
        std::cout << file.getFileName() << ": " << table.groups().size() << " lines, " << said << " things people say, " << means
                  << " of the bank's words on the right; " << problems.size() << " problem(s)." << std::endl;
        return problems.isEmpty() ? 0 : 1;
    }

    const auto byUse = [] (const std::map<juce::String, int>& counts, int least)
    {
        std::vector<std::pair<juce::String, int>> list;
        for (const auto& [w, n] : counts)
            if (n >= least) list.emplace_back (w, n);
        std::stable_sort (list.begin(), list.end(), [] (const auto& a, const auto& b) { return a.second > b.second; });
        return list;
    };
    const auto columns = [] (const std::vector<std::pair<juce::String, int>>& list)
    {
        juce::String line;
        for (size_t i = 0; i < list.size(); ++i)
        {
            line << (list[i].first + " " + juce::String (list[i].second)).paddedRight (' ', 22);
            if (i % 5 == 4 || i + 1 == list.size()) { std::cout << "  " << line.trimEnd() << std::endl; line.clear(); }
        }
    };
    std::cout << v.sounds << " factory sounds ASK can start from (the step-sequencer sounds left out). How many use each word:" << std::endl;
    std::cout << std::endl << "Categories" << std::endl;
    columns (byUse (v.categories, 1));
    for (const auto& g : bank::tagGroups())
    {
        std::vector<std::pair<juce::String, int>> list;
        for (const auto& t : g.tags) list.emplace_back (t, v.tags.count (t) == 1 ? v.tags.at (t) : 0);
        std::cout << std::endl << "Tags: " << g.name << std::endl;
        columns (list);
    }
    const auto words = byUse (v.words, Vocabulary::kMinUses);
    std::cout << std::endl << "Words of the descriptions (the first sentence of the notes) that at least " << Vocabulary::kMinUses
              << " sounds use: " << words.size() << std::endl;
    columns (words);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// tool-check: this program's own workings, where the tests and the bank's reference files rest on
// them. A failed JUCE check ends a run with status 1; a wait for work on another thread follows
// the work; `fingerprint --write` says what it changes in the file, no more and no less; `presets`
// clears what a run that was stopped left behind; and the list of sounds from before the plan
// keeps its length.
int toolChecks (const juce::StringArray& args)
{
    // (what this test runs itself as, in another process, for the first check)
    if (args.contains ("--fail-a-juce-check"))
    {
        jassertfalse;
        std::cout << "went on after the failed check" << std::endl;
        return 0;
    }
    if (args.contains ("--fail-nothing"))
        return 0;

    int checks = 0, problems = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok) { ++problems; std::cout << "FAIL " << what << std::endl; }
        else if (args.contains ("--verbose")) std::cout << "ok   " << what << std::endl;
    };

    // ---- a failed JUCE check: the program goes on, as it did, and ends with status 1
    {
        const auto asItself = [] (const char* option, juce::String& said)
        {
            juce::ChildProcess other;
            if (! other.start (juce::StringArray { juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName(), "tool-check", option }))
                return -1;
            said = other.readAllProcessOutput();
            return other.waitForProcessToFinish (60000) ? (int) other.getExitCode() : -1;
        };
        juce::String said, saidNothing;
        const int failing = asItself ("--fail-a-juce-check", said), passing = asItself ("--fail-nothing", saidNothing);
        const bool named = said.contains ("JUCE Assertion failure in CnoidalTool.cpp:"), wentOn = said.contains ("went on after the failed check");
        // (its words are not repeated here as they are: scripts/sanitize.sh counts every such line in a test's output)
        expect (failing == 1 && named && wentOn, "a run in which a check of JUCE's own fails goes on to its end and then ends with status 1 (status "
                                                     + juce::String (failing) + (named ? ", the line that says where is there" : ", no line says where")
                                                     + (wentOn ? "" : ", it did not go on") + ")");
        expect (passing == 0 && ! saidNothing.contains ("JUCE Assertion"), "and a run in which none fails ends with status 0 (status " + juce::String (passing) + ")");
    }

    // ---- a wait for work on another thread follows the work
    {
        expect (! waitIsOver (59000.0, 59000.0, 60000.0), "a wait of 60 s is not over after 59 s");
        expect (waitIsOver (61000.0, 61000.0, 60000.0), "it is over after 61 s in which the program had a processor all the time");
        expect (! waitIsOver (61000.0, 5000.0, 60000.0), "it is not over after 61 s in which the program had a processor for 5 s: the work is still being done");
        expect (waitIsOver (601000.0, 5000.0, 60000.0), "it is over after ten times as long, whatever was done");
        expect (! waitIsOver (61000.0, -1.0, 60000.0) && waitIsOver (601000.0, -1.0, 60000.0), "where the time on a processor cannot be read, the ten times alone hold");

        // work that takes four times the limit on the clock and next to nothing on a processor, as
        // a thread that is kept waiting does: something that sleeps, here
        std::atomic<bool> finished { false };
        std::thread slow ([&finished] { juce::Thread::sleep (240); finished = true; });
        const double began = juce::Time::getMillisecondCounterHiRes();
        const bool waited = waitWhileWorking ([&finished] { return finished.load(); }, 60.0, [] { juce::Thread::sleep (2); });
        const double took = juce::Time::getMillisecondCounterHiRes() - began;
        slow.join();
        expect (waited, "work that is kept waiting past the limit is waited for (gave up after " + juce::String (juce::roundToInt (took)) + " ms of a 60 ms limit)");
        const double began2 = juce::Time::getMillisecondCounterHiRes();
        const bool never = waitWhileWorking ([] { return false; }, 30.0, [] { juce::Thread::sleep (2); });
        const double took2 = juce::Time::getMillisecondCounterHiRes() - began2;
        expect (! never && took2 >= 30.0, "and something that never comes is given up on (after " + juce::String (juce::roundToInt (took2)) + " ms of a 30 ms limit)");
    }

    // ---- fingerprint --write: what it says it changes is what changes in the file
    {
        Fingerprint f;
        f.level = -18.0; f.peak = -6.0; f.speak = 5.0; f.tail = -30.0; f.balance = 0.0; f.side = -20.0; f.partial = 110.004; f.lead = 12.0;
        for (int b = 0; b < Fingerprint::kBands; ++b) f.band[b] = -10.0 - 3.0 * b;
        f.band[0] = -57.324;
        f.band[7] = -70.004;
        const auto inFile = [] (const Fingerprint& x) { return juce::JSON::parse (juce::JSON::toString (fingerprintToVar (x), fingerprintFormat())); };
        const juce::var then = inFile (f);
        expect (juce::JSON::toString (then, fingerprintFormat()) == juce::JSON::toString (fingerprintToVar (f), fingerprintFormat()),
                "(an entry read back from the file is written as it was)");
        const juce::String same = fingerprintRewrites (then, f);
        expect (same.isEmpty(), "a sound that plays as it was recorded, its strongest partial at 110.004 Hz, is not listed as moved (" + same + ")");

        Fingerprint g = f;
        g.band[0] = -57.326;                // the file's -57.32 becomes -57.33
        const juce::String lastDigit = fingerprintRewrites (then, g);
        expect (lastDigit.contains ("below 100 Hz -57.32 -> -57.33 dB"), "a band whose last digit in the file changes is listed (" + lastDigit + ")");
        g = f;
        g.band[7] = -70.006;                // under what the test compares, and still a line of the file that changes
        const juce::String quiet = fingerprintRewrites (then, g);
        expect (quiet.contains ("above 6.4 kHz -70.00 -> -70.01 dB"), "and so is one too quiet for the test to compare (" + quiet + ")");
        g = f;
        g.partial = 110.006;
        const juce::String partial = fingerprintRewrites (then, g);
        expect (partial.contains ("strongest partial 110.00 -> 110.01 Hz"), "and the strongest partial, once its hundredth of a hertz changes (" + partial + ")");
        g = f;
        g.level = -17.2;
        expect (fingerprintDifference (then, g).contains ("level -18.00 -> -17.20 dB") && fingerprintDifference (then, f).isEmpty(),
                "what the test allows is as it was: 0.8 dB of level is beyond it, the sound as recorded is not");
    }

    // ---- presets: a run touches only what it owns. A command that is refused touches nothing;
    // a second run for the same folder stops; the swap keeps the old folder and bank until both new
    // ones are in place, whichever rename fails; and a run stopped at any point is undone or
    // finished by the next from its record, leaving the old pair or the new pair whole. Names that
    // only look like left-overs (someone's own folders and files) stay, whatever happens.
    {
        const juce::File root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getChildFile ("cnoidal-tool-check-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
        const juce::File target = root.getChildFile ("Presets"), bankFile = root.getChildFile ("Bank/factory.cnobank");
        const auto put = [&root] (const char* path, const juce::String& text = "x")
        {
            const auto f = root.getChildFile (path);
            f.getParentDirectory().createDirectory();
            f.replaceWithText (text);
            return f;
        };
        // someone's own, named like what a run leaves behind, and files that only begin like them
        const juce::File lookalikes[] = { put ("Presets.previous-personal/marker"), put ("Presets.building-test/marker"),
                                          put ("Bank/factory.cnobank.building-notes"), put ("Bank/factory.cnobank.previous-mine"),
                                          put ("Presets.building-notes.txt"), put ("Presets Mine/Own.cnopreset") };
        const auto lookalikesStay = [&lookalikes]
        {
            for (const auto& f : lookalikes)
                if (f.loadFileAsString() != "x")
                    return false;
            return true;
        };
        const auto run = [] (const juce::StringArray& given)
        {
            std::cout << "  (presets " << given.joinIntoString (" ") << ")" << std::endl;
            juce::StringArray all { "presets" };
            all.addArray (given);
            return writePresets (all);
        };

        // refused: every way the command itself is wrong, and a folder holding presets of someone's own
        put ("Presets/unrelated.cnopreset", "mine");
        expect (run ({}) == 2 && run ({ "--replace" }) == 2, "presets: a command with no folder is refused");
        expect (run ({ target.getFullPathName(), "--pack", "No Such Pack" }) == 1, "presets: a pack that does not exist is refused");
        expect (run ({ target.getFullPathName() }) == 1, "presets: a folder holding a preset the bank does not name is refused without --replace");
        expect (lookalikesStay() && target.getChildFile ("unrelated.cnopreset").loadFileAsString() == "mine"
                    && ! BankTransaction::recordFor (target).exists() && ! target.getSiblingFile ("Presets.bank-lock").exists(),
                "presets: a refused command touches nothing: not the folder's own presets, not folders and files that only look like left-overs, "
                "and it writes no record or lock of its own");

       #if ! JUCE_WINDOWS
        // a second run for the same folder, while a first holds it, stops and touches nothing
        {
            const BankLock first (target);
            const auto live = put ("Presets.building-00001a2b3c4d5e6f/Half.cnopreset");     // what the first run is building
            expect (first.held && run ({ target.getFullPathName(), "--replace" }) == 1 && live.existsAsFile() && lookalikesStay(),
                    "presets: a second run for a folder another run is writing stops, and leaves what the first is building");
            live.getParentDirectory().deleteRecursively();
        }
       #endif

        // the swap, with each rename failing in turn, and with the run stopped after each
        const auto fixture = [&]
        {
            target.deleteRecursively();
            put ("Presets/Old One.cnopreset", "old one");
            put ("Presets/Old Two.cnopreset", "old two");
            put ("Bank/factory.cnobank", "old bank");
            BankTransaction t = BankTransaction::begin (target, bankFile);
            t.save();
            t.staging.createDirectory();
            t.staging.getChildFile ("New One.cnopreset").replaceWithText ("new one");
            t.stagingBank.replaceWithText ("new bank");
            return t;
        };
        const auto oldPair = [&] { return target.getChildFile ("Old One.cnopreset").loadFileAsString() == "old one"
                                          && target.getChildFile ("Old Two.cnopreset").loadFileAsString() == "old two"
                                          && ! target.getChildFile ("New One.cnopreset").exists() && bankFile.loadFileAsString() == "old bank"; };
        const auto newPair = [&] { return target.getChildFile ("New One.cnopreset").loadFileAsString() == "new one"
                                          && ! target.getChildFile ("Old One.cnopreset").exists() && bankFile.loadFileAsString() == "new bank"; };
        const auto nothingLeft = [&] (const BankTransaction& t)
        {
            return ! t.staging.exists() && ! t.stagingBank.exists() && ! t.previous.exists() && ! t.previousBank.exists() && ! t.record().exists();
        };
        {
            BankTransaction t = fixture();
            juce::String error;
            expect (commitBank (t, renameOnly, error) && newPair() && nothingLeft (t) && lookalikesStay(),
                    "presets: the swap puts the new folder and bank in place, and then deletes the old ones (" + error + ")");
        }
        for (int failAt = 0; failAt < 4; ++failAt)
        {
            BankTransaction t = fixture();
            int calls = 0;
            juce::String error;
            const bool done = commitBank (t, [&] (const juce::File& a, const juce::File& b) { return calls++ == failAt ? false : renameOnly (a, b); }, error);
            // what writePresets does after a failed swap: the new pair, still beside, goes
            t.staging.deleteRecursively();
            t.stagingBank.deleteFile();
            t.forget();
            expect (! done && oldPair() && nothingLeft (t) && lookalikesStay(),
                    "presets: rename " + juce::String (failAt + 1) + " of the swap failing leaves the old folder and bank as they were (" + error + ")");
        }
        struct Stopped {};
        for (int stopAfter = 0; stopAfter < 4; ++stopAfter)
        {
            BankTransaction t = fixture();
            int calls = 0;
            juce::String error;
            try
            {
                commitBank (t, [&] (const juce::File& a, const juce::File& b)
                {
                    if (calls++ == stopAfter) throw Stopped();          // the process ends here: nothing after it runs
                    return renameOnly (a, b);
                }, error);
            }
            catch (const Stopped&) {}
            juce::StringArray did;
            const bool recovered = recoverBank (target, bankFile, did, error);
            const bool whole = stopAfter < 3 ? oldPair() : newPair();    // (the new folder in place: the swap is finished)
            expect (recovered && whole && nothingLeft (t) && lookalikesStay(),
                    "presets: a run stopped after rename " + juce::String (stopAfter) + " of the swap is " + (stopAfter < 3 ? "undone" : "finished")
                        + " by the next, from its record (" + did.joinIntoString (", ") + error + ")");
        }
        {
            // stopped after all four renames, before the old pair was deleted: finished
            BankTransaction t = fixture();
            t.committing = true;
            t.save();
            const bool moved = renameOnly (target, t.previous) && renameOnly (bankFile, t.previousBank)
                            && renameOnly (t.staging, target) && renameOnly (t.stagingBank, bankFile);
            juce::StringArray did;
            juce::String error;
            expect (moved && recoverBank (target, bankFile, did, error) && newPair() && nothingLeft (t) && lookalikesStay(),
                    "presets: a run stopped after the last rename of the swap is finished by the next (" + did.joinIntoString (", ") + error + ")");
        }
        {
            // stopped while building (the record written, the new pair half made): undone
            BankTransaction t = fixture();
            juce::StringArray did;
            juce::String error;
            expect (recoverBank (target, bankFile, did, error) && oldPair() && nothingLeft (t) && lookalikesStay(),
                    "presets: a run stopped while building is undone by the next (" + did.joinIntoString (", ") + ")");
            expect (recoverBank (target, bankFile, did, error) && error.isEmpty(), "presets: with no record, nothing is done");
        }
        {
            // a record naming a path this run would never have chosen is not acted on
            BankTransaction t = fixture();
            const juce::File own = root.getChildFile ("Presets.previous-personal");
            t.previous = own;
            t.save();
            juce::StringArray did;
            juce::String error;
            expect (! recoverBank (target, bankFile, did, error) && error.isNotEmpty() && own.getChildFile ("marker").existsAsFile() && t.staging.exists(),
                    "presets: a record that names a path not of this tool's making is left alone, and so is everything it names (" + error + ")");
        }
        root.deleteRecursively();
    }

    // ---- the list of sounds from before the plan keeps its length
    expect (prePlanCountProblem (kPrePlanSounds).isEmpty() && prePlanCountProblem (kPrePlanSounds + 1).contains ("made since")
                && prePlanCountProblem (kPrePlanSounds - 1).contains ("dropped or renamed"),
            "a list of " + juce::String (kPrePlanSounds) + " sounds from before the plan is as it should be; one more or one fewer is a problem");

    // ---- a sound that glides is heard sliding in its demo: 30 to 90 ms after the second note
    //      starts, a mono sine with a 0.2 s glide is between the two notes, and with none it is on
    //      the second (C4 to G4: 262 and 392 Hz)
    {
        const auto pitchAfterSecondNote = [] (float glide)
        {
            Host host;
            if (! host.load (juce::String ("Init"))) return 0.0;
            host.setParam (cno::pid::VoiceMode, 1.0f);
            host.setParam (cno::pid::GlideTime, glide);
            host.setParam (cno::pid::GlideLegato, 1.0f);
            std::vector<float> l, r;
            playDemo (host, "Lead", l, r, 0.0, true);
            const int from = (int) (0.48 * kRate), to = (int) (0.54 * kRate);
            if ((int) l.size() <= to) return 0.0;
            int crossings = 0;
            for (int i = from + 1; i < to; ++i)
                crossings += (l[(size_t) i - 1] < 0.0f) != (l[(size_t) i] < 0.0f) ? 1 : 0;
            return crossings / (2.0 * (to - from) / kRate);
        };
        const double sliding = pitchAfterSecondNote (0.2f), jumping = pitchAfterSecondNote (0.0f);
        expect (sliding > 262.0 * 1.04 && sliding < 392.0 / 1.04 && std::abs (jumping / 392.0 - 1.0) < 0.03,
                "a gliding sound's demo plays its notes overlapping, so the slide is heard (" + juce::String (sliding, 0) + " Hz sliding, "
                    + juce::String (jumping, 0) + " Hz with no glide)");
    }

    std::cout << checks << " checks, " << problems << " problem(s)" << std::endl;
    return problems == 0 ? 0 : 1;
}

} // namespace

static void setEnvironment (const char* name, const juce::String& value)
{
   #if JUCE_WINDOWS
    _putenv_s (name, value.toRawUTF8());
   #else
    ::setenv (name, value.toRawUTF8(), 1);
   #endif
}

// The commands that are tests. They save, rename and delete presets, samples and settings as they
// go, and `processor` deletes whole folders of them.
static bool isTestCommand (const juce::String& command)
{
    return juce::StringArray { "user", "edits", "ui", "processor", "assist-check", "assist-server" }.contains (command);
}

namespace
{
// (`assist-server --hold-lease` is that test's other program, run inside the test's own folder; it only holds a lease)
bool heldToTestFolderRule (const juce::StringArray& args)
{
    return isTestCommand (args[0]) && ! (args[0] == "assist-server" && args.contains ("--hold-lease"));
}
}

// The commands that make sounds for someone to keep: `ask` and `chat` write every sound as a
// preset and an audio file in the user folder's AI Sessions (unless given --out), and chat's
// /save files one in the user's own presets under AI. A scratch folder is deleted when the tool
// ends, and those sounds with it, so they work in the real user folder (or the one
// CNOIDAL_USER_DIR names). They ask the model, so they find its real server too (asksModel).
static bool keepsWhatItMakes (const juce::String& command)
{
    return juce::StringArray { "ask", "chat" }.contains (command);
}

// Every command works in a scratch user folder of its own, so that no test and no picture reads or
// writes the real ~/Music/Cnoidal and its settings; only ask and chat (keepsWhatItMakes) use the
// real one. CNOIDAL_USER_DIR names another folder (the tests that write are given one);
// --real-user-folder asks for the real one.
//
// A test never works in a folder that holds anything: not the real one, and not one that
// CNOIDAL_USER_DIR names, which may be the library of someone who keeps it on another disk and
// exports the variable in their shell. And a CNOIDAL_USER_DIR that is not a full path is refused
// by every command: the plug-in's own code ignores it and uses the real folder.
//
// Nor does any command find the model's server, unless it is one of those that ask it: the ASK
// page in a picture would otherwise look at the real server's record, and could stop a server it
// took for one nobody uses. They get a record folder of their own, and a port nothing listens on,
// unless CNOIDAL_AI_RUN_DIR and CNOIDAL_AI_PORT say otherwise. The tests get their own whatever
// those say.
static juce::File scratchUserFolder (juce::StringArray& args)
{
    const bool real = args.contains ("--real-user-folder");
    args.removeString ("--real-user-folder");
    const bool test = heldToTestFolderRule (args);
    const juce::String given = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (given.isNotEmpty() && ! juce::File::isAbsolutePath (given))
    {
        std::cout << "CNOIDAL_USER_DIR is \"" << given << "\", which is not a full path: Cnoidal would use the real folder instead. "
                  << "Give the whole path of a folder, or unset it." << std::endl;
        std::exit (2);
    }
    if (test && real)
    {
        std::cout << args[0] << " is a test: it saves and deletes presets, samples and settings, so it never runs in the real user folder." << std::endl;
        std::exit (2);
    }
    if (test && given.isNotEmpty())
    {
        const juce::File named (given);
        if (named.existsAsFile() || (named.isDirectory() && named.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0))
        {
            std::cout << "CNOIDAL_USER_DIR names " << given << ", which is not empty. " << args[0] << " is a test: it saves and deletes "
                      << "presets, samples and settings in that folder. Unset CNOIDAL_USER_DIR, or set it to an empty folder." << std::endl;
            std::exit (2);
        }
    }

    const juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("CnoidalTool-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    const auto unset = [] (const char* name) { return juce::SystemStats::getEnvironmentVariable (name, {}).isEmpty(); };
    const bool userFolder = ! real && given.isEmpty() && ! keepsWhatItMakes (args[0]);
    const bool runFolder = ! real && ! asksModel (args) && (test || unset ("CNOIDAL_AI_RUN_DIR"));
    if (! userFolder && ! runFolder)
        return {};
    if (! folder.createDirectory())
    {
        // (going on would read, and for some commands write, the real folder and its settings)
        std::cout << "CnoidalTool could not make its scratch folder " << folder.getFullPathName()
                  << ". Free some space there, set CNOIDAL_USER_DIR to an empty folder, or add --real-user-folder." << std::endl;
        std::exit (2);
    }

    if (userFolder)
        setEnvironment ("CNOIDAL_USER_DIR", folder.getFullPathName());
    if (runFolder)
    {
        setEnvironment ("CNOIDAL_AI_RUN_DIR", folder.getChildFile ("Run").getFullPathName());
        givenScratchRunFolder = true;
        if (test || unset ("CNOIDAL_AI_PORT"))
        {
            juce::StreamingSocket probe;                            // a port that was free a moment ago
            if (probe.createListener (0, "127.0.0.1"))
                setEnvironment ("CNOIDAL_AI_PORT", juce::String (probe.getBoundPort()));
        }
    }
    return folder;
}

static int run (const juce::StringArray& args)
{
    const juce::String command = args[0];
    if (command == "snapshot") return snapshot (args);
    if (command == "menu")     return menuSample (args);
    if (command == "render")   return render (args);
    if (command == "presets")  return writePresets (args);
    if (command == "bank")     return bankMatchesFiles (args);
    if (command == "check")    return check (args);
    if (command == "state")    return stateRoundTrip (args);
    if (command == "user")     return userPresets (args);
    if (command == "edits")    return edits (args);
    if (command == "ui")       return interfaceChecks (args);
    if (command == "processor") return cnoidal::processorTests (args);
    if (command == "sample")   return sampleInfo (args);
    if (command == "repeat")   return repeatable (args);
    if (command == "survey")   return survey (args);
    if (command == "fingerprint") return fingerprint (args);
    if (command == "fx-audition") return fxAudition (args);
    if (command == "fx-cpu")      return fxCpu (args);
    if (command == "icon")     return appIcon (args);
    if (command == "ask")          return ask (args);
    if (command == "chat")         return chat (args);
    if (command == "ask-batch")    return askBatch (args);
    if (command == "ask-score")    return askScore (args);
    if (command == "shortlist")    return shortlistFor (args);
    if (command == "clap-live")    return clapLive (args);
    if (command == "vocab")        return vocab (args);
    if (command == "coverage")     return coverage (args);
    if (command == "similar")      return similar (args);
    if (command == "novelty")      return novelty (args);
    if (command == "pre-plan")     return prePlan (args);
    if (command == "material")     return material (args);
    if (command == "quality")      return qualityReport (args);
    if (command == "quality-check") return qualityChecks (args);
    if (command == "audition-page") return auditionPage (args);
    if (command == "assist-check") return assistCheck (args);
    if (command == "ask-bench")    return askBench (args);
    if (command == "assist-show")  return assistShow (args);
    if (command == "assist-live")  return assistLive (args);
    if (command == "assist-server") return assistServerTests (args);
    if (command == "tool-check")   return toolChecks (args);

    std::cout << "usage: CnoidalTool snapshot|render|presets|bank|check|state|user|edits|ui|processor|repeat|fingerprint|survey|similar|novelty|pre-plan|material|quality|quality-check|icon|ask|chat|ask-batch|ask-score|ask-bench|assist-check|assist-server|assist-show|assist-live|tool-check ..." << std::endl;
    return 2;
}

// A failed JUCE check (jassert) writes "JUCE Assertion failure in <file>:<line>" and the program
// goes on. Every command here used to end with status 0 all the same, and ctest shows nothing of
// a test that passes: four words of the name rules failed a check each in three tests, and
// nothing turned red. So the lines are counted, and one is enough for main() to end with status 1.
// Each still goes to the error output, where scripts/sanitize.sh counts it too (on Windows it
// used to go to the debugger alone).
//
// One check is left out, on Linux alone. The window that is not there (NoWindow) has no X window
// behind it, and each time a scripted mouse move changes the pointer over the editor, JUCE first
// checks that the window it shows the pointer in is a real one (XWindowSystem::showCursor, at
// this line in JUCE 8.0.18). Nothing is wrong with the editor, and letXComplaintsGo() lets X's
// answer go, so the check is noted once and not counted. If a JUCE update moves the line, `ui`
// fails on Linux again with these lines, and the number here must follow it.
struct FailedJuceChecks final : juce::Logger
{
    void logMessage (const juce::String& message) override
    {
        if (message.startsWith ("JUCE Assertion failure"))
        {
           #if JUCE_LINUX
            if (message.trimEnd().endsWith ("juce_XWindowSystem_linux.cpp:2484"))
            {
                if (! pointerNoted.exchange (true))
                    std::cerr << "(JUCE checks that the mouse pointer goes to a real X window, which the window that is not there"
                                 " has none of: not counted, and not written again)" << std::endl;
                return;
            }
           #endif
            ++count;
        }
        std::cerr << message << std::endl;
    }
    std::atomic<int> count { 0 };
    std::atomic<bool> pointerNoted { false };
};

int main (int argc, char* argv[])
{
    FailedJuceChecks failedChecks;                                // (first: a check can fail before the command starts)
    juce::Logger::setCurrentLogger (&failedChecks);

    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add (juce::String::fromUTF8 (argv[i]));

    const juce::File scratch = scratchUserFolder (args);          // before anything looks for the user folder
    int result = 2;
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        letXComplaintsGo();
        result = run (args);
    }
    if (scratch != juce::File())
        scratch.deleteRecursively();

    juce::Logger::setCurrentLogger (nullptr);
    if (const int failed = failedChecks.count.load(); failed > 0)
    {
        // (worded so that this line is not itself counted as one more by scripts/sanitize.sh)
        std::cout << "FAIL " << failed << (failed == 1 ? " check of JUCE's own failed" : " checks of JUCE's own failed")
                  << " in this run (each is a line above that says in which file and line), so it ends with status 1" << std::endl;
        if (result == 0)
            result = 1;
    }
    return result;
}
