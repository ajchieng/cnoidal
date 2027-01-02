// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the vocabulary a text model and the synth share.
//
// A model that turns a description into a sound never sees the engine. It reads a reference
// text (every setting, its range and what it is for), reads the current sound as a short JSON
// difference from a blank one, and answers with the same kind of difference. Everything here is
// generated from the engine's own parameter table and name lists, so the model's instructions
// and the grammar that constrains its answer cannot drift from the synth.
#pragma once

#include "Plugin/Patch.h"

#include <vector>

namespace cnoidal::assist
{

// A whole sound: the patch and its parameter values.
struct Sound
{
    Patch patch;
    cno::ParamValues values;

    juce::var toVar() const                                                     { return patch.toVar (values.v); }
    static bool fromVar (const juce::var& data, Sound& out, juce::String& error) { return Patch::fromVar (data, out.patch, out.values.v, error); }
};

// The categories a generated sound may carry (the factory bank's, without Templates).
const juce::StringArray& soundCategories();

// How an aim says which way brightness should go, from "much darker" to "much brighter".
const juce::StringArray& brightnessSteps();

// LFO shapes that can be asked for by name.
const juce::StringArray& lfoShapeNames();

// ---- what the model reads --------------------------------------------------------------------
// The fixed part of every prompt: how Cnoidal makes sound, every setting, the name lists and the
// reply format. The same text every time, so a model server can keep it cached.
juce::String referenceText();

// The sound as the model sees it: name, category, notes, which sources are playing, then its
// difference from a blank sound in the reply's own syntax.
juce::String describe (const Sound& sound);

// Whether a sound uses the step sequencers. The model is not taught them yet, so such sounds are
// not offered to it as starting points.
bool usesSequencers (const Sound& sound) noexcept;

// ---- what the model may write ----------------------------------------------------------------
// GBNF grammars (llama.cpp). replyGrammar admits only real setting ids with values of the right
// kind, real choice names, real sources and destinations, real wavetable and sample names.
// `named` is for a new sound, which has to be given a name, a category and notes; without it they
// may be left out, as a small change to a sound that has them should.
juce::String replyGrammar (bool named = true);
juce::String choiceGrammar (const juce::StringArray& names);        // {"start": "<one of names>"}
juce::String parseChoice (const juce::String& reply);               // the name, or empty

// The reply that turns `from` into `to` (same shape the model writes). Parts a reply cannot
// express (a drawn LFO shape, an imported wavetable, a sample file) are left out.
juce::var differenceAsReply (const Sound& from, const Sound& to);

// One thing in which two sounds differ, in a form that can be shown to a person.
struct Change
{
    enum class Kind { Setting, Wavetable, Sample, LfoShape, Route, RouteRemoved, MacroName };

    Kind kind = Kind::Setting;
    int param = -1;                     // Setting: the parameter. Route, RouteRemoved: where the route goes
    int source = 0, via = 0;            // Route, RouteRemoved: the modulation source (and the "via" source, or none)
    int index = 0;                      // Wavetable, Sample: the oscillator. LfoShape: the LFO. MacroName: the macro
    bool bipolar = false;               // Route
    juce::String before, after;         // in the units the window shows; `before` is empty where there was nothing

    juce::String asText() const;        // one line, with the names a model's reply uses
};

// Everything that differs between two sounds: settings, wavetables and samples, LFO shapes,
// modulation routes and macro names, in that order.
std::vector<Change> differences (const Sound& before, const Sound& after);

// What the model says the finished sound should measure as, in the units of the measurements it
// is shown. It is asked for ahead of the settings, so that it is decided from the request and not
// from what the settings turned out to be, and the finished sound is then held to it.
struct Aim
{
    bool given = false;
    double attackMs = 0.0;              // until a held note reaches half its loudest level
    double heldDb = 0.0;                // its level as the key is let go, against its loudest: 0 holds, -30 has died away
    double tailSeconds = 0.0;           // how long it rings after the key is let go
    int brighter = 0;                   // against the sound the request began with: -2 much darker, -1 darker,
                                        // 0 as it is, 1 brighter, 2 much brighter. Relative, because a model
                                        // can tell which way a request points but not what figure it comes to
};

struct ApplyReport
{
    Aim aim;
    juce::String plan;                  // the model's own words on what it did
    juce::StringArray changes;          // what actually changed, in the units the window shows
    juce::StringArray dropped;          // parts of the reply that could not be used, and why
};

// Applies a reply on top of a sound. Values outside a range are clamped by the preset loader.
// Returns false, with a reason, if the reply is not a JSON object.
bool applyReply (const juce::String& reply, Sound& sound, ApplyReport& report, juce::String& error);

} // namespace cnoidal::assist
