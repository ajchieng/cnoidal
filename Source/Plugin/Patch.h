// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - a patch: everything in a sound that is not a host parameter (modulation routes, LFO
// shapes, the effects rack, wavetable and sample choices), plus its conversion to and from the JSON
// used for presets and for the state saved in a session.
#pragma once

#include <juce_core/juce_core.h>

#include "Engine/Engine.h"

#include <map>

namespace cnoidal
{

struct OscSource
{
    // "factory:<name>" or "user:<name>" (stored inside the patch)
    juce::String table  { "factory:Basic Shapes" };
    // "factory:<name>" or "sample:<path inside Library::sampleDir()>" (older sounds: "file:<path>")
    juce::String sample { "factory:Analog Strings" };
};

// The tuning a sound carries: a Scala scale and keyboard mapping, kept as the texts they were read
// from, with their names (docs/design-preset-tuning.md). Empty: twelve equal steps and the usual
// mapping, which is how a sound with no tuning plays.
struct SoundTuning
{
    juce::String scl, sclName, kbm, kbmName;

    bool isUsual() const noexcept                               { return scl.isEmpty() && kbm.isEmpty(); }
    bool operator== (const SoundTuning& o) const noexcept      { return scl == o.scl && sclName == o.sclName && kbm == o.kbm && kbmName == o.kbmName; }
    bool operator!= (const SoundTuning& o) const noexcept      { return ! (*this == o); }

    // Why the engine could not play it (a scale or mapping that does not parse, or a mapping its
    // scale cannot serve), or empty.
    juce::String problem() const;

    // The tuning as the engine plays it, in `out`; why it could not be made (as problem() says),
    // or empty. `out` is left as it was when it could not.
    juce::String toEngine (cno::Tuning& out) const;

    // As a file holds it ({ "scale", "scaleName", "map", "mapName" }): texts over kMaxTextBytes are
    // left out, and a name is at most kMaxNameLength letters. Anything else reads as the usual tuning.
    static SoundTuning fromVar (const juce::var& data);

    static constexpr int kMaxTextBytes = 256 * 1024, kMaxNameLength = 64;
};

struct Patch
{
    juce::String name { "Init" }, author, category { "Templates" }, notes;

    // The factory bank's grouping: the pack a sound came in ("Low End") and words to find it by
    // ("warm", "techno"). Both are left out of the file when empty, so a sound without them is
    // written exactly as before they existed.
    juce::String pack;
    juce::StringArray tags;

    cno::ModMatrix matrix;
    cno::LfoShapes lfos;
    cno::FxRack    fxRack;
    // The order of the eleven effects of 1.0 to 1.2, written beside the rack for those builds:
    // as a sound from them had it, with the rack's own members moved to run as the rack runs.
    uint8_t        fxLegacy[cno::kFxLegacy] {};
    OscSource      osc[cno::kNumOscs];
    juce::String   macroName[cno::kNumMacros] { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4", "MACRO 5", "MACRO 6", "MACRO 7", "MACRO 8" };
    std::map<juce::String, cno::WavetablePtr> userTables;     // imported wavetables, by name
    SoundTuning    tuning;                                     // left out of the file when it is the usual one

    // values: kNumParams real parameter values.
    juce::var toVar (const float* values) const;

    // Fills patch and values (parameters the data does not mention get their defaults).
    // Returns false, with a reason, if the data is not a Cnoidal patch.
    static bool fromVar (const juce::var& data, Patch& patch, float* values, juce::String& error);

    // One frame of a table that travels with a sound in `data` (as toVar writes it), unpacked alone
    // into `frame` (Wavetable::kFrameSize samples) without building the table: for a picture of the
    // sound. `pick` is told how many frames the table has and says which one. False if data holds
    // no such table, or less of it than its frames (fromVar does not take such a table either).
    static bool tableFrame (const juce::var& data, const juce::String& tableName,
                            const std::function<int (int numFrames)>& pick, float* frame);

    // For undo: whether two patches are the same in every part, and a way to take one change
    // back without disturbing the others (copies to `target` the parts in which `to` differs
    // from `from`).
    bool sameAs (const Patch& other) const noexcept;
    static void applyDifference (const Patch& from, const Patch& to, Patch& target);

    // Whether data says this version cannot read it without loss: a newer format, or a "reader"
    // above this format. A later version writes "reader" (the oldest format that reads its data
    // in full) whenever it saves something an older version would drop, so that this one keeps
    // such a sound as it came instead of playing and saving a part of it.
    static bool needsNewerReader (const juce::var& data);

    // The parts of data this version does not know, each named: parameters, choices, modulation
    // sources and targets, effects and other keys that only a later version writes, and lists
    // longer than this version has room for. Empty for anything this version or an earlier one
    // wrote. fromVar skips them; the caller decides what to keep and what to tell.
    static juce::StringArray unknownParts (const juce::var& data);

    // The rack for a sound from before there was one, whose effects all ran in `order` (n of them):
    // those that are on, then those set away from their defaults, then those of a new sound's
    // rack, eight at most, in `order`'s sequence. It sounds the same, as an effect that is off
    // does nothing.
    static cno::FxRack rackFromOrder (const uint8_t* order, int n, const float* values);

    // (fxLegacy: those eleven, in the usual order. It was the first eleven of all the effects, so a
    // sound begun in a new instance was saved with an order that 1.0 to 1.2 ran differently.)
    Patch()
    {
        int n = 0;
        for (int u = 0; u < cno::Fx::Count && n < cno::kFxLegacy; ++u)
            if (const int fx = cno::fxUsualOrder()[u]; fx < cno::kFxLegacy)
                fxLegacy[n++] = (uint8_t) fx;
    }

    static constexpr int kFormatVersion = 1;
    static constexpr int kMaxTags = 32, kMaxTagLength = 40;         // more, or longer, in a file are dropped
    // What the window's boxes take: fromVar reads no more of a name, an author, a category or the notes.
    static constexpr int kMaxNameLength = 64, kMaxNotesLength = 2000;
    static constexpr int kMaxSourceLength = 1024;                   // a wavetable or sample named at greater length is left out
};

} // namespace cnoidal
