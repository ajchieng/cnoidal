// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the language model as a program of its own.
//
// Text to sound talks to a llama.cpp server on this computer. The server is not part of the
// plug-in and never runs inside the host: it is a separate program that holds the model (many
// gigabytes), listens on this computer only, and is shared by every Cnoidal window, the
// standalone application and scripts/ai-server.sh. This class finds it, starts it, stops it and
// says what state it is in. It uses the same options and the same process file as the script, so
// the two agree about which server is "the" server.
//
// The process file says which process the server is: its number and the moment it began. A number
// alone is not enough, because the system hands numbers out again: after a crash the number on
// file can belong to any other program. A process that does not also have the recorded start time
// is not the server. It is never signalled, and the server counts as stopped.
//
// The file also says which port the server listens on (the usual one, or another if something
// else holds that), and beside it is a key the server was started with and asks for. What answers
// on that port is taken for the server only if it accepts the key and has the model that was
// started. Anything else answering on the usual port was not started by Cnoidal or its script; it
// is shown as such, and used only when the player says so (see trustStranger).
//
// Every Cnoidal that uses the model holds a shared lock on a file beside the process file for as
// long as it might ask (see holdLease); the system lets go of it even when a program crashes. So
// STOP can tell when someone else is using the model too, the last one to close stops a server
// that START began, and a server left asleep with nobody using it can be stopped.
#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace cnoidal::assist
{

class ModelServer
{
public:
    struct Config
    {
        // chat: the language model that writes sounds. search: CLAP's text half (SoundSearch.h),
        // which says how near each factory sound is in sound to a request, for ASK's choices.
        enum class Kind { chat, search };
        Kind kind = Kind::chat;

        juce::File program;             // llama-server
        juce::File model;               // the .gguf file
        juce::File pidFile, logFile;    // in a folder only this user can read
        int port = 8090;                // tried first; START takes another if something holds it
        int context = 24576;            // how many tokens the model can hold at once
        int idleSeconds = 900;          // the model is unloaded after this long without a request; 0: never

        // CNOIDAL_AI_PORT, CNOIDAL_AI_IDLE_SECONDS and CNOIDAL_AI_RUN_DIR where they are set (and in
        // a development build CNOIDAL_AI_SERVER, CNOIDAL_AI_MODEL and CNOIDAL_AI_CONTEXT too),
        // otherwise Homebrew's llama-server, the model file scripts/ai-server.sh expects and the
        // folder it uses.
        static Config fromEnvironment();

        // CLAP's server, beside the chat model's: the same program and folder, its own files
        // (cnoidal-clap-server.pid and the rest) and port (8092, or CNOIDAL_CLAP_PORT), and the
        // model file clap-htsat-unfused-text-f16.gguf beside the chat model's (in a development
        // build CNOIDAL_CLAP_MODEL). START starts it only if that file is there.
        static Config searchFromEnvironment();

        juce::File keyFile() const                  { return pidFile.withFileExtension ("key"); }
        juce::File leaseFile() const                { return pidFile.withFileExtension ("users"); }
        juce::File startLockFile() const            { return pidFile.withFileExtension ("start"); }     // held while a START (here or the script's) begins a server
        juce::File readsFolder() const              { return pidFile.getParentDirectory().getChildFile ("Reads"); }  // the model's saved reads (ModelClient::saveRead)
        juce::StringArray command() const;          // the program and its options, as START runs them (on `port`)
    };

    enum class State
    {
        notInstalled,       // there is no llama-server on this computer
        noModel,            // there is no model file
        stopped,
        loading,            // started, and not answering yet
        ready,
        asleep,             // running with the model unloaded; the next request loads it again
        failed,             // it was started here and ended by itself; `detail` has the reason
        stranger            // something answers that was not started by Cnoidal or its script
    };

    struct Status
    {
        State state = State::stopped;
        juce::String detail;
        int pid = 0;                    // of the server, when the process file names it and it is that process still
        bool canStop = false;
        int idleSeconds = -1;           // how long it waits without a request before it unloads the model; 0: it never
                                        // does; -1: not known (it was not started from Cnoidal)
        int port = 0;                   // where requests go
        bool trusted = false;           // a stranger the player chose to use

        bool answers() const noexcept   { return state == State::ready || state == State::asleep; }
        bool operator== (const Status& o) const noexcept { return state == o.state && detail == o.detail && pid == o.pid && canStop == o.canStop
                                                                   && idleSeconds == o.idleSeconds && port == o.port && trusted == o.trusted; }
        bool operator!= (const Status& o) const noexcept { return ! (*this == o); }
    };

    explicit ModelServer (Config config = Config::fromEnvironment());
    ~ModelServer();

    const Config& config() const noexcept           { return settings; }
    juce::String programPath() const                { return settings.program.getFullPathName(); }
    juce::String modelName() const                  { return settings.model.getFileNameWithoutExtension(); }
    double modelGigabytes() const                   { return (double) settings.model.getSize() / 1.0e9; }

    // Whether this build can start a program at all (not on Windows yet).
    static bool canStart() noexcept;

    // The build of llama.cpp that START was tested with (llama.cpp 1.2.0). An older one may not
    // know the options START gives it, so START refuses it.
    static constexpr int kTestedLlamaBuild = 13368;

    // What the process file says about a running process: its number, when it began and, for a
    // server that START began, how long it waits before it unloads the model. Empty if there is
    // no such process, or it has ended and is only waiting to be collected.
    // `port`, when not 0, is where it listens.
    static juce::String recordFor (int pid, int idleSeconds, int port = 0, const juce::String& begun = {});

    // A server that answers on the usual port and was not started by Cnoidal or its script is
    // used once this is set, until it stops answering or says it holds another model than it did
    // when it was first looked at.
    void trustStranger (bool trust)                 { trusting = trust; trustedModel.clear(); trustedSeen = false; }

    // Asked during every wait that check(), start() and stop() make: once it says true, they give
    // up and return (as when the window that uses them is closing). From the thread that calls them.
    void giveUpWhen (std::function<bool()> predicate) { shouldGiveUp = std::move (predicate); }

    // The key that requests to the server must carry, as of the last check(); empty for none.
    juce::String key() const                        { return currentKey; }

    // Uses of the model. holdLease() says this object may ask the model from now on; leave()
    // says it is done, and stops a server that START began if nobody else holds a lease.
    // othersUsing(): whether anyone but this object holds one. From any thread.
    void holdLease();
    void leave();
    bool othersUsing();
    bool holdsLease() const;

    // A server that START began, asleep, that nobody holds a lease on (whoever used it has
    // closed or crashed): it is stopped. True if it was. For a check made while nobody here is
    // using the model.
    bool retireIfOrphaned (const Status& status);

    // These ask the server or the system and can take a moment: not for the message thread.
    Status check();
    juce::String start();           // an error message, or empty once it is on its way (see check())
    juce::String stop();            // an error message, or empty once it has gone

private:
    struct Record
    {
        juce::String text;              // the file as it was read; empty if there is none
        int pid = 0;
        juce::int64 started = 0;        // seconds since 1970
        int idleSeconds = -1;
        int port = 0;
        juce::String begun;             // "cnoidal" for START, "script" for scripts/ai-server.sh
        juce::int64 ticks = 0;          // Linux: when it began, in clock ticks since the system came up (0: not written)
    };

    Record readRecord() const;
    bool isStill (const Record&) const;         // whether the process the record names is running, and is that process
    int livePid (Record& record) const;         // reads the record: its process number if isStill, else 0
    void removeRecord (const Record&) const;    // ... unless somebody has written a new one since it was read
    juce::String logTail() const;                                       // the last line of the log that says anything
    bool givingUp() const                       { return shouldGiveUp != nullptr && shouldGiveUp(); }
    juce::String readKey() const;
    juce::String programProblem (juce::File* checked = nullptr) const;  // why the program may not be run; empty if it may,
                                                                        // and `checked` is then the file to run
    int programBuild (const juce::File& program) const;                 // the llama.cpp build it says it is; 0 if it does not say
    bool sameModel (const juce::String& path) const;

    bool anyoneElse();                          // (with leaseLock held)

    Config settings;
    bool trusting = false;
    bool trustedSeen = false;                   // whether the trusted server has been asked which model it holds
    juce::String trustedModel;                  // what it said then (empty: it did not say)
    juce::String currentKey;
    std::function<bool()> shouldGiveUp;

    mutable juce::CriticalSection leaseLock;
    int leaseHandle = -1;                       // the lock file, open and locked shared while this object uses the model
    bool startedHere = false;       // by this object, and not seen answering since
    juce::String failure;           // why the server it started ended, until the next start or stop
};

} // namespace cnoidal::assist
