#include "PresetBuilder.h"

#include "Assist/SoundCheck.h"

#include <set>

namespace cnoidal
{

// Checks that apply to every sound in the bank, so a slip in one preset cannot ship. The rules
// themselves are shared with the text-to-sound prototype (Source/Assist/SoundCheck.h).
static void validate (const bank::Sound& sound)
{
    const auto problems = assist::bankRuleProblems (sound.p.patch, sound.p.values);
    if (! problems.isEmpty())
        bank::fail (sound.p.patch.name, problems[0]);
}

std::vector<FactoryPreset> buildFactoryPresets()
{
    bank::Bank all;
    all.sounds.reserve (256);
    bank::addSynthSounds (all);
    bank::addSpaceSounds (all);
    bank::addMotionSounds (all);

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
