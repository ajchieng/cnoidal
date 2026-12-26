// Cnoidal - the vocabulary a text model and the synth share.
//
// A model that turns a description into a sound never sees the engine. It reads a reference
// text (every setting, its range and what it is for), reads the current sound as a short JSON
// difference from a blank one, and answers with the same kind of difference. Everything here is
// generated from the engine's own parameter table and name lists, so the model's instructions
// and the grammar that constrains its answer cannot drift from the synth.
//
// Development only: built into CnoidalTool, not into the plug-in.
#pragma once

#include "Plugin/Patch.h"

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

// LFO shapes that can be asked for by name.
const juce::StringArray& lfoShapeNames();

// ---- what the model reads --------------------------------------------------------------------
// The fixed part of every prompt: how Cnoidal makes sound, every setting, the name lists and the
// reply format. The same text every time, so a model server can keep it cached.
juce::String referenceText();

// The sound as the model sees it: name, category, notes, which sources are playing, then its
// difference from a blank sound in the reply's own syntax.
juce::String describe (const Sound& sound);

// ---- what the model may write ----------------------------------------------------------------
// GBNF grammars (llama.cpp). replyGrammar admits only real setting ids with values of the right
// kind, real choice names, real sources and destinations, real wavetable and sample names.
juce::String replyGrammar();
juce::String choiceGrammar (const juce::StringArray& names);        // {"start": "<one of names>"}
juce::String parseChoice (const juce::String& reply);               // the name, or empty

// The reply that turns `from` into `to` (same shape the model writes). Parts a reply cannot
// express (a drawn LFO shape, an imported wavetable, a sample file) are left out.
juce::var differenceAsReply (const Sound& from, const Sound& to);

struct ApplyReport
{
    juce::String plan;                  // the model's own words on what it did
    juce::StringArray changes;          // what actually changed, in the units the window shows
    juce::StringArray dropped;          // parts of the reply that could not be used, and why
};

// Applies a reply on top of a sound. Values outside a range are clamped by the preset loader.
// Returns false, with a reason, if the reply is not a JSON object.
bool applyReply (const juce::String& reply, Sound& sound, ApplyReport& report, juce::String& error);

} // namespace cnoidal::assist
