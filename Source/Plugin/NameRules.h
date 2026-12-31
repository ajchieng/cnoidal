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

// Genres, scenes and cultures: a new factory sound's name says what it sounds like, and the scene
// it is for goes in its tags and notes (the preset research's rule R3, widened by
// docs/presets-500-plan.md to every scene that plan names). Names made before that plan keep
// theirs. Words that are also plain descriptions of a sound are left out, because the plan's own
// names use them that way: drone, noise, glitch, wave, pop, metal, cold, deep, step, chant, cloud,
// city, acid, club, bounce, chip, tracker, skank, bassline, spectral, minimal, tape. A phrase
// counts as whole words in a row: "lo-fi", "lo fi" and "Lo-Fi" are one, and "&" reads as "and".
inline const juce::StringArray& genreWords()
{
    static const juce::StringArray words {
        // the bank's genre tags (Tools/PresetTags.h), and their other spellings
        "techno", "house", "trance", "dnb", "drum and bass", "drum n bass", "dubstep", "hip-hop", "hiphop", "lo-fi", "lofi",
        "synthwave", "ambient", "electro", "downtempo", "chiptune", "r&b", "rnb", "trap", "drill",
        "dub", "industrial", "garage", "breakbeat", "disco", "latin", "afro",
        // hip-hop and R&B micro-scenes (the preset research)
        "plugg", "pluggnb", "rage", "jerk", "phonk", "detroit", "boom bap", "boombap", "g-funk", "trip-hop", "neo-soul", "soul",
        // 1 Slowed Down
        "screwed", "chopped and screwed", "memphis", "cloud rap", "vaporwave", "mallsoft", "witch house", "bedroom pop",
        // 2 Blown Out
        "funk", "baile", "mandelao", "mandelão", "bruxaria", "automotivo", "digicore",
        // 3 Knock & Shuffle
        "amapiano", "private school", "gqom", "kwaito", "kuduro", "singeli", "afrobeats", "afrobeat", "alte", "alté",
        // 4 Club Rap & Footwork
        "jersey club", "baltimore club", "philly club", "footwork", "juke", "ghettotech", "miami bass", "crunk", "hyphy",
        // 5 Rave Science
        "hardcore", "jungle", "darkcore", "gabber", "frenchcore", "speedcore", "breakcore", "psytrance", "psy", "goa", "rave",
        // 6 Grime & Garage
        "grime", "eskibeat", "eski", "2-step", "two-step", "uk funky", "speed garage",
        // 7 Concrete & Steel
        "ebm", "schranz", "power electronics", "coldwave", "darkwave", "post-punk", "punk", "minimal wave",
        // 8 Dub Chambers
        "steppers", "dubwise", "roots dub",
        // 9 Wall of Fuzz
        "shoegaze", "blackgaze", "dream pop", "post-rock", "slowcore", "doom metal", "drone metal", "noise pop", "grunge",
        // 10 Tape Workshop
        "radiophonic", "musique concrete", "musique concrète", "kosmische", "krautrock", "berlin school", "library music",
        // 11 Microsound
        "clicks and cuts", "idm", "braindance", "microsound",
        // 12 Console Era
        "demoscene", "vgm", "video game",
        // 13 Mirrorball
        "italo", "hi-nrg", "eurobeat", "freestyle", "boogie", "nu-disco", "city pop", "future funk",
        // 14 Latin Pulse
        "reggaeton", "dembow", "dancehall", "moombahton", "cumbia", "guaracha", "soca", "riddim", "reggae",
        // 15 Drone & Ornament: no scene and no culture in a name, and no "exotic" words
        "bollywood", "desi", "mahraganat", "rai", "raï", "arabesk", "chaabi", "ethio", "arabic", "arabian", "indian", "persian",
        "turkish", "african", "oriental", "exotic", "ethnic", "tribal",
        // 16 Between the Keys
        "xenharmonic", "new age",
        // 19 Gloss Pop
        "hyperpop", "bubblegum", "glitchcore", "nightcore", "k-pop", "kpop", "j-pop", "anime",
        // scenes the bank already serves, which a new name has no more reason to carry
        "edm", "big room", "future bass", "hardstyle", "eurodance", "jazz", "blues", "gospel", "rock", "country", "ska", "salsa",
        "bossa", "samba", "tango", "flamenco",
    };
    return words;
}

namespace names
{
    // Lower case, "&" as " and ", every other mark a space, single spaces, a space at each end.
    inline juce::String spaced (const juce::String& text)
    {
        juce::String out (" ");
        for (auto c : text.toLowerCase().replace ("&", " and "))
            out << (juce::CharacterFunctions::isLetterOrDigit (c) ? juce::String::charToString (c) : juce::String (" "));
        while (out.contains ("  ")) out = out.replace ("  ", " ");
        return out.endsWithChar (' ') ? out : out + " ";
    }
}

// The genre, scene or culture word that `name` contains, as the list spells it, or empty.
inline juce::String genreWordIn (const juce::String& name)
{
    const juce::String text = names::spaced (name);
    for (const auto& w : genreWords())
        if (text.contains (names::spaced (w)))
            return w;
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
