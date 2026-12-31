// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - the built-in wavetable library.
// Every factory table is generated from maths at load time (additive spectra, filtered
// classics, FM, formants ...), so the plug-in ships without any audio files and every table
// is perfectly band-limited.
#pragma once

#include "Wavetable.h"

namespace cno
{

struct FactoryTableInfo
{
    const char* name;
    const char* category;
    int frames;
};

int numFactoryTables() noexcept;
const FactoryTableInfo& factoryTableInfo (int index) noexcept;
int findFactoryTable (const std::string& name) noexcept;            // -1 when unknown
std::shared_ptr<Wavetable> buildFactoryTable (int index);

// One frame of a factory table, made alone (a whole table takes much longer): Wavetable::kFrameSize
// samples into `out`, as the built table holds that frame up to its level. For pictures of tables.
bool renderFactoryFrame (int index, int frame, float* out);

} // namespace cno
