// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// The factory bank, described in code. `CnoidalTool presets Assets/Presets` writes it out as
// the .cnopreset files that are built into the plug-in.
#pragma once

#include "Plugin/Patch.h"

#include <vector>

namespace cnoidal
{

struct FactoryPreset
{
    Patch patch;
    cno::ParamValues values;

    // Levelled and auditioned as a chord, though its category (FX, Cinematic) is played one note
    // at a time: a sound whose notes say it is played as a chord. The bank does not carry it; the
    // tools read it from here (CnoidalTool's playedAsChord).
    bool playedAsChord = false;
};

std::vector<FactoryPreset> buildFactoryPresets();

// What keeps a sound out of the bank beyond the rules every sound keeps: a maker's or model's name
// anywhere, and for a sound in a pack its tags, expression and macro notes (Tools/FactoryPresets.cpp).
juce::StringArray factoryRuleProblems (const Patch& patch, const cno::ParamValues& values);

// For every sound: an FX or Cinematic sound whose notes call it a chord is marked playedAsChord,
// and only such a sound is. What is wrong, or nothing.
juce::String chordRuleProblem (const FactoryPreset& preset);

} // namespace cnoidal
