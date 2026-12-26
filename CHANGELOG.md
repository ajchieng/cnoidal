# Changelog

## Unreleased

The synth is now called Cnoidal. It was called Soliton before.

- Presets end in `.cnopreset` and your own sounds are kept in `~/Music/Cnoidal`. A preset saved
  under the old name still loads: import it, or drop the `.solpreset` file on the window. To
  keep your own sounds, wavetables and samples, rename the folder `~/Music/Soliton` to
  `~/Music/Cnoidal` and change the ending of the files in `Presets` to `.cnopreset`.
- A host sees Cnoidal as a new plug-in, so a project that used Soliton does not pick it up by
  itself.

For developers: a text-to-sound prototype. `scripts/ai-chat.sh` opens a conversation in the
terminal in which a language model running on this computer turns a description into a preset,
and follow-ups such as "brighter" change it. It needs llama.cpp and a model file (see the
README). The plug-in itself is unchanged and does not contain any of it.

Fixes to the sound engine. Presets and saved projects load unchanged. Sounds that use Sync, Flip
or FM on a wavetable come out cleaner than before, and FM on a bright wavetable darker.

- Sync and Flip no longer add tones that do not belong to the note (aliasing). At 2x and 4x
  QUALITY such tones are now below -80 dB up to F5, from about -20 to -45 dB before, while the
  harmonics of the sound itself stay within 0.1 dB. (C3 is middle C.) Without oversampling
  there is less room to work in: at 1x Flip is as clean up to C5, Sync up to F3, and from C5 up
  Sync is no better than it was. Sync Smooth, which was cleaner to begin with, is treated the
  same way at 2x and 4x and left alone at 1x.
- FM of a wavetable with many harmonics, by a sine or another plain wave, no longer aliases.
  The oscillator now plays as many of the wavetable's harmonics as the modulation leaves room
  for, so deep FM on a bright wavetable sounds darker than it did. At 2x a saw wave modulated
  by a sine measures around -90 dB at most settings, from -30 to -55 dB. FM on a sine wave
  sounds as before. So does what the modulation adds by itself, whatever is modulated: a bright
  modulator such as a saw wave, and very deep FM on high notes at 1x, alias as they did.
- FM from an oscillator, sub or noise source that is switched off no longer dulls the sound.
- Loading or editing a wavetable or sample while notes sound no longer cuts a gap of up to 15
  samples into every note.
- Granular: asking for more than 48 grains at once (SIZE times DENSITY) no longer makes the
  sound quieter, by up to 5 dB. Past 44 grains at once DENSITY now has no further effect.
- An oscillator that uses Sync, Flip or FM needs somewhat more processing than before, most of
  all on high notes and with FM on a bright wavetable. Other oscillators cost what they did.
- The manual gave the number of built-in wavetables as 63. There are 66.

## 1.1.0

- Wavetable editor: draw the frames of a wavetable, set their harmonics, add, remove and
  reorder frames, morph between them, and hear the oscillator play the result while you work.
  Tables can be applied to the sound and saved as files for other sounds.
- Undo and redo (the last 100 steps) for everything done to a sound on the panel: controls,
  modulation, LFO shapes, effect order, names, wavetables, samples, and loading presets.
- MIDI learn: any control can follow a knob, fader or button on a MIDI controller. The
  assignments are shared by every instance and kept with the other settings.
- Presets and saved projects from 1.0.0 load unchanged.

## 1.0.0

First release.

- Three oscillators (wavetable, sample, granular), sub oscillator, noise.
- Two multimode filters with 18 types, series / parallel routing.
- Four envelopes, four drawable LFOs, 64-route modulation matrix, four macros.
- Arpeggiator, MPE, mono / legato with glide.
- Eleven effects in any order, master limiter.
- 63 wavetables, 24 samples and 152 presets built in; import of your own wavetables and samples.
- Preset browser with search; your own presets are kept as files in `~/Music/Cnoidal/Presets`.
- Resizable window, 75 % to 200 %.
- User manual and the licence texts of the third-party software built into the plug-in.
- Audio Unit, VST3, CLAP and standalone application for macOS 10.15 and later (Apple silicon and Intel).
