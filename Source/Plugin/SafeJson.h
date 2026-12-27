// Cnoidal - reading values the plug-in did not write itself: a preset or project from somewhere
// else, a settings file edited by hand, a reply from the model.
#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace cnoidal
{

// A number from such a value, held to a range. Anything that is not a finite number gives the
// fallback: JUCE turns the text "nan" or "inf" into exactly that when asked for a number, and no
// range check stops a NaN, because every comparison with one is false.
inline double numberFrom (const juce::var& v, double fallback, double lowest, double highest)
{
    if (! (v.isInt() || v.isInt64() || v.isDouble() || v.isBool() || v.isString()))
        return fallback;
    const double d = (double) v;
    return std::isfinite (d) ? juce::jlimit (lowest, highest, d) : fallback;
}

inline bool isFiniteNumber (const juce::var& v)
{
    return (v.isInt() || v.isInt64() || v.isDouble() || v.isBool() || v.isString()) && std::isfinite ((double) v);
}

// The same for a whole number. (Converting a number far outside an int's range straight to an int
// is undefined, so it goes through the range first.)
inline int intFrom (const juce::var& v, int fallback, int lowest, int highest)
{
    return (int) std::lround (numberFrom (v, (double) fallback, (double) lowest, (double) highest));
}

} // namespace cnoidal
