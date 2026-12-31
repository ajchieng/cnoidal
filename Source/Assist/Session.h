// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - one text-to-sound conversation, kept by one instance of the synth.
//
// A request takes the better part of a minute, so none of it happens on the message thread or
// anywhere near the audio thread: a session has a thread of its own, on which it talks to the
// model, plays each candidate on an engine of its own and measures it. The synth that is being
// played is touched once, at the end, when the finished sound is handed over on the message
// thread. The window only looks at a copy of what there is to show, so it can be closed and
// opened again while a request runs.
#pragma once

#include "Audition.h"
#include "ModelServer.h"
#include "SoundDesigner.h"

#include "Plugin/PresetManager.h"

#include <juce_events/juce_events.h>

#include <deque>
#include <optional>

namespace cnoidal::assist
{

class Session final : private juce::Thread, private juce::AsyncUpdater
{
public:
    enum class Mode
    {
        newSound,           // the model picks a factory sound to begin from
        changeSound         // the request changes the sound that is in the synth
    };

    // A line of the conversation.
    struct Entry
    {
        enum class Kind { request, reply, error, note };

        Kind kind = Kind::note;
        juce::String text;              // request: what was typed. reply: the model's own words on what it did. Otherwise the message
        juce::String startedFrom;       // reply to a new sound: the factory sound it began as
        juce::String soundName;         // reply
        int changes = 0, repairs = 0;   // reply
        double seconds = 0.0;           // reply
        juce::StringArray problems;     // reply: what is still wrong with the sound after the repairs
        juce::StringArray missed;       // reply: where the sound still misses what the model aimed for
    };

    // Everything there is to show, as it was at one moment.
    struct View
    {
        std::vector<Entry> log;
        std::vector<Change> changes;    // what the last reply changed
        Heard heard;                    // what the last reply's sound measured as
        juce::String heardName;         // and that sound's name

        bool held = false;              // the last reply's sound has not been loaded: the synth's own sound changed while it
        juce::String heldName;          // was being made, and the player has yet to say which of the two stays

        bool busy = false;              // a request is waiting or being worked on
        juce::String stage;             // "prepare", "wait", "reference", "wake", "listen", "start", "write" or "repair"
        double busySince = 0.0;         // juce::Time::getMillisecondCounterHiRes() when the request was taken
        juce::String playing;           // the starting sound of the new sound under way, in the synth while its changes are written

        ModelServer::Status model;
        bool modelKnown = false;        // false until the model has been looked at once
        bool modelBusy = false;         // it is being started or stopped right now
        bool stopNeedsConfirm = false;  // STOP was pressed while another Cnoidal is using the model
        bool modelStopping = false;     // STOP has been pressed and is being carried out
        bool modelReading = false;      // it has just been started and is reading Cnoidal's reference
        double modelSince = 0.0;        // when it entered this state
        juce::String modelName;
        juce::String modelProgram;      // what START runs
        double modelGigabytes = 0.0;
    };

    explicit Session (const PresetManager& presets);
    ~Session() override;

    // ---- message thread ----
    // `inTheSynth` is the sound loaded now. False if a request is already under way.
    bool ask (const juce::String& request, Mode mode, const Sound& inTheSynth);
    void cancel();

    // A finished sound replaces the one in the synth only if that one is still as it was when the
    // request was sent. If it has changed since (edited by hand, another preset, a project's state
    // coming back), the new sound is held, view().held says so, and one of these decides:
    void loadHeld();                        // it goes into the synth after all (onSound)
    void keepMine();                        // it is dropped; the synth stays as it is

    void startModel();
    // When another Cnoidal is using the model too, STOP first says so (view().stopNeedsConfirm);
    // `forEveryone` stops it anyway.
    void stopModel (bool forEveryone = false);
    void useStranger();                     // send requests to a server that Cnoidal did not start (USE IT)
    void watchModel (bool watching);        // keep the model's state current (while a window shows it)

    int version() const noexcept            { return changes.load (std::memory_order_relaxed); }   // goes up whenever view() would differ
    View view() const;

    // Called on the message thread with each sound to load. `stepName` names the step for undo.
    // A new sound's starting sound comes first, as soon as it is chosen, so that it can be played
    // while the changes are written; the finished sound then comes with `sameStep` true, to
    // replace it within the same undo step (one undo goes back to the sound from before).
    std::function<void (const Sound& sound, const juce::String& stepName, bool sameStep)> onSound;

    // Called on the message thread: a number that is different whenever the sound in the synth
    // has been changed by anything. Without it every finished sound is loaded at once.
    std::function<juce::int64()> soundRevision;

    // ---- for the tests ----
    // Replies come from `client` and no server is looked for; `config` says where a server would be.
    void useForTests (std::unique_ptr<ModelClient> client, const ModelServer::Config& config);
    // Shows the model in this state from now on, whatever is really there (for pictures of the page).
    void pinModelForTests (const ModelServer::Status& status, bool reading = false, double gigabytes = 0.0);
    bool isIdle() const;                    // nothing waiting, nothing being worked on, nothing left to hand over

private:
    struct Job
    {
        enum class Kind { none, ask, start, stop, warm };
        Kind kind = Kind::none;
        juce::String request;
        Mode mode = Mode::newSound;
        Sound sound;
        juce::StringArray earlier;
        juce::Array<PresetInfo> factory;
        juce::int64 revision = 0;           // of the sound in the synth when the request was sent
    };

    // A sound this session handed over, and the requests that led to it.
    // (A fingerprint of the sound, not its text: that can run to megabytes with imported wavetables.)
    struct Delivered { juce::int64 fingerprint; juce::String name; juce::StringArray requests; };

    void run() override;
    void handleAsyncUpdate() override;

    void wake();                            // start the thread if needed, and have it look at the queue
    void perform (Job& job);
    void performAsk (Job& job);
    bool prepareTools (const juce::Array<PresetInfo>& factory);
    bool waitForModel();                    // false: no model to talk to (an entry says why), or cancelled
    bool readReference (bool afterSleep);
    ModelReply readOrRestore();             // the model's read of the reference, from its saved file if it can be
    juce::String savedReadName() const;     // that file's name: it changes with the reference, the model and the program
    void forgetOtherReads (const juce::String& keep) const;
    void lookAtModel();
    void setStage (const juce::String& stage);
    void add (Entry entry);
    void finish();
    void touched() noexcept                 { changes.fetch_add (1, std::memory_order_relaxed); }

    const PresetManager& presets;

    // ---- the worker's own ----
    std::unique_ptr<ModelClient> client;
    std::unique_ptr<ModelServer> server;
    std::unique_ptr<EnginePlayer> player;
    std::unique_ptr<SoundDesigner> designer;
    bool testing = false;                   // replies are scripted: there is no server to wait for
    int readFor = -1;                       // the server process the reference was last read by; -1: not read
    double nextLook = 0.0;

    // ---- shared, under `lock` ----
    mutable juce::CriticalSection lock;
    std::deque<Job> jobs;
    View shown;
    std::deque<Delivered> delivered;
    std::optional<Sound> finished;          // waiting to be handed over on the message thread
    juce::String finishedName;
    juce::int64 finishedRevision = 0;
    juce::int64 finishedJob = 0;            // which request it answers (requestsTaken)
    std::optional<Sound> early;             // a new sound's starting sound, waiting to be loaded on the message thread
    juce::String earlyName;
    juce::int64 earlyRevision = 0, earlyJob = 0;
    juce::int64 earlyLoadedJob = 0;         // the request whose starting sound went into the synth
    juce::int64 earlyLoadedRevision = 0;    // the synth's revision just after it did (message thread only)
    juce::int64 requestsTaken = 0;          // numbers the requests (the worker's)
    std::optional<Sound> held;              // handed over, and not loaded: see loadHeld()
    juce::String heldStep;
    bool working = false;                   // a job is being performed

    std::atomic<int> changes { 0 };
    std::atomic<bool> cancelled { false }, watching { false }, pinned { false };
    std::atomic<bool> stopAsked { false };  // STOP was pressed: give up waiting for the model to load
    std::atomic<bool> trustAsked { false }; // USE IT was pressed
};

} // namespace cnoidal::assist
