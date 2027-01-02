// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - a conversation that ends in a sound.
//
// "Warm pad that opens slowly", then "brighter", then "less reverb": each request is one turn.
// For a new sound the model first picks a factory sound to begin from, out of those whose
// descriptions share the most words with the request (three more are offered beside it). A turn
// asks the model for changes, applies them, holds the result to the factory bank's rules, plays
// it offline and measures it, and sends anything broken back to the model to repair.
#pragma once

#include "ModelClient.h"
#include "Synonyms.h"
#include "SoundSpec.h"

#include <functional>
#include <memory>
#include <optional>

namespace cnoidal::assist
{

class SoundMap;

// A sound the model may start from.
struct CatalogEntry
{
    juce::String name, category, notes;
    Sound sound;
    juce::String pack;
    juce::StringArray tags;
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
    double ringSeconds = 0.0;       // how long it rings from the strike, tail and all (Measured::ring)
    int root = 60;                  // the key that was played for the figures below
    double heldSeconds = 1.0;       // how long it was held
    double heldDb = 0.0;            // its level as the key is let go, against its loudest: 0 holds, -30 has died away
    double centreHz = 0.0;          // brightness: the centre of its spectrum while held (see Measured)
    double startHz = 0.0, endHz = 0.0;      // the same as the note begins, and as the key is let go
    double pitchOffset = 0.0;       // semitones away from the key played
    double clarity = 0.0;           // 0..1, how clearly pitched it is
    bool stopped = false;           // the listen was called off part of the way (CANCEL): the figures are not the sound's

    juce::String asText() const;
};

// Plays the sound, sets its master volume to the factory bank's level, and reports.
using Listener = std::function<Heard (Sound&)>;

// One way in which a finished sound clearly misses what its author aimed for.
struct Miss
{
    juce::String what;              // for a person: "rings longer after the key than aimed for (2.8 s, aim 0.4 s)"
    juce::String how;               // for the model: the figures again, and where the settings that decide them stand
};

// Where `after` falls clearly short of the aim: by a factor of about three in how it starts and
// how long it rings, by holding where it was to die away or the reverse, or in brightness by not
// moving the way the aim said from `before` (the sound the request began with). Small
// differences are not misses: a repair costs a whole further answer. Brightness is compared
// only between notes played on the same key.
std::vector<Miss> aimMisses (const Aim& aim, const Heard& before, const Heard& after, const Sound& sound);

struct Turn
{
    bool ok = false;
    bool cancelled = false;         // given up on with the model's cancel(); nothing was kept
    juce::String error;
    juce::String request;
    juce::String startedFrom;       // for a new sound: the factory sound it began as
    juce::StringArray candidates;   // for a new sound: the one it began as, then 3 MORE besides it (kCandidates in all)
    bool bySound = false;           // for a new sound: whether the sounds offered were found by sound as well as by words
    ApplyReport report;             // the plan, what changed, what could not be used
    std::vector<Change> changes;    // how the finished sound differs from the one the request began with
    Aim aim;                        // what the model said the sound should measure as
    juce::StringArray missed;       // where the finished sound still misses that, after any repair
    juce::StringArray problems;     // which rules it still breaks after the repairs
    juce::StringArray repaired;     // what each repair was asked to put right
    juce::StringArray replies;      // each answer as the model wrote it, for looking into what it did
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

    // Has the model read the fixed part of every request (the reference), so that the first real
    // request does not have to wait for it. A server keeps what it read.
    ModelReply warmUp();

    // Everything warmUp has the model read. A saved read (ModelClient::saveRead) is of this text
    // and fits no other: when it changes, so must the file's name.
    juce::String warmUpText() const;

    // The factory sounds a new request is offered to start from: the kShortlist that share the
    // most words with it (in name, category, tags, notes and pack), directly or through the
    // synonym table at half weight, the rest of the places taken by one sound of each category in
    // turn, and Init. The whole bank would make every request tens of thousands of words long.
    std::vector<const CatalogEntry*> shortlist (const juce::String& request) const;
    static constexpr int kShortlist = 30;
    // (With a sound map and its server, the shortlist ASK offers is blend(request).offered instead.)

    // The same list with why each sound is on it (CnoidalTool shortlist --why, ask-bench retrieval).
    struct Listed
    {
        const CatalogEntry* entry = nullptr;
        int words = 0;                  // its score from the request's own words
        int synonyms = 0;               // and from the words the synonym table reaches; both 0: it only fills a place
        juce::StringArray why;          // where each was found, as "pad: category +6, notes +2" or "mellow -> warm: tags +2"
    };
    // `most`: how many before Init (kShortlist; the whole bank for the word ranking of all of it).
    std::vector<Listed> listed (const juce::String& request, int most = kShortlist) const;

    // ---- by sound as well (SoundSearch.h) ----
    // The sound map, and a way to ask CLAP's text half for a request's vector (Session: its
    // server). Without either, or with an empty answer, ASK goes by words alone, as before.
    void useSoundMap (std::shared_ptr<const SoundMap> map);
    std::function<std::vector<float> (const juce::String& request)> hearRequest;

    // The factory sounds a new request is offered, by words and, where it can, by sound: words
    // decide the type when the request names one, and inside it the word ranking and the ranking by
    // sound are fused (blend::fuse), the other types after. `offered` is the kShortlist the model
    // picks from, and Init; without sound it is the shortlist exactly.
    struct Blend
    {
        std::vector<const CatalogEntry*> offered;
        std::vector<size_t> ranked;                 // the whole fused order, as places in the bank
        std::vector<double> score;                  // each sound's fused score, by place in the bank
        juce::StringArray types;                    // the types the request named
        bool bySound = false;
    };
    Blend blend (const juce::String& request) const;

    // 3 MORE: besides `chosen`, kCandidates - 1 more, the next of `b.offered`; by sound, the best
    // of the fused order kept apart by how they sound (blend::spread).
    juce::StringArray more (const Blend& b, const CatalogEntry* chosen) const;

    // The best word matches for a new sound: the first kCandidates of the shortlist. Besides the
    // one the model picks, the first three of these are offered to begin from instead (3 MORE).
    std::vector<const CatalogEntry*> candidates (const juce::String& request) const;
    static constexpr int kCandidates = 4;

    // A factory sound by name, or nullptr (also for one left out).
    const CatalogEntry* find (const juce::String& name) const;

    // A factory sound as a new sound begins from it: out of the factory's pack, and without its tags.
    static Sound asStart (const CatalogEntry& entry);

    // One request. With no sound yet the model first picks a factory sound to begin from, out of
    // the shortlist, unless startNewFrom() chose one; `started`, when given, is told the model's
    // pick as soon as it is made, before any changes are written (so that it can be played while
    // they are), with turn.candidates: the pick first, then the best word matches besides it.
    using Started = std::function<void (const Sound& startingSound, const juce::String& name, const juce::StringArray& candidates)>;
    Turn ask (const juce::String& request, const Progress& progress = {}, const Started& started = {});

    void startNew();                                                     // the next request begins a new sound
    void startNewFrom (const juce::String& factoryName);                 // the same, as this factory sound (the musician's choice: no model picks)
    void startFrom (const Sound& sound);                                 // the next request changes this one

    // The same, for a sound that is already part of a conversation: `earlier` is what was asked
    // for on the way to it, oldest first, and the model is told. A sound that is the one held
    // already is not played and measured again.
    void startFrom (const Sound& sound, const juce::StringArray& earlier);
    bool undo();                                                         // back to the sound before the last request

    bool hasSound() const noexcept                                       { return current.has_value(); }
    const Sound& sound() const                                           { return *current; }
    const Heard& heard() const noexcept                                  { return lastHeard; }
    const juce::String& systemText() const noexcept                      { return system; }

    static constexpr int kMaxRepairs = 2;
    static constexpr int kMaxEarlier = 12;          // earlier requests told to the model: the most recent this many
    static constexpr int kMaxAimRepairs = 1;        // of which for missing the aim (see aimMisses)

    // The most one request may take, its calls to the model and its listening together. A new
    // sound usually takes under a minute; ten minutes means something is wrong.
    double timeLimitSeconds = 600.0;

    // Sent with every request to the model, so that a run can be repeated: llama.cpp keeps to a
    // seed, though reading part of a prompt from its cache can still change an answer slightly.
    // -1: the server picks one.
    int seed = -1;

    // Factory sounds that are never offered as a starting point. The bench (CnoidalTool ask-bench)
    // leaves out the sound a request was written from, or the model would find that very sound by
    // its words and hand it back unchanged.
    juce::StringArray leaveOut;

    // What people type mapped to the bank's words (Assets/Assist/synonyms.txt). nullptr: the
    // request's own words only (CnoidalTool ask-bench retrieval --no-synonyms).
    const SynonymTable* synonyms = &SynonymTable::factory();

private:
    struct Step { Sound sound; Heard heard; juce::StringArray requests; };

    void count (Turn& turn, const ModelReply& reply) const;

    ModelClient& model;
    std::vector<CatalogEntry> factory;
    juce::StringArray categoryWords;                                     // the bank's categories as matchWords reads them
    std::shared_ptr<const SoundMap> soundMap;
    std::vector<const float*> soundVectors;                              // each factory sound's place in the map, or nullptr
    Listener listen;
    juce::String system, grammar, changeGrammar;        // the reply to a new sound, and to a change to one

    std::optional<Sound> current;
    juce::String startName;                                              // a new sound's starting point, chosen by the musician
    Heard lastHeard;
    juce::StringArray requests;                                          // this sound's requests so far, oldest first
    std::vector<Step> undoSteps;
};

} // namespace cnoidal::assist
