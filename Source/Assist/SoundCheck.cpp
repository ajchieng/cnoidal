#include "SoundCheck.h"

namespace cnoidal::assist
{

namespace
{
    // Why nothing routed to this setting can be heard, or nullptr when it can: its module is off.
    const char* whyUnheard (int dest, const cno::ParamValues& values)
    {
        using namespace cno;
        for (int o = 0; o < kNumOscs; ++o)
            if (dest >= oscParam (o, 0) && dest < oscParam (o, OscP::Count) && values[oscParam (o, OscP::On)] < 0.5f)
                return "that oscillator is off";
        for (int f = 0; f < kNumFilters; ++f)
            if (dest >= filterParam (f, 0) && dest < filterParam (f, FltP::Count) && values[filterParam (f, FltP::On)] < 0.5f)
                return "that filter is off";

        struct Switch { int first, last, on; };
        static const Switch modules[] = {
            { pid::DistOn, pid::DistLevel, pid::DistOn },         { pid::CompOn, pid::CompMix, pid::CompOn },
            { pid::MbOn, pid::MbOut, pid::MbOn },                 { pid::ChorusOn, pid::ChorusMix, pid::ChorusOn },
            { pid::FlangerOn, pid::FlangerMix, pid::FlangerOn },  { pid::PhaserOn, pid::PhaserMix, pid::PhaserOn },
            { pid::DelayOn, pid::DelayMix, pid::DelayOn },        { pid::ReverbOn, pid::ReverbMix, pid::ReverbOn },
            { pid::EqOn, pid::EqHighGain, pid::EqOn },            { pid::FxfOn, pid::FxfMix, pid::FxfOn },
            { pid::HyperOn, pid::HyperMix, pid::HyperOn },        { pid::SubOn, pid::SubDirect, pid::SubOn },
            { pid::NoiseOn, pid::NoiseDirect, pid::NoiseOn } };
        for (const auto& m : modules)
            if (dest >= m.first && dest <= m.last && values[m.on] < 0.5f)
                return "that module is off";
        return nullptr;
    }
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
        if (const char* why = whyUnheard (c.dest, values))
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
        if (was < 0 || whyUnheard (c.dest, values) == nullptr)
            continue;
        const auto& old = before.c[was];
        if (! juce::exactlyEqual (old.amount, c.amount) || old.bipolar != c.bipolar || old.via != c.via)
            continue;                                                   // the reply touched it: its author is asked
        dropped.insert (0, "route " + juce::String (cno::modSourceId (c.source)) + " -> " + juce::String (cno::paramInfo (c.dest).id)
                              + ": removed, because " + whyUnheard (c.dest, values));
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

} // namespace cnoidal::assist
