// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the ASK page's side of talking to the model's server, against a server on this
// computer that the test scripts: one that answers properly, and ones that answer at endless
// length, redirect, trickle, go quiet or are not there. Built into CnoidalTool:
//
//   CnoidalTool assist-server                 every case (what ctest runs)
//   CnoidalTool assist-server --only <case>   one of them (the table is at the end of this file)
//
// Nothing here starts the real model, opens a window or touches the user's own folders.

#include "FakeServer.h"
#include "TestTime.h"

#include "Assist/LocalHttp.h"
#include "Assist/ModelClient.h"
#include "Assist/ModelServer.h"
#include "Assist/Session.h"
#include "Plugin/Library.h"
#include "Plugin/PluginProcessor.h"

#include <atomic>
#include <cerrno>
#include <cstdlib>

#if JUCE_MAC || JUCE_LINUX
 #include <signal.h>
 #include <fcntl.h>
 #include <grp.h>
 #include <spawn.h>
 #include <sys/file.h>
 #include <sys/resource.h>
 #include <sys/stat.h>
 #include <sys/wait.h>
 #include <unistd.h>
 extern char** environ;
#endif
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

// The address sanitizer holds freed memory back (256 MB of it) to catch a late use, so the most
// memory a process has used says nothing about what it kept: that check is left out there.
#if defined (__SANITIZE_ADDRESS__)
 #define CNOIDAL_TEST_PEAK_MEMORY 0
#elif defined (__has_feature)
 #if __has_feature (address_sanitizer)
  #define CNOIDAL_TEST_PEAK_MEMORY 0
 #endif
#endif
#ifndef CNOIDAL_TEST_PEAK_MEMORY
 #define CNOIDAL_TEST_PEAK_MEMORY (JUCE_MAC || JUCE_LINUX)
#endif

namespace cnoidal
{
int assistServerTests (const juce::StringArray& args);           // called from Tools/CnoidalTool.cpp

namespace
{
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

using test::FakeServer;

double now()                                        { return juce::Time::getMillisecondCounterHiRes(); }
juce::String ms (double t)                          { return juce::String (juce::roundToInt (t)) + " ms"; }

// setenv / unsetenv are POSIX only. Windows has _putenv_s, where an empty value removes the name,
// which reads the same to everything that looks the name up.
void setEnv (const char* name, const char* value)
{
   #if JUCE_WINDOWS
    _putenv_s (name, value);
   #else
    ::setenv (name, value, 1);
   #endif
}

void unsetEnv (const char* name)
{
   #if JUCE_WINDOWS
    _putenv_s (name, "");
   #else
    ::unsetenv (name);
   #endif
}

// A whole path to a file that is on no machine. On Windows a path needs a drive letter to be
// whole; "/nowhere/..." there makes JUCE's File fail a check of its own, and the run with it.
juce::File nowhere (const juce::String& name)
{
   #if JUCE_WINDOWS
    return juce::File ("C:\\nowhere\\" + name);
   #else
    return juce::File ("/nowhere/" + name);
   #endif
}

// A port that nothing listens on (it was free a moment ago).
int freePort()
{
    juce::StreamingSocket s;
    s.createListener (0, "127.0.0.1");
    const int p = s.getBoundPort();
    s.close();
    return p;
}

juce::String piece (const juce::String& text)       // one streamed piece of a reply, as llama.cpp sends it
{
    return "{\"choices\":[{\"index\":0,\"delta\":{\"content\":" + juce::JSON::toString (text) + "}}]}";
}

assist::ModelRequest question()
{
    assist::ModelRequest q;
    q.messages.push_back ({ "user", "Say hello." });
    q.maxTokens = 50;
    return q;
}

std::unique_ptr<assist::LocalServerClient> clientFor (int port)
{
    auto client = std::make_unique<assist::LocalServerClient> (port);
    assist::LocalServerClient::Timing t;
    t.connectMs = 1000;
    t.quietMs = 5000;
    t.totalMs = 30000;
    client->setTiming (t);
    return client;
}

// =============================================================================================
// A reply streamed as llama.cpp streams it, cut into pieces at awkward places.
void streamedReply()
{
    FakeServer server ([] (const FakeServer::Request& r, FakeServer::Conn& c)
    {
        if (r.path == "/health") { c.respond (200, "{\"status\":\"ok\"}"); return; }
        if (r.path == "/v1/models") { c.respond (200, "{\"data\":[{\"id\":\"/models/Some-Model-Q4.gguf\"}]}"); return; }
        c.startStream();
        const std::string first = ("data: " + piece ("Hello")).toStdString();
        c.chunk (first.substr (0, 10));                                         // a line across two chunks
        c.chunk (first.substr (10) + "\r\n\r\n");                               // with a Windows line end
        c.chunk (": a comment line, which is not data\n\n");
        c.data (piece (", world"));
        c.data ("{\"choices\":[{\"index\":0,\"delta\":{},\"finish_reason\":\"stop\"}],\"usage\":{\"prompt_tokens\":12,\"completion_tokens\":3}}");
        c.data ("{\"choices\":[],\"timings\":{\"cache_n\":5,\"prompt_n\":7,\"predicted_n\":3}}");
        c.data ("[DONE]");
        c.endChunks();
    });
    auto client = clientFor (server.port());

    juce::String detail;
    const bool ready = client->isReady (detail);                    // (before the message is put together, which reads `detail`)
    expect (ready && client->name().startsWith ("Some-Model-Q4"), "the server is found ready, with the name of its model (" + detail + ")");
    {
        FakeServer windows ([] (const FakeServer::Request& r, FakeServer::Conn& c)
        {
            if (r.path == "/health") { c.respond (200, "{\"status\":\"ok\"}"); return; }
            c.respond (200, "{\"data\":[{\"id\":\"C:\\\\Models\\\\Other.Model-Q8.gguf\"}]}");
        });
        auto other = clientFor (windows.port());
        juce::String said;
        const bool found = other->isReady (said);
        expect (found && other->name().startsWith ("Other.Model-Q8 at "), "and from a path with backslashes, as a server on Windows gives it (" + said + ")");
    }

    juce::StringArray seenSoFar;
    const auto reply = client->complete (question(), [&] (const juce::String& t) { seenSoFar.add (t); });
    expect (reply.ok && reply.text == "Hello, world" && seenSoFar.size() == 2 && seenSoFar[1] == "Hello, world",
            "a streamed reply is read whole: \"" + reply.text + "\"" + (reply.error.isNotEmpty() ? " (" + reply.error + ")" : juce::String()));
    expect (reply.promptTokens == 7 && reply.cachedTokens == 5 && reply.replyTokens == 3, "and so are the counts that come with it");

    const auto requests = server.requests();
    const auto& last = requests.back();
    expect (last.method == "POST" && last.path == "/v1/chat/completions" && last.headers["host"] == "127.0.0.1:" + juce::String (server.port())
                && last.headers["connection"] == "close" && last.body.contains ("Say hello.") && ! last.headers.containsKey ("authorization"),
            "the request goes to 127.0.0.1 as one POST, whole, with no key when none was given");
}

// An error from the server: its message is passed on.
void errorStatus()
{
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.respond (500, "{\"error\":{\"code\":500,\"message\":\"the grammar could not be parsed\"}}");
    });
    auto client = clientFor (server.port());
    const auto reply = client->complete (question());
    expect (! reply.ok && reply.error.contains ("500") && reply.error.contains ("the grammar could not be parsed"), "an error from the server is passed on (" + reply.error + ")");
}

// A redirect is not followed: what is asked goes to the server it was sent to, or nowhere.
void redirectNotFollowed()
{
    FakeServer elsewhere ([] (const FakeServer::Request&, FakeServer::Conn& c) { c.respond (200, "{}"); });
    const std::string location = "Location: http://127.0.0.1:" + std::to_string (elsewhere.port()) + "/v1/chat/completions\r\n";
    FakeServer server ([location] (const FakeServer::Request&, FakeServer::Conn& c) { c.respond (302, "", location); });

    auto client = clientFor (server.port());
    const auto reply = client->complete (question());
    juce::String detail;
    const bool ready = client->isReady (detail);
    assist::ModelServer::Config config;
    config.port = server.port();
    config.program = nowhere ("llama-server");
    config.pidFile = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cnoidal-no-such-run").getChildFile ("x.pid");
    const auto status = assist::ModelServer (config).check();
    expect (! reply.ok && reply.error.contains ("302") && ! ready && ! status.answers() && elsewhere.count() == 0,
            "a redirect is not followed by a request, by the readiness check or by the server check (" + juce::String (elsewhere.count()) + " requests arrived elsewhere; " + reply.error + ")");
}

// One line with no end: the client stops at its limit, soon, and says why.
void endlessLine()
{
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.startStream();
        const std::string lots (65536, 'a');
        if (! c.chunk ("data: {\"choices\":[{\"delta\":{\"content\":\"")) return;
        for (int i = 0; i < 64 * 16 && c.chunk (lots); ++i) {}                  // up to 64 MB, until the client hangs up
    });
    auto client = clientFor (server.port());
    const double start = now();
    const auto reply = client->complete (question());
    const double took = now() - start;
    expect (! reply.ok && reply.error.contains ("far longer") && took < test::timeLimit (5000.0), "a line with no end is given up on at its limit, after " + ms (took) + " (" + reply.error + ")");
}

// A reply made of ordinary lines that adds up to far more than any reply.
void replyTooLong()
{
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.startStream();
        const juce::String words = juce::String::repeatedString ("lorem ipsum ", 400);
        for (int i = 0; i < 2000 && c.data (piece (words)); ++i) {}
    });
    auto client = clientFor (server.port());
    const double start = now();
    const auto reply = client->complete (question());
    expect (! reply.ok && reply.error.contains ("far longer") && reply.text.isEmpty() && now() - start < test::timeLimit (5000.0),
            "a reply that runs to megabytes is given up on (" + reply.error + ")");
}

// A stream of lines that carry no text, sent in pieces that seldom end on a line end. Each line
// is short; all of them together are not. They used to be kept, every byte: gigabytes in seconds.
void endlessEmptyLines()
{
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.startStream();
        std::string lines;
        for (int i = 0; i < 80; ++i)
            lines += ":" + std::string (998, 'x') + "\n";                 // comment lines, which a reader passes over
        const std::string odd = lines.substr (0, 65537 - 7 * 1000);       // (pieces of 58537 bytes)
        for (int i = 0; i < 4000 && c.chunk (odd); ++i) {}                 // up to 230 MB, until the client hangs up
    });
   #if CNOIDAL_TEST_PEAK_MEMORY
    struct rusage before {};
    ::getrusage (RUSAGE_SELF, &before);
   #endif
    auto client = clientFor (server.port());
    const double start = now();
    const auto reply = client->complete (question());
    const double took = now() - start;
    expect (! reply.ok && reply.error.contains ("far longer") && took < test::timeLimit (20000.0),
            "a stream of empty lines is given up on at its limit, after " + ms (took) + " (" + reply.error + ")");
   #if CNOIDAL_TEST_PEAK_MEMORY
    struct rusage after {};
    ::getrusage (RUSAGE_SELF, &after);
   #if JUCE_MAC                                                 // (JUCE_MAC is not defined at all elsewhere, so it cannot be tested in code)
    constexpr double perMb = 1048576.0;                         // ru_maxrss is in bytes on the Mac, in kilobytes on Linux
   #else
    constexpr double perMb = 1024.0;
   #endif
    const double grewMb = (double) (after.ru_maxrss - before.ru_maxrss) / perMb;
    expect (grewMb < 32.0, "and what was read is not kept: the most memory used grew by " + juce::String (grewMb, 1) + " MB");
   #endif
}

// The server checks (is it there, is it asleep) get a few seconds and a few kilobytes.
void slowOrHugeStatus()
{
    const juce::File run = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cnoidal-no-such-run");
    for (int kind = 0; kind < 2; ++kind)
    {
        FakeServer server ([kind] (const FakeServer::Request&, FakeServer::Conn& c)
        {
            if (kind == 0)
            {
                if (! c.send ("HTTP/1.1 200 OK\r\nContent-Length: 1000000\r\n\r\n")) return;
                for (int i = 0; i < 600 && c.send ("x"); ++i) c.pause (100);    // a byte a tenth of a second, for a minute
            }
            else
            {
                const std::string huge (10 * 1024 * 1024, ' ');
                c.respond (200, "{\"status\":\"ok\"" + huge + "}");
            }
        });
        assist::ModelServer::Config config;
        config.port = server.port();
        config.program = nowhere ("llama-server");
        config.model = nowhere ("model.gguf");
        config.pidFile = run.getChildFile ("x.pid");
        assist::ModelServer model (config);
        const double start = now();
        const auto status = model.check();
        const double took = now() - start;
        const juce::String what = kind == 0 ? "a status answer trickled out a byte at a time" : "a status answer of 10 MB";
        expect (took < test::timeLimit (4500.0) && ! status.answers(), what + " is given up on after " + ms (took) + ", and the server is not taken for ready");

        auto client = clientFor (server.port());
        juce::String detail;
        const double start2 = now();
        expect (! client->isReady (detail) && now() - start2 < test::timeLimit (12000.0), "... by the readiness check too (" + ms (now() - start2) + ")");
    }
}

// A proxy named in the environment is never used for this computer.
void noProxy()
{
    FakeServer proxy ([] (const FakeServer::Request&, FakeServer::Conn& c) { c.respond (502, "{}"); });
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.startStream();
        c.data (piece ("direct"));
        c.data ("[DONE]");
        c.endChunks();
    });
    const juce::String address = "http://127.0.0.1:" + juce::String (proxy.port());
    for (const char* name : { "http_proxy", "HTTP_PROXY", "all_proxy", "ALL_PROXY" })
        setEnv (name, address.toRawUTF8());
    setEnv ("no_proxy", "");

    auto client = clientFor (server.port());
    const auto reply = client->complete (question());
    for (const char* name : { "http_proxy", "HTTP_PROXY", "all_proxy", "ALL_PROXY", "no_proxy" })
        unsetEnv (name);
    expect (reply.ok && reply.text == "direct" && proxy.count() == 0, "with a proxy named in the environment the request still goes straight to the server ("
                + juce::String (proxy.count()) + " requests reached the proxy)");
}

// CANCEL while the server is reading the request and has sent nothing back yet.
void cancelWhileWaiting()
{
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& c)
    {
        c.startStream();
        c.pause (30000);
    });
    auto client = clientFor (server.port());
    double cancelledAt = 0.0;
    std::thread canceller ([&] { juce::Thread::sleep (300); cancelledAt = now(); client->cancel(); });
    const auto reply = client->complete (question());
    const double after = now() - cancelledAt;
    canceller.join();
    expect (reply.cancelled && ! reply.ok && after < test::timeLimit (1000.0), "CANCEL while the server is silent ends the wait within " + ms (after));
}

// Nothing listening: said at once.
void nothingThere()
{
    const int port = freePort();
    auto client = clientFor (port);
    const double start = now();
    const auto reply = client->complete (question());
    expect (! reply.ok && reply.error.startsWith ("No model server answers") && now() - start < test::timeLimit (2000.0) && ! reply.error.contains ("scripts/"),
            "with nothing on the port, the request says so at once, without sending the player to a developer's script (" + reply.error + ")");
    expect (assist::LocalServerClient::portFromUrl ("http://127.0.0.1:8090") == 8090 && assist::LocalServerClient::portFromUrl ("http://localhost:9000/") == 9000
                && assist::LocalServerClient::portFromUrl ("http://example.com:8090") < 0 && assist::LocalServerClient::portFromUrl ("http://192.168.1.4:8090") < 0,
            "an address is taken only when it is this computer's");
}

// A reply that stops before the server says it has finished is not a reply, however much text
// came before; and a time-out or a broken connection is called what it is.
void incompleteReplies()
{
    struct Case { const char* what; int kind; bool ok; const char* says; };
    const Case cases[] = {
        { "a stream cut off in the middle",                      0, false, "ended before its reply was complete" },
        { "a stream that just stops, with no word that it has finished", 1, false, "ended before its reply was complete" },
        { "a stream that ends with a reason for stopping",       2, true,  "" },
        { "a stream that ends with [DONE]",                      3, true,  "" },
        { "a server that goes quiet in the middle",              4, false, "stopped answering in the middle" },
        { "a server that never begins",                          5, false, "did not begin its reply" },
    };
    for (const auto& c : cases)
    {
        const int kind = c.kind;
        FakeServer server ([kind] (const FakeServer::Request&, FakeServer::Conn& conn)
        {
            if (kind == 5) { conn.pause (30000); return; }
            if (kind == 1)                                          // no length and no chunks: the body ends when the connection does
            {
                conn.send ("HTTP/1.0 200 OK\r\nContent-Type: text/event-stream\r\n\r\n");
                conn.send (("data: " + piece ("Hel") + "\n\n").toStdString());
                return;
            }
            conn.startStream();
            conn.data (piece ("Hello"));
            if (kind == 0) return;                                  // the connection closes with the chunks unfinished
            if (kind == 4) { conn.pause (30000); return; }
            if (kind == 2) conn.data ("{\"choices\":[{\"index\":0,\"delta\":{},\"finish_reason\":\"stop\"}]}");
            if (kind == 3) conn.data ("[DONE]");
            conn.endChunks();
        });
        auto client = std::make_unique<assist::LocalServerClient> (server.port());
        assist::LocalServerClient::Timing t;
        t.quietMs = 1000;
        client->setTiming (t);
        const double start = now();
        const auto reply = client->complete (question());
        const double took = now() - start;
        const bool right = c.ok ? (reply.ok && reply.text == "Hello")
                                : (! reply.ok && reply.text.isEmpty() && reply.error.contains (c.says) && ! reply.error.startsWith ("No model server")
                                   && reply.timedOut == (kind >= 4));
        expect (right && took < test::timeLimit (4000.0), juce::String (c.what) + (c.ok ? " is a reply" : " is not taken for a reply") + " ("
                    + (reply.ok ? "\"" + reply.text + "\"" : reply.error) + ", " + ms (took) + ")");
    }

    // a time limit for the whole request, kept even while text keeps coming
    FakeServer server ([] (const FakeServer::Request&, FakeServer::Conn& conn)
    {
        conn.startStream();
        for (int i = 0; i < 200 && conn.data (piece ("more ")); ++i)
            conn.pause (100);
    });
    auto client = std::make_unique<assist::LocalServerClient> (server.port());
    auto q = question();
    q.timeLimitMs = 1500;
    const double start = now();
    const auto reply = client->complete (q);
    const double took = now() - start;
    expect (! reply.ok && reply.timedOut && reply.error.contains ("took longer than") && took > 1300.0 && took < test::timeLimit (2500.0),
            "a request that runs past its time limit is given up on then (" + reply.error + ", after " + ms (took) + ")");
}

// ---------------------------------------------------------------------------------------------
// Which server is the model's. A folder of its own for the process file, a stand-in for the
// model's program that writes down what it was started with, and no real model anywhere.
#if JUCE_MAC || JUCE_LINUX
struct Bystander                                    // some program of the user's: /bin/sleep
{
    Bystander()
    {
        char program[] = "/bin/sleep", seconds[] = "300";
        char* arguments[] = { program, seconds, nullptr };
        if (posix_spawn (&pid, program, nullptr, nullptr, arguments, environ) != 0)
            pid = 0;
    }
    ~Bystander()
    {
        int result = 0;
        if (pid > 1) { ::kill (pid, SIGKILL); ::waitpid (pid, &result, 0); }
    }
    pid_t pid = 0;
};
#endif

// What a stand-in answers to --version: the build START was tested with.
const char* const kVersion = "case \"$1\" in --version) echo \"version: 1.2.0 (build 13368, commit 0)\" >&2; exit 0 ;; esac\n";

assist::ModelServer::Config serverConfig (const juce::File& folder, int port)
{
    folder.deleteRecursively();
    folder.createDirectory();
    assist::ModelServer::Config config;
    config.program = folder.getChildFile ("llama-server");
    config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kVersion) + "echo \"$@\" > '" + folder.getChildFile ("arguments.txt").getFullPathName() + "'\nexec sleep 300\n", false, false, "\n");
    config.program.setExecutePermission (true);
    config.model = folder.getChildFile ("The-Model-Q4.gguf");
    config.model.replaceWithText ("not a model");
    config.pidFile = folder.getChildFile ("Run").getChildFile ("cnoidal-ai-server.pid");
    config.logFile = folder.getChildFile ("Run").getChildFile ("cnoidal-ai-server.log");
    config.port = port;
    return config;
}

// Something on the usual port that Cnoidal did not start: shown as such, told nothing, used only
// once the player says so.
void strangerOnPort()
{
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Stranger");
    FakeServer stranger ([] (const FakeServer::Request& r, FakeServer::Conn& c)
    {
        if (r.path == "/health") c.respond (200, "{\"status\":\"ok\"}");
        else if (r.path == "/props") c.respond (200, "{\"model_path\":\"/models/The-Model-Q4.gguf\",\"is_sleeping\":false}");
        else test::streamReply (c, "whatever it likes");
    });
    const auto config = serverConfig (folder, stranger.port());
    assist::ModelServer server (config);

    auto status = server.check();
    expect (status.state == State::stranger && ! status.canStop && ! status.answers() && server.key().isEmpty() && status.port == stranger.port(),
            "a server on the usual port that Cnoidal did not start is shown as such, even with the same model's name (state " + juce::String ((int) status.state) + ")");
    bool toldNothing = true;
    for (const auto& r : stranger.requests())
        toldNothing = toldNothing && r.method == "GET" && r.body.isEmpty() && ! r.headers.containsKey ("authorization");
    expect (toldNothing, "it is asked only whether it is there, and sent nothing");

    server.trustStranger (true);
    status = server.check();
    expect (status.state == State::ready && status.trusted && ! status.canStop && status.port == stranger.port() && server.key().isEmpty(),
            "once the player says to use it, it is used, without a key, and it cannot be stopped from here");
    folder.deleteRecursively();
}

// START with something else on the usual port: the model gets a port of its own, and a key.
void startBesideStranger()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Beside");
    FakeServer stranger ([] (const FakeServer::Request&, FakeServer::Conn& c) { c.respond (200, "{\"status\":\"ok\"}"); });
    const auto config = serverConfig (folder, stranger.port());
    assist::ModelServer server (config);

    const juce::String error = server.start();
    const auto status = server.check();
    const juce::String key = config.keyFile().loadFileAsString().trim();
    const juce::File written = folder.getChildFile ("arguments.txt");               // (a new script can take a moment to start)
    for (int waited = 0; waited < 5000 && written.getSize() == 0; waited += 20)
        juce::Thread::sleep (20);
    const juce::String arguments = written.loadFileAsString();
    expect (error.isEmpty() && status.state == State::loading && status.canStop && status.port > 0 && status.port != stranger.port(),
            "START runs the model on a port of its own (" + juce::String (status.port) + ", the usual one being " + juce::String (stranger.port()) + ")"
                + (error.isNotEmpty() ? ": " + error : juce::String()));
    expect (key.length() == 48 && key.containsOnly ("0123456789abcdef") && server.key() == key,
            "with a key nobody can guess, kept beside the process file");
    expect (arguments.contains ("--port " + juce::String (status.port)) && arguments.contains ("--api-key-file " + config.keyFile().getFullPathName())
                && ! arguments.contains (key),
            "the program is told the port and where the key is, and the key itself is not on its command line (" + arguments.trim() + ")");
    expect (stranger.count() > 0 && stranger.requests().back().method == "GET", "the server on the usual port was only asked whether it is there");
    expect (server.stop().isEmpty() && server.check().state != State::loading, "STOP ends the model on its own port");
    folder.deleteRecursively();
   #endif
}

// The process file names a running process and its port: what answers there has to take the key
// and hold the model that was started, or it is not the model's server.
void keyAndModel()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Key and model");
    const juce::String key = "00112233445566778899aabbccddeeff0011223344556677";

    struct Case { const char* what; juce::String model; bool needsKey, writeKey; bool ours; const char* says; };
    const Case cases[] = {
        { "the right key and the model that was started", "The-Model-Q4.gguf", true, true, true, "" },
        { "another model",                                 "Something-Else.gguf", true, true, false, "another model" },
        { "a server that refuses the key",                 "The-Model-Q4.gguf", true, false, false, "key" },
        { "a server that does not say which model it holds", "", false, true, false, "which model" },
    };
    for (const auto& c : cases)
    {
        const juce::String modelName = c.model, wanted = "Bearer " + key;
        const bool needsKey = c.needsKey;
        FakeServer server ([=] (const FakeServer::Request& r, FakeServer::Conn& conn)
        {
            if (r.path == "/health") { conn.respond (200, "{\"status\":\"ok\"}"); return; }
            if (needsKey && r.headers["authorization"] != wanted) { conn.respond (401, "{\"error\":{\"message\":\"Invalid API Key\"}}"); return; }
            if (r.path == "/props")
                conn.respond (200, modelName.isEmpty() ? std::string ("{\"is_sleeping\":false}")
                                                       : ("{\"model_path\":\"/some/where/" + modelName + "\",\"is_sleeping\":true}").toStdString());
            else
                test::streamReply (conn, "from the model");
        });
        const auto config = serverConfig (folder, 1);                   // the usual port is not where it is
        config.pidFile.getParentDirectory().createDirectory();
        Bystander process;
        config.pidFile.replaceWithText (assist::ModelServer::recordFor ((int) process.pid, 900, server.port()), false, false, "\n");
        if (c.writeKey)
            config.keyFile().replaceWithText (key + "\n");

        assist::ModelServer model (config);
        const auto status = model.check();
        if (c.ours)
        {
            expect (status.state == State::asleep && status.port == server.port() && status.canStop && model.key() == key,
                    juce::String ("a server with ") + c.what + " is the model's (state " + juce::String ((int) status.state) + ")");
            assist::LocalServerClient client (status.port, model.key());
            const auto reply = client.complete (question());
            expect (reply.ok && server.requests().back().headers["authorization"] == wanted, "and requests to it carry the key");
        }
        else
            expect (status.state == State::stranger && ! status.answers() && status.detail.contains (c.says) && model.key().isEmpty(),
                    juce::String ("a server with ") + c.what + " is not taken for the model's (" + status.detail + ")");
    }
    folder.deleteRecursively();
   #endif
}

// START runs a program only if it, and every folder above it, belong to this user or the system
// and nobody else can change them; and it runs it with an environment of its own.
void programChecks()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Program checks");
    const int nowhere = freePort();
    const auto mode = [] (const juce::File& f, int bits) { ::chmod (f.getFullPathName().toRawUTF8(), (mode_t) bits); };

    struct Case { const char* what; int kind; bool allowed; const char* says; };
    const Case cases[] = {
        { "a program others can change",                       0, false, "can be changed by other users" },
        { "a program in a folder others can change",           1, false, "can be changed by other users" },
        { "a link to a program others can change",             2, false, "can be changed by other users" },
        { "a link, in a folder others can change, to a program nobody else can", 3, true, "" },
        { "a program nobody else can change",                  4, true, "" },
        { "a program in a folder inside a folder others can change", 5, false, "can be changed by other users" },
        { "a program in a folder inside one where only owners may move things (as /tmp)", 6, true, "" },
        { "a program in a folder inside one the administrators' group can change (as Homebrew's Cellar)", 7, true, "" },
    };
    for (const auto& c : cases)
    {
        auto config = serverConfig (folder, nowhere);
        const juce::File real = config.program;
        if (c.kind == 0) mode (real, 0775);
        if (c.kind == 1) mode (folder, 0777);
        if (c.kind == 2 || c.kind == 3)
        {
            const juce::File links = folder.getChildFile ("links");
            links.createDirectory();
            if (c.kind == 2) mode (real, 0757);
            if (c.kind == 3) mode (links, 0777);
            config.program = links.getChildFile ("llama-server");
            ::symlink (real.getFullPathName().toRawUTF8(), config.program.getFullPathName().toRawUTF8());
        }
        if (c.kind >= 5)
        {
            const juce::File inner = folder.getChildFile ("inner");
            inner.createDirectory();
            config.program = inner.getChildFile ("llama-server");
            real.moveFileTo (config.program);
            mode (folder, c.kind == 5 ? 0777 : c.kind == 6 ? 01777 : 0775);
            if (c.kind == 7)
            {
               #if JUCE_MAC
                const struct group* admin = ::getgrnam ("admin");
               #else
                const struct group* admin = ::getgrnam ("sudo");
               #endif
                if (admin == nullptr || ::chown (folder.getFullPathName().toRawUTF8(), (uid_t) -1, admin->gr_gid) != 0)
                {
                    std::cout << "  (skipped: this account cannot give a folder to the administrators' group)" << std::endl;
                    mode (folder, 0755);
                    continue;
                }
            }
        }

        assist::ModelServer server (config);
        const auto before = server.check();
        const juce::String error = server.start();
        const auto after = server.check();
        if (c.allowed)
            expect (before.state == State::stopped && error.isEmpty() && after.state == State::loading,
                    juce::String (c.what) + " is run" + (error.isNotEmpty() ? " (" + error + ")" : juce::String()));
        else
            expect (before.state == State::failed && before.detail.contains (c.says) && error.contains (c.says) && after.state == State::failed
                        && ! config.pidFile.existsAsFile(),
                    juce::String (c.what) + " is not run, and the page says why before START is pressed (" + before.detail + ")");
        server.stop();
        mode (folder, 0755);
    }

    // the environment it gets: its own, not the host's
    {
        auto config = serverConfig (folder, nowhere);
        const juce::File seen = folder.getChildFile ("environment.txt");
        config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kVersion) + "env > '" + seen.getFullPathName() + "'\nexec sleep 300\n", false, false, "\n");
        config.program.setExecutePermission (true);
        setEnv ("CNOIDAL_TEST_SECRET", "from the host");
        assist::ModelServer server (config);
        const juce::String error = server.start();
        for (int waited = 0; waited < 5000 && seen.getSize() == 0; waited += 20)
            juce::Thread::sleep (20);
        unsetEnv ("CNOIDAL_TEST_SECRET");
        const juce::String env = seen.loadFileAsString();
        expect (error.isEmpty() && env.contains ("HOME=") && env.contains ("PATH=/usr/bin:/bin:/usr/sbin:/sbin") && env.contains ("TMPDIR=")
                    && ! env.contains ("CNOIDAL_TEST_SECRET") && ! env.contains ("CNOIDAL_USER_DIR"),
                "the program starts with an environment of its own: home, the system's commands, the temporary folder, and nothing of the host's ("
                    + (error.isNotEmpty() ? error : env.replace ("\n", "; ")) + ")");
        server.stop();
    }
    folder.deleteRecursively();
   #endif
}

// Who is using the model: a shared lock that each user holds, which the system lets go of even
// when a program is killed outright.
void leases()
{
   #if JUCE_MAC || JUCE_LINUX
    const juce::File folder = Library::userRoot().getChildFile ("Leases");
    const auto config = serverConfig (folder, freePort());
    assist::ModelServer a (config), b (config);
    expect (! a.othersUsing() && ! b.othersUsing(), "with nobody using the model, nobody else is");
    a.holdLease();
    expect (! a.othersUsing() && b.othersUsing(), "one user is not someone else to itself, and is to another");
    b.holdLease();
    expect (a.othersUsing() && b.othersUsing(), "two users each see the other");
    b.leave();
    expect (! a.othersUsing() && ! b.holdsLease(), "one leaving leaves the other alone");

    // another program holds it, and is then killed
    const juce::File marker = folder.getChildFile ("holding");
    juce::ChildProcess other;
    const bool started = other.start (juce::StringArray { juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName(),
                                                          "assist-server", "--hold-lease", config.leaseFile().getFullPathName(), marker.getFullPathName() });
    for (int waited = 0; waited < 5000 && ! marker.exists(); waited += 20)
        juce::Thread::sleep (20);
    expect (started && marker.exists() && a.othersUsing(), "another program holding a lease is seen");
    other.kill();
    other.waitForProcessToFinish (5000);
    bool gone = false;
    for (int waited = 0; waited < 3000 && ! gone; waited += 20)
    {
        gone = ! a.othersUsing();
        juce::Thread::sleep (20);
    }
    expect (gone, "and when it is killed outright its lease goes with it");
    a.leave();
    folder.deleteRecursively();
   #endif
}

// The last user to leave takes a server that START began with it; one the script began stays.
void lastOneOut()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Last one out");
    const auto config = serverConfig (folder, freePort());
    {
        assist::ModelServer a (config), b (config);
        a.holdLease();
        expect (a.start().isEmpty() && a.check().state == State::loading, "(START runs the stand-in)");
        b.holdLease();
        a.leave();
        expect (b.check().state == State::loading, "a server START began stays while someone else is using it");
        b.leave();
        expect (b.check().state != State::loading && ! config.pidFile.existsAsFile(), "and goes when the last user leaves");
    }
    {
        Bystander process;
        config.pidFile.replaceWithText (assist::ModelServer::recordFor ((int) process.pid, 900, freePort(), "script"), false, false, "\n");
        assist::ModelServer a (config);
        a.holdLease();
        a.leave();
        juce::Thread::sleep (200);
        int result = 0;
        expect (::waitpid (process.pid, &result, WNOHANG) == 0, "a server the script began belongs to whoever ran it, and stays");
    }
    folder.deleteRecursively();
   #endif
}

// A server that START began, asleep, that nobody uses any more: the next look at it stops it.
void orphans()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Orphans");
    const juce::String key = "00112233445566778899aabbccddeeff0011223344556677";
    struct Case { const char* what; bool asleep; const char* begun; bool someoneElse; bool retired; };
    const Case cases[] = {
        { "asleep, begun by START, nobody using it",   true,  "cnoidal", false, true },
        { "awake",                                      false, "cnoidal", false, false },
        { "begun by the script",                        true,  "script",  false, false },
        { "with someone still using it",               true,  "cnoidal", true,  false },
    };
    for (const auto& c : cases)
    {
        const bool asleep = c.asleep;
        FakeServer server ([asleep] (const FakeServer::Request& r, FakeServer::Conn& conn)
        {
            if (r.path == "/health") conn.respond (200, "{}");
            else conn.respond (200, juce::String ("{\"model_path\":\"/m/The-Model-Q4.gguf\",\"is_sleeping\":" + juce::String (asleep ? "true" : "false") + "}").toStdString());
        });
        const auto config = serverConfig (folder, freePort());
        config.pidFile.getParentDirectory().createDirectory();
        Bystander process;
        config.pidFile.replaceWithText (assist::ModelServer::recordFor ((int) process.pid, 900, server.port(), c.begun), false, false, "\n");
        config.keyFile().replaceWithText (key + "\n");
        assist::ModelServer other (config);
        if (c.someoneElse)
            other.holdLease();

        assist::ModelServer looking (config);
        const auto status = looking.check();
        const bool retired = looking.retireIfOrphaned (status);
        int result = 0;
        bool ended = false;
        for (int waited = 0; waited < 2000 && ! ended; waited += 20)
        {
            ended = ::waitpid (process.pid, &result, WNOHANG) == process.pid;
            if (! ended) juce::Thread::sleep (20);
        }
        if (ended) process.pid = 0;
        expect (status.state == (asleep ? State::asleep : State::ready) && retired == c.retired && ended == c.retired,
                juce::String ("a server ") + c.what + (c.retired ? " is stopped" : " is left alone"));
        other.leave();
    }
    folder.deleteRecursively();
   #endif
}

// ---------------------------------------------------------------------------------------------
// The conversation's own thread, against a model's server that the test scripts: STOP reaches
// the reading that follows START, and an earlier CANCEL does not call off a later START's reading.
#if JUCE_MAC || JUCE_LINUX
struct ScriptedModel
{
    explicit ScriptedModel (const juce::File& folder)
        : server ([this] (const FakeServer::Request& r, FakeServer::Conn& c) { answer (r, c); }),
          config (serverConfig (folder, freePort()))
    {
        config.pidFile.getParentDirectory().createDirectory();
        config.pidFile.replaceWithText (assist::ModelServer::recordFor ((int) process.pid, 900, server.port(), "cnoidal"), false, false, "\n");
        config.keyFile().replaceWithText (key + "\n");
    }

    void answer (const FakeServer::Request& r, FakeServer::Conn& c)
    {
        if (r.path == "/health") { c.respond (200, "{}"); return; }
        if (r.headers["authorization"] != "Bearer " + key) { c.respond (401, "{}"); return; }
        if (r.path == "/props")
        {
            const juce::String props = juce::String ("{\"model_path\":\"/m/The-Model-Q4.gguf\",\"is_sleeping\":") + (asleep.load() ? "true" : "false") + "}";
            c.respond (200, props.toStdString());
            return;
        }
        // llama-server's slot save and restore: a file of that name, if it was saved
        if (r.path.startsWith ("/slots/0?action="))
        {
            const bool save = r.path.endsWith ("=save");
            const juce::String file = juce::JSON::parse (r.body).getProperty ("filename", "").toString();
            const juce::ScopedLock sl (savedLock);
            if (save)
            {
                ++saves;
                saved = file;
                c.respond (200, "{\"id_slot\":0,\"n_saved\":13433}");
            }
            else
            {
                ++restores;
                if (file.isNotEmpty() && file == saved)
                {
                    asleep.store (false);                   // (putting a read back wakes a sleeping model, as loading it does)
                    c.respond (200, "{\"id_slot\":0,\"n_restored\":13433}");
                }
                else
                {
                    c.respond (400, "{\"error\":{\"code\":400,\"message\":\"Unable to restore slot\"}}");
                }
            }
            return;
        }
        const bool reading = r.body.contains ("Reply with the single word");
        if (reading) ++readings;
        else ++requests;
        asleep.store (false);
        c.pause (reading ? readingMs.load() : requestMs.load());
        test::streamReply (c, reading ? "ready" : "{\"start\": \"Init\"}");
    }

    int posts() const                                   { return readings.load() + requests.load(); }
    juce::String savedName() const                      { const juce::ScopedLock sl (savedLock); return saved; }
    void forget()                                       { const juce::ScopedLock sl (savedLock); saved.clear(); }

    const juce::String key = "00112233445566778899aabbccddeeff0011223344556677";
    std::atomic<int> readingMs { 0 }, requestMs { 0 }, readings { 0 }, requests { 0 };
    std::atomic<int> saves { 0 }, restores { 0 };
    std::atomic<bool> asleep { false };
    juce::CriticalSection savedLock;
    juce::String saved;                                 // the name of the read the server holds in a file
    Bystander process;                                  // stands for the model's process: the record names it
    FakeServer server;
    assist::ModelServer::Config config;
};
#endif

void pumpFor (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

// Waits up to `ms` for `done`, a limit stretched for a slow build like every other limit here: a
// session that reads the factory sounds first can take longer than 15 s on a sanitizer build that
// shares the machine.
bool waitFor (const std::function<bool()>& done, int ms)
{
    for (double waited = 0.0; waited < test::timeLimit ((double) ms); waited += 10.0)
    {
        if (done()) return true;
        pumpFor (10);
    }
    return done();
}

void sessionCancels()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    using Kind = assist::Session::Entry::Kind;
    CnoidalProcessor proc;                              // (for the factory sounds the conversation starts from)
    const juce::File folder = Library::userRoot().getChildFile ("Session cancels");

    // STOP while the model reads the reference after START
    {
        ScriptedModel model (folder);
        model.readingMs = 20000;
        assist::Session session (proc.presets);
        session.useForTests (nullptr, model.config);
        session.watchModel (true);
        session.startModel();
        // (the page says it is reading a moment before the request reaches the server)
        const bool reading = waitFor ([&] { return session.view().modelReading && model.readings.load() == 1; }, 10000);
        expect (reading, "(START finds the model ready and has it read the reference)");
        const double pressed = now();
        session.stopModel();
        const bool done = waitFor ([&] { return session.isIdle() && session.view().model.state != State::ready; }, 15000);
        const double took = now() - pressed;
        expect (done && took < test::timeLimit (3000.0), "STOP while the model reads the reference after START ends it within " + ms (took));
    }

    // a CANCEL, then START: the start's reading is not called off by the old CANCEL
    {
        ScriptedModel model (folder);
        model.requestMs = 20000;
        assist::Session session (proc.presets);
        session.useForTests (nullptr, model.config);
        session.ask ("warm pad", assist::Session::Mode::newSound, assist::Sound());
        expect (waitFor ([&] { return model.requests.load() == 1; }, 10000), "(a request reaches the model, which takes its time)");
        session.cancel();
        expect (waitFor ([&] { return ! session.view().busy; }, 3000) && session.view().log.back().kind == Kind::note, "(and is cancelled)");
        // (the request had the model read the reference, and that read was kept: START puts it back)
        const int readingsBefore = model.readings.load() + model.restores.load();
        session.startModel();
        const bool done = waitFor ([&] { return session.isIdle(); }, 10000);
        bool complained = false;
        for (const auto& e : session.view().log)
            complained = complained || (e.kind == Kind::error && e.text.contains ("Cancelled"));
        const int readings = model.readings.load() + model.restores.load() - readingsBefore;
        expect (done && readings == 1 && ! complained,
                "START after a CANCEL has the model read the reference all the same, or put its saved read back (" + juce::String (readings) + " readings)");
    }
    folder.deleteRecursively();
   #endif
}

// The model's read of the reference is kept in a file once START has had it read, and the next
// START, or the request that wakes a sleeping model, puts it back from that file instead of
// having the model read it again (tens of seconds).
void savedReads()
{
   #if JUCE_MAC || JUCE_LINUX
    CnoidalProcessor proc;                              // (for the factory sounds the conversation starts from)
    const juce::File folder = Library::userRoot().getChildFile ("Saved reads");

    // (Each stand-in server writes its program and model files anew. Their times are part of the
    // saved read's name, as a new model or program must not get an old read: kept the same here.)
    const auto sameFiles = [] (ScriptedModel& model)
    {
        const juce::Time then (2026, 0, 1, 12, 0);
        model.config.model.setLastModificationTime (then);
        model.config.program.setLastModificationTime (then);
    };

    // START against a model's server that holds a saved read of this name (none: empty)
    struct Started { bool done; int readings, restores, saves; juce::String saved; };
    const auto start = [&] (const juce::String& holding)
    {
        ScriptedModel model (folder);
        sameFiles (model);
        {
            const juce::ScopedLock sl (model.savedLock);
            model.saved = holding;
        }
        assist::Session session (proc.presets);
        session.useForTests (nullptr, model.config);
        session.watchModel (true);
        session.startModel();
        const bool done = waitFor ([&] { return model.restores.load() == 1 && session.isIdle(); }, 15000);
        return Started { done, model.readings.load(), model.restores.load(), model.saves.load(), model.savedName() };
    };

    const Started first = start ({});
    expect (first.done && first.readings == 1 && first.saves == 1 && first.saved.startsWith ("cnoidal-read-") && first.saved.endsWith (".bin"),
            "the first START finds no saved read, has the model read the reference, then keeps that read in a file (" + first.saved + ")");
    const Started second = start (first.saved);
    expect (second.done && second.readings == 0 && second.saves == 0, "the next START puts the saved read back instead of reading again");
    const Started other = start ("cnoidal-read-0123abcd.bin");
    expect (other.done && other.readings == 1 && other.saves == 1 && other.saved == first.saved,
            "a saved read of another reference, model or program is not put back: the model reads, and the read is kept under its own name");

    // a model that has slept: the request that wakes it puts the read back too
    {
        ScriptedModel model (folder);
        sameFiles (model);
        {
            const juce::ScopedLock sl (model.savedLock);
            model.saved = first.saved;
        }
        model.asleep.store (true);
        assist::Session session (proc.presets);
        session.useForTests (nullptr, model.config);
        session.ask ("warm pad", assist::Session::Mode::newSound, assist::Sound());
        const bool asked = waitFor ([&] { return model.requests.load() >= 1; }, 15000);
        session.cancel();
        waitFor ([&] { return session.isIdle(); }, 15000);
        expect (asked && model.restores.load() == 1 && model.readings.load() == 0, "a request that finds the model asleep has the saved read put back, not read again");
    }
    folder.deleteRecursively();
   #endif
}

// A server that hangs up while a long request is still being sent: the request fails, and the
// program goes on. (Before, this raised SIGPIPE and ended the whole program, which for the
// plug-in is the host.)
void serverHangsUp()
{
    juce::StreamingSocket listener;
    listener.createListener (0, "127.0.0.1");
    std::atomic<bool> done { false };
    std::thread rude ([&]
    {
        while (! done.load())
            if (listener.waitUntilReady (true, 50) == 1)
                if (std::unique_ptr<juce::StreamingSocket> s { listener.waitForNextConnection() })
                    s->close();                                         // hangs up at once, reading nothing
    });

    auto client = clientFor (listener.getBoundPort());
    assist::ModelRequest q = question();
    q.messages.push_back ({ "user", juce::String::repeatedString ("a long request ", 600000) });     // about 9 MB to send
    const auto reply = client->complete (q);
    done.store (true);
    rude.join();
    listener.close();
    expect (! reply.ok && reply.error.isNotEmpty(), "a server that hangs up in the middle of a request is reported, and the program goes on (" + reply.error + ")");
}

// START asks the program which build of llama.cpp it is, and refuses one older than the build it
// was tried with, in the version format of llama.cpp 1.0 and later and in the one before it.
void programVersion()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Program version");
    struct Case { const char* what; const char* says; bool runs; const char* build = ""; };
    const Case cases[] = {
        { "an older build",                       "version: 1.0.0 (build 9000, commit abc)",  false, "build 9000" },
        { "the build it was tried with",          "version: 1.2.0 (build 13368, commit abc)", true },
        { "a newer build",                        "version: 2.0.0 (build 20000, commit abc)", true },
        { "an older build that says it the old way", "version: 4000 (abc1234)",               false, "build 4000" },
        { "a program that does not say",          "",                                          true },
        { "a version without a build",            "version: 3.1.4",                            true },
    };
    for (const auto& c : cases)
    {
        auto config = serverConfig (folder, freePort());
        config.program.replaceWithText ("#!/bin/sh\ncase \"$1\" in --version) echo \"" + juce::String (c.says) + "\" >&2; exit 0 ;; esac\nexec sleep 300\n", false, false, "\n");
        config.program.setExecutePermission (true);
        assist::ModelServer server (config);
        const juce::String error = server.start();
        const auto status = server.check();
        if (c.runs)
            expect (error.isEmpty() && status.state == State::loading, juce::String (c.what) + " is run" + (error.isNotEmpty() ? " (" + error + ")" : juce::String()));
        else
            expect (error.contains (c.build) && error.contains ("13368") && status.state != State::loading && ! config.pidFile.existsAsFile(),
                    juce::String (c.what) + " is refused, and START says why (" + error + ")");
        server.stop();
    }
    folder.deleteRecursively();
   #endif
}

// The end of the server's log, shown when the server ends by itself, is whatever it wrote, which
// need not be text. A last line of blanks and a stray byte used to end the host (trim() on it
// copied (size_t) -1 bytes). Now such a server is shown as ended, like any other.
void logTailNotText()
{
   #if JUCE_MAC || JUCE_LINUX
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Log tail");
    for (const char* tail : { "\\040\\211", "\\040\\240\\240\\040", "\\011\\200", "error: \\342\\202" })
    {
        auto config = serverConfig (folder, freePort());
        config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kVersion) + "echo 'loading'\nprintf '" + juce::String (tail) + "\\n'\nexit 3\n", false, false, "\n");
        config.program.setExecutePermission (true);
        assist::ModelServer server (config);
        const juce::String error = server.start();
        auto status = server.check();
        for (double waited = 0; waited < test::timeLimit (10000.0) && status.state == State::loading; waited += 50)
        {
            juce::Thread::sleep (50);
            status = server.check();
        }
        expect (error.isEmpty() && status.state != State::loading,
                "a server whose log ends in bytes that are not text (" + juce::String (tail) + ") is shown as ended (state "
                + juce::String ((int) status.state) + ", " + status.detail + ")");
    }
    folder.deleteRecursively();
   #endif
}

// Two STARTs at the same moment (two windows, or a window and the script): one server, the one
// the process file names. (Before, both began one, and the first was recorded nowhere.)
void twoStarts()
{
   #if JUCE_MAC || JUCE_LINUX
    const juce::File folder = Library::userRoot().getChildFile ("Two starts");
    auto config = serverConfig (folder, freePort());
    const juce::File began = folder.getChildFile ("began.txt");
    config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kVersion) + "echo $$ >> '" + began.getFullPathName() + "'\nexec sleep 300\n", false, false, "\n");
    config.program.setExecutePermission (true);
    assist::ModelServer a (config), b (config);
    juce::String errorA, errorB;
    std::atomic<bool> go { false };
    std::thread other ([&] { while (! go.load()) {} errorB = b.start(); });
    go.store (true);
    errorA = a.start();
    other.join();
    for (int waited = 0; waited < 5000 && began.getSize() == 0; waited += 20)
        juce::Thread::sleep (20);
    juce::Thread::sleep (300);                                          // (a second stand-in would have written its number by now)
    juce::StringArray pids;
    pids.addLines (began.loadFileAsString());
    pids.removeEmptyStrings();
    const int recorded = juce::StringArray::fromLines (config.pidFile.loadFileAsString())[0].getIntValue();
    expect (errorA.isEmpty() && errorB.isEmpty() && pids.size() == 1 && pids[0].getIntValue() == recorded,
            "two STARTs at the same moment begin one server, the one on record (" + juce::String (pids.size()) + " began)");
    a.stop();
    for (const auto& p : pids)
        if (p.getIntValue() > 1 && p.getIntValue() != recorded)
            ::kill ((pid_t) p.getIntValue(), SIGKILL);                  // (one nothing knows about)
    a.check();
    folder.deleteRecursively();
   #endif
}

// A server this program started and something else stopped (STOP in another program, the script,
// or a crash) is collected, and does not stay in the system's table as an ended process.
void serverCollected()
{
   #if JUCE_MAC || JUCE_LINUX
    const juce::File folder = Library::userRoot().getChildFile ("Collected");
    const auto config = serverConfig (folder, freePort());
    assist::ModelServer server (config);
    expect (server.start().isEmpty(), "(START runs the stand-in)");
    const pid_t pid = (pid_t) juce::StringArray::fromLines (config.pidFile.loadFileAsString())[0].getIntValue();
    ::kill (pid, SIGTERM);                                              // stopped from elsewhere, which removes the record
    config.pidFile.deleteFile();
    bool collected = false;
    for (int waited = 0; waited < 3000 && ! collected; waited += 50)
    {
        server.check();
        collected = pid > 1 && ::kill (pid, 0) != 0 && errno == ESRCH;
        if (! collected) juce::Thread::sleep (50);
    }
    expect (collected, "a server START began and something else stopped is collected by the next look");
    folder.deleteRecursively();
   #endif
}

// A server the player chose to use (USE IT) is used while it is that server: something else that
// takes the port, saying it holds another model, is a stranger again.
void trustedServerChanges()
{
    using State = assist::ModelServer::State;
    const juce::File folder = Library::userRoot().getChildFile ("Trusted server");
    std::atomic<int> which { 0 };
    FakeServer stranger ([&which] (const FakeServer::Request& r, FakeServer::Conn& c)
    {
        if (r.path == "/health") c.respond (200, "{\"status\":\"ok\"}");
        else if (r.path == "/props") c.respond (200, which.load() == 0 ? "{\"model_path\":\"/models/Theirs.gguf\",\"is_sleeping\":false}"
                                                                       : "{\"model_path\":\"/models/Another.gguf\",\"is_sleeping\":false}");
        else test::streamReply (c, "whatever it likes");
    });
    const auto config = serverConfig (folder, stranger.port());
    assist::ModelServer server (config);
    expect (server.check().state == State::stranger, "(a stranger on the usual port)");
    server.trustStranger (true);
    auto first = server.check(), second = server.check();
    expect (first.state == State::ready && first.trusted && second.state == State::ready && second.trusted, "once chosen, it is used while it is the same");
    which.store (1);
    const auto swapped = server.check();
    which.store (0);
    const auto after = server.check();
    expect (swapped.state == State::stranger && ! swapped.trusted && after.state == State::stranger && ! after.trusted,
            "one that says it holds another model is a stranger again, until the player chooses again");
    folder.deleteRecursively();
}

// The process file is believed only from a folder of the user's that nobody else can write to:
// one somebody else could have put there names no server, and STOP signals nothing.
void recordFolderChecked()
{
   #if JUCE_MAC || JUCE_LINUX
    const juce::File folder = Library::userRoot().getChildFile ("Record folder");
    const auto config = serverConfig (folder, 1);
    const juce::File run = config.pidFile.getParentDirectory();
    run.createDirectory();
    Bystander process;
    config.pidFile.replaceWithText (assist::ModelServer::recordFor ((int) process.pid, 900, freePort(), "cnoidal"), false, false, "\n");

    ::chmod (run.getFullPathName().toRawUTF8(), 0707);                  // (others may write; the group may not)
    assist::ModelServer server (config);
    const auto open = server.check();
    server.stop();
    server.leave();
    juce::Thread::sleep (200);
    int result = 0;
    expect (open.pid == 0 && ! open.canStop && ::waitpid (process.pid, &result, WNOHANG) == 0,
            "a record in a folder others can write to names no server, and nothing is signalled");

    ::chmod (run.getFullPathName().toRawUTF8(), 0700);
    const auto own = server.check();
    expect (own.pid == (int) process.pid && own.canStop, "the same record in a folder of the user's own does");
    folder.deleteRecursively();
   #endif
}

// A server that accepts a request and then stops reading it: CANCEL still ends the request at
// once. (It was written to a socket that waits for room for all of a piece, out of reach of
// CANCEL and of the time limits.)
void serverStopsReading()
{
    juce::StreamingSocket listener;
    listener.createListener (0, "127.0.0.1");
    std::atomic<bool> done { false }, connected { false };
    std::thread deaf ([&]
    {
        std::unique_ptr<juce::StreamingSocket> held;
        for (const double until = now() + test::timeLimit (8000.0); ! done.load() && now() < until;)
        {
            if (held == nullptr && listener.waitUntilReady (true, 50) == 1)
            {
                held.reset (listener.waitForNextConnection());              // and never reads from it
                connected.store (held != nullptr);
            }
            else
                juce::Thread::sleep (20);
        }
    });

    auto client = clientFor (listener.getBoundPort());
    assist::ModelRequest q = question();
    q.messages.push_back ({ "user", juce::String::repeatedString ("a long request ", 1000000) });    // about 15 MB, more than the system holds for it
    // CANCEL comes once the request is being sent (the server has the connection) and has filled
    // what the system holds for it. Turning 15 MB into JSON comes before that, and under a
    // sanitizer it takes seconds: a CANCEL at a fixed time came during it, and timed that instead.
    double cancelledAt = 0.0;
    std::thread canceller ([&]
    {
        for (const double until = now() + test::timeLimit (8000.0); ! connected.load() && now() < until;)
            juce::Thread::sleep (5);
        juce::Thread::sleep (300);
        cancelledAt = now();
        client->cancel();
    });
    const auto reply = client->complete (q);
    const double after = now() - cancelledAt;
    canceller.join();
    const bool wasSending = connected.load();
    done.store (true);
    deaf.join();
    listener.close();
    expect (wasSending && reply.cancelled && after < test::timeLimit (1000.0),
            "CANCEL while a request is being sent to a server that has stopped reading ends it within " + ms (after)
                + (wasSending ? juce::String() : juce::String (" (the request was never being sent)")));
}

// STOP waiting for a model that does not stop gives up as soon as the window closes, so that
// closing does not hold up the host.
void stopGivesUp()
{
   #if JUCE_MAC || JUCE_LINUX
    const juce::File folder = Library::userRoot().getChildFile ("Stop gives up");
    auto config = serverConfig (folder, freePort());
    config.program.replaceWithText ("#!/bin/sh\n" + juce::String (kVersion) + "trap '' TERM\nexec sleep 300\n", false, false, "\n");
    config.program.setExecutePermission (true);
    assist::ModelServer server (config);
    expect (server.start().isEmpty(), "(START runs a stand-in that does not stop when asked)");
    juce::Thread::sleep (200);                                          // (until it has said it will not stop)
    const pid_t pid = (pid_t) juce::StringArray::fromLines (config.pidFile.loadFileAsString())[0].getIntValue();
    std::atomic<bool> closing { false };
    server.giveUpWhen ([&closing] { return closing.load(); });
    double closedAt = 0.0;
    std::thread closer ([&] { juce::Thread::sleep (400); closedAt = now(); closing.store (true); });
    server.stop();
    const double after = now() - closedAt;
    closer.join();
    expect (after < test::timeLimit (600.0), "a STOP that waits for a model that does not stop gives up when the window closes (after " + ms (after) + ")");
    if (pid > 1)
        ::kill (pid, SIGKILL);
    server.giveUpWhen ({});
    server.check();
    folder.deleteRecursively();
   #endif
}

// The HTTP reader on its own: framings, limits and broken answers.
void httpReader()
{
    struct Case { const char* what; std::string answer; bool ok; juce::String body; };
    const Case cases[] = {
        { "a body of known length",   "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello", true, "hello" },
        { "a chunked body",           "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nhel\r\n2;x=y\r\nlo\r\n0\r\n\r\n", true, "hello" },
        { "a body that ends when the connection does", "HTTP/1.0 200 OK\r\n\r\nhello", true, "hello" },
        { "a body shorter than it says", "HTTP/1.1 200 OK\r\nContent-Length: 50\r\n\r\nhello", false, {} },
        { "a chunk cut short",        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n10\r\nhel", false, {} },
        { "a chunk size that is not a number", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\nhello\r\n0\r\n\r\n", false, {} },
        { "an answer that is not HTTP", "SSH-2.0-OpenSSH\r\n\r\n", false, {} },
        { "headers with no end",      "HTTP/1.1 200 OK\r\nX: " + std::string (200000, 'y'), false, {} },
        // bytes that are not text (each of these ended the program before they were checked)
        { "a status line that is not text", " \x89\n", false, {} },
        { "a status line cut inside a character", "HTTP/1.1 200 OK \xe2\x82\r\n\r\n", false, {} },
        { "a header that is not text", "HTTP/1.1 200 OK\r\nX: \xa0\r\nContent-Length: 5\r\n\r\nhello", false, {} },
        { "a header with a zero byte", std::string ("HTTP/1.1 200 OK\r\nX: a\0b\r\nContent-Length: 5\r\n\r\nhello", 51), false, {} },
        { "a chunk size that is not text", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n\xf0\r\nhello\r\n0\r\n\r\n", false, {} },
        { "a body with a damaged character", "HTTP/1.1 200 OK\r\nContent-Length: 6\r\n\r\nhel\xe2lo", true, "hel?lo" },
        { "a body that ends inside a character", "HTTP/1.1 200 OK\r\nContent-Length: 7\r\n\r\nhello\xf0\x9f", true, "hello??" },
    };
    for (const auto& c : cases)
    {
        const std::string answer = c.answer;
        FakeServer server ([answer] (const FakeServer::Request&, FakeServer::Conn& conn) { conn.send (answer); });
        assist::LocalHttp::Limits limits;
        limits.quietMs = 2000;
        assist::LocalHttp http (server.port(), limits);
        juce::String body;
        const bool ok = http.send ("GET", "/x") && http.readAll (body);
        expect (ok == c.ok && (! ok || body == c.body), juce::String (c.what) + (c.ok ? " is read" : " is refused") + (ok ? ": \"" + body + "\"" : ": " + http.describe()));
    }
}

// =============================================================================================
struct Case
{
    const char* name;
    void (*run)();
    bool needsStart = false;            // starts the model's program, which Windows cannot do yet
};

const Case cases[] = {
    { "http-reader",          httpReader },
    { "streamed-reply",       streamedReply },
    { "error-status",         errorStatus },
    { "redirect-not-followed", redirectNotFollowed },
    { "endless-line",         endlessLine },
    { "reply-too-long",       replyTooLong },
    { "endless-empty-lines",  endlessEmptyLines },
    { "slow-or-huge-status",  slowOrHugeStatus },
    { "no-proxy",             noProxy },
    { "cancel-while-waiting", cancelWhileWaiting },
    { "nothing-there",        nothingThere },
    { "server-hangs-up",      serverHangsUp },
    { "incomplete-replies",   incompleteReplies },
    { "stranger-on-port",     strangerOnPort },
    { "start-beside-stranger", startBesideStranger, true },
    { "key-and-model",        keyAndModel, true },
    { "program-checks",       programChecks, true },
    { "program-version",      programVersion, true },
    { "leases",               leases, true },
    { "last-one-out",         lastOneOut, true },
    { "orphans",              orphans, true },
    { "session-cancels",      sessionCancels, true },
    { "two-starts",           twoStarts, true },
    { "log-tail-not-text",    logTailNotText, true },
    { "server-collected",     serverCollected, true },
    { "trusted-server-changes", trustedServerChanges },
    { "record-folder-checked", recordFolderChecked, true },
    { "server-stops-reading", serverStopsReading },
    { "stop-gives-up",        stopGivesUp, true },
    { "saved-reads",          savedReads, true },
};
} // namespace

int assistServerTests (const juce::StringArray& args)
{
    // (for the lease test: another program that holds a lease until it is killed)
    if (const int at = args.indexOf ("--hold-lease"); at >= 0)
    {
       #if JUCE_MAC || JUCE_LINUX
        const int handle = ::open (args[at + 1].toRawUTF8(), O_RDWR | O_CREAT, 0600);
        if (handle < 0 || ::flock (handle, LOCK_SH) != 0)
            return 1;
        juce::File (args[at + 2]).create();
        juce::Thread::sleep (60000);
       #endif
        return 0;
    }

    const int onlyAt = args.indexOf ("--only");
    const juce::String only = onlyAt >= 0 ? args[onlyAt + 1] : juce::String();
    bool found = only.isEmpty();
    for (const auto& c : cases)
    {
        if (only.isNotEmpty() && only != c.name) continue;
        found = true;
        if (c.needsStart && ! assist::ModelServer::canStart())
        {
            std::cout << "SKIP  " << c.name << ": this system cannot start the model's program" << std::endl;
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
    std::cout << checks << " checks, " << failures << " failed" << std::endl;
    return failures == 0 ? 0 : 1;
}

} // namespace cnoidal
