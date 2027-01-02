// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - finding factory sounds by how they sound, for ASK's choices.
//
// CLAP (LAION's contrastive language-audio model, laion/clap-htsat-unfused, Apache-2.0) puts a
// sound and a text that describes it near each other. Every factory sound was played and heard by
// CLAP's audio half ahead of time (scripts/clap/build_bank.py); the results are the sound map in
// Assets/Assist/clap-bank.bin, with CLAP's small text head and an adapter trained on the bank's own
// names, notes and tags. At a request, CLAP's text half runs on a second llama-server on this
// computer (ModelServer::Config::searchFromEnvironment); its first token's output goes through the
// head and the adapter here, and the sounds nearest to it are the sounds the request describes.
//
// SoundDesigner blends that with its word match (blend below): the 30 factory sounds the model
// chooses from, and 3 MORE beside its choice. Without the server, or for a sound the map does not
// know, ASK goes by words alone, as before. reports/ask-clap-hybrid has the measurements.
#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <memory>
#include <vector>

namespace cnoidal::assist
{

struct Sound;

class SoundMap
{
public:
    // From the bytes build_bank.py wrote. nullptr, with `error` said, for anything else.
    static std::unique_ptr<SoundMap> fromData (const void* data, size_t size, juce::String& error);

    // The map built into the plug-in, read once; nullptr if there is none or it cannot be read.
    static std::shared_ptr<const SoundMap> factory();

    int textWidth() const noexcept                  { return textN; }       // what the text half gives for the first token (768)
    int width() const noexcept                      { return n; }           // a vector in the map (512)
    int size() const noexcept                       { return (int) names.size(); }
    const juce::String& model() const noexcept      { return modelName; }

    // A request's vector, of unit length: the text half's first-token output (textWidth numbers)
    // through CLAP's pooler and projection, then the bank's adapter. Empty if it is the wrong size.
    std::vector<float> requestVector (const std::vector<float>& firstToken) const;

    // A factory sound's vector (width numbers, unit length), or nullptr when the map does not have
    // it, or has it with another fingerprint: the sound changed since the map was made.
    const float* soundVector (const juce::String& name, const juce::String& fingerprint) const;

private:
    SoundMap() = default;
    int textN = 0, n = 0;
    juce::String modelName;
    std::vector<float> poolerW, poolerB, proj1W, proj1B, proj2W, proj2B, adapterW, adapterB;
    juce::StringArray names, fingerprints;
    std::vector<float> vectors;                     // size() x width, in the order of names
};

// What sets a sound apart by ear: its settings, without its name, author, category, notes, pack,
// tags or macro names. The map holds each sound's, so that a sound changed since is not judged by
// how it used to sound.
juce::String soundFingerprint (const Sound& sound);

// The text half's first-token output for `text`, asked of the llama-server on this computer's
// `port` (started with --embeddings --pooling cls), not made unit length. Empty, with `error` said,
// when it could not be reached within `totalMs`, refused, or gave something else.
std::vector<float> firstTokenOf (int port, const juce::String& key, const juce::String& text, int totalMs, juce::String* error = nullptr);

// ---- the blend ------------------------------------------------------------------------------
// As reports/ask-clap-hybrid measured it: words decide the type when the request names one; inside
// that, the word ranking and the ranking by sound are fused by reciprocal rank; choices beside one
// already made are kept apart by sound.
namespace blend
{
    // The factory categories a request plainly names ("bass", "pads", "keys", "choir" ...), of
    // those in `categories`; empty when it names none.
    juce::StringArray namedTypes (const juce::String& request, const juce::StringArray& categories);

    // Reciprocal rank fusion of two orders of the same items: each item scores 1 / (k + rank) in
    // each order it is in (rank from 1), and they are sorted by the sum, ties in a's order.
    // `score` gets each item's sum, by item.
    std::vector<size_t> fuse (const std::vector<size_t>& a, const std::vector<size_t>& b, size_t items,
                              std::vector<double>* score = nullptr, double k = 60.0);

    // Up to n items from the first `depth` of `order`, not in `kept`, chosen one at a time by
    // maximal marginal relevance: lambda times how high it scores (0 to 1 among those) less
    // (1 - lambda) times how alike it is to the most alike item kept so far. `alike` says how
    // alike two items are (1 the same); without it they are simply the next in order.
    std::vector<size_t> spread (const std::vector<size_t>& order, const std::vector<double>& score,
                                const std::function<float (size_t, size_t)>& alike,
                                std::vector<size_t> kept, int n, double lambda = 0.7, int depth = 20);
}

} // namespace cnoidal::assist
