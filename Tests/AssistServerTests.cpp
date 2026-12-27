// Cnoidal - the ASK page's side of talking to the model's server, against a server on this
// computer that the test scripts: one that answers properly, and ones that answer at endless
// length, redirect, trickle, go quiet or are not there. Built into CnoidalTool:
//
//   CnoidalTool assist-server                 every case (what ctest runs)
//   CnoidalTool assist-server --only <case>   one of them (the table is at the end of this file)
//
// Nothing here starts the real model, opens a window or touches the user's own folders.

#include "Assist/LocalHttp.h"
#include "Assist/ModelClient.h"
#include "Assist/ModelServer.h"
#include "Plugin/Library.h"

#include <cstdlib>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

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

double now()                                        { return juce::Time::getMillisecondCounterHiRes(); }
juce::String ms (double t)                          { return juce::String (juce::roundToInt (t)) + " ms"; }

// ---------------------------------------------------------------------------------------------
// A server on this computer, on a free port, that answers each request the way a case says.
class FakeServer
{
public:
    struct Request
    {
        juce::String method, path, body;
        juce::StringPairArray headers;              // names in lower case
    };

    // One connection, from the server's side.
    struct Conn
    {
        juce::StreamingSocket& socket;
        const std::atomic<bool>& stopping;

        bool send (const std::string& bytes)        // false once the other end has gone
        {
            for (size_t sent = 0; sent < bytes.size();)
            {
                if (stopping.load()) return false;
                const int ready = socket.waitUntilReady (false, 50);
                if (ready < 0) return false;
                if (ready == 0) continue;
                const int n = socket.write (bytes.data() + sent, (int) juce::jmin<size_t> (bytes.size() - sent, 65536));
                if (n <= 0) return false;
                sent += (size_t) n;
            }
            return true;
        }
        void pause (int milliseconds)
        {
            for (int waited = 0; waited < milliseconds && ! stopping.load(); waited += 10)
                juce::Thread::sleep (10);
        }
        bool respond (int status, const std::string& body, const std::string& extraHeaders = {})
        {
            return send ("HTTP/1.1 " + std::to_string (status) + " Whatever\r\nContent-Type: application/json\r\nContent-Length: "
                         + std::to_string (body.size()) + "\r\n" + extraHeaders + "\r\n" + body);
        }
        bool startStream()                          { return send ("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nTransfer-Encoding: chunked\r\n\r\n"); }
        bool chunk (const std::string& text)        { return text.empty() || send (juce::String::toHexString ((int) text.size()).toStdString() + "\r\n" + text + "\r\n"); }
        bool endChunks()                            { return send ("0\r\n\r\n"); }
        bool data (const juce::String& json)        { return chunk ("data: " + json.toStdString() + "\n\n"); }
    };

    using Handler = std::function<void (const Request&, Conn&)>;

    explicit FakeServer (Handler h) : handler (std::move (h))
    {
        if (listener.createListener (0, "127.0.0.1"))
            thread = std::thread ([this] { listen(); });
    }

    ~FakeServer()
    {
        stopping.store (true);
        if (thread.joinable()) thread.join();
        listener.close();
        for (auto& w : workers) w.join();
    }

    int port() const                                { return listener.getBoundPort(); }
    int count() const                               { const std::lock_guard<std::mutex> g (m); return (int) seen.size(); }
    std::vector<Request> requests() const           { const std::lock_guard<std::mutex> g (m); return seen; }

private:
    void listen()
    {
        while (! stopping.load())
        {
            if (listener.waitUntilReady (true, 50) != 1)
                continue;
            if (auto* s = listener.waitForNextConnection())
            {
                const std::lock_guard<std::mutex> g (m);
                workers.emplace_back ([this, s] { serve (std::unique_ptr<juce::StreamingSocket> (s)); });
            }
        }
    }

    void serve (std::unique_ptr<juce::StreamingSocket> socket)
    {
        // the request: headers up to the blank line, then as much body as Content-Length says
        std::string in;
        size_t headEnd = std::string::npos;
        const double until = now() + 5000.0;
        while (headEnd == std::string::npos && now() < until && ! stopping.load() && in.size() < 4 * 1024 * 1024)
        {
            if (socket->waitUntilReady (true, 50) != 1) continue;
            char piece[16384];
            const int n = socket->read (piece, (int) sizeof (piece), false);
            if (n <= 0) return;
            in.append (piece, (size_t) n);
            headEnd = in.find ("\r\n\r\n");
        }
        if (headEnd == std::string::npos)
            return;

        Request r;
        const juce::StringArray lines = juce::StringArray::fromLines (juce::String (in.substr (0, headEnd)));
        r.method = lines[0].upToFirstOccurrenceOf (" ", false, false);
        r.path = lines[0].fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false);
        for (int i = 1; i < lines.size(); ++i)
            r.headers.set (lines[i].upToFirstOccurrenceOf (":", false, false).trim().toLowerCase(), lines[i].fromFirstOccurrenceOf (":", false, false).trim());
        const size_t length = (size_t) r.headers.getValue ("content-length", "0").getLargeIntValue();
        while (in.size() - (headEnd + 4) < length && now() < until && ! stopping.load())
        {
            if (socket->waitUntilReady (true, 50) != 1) continue;
            char piece[16384];
            const int n = socket->read (piece, (int) sizeof (piece), false);
            if (n <= 0) break;
            in.append (piece, (size_t) n);
        }
        r.body = juce::String::fromUTF8 (in.data() + headEnd + 4, (int) juce::jmin (length, in.size() - (headEnd + 4)));
        {
            const std::lock_guard<std::mutex> g (m);
            seen.push_back (r);
        }
        Conn conn { *socket, stopping };
        handler (r, conn);
        socket->close();
    }

    Handler handler;
    juce::StreamingSocket listener;
    std::thread thread;
    std::vector<std::thread> workers;
    mutable std::mutex m;
    std::vector<Request> seen;
    std::atomic<bool> stopping { false };
};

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
    expect (client->isReady (detail) && client->name().startsWith ("Some-Model-Q4"), "the server is found ready, with the name of its model (" + detail + ")");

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
    config.program = juce::File ("/nowhere/llama-server");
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
    expect (! reply.ok && reply.error.contains ("far longer") && took < 5000.0, "a line with no end is given up on at its limit, after " + ms (took) + " (" + reply.error + ")");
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
    expect (! reply.ok && reply.error.contains ("far longer") && reply.text.isEmpty() && now() - start < 5000.0,
            "a reply that runs to megabytes is given up on (" + reply.error + ")");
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
        config.program = juce::File ("/nowhere/llama-server");
        config.model = juce::File ("/nowhere/model.gguf");
        config.pidFile = run.getChildFile ("x.pid");
        assist::ModelServer model (config);
        const double start = now();
        const auto status = model.check();
        const double took = now() - start;
        const juce::String what = kind == 0 ? "a status answer trickled out a byte at a time" : "a status answer of 10 MB";
        expect (took < 4500.0 && ! status.answers(), what + " is given up on after " + ms (took) + ", and the server is not taken for ready");

        auto client = clientFor (server.port());
        juce::String detail;
        const double start2 = now();
        expect (! client->isReady (detail) && now() - start2 < 12000.0, "... by the readiness check too (" + ms (now() - start2) + ")");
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
        ::setenv (name, address.toRawUTF8(), 1);
    ::setenv ("no_proxy", "", 1);

    auto client = clientFor (server.port());
    const auto reply = client->complete (question());
    for (const char* name : { "http_proxy", "HTTP_PROXY", "all_proxy", "ALL_PROXY", "no_proxy" })
        ::unsetenv (name);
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
    expect (reply.cancelled && ! reply.ok && after < 1000.0, "CANCEL while the server is silent ends the wait within " + ms (after));
}

// Nothing listening: said at once.
void nothingThere()
{
    const int port = freePort();
    auto client = clientFor (port);
    const double start = now();
    const auto reply = client->complete (question());
    expect (! reply.ok && reply.error.startsWith ("No model server answers") && now() - start < 2000.0, "with nothing on the port, the request says so at once (" + reply.error + ")");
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
        expect (right && took < 4000.0, juce::String (c.what) + (c.ok ? " is a reply" : " is not taken for a reply") + " ("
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
    expect (! reply.ok && reply.timedOut && reply.error.contains ("took longer than") && took > 1300.0 && took < 2500.0,
            "a request that runs past its time limit is given up on then (" + reply.error + ", after " + ms (took) + ")");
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
};

const Case cases[] = {
    { "http-reader",          httpReader },
    { "streamed-reply",       streamedReply },
    { "error-status",         errorStatus },
    { "redirect-not-followed", redirectNotFollowed },
    { "endless-line",         endlessLine },
    { "reply-too-long",       replyTooLong },
    { "slow-or-huge-status",  slowOrHugeStatus },
    { "no-proxy",             noProxy },
    { "cancel-while-waiting", cancelWhileWaiting },
    { "nothing-there",        nothingThere },
    { "incomplete-replies",   incompleteReplies },
};
} // namespace

int assistServerTests (const juce::StringArray& args)
{
    const int onlyAt = args.indexOf ("--only");
    const juce::String only = onlyAt >= 0 ? args[onlyAt + 1] : juce::String();
    bool found = only.isEmpty();
    for (const auto& c : cases)
    {
        if (only.isNotEmpty() && only != c.name) continue;
        found = true;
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
