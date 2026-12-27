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
#pragma once

#include <juce_core/juce_core.h>

namespace cnoidal::assist
{

class ModelServer
{
public:
    struct Config
    {
        juce::File program;             // llama-server
        juce::File model;               // the .gguf file
        juce::File pidFile, logFile;    // in a folder only this user can read
        int port = 8090;
        int context = 24576;            // how many tokens the model can hold at once
        int idleSeconds = 900;          // the model is unloaded after this long without a request; 0: never

        // CNOIDAL_AI_SERVER, CNOIDAL_AI_MODEL, CNOIDAL_AI_PORT, CNOIDAL_AI_CONTEXT,
        // CNOIDAL_AI_IDLE_SECONDS and CNOIDAL_AI_RUN_DIR where they are set, otherwise Homebrew's
        // llama-server, the model file scripts/ai-server.sh expects and the folder it uses.
        static Config fromEnvironment();

        juce::String url() const                    { return "http://127.0.0.1:" + juce::String (port); }
        juce::StringArray command() const;          // the program and its options, as START runs them
    };

    enum class State
    {
        notInstalled,       // there is no llama-server on this computer
        noModel,            // there is no model file
        stopped,
        loading,            // started, and not answering yet
        ready,
        asleep,             // running with the model unloaded; the next request loads it again
        failed              // it was started here and ended by itself; `detail` has the reason
    };

    struct Status
    {
        State state = State::stopped;
        juce::String detail;
        int pid = 0;                    // of the server, when the process file names it and it is that process still
        bool canStop = false;
        int idleSeconds = -1;           // how long it waits without a request before it unloads the model; 0: it never
                                        // does; -1: not known (it was not started from Cnoidal)

        bool answers() const noexcept   { return state == State::ready || state == State::asleep; }
        bool operator== (const Status& o) const noexcept { return state == o.state && detail == o.detail && pid == o.pid && canStop == o.canStop && idleSeconds == o.idleSeconds; }
        bool operator!= (const Status& o) const noexcept { return ! (*this == o); }
    };

    explicit ModelServer (Config config = Config::fromEnvironment());

    const Config& config() const noexcept           { return settings; }
    juce::String modelName() const                  { return settings.model.getFileNameWithoutExtension(); }
    double modelGigabytes() const                   { return (double) settings.model.getSize() / 1.0e9; }

    // Whether this build can start a program at all (not on Windows yet).
    static bool canStart() noexcept;

    // What the process file says about a running process: its number, when it began and, for a
    // server that START began, how long it waits before it unloads the model. Empty if there is
    // no such process, or it has ended and is only waiting to be collected.
    static juce::String recordFor (int pid, int idleSeconds);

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
    };

    Record readRecord() const;
    bool isStill (const Record&) const;         // whether the process the record names is running, and is that process
    int livePid (Record& record) const;         // reads the record: its process number if isStill, else 0
    void removeRecord (const Record&) const;    // ... unless somebody has written a new one since it was read
    juce::String logTail() const;

    Config settings;
    bool startedHere = false;       // by this object, and not seen answering since
    juce::String failure;           // why the server it started ended, until the next start or stop
};

} // namespace cnoidal::assist
