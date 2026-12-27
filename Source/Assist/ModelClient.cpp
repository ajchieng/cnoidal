#include "ModelClient.h"
#include "Plugin/SafeJson.h"

namespace cnoidal::assist
{

namespace
{
    juce::var object()                                                   { return juce::var (new juce::DynamicObject()); }
    void set (juce::var& obj, const char* key, const juce::var& value)   { obj.getDynamicObject()->setProperty (key, value); }

    // A generous limit: reading a long prompt for the first time takes a while before any text comes back.
    constexpr int kTimeoutMs = 10 * 60 * 1000;

    // Not connected yet: the caller connects, so that it can first make the stream known to cancel().
    std::unique_ptr<juce::WebInputStream> prepare (const juce::URL& url, bool post, int timeoutMs)
    {
        auto stream = std::make_unique<juce::WebInputStream> (url, post);
        stream->withConnectionTimeout (timeoutMs);
        if (post)
        {
            stream->withExtraHeaders ("Content-Type: application/json");
            stream->withCustomRequestCommand ("POST");
        }
        return stream;
    }

    std::unique_ptr<juce::WebInputStream> open (const juce::URL& url, bool post, int* status, int timeoutMs)
    {
        auto stream = prepare (url, post, timeoutMs);
        const bool connected = stream->connect (nullptr);
        if (status != nullptr)
            *status = stream->getStatusCode();
        if (! connected || stream->isError())
            return nullptr;
        return stream;
    }

    juce::String errorIn (const juce::var& data)
    {
        if (! data.isObject() || ! data.hasProperty ("error")) return {};
        const juce::var& e = data["error"];
        const juce::String message = e.isObject() ? e.getProperty ("message", "").toString() : e.toString();
        return message.isEmpty() ? juce::String ("The model server reported an error.") : message;
    }
}

// =============================================================================================
LocalServerClient::LocalServerClient (juce::String baseUrl)
    : base (baseUrl.isEmpty() ? defaultUrl() : baseUrl.trimCharactersAtEnd ("/"))
{
}

bool LocalServerClient::isReady (juce::String& detail)
{
    int status = 0;
    auto health = open (juce::URL (base + "/health"), false, &status, 5000);
    if (health == nullptr)
    {
        detail = "No model server answers at " + base + ". Start it with scripts/ai-server.sh start";
        return false;
    }
    const juce::String body = health->readEntireStreamAsString();
    if (status != 200)
    {
        detail = "The model server at " + base + " is starting up or unwell (" + juce::String (status) + "): " + body.substring (0, 200);
        return false;
    }

    status = 0;
    if (auto models = open (juce::URL (base + "/v1/models"), false, &status, 5000))
    {
        juce::var list;
        if (parseJson (models->readEntireStreamAsString(), list, kMaxReplyBytes).wasOk())
            if (auto* data = list["data"].getArray())
                if (! data->isEmpty())
                    model = juce::File::createFileWithoutCheckingPath (data->getReference (0).getProperty ("id", "").toString()).getFileNameWithoutExtension();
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

    // The stream is made known before it connects, so that cancel() can end the wait at any point.
    auto stream = prepare (juce::URL (base + "/v1/chat/completions").withPOSTData (juce::JSON::toString (body, true)), true, kTimeoutMs);
    struct Reading
    {
        Reading (LocalServerClient& c, juce::WebInputStream* s) : client (c)   { const juce::ScopedLock sl (client.streamLock); client.reading = s; }
        ~Reading()                                                             { const juce::ScopedLock sl (client.streamLock); client.reading = nullptr; }
        LocalServerClient& client;
    };
    const Reading known (*this, stream.get());
    if (stopped.load())
        return gaveUp();

    const bool connected = stream->connect (nullptr);
    const int status = stream->getStatusCode();
    if (stopped.load())
        return gaveUp();
    if (! connected || stream->isError())
    {
        reply.error = "No model server answers at " + base + ". Start it with scripts/ai-server.sh start";
        return reply;
    }
    if (status != 200)
    {
        const juce::String text = stream->readEntireStreamAsString();
        juce::var parsed;
        const juce::String message = parseJson (text, parsed, kMaxReplyBytes).wasOk() ? errorIn (parsed) : juce::String();
        reply.error = "The model server refused the request (" + juce::String (status) + "): " + (message.isNotEmpty() ? message : text.substring (0, 300));
        return reply;
    }

    // The reply arrives as a stream of lines, each "data: {...}", ending with "data: [DONE]".
    while (! stream->isExhausted())
    {
        if (stopped.load())
            return gaveUp();
        const juce::String line = stream->readNextLine();
        if (! line.startsWith ("data:")) continue;
        const juce::String payload = line.substring (5).trim();
        if (payload == "[DONE]") break;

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
                    if (onText) onText (reply.text);
                }
                if (choice["finish_reason"].toString() == "length")
                    reply.cutOff = true;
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

    if (stopped.load())
        return gaveUp();

    reply.seconds = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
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

// =============================================================================================
ModelReply ScriptedClient::complete (const ModelRequest& request, const OnText& onText)
{
    ModelReply reply;
    const size_t index = seen.size();
    seen.push_back (request);
    for (int waited = 0; waited < delayMs && ! stopped.load(); waited += 10)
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
    reply.text = replies[index];
    reply.ok = true;
    reply.replyTokens = reply.text.length() / 4;
    if (onText) onText (reply.text);
    return reply;
}

} // namespace cnoidal::assist
