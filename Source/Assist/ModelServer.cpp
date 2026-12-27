#include "ModelServer.h"
#include "Plugin/SafeJson.h"

#if JUCE_MAC || JUCE_LINUX || JUCE_BSD
 #include <signal.h>
 #include <sys/wait.h>
 #define CNOIDAL_CAN_START_PROGRAMS 1
#else
 #define CNOIDAL_CAN_START_PROGRAMS 0
#endif

#if JUCE_MAC
 #include <crt_externs.h>
 #include <fcntl.h>
 #include <spawn.h>
#endif

namespace cnoidal::assist
{

namespace
{
    juce::String environment (const char* name)
    {
        return juce::SystemStats::getEnvironmentVariable (name, {}).trim();
    }

    // The status code of a GET, or 0 when nothing answers. `body` gets what came back.
    int get (const juce::String& url, juce::String* body = nullptr, int timeoutMs = 1500)
    {
        int status = 0;
        const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                 .withConnectionTimeoutMs (timeoutMs)
                                 .withStatusCode (&status);
        if (auto stream = juce::URL (url).createInputStream (options))
        {
            const juce::String text = stream->readEntireStreamAsString();
            if (body != nullptr)
                *body = text;
        }
        return status;
    }
}

// =============================================================================================
ModelServer::Config ModelServer::Config::fromEnvironment()
{
    Config c;

    if (const juce::String program = environment ("CNOIDAL_AI_SERVER"); program.isNotEmpty())
        c.program = juce::File::createFileWithoutCheckingPath (program);
    else
        for (const char* place : { "/opt/homebrew/bin/llama-server", "/usr/local/bin/llama-server", "/usr/bin/llama-server" })
        {
            c.program = juce::File (place);
            if (c.program.existsAsFile())
                break;
        }

    if (const juce::String model = environment ("CNOIDAL_AI_MODEL"); model.isNotEmpty())
        c.model = juce::File::createFileWithoutCheckingPath (model);
    else
        c.model = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                     #if JUCE_MAC
                      .getChildFile ("Application Support")
                     #endif
                      .getChildFile ("Cnoidal").getChildFile ("Models").getChildFile ("Qwen3.6-27B-Q4_K_M.gguf");

    if (const int port = environment ("CNOIDAL_AI_PORT").getIntValue(); port > 0)
        c.port = port;
    if (const int context = environment ("CNOIDAL_AI_CONTEXT").getIntValue(); context > 0)
        c.context = context;
    if (const juce::String idle = environment ("CNOIDAL_AI_IDLE_SECONDS"); idle.isNotEmpty())
        c.idleSeconds = juce::jmax (0, idle.getIntValue());

    // where scripts/ai-server.sh keeps them: ${TMPDIR:-/tmp}
    const juce::String temp = environment ("TMPDIR");
    const juce::File folder = temp.isNotEmpty() && juce::File::isAbsolutePath (temp) ? juce::File (temp) : juce::File ("/tmp");
    c.pidFile = folder.getChildFile ("cnoidal-ai-server.pid");
    c.logFile = folder.getChildFile ("cnoidal-ai-server.log");
    return c;
}

// One request at a time, thinking switched off (the reply's own "plan" is where the model
// reasons), and the sampling the model's makers suggest for answers without thinking: the same
// as scripts/ai-server.sh. Unlike the script, the model is let go of when nobody has asked for a
// while, because nobody may remember to press STOP.
juce::StringArray ModelServer::Config::command() const
{
    juce::StringArray c { program.getFullPathName(), "-m", model.getFullPathName(), "--host", "127.0.0.1", "--port", juce::String (port),
                          "-c", juce::String (context), "-np", "1", "--reasoning", "off", "--top-k", "20", "--top-p", "0.8" };
    if (idleSeconds > 0)
    {
        c.add ("--sleep-idle-seconds");
        c.add (juce::String (idleSeconds));
    }
    return c;
}

// =============================================================================================
ModelServer::ModelServer (Config config) : settings (std::move (config))
{
}

bool ModelServer::canStart() noexcept
{
    return CNOIDAL_CAN_START_PROGRAMS != 0;
}

int ModelServer::livePid() const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    if (! settings.pidFile.existsAsFile())
        return 0;
    const int pid = settings.pidFile.loadFileAsString().trim().getIntValue();
    if (pid <= 1)
        return 0;

    // A server started from this process stays in the process table after it has ended until it
    // is collected; collecting it here is what makes it count as gone.
    int result = 0;
    if (::waitpid ((pid_t) pid, &result, WNOHANG) == (pid_t) pid)
        return 0;
    return ::kill ((pid_t) pid, 0) == 0 ? pid : 0;
   #else
    return 0;
   #endif
}

juce::File ModelServer::idleFile() const
{
    return settings.pidFile.withFileExtension ("idle");
}

juce::String ModelServer::logTail() const
{
    juce::StringArray lines;
    lines.addLines (settings.logFile.loadFileAsString().getLastCharacters (4000));
    for (int i = lines.size(); --i >= 0;)
        if (const juce::String line = lines[i].trim(); line.isNotEmpty())
            return line.substring (0, 240);
    return {};
}

ModelServer::Status ModelServer::check()
{
    Status s;
    s.pid = livePid();
    s.canStop = s.pid > 0;
    if (s.pid > 0)
    {
        // what START wrote down about the server it began, if this is still that server
        const auto noted = juce::StringArray::fromTokens (idleFile().loadFileAsString(), " \n", {});
        if (noted.size() >= 2 && noted[0].getIntValue() == s.pid)
            s.idleSeconds = juce::jmax (0, noted[1].getIntValue());
    }

    if (get (settings.url() + "/health") == 200)
    {
        // The model is unloaded after a while without requests. Asking for /props does not wake it.
        juce::String props;
        juce::var parsed;
        const bool asleep = get (settings.url() + "/props", &props) == 200 && parseJson (props, parsed, kMaxReplyBytes).wasOk()
                         && (bool) parsed.getProperty ("is_sleeping", false);
        s.state = asleep ? State::asleep : State::ready;
        startedHere = false;
        failure.clear();
        return s;
    }

    if (s.pid > 0)
    {
        s.state = State::loading;
        return s;
    }

    // Nothing is running. A pid file left behind belongs to a server that has ended.
    if (settings.pidFile.existsAsFile())
    {
        if (startedHere)
        {
            failure = logTail();
            if (failure.isEmpty())
                failure = "It ended without saying why.";
        }
        settings.pidFile.deleteFile();
    }
    startedHere = false;

    if (failure.isNotEmpty())
    {
        s.state = State::failed;
        s.detail = failure;
    }
    else if (! settings.program.existsAsFile())
    {
        s.state = State::notInstalled;
        s.detail = settings.program.getFullPathName();
    }
    else if (! settings.model.existsAsFile())
    {
        s.state = State::noModel;
        s.detail = settings.model.getFullPathName();
    }
    return s;
}

juce::String ModelServer::start()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    failure.clear();
    if (get (settings.url() + "/health") != 0 || livePid() > 0)
        return {};                                              // already there, or on its way
    if (! settings.program.existsAsFile())
        return "llama-server was not found at " + settings.program.getFullPathName();
    if (! settings.model.existsAsFile())
        return "There is no model file at " + settings.model.getFullPathName();

    const juce::String refused = "This program is not allowed to start the model here. Start it in Terminal instead: scripts/ai-server.sh start";
    const juce::StringArray command = settings.command();
    settings.pidFile.deleteFile();

   #if JUCE_MAC
    // The server has to outlive this window and this host, and must not take any of the host's
    // open files or connections with it: it gets a session of its own and only the three
    // standard streams (nothing in, everything out to the log).
    std::vector<char*> arguments;
    for (const auto& word : command)
        arguments.push_back (const_cast<char*> (word.toRawUTF8()));
    arguments.push_back (nullptr);

    posix_spawnattr_t attributes;
    posix_spawn_file_actions_t files;
    posix_spawnattr_init (&attributes);
    posix_spawn_file_actions_init (&files);
    posix_spawnattr_setflags (&attributes, (short) (POSIX_SPAWN_CLOEXEC_DEFAULT | POSIX_SPAWN_SETSID));
    posix_spawn_file_actions_addopen (&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen (&files, 1, settings.logFile.getFullPathName().toRawUTF8(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_adddup2 (&files, 1, 2);

    pid_t pid = 0;
    const int error = ::posix_spawn (&pid, arguments[0], &files, &attributes, arguments.data(), *_NSGetEnviron());
    posix_spawn_file_actions_destroy (&files);
    posix_spawnattr_destroy (&attributes);
    if (error != 0 || pid <= 1)
        return refused + " (" + juce::String (std::strerror (error)) + ")";
    if (! settings.pidFile.replaceWithText (juce::String ((int) pid) + "\n", false, false, "\n"))       // as the script writes it
    {
        ::kill (pid, SIGTERM);
        return "The model's process number could not be written to " + settings.pidFile.getFullPathName();
    }
    idleFile().replaceWithText (juce::String ((int) pid) + " " + juce::String (settings.idleSeconds) + "\n", false, false, "\n");
   #else
    // A shell puts it in the background and writes down its process number, as the script does.
    juce::StringArray launch { "/bin/sh", "-c",
                               "log=\"$1\"; pid=\"$2\"; shift 2; nohup \"$@\" > \"$log\" 2>&1 < /dev/null & echo $! > \"$pid\"",
                               "cnoidal-ai-server", settings.logFile.getFullPathName(), settings.pidFile.getFullPathName() };
    launch.addArray (command);
    juce::ChildProcess shell;
    if (! shell.start (launch, 0) || ! shell.waitForProcessToFinish (10000) || ! settings.pidFile.existsAsFile())
        return refused;
   #endif

    startedHere = true;
    return {};
   #else
    return "Starting the model from here is not supported on this system yet. Start llama-server yourself, on port " + juce::String (settings.port) + ".";
   #endif
}

juce::String ModelServer::stop()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    failure.clear();
    startedHere = false;
    const int pid = livePid();
    if (pid <= 0)
    {
        settings.pidFile.deleteFile();
        if (get (settings.url() + "/health") != 0)
            return "The model was not started by Cnoidal or its script, so it has to be stopped where it was started.";
        return {};
    }

    ::kill ((pid_t) pid, SIGTERM);
    for (int waited = 0; waited < 15000 && livePid() > 0; waited += 100)
        juce::Thread::sleep (100);
    if (livePid() > 0)
        return "The model did not stop when asked (process " + juce::String (pid) + ").";
    settings.pidFile.deleteFile();
    idleFile().deleteFile();
    return {};
   #else
    return "Stopping the model from here is not supported on this system yet.";
   #endif
}

} // namespace cnoidal::assist
