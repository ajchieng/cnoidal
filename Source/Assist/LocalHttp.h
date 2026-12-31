// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - HTTP to a server on this computer, and nowhere else.
//
// The model's server listens on 127.0.0.1, so the plug-in needs very little of HTTP: send one
// request, read the answer, done. A general web client brings more than that, and some of it does
// harm here. It follows redirects (a request, and anything it carries, can be sent on somewhere
// else); on Linux it sends requests for this computer through whatever proxy the environment
// names; it reads lines and bodies of any length; and its only clock is one long time-out. This
// one connects to 127.0.0.1 alone, never follows a redirect, holds every line and body to a limit,
// stops waiting when the server goes quiet for too long or the whole exchange takes too long, and
// can be called off from another thread.
#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <string>

namespace cnoidal::assist
{

class LocalHttp
{
public:
    enum class Problem
    {
        none,
        noAnswer,           // nothing accepted the connection
        timedOut,           // the server went quiet for too long, or the exchange took too long
        cutOff,             // the connection ended in the middle of an answer
        tooLong,            // a line, the headers or a body went past its limit
        malformed,          // what came back is not HTTP
        cancelled           // cancel() was called
    };

    struct Limits
    {
        int connectMs = 3000;               // for the connection to be accepted
        int quietMs = 30000;                // the longest wait for the next byte
        int totalMs = 0;                    // for the whole exchange, from send(); 0: no limit
        size_t headerBytes = 64 * 1024;     // the status line and the headers together
        size_t lineBytes = 1024 * 1024;     // one line of a body read line by line
        size_t bodyBytes = 64 * 1024;       // a body read whole
        size_t streamBytes = 0;             // a body read line by line, all of it; 0: no limit
        std::function<bool()> giveUp;       // asked with every wait, as cancel() is: true ends it (as Problem::cancelled)
    };

    LocalHttp (int port, Limits limits);
    ~LocalHttp();

    // Sends the request and reads the status line and the headers. False if no answer came:
    // problem() says why. `headers` are sent as they are ("Name: value" each).
    bool send (const juce::String& method, const juce::String& path, const juce::StringArray& headers = {}, const juce::String& body = {});

    int status() const noexcept                     { return statusCode; }
    juce::String header (const juce::String& name) const;

    // The whole body, if it ends within limits.bodyBytes.
    bool readAll (juce::String& body);

    // The next line of the body, without its line end. False at the end of the body, with
    // problem() none, or when something went wrong.
    bool readLine (juce::String& line);

    // From any thread. Whatever is waiting gives up within about a twentieth of a second.
    void cancel() noexcept                          { cancelled.store (true); }

    Problem problem() const noexcept                { return trouble; }
    juce::String describe() const;                  // the problem in words, for an error message

private:
    bool fail (Problem p);
    bool stopping() const                           { return cancelled.load() || (limits.giveUp != nullptr && limits.giveUp()); }
    bool fill();                                    // more raw bytes from the socket; false at its end or on a problem
    bool rawLine (std::string& line, size_t limit); // one line of the raw stream (headers, chunk sizes)
    bool moreBody();                                // more of the body, decoded; false at its end or on a problem

    const int port;
    const Limits limits;
    juce::StreamingSocket socket;
    std::atomic<bool> cancelled { false };
    double deadline = 0.0;                          // juce::Time::getMillisecondCounterHiRes(), 0: none

    std::string raw;                                // received and not yet used
    size_t rawPos = 0;
    bool closed = false;                            // the server has closed the connection

    int statusCode = 0;
    juce::StringPairArray headers;
    enum class Framing { length, chunked, untilClosed } framing = Framing::untilClosed;
    juce::int64 left = 0;                           // of the body (length) or of this chunk (chunked)
    bool firstChunk = true, bodyDone = false;

    std::string body;                               // decoded and not yet handed out
    size_t bodyPos = 0;
    juce::int64 bodyReceived = 0;                   // all of the body so far, for limits.streamBytes

    Problem trouble = Problem::none;
};

// A socket that writing to after the other end has closed must not end the program (SIGPIPE).
// The first is called once the socket is connected; the second writes like StreamingSocket::write.
void quietWhenClosed (juce::StreamingSocket&) noexcept;
int sendQuietly (juce::StreamingSocket&, const char* data, int size) noexcept;

// One GET: the status, or 0 when nothing answers, or the answer could not be read whole within
// the limits. `body` gets the body. `key` is sent as a bearer token when it is not empty.
int localGet (int port, const juce::String& path, const juce::String& key, juce::String* body, LocalHttp::Limits limits);

} // namespace cnoidal::assist
