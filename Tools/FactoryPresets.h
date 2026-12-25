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

} // namespace cnoidal
