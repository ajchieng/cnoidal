// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - words a sound's name and notes must not use.
//
// A sound is named for what it is, not for what it imitates. The factory bank is held to this
// list (Tools/FactoryPresets.cpp, through Tools/PresetTags.h) and so is a sound ASK writes
// (Assist/SoundCheck.cpp), so the two cannot drift apart.
#pragma once

#include <juce_core/juce_core.h>

namespace cnoidal
{

// Makers, instruments, models, artists. Matched as whole words, ignoring case, in names and notes.
inline const juce::StringArray& deniedWords()
{
    static const juce::StringArray words {
        "juno", "moog", "minimoog", "303", "tb-303", "808", "909", "707", "606", "dx7", "dx-7", "jupiter", "prophet",
        "oberheim", "ob-x", "obxa", "solina", "clavinet", "hoover", "rhodes", "wurlitzer", "wurli", "mellotron", "hammond",
        "leslie", "korg", "roland", "yamaha", "nord", "serum", "sylenth", "omnisphere", "kontakt", "cs-80", "cs80",
        "polysix", "ms-20", "ms20", "sh-101", "sh101", "d-50", "d50", "vangelis", "kraftwerk", "deadmau5", "skrillex",
        "stradivarius", "steinway", "fender", "gibson", "marshall", "lexicon", "eventide",
    };
    return words;
}

// The denied word that `text` contains, or empty. "TB-303" and "808-style" both count.
inline juce::String deniedWordIn (const juce::String& text)
{
    for (const char* breaks : { " \t\n,.;:!?()[]\"'/", " \t\n,.;:!?()[]\"'/-" })
    {
        juce::StringArray words;
        words.addTokens (text.toLowerCase(), breaks, {});
        for (const auto& w : words)
            if (deniedWords().contains (w)) return w;
    }
    return {};
}

} // namespace cnoidal
