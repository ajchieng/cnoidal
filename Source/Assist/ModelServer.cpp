#include "ModelServer.h"
#include "LocalHttp.h"
#include "Plugin/SafeJson.h"

// Starting the server needs a way to tell afterwards which process it is (see describeProcess).
#if JUCE_MAC || JUCE_LINUX
 #include <climits>
 #include <fcntl.h>
 #include <signal.h>
 #include <sys/file.h>
 #include <sys/random.h>
 #include <sys/stat.h>
 #include <sys/wait.h>
 #include <unistd.h>
 #ifndef CNOIDAL_CAN_START_PROGRAMS          // (a test build sets it to 0, to see the plug-in as on Windows)
  #define CNOIDAL_CAN_START_PROGRAMS 1
 #endif
#elif ! defined (CNOIDAL_CAN_START_PROGRAMS)
 #define CNOIDAL_CAN_START_PROGRAMS 0
#endif

#if JUCE_MAC
 #include <crt_externs.h>
 #include <fcntl.h>
 #include <libproc.h>
 #include <spawn.h>
 #include <sys/random.h>
#endif

namespace cnoidal::assist
{

namespace
{
    juce::String environment (const char* name)
    {
        return juce::SystemStats::getEnvironmentVariable (name, {}).trim();
    }

    // The status code of a GET, or 0 when nothing answers. `body` gets what came back. A server
    // that answers slowly, or at great length, gets three seconds and 64 KB, and no more.
    int get (int port, const juce::String& path, juce::String* body = nullptr, const juce::String& key = {})
    {
        LocalHttp::Limits limits;
        limits.connectMs = 1500;
        limits.quietMs = 1500;
        limits.totalMs = 3000;
        limits.bodyBytes = 64 * 1024;
        return localGet (port, path, key, body, limits);
    }

   #if CNOIDAL_CAN_START_PROGRAMS
    // Whether a server could listen on this port of 127.0.0.1 now.
    bool portIsFree (int port)
    {
        juce::StreamingSocket probe;
        const bool free = probe.createListener (port, "127.0.0.1");
        probe.close();
        return free;
    }

    // A port the system has no use for at the moment.
    int anyFreePort()
    {
        juce::StreamingSocket probe;
        const int port = probe.createListener (0, "127.0.0.1") ? probe.getBoundPort() : 0;
        probe.close();
        return port;
    }

    // A key nobody can guess, for a server that START begins: requests without it are refused.
    juce::String newKey()
    {
        juce::uint8 bytes[24] {};
        if (::getentropy (bytes, sizeof (bytes)) != 0)
            return {};
        return juce::String::toHexString (bytes, (int) sizeof (bytes), 0);
    }

    // What the system says about a process: when it began (seconds since 1970), and whether it
    // has ended and is only waiting for its parent to collect it. False if there is no such
    // process. The start time stays the same for as long as the process lives, whatever program
    // it goes on to run, and no later process with the same number can have it.
    bool describeProcess (int pid, juce::int64& started, bool& ended)
    {
        started = 0;
        ended = false;
        if (pid <= 1)
            return false;

       #if JUCE_MAC
        struct proc_bsdinfo info;
        if (::proc_pidinfo (pid, PROC_PIDTBSDINFO, 0, &info, (int) sizeof (info)) != (int) sizeof (info))
            return false;
        constexpr uint32_t waitingToBeCollected = 5;                 // SZOMB in <sys/proc.h>
        started = (juce::int64) info.pbi_start_tvsec;
        ended = info.pbi_status == waitingToBeCollected;
        return true;
       #else
        // /proc/<pid>/stat: "pid (name) state ...", the 22nd field being the start in clock ticks
        // since the system came up. The name can hold spaces and brackets, so count from the last ")".
        // (These files report a length of zero, so they are read to their end and not by length.)
        const auto contents = [] (const juce::String& path)
        {
            juce::FileInputStream in { juce::File (path) };
            return in.openedOk() ? in.readEntireStreamAsString() : juce::String();
        };
        juce::StringArray fields;
        fields.addTokens (contents ("/proc/" + juce::String (pid) + "/stat").fromLastOccurrenceOf (")", false, false).trim(), " \n", {});
        if (fields.size() < 20)
            return false;
        ended = fields[0] == "Z" || fields[0] == "X";

        juce::int64 upSince = 0;
        for (const auto& l : juce::StringArray::fromLines (contents ("/proc/stat")))
            if (l.startsWith ("btime "))
                upSince = l.substring (6).trim().getLargeIntValue();
        const long ticks = ::sysconf (_SC_CLK_TCK);
        if (upSince <= 0 || ticks <= 0)
            return false;
        started = upSince + fields[19].getLargeIntValue() / (juce::int64) ticks;
        return true;
       #endif
    }

    // A folder nobody else on this computer can look into or write to, made if it is not there.
    // The process file says which process STOP signals, and the log is written without looking:
    // neither may sit where another user could put a file of their own in its place.
    bool makePrivate (const juce::File& folder)
    {
        folder.getParentDirectory().createDirectory();
        const auto path = folder.getFullPathName();
        ::mkdir (path.toRawUTF8(), 0700);

        struct stat info;
        if (::lstat (path.toRawUTF8(), &info) != 0 || ! S_ISDIR (info.st_mode) || info.st_uid != ::getuid())
            return false;                                           // a link, a file, or somebody else's
        return (info.st_mode & 077) == 0 || ::chmod (path.toRawUTF8(), 0700) == 0;
    }

    // What the model's program is started with: where home is, where the system's commands are,
    // and the temporary folder. Nothing else of the host's environment.
    juce::StringArray minimalEnvironment()
    {
        const juce::String home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        const juce::String temp = environment ("TMPDIR");
        return { "HOME=" + home, "PATH=/usr/bin:/bin:/usr/sbin:/sbin",
                 "TMPDIR=" + (temp.isNotEmpty() && juce::File::isAbsolutePath (temp) ? temp : juce::String ("/tmp")) };
    }

    // Ends a process this one has just started, and collects it.
    void endChild (pid_t pid)
    {
        int result = 0;
        ::kill (pid, SIGTERM);
        for (int waited = 0; waited < 2000; waited += 20)
        {
            if (::waitpid (pid, &result, WNOHANG) != 0)
                return;
            juce::Thread::sleep (20);
        }
        ::kill (pid, SIGKILL);
        ::waitpid (pid, &result, 0);
    }
   #endif
}

// =============================================================================================
ModelServer::Config ModelServer::Config::fromEnvironment()
{
    Config c;

    // Which program START runs is not something the environment decides in the product: anything
    // that can set a variable for the host could otherwise have its own program run by it. The
    // tools and debug builds take it, for development.
   #if CNOIDAL_DEVELOPMENT
    if (const juce::String program = environment ("CNOIDAL_AI_SERVER"); program.isNotEmpty())
        c.program = juce::File::createFileWithoutCheckingPath (program);
    else
   #endif
    {
        // where each system's usual ways of installing llama.cpp put it
       #if JUCE_MAC
        const juce::StringArray places { "/opt/homebrew/bin/llama-server", "/usr/local/bin/llama-server" };
       #elif JUCE_LINUX
        const juce::StringArray places { "/usr/local/bin/llama-server", "/usr/bin/llama-server",
                                         juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (".local/bin/llama-server").getFullPathName() };
       #else
        const juce::StringArray places;                                 // (START does not work here yet: nothing is looked for)
       #endif
        for (const auto& place : places)
        {
            c.program = juce::File (place);
            if (c.program.existsAsFile())
                break;
        }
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

    // Where scripts/ai-server.sh keeps them too: a folder of this user's own, not the shared
    // temporary folder, where any other user could put a file with the same name.
    const juce::String run = environment ("CNOIDAL_AI_RUN_DIR");
    const juce::File folder = run.isNotEmpty() && juce::File::isAbsolutePath (run)
                                  ? juce::File (run)
                                  : juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                       #if JUCE_MAC
                                        .getChildFile ("Application Support")
                                       #endif
                                        .getChildFile ("Cnoidal").getChildFile ("Run");
    c.pidFile = folder.getChildFile ("cnoidal-ai-server.pid");
    c.logFile = folder.getChildFile ("cnoidal-ai-server.log");
    return c;
}

// One request at a time, thinking switched off (the reply's own "plan" is where the model
// reasons), and the sampling the model's makers suggest for answers without thinking: the same
// as scripts/ai-server.sh. The model is let go of when nobody has asked for a while, because
// nobody may remember to press STOP.
juce::StringArray ModelServer::Config::command() const
{
    juce::StringArray c { program.getFullPathName(), "-m", model.getFullPathName(), "--host", "127.0.0.1", "--port", juce::String (port),
                          "-c", juce::String (context), "-np", "1", "--reasoning", "off", "--top-k", "20", "--top-p", "0.8" };
    if (idleSeconds > 0)
    {
        c.add ("--sleep-idle-seconds");
        c.add (juce::String (idleSeconds));
    }
    c.add ("--api-key-file");                                       // (a file, so the key is not on the command line for all to see)
    c.add (keyFile().getFullPathName());
    c.add ("--slot-save-path");                                     // where its read of the reference is kept between loads
    c.add (readsFolder().getFullPathName());
    return c;
}

// =============================================================================================
ModelServer::ModelServer (Config config) : settings (std::move (config))
{
}

ModelServer::~ModelServer()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    const juce::ScopedLock sl (leaseLock);
    if (leaseHandle >= 0)
        ::close (leaseHandle);                  // (the lock goes with it)
   #endif
}

bool ModelServer::canStart() noexcept
{
    return CNOIDAL_CAN_START_PROGRAMS != 0;
}

juce::String ModelServer::recordFor (int pid, int idleSeconds, int port, const juce::String& begun)
{
   #if CNOIDAL_CAN_START_PROGRAMS
    juce::int64 started = 0;
    bool ended = false;
    if (! describeProcess (pid, started, ended) || ended || started <= 0)
        return {};
    juce::String text;
    text << pid << "\n" << "started " << started << "\n";            // the first line is the number alone, for anyone who reads it by eye
    if (idleSeconds >= 0)
        text << "idle " << idleSeconds << "\n";
    if (port > 0)
        text << "port " << port << "\n";
    if (begun.isNotEmpty())
        text << "begun " << begun << "\n";
    return text;
   #else
    juce::ignoreUnused (pid, idleSeconds, port, begun);
    return {};
   #endif
}

ModelServer::Record ModelServer::readRecord() const
{
    Record r;
   #if CNOIDAL_CAN_START_PROGRAMS
    // an ordinary small file and nothing else: not a link to one, not something that never ends
    struct stat info;
    if (::lstat (settings.pidFile.getFullPathName().toRawUTF8(), &info) != 0 || ! S_ISREG (info.st_mode) || info.st_size <= 0 || info.st_size > 4096)
        return r;

    r.text = settings.pidFile.loadFileAsString();
    const juce::StringArray lines = juce::StringArray::fromLines (r.text);
    if (lines[0].trim().containsOnly ("0123456789"))
        r.pid = lines[0].trim().getIntValue();
    for (const auto& line : lines)
    {
        const juce::String value = line.fromFirstOccurrenceOf (" ", false, false).trim();
        if (line.startsWith ("started ") && value.containsOnly ("0123456789")) r.started = value.getLargeIntValue();
        if (line.startsWith ("idle ") && value.containsOnly ("0123456789"))    r.idleSeconds = value.getIntValue();
        if (line.startsWith ("port ") && value.containsOnly ("0123456789"))    r.port = juce::jlimit (0, 65535, value.getIntValue());
        if (line.startsWith ("begun "))                                          r.begun = value;
    }
   #endif
    return r;
}

bool ModelServer::isStill (const Record& r) const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    if (r.pid <= 1 || r.started <= 0)
        return false;                                               // nothing on file, or a number with nothing to tell it by

    juce::int64 started = 0;
    bool ended = false;
    if (! describeProcess (r.pid, started, ended))
        return false;                                               // gone
    if (std::abs (started - r.started) > 2)
        return false;                                               // some other program has the number now: not ours to touch

    if (ended)
    {
        // The server, ended and waiting to be collected. If this process started it, collecting
        // it here is what clears it away; either way it is no longer running.
        int result = 0;
        ::waitpid ((pid_t) r.pid, &result, WNOHANG);
        return false;
    }
    return true;
   #else
    juce::ignoreUnused (r);
    return false;
   #endif
}

int ModelServer::livePid (Record& record) const
{
    record = readRecord();
    return isStill (record) ? record.pid : 0;
}

void ModelServer::removeRecord (const Record& r) const
{
    if (r.text.isNotEmpty() && readRecord().text == r.text)
        settings.pidFile.deleteFile();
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

// ---------------------------------------------------------------------------------------------
void ModelServer::holdLease()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    const juce::ScopedLock sl (leaseLock);
    if (leaseHandle >= 0 || ! makePrivate (settings.pidFile.getParentDirectory()))
        return;
    leaseHandle = ::open (settings.leaseFile().getFullPathName().toRawUTF8(), O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (leaseHandle >= 0 && ::flock (leaseHandle, LOCK_SH) != 0)
    {
        ::close (leaseHandle);
        leaseHandle = -1;
    }
   #endif
}

bool ModelServer::holdsLease() const
{
    const juce::ScopedLock sl (leaseLock);
    return leaseHandle >= 0;
}

bool ModelServer::anyoneElse()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    // Let go of this object's own lease for a moment and see whether the lock can be had alone.
    const int probe = ::open (settings.leaseFile().getFullPathName().toRawUTF8(), O_RDWR | O_NOFOLLOW | O_CLOEXEC);
    if (probe < 0)
        return false;                                           // no file: nobody has ever held a lease
    if (leaseHandle >= 0)
        ::flock (leaseHandle, LOCK_UN);
    const bool alone = ::flock (probe, LOCK_EX | LOCK_NB) == 0;
    ::close (probe);
    if (leaseHandle >= 0)
        ::flock (leaseHandle, LOCK_SH);
    return ! alone;
   #else
    return false;
   #endif
}

bool ModelServer::othersUsing()
{
    const juce::ScopedLock sl (leaseLock);
    return anyoneElse();
}

void ModelServer::leave()
{
   #if CNOIDAL_CAN_START_PROGRAMS
    {
        const juce::ScopedLock sl (leaseLock);
        if (leaseHandle < 0)
            return;
        ::close (leaseHandle);
        leaseHandle = -1;
        if (anyoneElse())
            return;
    }

    // Nobody else is using the model. A server that START began goes with the last of them; one
    // the script began belongs to whoever ran it.
    Record record;
    const int pid = livePid (record);
    if (pid <= 0 || record.begun != "cnoidal")
        return;
    ::kill ((pid_t) pid, SIGTERM);
    for (int waited = 0; waited < 500 && isStill (record); waited += 20)    // (collected, if it is this program's child)
        juce::Thread::sleep (20);
   #endif
}

bool ModelServer::retireIfOrphaned (const Status& status)
{
   #if CNOIDAL_CAN_START_PROGRAMS
    if (status.state != State::asleep || status.pid <= 0 || holdsLease() || othersUsing())
        return false;
    Record record;
    if (livePid (record) != status.pid || record.begun != "cnoidal")
        return false;
    ::kill ((pid_t) status.pid, SIGTERM);
    return true;
   #else
    juce::ignoreUnused (status);
    return false;
   #endif
}

juce::String ModelServer::programProblem() const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    // The program itself, wherever its links lead, and the folder it is in: both have to belong
    // to this user or to the system, and nobody else may be able to change them. Otherwise
    // whoever can, decides what runs when START is pressed inside the host.
    char real[PATH_MAX] {};
    if (::realpath (settings.program.getFullPathName().toRawUTF8(), real) == nullptr)
        return "it was not found";
    const juce::File file (juce::String::fromUTF8 (real));
    const auto unsafe = [] (const juce::File& f, bool folder) -> juce::String
    {
        struct stat info;
        if (::stat (f.getFullPathName().toRawUTF8(), &info) != 0)
            return f.getFullPathName() + " cannot be looked at";
        if (folder ? ! S_ISDIR (info.st_mode) : ! S_ISREG (info.st_mode))
            return f.getFullPathName() + " is not " + (folder ? "a folder" : "a program");
        if (info.st_uid != ::getuid() && info.st_uid != 0)
            return f.getFullPathName() + " belongs to another user";
        if ((info.st_mode & (S_IWGRP | S_IWOTH)) != 0)
            return f.getFullPathName() + " can be changed by other users";
        return {};
    };
    if (const juce::String problem = unsafe (file, false); problem.isNotEmpty())
        return problem;
    if (const juce::String problem = unsafe (file.getParentDirectory(), true); problem.isNotEmpty())
        return problem;
    if (::access (real, X_OK) != 0)
        return file.getFullPathName() + " cannot be run";
    return {};
   #else
    return {};
   #endif
}

int ModelServer::programBuild() const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    // "version: 1.2.0 (build 13368, commit 7b923e60a)", on either stream
    juce::StringArray line { "/usr/bin/env", "-i" };
    line.addArray (minimalEnvironment());
    line.addArray ({ settings.program.getFullPathName(), "--version" });
    juce::ChildProcess process;
    if (! process.start (line, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
        return 0;
    if (! process.waitForProcessToFinish (5000))
    {
        process.kill();
        return 0;
    }
    const juce::String said = process.readAllProcessOutput();
    const juce::String number = said.fromFirstOccurrenceOf ("(build ", false, false).initialSectionContainingOnly ("0123456789");
    return number.isNotEmpty() ? juce::jlimit (0, 100000000, number.getIntValue()) : 0;
   #else
    return 0;
   #endif
}

juce::String ModelServer::readKey() const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    struct stat info;
    const juce::File f = settings.keyFile();
    if (::lstat (f.getFullPathName().toRawUTF8(), &info) != 0 || ! S_ISREG (info.st_mode) || info.st_size <= 0 || info.st_size > 1024)
        return {};
    const juce::String k = juce::StringArray::fromLines (f.loadFileAsString())[0].trim();
    return k.containsOnly ("0123456789abcdefABCDEF") ? k : juce::String();
   #else
    return {};
   #endif
}

bool ModelServer::sameModel (const juce::String& path) const
{
    return juce::File::createFileWithoutCheckingPath (path.trim()).getFileName() == settings.model.getFileName();
}

ModelServer::Status ModelServer::check()
{
    Status s;
    Record record;
    s.pid = livePid (record);
    currentKey.clear();

    if (s.pid > 0)
    {
        // The server the record names, on the port it was given.
        s.canStop = true;
        s.idleSeconds = record.idleSeconds;                     // what was written down when it was started
        s.port = record.port > 0 ? record.port : settings.port;
        currentKey = readKey();
        if (get (s.port, "/health") != 200)
        {
            s.state = State::loading;
            return s;
        }

        // Whatever answers there has to take the key and have the model that was started. (The
        // model is unloaded after a while without requests; asking for /props does not wake it.)
        juce::String props;
        juce::var parsed;
        const int answer = get (s.port, "/props", &props, currentKey);
        const juce::String path = answer == 200 && parseJson (props, parsed, kMaxReplyBytes).wasOk() ? parsed.getProperty ("model_path", "").toString() : juce::String();
        if (answer != 200 || path.isEmpty() || ! sameModel (path))
        {
            s.state = State::stranger;
            s.detail = answer == 401 ? juce::String ("it does not take the key the model was started with")
                     : answer != 200 ? juce::String ("it does not say which model it holds")
                     : path.isEmpty() ? juce::String ("it does not say which model it holds")
                                      : "it holds another model, " + juce::File::createFileWithoutCheckingPath (path).getFileName();
            currentKey.clear();
            return s;
        }
        s.state = (bool) parsed.getProperty ("is_sleeping", false) ? State::asleep : State::ready;
        startedHere = false;
        failure.clear();
        return s;
    }

    // Nothing of ours is running. A process file left behind names a server that has ended (its
    // number may be some other program's by now). Only the file that was read above is removed:
    // another window may have started a server since, and written its own.
    if (record.text.isNotEmpty())
    {
        if (startedHere)
        {
            failure = logTail();
            if (failure.isEmpty())
                failure = "It ended without saying why.";
        }
        removeRecord (record);
    }
    startedHere = false;

    // Something else on the usual port: shown for what it is, and used only once the player has
    // said so. (It is told nothing until then: these two requests carry nothing of theirs.)
    s.port = settings.port;
    if (const int health = get (settings.port, "/health"); health != 0)
    {
        if (! trusting)
        {
            s.state = State::stranger;
            return s;
        }
        juce::String props;
        juce::var parsed;
        const bool asleep = get (settings.port, "/props", &props) == 200 && parseJson (props, parsed, kMaxReplyBytes).wasOk()
                         && (bool) parsed.getProperty ("is_sleeping", false);
        s.state = health != 200 ? State::loading : asleep ? State::asleep : State::ready;
        s.trusted = true;
        return s;
    }
    trusting = false;                                           // it has gone: the next one there is a stranger again

    if (! canStart())
        return s;                                               // nothing this build could start: it is simply not running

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
    else if (const juce::String problem = programProblem(); problem.isNotEmpty())
    {
        s.state = State::failed;
        s.detail = "Cnoidal will not run llama-server from where it is: " + problem + ".";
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
    Record old;
    if (livePid (old) > 0)
        return {};                                              // already there, or on its way
    if (! settings.program.existsAsFile())
        return "llama-server was not found at " + settings.program.getFullPathName();
    if (const juce::String problem = programProblem(); problem.isNotEmpty())
        return "Cnoidal will not run llama-server from where it is: " + problem + ".";
    if (const int build = programBuild(); build > 0 && build < kTestedLlamaBuild)
        return "This llama-server is build " + juce::String (build) + " of llama.cpp, older than the build " + juce::String (kTestedLlamaBuild)
               + " Cnoidal was tried with, and may not know the options START gives it. Update llama.cpp"
              #if JUCE_MAC
               + " (in Terminal: brew upgrade llama.cpp)"
              #endif
               + ".";
    if (! settings.model.existsAsFile())
        return "There is no model file at " + settings.model.getFullPathName();

    const juce::String refused = "This host does not let plug-ins start other programs. Start the model from Cnoidal's standalone application, "
                                 "or start llama-server yourself, and this page finds it.";
    if (! makePrivate (settings.pidFile.getParentDirectory()) || ! makePrivate (settings.logFile.getParentDirectory())
         || ! makePrivate (settings.readsFolder()))
        return "The folder for the model's process file could not be made private: " + settings.pidFile.getParentDirectory().getFullPathName();

    // The usual port, unless something else answers there or holds it: then one of its own.
    Config launch = settings;
    if (get (settings.port, "/health") != 0 || ! portIsFree (settings.port))
        launch.port = anyFreePort();
    if (launch.port <= 0)
        return "No port on this computer is free for the model.";

    const juce::String key = newKey();
    settings.keyFile().deleteFile();
    if (key.isEmpty() || ! settings.keyFile().replaceWithText (key + "\n", false, false, "\n")
         || ::chmod (settings.keyFile().getFullPathName().toRawUTF8(), 0600) != 0)
        return "The model's key could not be written to " + settings.keyFile().getFullPathName();

    const juce::StringArray command = launch.command();
    settings.pidFile.deleteFile();
    const int port = launch.port;
    const auto written = [this, port] (int pid)                  // which process it is, where only this user can read it
    {
        const juce::String record = recordFor (pid, settings.idleSeconds, port, "cnoidal");
        if (record.isEmpty() || ! settings.pidFile.replaceWithText (record, false, false, "\n"))
            return false;
        ::chmod (settings.pidFile.getFullPathName().toRawUTF8(), 0600);
        return true;
    };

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
    posix_spawn_file_actions_addopen (&files, 1, settings.logFile.getFullPathName().toRawUTF8(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    posix_spawn_file_actions_adddup2 (&files, 1, 2);

    // Its own small environment, not the host's: nothing the host was started with is passed on.
    const juce::StringArray given = minimalEnvironment();
    std::vector<char*> variables;
    for (const auto& v : given)
        variables.push_back (const_cast<char*> (v.toRawUTF8()));
    variables.push_back (nullptr);

    pid_t pid = 0;
    const int error = ::posix_spawn (&pid, arguments[0], &files, &attributes, arguments.data(), variables.data());
    posix_spawn_file_actions_destroy (&files);
    posix_spawnattr_destroy (&attributes);
    if (error != 0 || pid <= 1)
        return refused + " (" + juce::String (std::strerror (error)) + ")";
    if (! written ((int) pid))
    {
        endChild (pid);                                         // nothing would know it as the server: it is not left running
        return "The model's process number could not be written to " + settings.pidFile.getFullPathName();
    }
   #else
    // A shell puts it in the background and writes down its process number, as the script does.
    // It first closes every file the host had open, which it would otherwise hand on to a
    // server that outlives the host (a child of the host gets them all, and juce::ChildProcess
    // closes none).
    juce::StringArray line { "/usr/bin/env", "-i" };
    line.addArray (minimalEnvironment());
    line.addArray ({ "/bin/sh", "-c",
                             "for fd in $(ls /proc/$$/fd 2> /dev/null); do [ \"$fd\" -gt 2 ] 2> /dev/null && eval \"exec $fd>&-\" 2> /dev/null; done; "
                             "umask 077; log=\"$1\"; pid=\"$2\"; shift 2; rm -f \"$log\"; nohup \"$@\" > \"$log\" 2>&1 < /dev/null & echo $! > \"$pid\"",
                             "cnoidal-ai-server", settings.logFile.getFullPathName(), settings.pidFile.getFullPathName() });
    line.addArray (command);
    juce::ChildProcess shell;
    if (! shell.start (line, 0) || ! shell.waitForProcessToFinish (10000) || ! settings.pidFile.existsAsFile())
        return refused;

    // ... and then, here, when that process began, so that it can be told from any other later on
    const int pid = settings.pidFile.loadFileAsString().trim().getIntValue();
    if (! written (pid))
    {
        if (pid > 1) ::kill ((pid_t) pid, SIGTERM);             // started a moment ago by the line above
        settings.pidFile.deleteFile();
        return "The model's process number could not be written to " + settings.pidFile.getFullPathName();
    }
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
    trusting = false;
    Record record;
    const int pid = livePid (record);
    if (pid <= 0)
    {
        // Nothing that is known to be the server. Whatever the file names is left alone.
        removeRecord (record);
        if (get (settings.port, "/health") != 0)
            return "The server on port " + juce::String (settings.port) + " was not started by Cnoidal or its script, so it has to be stopped where it was started.";
        return {};
    }

    ::kill ((pid_t) pid, SIGTERM);
    for (int waited = 0; waited < 15000 && isStill (record); waited += 100)
        juce::Thread::sleep (100);
    if (isStill (record))
        return "The model did not stop when asked (process " + juce::String (pid) + ").";
    removeRecord (record);
    return {};
   #else
    return "Stopping the model from here is not supported on this system yet.";
   #endif
}

} // namespace cnoidal::assist
