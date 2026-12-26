#include "SoundCheck.h"

namespace cnoidal::assist
{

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
        for (int o = 0; o < kNumOscs; ++o)
            if (c.dest >= oscParam (o, 0) && c.dest < oscParam (o, OscP::Count) && values[oscParam (o, OscP::On)] < 0.5f)
                problems.add (juce::String (dest.id) + " is modulated but that oscillator is off");
        for (int f = 0; f < kNumFilters; ++f)
            if (c.dest >= filterParam (f, 0) && c.dest < filterParam (f, FltP::Count) && values[filterParam (f, FltP::On)] < 0.5f)
                problems.add (juce::String (dest.id) + " is modulated but that filter is off");

        struct Switch { int first, last, on; };
        static const Switch effects[] = {
            { pid::DistOn, pid::DistLevel, pid::DistOn },         { pid::CompOn, pid::CompMix, pid::CompOn },
            { pid::MbOn, pid::MbOut, pid::MbOn },                 { pid::ChorusOn, pid::ChorusMix, pid::ChorusOn },
            { pid::FlangerOn, pid::FlangerMix, pid::FlangerOn },  { pid::PhaserOn, pid::PhaserMix, pid::PhaserOn },
            { pid::DelayOn, pid::DelayMix, pid::DelayOn },        { pid::ReverbOn, pid::ReverbMix, pid::ReverbOn },
            { pid::EqOn, pid::EqHighGain, pid::EqOn },            { pid::FxfOn, pid::FxfMix, pid::FxfOn },
            { pid::HyperOn, pid::HyperMix, pid::HyperOn },        { pid::SubOn, pid::SubDirect, pid::SubOn },
            { pid::NoiseOn, pid::NoiseDirect, pid::NoiseOn } };
        for (const auto& e : effects)
            if (c.dest >= e.first && c.dest <= e.last && values[e.on] < 0.5f)
                problems.add (juce::String (dest.id) + " is modulated but that module is off");
    }

    return problems;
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
