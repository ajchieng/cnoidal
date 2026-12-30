// Cnoidal - a patch: everything in a sound that is not a host parameter (modulation routes, LFO
// shapes, effect order, wavetable and sample choices), plus its conversion to and from the JSON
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
    cno::FxOrder   fxOrder;
    OscSource      osc[cno::kNumOscs];
    juce::String   macroName[cno::kNumMacros] { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4", "MACRO 5", "MACRO 6", "MACRO 7", "MACRO 8" };
    std::map<juce::String, cno::WavetablePtr> userTables;     // imported wavetables, by name

    // values: kNumParams real parameter values.
    juce::var toVar (const float* values) const;

    // Fills patch and values (parameters the data does not mention get their defaults).
    // Returns false, with a reason, if the data is not a Cnoidal patch.
    static bool fromVar (const juce::var& data, Patch& patch, float* values, juce::String& error);

    // For undo: whether two patches are the same in every part, and a way to take one change
    // back without disturbing the others (copies to `target` the parts in which `to` differs
    // from `from`).
    bool sameAs (const Patch& other) const noexcept;
    static void applyDifference (const Patch& from, const Patch& to, Patch& target);

    static constexpr int kFormatVersion = 1;
    static constexpr int kMaxTags = 32, kMaxTagLength = 40;         // more, or longer, in a file are dropped
};

} // namespace cnoidal
