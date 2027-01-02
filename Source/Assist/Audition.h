// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - playing a sound offline and measuring what comes out.
//
// The factory bank is levelled and surveyed by playing every preset the way its category usually
// is and measuring the result. Text to sound holds a generated sound to the same measurements.
// The measuring is written against a small player, so the development tool can run it on a whole
// plug-in processor and the plug-in can run it on an engine of its own, in the background.
#pragma once

#include "SoundDesigner.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <functional>
#include <vector>

namespace cnoidal::assist
{

// A synth that is played without a host: notes in, audio out, at kRate in blocks of kBlock.
class Player
{
public:
    static constexpr double kRate = 48000.0;
    static constexpr int kBlock = 256;

    virtual ~Player() = default;

    virtual bool load (const Sound& sound) = 0;                 // false if the sound could not be put in place
    virtual void setParam (int paramId, float realValue) = 0;
    virtual void reset() = 0;                                   // every note and tail gone, as after a fresh start
    virtual void noteOn (int note, float velocity = 0.8f) = 0;
    virtual void noteOff (int note) = 0;

    // Runs `blocks` blocks; appends to the vectors when given. Returns the processing time in seconds.
    virtual double run (int blocks, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr) = 0;

    // Whether it is handing back silence because it was told to stop (see EnginePlayer::shouldStop):
    // what it plays then is not the sound.
    virtual bool stopping() const                               { return false; }
};

// The engine alone: no host parameters, no timers, nothing that belongs to the message thread, so
// it can be made and played on any one thread. It plays what the plug-in would play.
class EnginePlayer final : public Player
{
public:
    EnginePlayer();
    ~EnginePlayer() override;

    bool load (const Sound& sound) override;
    void setParam (int paramId, float realValue) override;
    void reset() override;
    void noteOn (int note, float velocity = 0.8f) override;
    void noteOff (int note) override;
    double run (int blocks, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr) override;
    bool stopping() const override                              { return shouldStop != nullptr && shouldStop(); }

    // When this says so, run() stops playing and hands back silence at once: for giving up on a
    // measurement that nobody is waiting for any more.
    std::function<bool()> shouldStop;

private:
    std::unique_ptr<cno::Engine> engine;
    cno::ParamValues values;
    std::vector<cno::Event> pending;
    std::vector<float> left, right;
};

// ---- measuring -------------------------------------------------------------------------------
struct Level { float peak = 0.0f, rms = 0.0f; bool finite = true; };
Level measure (const std::vector<float>& l, const std::vector<float>& r);

// How loud a stereo signal sounds: its loudest 400 ms, weighted the way a listener weighs bass and
// treble (the K-weighting of ITU-R BS.1770: a high-pass that counts deep bass less and a shelf
// that counts the upper range a little more). Returned as an RMS gain of the two channels'
// average; in dB it is 2.3 dB under the same moment in LUFS. Unweighted RMS let a bright sound play
// up to 6 dB louder than its reading, and a deep one about 3 dB quieter. A sound shorter than
// 400 ms is measured with silence after it; samples that are not numbers count as silence.
float loudness (const std::vector<float>& l, const std::vector<float>& r);

// Level targets for the factory bank: the loudness() of a typical phrase sits at kTargetLoudness
// (dB; about -14.7 LUFS momentary) unless that would put its peaks above kTargetPeak (dBFS).
constexpr float kTargetLoudness = -17.0f;
constexpr float kTargetPeak = -3.0f;

// A sound that hear() set as loud as master_volume goes and that still had this much room (dB)
// below both targets is too quiet to stand beside the others.
constexpr float kTooQuietDb = 4.0f;

// For a sound that hear() has set: what is wrong when it is too quiet (kTooQuietDb), in words
// for the model, or nothing. The listening of round 2 found a rimshot ASK had made "way too
// soft": a 50 ms tick through a narrow band-pass, under the others with master_volume at its top.
juce::String tooQuiet (const Heard& heard, const Sound& sound);

// How loud a sound is when it is played the way its category usually is.
struct Audition { float peak = 0.0f, rms = 0.0f, loud = 0.0f; double load = 0.0; bool finite = true; };

// The sound now loaded is played three times and the loudest take counts. Each take starts from a
// reset (so the result is repeatable), at a different point of the free-running LFOs and a few
// keys away from the last, which covers sounds whose level moves slowly or changes across the
// keyboard. `held` (seconds) holds the notes longer than the category's usual phrase, for a sound
// that is known to take that long to reach its level; 0 is the phrase the factory bank is
// levelled with. `asChord` plays a sound of a category played one note at a time (FX, Cinematic)
// as a four-note chord, for a sound meant to be played as one.
Audition audition (Player& player, const juce::String& category, double held = 0.0, bool asChord = false);

// What one held note of the sound now loaded measures as: how fast it speaks, whether it holds or
// dies away under the key, how long it rings, its balance and offset, how bright it is and whether
// it is in tune. The note and its length follow the category (a bass is played low, a pad is
// held), unless a note is given.
//
// Brightness is the centre of the spectrum with every part weighted by its level, counting what
// is within 60 dB of the strongest part at each moment. Weighted by power instead, the lowest
// partial decides nearly everything and closing a filter over a bass note barely moves the figure.
struct Measured
{
    int root = 60;
    double hold = 1.0, speak = 0.0, tail = 0.0, balance = 0.0, dc = 0.0, centre = 0.0, offset = 0.0, clarity = 0.0, rms = 0.0;
    double fade = 0.0;                              // dB: the last quarter second under the key against the loudest one
    double ring = 0.0;                              // seconds from the strike until it falls 60 dB under its loudest, tail and all
                                                    // (for a note that dies away under the key, the one figure of how long it rings)
    double centreStart = 0.0, centreEnd = 0.0;      // brightness as the note begins and as the key is let go
    bool finite = true;                             // false: some of what it played, the tail included, was not a number
};

Measured measureNote (Player& player, const juce::String& category, int noteOption);

// How long measureNote follows a tail before it stops listening, in steps of a few blocks and in
// seconds (16). A tail that measures this long may be any longer.
constexpr int kTailSteps = 300, kTailStepBlocks = (int) (0.05 * Player::kRate / Player::kBlock) + 1;
constexpr double kLongestTail = kTailSteps * kTailStepBlocks * Player::kBlock / Player::kRate;

// How long a note of this sound has to be held before it has fully arrived, in seconds, when that
// is longer than the bank's usual phrase holds one (4 s); otherwise 0. A riser with an eight second
// attack is still at half level after four, so levelling it on the usual phrase would set it far
// too loud. Counted: the amp envelope, and every other envelope that a route puts to use.
double slowStart (const Sound& sound);

// Plays a sound the way the factory bank is levelled and surveyed: its master volume is set to
// the bank's loudness target, then one held note is measured. A sound of a category the bank plays
// in short notes that takes more than a tenth of a second to arrive (a swell filed under Chords,
// say) is played with held notes as well, and levelled on whichever is louder, so that held it is
// not far above the target; if it has not begun at all when the short notes end, the held notes
// alone say whether it is silent. What takes that long may be an envelope (its delay, attack and
// hold) or an LFO that starts with the note and moves something other than an oscillator's pitch
// (its delay and fade, and in One Shot mode its one run).
Heard hear (Player& player, Sound& sound);

} // namespace cnoidal::assist
