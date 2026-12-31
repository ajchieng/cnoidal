// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - checks on a finished sound that need no listening.
//
// The factory bank holds every one of its presets to a few rules, so that a slip cannot ship.
// They live here so that a generated sound can be held to the same ones.
#pragma once

#include "Plugin/Patch.h"

namespace cnoidal::assist
{

// The factory bank's rules, in the order the bank checks them: a description, macros that are
// named exactly when they do something and are mentioned in the description, no modulation
// without depth and none into a module that is switched off. Empty when the sound passes.
juce::StringArray bankRuleProblems (const Patch& patch, const cno::ParamValues& values);

// Takes out routes that a change has left with nothing to move: ones the sound had before
// (`before` is its modulation as it was), untouched by the change, into a module the change
// switched off. Asking a model to remove them costs a whole further answer, and there is only one
// thing to do with them. A route the change itself wrote stays, to be reported by the rules
// above: its author may have meant to switch the module on. A macro that only moved what went
// loses its name, and its clause in the notes when they are written the way the bank writes them
// ("M1 cutoff, M2 space."). Returns one line per thing removed.
juce::StringArray dropLeftoverRoutes (Patch& patch, const cno::ParamValues& values, const cno::ModMatrix& before);

// Further slips a generated sound can make that no factory preset does: nothing switched on to
// make sound, or cross modulation from a source that is off.
juce::StringArray designProblems (const Patch& patch, const cno::ParamValues& values);

// A name, category or notes that promise what the sound is not, by the preset style guide's rule
// (docs/preset-style-guide.md, "No promised instruments"): a real instrument (piano, cello, horn,
// kick) or the categories Keys, Strings and Brass, unless an oscillator plays a factory sample
// of that instrument; and never a maker's or a model's name (Plugin/NameRules.h), nor, in a
// name, one of the words that only hint at an instrument (refusedNameWords). With `before`,
// only what differs from it is checked, so that a small change to a sound is not held to account
// for the name it already had: unless, with `valuesBefore`, the name, notes or category it
// already had were true of the sound before the change and are not any more (its organ sample
// was switched for a saw). `asked` is what the musician typed, the earlier requests about this
// sound included: a name they chose themselves ("call it Midnight Piano") is theirs, and is not
// checked.
juce::StringArray nameProblems (const Patch& patch, const cno::ParamValues& values, const Patch* before = nullptr,
                                const cno::ParamValues* valuesBefore = nullptr, const juce::String& asked = {});

} // namespace cnoidal::assist
