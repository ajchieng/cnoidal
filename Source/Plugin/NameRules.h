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
#include <vector>

namespace cnoidal
{

namespace names
{
    // One character as the word checks read it: a letter or digit in lower case, '-' for a hyphen
    // or dash, ' ' for every other mark or space, 0 for an accent that combines with the letter
    // before it and for a character that does not show (a soft hyphen, a zero-width space or
    // joiner, a word joiner), so that a word reads as it shows ("Mo<soft hyphen>og" is "moog"). A
    // Latin letter with an accent is the letter ("alté" is "alte", "Möög" is "moog"), and a
    // full-width letter or digit the plain one. Decided here and not by the C library, whose
    // answer for anything past ASCII depends on the locale the host happens to have set.
    inline juce::juce_wchar plain (juce::juce_wchar c) noexcept
    {
        if (c >= 0xff01 && c <= 0xff5e) c -= 0xfee0;                     // the full-width forms of ASCII
        if (c < 0x80)
        {
            if (c >= 'A' && c <= 'Z') return (juce::juce_wchar) (c + ('a' - 'A'));
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' ? c : (juce::juce_wchar) ' ';
        }
        if (c >= 0x300 && c <= 0x36f) return 0;
        if (c == 0xad || (c >= 0x200b && c <= 0x200d) || c == 0x2060 || c == 0xfeff) return 0;
        if (c >= 0xc0 && c <= 0xff)
        {
            const auto lower = (juce::juce_wchar) (c <= 0xde ? c + 0x20 : c);       // (the times sign becomes the division sign: both are marks)
            if (lower < 0xe0) return lower;                              // the sharp s
            const char letter = "aaaaaa?ceeeeiiii?nooooo ouuuuy?y"[lower - 0xe0];   // from a grave to y diaeresis; ?: no plain letter
            return letter == '?' ? lower : (juce::juce_wchar) letter;
        }
        if ((c >= 0x2010 && c <= 0x2015) || c == 0x2212) return (juce::juce_wchar) '-';
        // Latin-1's marks, general punctuation with the typographic quotes and spaces, the symbols
        // after it, the ideographic space and its marks, pictures
        if (c < 0xc0 || (c >= 0x2000 && c <= 0x2bff) || (c >= 0x3000 && c <= 0x303f) || (c >= 0x1f000 && c <= 0x1faff)) return (juce::juce_wchar) ' ';
        return c;
    }

    // A text as plain(): a hyphen stays one where `hyphensJoin`, and is a space otherwise; with
    // `splitCapitals` a capital after a small letter starts a new word ("MoogBass", "PianoRoll"),
    // whatever that does not show stands between them.
    inline juce::String plainText (const juce::String& text, bool hyphensJoin = false, bool splitCapitals = false)
    {
        std::vector<juce::juce_wchar> out;
        out.reserve ((size_t) text.length() + 8);
        juce::juce_wchar last = 0;
        for (const juce::juce_wchar c : text)
        {
            if (splitCapitals && last >= 'a' && last <= 'z' && c >= 'A' && c <= 'Z')
                out.push_back (' ');
            if (const juce::juce_wchar p = plain (c); p != 0)
            {
                out.push_back (p == '-' && ! hyphensJoin ? (juce::juce_wchar) ' ' : p);
                last = c;
            }
        }
        out.push_back (0);
        return juce::String (juce::CharPointer_UTF32 (out.data()));
    }

    // The words of a text: whatever letters and digits stand together. Every mark and space ends
    // a word by itself, so two of them in a row leave an empty word between ("keys, played" is
    // "keys", "", "played"): the checks that look at a word's neighbours do not look past a comma.
    inline juce::StringArray words (const juce::String& text, bool hyphensJoin = false, bool splitCapitals = false)
    {
        juce::StringArray list;
        list.addTokens (plainText (text, hyphensJoin, splitCapitals), " ", {});
        return list;
    }
}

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
// plural or an adjective made of the name ("808s", "Moogy", "Rhodesy", "Junoish"), a model's
// number run into other letters ("TR808"), though not into other digits ("1808"), a maker's name
// with a number run into it ("Juno60", "Prophet5"), a model with letters after it ("DX7II") and a
// name run into the next word with a capital ("MoogBass"). Words are read as names::words reads
// them, so no apostrophe, dash, underscore or space of any kind hides one.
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

    // read three ways: with hyphens kept in words ("tb-303"), without ("808-style"), and with
    // words split at a capital as well ("MoogBass"; not that alone: "DeadMau5" is one word)
    for (const int reading : { 0, 1, 2 })
    {
        for (const auto& w : names::words (text, reading == 0, reading == 2))
        {
            if (deniedWords().contains (w)) return w;
            for (const char* ending : { "s", "y", "ish", "esque" })
                if (const juce::String stem = w.dropLastCharacters ((int) std::strlen (ending)); w.endsWith (ending) && deniedWords().contains (stem))
                    return stem;
            for (const auto& d : deniedWords())
            {
                if (d.containsOnly ("0123456789"))
                {
                    if (numberIn (w, d)) return d;
                    continue;
                }
                if (! w.startsWith (d) || w.length() == d.length()) continue;
                // a maker and nothing but a number after ("juno60"), or a model that ends in a digit
                // and a letter after ("dx7ii"; "d505" is another number, and "nordic" another word)
                const juce::String rest = w.substring (d.length());
                if (juce::CharacterFunctions::isDigit (d.getLastCharacter()) ? ! juce::CharacterFunctions::isDigit (rest[0]) && rest[0] != '-'
                                                                             : rest.containsOnly ("0123456789"))
                    return d;
            }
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
// A letter with an accent counts as the letter (names::plain), so the list spells "mandelão",
// "alté", "musique concrète" and "raï" without theirs, and every word in it is plain ASCII: an
// accented letter in a narrow string literal is read by JUCE as Latin-1, which made "alté" the
// word "alt" and failed a JUCE check for each such word.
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
        "funk", "baile", "mandelao", "bruxaria", "automotivo", "digicore",
        // 3 Knock & Shuffle
        "amapiano", "private school", "gqom", "kwaito", "kuduro", "singeli", "afrobeats", "afrobeat", "alte",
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
        "radiophonic", "musique concrete", "kosmische", "krautrock", "berlin school", "library music",
        // 11 Microsound
        "clicks and cuts", "idm", "braindance", "microsound",
        // 12 Console Era
        "demoscene", "vgm", "video game",
        // 13 Mirrorball
        "italo", "hi-nrg", "eurobeat", "freestyle", "boogie", "nu-disco", "city pop", "future funk",
        // 14 Latin Pulse
        "reggaeton", "dembow", "dancehall", "moombahton", "cumbia", "guaracha", "soca", "riddim", "reggae",
        // 15 Drone & Ornament: no scene and no culture in a name, and no "exotic" words
        "bollywood", "desi", "mahraganat", "rai", "arabesk", "chaabi", "ethio", "arabic", "arabian", "indian", "persian",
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
        juce::String out = " " + plainText (text.replace ("&", " and ")) + " ";
        while (out.contains ("  ")) out = out.replace ("  ", " ");
        return out;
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

// The refused word that a name uses, as it is written there (in lower case), or empty.
inline juce::String refusedNameWordIn (const juce::String& name)
{
    for (const auto& w : names::words (name, false, true))
        if (refusedNameWords().contains (w) || (w.endsWithChar ('s') && refusedNameWords().contains (w.dropLastCharacters (1))))
            return w;
    return {};
}

} // namespace cnoidal
