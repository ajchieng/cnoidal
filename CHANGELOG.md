# Changelog

## Unreleased

Cnoidal is now free software under the GNU Affero General Public License, version 3. The full
text is in `LICENSE`. `•••` > Licences in the plug-in now starts with Cnoidal's copyright line,
the no-warranty notice, where the source is, and the AGPL itself, before the third-party
licences. JUCE is used under its AGPLv3 option.

Two step sequencers, S1 and S2, in the LFO panel: a row of up to 32 steps that can be dragged
onto any fader like an LFO.

- Each step has a value, a chance of firing (a step that does not fire holds the one before)
  and a slide. Draw the steps with the mouse; CHANCE switches the bars to chances; PATTERNS
  has ready-made ones.
- STEPS, SYNC / RATE, MODE (Free, Trigger, One Shot, Per Note), ORDER (Forward, Backward,
  Ping Pong, Random), GLIDE, SWING and START. RATE, GLIDE and SWING can be modulated.
- A synced sequencer in Free mode follows the host's song position, and random order and
  chance are worked out from the step number, so a passage plays the same every time it is
  played, from wherever playback starts. Notes that start together share a step.
- Presets keep the patterns only when they differ from the default, so existing presets and
  saved projects load and save unchanged. Every edit is one undo step.
- The sources appear after the LFOs in the code bar and in every source menu. ASK does not use
  them yet: the model is not offered their settings or routes.
- Checked by engine tests (order, swing, glide, chance, One Shot, Per Note, song position, host
  block size) and the interface test with a scripted mouse. Not listened to, not tried in a host.

A fourth page, ASK: type what you want to hear and a language model running on this computer
writes the sound into the synth, so it can be played at once; follow-ups such as "brighter"
change the sound that is loaded. Nothing is sent anywhere.

- It needs llama.cpp (`brew install llama.cpp`) and a model file of about 17 GB. Cnoidal
  installs and downloads neither; the manual says where the file goes.
- START on the page loads the model, which takes under a minute and about 17 GB of memory.
  After 15 minutes without a request the model unloads itself; STOP ends it at once. It keeps
  running when the window or the host is closed, until STOP.
- NEW begins from the factory sound closest to the description. CHANGE works on whatever is
  loaded, including a preset of your own and anything moved by hand.
- Every answer is one undo step, lists what it changed with old and new values, and shows what
  the sound measured as. SAVE AS... files it in your presets.
- The model cannot hear, so each answer first states what the sound should measure as (how
  fast it starts, whether it holds under the key, how long it rings, brighter or darker than
  before). The result is measured against that; a clear miss goes back to the model once, and
  anything still off is listed under the answer as "Off its aim".
- A new sound takes about 15 to 30 seconds on an M5 Pro and a change to one about 10.
- Checked with prepared replies and, without a window, against the real model, including
  thirteen requests scored against what a listener would expect of each (34 and 35 of 35
  expectations met in two runs). START and three answers were tried once in the standalone
  application. Not tried in a host yet, and nobody has judged the current sounds by ear: the
  scoring covers how a note starts, holds and ends and whether it got brighter, not character.

A new interface, the Tide chart: the window is drawn like a nautical chart, in ink on paper with
one orange for whatever moves or is on. Only the interface changes: presets, saved projects,
automation and MIDI assignments work as before.

- Hairline faders replace the knobs. Modulation shows as a shaded band along the fader and a
  short code tag after its label (E1, L1, M1, Vel ...); drag the tag to set the depth,
  double-click it to remove the route. The code bar replaces the row of modulator chips.
- The pages are now VOICE, EFFECTS and ROUTING (they were SYNTH, EFFECTS and MATRIX), each
  divided into numbered sections.
- The oscillators open one row at a time: a row shows its six main controls, and opening it
  shows all of them, with the other two rows folded to a line.
- The keyboard is larger and stays in view under the preset browser and the wavetable editor.
- The preset browser covers the page, numbers every preset (Nº 021; your own are U 001 ...),
  and draws each one's first wave.
- The ROUTING page draws every route as a map from sources to destinations.
- `•••` > Night chart switches to light ink on a dark chart, for every Cnoidal window.
- The typefaces are IBM Plex Sans Condensed and IBM Plex Mono (SIL Open Font License); Inter is
  no longer used.

The synth is now called Cnoidal. It was called Soliton before.

- Presets end in `.cnopreset` and your own sounds are kept in `~/Music/Cnoidal`. A preset saved
  under the old name still loads: import it, or drop the `.solpreset` file on the window. To
  keep your own sounds, wavetables and samples, rename the folder `~/Music/Soliton` to
  `~/Music/Cnoidal` and change the ending of the files in `Presets` to `.cnopreset`.
- A host sees Cnoidal as a new plug-in, so a project that used Soliton does not pick it up by
  itself.

For developers: `scripts/ai-chat.sh` opens the same conversation in the terminal and writes
each reply as a preset and an audio file. `cmake -DCNOIDAL_ASSIST=OFF` builds the plug-in
without the ASK page (see the README).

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

The factory presets are levelled by how loud they sound rather than by a plain meter, and some
were fixed. Your own presets and saved projects are not changed.

- Each preset's master volume is now set with a K-weighted meter (ITU-R BS.1770), which counts
  deep bass less and the upper range a little more, as a listener does. The plain RMS meter used
  before let bright sounds play up to 6 dB louder than they measured and deep ones about 3 dB
  quieter. Most presets moved by half a dB or less. The largest moves: Noise Sweep 4 dB,
  Crash 3.6 dB and Ice Bells 3.3 dB quieter; Kick 808 3.8 dB and Fat Mini 2.1 dB louder. Crash
  used to sound about 9 dB louder than Kick 808, and now about 2 dB. Sounds made on the ASK
  page are levelled the same way.
- Karplus String plays one string instead of two: its pluck is the same burst of noise on both
  sides. It sounded hollow in mono, because the two strings partly cancelled.
- Dirt Saw, Reese Engine and Wobble Bass keep their unison narrower, so their low end holds up
  in mono. The octave-down layers of Hoover Drive, Big 80s Brass, Dark Matter, Evolving Tables,
  Cinema Strings, Slow Bow, Wind Tunnel and Monks are narrower for the same reason, as is Dark
  Matter's brown noise.
- Fat Mini, Rubber Band, Hollow Body, Finger Bass, Neuro Stab, Growl Machine, FM Bass, FM Tines
  and Reed Keys start every note at the same point of the wave, so each note hits the same way.
  Before, their oscillators started at random points and the attack changed from note to note.
  The other basses already worked this way.

The reverb is rebuilt. Presets and saved projects that use it will sound somewhat different.

- A centred sound's reverb no longer leans to one side. Before, it leaned by up to 12 dB one
  way or the other depending on the note, because the two sides of the tail rang at different
  pitches. Now both sides ring at the same pitches and differ only in phase, and a centred sine's
  reverb stays within half a dB of centre on every note. Played as held notes and chords, ten
  factory presets leaned more than 2 dB on some note; two still do, because a sound and its
  reverb add up differently at each pitch.
- A sound panned hard to one side gives a tail that leans 6 dB its way. Before, it leaned
  between 1 and 6 dB, depending on the settings.
- Below 150 Hz the tail is mono, so its bass no longer partly cancels when the mix is heard in
  mono.
- The tail is denser (sixteen delay lines a side instead of eight for both), and MOD moves it
  twice as far, so a held note's reverb changes less from one note to the next. At high MOD
  settings the tail wavers in pitch more than it did.
- Decay time and overall level are as before, within a fraction of a dB; the tail is nearly as
  wide as before; and a wide sound gets as much reverb as a centred one.
- The reverb needs about four times the processing it did, still under 1 % of one core.
- The factory presets that use the reverb were levelled again. 97 moved, 83 of them by a dB or
  less; the largest moves are Granular Cloud 2.2 dB louder and Whistler 1.9 dB quieter.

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
