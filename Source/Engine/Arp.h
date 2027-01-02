// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - arpeggiator. Sits between the keyboard and the voices: keys go in, a timed
// stream of notes comes out. Locks to the host's bar grid while the transport runs and free-runs
// (starting on the first key) when it is stopped.
#pragma once

#include "Params.h"

namespace cno
{

class Arp
{
public:
    struct Settings
    {
        int   mode = ArpMode::Up;
        int   octaves = 1;
        int   division = 14;
        float gate = 0.5f;
        float swing = 0.0f;
        bool  hold = false;
        int   octaveKeys = 12;                         // keys to the next octave (more or fewer under a micro-tuning)
    };

    void reset() noexcept
    {
        numKeys = numActive = 0;
        running = immediate = false;
        stepCounter = 0;
        toStep = 0.0;
        sinceStep = 1.0e12;
        rng.seed (kSeed);
    }

    // Releases every note the arpeggiator is currently sounding.
    template <typename Sink> void flush (Sink& sink) noexcept
    {
        for (int i = 0; i < numActive; ++i) sink.noteOff (active[i].channel, active[i].note);
        numActive = 0;
    }

    // `byChannel` (MPE): the same pitch on two channels is two keys, each let go on its own. (One
    // entry per pitch let go of both when either was, and the other hand's note stopped.)
    void keyDown (int note, float velocity, int channel, bool byChannel = false) noexcept
    {
        if (set.hold && numDown() == 0)
            numKeys = 0;                                   // a new phrase replaces the latched one

        for (int i = 0; i < numKeys; ++i)
            if (keys[i].note == note && (! byChannel || keys[i].channel == channel)) { keys[i].velocity = velocity; keys[i].down = true; return; }

        if (numKeys >= kMaxKeys)
            return;
        keys[numKeys++] = { (uint8_t) note, (uint8_t) channel, velocity, true };

        if (! running)
        {
            running = true;
            stepCounter = 0;
            toStep = 0.0;
            if (playing)
            {
                const double pos = ppqNow / stepBeats;
                const double whole = std::floor (pos);
                nextGridStep = (int64_t) whole + 1;
                if (pos - whole < 0.35) immediate = true;              // just after a grid line: play now
                else toStep = wholeSamples ((stepTime (nextGridStep) - ppqNow) * samplesPerBeat);
            }
        }
    }

    void keyUp (int note, int channel = 0, bool byChannel = false) noexcept
    {
        for (int i = 0; i < numKeys; ++i)
            if (keys[i].note == note && (! byChannel || keys[i].channel == channel))
            {
                if (set.hold) keys[i].down = false;
                else removeKey (i);
                return;
            }
    }

    bool isRunning() const noexcept { return running; }

    // HOLD (the switch, or the pedal while the arpeggiator is on) as it is from now on. Called at
    // the pedal's own sample as well as at the start of every chunk (sync): a key let go one sample
    // after the pedal went down was latched or dropped by where the host's block happened to end.
    void setHold (bool hold) noexcept
    {
        if (set.hold && ! hold)
            for (int i = numKeys - 1; i >= 0; --i)
                if (! keys[i].down) removeKey (i);
        set.hold = hold;
    }

    // The keys it holds, in the order they were pressed: f (note, channel, velocity, down). `down`
    // is false for a key that only HOLD or the pedal keeps.
    template <typename F> void forEachKey (F&& f) const noexcept
    {
        for (int i = 0; i < numKeys; ++i) f ((int) keys[i].note, (int) keys[i].channel, keys[i].velocity, keys[i].down);
    }

    // Call at the start of every chunk.
    void sync (const Settings& s, double bpm, double sampleRate, bool isPlaying, double ppq) noexcept
    {
        const bool divisionChanged = s.division != set.division;
        setHold (s.hold);
        set = s;
        set.octaves = clampi (set.octaves, 1, 4);
        set.octaveKeys = clampi (set.octaveKeys, 1, 127);

        stepBeats = divisionBeats (set.division);
        samplesPerBeat = 60.0 / std::max (bpm, 1.0) * sampleRate;
        stepLen = stepBeats * samplesPerBeat;

        // Where the song was expected to be by now (advance() has kept count), against where the
        // host says it is. A host that loops a region, or a playhead moved by hand, jumps: then the
        // grid is found again. Without this a jump back of two steps or less (a 1/2 arpeggio on a
        // 1-bar loop) looked like ordinary waiting, for a step the loop never reached. Any jump
        // back counts, not only one of a quarter step or more: a loop shorter than that (a 4-bar
        // arpeggio on a 1-bar loop) played once and then never again. Forward, the song moves on
        // anyway, and less than a quarter step is still taken as the wait for the next step.
        const double drift = ppq - ppqNow;
        const bool jumped = playing && (drift > stepBeats * 0.25 || drift < -std::min (stepBeats * 0.25, kJumpBack));
        ppqNow = ppq;

        if (isPlaying && running && ! immediate)
        {
            double until = (stepTime (nextGridStep) - ppq) * samplesPerBeat;
            if (! playing || divisionChanged || jumped || until < -stepLen * 0.5 || until > stepLen * 2.0)
            {
                nextGridStep = (int64_t) std::ceil (ppq / stepBeats - 1.0e-9);   // transport moved: find the grid again
                until = (stepTime (nextGridStep) - ppq) * samplesPerBeat;

                // Landed just after a grid line (a host that gives the loop's start a block late): its
                // step plays now, as it does for a key pressed there. Unless it has played already: a
                // step at the end of the block before, as far back as the line is, was this one.
                const double sinceLine = (ppq - stepTime (nextGridStep - 1)) * samplesPerBeat;
                if (jumped && sinceLine > 0.0 && sinceLine < 0.35 * stepLen && sinceStep > sinceLine + kSameStep)
                {
                    immediate = true;
                    until = 0.0;
                }
            }
            toStep = wholeSamples (until);
        }
        playing = isPlaying;
    }

    // Plays everything that is due at the current position.
    template <typename Sink> void fireDue (Sink& sink) noexcept
    {
        for (int i = numActive - 1; i >= 0; --i)
            if (! active[i].legato && active[i].left <= 0.0)
            {
                sink.noteOff (active[i].channel, active[i].note);
                active[i] = active[--numActive];
            }

        int guard = 4;
        while (running && toStep <= 0.0 && --guard > 0)
            step (sink);
    }

    // Host samples until something needs to happen (at least 1).
    int samplesToNextEvent() const noexcept
    {
        double next = running ? toStep : 1.0e9;
        for (int i = 0; i < numActive; ++i)
            if (! active[i].legato) next = std::min (next, active[i].left);
        return next >= 1.0 ? (int) std::min (std::ceil (next), 1.0e6) : 1;      // (a NaN is not >= 1 either)
    }

    void advance (int samples) noexcept
    {
        toStep -= (double) samples;
        sinceStep += (double) samples;
        for (int i = 0; i < numActive; ++i) active[i].left -= (double) samples;
        ppqNow += (double) samples / samplesPerBeat;
    }

private:
    static constexpr int kMaxKeys = 24, kMaxActive = 32;
    static constexpr double kJumpBack = 1.0 / 16.0;    // beats back the song can seem to move without a jump (tempo ramps)
    static constexpr double kSameStep = 64.0;          // samples apart that a step and a grid line are the same moment

    struct Key    { uint8_t note, channel; float velocity; bool down; };
    struct Active { uint8_t note, channel; double left; bool legato; };

    int numDown() const noexcept
    {
        int n = 0;
        for (int i = 0; i < numKeys; ++i) n += keys[i].down ? 1 : 0;
        return n;
    }

    void removeKey (int index) noexcept
    {
        for (int i = index; i < numKeys - 1; ++i) keys[i] = keys[i + 1];
        --numKeys;
    }

    // A wait that is a whole number of samples but for the rounding of the song position is that
    // whole number. (120 bpm at 48 kHz puts every grid line on a sample; the wait came out as
    // 2999.999999999 or 3000.000000001 by where the host's blocks had cut the count, so the same
    // step fell on sample 3000 at one block size and on 3001 at another.)
    static double wholeSamples (double samples) noexcept
    {
        const double whole = std::round (samples);
        return std::abs (samples - whole) < 1.0e-4 ? whole : samples;
    }

    double stepTime (int64_t k) const noexcept        // position of grid step k, in beats
    {
        return ((double) k + ((k & 1) ? (double) set.swing / 3.0 : 0.0)) * stepBeats;
    }

    template <typename Sink> void step (Sink& sink) noexcept
    {
        if (numKeys == 0)
        {
            // nothing left to play: let legato notes go and stop
            for (int i = numActive - 1; i >= 0; --i)
                if (active[i].legato) { sink.noteOff (active[i].channel, active[i].note); active[i] = active[--numActive]; }
            running = false;
            return;
        }

        // the keys in playing order
        Key seq[kMaxKeys];
        for (int i = 0; i < numKeys; ++i) seq[i] = keys[i];
        if (set.mode != ArpMode::Played)
            std::sort (seq, seq + numKeys, [] (const Key& a, const Key& b) { return a.note < b.note; });

        Key out[kMaxKeys];
        int numOut = 0;
        const int positions = numKeys * set.octaves;

        if (set.mode == ArpMode::Chord)
        {
            const int oct = (int) (stepCounter % (uint32_t) set.octaves);
            for (int i = 0; i < numKeys; ++i)
            {
                out[numOut] = seq[i];
                out[numOut].note = (uint8_t) clampi ((int) seq[i].note + set.octaveKeys * oct, 0, 127);
                ++numOut;
            }
        }
        else
        {
            int index = 0;
            const int period = std::max (1, 2 * positions - 2);
            const int k = (int) (stepCounter % (uint32_t) period);
            const int tri = k < positions ? k : period - k;
            switch (set.mode)
            {
                case ArpMode::Down:   index = positions - 1 - (int) (stepCounter % (uint32_t) positions); break;
                case ArpMode::UpDown: index = tri; break;
                case ArpMode::DownUp: index = positions - 1 - tri; break;
                case ArpMode::Random: index = (int) (rng.nextU32() % (uint32_t) positions); break;
                default:              index = (int) (stepCounter % (uint32_t) positions); break;
            }
            out[0] = seq[index % numKeys];
            out[0].note = (uint8_t) clampi ((int) out[0].note + set.octaveKeys * (index / numKeys), 0, 127);
            numOut = 1;
        }

        // A pitch that is still sounding and plays again has to be released first, otherwise
        // its pending note-off would silence the new note.
        for (int i = numActive - 1; i >= 0; --i)
        {
            bool repeats = false;
            for (int j = 0; j < numOut; ++j) repeats = repeats || out[j].note == active[i].note;
            if (repeats) { sink.noteOff (active[i].channel, active[i].note); active[i] = active[--numActive]; }
        }

        const int numOld = numActive;
        const bool legato = set.gate >= 0.995f;
        for (int j = 0; j < numOut; ++j)
        {
            sink.noteOn (out[j].channel, out[j].note, out[j].velocity);
            if (numActive < kMaxActive)
                active[numActive++] = { out[j].note, out[j].channel, (double) set.gate * stepLen, legato };
            else
                sink.noteOff (out[j].channel, out[j].note);
        }

        // Notes tied over from the previous step end after the new ones have started (legato).
        for (int i = numOld - 1; i >= 0; --i)
            if (active[i].legato) { sink.noteOff (active[i].channel, active[i].note); active[i] = active[--numActive]; }

        // schedule the next step
        sinceStep = 0.0;
        const bool odd = (stepCounter & 1u) != 0;
        ++stepCounter;
        if (playing)
        {
            if (! immediate) ++nextGridStep;
            immediate = false;
            toStep = std::max (1.0, wholeSamples ((stepTime (nextGridStep) - ppqNow) * samplesPerBeat));
        }
        else
        {
            immediate = false;
            toStep += stepLen * (1.0 + (odd ? -1.0 : 1.0) * (double) set.swing / 3.0);
            if (toStep < 1.0) toStep = 1.0;
        }
    }

    Settings set;
    Key    keys[kMaxKeys];
    Active active[kMaxActive];
    int    numKeys = 0, numActive = 0;
    bool   running = false, playing = false, immediate = false;
    uint32_t stepCounter = 0;
    int64_t nextGridStep = 0;
    double sinceStep = 1.0e12;                         // samples since the last step played
    double toStep = 0.0, stepLen = 12000.0, stepBeats = 0.25, samplesPerBeat = 24000.0, ppqNow = 0.0;
    static constexpr uint32_t kSeed = 0x51ed270bu;
    Rng    rng { kSeed };
};

} // namespace cno
