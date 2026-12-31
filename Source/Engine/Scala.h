// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - Scala tunings: a scale (.scl) and a keyboard mapping (.kbm), as described at
// https://www.huygens-fokker.org/scala/scl_format.html and .../help.htm#mappings, turned into
// the pitch of every key.
#pragma once

#include "Engine.h"

#include <string>
#include <vector>

namespace cno
{

// A scale: the size of each step above the first note, in cents. The last is the period (an
// octave, mostly) after which the scale repeats.
struct Scale
{
    std::string description;
    std::vector<double> cents;
};

// Which key plays which degree of the scale, and the pitch of one key.
struct KeyMap
{
    int size = 0;                       // 0: every key the next degree up
    int first = 0, last = 127;          // keys outside these play nothing
    int middle = 60;                    // the key that plays the first note of the scale
    int reference = 69;                 // the key whose pitch is given ...
    double frequency = 440.0;           // ... in Hz
    int octaveDegree = 0;               // the degree the mapping repeats at; 0: the period of the scale
    std::vector<int> degree;            // per key of the mapping; -1 for a key that plays nothing

    // Middle C plays the first note of the scale, and is where it is in twelve equal steps from
    // A 440: so a scale of twelve equal steps plays as the keyboard always has.
    static KeyMap standard()
    {
        KeyMap m;
        m.reference = 60;
        m.frequency = 261.6255653005986;
        return m;
    }
};

// false, with a reason in `error`, for text that is not a scale or a mapping that can be used.
bool parseScale (const std::string& text, Scale& out, std::string& error);
bool parseKeyMap (const std::string& text, KeyMap& out, std::string& error);

// The pitch of every key. false (and `error`) when the mapping cannot be used with this scale:
// its reference key plays nothing, or it names a degree the scale does not have; or when the
// scale gives a key no pitch, or the keys near the reference key pitches that cannot be played.
bool makeTuning (const Scale& scale, const KeyMap& map, Tuning& out, std::string& error);

// Scales that come with Cnoidal, as .scl text, for the tuning menu.
struct BuiltInScale { const char* name; std::string scl; };
const std::vector<BuiltInScale>& builtInScales();

} // namespace cno
