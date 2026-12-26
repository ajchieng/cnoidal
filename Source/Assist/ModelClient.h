// Cnoidal - talking to a text model.
//
// One small interface, text in and text out, so that what sits behind it can change: a model
// server on this computer today, a hosted model later, canned replies in the tests.
//
// Development only: built into CnoidalTool, not into the plug-in.
#pragma once

#include <juce_core/juce_core.h>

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
};

struct ModelReply
{
    bool ok = false;
    bool cutOff = false;            // stopped at maxTokens, so the text is incomplete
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
};

// A llama.cpp server (or anything else that speaks the same chat API) on this computer.
class LocalServerClient final : public ModelClient
{
public:
    explicit LocalServerClient (juce::String baseUrl);

    static juce::String defaultUrl()                                    { return "http://127.0.0.1:8090"; }

    // Whether the server answers and has its model loaded; `detail` says what was found.
    bool isReady (juce::String& detail);

    ModelReply complete (const ModelRequest& request, const OnText& onText = {}) override;
    juce::String name() const override                                  { return model.isEmpty() ? base : model + " at " + base; }

private:
    juce::String base, model;
};

// Hands out prepared replies in order and remembers what it was asked. For tests.
class ScriptedClient final : public ModelClient
{
public:
    std::vector<juce::String> replies;
    std::vector<ModelRequest> seen;

    ModelReply complete (const ModelRequest& request, const OnText& onText = {}) override;
    juce::String name() const override                                  { return "scripted replies"; }
};

} // namespace cnoidal::assist
