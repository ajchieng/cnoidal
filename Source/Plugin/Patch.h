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

struct Patch
{
    juce::String name { "Init" }, author, category { "Templates" }, notes;

    cno::ModMatrix matrix;
    cno::LfoShapes lfos;
    cno::FxRack    fxRack;
    // The order of the eleven effects of 1.0 to 1.2, written beside the rack for those builds:
    // as a sound from them had it, with the rack's own members moved to run as the rack runs.
    uint8_t        fxLegacy[cno::kFxLegacy] {};
    OscSource      osc[cno::kNumOscs];
    juce::String   macroName[cno::kNumMacros] { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4" };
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

    // The rack for a sound from before there was one, whose effects all ran in `order` (n of them):
    // those that are on, then those set away from their defaults, then those of a new sound's
    // rack, eight at most, in `order`'s sequence. It sounds the same, as an effect that is off
    // does nothing.
    static cno::FxRack rackFromOrder (const uint8_t* order, int n, const float* values);

    Patch() { std::copy (cno::fxUsualOrder(), cno::fxUsualOrder() + cno::kFxLegacy, fxLegacy); }

    static constexpr int kFormatVersion = 1;
};

} // namespace cnoidal
