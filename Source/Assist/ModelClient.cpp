// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "ModelClient.h"
#include "LocalHttp.h"
#include "Plugin/SafeJson.h"

namespace cnoidal::assist
{

namespace
{
    juce::var object()                                                   { return juce::var (new juce::DynamicObject()); }
    void set (juce::var& obj, const char* key, const juce::var& value)   { obj.getDynamicObject()->setProperty (key, value); }

    // Far more than any answer the reply format allows (a whole sound is a few kilobytes).
    constexpr int kMaxReplyChars = 256 * 1024;
    constexpr size_t kMaxStreamBytes = 64u * 1024u * 1024u;     // all the lines of a reply: a token comes with about 500 bytes of JSON

    juce::String errorIn (const juce::var& data)
    {
        if (! data.isObject() || ! data.hasProperty ("error")) return {};
        const juce::var& e = data["error"];
        const juce::String message = e.isObject() ? e.getProperty ("message", "").toString() : e.toString();
        return message.isEmpty() ? juce::String ("The model server reported an error.") : message.substring (0, 300);
    }
}

// =============================================================================================
LocalServerClient::LocalServerClient (int p, juce::String k) : port (p), key (std::move (k))
{
}

int LocalServerClient::portFromUrl (const juce::String& url)
{
    // Only this computer: anything else is refused, since nothing here should leave it.
    const juce::String rest = url.trim().fromFirstOccurrenceOf ("://", false, false);
    const juce::String host = (rest.isEmpty() ? url.trim() : rest).upToFirstOccurrenceOf ("/", false, false);
    const juce::String name = host.upToLastOccurrenceOf (":", false, false), number = host.fromLastOccurrenceOf (":", false, false);
    if (! (name == "127.0.0.1" || name == "localhost") || ! number.containsOnly ("0123456789") || number.isEmpty())
        return -1;
    const int p = number.getIntValue();
    return p > 0 && p <= 65535 ? p : -1;
}

void LocalServerClient::setEndpoint (int p, const juce::String& k)
{
    const juce::ScopedLock sl (streamLock);
    port = p;
    key = k;
}

juce::String LocalServerClient::address() const
{
    const juce::ScopedLock sl (streamLock);
    return "127.0.0.1:" + juce::String (port);
}

juce::String LocalServerClient::name() const
{
    return model.isEmpty() ? address() : model + " at " + address();
}

void LocalServerClient::setTiming (Timing t)
{
    const juce::ScopedLock sl (streamLock);
    timing = t;
}

bool LocalServerClient::isReady (juce::String& detail)
{
    int p = 0;
    juce::String k;
    {
        const juce::ScopedLock sl (streamLock);
        p = port;
        k = key;
    }
    LocalHttp::Limits limits;
    limits.connectMs = 3000;
    limits.quietMs = 5000;
    limits.totalMs = 10000;

    juce::String body;
    const int status = localGet (p, "/health", k, &body, limits);
    if (status == 0)
    {
        detail = "No model server answers at " + address() + ".";
        return false;
    }
    if (status != 200)
    {
        detail = "The model server at " + address() + " is starting up or unwell (" + juce::String (status) + "): " + body.substring (0, 200);
        return false;
    }

    body.clear();
    if (localGet (p, "/v1/models", k, &body, limits) == 200)
    {
        juce::var list;
        if (parseJson (body, list, kMaxReplyBytes).wasOk())
            if (auto* data = list["data"].getArray())
                if (! data->isEmpty())
                {
                    // the model file's name, from the path the server gives, whichever system's slashes it has
                    const juce::String file = data->getReference (0).getProperty ("id", "").toString()
                                                  .fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
                    model = file.lastIndexOfChar ('.') > 0 ? file.upToLastOccurrenceOf (".", false, false) : file;
                }
    }
    detail = "Model server ready: " + name();
    return true;
}

ModelReply LocalServerClient::complete (const ModelRequest& request, const OnText& onText)
{
    ModelReply reply;

    juce::Array<juce::var> messages;
    for (const auto& m : request.messages)
    {
        juce::var message = object();
        set (message, "role", m.role);
        set (message, "content", m.text);
        messages.add (message);
    }

    juce::var noThinking = object();
    set (noThinking, "enable_thinking", false);
    juce::var usage = object();
    set (usage, "include_usage", true);

    juce::var body = object();
    set (body, "messages", messages);
    set (body, "temperature", request.temperature);
    if (request.seed >= 0)
        set (body, "seed", request.seed);
    set (body, "max_tokens", request.maxTokens);
    set (body, "stream", true);
    set (body, "stream_options", usage);
    set (body, "cache_prompt", true);
    set (body, "chat_template_kwargs", noThinking);
    if (request.grammar.isNotEmpty())
        set (body, "grammar", request.grammar);

    const double started = juce::Time::getMillisecondCounterHiRes();
    const auto gaveUp = [&reply]
    {
        reply.cancelled = true;
        reply.error = "Cancelled.";
        return reply;
    };

    int p = 0;
    juce::String k;
    LocalHttp::Limits limits;
    {
        const juce::ScopedLock sl (streamLock);
        p = port;
        k = key;
        limits.connectMs = timing.connectMs;
        limits.quietMs = timing.quietMs;
        limits.totalMs = timing.totalMs;
    }
    const juce::String where = "127.0.0.1:" + juce::String (p);
    bool finished = false;                                              // the server said the reply is complete
    if (request.timeLimitMs > 0)
        limits.totalMs = limits.totalMs > 0 ? juce::jmin (limits.totalMs, request.timeLimitMs) : request.timeLimitMs;
    const auto minutes = [] (int milliseconds)
    {
        const int m = juce::jmax (1, juce::roundToInt (milliseconds / 60000.0));
        return milliseconds < 60000 ? juce::String (juce::jmax (1, milliseconds / 1000)) + " seconds" : juce::String (m) + (m == 1 ? " minute" : " minutes");
    };
    // What went wrong with the connection, in words. `begun`: some of the reply had come.
    const auto failure = [&] (const LocalHttp& h, bool begun)
    {
        using P = LocalHttp::Problem;
        switch (h.problem())
        {
            case P::noAnswer:
                return "No model server answers at " + where + ".";
            case P::timedOut:
                reply.timedOut = true;
                if (limits.totalMs > 0 && juce::Time::getMillisecondCounterHiRes() - started >= limits.totalMs - 100)
                    return "The model took longer than " + minutes (limits.totalMs) + " over its reply, so it was given up on.";
                return begun ? "The model stopped answering in the middle of its reply (nothing for " + minutes (limits.quietMs) + ")."
                             : "The model did not begin its reply within " + minutes (limits.quietMs) + ".";
            case P::cutOff:
                return juce::String ("The connection to the model ended before its reply was complete. It may have been stopped, or ended by itself.");
            case P::tooLong:
                return juce::String ("The model's reply was far longer than any reply should be, so it was not read to the end.");
            case P::malformed:
                return "What came back from " + where + " was not understood.";
            case P::cancelled:
            case P::none:
                break;
        }
        return juce::String ("Cancelled.");
    };
    limits.lineBytes = kMaxReplyBytes;
    limits.streamBytes = kMaxStreamBytes;

    // The exchange is made known before it connects, so that cancel() can end the wait at any point.
    LocalHttp http (p, limits);
    struct Reading
    {
        Reading (LocalServerClient& c, LocalHttp* h) : client (c)  { const juce::ScopedLock sl (client.streamLock); client.reading = h; }
        ~Reading()                                                 { const juce::ScopedLock sl (client.streamLock); client.reading = nullptr; }
        LocalServerClient& client;
    };
    const Reading known (*this, &http);
    if (stopped.load())
        return gaveUp();

    juce::StringArray headers { "Content-Type: application/json" };
    if (k.isNotEmpty())
        headers.add ("Authorization: Bearer " + k);
    const bool answered = http.send ("POST", "/v1/chat/completions", headers, juce::JSON::toString (body, true));
    if (stopped.load() || http.problem() == LocalHttp::Problem::cancelled)
        return gaveUp();
    if (! answered)
    {
        reply.error = failure (http, false);
        return reply;
    }
    if (http.status() != 200)
    {
        // A redirect is not followed: what was asked goes to this server or nowhere.
        juce::String text;
        http.readAll (text);
        juce::var parsed;
        const juce::String message = parseJson (text, parsed, kMaxReplyBytes).wasOk() ? errorIn (parsed) : juce::String();
        reply.error = "The model server refused the request (" + juce::String (http.status()) + "): " + (message.isNotEmpty() ? message : text.substring (0, 300));
        return reply;
    }

    // The reply arrives as a stream of lines, each "data: {...}", ending with "data: [DONE]".
    juce::String line;
    while (http.readLine (line))
    {
        if (stopped.load())
            return gaveUp();
        if (! line.startsWith ("data:")) continue;
        const juce::String payload = line.substring (5).trim();
        if (payload == "[DONE]")
        {
            finished = true;
            break;
        }

        juce::var chunk;
        if (parseJson (payload, chunk, kMaxReplyBytes).failed()) continue;
        if (const juce::String problem = errorIn (chunk); problem.isNotEmpty())
        {
            reply.error = problem;
            return reply;
        }

        if (auto* choices = chunk["choices"].getArray())
            if (! choices->isEmpty())
            {
                const juce::var& choice = choices->getReference (0);
                const juce::String piece = choice["delta"]["content"].toString();
                if (piece.isNotEmpty())
                {
                    if (reply.text.isEmpty())
                        reply.secondsToFirstText = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
                    reply.text << piece;
                    if (reply.text.length() > kMaxReplyChars)
                    {
                        reply.text.clear();
                        reply.error = "The model's reply was far longer than any reply should be, so it was not read to the end.";
                        return reply;
                    }
                    if (onText) onText (reply.text);
                }
                const juce::String reason = choice["finish_reason"].toString();
                if (reason == "length")
                    reply.cutOff = true;
                if (reason.isNotEmpty() && reason != "null")
                    finished = true;
            }

        if (chunk["usage"].isObject())
        {
            reply.promptTokens = (int) chunk["usage"].getProperty ("prompt_tokens", 0);
            reply.replyTokens = (int) chunk["usage"].getProperty ("completion_tokens", 0);
        }
        if (chunk["timings"].isObject())                                 // llama.cpp's own count: what it read now, and what it reused
        {
            const juce::var& t = chunk["timings"];
            reply.cachedTokens = (int) t.getProperty ("cache_n", 0);
            reply.promptTokens = (int) t.getProperty ("prompt_n", reply.promptTokens);
            reply.replyTokens = (int) t.getProperty ("predicted_n", reply.replyTokens);
        }
    }

    if (stopped.load() || http.problem() == LocalHttp::Problem::cancelled)
        return gaveUp();
    reply.seconds = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
    if (http.problem() != LocalHttp::Problem::none && ! finished)
    {
        reply.error = failure (http, reply.text.isNotEmpty());
        reply.text.clear();
        return reply;
    }

    // A stream that simply stops is not a reply, however much text came before: the server
    // says when it has finished ("[DONE]", or a reason for stopping).
    if (! finished)
    {
        reply.error = "The connection to the model ended before its reply was complete. It may have been stopped, or ended by itself.";
        reply.text.clear();
        return reply;
    }
    reply.ok = reply.text.isNotEmpty();
    if (! reply.ok)
        reply.error = "The model server sent back an empty reply.";
    return reply;
}

void LocalServerClient::cancel()
{
    stopped.store (true);
    const juce::ScopedLock sl (streamLock);
    if (reading != nullptr)
        reading->cancel();
}

bool LocalServerClient::saveRead (const juce::String& fileName)       { return slotAction ("save", fileName); }
bool LocalServerClient::restoreRead (const juce::String& fileName)    { return slotAction ("restore", fileName); }

// One slot (START runs the server with one), and a file name the server itself checks (no
// folders): llama-server writes and reads it in the folder it was started with
// (--slot-save-path), and refuses with an error when it was started without one.
bool LocalServerClient::slotAction (const char* action, const juce::String& fileName)
{
    if (fileName.isEmpty() || ! fileName.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789-_.") || stopped.load())
        return false;

    int p = 0;
    juce::String k;
    {
        const juce::ScopedLock sl (streamLock);
        p = port;
        k = key;
    }
    LocalHttp::Limits limits;
    limits.connectMs = 3000;
    limits.quietMs = 60000;                 // a few seconds for a gigabyte or two, longer on a slow disk; a sleeping model loads first
    limits.totalMs = 120000;

    LocalHttp http (p, limits);
    struct Reading
    {
        Reading (LocalServerClient& c, LocalHttp* h) : client (c)  { const juce::ScopedLock sl (client.streamLock); client.reading = h; }
        ~Reading()                                                 { const juce::ScopedLock sl (client.streamLock); client.reading = nullptr; }
        LocalServerClient& client;
    };
    const Reading known (*this, &http);
    if (stopped.load())
        return false;

    juce::var body = object();
    set (body, "filename", fileName);
    juce::StringArray headers { "Content-Type: application/json" };
    if (k.isNotEmpty())
        headers.add ("Authorization: Bearer " + k);
    juce::String text;
    if (! http.send ("POST", "/slots/0?action=" + juce::String (action), headers, juce::JSON::toString (body, true))
         || ! http.readAll (text) || http.status() != 200)
        return false;

    // {"id_slot": 0, "filename": ..., "n_saved": 13433, ...} or "n_restored": an empty one is no use
    juce::var answer;
    if (parseJson (text, answer, kMaxReplyBytes).failed() || ! answer.isObject())
        return false;
    return (int) answer.getProperty (juce::String ("n_") + (juce::String (action) == "save" ? "saved" : "restored"), 0) > 0;
}

// =============================================================================================
ModelReply ScriptedClient::complete (const ModelRequest& request, const OnText& onText)
{
    ModelReply reply;
    const size_t index = seen.size();
    seen.push_back (request);
    const int wait = request.timeLimitMs > 0 ? juce::jmin (delayMs, request.timeLimitMs) : delayMs;
    for (int waited = 0; waited < wait && ! stopped.load(); waited += 10)
        juce::Thread::sleep (10);
    if (stopped.load())
    {
        reply.cancelled = true;
        reply.error = "Cancelled.";
        return reply;
    }
    if (index >= replies.size())
    {
        reply.error = "The script has no reply left.";
        return reply;
    }
    if (request.timeLimitMs > 0 && delayMs > request.timeLimitMs)
    {
        reply.timedOut = true;
        reply.error = "The model took longer than allowed over its reply, so it was given up on.";
        return reply;
    }
    reply.text = replies[index];
    reply.ok = true;
    reply.replyTokens = reply.text.length() / 4;
    if (onText) onText (reply.text);
    return reply;
}

} // namespace cnoidal::assist
