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

// Further slips a generated sound can make that no factory preset does: nothing switched on to
// make sound, or cross modulation from a source that is off.
juce::StringArray designProblems (const Patch& patch, const cno::ParamValues& values);

} // namespace cnoidal::assist
