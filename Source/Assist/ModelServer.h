// Cnoidal - the language model as a program of its own.
//
// Text to sound talks to a llama.cpp server on this computer. The server is not part of the
// plug-in and never runs inside the host: it is a separate program that holds the model (many
// gigabytes), listens on this computer only, and is shared by every Cnoidal window, the
// standalone application and scripts/ai-server.sh. This class finds it, starts it, stops it and
// says what state it is in. It uses the same options and the same pid file as the script, so the
// two agree about which server is "the" server.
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
        juce::File pidFile, logFile;
        int port = 8090;
        int context = 24576;            // how many tokens the model can hold at once
        int idleSeconds = 900;          // the model is unloaded after this long without a request; 0: never

        // CNOIDAL_AI_SERVER, CNOIDAL_AI_MODEL, CNOIDAL_AI_PORT, CNOIDAL_AI_CONTEXT and
        // CNOIDAL_AI_IDLE_SECONDS where they are set, otherwise Homebrew's llama-server and the
        // model file scripts/ai-server.sh expects.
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
        int pid = 0;                    // of the server, when it was started with the pid file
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

    // These ask the server or the system and can take a moment: not for the message thread.
    Status check();
    juce::String start();           // an error message, or empty once it is on its way (see check())
    juce::String stop();            // an error message, or empty once it has gone

private:
    int livePid() const;            // the process named by the pid file, if it is alive; else 0
    juce::File idleFile() const;    // beside the pid file: "<pid> <idle seconds>" for a server that START began
    juce::String logTail() const;

    Config settings;
    bool startedHere = false;       // by this object, and not seen answering since
    juce::String failure;           // why the server it started ended, until the next start or stop
};

} // namespace cnoidal::assist
