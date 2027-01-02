// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "ModelServer.h"
#include "LocalHttp.h"
#include "Plugin/SafeJson.h"

// Starting the server needs a way to tell afterwards which process it is (see describeProcess).
#include <vector>

#if JUCE_MAC || JUCE_LINUX
 #include <cerrno>
 #include <climits>
 #include <cstring>
 #include <fcntl.h>
 #include <grp.h>
 #include <poll.h>
 #include <signal.h>
 #include <spawn.h>
 #include <sys/file.h>
 #include <sys/random.h>
 #include <sys/stat.h>
 #include <sys/wait.h>
 #include <unistd.h>
 // (A test build sets it to 0, to see the plug-in as on Windows.) On Linux the program is started
 // without any of the host's open files, which takes glibc 2.34 or later (see start).
 #ifndef CNOIDAL_CAN_START_PROGRAMS
  #if JUCE_MAC || (defined (__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 34)))
   #define CNOIDAL_CAN_START_PROGRAMS 1
  #else
   #define CNOIDAL_CAN_START_PROGRAMS 0
  #endif
 #endif
#elif ! defined (CNOIDAL_CAN_START_PROGRAMS)
 #define CNOIDAL_CAN_START_PROGRAMS 0
#endif

#if JUCE_MAC
 #include <crt_externs.h>
 #include <libproc.h>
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
    // that answers slowly, or at great length, gets three seconds and 64 KB, and no more; and none
    // at all once `giveUp` says so.
    int get (const std::function<bool()>& giveUp, int port, const juce::String& path, juce::String* body = nullptr, const juce::String& key = {})
    {
        LocalHttp::Limits limits;
        limits.connectMs = 1500;
        limits.quietMs = 1500;
        limits.totalMs = 3000;
        limits.bodyBytes = 64 * 1024;
        limits.giveUp = giveUp;
        return localGet (port, path, key, body, limits);
    }

    // The last part of a path, whichever system wrote it.
    juce::String lastPart (const juce::String& path)
    {
        return path.trim().fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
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
    // On Linux `startTicks` gets the start in clock ticks since the system came up: the start time in
    // seconds is worked out from when the system came up, which moves when the clock is set.
    bool describeProcess (int pid, juce::int64& started, bool& ended, juce::int64* startTicks = nullptr)
    {
        started = 0;
        ended = false;
        if (startTicks != nullptr)
            *startTicks = 0;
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
        if (startTicks != nullptr)
            *startTicks = fields[19].getLargeIntValue();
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

    // The servers this process started, until they are collected. A server ends when it is stopped
    // from anywhere (STOP in another window, the script, the last Cnoidal closing), or by itself,
    // and until its parent collects it, it stays in the system's table as a process that has
    // ended. Its number is kept here, not in the record, which someone else may remove first, and
    // every look at the server collects any that have ended. (For the whole process: a server
    // started by a window that has closed since is collected by the next.)
    juce::CriticalSection& childrenLock()
    {
        static juce::CriticalSection lock;
        return lock;
    }

    std::vector<pid_t>& children()
    {
        static std::vector<pid_t> started;
        return started;
    }

    void adoptChild (pid_t pid)
    {
        const juce::ScopedLock sl (childrenLock());
        children().push_back (pid);
    }

    void collectChildren()
    {
        const juce::ScopedLock sl (childrenLock());
        auto& list = children();
        for (auto i = list.begin(); i != list.end();)
        {
            int result = 0;
            const pid_t got = ::waitpid (*i, &result, WNOHANG);
            if (got == *i || (got < 0 && errno == ECHILD))
                i = list.erase (i);                             // collected, or not this process's to collect
            else
                ++i;
        }
    }

    // Held while a START begins a server and writes down which process it is: another START in
    // another window, host or the script, between this one's "is it running?" and its record,
    // would begin a second server, one nothing knows about. Waits a while for another START to
    // finish (they hold it for a moment). -1 if it could not be had.
    int takeStartLock (const juce::File& file, const std::function<bool()>& giveUp)
    {
        const int handle = ::open (file.getFullPathName().toRawUTF8(), O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (handle < 0)
            return -1;
        for (int waited = 0; waited < 30000 && ! (giveUp != nullptr && giveUp()); waited += 50)
        {
            if (::flock (handle, LOCK_EX | LOCK_NB) == 0)
                return handle;
            juce::Thread::sleep (50);
        }
        ::close (handle);
        return -1;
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

    // Nor the model file it is given to read, or how much room for text it asks for, for the same
    // reason: the program would parse a file of anyone's choosing, or ask for more memory than the
    // computer has.
   #if CNOIDAL_DEVELOPMENT
    if (const juce::String model = environment ("CNOIDAL_AI_MODEL"); model.isNotEmpty())
        c.model = juce::File::createFileWithoutCheckingPath (model);
    else
   #endif
        c.model = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                     #if JUCE_MAC
                      .getChildFile ("Application Support")
                     #endif
                      .getChildFile ("Cnoidal").getChildFile ("Models").getChildFile ("Qwen3.6-27B-Q4_K_M.gguf");

    if (const int port = environment ("CNOIDAL_AI_PORT").getIntValue(); port > 0)
        c.port = port;
   #if CNOIDAL_DEVELOPMENT
    if (const int context = environment ("CNOIDAL_AI_CONTEXT").getIntValue(); context > 0)
        c.context = context;
   #endif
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

ModelServer::Config ModelServer::Config::searchFromEnvironment()
{
    Config c = fromEnvironment();
    c.kind = Kind::search;
   #if CNOIDAL_DEVELOPMENT
    if (const juce::String model = environment ("CNOIDAL_CLAP_MODEL"); model.isNotEmpty())
        c.model = juce::File::createFileWithoutCheckingPath (model);
    else
   #endif
        c.model = c.model.getSiblingFile ("clap-htsat-unfused-text-f16.gguf");
    c.port = 8092;
    if (const int port = environment ("CNOIDAL_CLAP_PORT").getIntValue(); port > 0)
        c.port = port;
    c.context = 512;                                            // as long as a request it reads can be
    c.pidFile = c.pidFile.getSiblingFile ("cnoidal-clap-server.pid");
    c.logFile = c.logFile.getSiblingFile ("cnoidal-clap-server.log");
    return c;
}

// One request at a time, thinking switched off (the reply's own "plan" is where the model
// reasons), and the sampling the model's makers suggest for answers without thinking: the same
// as scripts/ai-server.sh. The model is let go of when nobody has asked for a while, because
// nobody may remember to press STOP.
juce::StringArray ModelServer::Config::command() const
{
    if (kind == Kind::search)
    {
        // Vectors, not replies: one request at a time, all of it read at once, and the first
        // token's output, which CLAP's own small head turns into its vector (SoundSearch.h). It
        // has no reference to keep between loads.
        juce::StringArray c { program.getFullPathName(), "-m", model.getFullPathName(), "--host", "127.0.0.1", "--port", juce::String (port),
                              "--embeddings", "--pooling", "cls", "-c", juce::String (context), "-b", juce::String (context),
                              "-ub", juce::String (context), "-np", "1" };
        if (idleSeconds > 0)
        {
            c.add ("--sleep-idle-seconds");
            c.add (juce::String (idleSeconds));
        }
        c.add ("--api-key-file");
        c.add (keyFile().getFullPathName());
        return c;
    }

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
    juce::int64 started = 0, ticks = 0;
    bool ended = false;
    if (! describeProcess (pid, started, ended, &ticks) || ended || started <= 0)
        return {};
    juce::String text;
    text << pid << "\n" << "started " << started << "\n";            // the first line is the number alone, for anyone who reads it by eye
    if (ticks > 0)
        text << "ticks " << ticks << "\n";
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
    // An ordinary small file of this user's and nothing else: not a link to one, not something that
    // never ends. In a folder of this user's that nobody else can write to: the record says which
    // process STOP signals, so a record somebody else could have put there names nothing.
    // (Group-writable only for the user's own group, as some systems make every new folder.)
    struct stat info, folder;
    if (::lstat (settings.pidFile.getParentDirectory().getFullPathName().toRawUTF8(), &folder) != 0 || ! S_ISDIR (folder.st_mode)
         || folder.st_uid != ::getuid() || (folder.st_mode & S_IWOTH) != 0 || ((folder.st_mode & S_IWGRP) != 0 && folder.st_gid != ::getgid()))
        return r;
    if (::lstat (settings.pidFile.getFullPathName().toRawUTF8(), &info) != 0 || ! S_ISREG (info.st_mode) || info.st_uid != ::getuid()
         || info.st_size <= 0 || info.st_size > 4096)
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
        if (line.startsWith ("ticks ") && value.containsOnly ("0123456789"))   r.ticks = value.getLargeIntValue();
    }
   #endif
    return r;
}

bool ModelServer::isStill (const Record& r) const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    collectChildren();
    if (r.pid <= 1 || r.started <= 0)
        return false;                                               // nothing on file, or a number with nothing to tell it by

    juce::int64 started = 0, ticks = 0;
    bool ended = false;
    if (! describeProcess (r.pid, started, ended, &ticks))
        return false;                                               // gone
    if (r.ticks > 0 && ticks > 0 ? ticks != r.ticks : std::abs (started - r.started) > 2)
        return false;                                               // some other program has the number now: not ours to touch
    return ! ended;                                                 // (ended and waiting to be collected: collected above if it is this process's)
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
    // The end of the log alone: it is everything the server has said since START, of any length.
    if (! isPlainFile (settings.logFile))
        return {};
    juce::FileInputStream in (settings.logFile);
    if (! in.openedOk())
        return {};
    const juce::int64 from = juce::jmax ((juce::int64) 0, in.getTotalLength() - 4096);
    in.setPosition (from);
    juce::MemoryBlock end;
    in.readIntoMemoryBlock (end, 4096);
    // Whatever the server wrote, which need not be text. juce::String takes UTF-8 on trust, and a
    // line of blanks and a stray byte then made trim() copy (size_t) -1 bytes, which ended the host.
    // So the end starts on a whole character (it is cut where the file says, which can be inside
    // one), and is read the way a file is: as UTF-8 if it is that, else byte by byte.
    const char* bytes = static_cast<const char*> (end.getData());
    size_t size = end.getSize();
    for (int skipped = 0; from > 0 && size > 0 && skipped < 3 && ((unsigned char) *bytes & 0xC0) == 0x80; ++skipped)
    {
        ++bytes;
        --size;
    }
    juce::StringArray lines;
    lines.addLines (juce::String::createStringFromData (bytes, (int) size));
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

#if CNOIDAL_CAN_START_PROGRAMS
// Whether a group is the system's or its administrators' (who can become the system).
static bool administrators (gid_t group)
{
    if (group == 0)
        return true;
    for (const char* name : { "admin", "wheel", "sudo" })
        if (const struct group* g = ::getgrnam (name); g != nullptr && g->gr_gid == group)
            return true;
    return false;
}
#endif

juce::String ModelServer::programProblem (juce::File* checked) const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    // The program itself, wherever its links lead, and every folder above it: all have to belong
    // to this user or to the system, and nobody else may be able to change them. Otherwise
    // whoever can, decides what runs when START is pressed inside the host. The file that was
    // checked is the one that is run (`checked`): the links are not followed a second time, when
    // whoever can change one of them may have pointed it somewhere else.
    char real[PATH_MAX] {};
    if (::realpath (settings.program.getFullPathName().toRawUTF8(), real) == nullptr)
        return "it was not found";
    const juce::File file (juce::String::fromUTF8 (real));
    const auto unsafe = [] (const juce::File& f, bool folder, bool nearest) -> juce::String
    {
        struct stat info;
        if (::stat (f.getFullPathName().toRawUTF8(), &info) != 0)
            return f.getFullPathName() + " cannot be looked at";
        if (folder ? ! S_ISDIR (info.st_mode) : ! S_ISREG (info.st_mode))
            return f.getFullPathName() + " is not " + (folder ? "a folder" : "a program");
        if (info.st_uid != ::getuid() && info.st_uid != 0)
            return f.getFullPathName() + " belongs to another user";
        // Further up, two kinds of folder others can write to are let pass. One where only an
        // entry's owner may move or remove it (the sticky bit, as on /tmp): the folder below
        // cannot be swapped. And one only the administrators' group can write to (as Homebrew's
        // Cellar), whose members can change anything on the computer anyway.
        const bool further = folder && ! nearest;
        const bool onlyOwnersMove = further && (info.st_mode & S_ISVTX) != 0;
        const bool othersMay = (info.st_mode & S_IWOTH) != 0 && ! onlyOwnersMove;
        const bool groupMay = (info.st_mode & S_IWGRP) != 0 && ! onlyOwnersMove && ! (further && administrators (info.st_gid));
        if (othersMay || groupMay)
            return f.getFullPathName() + " can be changed by other users";
        return {};
    };
    if (const juce::String problem = unsafe (file, false, false); problem.isNotEmpty())
        return problem;
    bool nearest = true;
    for (juce::File folder = file.getParentDirectory();; folder = folder.getParentDirectory())
    {
        if (const juce::String problem = unsafe (folder, true, nearest); problem.isNotEmpty())
            return problem;
        nearest = false;
        if (folder.getParentDirectory() == folder)
            break;                                      // (the top)
    }
    if (::access (real, X_OK) != 0)
        return file.getFullPathName() + " cannot be run";
    if (checked != nullptr)
        *checked = file;
    return {};
   #else
    if (checked != nullptr)
        *checked = settings.program;
    return {};
   #endif
}

int ModelServer::programBuild (const juce::File& program) const
{
   #if CNOIDAL_CAN_START_PROGRAMS
    // "version: 1.2.0 (build 13368, commit 7b923e60a)", on either stream. It is run as the server
    // is (with nothing of the host's but the standard streams, and its own small environment), and
    // collected however it ends: a program that does not answer within five seconds is stopped.
    int ends[2] { -1, -1 };
    if (::pipe (ends) != 0)
        return 0;
    ::fcntl (ends[0], F_SETFD, FD_CLOEXEC);
    ::fcntl (ends[1], F_SETFD, FD_CLOEXEC);

    posix_spawnattr_t attributes;
    posix_spawn_file_actions_t files;
    posix_spawnattr_init (&attributes);
    posix_spawn_file_actions_init (&files);
   #if JUCE_MAC
    posix_spawnattr_setflags (&attributes, (short) POSIX_SPAWN_CLOEXEC_DEFAULT);
   #endif
    posix_spawn_file_actions_addopen (&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_adddup2 (&files, ends[1], 1);
    posix_spawn_file_actions_adddup2 (&files, ends[1], 2);
   #if ! JUCE_MAC
    posix_spawn_file_actions_addclosefrom_np (&files, 3);
   #endif

    const juce::String path = program.getFullPathName(), version = "--version";
    char* arguments[] { const_cast<char*> (path.toRawUTF8()), const_cast<char*> (version.toRawUTF8()), nullptr };
    const juce::StringArray given = minimalEnvironment();
    std::vector<char*> variables;
    for (const auto& v : given)
        variables.push_back (const_cast<char*> (v.toRawUTF8()));
    variables.push_back (nullptr);

    pid_t pid = 0;
    const int error = ::posix_spawn (&pid, arguments[0], &files, &attributes, arguments, variables.data());
    posix_spawn_file_actions_destroy (&files);
    posix_spawnattr_destroy (&attributes);
    ::close (ends[1]);
    if (error != 0 || pid <= 1)
    {
        ::close (ends[0]);
        return 0;
    }

    std::string said;
    const double until = juce::Time::getMillisecondCounterHiRes() + 5000.0;
    for (;;)
    {
        const int left = (int) (until - juce::Time::getMillisecondCounterHiRes());
        if (left <= 0 || givingUp())
            break;
        struct pollfd waiting { ends[0], POLLIN, 0 };
        const int ready = ::poll (&waiting, 1, juce::jmin (left, 100));
        if (ready < 0 && errno == EINTR)
            continue;
        if (ready < 0)
            break;
        if (ready == 0)
            continue;
        char buffer[4096];
        const auto n = ::read (ends[0], buffer, sizeof (buffer));
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;                                              // it has closed its streams: said all it will
        if (said.size() < 64 * 1024)
            said.append (buffer, (size_t) n);
    }
    ::close (ends[0]);

    int result = 0;
    bool collected = false;
    for (int waited = 0; waited < 1000 && ! collected; waited += 10)
    {
        collected = ::waitpid (pid, &result, WNOHANG) != 0;
        if (! collected)
            juce::Thread::sleep (10);
    }
    if (! collected)
        endChild (pid);

    // "version: 1.2.0 (build 13368, commit ...)" from llama.cpp 1.0 on; before that "version: 4000
    // (abc1234)", the build number itself (those builds were let through as saying nothing)
    const juce::String text = juce::String::fromUTF8 (said.data(), (int) said.size());
    juce::String number = text.fromFirstOccurrenceOf ("(build ", false, false).initialSectionContainingOnly ("0123456789");
    if (number.isEmpty())
    {
        const juce::String after = text.fromFirstOccurrenceOf ("version: ", false, false);
        const juce::String digits = after.initialSectionContainingOnly ("0123456789");
        if (digits.isNotEmpty() && after.substring (digits.length()).startsWith (" ("))
            number = digits;
    }
    return number.isNotEmpty() ? juce::jlimit (0, 100000000, number.getIntValue()) : 0;
   #else
    juce::ignoreUnused (program);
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
    return lastPart (path) == settings.model.getFileName();
}

ModelServer::Status ModelServer::check()
{
    Status s;
    Record record;
    s.pid = livePid (record);
    currentKey.clear();

    if (s.pid > 0)
    {
        // The server the record names, on the port it was given. A stranger the player chose to
        // use before is not used any more: it is a stranger again, once this one has gone.
        trustStranger (false);
        s.canStop = true;
        s.idleSeconds = record.idleSeconds;                     // what was written down when it was started
        s.port = record.port > 0 ? record.port : settings.port;
        currentKey = readKey();
        if (get (shouldGiveUp, s.port, "/health") != 200)
        {
            s.state = State::loading;
            return s;
        }

        // Whatever answers there has to take the key and have the model that was started. (The
        // model is unloaded after a while without requests; asking for /props does not wake it.)
        juce::String props;
        juce::var parsed;
        const int answer = get (shouldGiveUp, s.port, "/props", &props, currentKey);
        const juce::String path = answer == 200 && parseJson (props, parsed, kMaxReplyBytes).wasOk() ? parsed.getProperty ("model_path", "").toString() : juce::String();
        if (answer != 200 || path.isEmpty() || ! sameModel (path))
        {
            s.state = State::stranger;
            s.detail = answer == 401 ? juce::String ("it does not take the key the model was started with")
                     : answer != 200 ? juce::String ("it does not say which model it holds")
                     : path.isEmpty() ? juce::String ("it does not say which model it holds")
                                      : "it holds another model, " + lastPart (path);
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
    if (const int health = get (shouldGiveUp, settings.port, "/health"); health != 0)
    {
        if (! trusting)
        {
            s.state = State::stranger;
            return s;
        }
        juce::String props;
        juce::var parsed;
        const bool read = get (shouldGiveUp, settings.port, "/props", &props) == 200 && parseJson (props, parsed, kMaxReplyBytes).wasOk();

        // It is used for as long as it is the server the player chose: once it answers, what it
        // says it holds is remembered, and one that says something else is another server that
        // has taken the port (requests carry the player's words), and a stranger again.
        if (health == 200)
        {
            const juce::String holds = read ? "model " + parsed.getProperty ("model_path", "").toString() : juce::String ("(does not say)");
            if (! trustedSeen)
            {
                trustedSeen = true;
                trustedModel = holds;
            }
            else if (holds != trustedModel)
            {
                trustStranger (false);
                s.state = State::stranger;
                return s;
            }
        }
        const bool asleep = read && (bool) parsed.getProperty ("is_sleeping", false);
        s.state = health != 200 ? State::loading : asleep ? State::asleep : State::ready;
        s.trusted = true;
        return s;
    }
    trustStranger (false);                                      // it has gone: the next one there is a stranger again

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
    juce::File program;                                         // where the links lead: what is checked, and what runs
    if (const juce::String problem = programProblem (&program); problem.isNotEmpty())
        return "Cnoidal will not run llama-server from where it is: " + problem + ".";
    if (const int build = programBuild (program); build > 0 && build < kTestedLlamaBuild)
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
         || (settings.kind == Config::Kind::chat && ! makePrivate (settings.readsFolder())))
        return "The folder for the model's process file could not be made private: " + settings.pidFile.getParentDirectory().getFullPathName();

    // From here until the record is written, no other START (another window or host, or the
    // script) begins a server: and one that did so just now is found here.
    struct Unlock { int handle; ~Unlock() { if (handle >= 0) ::close (handle); } };      // (the lock goes with the file)
    const Unlock startLock { takeStartLock (settings.startLockFile(), shouldGiveUp) };
    if (startLock.handle < 0)
        return givingUp() ? juce::String() : "Another START of the model is still under way.";
    if (livePid (old) > 0)
        return {};                                              // begun meanwhile

    // The usual port, unless something else answers there or holds it: then one of its own.
    Config launch = settings;
    if (get (shouldGiveUp, settings.port, "/health") != 0 || ! portIsFree (settings.port))
        launch.port = anyFreePort();
    if (launch.port <= 0)
        return "No port on this computer is free for the model.";

    const juce::String key = newKey();
    settings.keyFile().deleteFile();
    if (key.isEmpty() || ! settings.keyFile().replaceWithText (key + "\n", false, false, "\n")
         || ::chmod (settings.keyFile().getFullPathName().toRawUTF8(), 0600) != 0)
        return "The model's key could not be written to " + settings.keyFile().getFullPathName();

    launch.program = program;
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
   #if JUCE_MAC
    posix_spawnattr_setflags (&attributes, (short) (POSIX_SPAWN_CLOEXEC_DEFAULT | POSIX_SPAWN_SETSID));
   #else
    posix_spawnattr_setflags (&attributes, (short) POSIX_SPAWN_SETSID);
   #endif
    posix_spawn_file_actions_addopen (&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen (&files, 1, settings.logFile.getFullPathName().toRawUTF8(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    posix_spawn_file_actions_adddup2 (&files, 1, 2);
   #if ! JUCE_MAC
    posix_spawn_file_actions_addclosefrom_np (&files, 3);       // every other file the host has open (the Mac's flag above does this there)
   #endif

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

    adoptChild (pid);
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
    trustStranger (false);
    Record record;
    const int pid = livePid (record);
    if (pid <= 0)
    {
        // Nothing that is known to be the server. Whatever the file names is left alone.
        removeRecord (record);
        if (get (shouldGiveUp, settings.port, "/health") != 0)
            return "The server on port " + juce::String (settings.port) + " was not started by Cnoidal or its script, so it has to be stopped where it was started.";
        return {};
    }

    ::kill ((pid_t) pid, SIGTERM);
    for (int waited = 0; waited < 15000 && isStill (record) && ! givingUp(); waited += 100)
        juce::Thread::sleep (100);
    if (isStill (record))
        return givingUp() ? juce::String() : "The model did not stop when asked (process " + juce::String (pid) + ").";
    removeRecord (record);
    return {};
   #else
    return "Stopping the model from here is not supported on this system yet.";
   #endif
}

} // namespace cnoidal::assist
