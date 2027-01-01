// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Synonyms.h"

#include "CnoidalAssets.h"

#include <algorithm>
#include <set>

namespace cnoidal::assist
{

namespace
{
    // Splits text into lower-case words of letters and digits, a plural's "s" taken off
    // ("pads", not "glass"), in order.
    juce::StringArray splitWords (const juce::String& text)
    {
        juce::StringArray words;
        juce::String word;
        const auto flush = [&]
        {
            if (word.length() > 3 && word.endsWithChar ('s') && ! word.endsWith ("ss"))
                word = word.dropLastCharacters (1);
            if (word.isNotEmpty())
                words.add (word);
            word.clear();
        };
        const juce::String lower = text.toLowerCase();
        for (auto p = lower.getCharPointer(); ! p.isEmpty();)
        {
            const juce::juce_wchar c = p.getAndAdvance();
            if (juce::CharacterFunctions::isLetterOrDigit (c)) word += c;
            else flush();
        }
        flush();
        return words;
    }
}

juce::StringArray matchWords (const juce::String& text)
{
    static const juce::StringArray empty { "a", "an", "and", "the", "of", "with", "for", "to", "in", "on", "that", "is", "it", "its", "like",
                                           "some", "very", "more", "less", "sound", "sounds", "synth", "patch", "preset", "make", "me", "my",
                                           "i", "want", "need", "something", "kind", "sort", "really", "bit", "little", "but", "not", "no",
                                           "this", "be", "as", "at", "by", "or", "from", "into", "up", "down", "m1", "m2", "m3", "m4", "plays",
                                           "play", "adds", "add", "sets", "set", "one", "two" };
    juce::StringArray words;
    for (const auto& w : splitWords (text))
        if (! empty.contains (w))
            words.addIfNotAlreadyThere (w);
    return words;
}

juce::StringArray phraseWords (const juce::String& text)
{
    return splitWords (text);
}

juce::String SynonymTable::factoryText()
{
    return juce::String::fromUTF8 (CnoidalAssets::synonyms_txt, CnoidalAssets::synonyms_txtSize);
}

const SynonymTable& SynonymTable::factory()
{
    static const SynonymTable table = parse (factoryText());
    return table;
}

std::map<int, int> SynonymTable::negated (const juce::StringArray& words)
{
    static const juce::StringArray turners { "no", "not", "without", "less" };
    static const juce::StringArray between { "too", "so", "very", "much", "any", "more", "of", "the" };
    std::map<int, int> out;
    for (int i = 0; i < words.size(); ++i)
    {
        if (! turners.contains (words[i])) continue;
        int j = i + 1;
        for (int skipped = 0; j < words.size() && skipped < 3 && between.contains (words[j]); ++j, ++skipped) {}
        if (j < words.size() && ! turners.contains (words[j]))
            out.emplace (j, i);
    }
    return out;
}

juce::StringArray SynonymTable::askedWords (const juce::String& request)
{
    const auto words = phraseWords (request);
    const auto turned = negated (words);
    juce::StringArray asked;
    for (int i = 0; i < words.size(); ++i)
        if (turned.count (i) == 0)
            for (const auto& w : matchWords (words[i]))
                asked.addIfNotAlreadyThere (w);
    return asked;
}

std::vector<SynonymTable::Expansion> SynonymTable::expand (const juce::String& request) const
{
    const auto words = phraseWords (request);
    const auto turned = negated (words);
    std::vector<bool> covered ((size_t) words.size(), false);
    std::vector<std::pair<int, size_t>> found;                  // where in the request, which group; and what was said
    std::map<int, juce::String> said;
    std::map<int, juce::StringArray> saidWords;

    for (const auto& [phrase, group] : byPhrase)
        for (int i = 0; i + phrase.size() <= words.size(); ++i)
        {
            bool same = true, free = true, turnedFromOutside = false;
            for (int k = 0; k < phrase.size() && same; ++k)
            {
                same = words[i + k] == phrase[k];
                free = free && ! covered[(size_t) (i + k)];
                if (const auto t = turned.find (i + k); t != turned.end() && t->second < i) turnedFromOutside = true;
            }
            if (! same || ! free || turnedFromOutside) continue;
            for (int k = 0; k < phrase.size(); ++k) covered[(size_t) (i + k)] = true;
            found.emplace_back (i, group);
            said[i] = phrase.joinIntoString (" ");
            saidWords[i] = matchWords (said[i]);
        }

    for (int i = 0; i < words.size(); ++i)
    {
        if (covered[(size_t) i] || turned.count (i) == 1) continue;
        if (const auto it = byWord.find (words[i]); it != byWord.end())
        {
            found.emplace_back (i, it->second);
            said[i] = words[i];
            saidWords[i] = juce::StringArray (words[i]);
        }
    }
    std::sort (found.begin(), found.end());

    std::vector<Expansion> out;
    for (const auto& [at, group] : found)
        for (const auto& w : list[group].means)
        {
            Expansion e;
            e.word = w;
            e.parts = matchWords (w);
            const auto joined = matchWords (w.removeCharacters ("-&'"));
            e.joined = joined.size() == 1 ? joined[0] : juce::String();
            e.from = said[at];
            e.fromWords = saidWords[at];
            e.group = group;
            if (! e.parts.isEmpty())
                out.push_back (e);
        }
    return out;
}

SynonymTable SynonymTable::parse (const juce::String& text, juce::StringArray* problems)
{
    SynonymTable table;
    std::set<juce::String> saidBefore;          // every word and phrase on a left side so far, as read
    const auto problem = [problems] (int line, const juce::String& what)
    {
        if (problems != nullptr) problems->add ("line " + juce::String (line) + ": " + what);
    };

    const auto lines = juce::StringArray::fromLines (text);
    for (int n = 0; n < lines.size(); ++n)
    {
        const int line = n + 1;
        // the line without its comment: # outside quotes
        const juce::String raw = lines[n];
        juce::String content;
        bool quoted = false;
        for (auto p = raw.getCharPointer(); ! p.isEmpty();)
        {
            const juce::juce_wchar c = p.getAndAdvance();
            if (c == '"') quoted = ! quoted;
            if (c == '#' && ! quoted) break;
            content += c;
        }
        content = content.trim();
        if (content.isEmpty())
            continue;
        if (quoted)                                 { problem (line, "a quote is not closed"); continue; }
        const int equals = content.indexOfChar ('=');
        if (equals < 0)                             { problem (line, "no = between what people say and what it means"); continue; }

        Group group;
        group.line = line;
        bool readable = true;

        // the left side: words and "phrases", separated by commas outside quotes
        juce::StringArray terms;
        {
            const juce::String left = content.substring (0, equals);
            juce::String term;
            bool inside = false;
            for (auto p = left.getCharPointer(); ! p.isEmpty();)
            {
                const juce::juce_wchar c = p.getAndAdvance();
                if (c == '"') inside = ! inside;
                if (c == ',' && ! inside) { terms.add (term.trim()); term.clear(); }
                else term += c;
            }
            terms.add (term.trim());
        }
        for (const auto& term : terms)
        {
            if (term.isEmpty())                     { problem (line, "an empty place on the left"); readable = false; continue; }
            Said said;
            said.text = term;
            const bool inQuotes = term.startsWithChar ('"') && term.endsWithChar ('"') && term.length() >= 2;
            const juce::String bare = inQuotes ? term.substring (1, term.length() - 1) : term;
            const auto words = phraseWords (bare);
            said.phrase = inQuotes || words.size() > 1;
            said.words = said.phrase ? words : matchWords (bare);
            if (said.words.isEmpty())
            {
                problem (line, "\"" + term + "\" is no word anyone's request is matched by");
                readable = false;
                continue;
            }
            const juce::String key = said.words.joinIntoString (" ");
            if (! saidBefore.insert (key).second)   { problem (line, "\"" + term + "\" reads the same as something said before it (plurals and hyphens are read away)"); readable = false; continue; }
            group.said.push_back (said);
        }

        // the right side: the bank's words, as written
        for (const auto& word : juce::StringArray::fromTokens (content.substring (equals + 1), ",", ""))
        {
            const juce::String w = word.trim().toLowerCase();
            if (w.isEmpty())                        { problem (line, "an empty place on the right"); readable = false; continue; }
            if (w.containsChar ('"') || w.containsChar ('='))
                                                    { problem (line, "\"" + w + "\" on the right is not one of the bank's words"); readable = false; continue; }
            group.means.addIfNotAlreadyThere (w);
        }
        if (readable && ! group.said.empty() && ! group.means.isEmpty())
        {
            const size_t at = table.list.size();
            for (const auto& said : group.said)
            {
                if (said.phrase) table.byPhrase.emplace_back (said.words, at);
                else             table.byWord[said.words[0]] = at;
            }
            table.list.push_back (std::move (group));
        }
    }
    std::stable_sort (table.byPhrase.begin(), table.byPhrase.end(), [] (const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    return table;
}

} // namespace cnoidal::assist
