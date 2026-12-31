// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - a server on this computer that answers HTTP requests the way a test scripts it: for
// the tests of the ASK page's side of talking to the model's server. Not part of any product.
#pragma once

#include "Assist/LocalHttp.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace cnoidal::test
{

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
                const int n = assist::sendQuietly (socket, bytes.data() + sent, (int) juce::jmin<size_t> (bytes.size() - sent, 65536));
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
                assist::quietWhenClosed (*s);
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
        const double until = juce::Time::getMillisecondCounterHiRes() + 5000.0;
        while (headEnd == std::string::npos && juce::Time::getMillisecondCounterHiRes() < until && ! stopping.load() && in.size() < 4 * 1024 * 1024)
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
        while (in.size() - (headEnd + 4) < length && juce::Time::getMillisecondCounterHiRes() < until && ! stopping.load())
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

// A reply the model streams, as llama.cpp sends it: the text in pieces, then [DONE].
inline void streamReply (FakeServer::Conn& c, const juce::String& text)
{
    c.startStream();
    for (int at = 0; at < text.length(); at += 200)
        if (! c.data ("{\"choices\":[{\"index\":0,\"delta\":{\"content\":" + juce::JSON::toString (text.substring (at, at + 200)) + "}}]}"))
            return;
    c.data ("{\"choices\":[{\"index\":0,\"delta\":{},\"finish_reason\":\"stop\"}]}");
    c.data ("[DONE]");
    c.endChunks();
}

} // namespace cnoidal::test
