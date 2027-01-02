// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "BankQuality.h"
#include "PresetBuilder.h"
#include "PresetTags.h"

#include "Assist/SoundCheck.h"

#include <set>

namespace cnoidal
{

namespace
{
    using namespace cno;

    bool routed (const Patch& patch, int source)
    {
        for (int i = 0; i < patch.matrix.count; ++i)
            if (patch.matrix.c[i].source == source || patch.matrix.c[i].via == source)
                return true;
        return false;
    }

    bool routedTo (const Patch& patch, int param)
    {
        for (int i = 0; i < patch.matrix.count; ++i)
            if (patch.matrix.c[i].dest == param)
                return true;
        return false;
    }

    bool anyOsc (const ParamValues& v, const std::function<bool (int)>& test)
    {
        for (int o = 0; o < kNumOscs; ++o)
            if (v[oscParam (o, OscP::On)] > 0.5f && test (o))
                return true;
        return false;
    }

    bool isEffectMix (int param)
    {
        static const std::set<int> mixes { pid::DistMix, pid::CompMix, pid::ChorusMix, pid::FlangerMix, pid::PhaserMix,
                                           pid::DelayMix, pid::ReverbMix, pid::FxfMix, pid::HyperMix };
        return mixes.count (param) > 0;
    }

    // Whether the sound does what an expression or engine tag says it does. Character and genre
    // tags are a matter of ear and are not checked.
    juce::String claimProblem (const juce::String& tag, const Patch& patch, const ParamValues& v)
    {
        const auto oscType = [&v] (int type) { return anyOsc (v, [&v, type] (int o) { return juce::roundToInt (v[oscParam (o, OscP::Type)]) == type; }); };
        bool does = true;
        if      (tag == "velocity")         does = routed (patch, ModSrc::Velocity);
        else if (tag == "mod-wheel")        does = routed (patch, ModSrc::ModWheel);
        else if (tag == "aftertouch")       does = routed (patch, ModSrc::Aftertouch);
        else if (tag == "mpe")              does = v[pid::MpeOn] > 0.5f;
        else if (tag == "wavetable")        does = oscType (OscType::Wavetable);
        else if (tag == "sample")           does = oscType (OscType::Sample);
        else if (tag == "granular")         does = oscType (OscType::Granular);
        else if (tag == "fm")               does = anyOsc (v, [&] (int o) { return juce::roundToInt (v[oscParam (o, OscP::XmodMode)]) == XmodMode::FM
                                                                          && (v[oscParam (o, OscP::Xmod)] > 0.0f || routedTo (patch, oscParam (o, OscP::Xmod))); });
        else if (tag == "warp")             does = anyOsc (v, [&] (int o) { return juce::roundToInt (v[oscParam (o, OscP::WarpMode)]) != WarpMode::None
                                                                          && (v[oscParam (o, OscP::Warp)] > 0.0f || routedTo (patch, oscParam (o, OscP::Warp))); });
        else if (tag == "parallel-filter")  does = v[pid::FilterRouting] < 0.5f && v[filterParam (0, FltP::On)] > 0.5f && v[filterParam (1, FltP::On)] > 0.5f;
        else if (tag == "sequencer")        does = routed (patch, ModSrc::Seq1) || routed (patch, ModSrc::Seq2);
        else if (tag == "arp")              does = v[pid::ArpOn] > 0.5f;
        else if (tag == "unison")           does = anyOsc (v, [&v] (int o) { return juce::roundToInt (v[oscParam (o, OscP::UniVoices)]) > 1; });
        else if (tag == "glide")            does = v[pid::GlideTime] >= 0.0595f;     // 60 ms or more: a slide you hear, not a smoothing
        else if (tag == "mono")             does = juce::roundToInt (v[pid::VoiceMode]) != VoiceMode::Poly;
        else if (tag == "cnoidal")          does = anyOsc (v, [&] (int o)
                                            {
                                                const int t = findFactoryTable (patch.osc[o].table.fromFirstOccurrenceOf ("factory:", false, false).toStdString());
                                                return juce::roundToInt (v[oscParam (o, OscP::Type)]) == OscType::Wavetable && patch.osc[o].table.startsWith ("factory:")
                                                    && t >= 0 && juce::String (factoryTableInfo (t).category) == "Cnoidal";
                                            });
        else if (tag == "microtonal")       does = ! patch.tuning.isUsual()
                                                   || anyOsc (v, [&v] (int o) { return std::abs (v[oscParam (o, OscP::Fine)]) >= 10.0f; });
        return does ? juce::String() : "is tagged " + tag + " and does not use it";
    }
}

// The rules for a factory sound, on top of the ones every sound in the bank keeps: no denied words
// and no false or unknown tags for every sound, and the rest for a sound in a pack. They are the
// checkable half of docs/preset-style-guide.md.
juce::StringArray factoryRuleProblems (const Patch& patch, const ParamValues& v)
{
    juce::StringArray problems;
    const juce::String& category = patch.category;

    if (const juce::String word = bank::deniedWordIn (patch.name + " " + patch.notes); word.isNotEmpty())
        problems.add ("names a maker, model or artist (\"" + word + "\")");
    if (const juce::String problem = patch.tuning.problem(); problem.isNotEmpty())
        problems.add ("carries a tuning that cannot be played: " + problem);

    // A sound made after docs/presets-500-plan.md is named for what it sounds like: no genre, scene
    // or culture (rule R3), and no real instrument unless it plays that instrument's sample (the
    // rule ASK's sounds keep). Names from before the plan stay as they are.
    if (! quality::predatesPlan (patch.name))
    {
        if (const juce::String word = genreWordIn (patch.name); word.isNotEmpty())
            problems.add ("has a genre, scene or culture word in its name (\"" + word + "\"): say what it sounds like, and put the scene in its tags and notes");
        problems.addArray (assist::nameProblems (patch, v));
    }
    if (const juce::String word = cnoidal::refusedNameWordIn (patch.name); word.isNotEmpty())
        problems.add ("has \"" + word + "\" in its name, which hints at an instrument (Plugin/NameRules.h)");

    // ---- tags: any tag a sound carries is from the list and true of it, in a pack or not
    for (const auto& tag : patch.tags)
    {
        if (! bank::isKnownTag (tag))
            problems.add ("has the tag \"" + tag + "\", which is not in docs/preset-tags.md");
        else if (const auto claim = claimProblem (tag, patch, v); claim.isNotEmpty())
            problems.add (claim);
    }
    if (patch.pack.isEmpty())
        return problems;

    // ---- name and notes
    juce::StringArray words;
    words.addTokens (patch.name, " ", {});
    words.removeEmptyStrings();
    if (words.size() > 3 || patch.name.length() > 24)
        problems.add ("has a name longer than three words or 24 letters");
    if (patch.notes.isEmpty())
        problems.add ("has no notes");

    if (patch.tags.size() < 2)
        problems.add ("has fewer than two tags");

    // ---- what every factory sound starts with
    if (juce::roundToInt (v[pid::Oversample]) != 1)
        problems.add ("does not play at QUALITY 2x");
    if (v[pid::LimiterOn] < 0.5f)
        problems.add ("has the limiter off");

    // ---- expression
    static const juce::StringArray noVelocity { "FX", "Texture", "Cinematic" };
    if (! noVelocity.contains (category) && ! routed (patch, ModSrc::Velocity))
        problems.add ("does not answer velocity (no route from Velocity)");
    static const juce::StringArray wheel { "Lead", "Pad", "Bass", "Keys", "Strings", "Brass" };
    if (wheel.contains (category) && ! routed (patch, ModSrc::ModWheel))
        problems.add ("has no mod wheel route");

    // ---- macros: each one used is described, and at most one only turns an effect up
    int mixOnly = 0;
    for (int m = 0; m < kNumMacros; ++m)
    {
        const int source = ModSrc::Macro1 + m;
        int routes = 0, mixes = 0;
        for (int i = 0; i < patch.matrix.count; ++i)
            if (patch.matrix.c[i].source == source)
            {
                ++routes;
                if (isEffectMix (patch.matrix.c[i].dest)) ++mixes;
            }
        if (routes == 0)
            continue;
        if (routes == mixes) ++mixOnly;
        if (! patch.notes.contains ("M" + juce::String (m + 1)))
            problems.add ("uses M" + juce::String (m + 1) + " and its notes do not say what it does");
    }
    if (mixOnly > 1)
        problems.add (juce::String (mixOnly) + " macros only set an effect's mix (one at most)");

    return problems;
}

// FX and Cinematic sounds are levelled on one note. One whose notes call it a chord is played as
// one, and has to say so with playedAsChord(), or it comes out several dB over the bank's level
// when it is played the way its notes say; and only such a sound may say so.
juce::String chordRuleProblem (const FactoryPreset& p)
{
    const juce::String& c = p.patch.category;
    const bool oneNote = c == "FX" || c == "Cinematic";
    juce::StringArray words;
    words.addTokens (p.patch.notes.toLowerCase(), " \t\n,.;:!?()[]\"'/-", {});
    const bool saysChord = words.contains ("chord") || words.contains ("chords");
    if (p.playedAsChord && ! oneNote)
        return "playedAsChord() is for FX and Cinematic sounds; " + c + " is played as its category is";
    if (p.playedAsChord && ! saysChord)
        return "it is levelled as a chord, but its notes do not say to play a chord";
    if (oneNote && saysChord && ! p.playedAsChord)
        return "its notes say to play a chord, but it is levelled on one note: add playedAsChord(), or say it is played one note at a time";
    return {};
}

// Checks that apply to every sound in the bank, so a slip in one preset cannot ship. The shared
// rules are those the text-to-sound prototype keeps too (Source/Assist/SoundCheck.h); every sound
// is also held to factoryRuleProblems, and a sound in a pack to all of it.
static void validate (const bank::Sound& sound)
{
    auto problems = assist::bankRuleProblems (sound.p.patch, sound.p.values);
    problems.addArray (factoryRuleProblems (sound.p.patch, sound.p.values));
    if (const juce::String chord = chordRuleProblem (sound.p); chord.isNotEmpty())
        problems.add (chord);
    if (! problems.isEmpty())
        bank::fail (sound.p.patch.name, problems[0]);
}

std::vector<FactoryPreset> buildFactoryPresets()
{
    bank::Bank all;
    all.sounds.reserve (1200);
    bank::addSynthSounds (all);
    bank::addSpaceSounds (all);
    bank::addMotionSounds (all);
    bank::addCoreII (all);
    bank::addLowEnd (all);
    bank::addClubHeavy (all);
    bank::addEuphoriaNeon (all);
    bank::addDust (all);
    bank::addStruckBells (all);
    bank::addAmbient (all);
    bank::addCinema (all);
    bank::addMotionArps (all);
    bank::addHipHopRnB (all);
    bank::addLeadsExpressive (all);
    bank::addDrumsLab (all);
    bank::addWeight (all);
    bank::addSoftFocus (all);
    bank::addSlowedDown (all);
    bank::addBlownOut (all);
    bank::addKnockShuffle (all);
    bank::addClubRap (all);
    bank::addRaveScience (all);
    bank::addGrimeGarage (all);
    bank::addConcreteSteel (all);
    bank::addDubChambers (all);
    bank::addWallOfFuzz (all);
    bank::addTapeWorkshop (all);
    bank::addMicrosound (all);
    bank::addConsoleEra (all);
    bank::addMirrorball (all);
    bank::addLatinPulse (all);
    bank::addDroneOrnament (all);
    bank::addBetweenKeys (all);
    bank::addResonantBodies (all);
    bank::addBodyVoice (all);
    bank::addGlossPop (all);
    bank::addCreaturesMachines (all);

    std::set<juce::String> names;
    std::vector<FactoryPreset> result;
    result.reserve (all.sounds.size());
    for (auto& sound : all.sounds)
    {
        sound.finishRack();
        if (! names.insert (sound.p.patch.name).second)
            bank::fail (sound.p.patch.name, "two sounds share this name");
        validate (sound);
        result.push_back (sound.p);
    }
    return result;
}

} // namespace cnoidal
