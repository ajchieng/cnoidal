# The effects rack

The EFFECTS page had eleven effects, always all there, in any order. This change turns it into
a rack of up to eight slots, filled from a pool of 24 effects: the eleven, and thirteen new ones.

## Design

- **Pool and rack.** Each kind of effect has its own fixed parameters (`fxOnParam`,
  `fxParamCount`: one run of ids, its switch first). The rack (`FxRack` in
  `Source/Engine/Effects.h`) is plain data: up to `kRackSlots` = 8 effect numbers, each at most
  once. It goes to the audio thread through a `Mailbox`, as the effect order did. Automation,
  presets and modulation routes keep their meaning, because an effect's settings never change
  hands. Only one of each effect fits in a patch.
- **What runs.** An effect runs when it is in the rack *and* switched on. One that leaves the
  rack fades out (15 ms) where it was, while the one that took its place fades in, then is
  reset. Every effect is prepared up front, so nothing is allocated on the audio thread.
- **Song and keys.** Effects get an `FxContext`: tempo, song position, whether the song plays,
  and up to four held keys (newest first), taken where each control tick begins so the host's
  block size changes nothing. Tremolo, Grains and Stutter use the song; Resonator uses the keys.
- **Saving.** Files save `"rack"` (the effect ids) and still save the old `"fx"` order of the
  eleven, with the rack's members in their places, so an older 1.2 build loads them and a legacy
  file round-trips exactly. A file without `"rack"` gets the effects that are on, then those whose
  settings differ from the defaults, then the standard rack, up to eight, in its old order
  (`Patch::rackFromOrder`). Every effect that is on is then given a place in the rack
  (`FxRack::holdingOn`).
- **Parameters.** The 91 new parameters come after the sequencers, so no index of an earlier
  one moves (pinned by a hash in the engine tests). They carry `since = 2`.
- **Editing.** `CnoidalProcessor::setFxRack` sets the rack and switches on the effect that comes
  in and off the one that leaves, as one undo step ("Swap Delay for Tape", "Add Reverb",
  "Remove Phaser", "Move Chorus").
- **Switched on from outside.** Host automation or a learned controller can switch on an effect
  the rack lacks. On the message thread, thirty times a second,
  `CnoidalProcessor::putSwitchedOnEffectsInRack` puts it in where `holdingOn` would
  (`FxRack::adding`: in a full rack in place of an effect that is off, never of one that is on),
  with no undo step. The audio thread only receives the new rack through the `Mailbox`.

## The new effects (`Source/Engine/MoreEffects.cpp`)

| Effect | How |
| --- | --- |
| Stereo | Mid and side; the side scaled, and high-passed (two Butterworth stages in double) below MONO BELOW |
| Tremolo | LFO from sine to near square (`y (1 + k) / (1 + k abs y)`), right side up to half a turn behind; synced, its phase is the song position |
| Rotary | 800 Hz Linkwitz-Riley split; drum and horn each a moving delay and level heard by two microphones a quarter turn apart; each rotor's speed follows its target with its own inertia |
| Tape | 2x oversampled soft saturation, a delay moved by wow (sine and smoothed random) and flutter, two one-pole losses and a 90 Hz bump; hiss gated by the music's level |
| Lo-fi | Sample and hold on a jittered clock, rounding to bits, crackle gated by level, two-pole tone |
| Transient | Fast, slow-rising and slow-falling followers; the differences (each up to 12 dB) scaled by ATTACK and SUSTAIN |
| Shifter | The reverb's quarter-cycle all-pass pair (stretched at high rates) for single sideband shifting; ring mode multiplies by a sine |
| Pitch | Two taps sweeping a delay line, crossfaded by sin² and cos², feedback through a one-pole tone |
| Vowel | Three band-passes on interpolated formants, retuned every 16 samples counted across blocks |
| Grains | 4 s buffer, up to 32 Hann grains, scheduled sample by sample; FREEZE stops the writing |
| Stutter | 8 s buffer; segments of REPEATS slices on the song position (or its own clock); a hash of the segment number decides, so a song decides the same way every time |
| Resonator | Four delay-line strings with a low-pass and a DC blocker in the loop, tuned for the loop's own delay |
| Spectral | STFT of 2048 every 512, Hann on both sides; unmoved and unfrozen each bin keeps its phase (perfect reconstruction), otherwise phases advance by each bin's measured frequency |

## What changed from the plan

- **No pop-up menu for swapping.** Menus open real windows and cannot be drawn off-screen for
  the interface checks, so the pool is a panel under the rack instead, always visible.
- **No load report.** There is nothing that reports what a load dropped, so a pre-rack patch with
  more than eight effects on quietly keeps the first eight.
- **The selected slot's panel** shows a large picture, the line about the effect and the pool,
  not a second copy of the controls: every effect's controls fit on its row.
- **Spectral does not delay the dry signal.** Its wet signal is one frame (2048 samples, 43 ms at
  48 kHz) late; at a low MIX that is heard as a short echo. Delaying the dry would add latency
  to the whole synth.
- **The pool's sixth kind** is called "Level & width" (Compressor, Multiband, Stereo, Transient):
  "Dynamics & stereo" did not fit its column.

## Measured

- CPU, one core of an Apple-silicon Mac, each alone: under 0.2 % at 48 kHz except Spectral
  (1.1 %) and Reverb (0.85 %); the eight heaviest together 2.6 % at 48 kHz and 11 % at 192 kHz
  (`CnoidalTool fx-cpu`). Since 2027-01-01 Spectral's two sides share one FFT each way and it
  takes about a third of that (0.29 % against 0.97 % in one run, timed by processor time),
  so Reverb is the heaviest.
- Memory: every effect is prepared whatever the rack holds. The largest are Stutter (8 s) and
  Grains (4 s) stereo buffers, rounded up to a power of two: about 25 MB together at 192 kHz.
- `CnoidalTool fx-audition <folder>` writes each new effect on a pad, a pluck, a bass and a drum
  loop, the numbers, and a page to listen from.
