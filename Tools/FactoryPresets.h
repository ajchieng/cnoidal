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
};

std::vector<FactoryPreset> buildFactoryPresets();

// What keeps a sound out of the bank beyond the rules every sound keeps: a maker's or model's name
// anywhere, and for a sound in a pack its tags, expression and macro notes (Tools/FactoryPresets.cpp).
juce::StringArray factoryRuleProblems (const Patch& patch, const cno::ParamValues& values);

} // namespace cnoidal
