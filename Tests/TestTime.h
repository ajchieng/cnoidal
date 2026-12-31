// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - how much longer than on a plain build a test may wait for something.
//
// Some tests put a limit on how long something takes: a CANCEL is answered within a second, a
// block is not ten times slower than the usual one. Under a sanitizer, or as Intel code through
// Rosetta, everything runs several times slower, and such a limit could fail with nothing wrong.
// CNOIDAL_TEST_TIME_SCALE (which cmake/Tests.cmake sets for those runs) multiplies every such
// limit; without it, or with a value that makes no sense, the limits are as written.
#pragma once

#include <cstdlib>

namespace cnoidal::test
{

inline double timeScale()
{
    static const double scale = []
    {
        const char* text = std::getenv ("CNOIDAL_TEST_TIME_SCALE");
        const double value = text != nullptr ? std::atof (text) : 1.0;
        return value >= 1.0 && value <= 100.0 ? value : 1.0;
    }();
    return scale;
}

// A limit in milliseconds (or any other unit of time), as it holds for this run.
inline double timeLimit (double plain)
{
    return plain * timeScale();
}

} // namespace cnoidal::test
