// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - what the 500 new factory sounds are held to beyond the bank's usual rules
// (docs/presets-500-plan.md: "Solid by default", "Polished" and "How distinctness is checked").
//
// Solid: a sound speaks, stops and holds within its category's limits, measured at its saved
// settings with M3 (TIME) and M4 (SPACE) at zero. Polished: it has body, its tone moves inside a
// held note, two takes of one note differ, it does not fizz, it survives a mono sum, and it is not
// one bare oscillator. Movement: how a held note changes over four seconds, which `similar` and
// `novelty` hear beside the spectrum.
//
// The sounds the plan's rules apply to are the ones that are not in
// Tests/reference/pre-plan-sounds.txt (the bank as it stood when the plan was made). The shipped
// sounds are measured and reported, never held to these limits.
#pragma once

#include "Assist/Audition.h"
#include "Plugin/Patch.h"

#include <set>
#include <vector>

namespace cnoidal::quality
{

// ---- which sounds are new ---------------------------------------------------------------------
// The names of the sounds that predate the plan, read once from Tests/reference/pre-plan-sounds.txt
// (one "Category / Name" a line; only the name is matched, so a sound moved to another category
// stays old). Empty when the file is missing, and then every sound counts as new.
const std::set<juce::String>& prePlanNames();
juce::File prePlanFile();
bool predatesPlan (const juce::String& name);

// Allowed exceptions for new sounds, from Tests/reference/new-sound-allowances.txt: lines
// "Name: check: reason", where check is one of novelty, body, moving, twice, fizz, mono, bare.
// A sound's brief may call it a deliberate pure role, or name a behaviour the measures cannot hear.
juce::String allowance (const juce::String& name, const juce::String& check);
void allowForTests (const juce::String& line);          // as if the file held this line too (quality-check)

// ---- solid ------------------------------------------------------------------------------------
struct SolidLimits
{
    bool applies = false;
    double speak = 0.0, stop = 0.0;     // seconds: to half the loudest level; after the key, down 60 dB
    bool holds = false;                 // the last quarter second under the key within 6 dB of the loudest
};

SolidLimits solidLimits (const juce::String& category);

// Whether the plan's table has a row for a category: the thirteen held to limits, and Drums, FX and
// Cinematic, held to none on purpose. A new sound in any other category (a template, a misspelt
// one) is not solid: nothing would hold it otherwise.
bool categoryHasRow (const juce::String& category);

// The category a new sound is judged as: its own, except that a template stands for a role, not a
// kind of sound, and is judged as the category its line in Tests/reference/new-sound-allowances.txt
// names ("Basic Slide Sub: role: Bass").
juce::String judgedAs (const juce::String& name, const juce::String& category);

// ---- one held note, four seconds --------------------------------------------------------------
// The category's note (as measureNote plays it), held 4 s from a reset and let go for 1 s; then,
// without a reset, the same note twice more, each once the last has died away, for "not identical
// twice" (the larger of the two takes' differences from the first counts: one pair of random
// draws can land close by chance).
struct LongNote
{
    double hold = 1.0;                  // the category's usual hold (measureNote's), for the start/end windows

    // movement, which `similar` and `novelty` hear
    double flux = 0.0;                  // dB: how much the shape of the spectrum changes every quarter second
    double pitchMove = 0.0;             // semitones: the spread of the pitch (10th to 90th percentile)
    double width = 0.0;                 // 1 - the correlation of left and right
    double stereoMove = 0.0;            // dB: how far the left/right balance wanders
    double rhythm = 0.0;                // 0..1: how strongly the level repeats at a period of 80 ms to 1 s

    // polish
    double body = 0.0;                  // dB: 100-500 Hz against 40 Hz-16 kHz
    double centreMove = 0.0;            // octaves: the spectral centre over the last half second it sounds for against the
    double centreStart = 0.0, centreEnd = 0.0;   // first (Hz); a note that dies sooner: its second half against its first
    int soundingFrames = 0;             // the frames (85 ms, one every 43) it is within 30 dB of its loudest in, in the hold
    double fizz = 0.0;                  // dB: the 3-8 kHz bands' mean level against the 0.5-2 kHz bands'
    double monoLoss = 0.0;              // dB: what the mono sum loses against the stereo
    double lowSide = -120.0;            // dB: side against mid below 200 Hz (-120: nothing there to judge)
    double twice = 0.0;                 // dB: how far a later take's sixth-octave levels are from the first's, on average
    double twiceCents = 0.0;            // cents: how far its pitch is from the first's, on average
    bool finite = true;
};

LongNote playLongNote (assist::Player& player, const juce::String& category, bool twice = true);

// ---- settings ---------------------------------------------------------------------------------
struct Layers
{
    int sources = 0;                    // oscillators, sub and noise that make sound
    bool unison = false, saturation = false, recorded = false;
    juce::String text;                  // what it has, for the report
    bool bare() const noexcept          { return sources == 1 && ! unison && ! saturation && ! recorded; }
};

Layers layersOf (const Patch& patch, const cno::ParamValues& values);

// What in the settings makes one take of a note differ from the next (empty: nothing does).
juce::String variationOf (const Patch& patch, const cno::ParamValues& values);

// ---- the checks -------------------------------------------------------------------------------
// Thresholds, set on 2026-12-31 from the shipped bank (`CnoidalTool quality`, 510 sounds) and the
// 18 dropped sounds still in git: each one fails few of the sounds the owner kept, or is the
// plan's own number. The verdicts do not separate kept from dropped on these measures (a third of
// each misses one), so they hold new sounds to the plan's standard rather than to past taste.
// The owner saw these numbers on 2026-12-31 and said "Yes, basses exempt": a new sound that
// misses one fails the build, and a bass is not held to "not identical twice" (a sub hits the
// same way every time).
struct Thresholds
{
    double body = -12.0;                // dB at least at 100-500 Hz, for Pad, Chords and Vocal (no kept one is under)
    double bodyBass = -20.0;            // dB, for Bass, played at C2 (7 of 56 kept basses are under: subs and booms)
    double moving = 0.043;              // octaves (3 %) the centre moves, or a spectrum that changes `movingFlux`
    double movingFlux = 1.5;            // dB a quarter second
    double twice = 0.1;                 // dB apart at least, or the pitch `twiceCents` apart (a sound with no
    double twiceCents = 0.5;            // variation measures 0 and 0)
    double fizz = 0.0;                  // dB at most: the 3-8 kHz bands do not stand above the 0.5-2 kHz ones
    double monoLoss = 3.5;              // dB at most (3 is the loss of two unrelated sides; 4 of 204 kept are over 3.5)
    double lowSide = -20.0;             // dB at most below 200 Hz (most shipped pads and chords are wider)
};

const Thresholds& thresholds();
constexpr bool kPolishFails = true;

// Every way a sound misses (each a line "check: what"), split into solid and polish.
struct Verdict
{
    juce::StringArray solid, polish;
    assist::Measured note;              // measureNote at M3 = M4 = 0
    LongNote held;
    Layers layers;
    juce::String variation;
};

// Loads nothing: the sound must already be in the player. Sets M3 and M4 to zero first.
Verdict judge (assist::Player& player, const Patch& patch, const cno::ParamValues& values);

// The checks alone, on numbers already measured (for the report and the self-test).
juce::StringArray solidMisses (const juce::String& category, const assist::Measured& m);
juce::StringArray polishMisses (const juce::String& category, const juce::String& name, const LongNote& h, const Layers& layers);

// Whether a polish check holds sounds of this category: Drums, FX and Cinematic (a gesture or a hit)
// only to the mono check, Bells not to fizz, Bass not to "not identical twice", and body only
// Pad, Chords, Bass and Vocal.
bool polishApplies (const juce::String& category, const juce::String& check);

} // namespace cnoidal::quality
