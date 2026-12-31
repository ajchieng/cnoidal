// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - talking to a text model.
//
// One small interface, text in and text out, so that what sits behind it can change: a model
// server on this computer today, a hosted model later, canned replies in the tests.
#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <vector>

namespace cnoidal::assist
{

struct ModelMessage
{
    juce::String role;              // "system", "user" or "assistant"
    juce::String text;
};

struct ModelRequest
{
    std::vector<ModelMessage> messages;
    juce::String grammar;           // GBNF the reply must follow; empty for free text
    int maxTokens = 2000;
    double temperature = 0.7;
    int seed = -1;                  // for the server's sampling, so that a run can be repeated; -1: the server picks one
    int timeLimitMs = 0;            // the most this request may take; 0: what the client allows
};

struct ModelReply
{
    bool ok = false;                // a whole reply came: the server said it had finished
    bool cutOff = false;            // stopped at maxTokens, so the text is incomplete
    bool cancelled = false;         // given up on with cancel(); `error` says so too
    bool timedOut = false;          // the server stopped answering, or the time limit ran out; `error` says which
    juce::String text, error;
    int promptTokens = 0;           // read for this request (after what the server had cached)
    int cachedTokens = 0;           // reused from the previous request
    int replyTokens = 0;
    double seconds = 0.0, secondsToFirstText = 0.0;
};

class ModelClient
{
public:
    virtual ~ModelClient() = default;

    // Blocks until the reply is complete. onText, when given, is called with the whole reply so
    // far each time more of it arrives.
    using OnText = std::function<void (const juce::String&)>;
    virtual ModelReply complete (const ModelRequest& request, const OnText& onText = {}) = 0;

    virtual juce::String name() const = 0;

    // Where the server is, and the key it asks for (empty: none). From any thread.
    virtual void setEndpoint (int /*port*/, const juce::String& /*key*/) {}

    // What the model has read so far, kept in a file of the server's own folder and put back
    // from it (llama.cpp's slot save and restore), so that a model loaded again (after START, or
    // after it slept) need not read the reference again: putting it back takes a fraction of a
    // second, reading it tens of seconds. `fileName` is a plain name, no folders. False where the
    // server cannot (it was not started with a folder for them, or is not llama.cpp) or there is
    // no such file yet.
    virtual bool saveRead (const juce::String& /*fileName*/)           { return false; }
    virtual bool restoreRead (const juce::String& /*fileName*/)        { return false; }

    // From any thread: gives up on the reply being waited for, and on every one asked for until
    // resume(). complete() then comes back promptly with `cancelled` set.
    virtual void cancel()                                               { stopped.store (true); }
    void resume() noexcept                                              { stopped.store (false); }
    bool isCancelled() const noexcept                                   { return stopped.load(); }

protected:
    std::atomic<bool> stopped { false };
};

// A llama.cpp server (or anything else that speaks the same chat API) on this computer. It is
// reached at 127.0.0.1 and nowhere else (see LocalHttp).
class LocalHttp;

class LocalServerClient final : public ModelClient
{
public:
    explicit LocalServerClient (int port = defaultPort(), juce::String key = {});

    static int defaultPort() noexcept                                   { return 8090; }

    // The port in "http://127.0.0.1:8090", or -1 for an address that is not this computer's.
    static int portFromUrl (const juce::String& url);

    void setEndpoint (int port, const juce::String& key) override;

    // How long to wait. A long prompt takes a while to read before any text comes back.
    struct Timing
    {
        int connectMs = 3000;
        int quietMs = 5 * 60 * 1000;    // the longest silence in the middle of a request
        int totalMs = 15 * 60 * 1000;   // for one request from start to end
    };
    void setTiming (Timing);

    // Whether the server answers and has its model loaded; `detail` says what was found.
    bool isReady (juce::String& detail);

    ModelReply complete (const ModelRequest& request, const OnText& onText = {}) override;
    juce::String name() const override;
    void cancel() override;
    bool saveRead (const juce::String& fileName) override;
    bool restoreRead (const juce::String& fileName) override;

private:
    juce::String address() const;
    bool slotAction (const char* action, const juce::String& fileName);

    juce::CriticalSection streamLock;
    int port;
    juce::String key, model;
    Timing timing;
    LocalHttp* reading = nullptr;                                       // the request under way, so cancel() can end it
};

// Hands out prepared replies in order and remembers what it was asked. For tests.
class ScriptedClient final : public ModelClient
{
public:
    std::vector<juce::String> replies;
    std::vector<ModelRequest> seen;
    int delayMs = 0;                // how long each reply takes to arrive

    ModelReply complete (const ModelRequest& request, const OnText& onText = {}) override;
    juce::String name() const override                                  { return "scripted replies"; }
};

} // namespace cnoidal::assist
