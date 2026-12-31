// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - words a sound's name and notes must not use.
//
// A sound is named for what it is, not for what it imitates. The factory bank is held to this
// list (Tools/FactoryPresets.cpp, through Tools/PresetTags.h) and so is a sound ASK writes
// (Assist/SoundCheck.cpp), so the two cannot drift apart.
#pragma once

#include <juce_core/juce_core.h>

#include <cstring>

namespace cnoidal
{

// Makers, instruments, models, artists. Matched as words, ignoring case, in names and notes (see
// deniedWordIn for the forms that count).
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

// The denied word that `text` contains, or empty. "TB-303" and "808-style" both count, and so do a
// plural or an adjective made of the name ("808s", "Moogy", "Rhodesy", "Junoish") and a model's
// number run into other letters ("TR808"), though not into other digits ("1808").
inline juce::String deniedWordIn (const juce::String& text)
{
    const auto numberIn = [] (const juce::String& word, const juce::String& number)
    {
        for (int at = word.indexOf (number); at >= 0; at = word.indexOf (at + 1, number))
        {
            const int end = at + number.length();
            if ((at == 0 || ! juce::CharacterFunctions::isDigit (word[at - 1])) && (end == word.length() || ! juce::CharacterFunctions::isDigit (word[end])))
                return true;
        }
        return false;
    };

    for (const char* breaks : { " \t\n,.;:!?()[]\"'/", " \t\n,.;:!?()[]\"'/-" })
    {
        juce::StringArray words;
        words.addTokens (text.toLowerCase(), breaks, {});
        for (const auto& w : words)
        {
            if (deniedWords().contains (w)) return w;
            for (const char* ending : { "s", "y", "ish", "esque" })
                if (const juce::String stem = w.dropLastCharacters ((int) std::strlen (ending)); w.endsWith (ending) && deniedWords().contains (stem))
                    return stem;
            for (const auto& d : deniedWords())
                if (d.containsOnly ("0123456789") && numberIn (w, d))
                    return d;
        }
    }
    return {};
}

// Words a sound's name may not use, whatever it is made from, though its notes may: each hints at
// an instrument (tine, mallet, nylon, finger, fanfare, tubular, ensemble). Whole words, ignoring
// case; a plural counts.
inline const juce::StringArray& refusedNameWords()
{
    static const juce::StringArray words { "tine", "mallet", "nylon", "finger", "fanfare", "tubular", "ensemble" };
    return words;
}

// The refused word that a name uses, as it is written there, or empty.
inline juce::String refusedNameWordIn (const juce::String& name)
{
    juce::StringArray words;
    words.addTokens (name.toLowerCase(), " \t\n,.;:!?()[]\"'/-", {});
    for (const auto& w : words)
        if (refusedNameWords().contains (w) || (w.endsWithChar ('s') && refusedNameWords().contains (w.dropLastCharacters (1))))
            return w;
    return {};
}

} // namespace cnoidal
