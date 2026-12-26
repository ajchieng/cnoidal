// Cnoidal - a conversation that ends in a sound.
//
// "Warm pad that opens slowly", then "brighter", then "less reverb": each request is one turn.
// A turn asks the model for changes, applies them, holds the result to the factory bank's rules,
// plays it offline and measures it, and sends anything broken back to the model to repair.
//
// Development only: built into CnoidalTool, not into the plug-in.
#pragma once

#include "ModelClient.h"
#include "SoundSpec.h"

#include <optional>

namespace cnoidal::assist
{

// A sound the model may start from.
struct CatalogEntry
{
    juce::String name, category, notes;
    Sound sound;
};

// What playing a sound offline showed.
struct Heard
{
    bool played = false;            // false: it could not even be loaded
    bool finite = true;             // false: the output was not a number
    bool silent = false;
    float loudDb = -100.0f, peakDb = -100.0f;      // after its level was set
    double speakMs = 0.0;           // time until a held note reaches half its loudest level
    double tailSeconds = 0.0;       // how long it rings after the key is let go
    double centreHz = 0.0;          // where its energy sits: higher is brighter
    double pitchOffset = 0.0;       // semitones away from the key played
    double clarity = 0.0;           // 0..1, how clearly pitched it is

    juce::String asText() const;
};

// Plays the sound, sets its master volume to the factory bank's level, and reports.
using Listener = std::function<Heard (Sound&)>;

struct Turn
{
    bool ok = false;
    juce::String error;
    juce::String request;
    juce::String startedFrom;       // for a new sound: the factory sound it began as
    ApplyReport report;             // the plan, what changed, what could not be used
    juce::StringArray problems;     // what is still wrong after the repairs
    juce::StringArray repaired;     // what each repair was asked to put right
    Heard heard;
    int repairs = 0, calls = 0;
    int promptTokens = 0, cachedTokens = 0, replyTokens = 0;
    double seconds = 0.0;           // the whole turn
    double modelSeconds = 0.0;      // of which waiting for the model
};

class SoundDesigner
{
public:
    SoundDesigner (ModelClient& model, std::vector<CatalogEntry> factorySounds, Listener listener);

    // stage: "start" (choosing a starting point), "write" (writing the changes) or "repair".
    using Progress = std::function<void (const juce::String& stage, const juce::String& replySoFar)>;

    // Has the model read the fixed part of every request (the reference and the factory sounds),
    // so that the first real request does not have to wait for it. A server keeps what it read.
    ModelReply warmUp();

    // One request. With no sound yet it first picks a factory sound to start from.
    Turn ask (const juce::String& request, const Progress& progress = {});

    void startNew();                                                     // the next request begins a new sound
    void startFrom (const Sound& sound);                                 // the next request changes this one
    bool undo();                                                         // back to the sound before the last request

    bool hasSound() const noexcept                                       { return current.has_value(); }
    const Sound& sound() const                                           { return *current; }
    const Heard& heard() const noexcept                                  { return lastHeard; }
    const juce::String& systemText() const noexcept                      { return system; }

    static constexpr int kMaxRepairs = 2;

private:
    struct Step { Sound sound; Heard heard; juce::StringArray requests; };

    void count (Turn& turn, const ModelReply& reply) const;
    const CatalogEntry* find (const juce::String& name) const;

    ModelClient& model;
    std::vector<CatalogEntry> factory;
    Listener listen;
    juce::String system, grammar;

    std::optional<Sound> current;
    Heard lastHeard;
    juce::StringArray requests;                                          // this sound's requests so far, oldest first
    std::vector<Step> undoSteps;
};

} // namespace cnoidal::assist
