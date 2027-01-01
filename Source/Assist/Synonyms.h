// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - what people type, and the words the factory bank uses for it.
//
// ASK's shortlist (SoundDesigner::shortlist) finds starting sounds by the words a request shares
// with them. People ask in words the bank does not use ("mellow", "phat", "boom bap"), so a table
// maps them to words it does: Assets/Assist/synonyms.txt, read by the plug-in and the tool alike.
#pragma once

#include <juce_core/juce_core.h>

#include <map>
#include <vector>

namespace cnoidal::assist
{

// A text's words for matching: lower case, letters and digits only, a plural's "s" taken off,
// and the words that say nothing about a sound left out. Each word once. Requests, factory sounds
// and the synonym table are all read through this, so that they match alike. Letters are read
// as the name rules read them (names::plain, Plugin/NameRules.h): an accent or a full-width form
// is the plain letter, and no word depends on the locale the host has set.
juce::StringArray matchWords (const juce::String& text);

// The same words in order, every one kept (repeats and words such as "no" too): for matching a
// phrase such as "no reverb" against a request.
juce::StringArray phraseWords (const juce::String& text);

// Assets/Assist/synonyms.txt. Each line is one group, "said = means": on the left what people
// type, single words or "quoted phrases", separated by commas; on the right the bank's own words
// it stands for (a tag, a category, or a word of the factory sounds' notes). # starts a comment.
//
//     mellow = warm, soft, smooth
//     "boom bap" = hip-hop, vintage, punchy, dirty
class SynonymTable
{
public:
    struct Said
    {
        juce::String text;              // as written
        juce::StringArray words;        // matchWords for one word; phraseWords for a phrase
        bool phrase = false;            // quoted, or more than one word once read (as "lo-fi" is)
    };

    struct Group
    {
        std::vector<Said> said;
        juce::StringArray means;        // as written, lower case
        int line = 0;                   // in the file, from 1
    };

    // One of the bank's words a request reaches through the table.
    struct Expansion
    {
        juce::String word;              // the bank's word as the table writes it ("lo-fi")
        juce::StringArray parts;        // as matchWords reads it ("lo", "fi"): a field that has all of them has the word
        juce::String joined;            // its parts run together ("lofi"), as a tag is also read
        juce::String from;              // the request's word or phrase that reached it ("mellow", "boom bap")
        juce::StringArray fromWords;    // that word or phrase's own words, as matchWords reads them
        size_t group = 0;               // the line of the table, as an index into groups()
    };

    // The table built into Cnoidal, read once, and its text.
    static const SynonymTable& factory();
    static juce::String factoryText();

    // Reads a table. Each line it cannot read, or that repeats something said on an earlier line,
    // is left out and described in `problems` ("line 12: ...").
    static SynonymTable parse (const juce::String& text, juce::StringArray* problems = nullptr);

    // Every bank word the request reaches through the table, in the order the request says them.
    // Phrases are found first, the longest first, and the words a phrase covers are not looked up
    // again one by one. A word the request turns around (see negated) reaches nothing, and nor
    // do the words that turn it, nor a phrase that holds one, unless the phrase itself says the
    // "no" ("no reverb").
    std::vector<Expansion> expand (const juce::String& request) const;

    // Where in phraseWords (request) a word is turned around:
    //  - by "no", "not", "never", "without", "less", or "don't", "isn't" and the other words that
    //    end in "n't" (with the apostrophe or without), before it in the same phrase, with at most
    //    three of "a", "an", "too", "so", "very", "much", "any", "more", "of", "the", "want" and
    //    "need" between: "reverb" in "no reverb", "no more reverb" and "I don't want reverb",
    //    "bright" in "not too bright", "bass" in "not a bass", "pad" in "isn't a pad". A comma or
    //    a full stop ends the phrase: "no, a warm pad" turns nothing.
    //  - by "-free" joined to it: "reverb" in "reverb-free".
    // Each such place maps to the place of the word that turns it.
    static std::map<int, int> negated (const juce::String& request);

    // The request's words for exact matching: matchWords, without the words it turns around and
    // the words that turn them.
    static juce::StringArray askedWords (const juce::String& request);

    const std::vector<Group>& groups() const noexcept   { return list; }

private:
    std::vector<Group> list;
    std::map<juce::String, size_t> byWord;                              // a single word said, to its group
    std::vector<std::pair<juce::StringArray, size_t>> byPhrase;         // a phrase said, to its group: the longest first
};

} // namespace cnoidal::assist
