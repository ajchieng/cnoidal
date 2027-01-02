// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SoundCheck.h"

#include "Engine/TextureFactory.h"
#include "Plugin/NameRules.h"

#include <map>
#include <vector>

namespace cnoidal::assist
{

namespace
{
    // Why nothing routed to this setting can be heard, or nullptr when it can: its module is off.
    const char* whyUnheard (int dest, const cno::ParamValues& values, const cno::FxRack& rack)
    {
        using namespace cno;
        for (int o = 0; o < kNumOscs; ++o)
            if (dest >= oscParam (o, 0) && dest < oscParam (o, OscP::Count) && values[oscParam (o, OscP::On)] < 0.5f)
                return "that oscillator is off";
        for (int f = 0; f < kNumFilters; ++f)
            if (dest >= filterParam (f, 0) && dest < filterParam (f, FltP::Count) && values[filterParam (f, FltP::On)] < 0.5f)
                return "that filter is off";

        if (const int fx = fxOfParam (dest); fx >= 0)
        {
            if (! rack.contains (fx)) return "that effect is not in the rack";
            if (values[fxOnParam (fx)] < 0.5f) return "that module is off";
        }

        struct Switch { int first, last, on; };
        static const Switch modules[] = {
            { pid::SubOn, pid::SubDirect, pid::SubOn },           { pid::NoiseOn, pid::NoiseDirect, pid::NoiseOn } };
        for (const auto& m : modules)
            if (dest >= m.first && dest <= m.last && values[m.on] < 0.5f)
                return "that module is off";
        return nullptr;
    }

    // The switch of the module a setting belongs to (the same modules as whyUnheard), or -1.
    int switchOf (int param)
    {
        using namespace cno;
        for (int o = 0; o < kNumOscs; ++o)
            if (param >= oscParam (o, 0) && param < oscParam (o, OscP::Count)) return oscParam (o, OscP::On);
        for (int f = 0; f < kNumFilters; ++f)
            if (param >= filterParam (f, 0) && param < filterParam (f, FltP::Count)) return filterParam (f, FltP::On);
        if (const int fx = fxOfParam (param); fx >= 0) return fxOnParam (fx);
        if (param >= pid::SubOn && param <= pid::SubDirect) return pid::SubOn;
        if (param >= pid::NoiseOn && param <= pid::NoiseDirect) return pid::NoiseOn;
        return -1;
    }
}

juce::StringArray unheardChanges (const Patch& patchBefore, const cno::ParamValues& before, const Patch& patch, const cno::ParamValues& values)
{
    using namespace cno;
    const auto& table = paramTable();
    std::map<int, juce::StringArray> moved;             // by the module's switch
    for (int p = 0; p < kNumParams; ++p)
    {
        // (as differences() counts a change: a value only read back from a preset is not one)
        if (std::abs (table[(size_t) p].toNorm (before[p]) - table[(size_t) p].toNorm (values[p])) <= 1.0e-6f)
            continue;
        const int on = switchOf (p);
        if (on >= 0 && whyUnheard (p, before, patchBefore.fxRack) != nullptr && whyUnheard (p, values, patch.fxRack) != nullptr)
            moved[on].add (paramInfo (p).id);
    }

    juce::StringArray problems;
    for (const auto& [on, ids] : moved)
    {
        const juce::String sw = paramInfo (on).id;
        const juce::String list = ids.size() == 1 ? ids[0] : ids.joinIntoString (", ", 0, ids.size() - 1) + " and " + ids[ids.size() - 1];
        problems.add ("changes " + list + ", but " + sw + " is false before the change and after it, so none of that is heard: set " + sw
                      + " to true if the request wants more of it, or leave those settings as they were");
    }
    return problems;
}

juce::StringArray bankRuleProblems (const Patch& patch, const cno::ParamValues& values)
{
    using namespace cno;
    juce::StringArray problems;

    if (patch.notes.isEmpty())
        problems.add ("has no description");

    // every named macro does something, and every macro that does something has a name
    for (int m = 0; m < kNumMacros; ++m)
    {
        bool used = false;
        for (int i = 0; i < patch.matrix.count; ++i)
            used = used || patch.matrix.c[i].source == ModSrc::Macro1 + m || patch.matrix.c[i].via == ModSrc::Macro1 + m;
        const bool named = patch.macroName[m] != "MACRO " + juce::String (m + 1);
        if (used != named)
            problems.add ("macro " + juce::String (m + 1) + (used ? " is used but has no name" : " has a name but does nothing"));
        if (named && ! patch.notes.contains ("M" + juce::String (m + 1)))
            problems.add ("the description does not say what M" + juce::String (m + 1) + " does");
    }

    // modulation that cannot have any effect
    for (int i = 0; i < patch.matrix.count; ++i)
    {
        const auto& c = patch.matrix.c[i];
        const auto& dest = paramInfo (c.dest);
        if (c.amount == 0.0f)
            problems.add ("a route to " + juce::String (dest.id) + " has no depth");
        if (const char* why = whyUnheard (c.dest, values, patch.fxRack))
            problems.add (juce::String (dest.id) + " is modulated but " + why);
    }

    return problems;
}

namespace
{
    bool macroMoves (const cno::ModMatrix& matrix, int macro)
    {
        for (int i = 0; i < matrix.count; ++i)
            if (matrix.c[i].source == cno::ModSrc::Macro1 + macro || matrix.c[i].via == cno::ModSrc::Macro1 + macro)
                return true;
        return false;
    }

    // The notes without what they say macro `macro` does, when they say it the way the factory
    // bank does ("M1 cutoff, M2 space."): the clause from its tag to the next comma or full stop
    // goes. Anything else (a clause that speaks of two macros, a tag that is still there after)
    // and the notes come back as they were.
    juce::String withoutMacro (const juce::String& notes, int macro)
    {
        const juce::String tag = "M" + juce::String (macro + 1);
        const int at = notes.indexOf (tag);
        if (at < 0) return notes;

        int end = at;
        while (end < notes.length() && ! juce::String (",;.").containsChar (notes[end])) ++end;
        const juce::String clause = notes.substring (at + tag.length(), end);
        for (int other = 0; other < cno::kNumMacros; ++other)
            if (clause.contains ("M" + juce::String (other + 1)))
                return notes;

        juce::String head = notes.substring (0, at).trimEnd(), tail = notes.substring (end);
        if (head.endsWithIgnoreCase (" and")) head = head.dropLastCharacters (4).trimEnd();
        if (head.endsWithChar (',') || head.endsWithChar (';'))
            head = head.dropLastCharacters (1).trimEnd();
        else if (tail.startsWithChar (',') || tail.startsWithChar (';'))
            tail = (head.isEmpty() ? "" : " ") + tail.substring (1).trimStart();
        if (tail.startsWithChar ('.') && (head.isEmpty() || head.endsWithChar ('.')))
            tail = tail.substring (1);

        const juce::String result = (head + tail).trim();
        return result.contains (tag) || result.isEmpty() ? notes : result;
    }
}

juce::StringArray dropLeftoverRoutes (Patch& patch, const cno::ParamValues& values, const cno::ModMatrix& before)
{
    juce::StringArray dropped;
    for (int i = patch.matrix.count - 1; i >= 0; --i)
    {
        const auto& c = patch.matrix.c[i];
        const int was = before.find (c.source, c.dest);
        if (was < 0 || whyUnheard (c.dest, values, patch.fxRack) == nullptr)
            continue;
        const auto& old = before.c[was];
        if (! juce::exactlyEqual (old.amount, c.amount) || old.bipolar != c.bipolar || old.via != c.via)
            continue;                                                   // the reply touched it: its author is asked
        dropped.insert (0, "route " + juce::String (cno::modSourceId (c.source)) + " -> " + juce::String (cno::paramInfo (c.dest).id)
                              + ": removed, because " + whyUnheard (c.dest, values, patch.fxRack));
        patch.matrix.remove (i);
    }

    // a macro that only moved what is gone has nothing to be named for
    if (! dropped.isEmpty())
        for (int m = 0; m < cno::kNumMacros; ++m)
        {
            const juce::String unnamed = "MACRO " + juce::String (m + 1);
            if (macroMoves (before, m) && ! macroMoves (patch.matrix, m) && patch.macroName[m] != unnamed)
            {
                dropped.add ("macro " + juce::String (m + 1) + " (" + patch.macroName[m] + "): no longer moves anything, so it is unnamed again");
                patch.macroName[m] = unnamed;
                patch.notes = withoutMacro (patch.notes, m);
            }
        }
    return dropped;
}

juce::StringArray switchOnEdited (Patch& patch, cno::ParamValues& values, const cno::ParamValues& before)
{
    using namespace cno;
    struct Module { int first, end, on, fx; };                 // settings first..end-1, switched by `on`; fx: the effect, or -1
    std::vector<Module> modules;
    for (int o = 0; o < kNumOscs; ++o)       modules.push_back ({ oscParam (o, 0), oscParam (o, OscP::Count), oscParam (o, OscP::On), -1 });
    for (int f = 0; f < kNumFilters; ++f)    modules.push_back ({ filterParam (f, 0), filterParam (f, FltP::Count), filterParam (f, FltP::On), -1 });
    modules.push_back ({ pid::SubOn, pid::SubDirect + 1, pid::SubOn, -1 });
    modules.push_back ({ pid::NoiseOn, pid::NoiseDirect + 1, pid::NoiseOn, -1 });
    for (int fx = 0; fx < Fx::Count; ++fx)   modules.push_back ({ fxOnParam (fx), fxOnParam (fx) + fxParamCount (fx), fxOnParam (fx), fx });

    juce::StringArray switched;
    for (const auto& m : modules)
    {
        if (values[m.on] > 0.5f || before[m.on] > 0.5f)
            continue;                                               // heard, or switched off by the change itself

        // (as in differences: a value that only went through the preset format and back is no change)
        juce::StringArray moved;
        bool lowered = false;
        for (int p = m.first; p < m.end; ++p)
        {
            const auto& info = paramInfo (p);
            const float by = info.toNorm (values[p]) - info.toNorm (before[p]);
            if (p == m.on || std::abs (by) <= 1.0e-6f)
                continue;
            moved.add (info.id);
            lowered = lowered || (by < 0.0f && (info.type == PType::Float || info.type == PType::Int));
        }
        if (moved.isEmpty() || lowered)
            continue;                                               // a setting turned down may have meant less of it: off is least

        values[m.on] = 1.0f;
        if (m.fx >= 0)
        {
            const FxRack rack = FxRack::adding (patch.fxRack, m.fx, values.v);
            if (! rack.contains (m.fx))
            {
                values[m.on] = 0.0f;                                // no room: the rack's effects that are on stay
                continue;
            }
            patch.fxRack = rack;
        }
        switched.add (juce::String (paramInfo (m.on).id) + ": switched on, because the change set " + moved.joinIntoString (", ")
                      + ", which do nothing while it is off");
    }
    return switched;
}

juce::StringArray designProblems (const Patch&, const cno::ParamValues& values)
{
    using namespace cno;
    juce::StringArray problems;

    bool anySource = values[pid::SubOn] > 0.5f || values[pid::NoiseOn] > 0.5f;
    for (int o = 0; o < kNumOscs; ++o)
        anySource = anySource || values[oscParam (o, OscP::On)] > 0.5f;
    if (! anySource)
        problems.add ("no oscillator, sub or noise is switched on, so the sound is silent");

    // cross modulation needs its source switched on
    static const int sourceSwitch[XmodSrc::Count] = { oscParam (0, OscP::On), oscParam (1, OscP::On), oscParam (2, OscP::On), pid::SubOn, pid::NoiseOn };
    for (int o = 0; o < kNumOscs; ++o)
    {
        if (values[oscParam (o, OscP::On)] < 0.5f) continue;
        const int mode = juce::roundToInt (values[oscParam (o, OscP::XmodMode)]);
        const int source = juce::jlimit (0, (int) XmodSrc::Count - 1, juce::roundToInt (values[oscParam (o, OscP::XmodSrc)]));
        if (mode != XmodMode::Off && values[oscParam (o, OscP::Xmod)] > 0.0f && values[sourceSwitch[source]] < 0.5f)
            problems.add (juce::String (paramInfo (oscParam (o, OscP::XmodSrc)).id) + " names a source that is switched off, so the cross modulation does nothing");
    }

    return problems;
}

namespace
{
    // A real instrument named in a word, and the factory sample that would make the word true
    // (part of its name, "*Keys" for any sample of that kind, or several of these with | between).
    // nullptr: no sample does. No sample is a piano: Felt Piano does not sound like one (see
    // vouchesForNothing). The keys a sound is called are a keyboard instrument's, so an organ's,
    // not any sample filed under Keys (a kalimba, a glass hit); one plucked string can be the
    // plucked string's, but strings, the ensemble, only the string ensemble's.
    struct Promise { const char* word; const char* sample; };

    const std::vector<Promise>& promises()
    {
        static const std::vector<Promise> list {
            { "piano", nullptr }, { "keys", "Organ" }, { "ep", nullptr }, { "organ", "Organ" }, { "harpsichord", nullptr },
            { "clav", nullptr }, { "celesta", nullptr }, { "vibraphone", nullptr }, { "xylophone", nullptr }, { "glockenspiel", nullptr },
            { "marimba", "Marimba" }, { "kalimba", "Kalimba" }, { "accordion", nullptr }, { "harmonica", nullptr },
            { "guitar", nullptr }, { "banjo", nullptr }, { "sitar", nullptr }, { "ukulele", nullptr }, { "harp", nullptr },
            { "cello", nullptr }, { "violin", nullptr }, { "viola", nullptr }, { "fiddle", nullptr }, { "orchestra", nullptr },
            { "orchestral", nullptr }, { "string", "String" }, { "strings", "Analog Strings" }, { "brass", "Brass" }, { "horn", "Brass" },
            { "trumpet", nullptr }, { "trombone", nullptr }, { "tuba", nullptr }, { "sax", nullptr }, { "saxophone", nullptr }, { "flute", nullptr },
            { "clarinet", nullptr }, { "oboe", nullptr }, { "bassoon", nullptr }, { "piccolo", nullptr }, { "bagpipe", nullptr },
            { "kick", "Kick" }, { "snare", "Snare" }, { "tom", "Tom" }, { "cymbal", "Crash" }, { "cowbell", "Cowbell" } };
        return list;
    }

    // Factory samples that make no name or category true, though their own names promise an
    // instrument: listened to, Felt Piano did not sound like a felt piano (31 December 2026).
    bool vouchesForNothing (const cno::FactorySampleInfo& sample)
    {
        return juce::String (sample.name) == "Felt Piano";
    }

    // The factory samples the oscillators that are switched on play, that can make a name true.
    std::vector<const cno::FactorySampleInfo*> samplesPlaying (const Patch& patch, const cno::ParamValues& values)
    {
        std::vector<const cno::FactorySampleInfo*> playing;
        for (int o = 0; o < cno::kNumOscs; ++o)
        {
            const int type = juce::roundToInt (values[cno::oscParam (o, cno::OscP::Type)]);
            const juce::String& reference = patch.osc[o].sample;
            if (values[cno::oscParam (o, cno::OscP::On)] < 0.5f || type == cno::OscType::Wavetable || ! reference.startsWith ("factory:")
                || values[cno::oscParam (o, cno::OscP::Level)] < 0.05f)                 // (turned down: not heard, as one that only drives FM)
                continue;
            if (const int index = cno::findFactorySample (reference.substring (8).toStdString()); index >= 0 && ! vouchesForNothing (cno::factorySampleInfo (index)))
                playing.push_back (&cno::factorySampleInfo (index));
        }
        return playing;
    }

    bool plays (const std::vector<const cno::FactorySampleInfo*>& playing, const char* sample)
    {
        if (sample == nullptr) return false;
        for (const auto& wanted : juce::StringArray::fromTokens (sample, "|", {}))
            for (const auto* s : playing)
                if (wanted.startsWith ("*") ? juce::String (s->category) == wanted.substring (1) : juce::String (s->name).containsIgnoreCase (wanted))
                    return true;
        return false;
    }

    // Words before "keys" that make them the keyboard's: "across the keys", "the higher keys",
    // "hold two keys", "held keys", "minor keys", "hold down keys".
    bool keyboardsKeys (const juce::String& before)
    {
        static const juce::StringArray words { "the", "any", "every", "all", "both", "few", "several", "many", "more", "other", "different",
                                               "these", "those", "your", "its", "one", "two", "three", "four", "high", "higher", "highest",
                                               "low", "lower", "lowest", "upper", "top", "bottom", "black", "white", "same", "neighbouring",
                                               "held", "down", "across", "adjacent", "single", "minor", "major" };
        return words.contains (before);
    }

    // The instrument a text promises that none of the samples playing makes true, or empty. In a
    // name every word counts. Notes are sentences, where some of these words mean something else:
    // the keys of the keyboard, a vibrato that kicks in, the resonator's tuned strings, a string of
    // notes, and a drum that a sound filed under anything but Drums names as another part of the
    // track ("stays out of the kick's way"). Words are read as the name rules read them
    // (names::words), a capital in the middle of one starting the next ("PianoRoll").
    juce::String promisedIn (const juce::String& text, const std::vector<const cno::FactorySampleInfo*>& playing,
                             bool sentences = false, const juce::String& category = {})
    {
        static const juce::StringArray drums { "kick", "snare", "tom", "cymbal", "cowbell" };
        const juce::StringArray words = names::words (text, false, true);
        for (int i = 0; i < words.size(); ++i)
        {
            const juce::String& w = words[i];
            const juce::String one = w.length() > 3 && w.endsWithChar ('s') && ! w.endsWith ("ss") ? w.dropLastCharacters (1) : w;   // "horns", "strings"
            if (sentences)
            {
                const juce::String& before = words[i - 1];          // (empty before the first word and after the last)
                const juce::String& after = words[i + 1];
                if ((w == "keys" && keyboardsKeys (before)) || ((w == "kick" || w == "kicks") && after == "in")
                    || ((w == "string" || w == "strings") && before == "tuned") || (w == "string" && after == "of")
                    || (category != "Drums" && drums.contains (one)))
                    continue;
            }
            for (const auto& p : promises())
                if ((w == p.word || one == p.word) && ! plays (playing, p.sample))
                    return p.word;
        }
        return {};
    }
}

namespace
{
    // A text's words as namedInRequest reads them: as the name rules read words (names::plain),
    // with a mark of their own for what can open or end a name: "\"" for a quotation mark, ":"
    // for a colon, "." for a line's end, a full stop, a comma and every other mark. A space of any
    // width only separates words, and so does a hyphen, a dash or an apostrophe between two
    // letters or digits ("lo-fi", "Juno's", "don't"); a character that does not show is not there.
    juce::StringArray namingWords (const juce::String& text)
    {
        std::vector<juce::juce_wchar> chars;
        for (const juce::juce_wchar c : text)
            if (names::plain (c) != 0)
                chars.push_back (c >= 0xff01 && c <= 0xff5e ? c - 0xfee0 : c);       // (a full-width mark as ASCII's)
        const auto inWord = [&chars] (size_t i)
        {
            const juce::juce_wchar p = i < chars.size() ? names::plain (chars[i]) : (juce::juce_wchar) ' ';
            return p != ' ' && p != '-';
        };
        const auto space = [] (juce::juce_wchar c)
        {
            return c == ' ' || c == '\t' || c == 0xa0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200a) || c == 0x202f || c == 0x205f || c == 0x3000;
        };
        const auto quote = [] (juce::juce_wchar c)
        {
            return c == '"' || c == '\'' || c == '`' || c == 0xab || c == 0xbb || (c >= 0x2018 && c <= 0x201f) || c == 0x2039 || c == 0x203a
                || (c >= 0x300c && c <= 0x300f);
        };

        juce::StringArray out;
        std::vector<juce::juce_wchar> word;
        const auto flush = [&]
        {
            if (word.empty()) return;
            word.push_back (0);
            out.add (juce::String (juce::CharPointer_UTF32 (word.data())));
            word.clear();
        };
        for (size_t i = 0; i < chars.size(); ++i)
        {
            const juce::juce_wchar c = chars[i];
            if (inWord (i))                                                             word.push_back (names::plain (c));
            else if (space (c))                                                         flush();
            else if ((names::plain (c) == '-' || c == '\'' || c == 0x2019) && ! word.empty() && inWord (i + 1)) flush();
            else                                                                        { flush(); out.add (quote (c) ? "\"" : c == ':' ? ":" : "."); }
        }
        flush();
        return out;
    }

    // Whether the musician's own words give the sound this name: "call it Midnight Piano", "named
    // Juno Nights", "name it ...", "name: ...". Words are compared as the name rules read them, so
    // capitals make no difference, and the name may be in quotation marks. It must be the whole
    // of the name they gave: it ends where theirs does, at the end, a line's end, a quotation mark
    // or another mark, or before "please", "thanks", "and", "but" or "with" ("call it 808 Heaven"
    // does not give the name "808"). A naming word after "not", "never", "don't" or another "n't"
    // gives no name ("don't call it Juno"), nor does "name" alone ("the name Juno is on my
    // keyboard"). That a request merely holds the name's words does not make the name theirs:
    // asked for "an electric piano", a model that calls its sound "Electric Piano" has named it
    // itself.
    bool namedInRequest (const juce::String& name, const juce::String& asked)
    {
        const auto isMark = [] (const juce::String& w) { return w == "\"" || w == ":" || w == "."; };
        juce::StringArray wanted = namingWords (name);
        while (! wanted.isEmpty() && isMark (wanted[0])) wanted.remove (0);
        while (! wanted.isEmpty() && isMark (wanted[wanted.size() - 1])) wanted.remove (wanted.size() - 1);
        if (wanted.isEmpty() || asked.isEmpty())
            return false;

        static const std::vector<juce::StringArray> namings { { "call", "it" }, { "call", "this" }, { "called" }, { "named" }, { "name", "it" },
                                                              { "name", "this" }, { "name", ":" }, { "titled" }, { "title", "it" } };
        static const juce::StringArray nots { "not", "never", "dont", "doesnt", "isnt", "arent", "wasnt", "didnt", "cant", "wont", "shouldnt", "aint" };
        static const juce::StringArray nameEndsBefore { "please", "thanks", "thank", "and", "but", "with" };
        const juce::StringArray said = namingWords (asked);          // (out of range, a word is empty)
        for (int i = 0; i < said.size(); ++i)
            for (const auto& naming : namings)
            {
                bool here = i + naming.size() <= said.size();
                for (int k = 0; here && k < naming.size(); ++k) here = said[i + k] == naming[k];
                int before = i - 1;                                  // "don't call it", "do not name it", "never ever call it"
                if (said[before] == "ever") --before;
                if (! here || nots.contains (said[before]) || (said[before] == "t" && said[before - 1].endsWithChar ('n')))
                    continue;
                int at = i + naming.size();
                while (said[at] == "\"" || said[at] == ":") ++at;
                bool same = at + wanted.size() <= said.size();
                for (int k = 0; same && k < wanted.size(); ++k) same = said[at + k] == wanted[k];
                const juce::String& next = said[at + wanted.size()];
                if (same && (next.isEmpty() || isMark (next) || nameEndsBefore.contains (next)))
                    return true;
            }
        return false;
    }
}

juce::StringArray nameProblems (const Patch& patch, const cno::ParamValues& values, const Patch* before,
                                const cno::ParamValues* valuesBefore, const juce::String& asked)
{
    juce::StringArray problems;
    const auto playing = samplesPlaying (patch, values);
    const bool newName = before == nullptr || patch.name != before->name;
    const bool newNotes = before == nullptr || patch.notes != before->notes;
    const bool newCategory = before == nullptr || patch.category != before->category;

    // A title the change left alone is looked at again where the change took away the sample that
    // made it true ("Hall Organ", once its oscillator plays a wavetable): what was true of the
    // sound before and is not any more. What was not true before either stays the sound's own.
    const bool compare = before != nullptr && valuesBefore != nullptr;
    const auto playedBefore = compare ? samplesPlaying (*before, *valuesBefore) : playing;

    static const std::map<juce::String, const char*> categories { { "Keys", "*Keys" }, { "Strings", "Analog Strings" }, { "Brass", "Brass" } };
    const auto filedTruly = [&patch] (const std::vector<const cno::FactorySampleInfo*>& samples)
    {
        const auto it = categories.find (patch.category);
        const bool organ = patch.category == "Keys" && plays (samples, "Organ");
        return it == categories.end() || plays (samples, it->second) || organ;
    };

    if (namedInRequest (patch.name, asked))
    {
        // the musician's own name for it: theirs to choose, whatever it says
    }
    else if (newName)
    {
        if (const juce::String denied = deniedWordIn (patch.name); denied.isNotEmpty())
            problems.add ("the name \"" + patch.name + "\" uses \"" + denied + "\", the name of a maker, an instrument model or a drum machine: "
                          "name the sound for what it sounds like instead");
        else if (const juce::String word = promisedIn (patch.name, playing); word.isNotEmpty())
            problems.add ("the name \"" + patch.name + "\" promises a real " + word + ", which this synth sound is not: name it for what it "
                          "sounds like, with no instrument in the name");
        else if (const juce::String refused = refusedNameWordIn (patch.name); refused.isNotEmpty())
            problems.add ("the name \"" + patch.name + "\" uses \"" + refused + "\", which hints at an instrument, and no name may use "
                          + refusedNameWords().joinIntoString (", ") + ": name the sound for what it sounds like instead");
    }
    else if (const juce::String word = promisedIn (patch.name, playing); word.isNotEmpty() && promisedIn (patch.name, playedBefore).isEmpty())
    {
        problems.add ("the name \"" + patch.name + "\" promises a real " + word + ", which the sound no longer is now that it does not play that "
                      "instrument's sample: name it for what it sounds like, with no instrument in the name");
    }

    if (newNotes)
    {
        if (const juce::String denied = deniedWordIn (patch.notes); denied.isNotEmpty())
            problems.add ("the notes use \"" + denied + "\", the name of a maker, an instrument model or a drum machine: leave it out");
        else if (const juce::String word = promisedIn (patch.notes, playing, true, patch.category); word.isNotEmpty())
            problems.add ("the notes compare the sound to a real " + word + ", which it is not: say what it sounds like instead");
    }
    else if (const juce::String word = promisedIn (patch.notes, playing, true, patch.category);
             word.isNotEmpty() && promisedIn (patch.notes, playedBefore, true, patch.category).isEmpty())
    {
        problems.add ("the notes compare the sound to a real " + word + ", which it no longer is now that it does not play that instrument's "
                      "sample: say what it sounds like instead");
    }

    if (! filedTruly (playing) && (newCategory || filedTruly (playedBefore)))
        problems.add ("the category " + patch.category + " is for a sound built on a sample of that instrument, which this synth sound is "
                      "not: file it under what it does (Pluck, Chords, Lead, Pad or another)");
    return problems;
}

} // namespace cnoidal::assist
