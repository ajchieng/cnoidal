# Cnoidal user manual

Cnoidal is a synthesizer with three oscillators that can each be a wavetable, a sample or a
granular source, two filters, a drag-and-drop modulation system and a rack of 24 effects. It runs as
an Audio Unit, VST3 and CLAP plug-in and as an application of its own.

- [Installing](#installing)
- [A first sound](#a-first-sound)
- [The window](#the-window)
- [Working the controls](#working-the-controls)
- [Oscillators](#oscillators)
- [Sub and noise](#sub-and-noise)
- [Filters](#filters)
- [Amp](#amp)
- [Envelopes](#envelopes)
- [LFOs](#lfos)
- [Modulation](#modulation)
- [Macros](#macros)
- [Arpeggiator](#arpeggiator)
- [Effects](#effects)
- [Voices and global settings](#voices-and-global-settings)
- [Tuning](#tuning)
- [Presets](#presets)
- [Asking for a sound](#asking-for-a-sound)
- [Automation and MIDI](#automation-and-midi)
- [The standalone application](#the-standalone-application)
- [Keeping the processor load down](#keeping-the-processor-load-down)
- [If something goes wrong](#if-something-goes-wrong)
- [Files and folders](#files-and-folders)
- [Acknowledgements](#acknowledgements)

## Installing

Cnoidal is built for macOS 10.15 or later, on Apple silicon or Intel, and has been tested on
macOS 15 and 26. ASK also needs a Mac that Homebrew supports (macOS 14 or later) and 32 GB of
memory or more: see [Asking for a sound](#asking-for-a-sound).

Open `Cnoidal-<version>-macOS.pkg` and follow the installer. The Customize page lets you leave
out formats you do not use:

| Choice | Installed to | For hosts such as |
| --- | --- | --- |
| Audio Unit | `/Library/Audio/Plug-Ins/Components/Cnoidal.component` | Logic Pro, GarageBand, MainStage |
| VST3 | `/Library/Audio/Plug-Ins/VST3/Cnoidal.vst3` | Ableton Live, Cubase, FL Studio, Studio One, Reaper, Bitwig Studio |
| CLAP | `/Library/Audio/Plug-Ins/CLAP/Cnoidal.clap` | Bitwig Studio, Reaper, Studio One, FL Studio |
| Standalone application | `/Applications/Cnoidal.app` | playing without a host |

Then start your host. Most hosts scan for new plug-ins when they start; Cnoidal appears among
the instruments under the maker name **Chieng**.

- **Logic Pro, GarageBand, MainStage**: create a software instrument track, click the
  instrument slot and choose AU Instruments > Chieng > Cnoidal > Stereo.
- **Ableton Live**: Plug-Ins > VST3 > Chieng in the browser. If it is missing, check that VST3
  is switched on under Settings > Plug-Ins and press Rescan.
- **Other hosts**: look under instruments, or run the host's plug-in scan.

To remove Cnoidal, open Terminal and run the uninstaller the installer added:
`sudo "/Library/Application Support/Cnoidal/Uninstall Cnoidal.command"` (it asks for your
password). It removes the four items in the table and says if it could not remove one. Your
own presets, wavetables and samples (`~/Music/Cnoidal`) and Cnoidal's settings folder
(`~/Library/Application Support/Cnoidal`: settings, controller assignments, and the
text-to-sound model if you added it, which takes about 17 GB, and about 1.2 GB it saved of what it
read) stay; the uninstaller lists them,
with their sizes, and if the model's server is still running it says so. Delete them yourself if
you no longer want them ([Files and folders](#files-and-folders)).

## A first sound

1. Click the preset name at the top to open the browser, pick a category on the left and click
   through a few presets. Double-click one, or press Esc, to close the browser.
2. Play. **MACROS** 1 to 4 in section 04 Motion are the controls each preset's author
   thought you would reach for first (5 to 8 are left for you).
3. Move **CUTOFF** in FILTER 1. Drag along any fader (or up and down on it); hold Shift for
   fine steps.
4. Make it move: drag the **L1** code from the code bar (the row of boxed codes at the top of
   04 Motion) and drop it on CUTOFF. A shaded band appears along the fader and an L1 tag after
   its label. Drag the tag left or right to set how far the LFO moves the cutoff.
5. Click **SAVE** to keep it.

To start from nothing, choose **New sound** from the `•••` menu, or load one of the presets in
the Templates category.

## The window

Cnoidal is drawn like a tide chart: ink on paper, one orange for whatever moves or is on. Each
page is divided into numbered sections (01 SOURCES, 02 SHAPE ...), and every modulation source
has a short code (E1, L1, M1, Vel ...) that marks the controls it moves.

**The bar along the top** holds, from left to right: the four page tabs (VOICE, EFFECTS,
ROUTING, ASK), the preset box (arrows on either side of the preset's number, name and category),
SAVE, **A** and **B** ([A/B compare](#ab-compare)), the undo and redo arrows, the `•••` menu, the number of voices sounding, the processor
load, and the MASTER volume.

The `•••` menu has: New sound, Save preset, Copy A to B (or B to A), Undo, Redo, Import preset, Export preset, Open
preset folder, Window size, Night chart, MIDI controllers, Stop all notes, User manual (this
text, opened in your browser), Licences (Cnoidal's own, the GNU AGPL, then those of the
third-party software it is built with), and About.

**VOICE** is where a sound is built. 01 SOURCES: oscillators A, B and C, then the sub
oscillator and noise. 02 SHAPE: the two filters. 03 OUT: the amp, an oscilloscope and the
output meter. 04 MOTION: the code bar, then envelopes, LFOs, macros and the arpeggiator.

**EFFECTS** shows the rack: up to eight effects as rows on one line, in the order the sound
passes through them, and under it the selected slot and the pool of all 24 effects.

**ROUTING** draws every modulation route as a map and lists them in a table, and holds the
settings that apply to the whole sound: quality, limiter, tuning, MPE, and the preset's log
(its author and notes).

**ASK** turns a description you type into a sound, with a language model that runs on this
computer: see [Asking for a sound](#asking-for-a-sound).

**The Play row along the bottom** has the voice settings and a keyboard you can click. It stays
in view when the preset browser or the wavetable editor is open, so you can play while you
choose or draw. The keyboard shows four octaves, C1 to C5; the arrows by **OCTAVE** move them
an octave down or up, as far as C-2 to C2 or C5 to C9. **TUNING** chooses the scale the keys
play ([Tuning](#tuning)), and in the standalone application **TEMPO** sets the tempo.

**Night chart** in the `•••` menu switches the whole window to light ink on a dark chart, which
is easier on the eyes in a dark studio. The choice is remembered for every Cnoidal window.

The window can be resized by dragging its bottom right corner, or to a fixed size with
`•••` > Window size (75 % to 200 %). A size picked from the menu is also the size new Cnoidal
windows open at from then on.

## Working the controls

| To | Do this |
| --- | --- |
| Change a value | Drag along the fader (or up and down on it), or use the scroll wheel |
| Change it in fine steps | Hold Shift while dragging or scrolling |
| Reset to the default | Double-click, or Cmd-click |
| Type a value | Alt-click (Option-click), or right-click > Enter value |
| See everything a control offers | Right-click |
| Right-click anything else | It never works as a click: on a module's picture or buttons it opens that module's menu (see [Copy and paste](#copy-and-paste)); on tabs, the effect pool, a sound in the browser or the wavetable editor's drawing it does nothing |
| Modulate a fader | Drag a code from the code bar onto it |
| Set the modulation depth | Drag the code's tag after the fader's label, left or right |
| Remove a modulation | Double-click that tag |
| Take back a change | The undo arrow in the top bar: see [Undo and redo](#undo-and-redo) |
| Move it from a MIDI controller | Right-click > Learn MIDI controller, then move the knob or fader on the controller: see [MIDI learn](#midi-learn) |
| Copy a whole oscillator, filter, envelope, LFO, sequencer or effect, or paste one | Right-click its title, its picture (wave, filter curve, envelope, LFO shape, steps) or an empty part of it: see [Copy and paste](#copy-and-paste) |

Typed values understand units: `440`, `1.2k`, `250 ms`, `-6`, `C3`, `30 L`.

Stepped values with a dashed line under them (OCT, SEMI, VOICES and so on) work like faders:
drag, scroll, or double-click to reset. Values with a small arrow open a list; the scroll wheel
steps through it.

Where the host supports it, the right-click menu of a control has a **Host** entry with the
host's own commands for that parameter, such as automation or controller assignment.

While a fader is being modulated, its shaded band shows the range the modulation covers and a
small mark moves along it to show where the value is right now. The band of the route under the
pointer is orange.

### Undo and redo

The two curved arrows in the top bar take back the last change and bring it back again. Hold
the pointer over one to see what it would act on ("Undo: Filter 1 Cutoff"); a note at the
bottom of the window says what was undone, since the change may be on another page. The same
two commands are in the `•••` menu. Cnoidal remembers the last 100 steps.

A step is one action: one drag of a fader, one drag of a modulation depth or of a point in an
LFO shape, one choice from a list, one sample or wavetable loaded, one answer on the ASK page.
Undo covers every part of a
sound: controls, modulation routes, LFO shapes, the order of the effects, macro names,
wavetables and samples. It also covers loading a preset. If you step to another preset by
accident, undo brings back the sound you were working on, unsaved changes included; and
because looking through several presets in a row counts as one step, a single undo takes you
back to where you started.

Not part of it: automation played by the host, and the things that do not belong to a sound,
such as the window size, a tuning chosen from the TUNING menu, MIDI controller assignments and the preset files on disk (undo does
not un-save or un-delete a preset). The history belongs to the plug-in while it is open in a
project; it starts empty when the project is loaded again.

In a host, the keyboard shortcuts for undo are the host's and act on the host's own history.
In the standalone application Cmd-Z and Shift-Cmd-Z are Cnoidal's undo and redo.

### A/B compare

**A** and **B** beside SAVE hold two sounds at once, to set one against the other. The side
that is playing is filled in. The first click on **B** makes it a copy of A, to change and
compare; from then on a click switches between the two, each kept whole with its own unsaved
changes. Hold the pointer over the other side to see the name of its sound.

Right-click A or B (or open the `•••` menu) and choose **Copy A to B** to make the other side a
copy of the sound playing: to start a new variation from the one you like better. A preset you
load goes into the side that is playing; the other keeps its sound.

Every switch and copy is a step of undo, so undo takes you back through them. Both sides, and
which one was playing, are saved with the project.

### Copy and paste

Right-click the title, the picture or an empty part of an oscillator, a filter, the envelopes, the LFOs (or
step sequencers), or an effect's row on the EFFECTS page, and choose **Copy**. Then right-click
another module of the same kind and choose **Paste**: it takes every setting of the one copied.

- An oscillator brings its wavetable or sample with it, an LFO its shape and a step sequencer
  its pattern. The envelope, LFO or sequencer copied or pasted into is the one shown.
- An effect can only be pasted into the same effect, in this sound or another.
- The copy is on the system clipboard, so it can go into another Cnoidal in the project, or
  into another project. A wavetable you drew or imported comes with the copy; if the sound it
  goes into has a different wavetable of the same name, the pasted one gets a name of its own.
- Modulation routes are not copied: what modulates a module, and what it modulates, belongs to
  the sound around it.
- A paste is one step of undo. The Paste item says what is on the clipboard, and is greyed when
  that cannot go there.

## Oscillators

There are three identical oscillators, A, B and C, one row each. The dot before the letter
switches the oscillator on and off, and the tabs under it choose what kind of sound source it
is:

- **WAVE**: a wavetable, a set of single-cycle waveforms you can move through.
- **SAMPLE**: a recording, played back at the pitch of the key.
- **GRAIN**: the same recording broken into small overlapping grains, which lets you stretch,
  freeze and smear it.

The name after the letter is the wavetable or sample in use (with the frame you are on, such as
14 / 64); click it for the full list. The picture under the tabs shows the current waveform
(and, for samples, the play position and loop). Drag across the picture to move through the
wavetable or sample.

**One row open at a time.** A row shows its six main controls: pitch, level, pan, position,
unison and width. Click the oscillator's letter, or the small arrow beside the tabs, to open
the row: it then shows every control the oscillator has, a larger picture with arrows to step
through the list, and for a wavetable an EDIT button that opens
[the wavetable editor](#the-wavetable-editor). The other two rows fold to a single line with
the name and level, so the page stays the same size. Click the letter or the arrow again to
close the row. Cnoidal remembers which row was open.

### Controls every oscillator has

| Control | What it does |
| --- | --- |
| OCT, SEMI | Pitch in octaves and semitones (an open row has them; a closed row shows PITCH) |
| FINE | Fine tuning, ±100 cents |
| PITCH | A continuous pitch offset of ±48 semitones. This is the one to modulate for pitch sweeps and vibrato |
| LEVEL, PAN | Volume and stereo position |
| F1 / F2 | Which filter the oscillator feeds: fully left is filter 1, fully right is filter 2, between is both |
| DIRECT | Sends the oscillator past both filters straight to the amp (an open row has it, after DETUNE) |
| KEY TRACK | Key tracking. Switch it off and the oscillator plays the same pitch (C3) on every key, for drums, drones and effects |
| UNISON | Number of stacked copies, 1 to 16 |
| DETUNE | How far the unison copies are spread in pitch |
| X-MOD, MODE, FROM | Modulation by another source: see below |

### Wavetable

| Control | What it does |
| --- | --- |
| POSITION | Where in the wavetable you are. Modulating this is the classic wavetable sound |
| WARP, AMOUNT | Reshapes the waveform (WARP picks how, AMOUNT how much): see the list below |
| PHASE | Where in its cycle the wave starts on each note |
| RND PHASE | How much that start point varies from note to note. 0 % gives every note the same attack; 100 % gives a free-running feel |
| BLEND | Level of the detuned unison copies against the centre one. At UNISON 2, with no centre copy, how far apart the two sit: at 70 % where DETUNE puts them, less draws them in towards the note (0 %: on it), more spreads them a little further |
| WIDTH | Stereo spread of the unison copies |

Warp modes:

- **Sync, Sync Smooth**: the wave restarts inside each cycle, like oscillator hard sync; Smooth
  softens the edge where it restarts.
- **Bend +, Bend -, Bend +/-**: pushes the wave towards the start or the end of the cycle.
- **PWM**: squeezes the wave into part of the cycle, like pulse width modulation.
- **Asym**: stretches one half of the cycle and shrinks the other.
- **Mirror**: plays the wave forwards, then backwards.
- **Flip**: turns part of the cycle upside down.
- **Quantize**: reduces the wave to steps, for a digital edge.

Sync and Flip are at their cleanest with QUALITY at 2x or 4x (see
[Voices and global settings](#voices-and-global-settings)). At 1x, Sync on notes from about C4
up picks up tones that do not belong to the note.

There are 122 wavetables built in. To use your own, choose **Import wavetable** from the list,
or drop a file onto the oscillator's picture. Cnoidal reads:

- files made for Serum and other synthesizers that mark their frame length in the file,
- audio files made of 2048-sample cycles one after another (up to 256 of them),
- any short audio file, which is taken as one single cycle.

An imported wavetable is stored inside the preset, so a preset that uses it works on any
computer. When you import through the list or drop a file on the oscillator, a copy of the file
is also kept in your Wavetables folder, so it is in the list next time. A file over 32 MB, or one
that does not read as a wavetable, is refused with a message, and no copy of it is kept. A file
is read in the background: if you load another sound, switch between A and B or choose another
table for that oscillator before it has been read, it is not put in, and a message says so (the
copy is still kept under Source > User).

### The wavetable editor

To draw a wavetable of your own, or to reshape one that is there, open the oscillator's row and
click **EDIT** (double-clicking the picture, or **Edit this wavetable** in the list, does the
same). **Draw a new wavetable** in the list starts from a single sine wave
instead of the oscillator's table.

The editor opens over the page and leaves the Play row at the bottom free, so you can play
while you work. Nothing in your sound changes until you press APPLY.

| Part | What it is for |
| --- | --- |
| The large picture | The frame you are editing. Draw in it with the mouse; hold Shift to draw in steps |
| SHAPE | Replaces the frame with a sine, triangle, saw, square or pulse wave. CLEAR empties it |
| FRAME | NORMALIZE brings the frame to full level and centres it. SMOOTH takes some of the edge off. INVERT turns it upside down. REVERSE plays it backwards |
| HARMONICS | The first 64 harmonics of the frame as soundings, a stem and a ring for each; the first is the fundamental. Drag one to set how much of that harmonic there is (the bottom is none at all), or sweep across several |
| FRAMES | The whole table, numbered. Click a frame to edit it; the left and right arrow keys step through them, and the scroll wheel brings the rest into view. DUPLICATE adds a copy after the selected frame, DELETE takes it out, and the two arrows move it earlier or later. A table has up to 256 frames |
| MORPH | Spreads the frames there are over 8 to 256 frames and fills in the ones between. *Crossfade* fades each frame into the next. *Blend the harmonics* moves the level and phase of every harmonic separately, which keeps the level up where two frames are very different |
| HEAR | What the oscillator plays while the editor is open. THIS FRAME is the frame you are editing on its own. WHOLE TABLE is the table as the sound will use it, POSITION and its modulation included |
| The arrows at the top right | Undo and redo for what you do in the editor. Cmd-Z and Shift-Cmd-Z do the same, except while you are typing in the NAME box, where they work on the name |

A quick way to a moving wavetable: draw or pick two or three frames that differ, then MORPH to
64 frames and modulate POSITION.

When you are done:

- **APPLY** gives the wavetable to the oscillator, under the name in the NAME box, and closes
  the editor. The table is kept inside the preset like an imported one. It is brought to full
  level as a whole, so how tall you drew does not matter, only the shapes and the level of one
  frame next to another. If another oscillator of the sound plays a table of the same name, it
  gets the new one too. One undo in the top bar takes the whole edit back.
- **SAVE AS FILE** writes the table as a WAV file into your Wavetables folder, where it appears
  in every oscillator's list under User, ready for other sounds. The file has 2048 samples per
  frame, a form other wavetable synthesizers read as well. Saving does not close the editor.
- **CANCEL**, CLOSE or Esc closes the editor and leaves the sound as it was. If you have
  changed something it asks once more (DISCARD?).

If the sound is replaced while the editor is open (the host loads another state, for example),
the editor closes.

### Sample

| Control | What it does |
| --- | --- |
| START | Where playback begins |
| Loop mode | One Shot plays once; Loop repeats the loop; Ping Pong plays the loop forwards and backwards |
| L START, L END | The loop's start and end |
| X-FADE | Cross-fade at the loop point, to hide the seam |
| REVERSE | Plays backwards |
| ROOT | The key at which the sample plays at its original pitch |
| BLEND, WIDTH | As for wavetables, when UNISON is above 1 |

There are 65 samples built in. To use your own, choose **Load sample** from the list or drop
an audio file onto the oscillator's picture. WAV, AIFF, FLAC and Ogg Vorbis files are accepted,
and on a Mac also CAF, AAC (`.m4a`) and MP3. Only the first 90 seconds of a longer file are
used. ROOT is set from the file's own root-note information if it has any, or from a note name
in the file name (`Pad C3.wav`, `bass_F#1.aif`), where C3 is middle C.

Cnoidal keeps your samples in your Samples folder ([Files and folders](#files-and-folders)). A
file loaded from anywhere else is copied there first (a different file with the same name is
given a number), and the preset remembers the sample by its name in that folder, so it works
on another computer once the file is in that computer's Samples folder too. The sample itself
is not copied into the preset. If the file is not there (moved, deleted, or the preset came
from elsewhere), the oscillator is silent and its name turns red; **Find** followed by the
file's name, at the top of the oscillator's list, lets you pick the file wherever it is and
copies it in. A preset never makes Cnoidal open a file outside that folder.

### Granular

| Control | What it does |
| --- | --- |
| POSITION | Where in the sample the grains are taken from |
| SIZE | Length of each grain, 5 ms to 1 s |
| DENSITY | Grains per second |
| SPRAY | Random scatter of the position, for a wider, blurrier sound |
| PITCH RND | Random detuning of each grain |
| SCAN | Speed at which the position moves by itself. 0 freezes the sound; 1x is original speed; negative runs backwards |
| SHAPE | Where each grain is loudest. Low values start sharply and fade out, for a plucked, percussive grain; the middle is even; high values swell and stop, like a reversed sound |
| WIDTH | Random stereo position of each grain |
| REVERSE | Share of the grains that play backwards |
| ROOT | The key at which the grains play at original pitch |

Short grains at high density sound smooth and pitched; long grains at low density let you
hear the pieces.

A note plays up to 44 grains at once. SIZE times DENSITY is how many a setting asks for, so
with long grains DENSITY stops making a difference once that number is reached: at a SIZE of
1 s, from 44 grains per second.

### Cross modulation

**X-MOD** lets another source shape this oscillator. **FROM** chooses the source (another
oscillator, the sub or the noise) and **MODE** how:

- **FM**: the source bends this oscillator's phase. Bell, metal and growl sounds. Needs this
  oscillator to be a wavetable.
- **AM**: the source changes this oscillator's volume at audio rate; adds sidebands.
- **RM**: ring modulation; like AM, but the original pitch disappears.

The source has to be switched on, but it does not need to be audible: set its LEVEL to 0 and
it still modulates. Choosing the oscillator itself as the source of FM gives feedback, which
runs from a mild sharpening to noise.

## Sub and noise

**SUB** is a simple oscillator from four octaves below the key to two above it: sine,
triangle, saw, square or pulse. **NOISE** has six kinds (white, pink, brown, blue, crackle, digital), a COLOR
control that tilts it darker or brighter, and a stereo WIDTH.

Both have F1 / F2 and **DIRECT** like the oscillators. DIRECT sends them past both filters
straight to the amp. A sub bass that stays solid while the filter sweeps the rest is the usual
reason.

## Filters

Two filters, each switched on and off by the dot before its name, with its type next to it.
The picture shows the response; drag in it to change cutoff (left and right) and resonance (up
and down). The dot and the type can be changed while notes sound: the filter fades in or out, or
from one type to the other, over 5 ms.

| Control | What it does |
| --- | --- |
| Type | See the table below |
| CUTOFF | The frequency the filter works at |
| RES | Resonance: emphasis at the cutoff |
| DRIVE | Overdrives the signal going into the filter |
| MORPH | An extra control for the Peak, Morph, Comb, Formant and Phaser types: see the table. It is dimmed when the type does not use it |
| KEY TRK | How much the cutoff follows the keyboard. +100 % keeps the tone the same across the keys |
| MIX | Blend of filtered and unfiltered sound |
| LEVEL | Output level, to make up for what filtering or driving changed |
| PAN | Stereo position of this filter's output |

| Type | What it is |
| --- | --- |
| LP 12, LP 24 | Low-pass: removes what is above the cutoff, gently or steeply |
| HP 12, HP 24 | High-pass: removes what is below |
| BP 12, BP 24 | Band-pass: keeps a band around the cutoff |
| Notch | Removes a band around the cutoff |
| Peak | Boosts or cuts a band around the cutoff. MORPH sets how much: a boost of up to 18 dB at the left, nothing in the middle, a cut at the right |
| Morph 12, Morph 24 | MORPH moves smoothly from low-pass through band-pass to high-pass |
| Ladder LP12, LP24, BP12, HP24 | A ladder design that saturates and thins out as resonance rises, for a classic analogue character |
| Comb +, Comb - | A very short tuned delay. CUTOFF sets its pitch, RES how long it rings, MORPH how quickly the ring loses its brightness. With KEY TRK at +100 % it becomes a plucked string |
| Formant | Vowel sounds. MORPH moves through the vowels |
| Phaser | A set of moving notches. MORPH sets their spread |

**Routing.** Each source chooses its filter with F1 / F2. The **PAR / SER** fader in 03 OUT
decides what happens after filter 1: at 100 % (series) filter 1's output goes into
filter 2; at 0 % (parallel) it goes straight to the amp and the two filters work side by side.
A filter that is switched off passes sound through unchanged. **DIRECT**, on any oscillator, the
sub or the noise, sends that source past both filters, whatever F1 / F2 says.

## Amp

| Control | What it does |
| --- | --- |
| LEVEL | Volume of each voice. Envelope 1 always controls it |
| PAN | Stereo position of each voice. Modulate it with KEY or RANDOM to spread notes across the stereo field |
| VELOCITY | How much playing harder makes a note louder. 0 % plays every note at full level |
| PAR / SER | Filter routing, described above |

## Envelopes

Four envelopes. Click a tab to edit one; **ENV 1 is the amp envelope** and always shapes the
volume of a note. The others do nothing until you connect them to a fader.

| Stage | What it does |
| --- | --- |
| DELAY | Wait before the envelope starts |
| ATTACK | Time to rise to full |
| HOLD | Time to stay at full |
| DECAY | Time to fall to the sustain level |
| SUSTAIN | Level held while the key is down |
| RELEASE | Time to fall to nothing after the key is let go |

In the picture, drag the points to set attack, decay and sustain, and release. Drag the small
handles in the middle of the attack, decay and release segments to bend them: one way gives a
fast start and slow finish, the other the opposite. Double-click a handle for a straight line.

## LFOs

Four LFOs. Click a tab to edit one.

| Control | What it does |
| --- | --- |
| TYPE | **Shape** plays the shape drawn in the editor. **Sample & Hold** jumps to a new random value each cycle. **Smooth Random** drifts between random values |
| SYNC | On: the rate is a note length that follows the host's tempo. Off: the rate is in Hz, up to 100 Hz |
| RATE | 8 bars down to 1/64, with dotted (D) and triplet (T) lengths, or 0.01 to 100 Hz |
| MODE | **Trigger** restarts on every note, separately for each voice. **Free** runs on regardless of the notes, the same for all voices. **One Shot** plays the shape once per note and stops, like an extra envelope |
| PHASE | Where in the shape the LFO starts |
| DELAY | Wait before it starts |
| FADE IN | Time over which it grows to full depth. Use this for vibrato that arrives late |
| SMOOTH | Rounds off the corners and steps |

**Drawing a shape.** Drag the points. Drag the line between two points to bend it.
Double-click empty space to add a point, double-click a point to remove it. Hold Shift to snap
to the grid. **SHAPES** replaces the drawing with a ready-made one: sine, triangle, ramps,
square, decay, swell, pump, stairs, random steps and gates.

A shape that goes from top to bottom in One Shot mode is a second envelope with any curve you
like. The "Pump" shape synced to 1/4 on LEVEL gives a sidechain-style duck.

## Step sequencers

Two step sequencers, **S1** and **S2**, sit in the same panel as the LFOs: click S1 or S2
after the four LFO tabs. Each plays a row of up to 32 steps, one value per step, and like an
LFO it does nothing until you drag its code onto a fader. Use one for a rhythmic gate, a
stepped filter line, a melody of wavetable positions or a pattern that changes with every note.

**Drawing the steps.** Drag across the bars to draw them; each bar rises or falls from the
centre line (+1 at the top, -1 at the bottom). Hold Shift to snap to eighths. Double-click a bar
to set it back to zero. The step being played is orange. Steps after STEPS are greyed out:
they keep their values, so you can lengthen the pattern again later.

**Chance.** Click **CHANCE** at the top right and the same bars set how often each step fires,
from 0 to 100 %. A step that does not fire holds the value of the step before it (for up to two
times round the pattern: after that many steps in a row that do not fire, it rests at 0). In the VALUE
view, steps with less chance are drawn fainter. Click **VALUE** to go back.

**Slides.** The marks under the bars are the slides. Click one (or drag along them) to make
the sequencer glide into that step instead of jumping; an orange stroke shows a slide is on.
How long the glide takes is GLIDE.

**PATTERNS** replaces the steps with a ready-made pattern: ramps, a triangle, alternating
steps, stairs, gates (eighths, a trance gate, off-beats), random values, random values with
every slide on, random chances, and Clear. Every pattern fills all 32 steps.

| Control | What it does |
| --- | --- |
| STEPS | How many steps the pattern has, 1 to 32 |
| SYNC | On: RATE is a note length, the length of one step, and follows the host's tempo. Off: RATE is in steps per second |
| RATE | 8 bars down to 1/64 per step, with dotted (D) and triplet (T) lengths, or 0.01 to 50 steps per second |
| MODE | **Free** runs on regardless of the notes, the same for all of them; while the host plays, a synced sequencer follows the song position, so it lands on the same step every time. **Trigger** starts again from the first step with every note (notes that start together stay together). **One Shot** plays the steps once per note and holds the last. **Per Note** moves on one step each time a note starts and holds that step for the whole note, so each new note or chord gets the next value (notes within 30 ms of each other count as one chord; the arpeggiator's notes are each a step of their own) |
| ORDER | **Forward**, **Backward**, **Ping Pong** (forward and back) or **Random**. Random order and chance come out the same every time a passage is played |
| GLIDE | How much of a step a slide takes. 0 % jumps even where the slide is on |
| SWING | Lengthens every first step of a pair and shortens the second, as the arpeggiator's swing does |
| START | The step the pattern starts from |

RATE, GLIDE and SWING can be modulated like any other fader.

## Modulation

Modulation means something other than your hand moves a control. Every fader can be
modulated, by any number of sources.

### Sources

Each source has a code in the code bar. A code is orange while its source modulates
something.

| Code | Source | What it is |
| --- | --- | --- |
| E1 to E4 | ENV 1 to 4 | The envelopes |
| L1 to L4 | LFO 1 to 4 | The LFOs |
| S1, S2 | SEQ 1, 2 | The [step sequencers](#step-sequencers) |
| M1 to M8 | MACRO 1 to 8 | The macros |
| Vel | VELOCITY | How hard the key was hit |
| Key | KEY | Which key: low keys pull one way, high keys the other, around C3 |
| Whl | WHEEL | The modulation wheel |
| AT | AFTERTOUCH | Pressure on the key, channel or polyphonic |
| Bnd | BEND | The pitch bend wheel, as a modulation source (it still bends the pitch as well) |
| Rnd | RANDOM | A new random value for each note |
| Sld | SLIDE | MPE slide (the Y axis of an MPE controller; MIDI controller 74) |

### Making and changing a route

- **Connect**: drag a code onto a fader. Or right-click the fader > Add modulation. A new route
  starts at a moderate depth, so you hear it at once.
- **Depth**: drag the route's tag after the fader's label, right (or up) for positive, left
  (or down) for negative. The shaded band along the fader shows the range the modulation
  covers. When a fader has more tags than fit, right-click it to reach the rest.
- **Remove**: double-click the tag, or right-click the fader, pick the route, Remove.
- **Bipolar**: right-click the fader, pick the route, Bipolar. A bipolar route swings both ways
  around where the fader is set; otherwise it moves one way from there. LFOs, the step
  sequencers, KEY and BEND start out bipolar.
- **Scaled by**: right-click the fader, pick the route, Scaled by. A second source controls the
  depth of the first. "LFO 1 scaled by WHEEL" is vibrato you bring in with the modulation
  wheel; "ENV 2 scaled by VELOCITY" is a filter sweep that opens further the harder you play.

Clicking an E, L or S code also brings that envelope, LFO or step sequencer to the front for
editing. Above each LFO and sequencer, a line says which values it drives.

### The ROUTING page

**01 MAP** draws every route in the sound as a line from its source on the left to its
destination on the right. A dashed line ending in a diamond is a scaling source: it shows which
route it scales. The selected route is orange; click a line to select it.

**02 ROUTES** lists the same routes with their source, scaling source, destination and amount,
and every part can be changed in place: click a name for a menu, drag the amount left or right
(Shift for fine steps, double-click for zero), click **±** to make the route bipolar, and × to
remove it. **+ ADD ROUTE** makes a new one from menus instead of by dragging, which is the
quickest way to reach a control on another page. A sound can have up to 64 routes.

## Macros

The eight macro faders do nothing by themselves. Drag a macro's code (M1 to M8) onto any number
of faders and it controls all of them, each by its own amount, so one gesture changes the whole
character of a sound. Double-click a macro's name to rename it.

MACROS shows four at a time: the tabs **1–4** and **5–8** beside its title turn between them, and
clicking M5 to M8 in the code bar turns to the second four. The factory sounds use macros 1 to 4
and leave 5 to 8 free for you; so does ASK.

Macros are the best thing to automate in a host or to assign to a hardware controller, because
they are the same eight parameters in every preset.

## Arpeggiator

Switch it on with the dot before ARP, hold a chord, and it plays the notes one
at a time in step with the host's tempo.

| Control | What it does |
| --- | --- |
| MODE | Up, Down, Up / Down, Down / Up, Random, As Played (the order you pressed the keys), Chord (all notes together, repeated) |
| RATE | Step length, 8 bars to 1/64, with dotted and triplet lengths |
| OCTAVES | Repeats the pattern over 1 to 4 octaves. Under a [tuning](#tuning) an octave is a round of its scale: 19 keys in 19 equal steps, a tritave in Bohlen-Pierce |
| GATE | Length of each note as a share of the step. Short is plucky, 100 % is legato |
| SWING | Delays every second step |
| HOLD | Keeps playing after you let go, until you play a new chord. The sustain pedal does the same |

While the host is playing, the steps lock to its beat grid, so the pattern stays in time
wherever you come in. While it is stopped, the pattern starts the moment you play, at the
host's tempo.

## Effects

The EFFECTS page shows the rack: eight slots, each empty or holding one effect, as rows on one
line. Sound runs through them from top to bottom. The dot on the line switches an effect on
(filled orange) and off (hollow); **drag a row by its number or name to change the order**, or
select it and press the up or down arrow beside REMOVE.
Effect faders can be modulated like any other, using the code bar at the top of the page. The
effects are shared by all notes, so sources that belong to a single note (envelopes, velocity)
are taken from the most recent note.

**Click a row to select its slot.** Under the rack, the slot's effect is drawn larger with a
line about what it does, and beside it is the pool: all 24 effects by kind. Effects already in
the rack are outlined, with their slot number. Click another effect to **swap** it into the
selected slot (it comes in switched on, and the one it replaces fades out), click an empty slot
("+ ADD EFFECT") and then an effect to **add** it, or press **REMOVE** to empty the slot. Each
effect can be in the rack once. Swaps, additions, removals and moves are each one undo step.

**From the keyboard, or with a screen reader such as VoiceOver.** Each slot, the empty slot
("+ ADD EFFECT") and each effect in the pool can be reached with Tab, or with the screen reader's
own keys; the one that has the keyboard is outlined in orange. Return or Space does what a click
does: on a slot or the empty slot it selects it, and on an effect in the pool it swaps that
effect into the selected slot, adds it there, or selects its slot if it is in the rack already.
Up and Down go from slot to slot, and the arrow keys move about the pool. On a slot,
Option-Up and Option-Down move its effect up or down the rack, and Delete takes it out. A screen
reader reads a slot as its number and its effect, and an effect in the pool with where it is in
the rack and what pressing it would do, and says what each change did. An effect's controls
are in its row once it is in the rack, so to reach those of one that is not, add it first.

Each effect keeps its own settings whether it is in the rack or not, so taking one out and
putting it back finds it as it was, and automation in a host always reaches the same effect. An
effect that host automation or a learned controller switches on joins the rack within a moment,
where it usually goes; in a full rack it takes the place of an effect that is off. This is not a
step for undo, and the rack is saved with the project. Only when all eight slots hold effects
that are on does it stay out, and make no sound. On the ROUTING page a route to an effect that
is not in the rack is drawn faint and marked "not in the rack". A preset or project made before
the rack opens with the effects it had switched on, in their old order.

| Effect | What it does and its controls |
| --- | --- |
| **Distortion** | Nine kinds: Soft Clip, Hard Clip, Tube, Tape, Wavefold, Sine Fold, Rectify, Bitcrush, Downsample. DRIVE sets the amount, TONE darkens the result, MIX blends, LEVEL makes up the volume |
| **Filter** | A third filter, after the voices have been mixed, with the same eighteen types. Sweeping this one moves the whole chord at once |
| **Hyper** | A unison-style thickener: VOICES copies, spread by DETUNE and moving at RATE. DIMENSION adds a wide stereo doubling. Its level stays about the same whatever the DETUNE |
| **Chorus** | RATE, DEPTH, DELAY, FEEDBACK, MIX. It works above 150 Hz; the bass passes as it is |
| **Flanger** | RATE, DEPTH, FEEDBACK (negative values give a hollower tone), STEREO, MIX |
| **Phaser** | RATE, DEPTH, FREQ (centre of the sweep), FEEDBACK, STEREO, MIX |
| **Delay** | SYNC switches TIME between note lengths and milliseconds. FEEDBACK sets the number of repeats. MODE: Stereo, Ping Pong, Wide. LOW CUT and HIGH CUT thin and darken the repeats |
| **Reverb** | SIZE, DECAY (up to 30 s), PRE-DELAY, DAMPING (how quickly the highs die), LOW CUT, HIGH CUT, MOD (slow movement inside the tail), MIX |
| **EQ** | Low shelf, a mid band with Q, and high shelf, each ±18 dB |
| **Compressor** | THRESHOLD, RATIO, ATTACK, RELEASE, MAKEUP, MIX |
| **Multiband** | A three-band compressor that both lifts quiet detail (UPWARD) and holds down peaks (DOWNWARD). DEPTH is the overall amount, TIME the speed, LOW / MID / HIGH set the level of each band, OUTPUT the level after it. This is the dense, bright, "everything forward" sound; start with DEPTH around 30 % |
| **Stereo** | WIDTH from mono (0 %) through as it is (100 %) to twice as wide (200 %). MONO BELOW makes everything under that frequency mono, so the bass stays centred. PAN moves the whole sound, OUTPUT sets its level |
| **Tremolo** | The level rises and falls. SYNC switches RATE between note lengths (locked to the host's song position while it plays) and hertz. DEPTH, SHAPE (sine to nearly square), STEREO (the right side up to half a cycle behind: at 100 % the sound pans from side to side) |
| **Rotary** | A spinning speaker: a horn above 800 Hz and a drum below, each heard by two microphones. SPEED Slow or Fast; ACCEL is how long the horn takes to change speed (the heavier drum takes longer). BALANCE between drum and horn, DEPTH of the movement, DRIVE, MIX |
| **Tape** | WOW (slow, uneven speed changes), FLUTTER (fast ones), SATURATION, HISS (it comes and goes with the music, so silence stays silent), AGE (the highs roll off and the bass gains a bump), MIX. The tape adds 6 ms of delay |
| **Lo-fi** | RATE (the sample rate it holds the sound at), BITS, JITTER (an uneven clock), CRACKLE (clicks while the music plays), TONE, MIX |
| **Transient** | ATTACK makes the start of each note hit harder (+) or softer (−), SUSTAIN makes what follows ring longer (+) or shorter (−). SPEED, OUTPUT, MIX |
| **Shifter** | MODE Shift moves every frequency by the same number of hertz (FREQ, up or down), which makes harmonic sounds clang; Ring multiplies the sound by a sine (both directions at once). FEEDBACK, STEREO (the right side moves the other way), MIX |
| **Pitch** | A copy SEMI semitones and FINE cents away. GRAIN is the length of the pieces it is cut into (short: grainy and quick; long: smoother but smeared). FEEDBACK sends the copy back in, so it climbs or falls in steps; TONE darkens it. MIX |
| **Vowel** | Three formant filters that make the sound say A, E, I, O or U (VOWEL, and the shades between). SHIFT moves them up or down, RES sharpens them. RATE and DEPTH move the vowel by an LFO of its own, FOLLOW by how loud the sound is. MIX |
| **Grains** | Small pieces of the last few seconds, played back over each other. TIME (or a note length, with SYNC) is how far back they start, SIZE their length, DENSITY how many a second, PITCH, SPRAY (scatter in time and across the sides), FEEDBACK, MIX. **FREEZE** stops the recording once it holds enough of the sound (after a reset it records on until then), so the grains keep playing what they hold. A sound saved with FREEZE on holds the sound as it is once it has stopped growing louder, not its first moment |
| **Stutter** | Time is cut into slices of LENGTH, REPEATS of them to a group. At the start of each group a weighted coin (CHANCE) decides whether it stutters: if it does, the first slice plays and then repeats for the rest of the group, each repeat quieter (DECAY) and lower (DROP). The same place in a song always decides the same way. MIX |
| **Resonator** | Four tuned strings the sound rings through. FOLLOW Keys tunes them to the key played most recently, Fixed to NOTE. CHORD: Unison, Octave, Fifth, Major, Minor, Sus. DECAY (how long they ring), BRIGHT, MIX |
| **Spectral** | Works on the spectrum. BLUR smears it over time, FREEZE holds it (once a full window of sound has come in; a sound saved with FREEZE on holds the sound as it is once it has stopped growing louder), TILT leans it darker or brighter about 1 kHz, SHIFT moves it up or down in semitones. MIX. Its effect arrives 43 ms late, so at a low MIX it sounds like a short echo |

After the effects comes the **MASTER** volume and then a **limiter** that stops the output
from clipping. On the VOICE page, an orange line in the output meter (in 03 OUT) grows from the
right while the limiter is holding the level down. The limiter can be switched off on the
ROUTING page.

## Voices and global settings

In the Play row at the bottom left:

| Control | What it does |
| --- | --- |
| MODE | **Poly** plays chords. **Mono** plays one note at a time and restarts the envelopes on every note, also on a key still held that it goes back to when the newer one is let go. **Legato** plays one note at a time and, when notes overlap, slides to the new one without restarting the envelopes, and slides back the same way. Changed while keys are held, they play on: from Poly the newest key goes on and the others wait behind it; to Poly every held key sounds |
| VOICES | The most notes that can sound at once in Poly mode, 1 to 32. When more are played, a note that is already dying away makes room, or else the oldest one; a note that makes room fades out over a few milliseconds |
| GLIDE | Time to slide from one note's pitch to the next |
| LEGATO | Glide only between overlapping notes |
| BEND -, BEND + | Pitch bend range down and up, in semitones |
| OCTAVE | Moves the on-screen keyboard down or up by an octave, from -3 to +3. It changes only the keys you click, not the sound or notes from MIDI, and is saved with the project |

In 03 GLOBAL on the ROUTING page:

| Control | What it does |
| --- | --- |
| QUALITY | Oversampling of the voices: 1x, 2x or 4x. Higher is cleaner in the top octaves, especially with FM, sync and filter drive, and costs proportionally more processing. Changed while notes sound, it fades them out for a moment and plays the held notes again |
| LIMITER | The output limiter |
| TUNE | Master tuning, ±100 cents |
| TRANSPOSE | ±24 semitones |
| MPE | Switch on for MPE controllers: every note then has its own pitch bend, pressure (the AFTERTOUCH source) and slide (the SLIDE source) |
| MPE BEND | Per-note bend range. 48 is what most MPE controllers send by default |

These are saved with each preset, except the two MPE settings: they describe the controller
you are playing, so they stay as you set them while you change presets, and are saved with
your project. **04 LOG** on the same page holds the preset's author and notes; the notes are
shown in the browser.

## Tuning

**TUNING** on the Play row chooses the pitch of every key. It is lit while the tuning is not
the usual twelve equal steps.

- **Scale**: twelve equal steps (as usual); one of seven that come with Cnoidal (5-limit just
  intonation, Pythagorean and quarter-comma meantone, all on C; 19, 24 and 31 equal steps to
  the octave; Bohlen-Pierce, 13 equal steps to the tritave 3/1); or **Load a Scala scale
  (.scl)...** for any scale in the Scala format, such as the thousands in the Scala archive.
- **Keyboard mapping**: without one, middle C (C3 here, MIDI note 60) plays the scale's first
  note at its usual pitch, and each key up or down plays the next note of the scale. **Load a
  keyboard mapping (.kbm)...** loads a Scala mapping, which says which key plays which note of
  the scale, which key is tuned to which frequency, and which keys play nothing (in a mapping of
  a seven-note scale to the white keys, say).

The tuning is part of the sound. A preset can carry one, and loading it puts that tuning in
place; a preset without one puts twelve equal steps back. Saving a preset keeps the tuning that
is set (the save dialog says so), each side of [A/B](#ab-compare) keeps its own, and the project
keeps it. A sound from ASK plays in the tuning that is set. Choosing a tuning marks the sound as
changed but is not a step of undo; undoing a preset load puts the tuning before it back.

- **Keep my tuning when a preset loads**, at the top of the menu: while it is ticked, loading a
  preset or Init leaves the tuning as it is, so you can browse sounds in your own scale. A small
  padlock on TUNING shows it is on. It is your setting, kept for every project and instance, like
  the window size.

TUNE and TRANSPOSE still move every key, and pitch bend and glide work as before. Notes held while the tuning changes move to their new pitch; one on a key the new tuning leaves out ends, as if let go. A file that cannot be
read is refused with a note saying why, and the tuning stays as it was. MTS-ESP is not
supported.

## Presets

Click the preset name to open the browser. It covers the page and leaves the Play row free.
**01 INDEX** lists the categories and, under PACKS, the packs the factory sounds come in (the
first ones are Core). **02** lists the presets of the category or pack, numbered as in the
top bar (Nº 021; your own are U 001, U 002 ...), each with a drawing of its first oscillator's
wave. **03 ENTRY** describes the sound that is loaded: its wave, what it is made of, which
effects are on, its routes, macros and notes. Type in the search box to filter: every word you
type has to appear somewhere in a sound's name, category, pack, tags, notes or author, in any
order, so "warm pad" also finds "Pad Warm" and "dark techno" finds a bass whose notes say dark
and whose tags say techno. Clicking a preset loads it at once so you can play it; double-click,
CLOSE or Esc closes the browser. The arrows on either side of the name step through all presets
without opening the browser.

**The factory sounds.** 1052 sounds in 35 packs. Every sound outside Core also carries tags: its
genres, its character, how it answers your playing (velocity, mod-wheel, aftertouch, mpe) and
the part of the engine it shows off. The search reads them, so typing "hip-hop" or "aftertouch"
lists those sounds.

| Pack | Sounds | What is in it |
| --- | --- | --- |
| Core | 157 | The first sounds, in every category |
| Core II | 46 | More of every category |
| Low End | 47 | Subs, booms, analog mono and FM basses, a bass sequence |
| Club & Heavy | 19 | House, techno and garage chords, drum and bass and dubstep leads, growling basses |
| Euphoria & Neon | 25 | Trance and synthwave chords, pads, plucks and leads |
| Dust | 23 | Lo-fi chords and plucks, warbling pads, vinyl beds |
| Struck & Bells | 26 | Mallets, glass, FM bells, struck and plucked tones |
| Ambient | 27 | Evolving pads, drones, granular textures, voices |
| Cinema | 27 | Hits, braams, risers, impacts, tension beds |
| Motion & Arps | 27 | Step sequences, rhythmic pads, arpeggiator patches |
| Hip-Hop & R&B | 43 | Pure, nearly dry pads with vinyl wear, drill and pluggnb sounds, comping chords, effects for the turns of a beat |
| Leads & Expressive | 27 | Gliding, talking and pure leads, most played with aftertouch or MPE |
| Drums & Lab | 16 | One drum per sound (kicks, snares, rims, toms, a hat, a clap, a snap, a cowbell) and three patterns |
| Weight | 22 | Slide, ringing, split and kick-bass subs, round R&B basses, FM knocks, a sub boom and half-time bass patterns |
| Soft Focus | 20 | FM and warm poly chords, pure dry pads and lusher pads, soft bells, soft leads and two vowel pads on the voices |
| Slowed Down | 25 | Pads, chords, voices and basses that drag, slur and smear: copies pitched down under them, tape that slows, spectral blur, a slow rotary, grains frozen or run backwards |
| Blown Out | 25 | The harsh camp of phonk, Brazilian funk and rage: clipped, folded and rectified leads and subs, clanging metal tones, blown-out chords and drums, and a signal blast, an engine rev and a mute before the drop |
| Knock & Shuffle | 25 | Knock basses, a gated sub, tuned toms, a granular shaker and a clap in a short room, quick pads, call leads, swung patterns and a rolling build, for amapiano, gqom, afro house and their neighbours |
| Club Rap & Footwork | 25 | Kick-basses for one key, long booms, a squeak, layered claps, chopped rhythms, shouts, calls and a falling stab |
| Rave Science | 25 | Diving and grinding leads, reeses and rolling basses, distorted kicks, risers and falls, gated patterns and two stabs for breakbeat, jungle, hard dance and psytrance |
| Grime & Garage | 25 | Pitch-drop square and sine basses, talking and gargling basses, glassy plucks, square leads, a vocal-chop lead, 2-step drums, stab chords, vocal chops, pads and gated chords |
| Concrete & Steel | 25 | Industrial and cold sounds: rolling and gated basses, metal drums with weight under them, noise and machinery beds, cold leads, dark pads, metal loops, a surge and a slam |
| Dub Chambers | 25 | Whole chords from one key, echoes and rooms played as instruments, for dub, dub techno and minimal: stabs, chops, subs, pads, beds and throws |
| Wall of Fuzz | 25 | Walls of fuzz, tremolo shred, octave-up and howling leads, power fifths, fuzz over clean subs: big from density, with the reverb on M4 |
| Tape Workshop | 25 | The old electronic studios: lab-oscillator and ring-modulated leads, tape loops, splices and varispeed, long sequences, additive and shifted bells, warm valve and wire-recorder pads, a split bass |
| Microsound | 25 | Clicks, tiny grains, stutters, dropouts, stepped and bitwise waves and data noise, each on a body: beds, hits, plucks, patterns, pads, leads and a bass |
| Console Era | 25 | Old game-console and home-computer chip sounds finished over a full body: FM leads and bells, 4-bit wave-channel leads and basses, tracker arps that fake chords, noise-channel drums, low-rate sampler plucks and game gestures |
| Mirrorball | 25 | Octave, wah and bubbling basses, pumping and gated chord loops, flanged stabs and glassy FM chords, spinning and gliding leads, lush pads and arps for disco, boogie, filter house and city pop |
| Latin Pulse | 25 | Riddim, kick and scooping basses, squeaky and ringing plucks, tremolo and talking leads, a rim, a clap, a shell hit and a scraper, 3+3+2 and 3-2 patterns, a riser and a stop, two pads and a comping chord, for reggaeton, dembow, dancehall, cumbia, guaracha and soca |
| Drone & Ornament | 25 | Buzzing and clean drones that hold, leads that bend, scoop and shake, a quarter-tone wheel and six sounds tuned to Rast, tuned resonances that ring along, pulses in 7/8 and 9/8, a low and a high drum stroke |
| Between the Keys | 25 | Just intonation and the harmonic series: one-key pure chords, undertones, beating and pure-interval drones, and sounds in Bohlen-Pierce, 7, 19 and 31 equal steps and other tunings |
| Resonant Bodies | 25 | Struck, plucked, rubbed and blown objects (glass, springs, wire, plates, tubes, clay, cardboard, water) on combs and the Resonator, each with a body under its ring |
| Body & Voice | 25 | Voices and the body as instruments: mouth and body percussion, chant, whispers, hums, a throat's rasp, a growl and a scream, leads that croon and crack, pads of hums and vowels |
| Gloss Pop | 25 | Bright but full pop: rubbery and chirping drums, square and FM plucks, stacked, squeaky and glitching leads, springy and crunchy basses, glossy chords, pitched-up voices, glitter and zips |
| Creatures & Machines | 25 | Birds, frogs, insects, a whale, a wolf and a purr; machines you can play (an engine, a servo, a turbine), hum, a server room, telephone and modem tones, interface sounds |

An orange dot after the name means the sound has been changed since it was loaded or saved.

**Saving.** Click SAVE, give the sound a name and a category (pick one from the list or type a
new one), and press Return. Your presets are marked USER in the browser and numbered U 001,
U 002 and so on. Saving a changed
factory preset under its own name does not replace the original: both are listed.

**Deleting.** Select one of your own presets in the browser and click DELETE, then confirm. It
goes to the Trash. Factory presets cannot be deleted.

**Sharing.** A preset is one small file ending in `.cnopreset`. `•••` > Export preset writes
one anywhere you like; `•••` > Import preset or dropping the file onto the window loads one.
SHOW FILE in the browser reveals a preset of yours in the Finder. A preset contains every
setting, its modulation routes and LFO shapes, and any wavetables you imported for it. It does
not contain samples of your own: send those along with it, from your Samples folder.

**In a host.** The host saves the complete state of every Cnoidal in the project, including
sounds you never saved as presets. Nothing is lost if a preset is later renamed or deleted.

## Asking for a sound

On the ASK page you type what you want to hear ("warm pad that opens slowly") and an AI language
model writes the sound into the synth, so you can play it on the keys below at once and then
ask for changes ("brighter", "less reverb, longer tail"). The model runs on this computer.
Nothing you type is sent anywhere, and it needs no account and no network connection.

The model never makes audio. It chooses and changes Cnoidal's own settings, so what you get is
an ordinary sound: every control shows what it did, and you can carry on by hand. The sounds it
writes are yours, like anything else you make with Cnoidal.

Cnoidal can be built without this page. If your copy has no ASK tab, it was.

**What it needs.** Two things that Cnoidal does not install or download:

- The program that runs the model, llama.cpp. In Terminal: `brew install llama.cpp`
  (that needs [Homebrew](https://brew.sh)). Cnoidal was tried with llama.cpp 1.2.0, and START
  refuses an older one: `brew upgrade llama.cpp` brings it up to date.
- A model file: Qwen3.6-27B at 4 bits, the file `Qwen3.6-27B-Q4_K_M.gguf` from
  [unsloth/Qwen3.6-27B-GGUF](https://huggingface.co/unsloth/Qwen3.6-27B-GGUF) on Hugging Face
  (about 17 GB). Put it in `~/Library/Application Support/Cnoidal/Models/`. To check that the
  download is whole, `shasum -a 256` followed by the file's path, in Terminal, should print
  `5ed60d0af4650a854b1755bd392f9aef4872643dc25a254bc68043fa638392a0`.

While the model is loaded it takes about as much memory as the file is large, so a Mac with
32 GB of memory or more is a sensible minimum. START and STOP work on macOS.

**04 AI MODEL**, at the bottom right of the page, shows where the model is:

| It says | Which means |
| --- | --- |
| Stopped | The model is not running and takes no memory. START loads it, which takes under a minute |
| Loading | The file is being read into memory. A few seconds if the Mac has read it lately, longer the first time |
| Reading | The model is reading Cnoidal's reference: every setting, wavetable and factory sound, and how sounds are built from them. About 25 seconds the first time. Cnoidal keeps what the model read on disk, so after that START puts it back in under a second (START takes about 2 seconds in all), until the model file, llama.cpp or Cnoidal changes |
| Ready | You can ask |
| Asleep | After 15 minutes without a request the model lets go of its memory by itself. The next request loads it again first and puts back what it had read, which adds a few seconds, more if the Mac has to read the model file from disk again |
| Not installed | llama.cpp was not found |
| No model file | Nothing was found at the place shown. For the usual file it also says what the file is, its size and the memory it needs |
| Could not start | The model's program ended at once; the line under it is what the program said |
| Not started here | Something answers on the model's usual port that neither Cnoidal nor its script started. Your requests are not sent to it. USE IT sends them to it anyway, for as long as it keeps answering; START runs the model beside it, on a port of its own |

STOP ends the model and frees its memory at once. The model belongs to the computer and not
to one window: every Cnoidal in a project, and the standalone application, share it. If
another of them is using it when you press STOP, the page says so first, and STOP FOR ALL
stops it for all of them. It keeps running when you close the window. When the last Cnoidal
that used it closes (the project, the host), a model that START loaded stops with it. Left
alone it lets go of its memory after 15 minutes and takes under 1 GB from then on; if
whatever used it crashed, the next ASK page to look stops it then. Activity Monitor lists it as
`llama-server`, with far less memory than it really takes, because the model counts as a file
kept in memory and not as the program's own.

**Asking.** Type in the box and press Return or SEND. The switch under the box decides what the
request is about:

- **NEW** makes a new sound. The model picks the factory sound closest to what you
  described, out of the 30 whose name, category, tags and notes share the most words with
  what you typed or with words that mean the same to musicians ("mellow" also finds warm
  sounds), and changes it. The result replaces the sound that is loaded. Three more close
  matches wait under the conversation (3 MORE, below).
- **CHANGE** changes the sound that is loaded, whichever it is: a factory preset, one of your
  own, or the last answer with everything you have moved by hand since. After the first
  answer the switch moves to CHANGE by itself.

On a Mac with an M5 Pro processor a new sound takes about 20 to 30 seconds and a change to
one about 10, and longer when the sound has to be sent back (the longest of thirteen test
requests took 48 seconds). The answer is worked out at a low priority so that the music comes
first: on a Mac busy with other work, a large session playing say, it can take several times
as long. The line under your request says what is happening
(choosing a starting point, writing the sound, playing and measuring it, repairing it) and
for how long. For a new sound, the factory sound the model begins from goes into the synth as
soon as it is chosen, about 7 to 10 seconds in, so there is something to play while the rest
is written; the line says "playing" and its name. With no model running, a request changes
nothing and the conversation says to press START. The finished sound then takes its place, and undo treats the two as one
step. You can go on playing and use the other pages meanwhile; the request carries on with
the window closed. CANCEL gives up. It leaves the sound as it is, or, once a starting sound has
gone in, leaves that one in the synth: undo goes back to the sound from before. One request
runs at a time.
A request works on the sound as it was when you sent it. If you change the sound in the synth
while you wait (move a control, choose another preset, undo), the answer is not loaded when it
arrives. It waits, and the page offers two buttons: LOAD IT puts the answer in the synth in
place of what is there now, as one step for undo; KEEP MINE drops it and leaves the synth as
it is. Sending another request drops it too.

**3 MORE.** After a new sound, a row under the conversation shows three more factory sounds:
those that matched your request best, besides the one the model picked. Where the sound search
is installed (below), they are chosen by sound as well as by words, and kept apart so that
they do not all sound alike. Click one to hear it at
once, as it is; the model then
writes your request into it, as it did for the first, and the result takes its place as one
undo step. One that has been made already comes back at once, with no wait. Choosing another
while one is still being written gives that one up for it. The row stays until you ask for
something else.

**The sound search.** Besides your words, ASK can find factory sounds by how they sound. Every
factory sound was played and heard ahead of time by LAION-CLAP, a model that places sounds and
descriptions of them side by side, and the result is built into the plug-in. When you ask for a
new sound, CLAP's text half reads your request, and the sounds nearest to it are blended with
the best word matches: words still decide the type when you name one ("bass", "pad", "keys").
That blend is what the model chooses from, and where 3 MORE comes from. It needs the file
`clap-htsat-unfused-text-f16.gguf` (about 250 MB) beside the model's; START then starts it too,
on its own small server, and the model panel says whether starting sounds are found by words
and by sound or by words only. Without it, ASK works as before, by words alone.

**What comes back.** **01 CONVERSATION** shows the model's own account of what it did, the
name it gave the sound, how many things it changed and how long it took. **02 CHANGES** lists
each of those: the setting, its old value and its new one. Modulation routes are in orange,
with the source's code, and their depths in the units they move by (octaves, semitones, cents)
where they have them. **03 SOUND** shows the sound that is loaded: its name, the wave of
oscillator A, its notes, and what the answer measured as:

| Line | What it is |
| --- | --- |
| SPEAKS | How long a held note takes to reach half its loudest level |
| HOLDS | Its level as the key is let go, against its loudest moment: 0 dB holds, -30 dB has died away under the finger. The key is held for one second, or four for pads and other sustained kinds |
| RINGS | How long the sound lasts after the key is let go, echoes and reverb included |
| BRIGHT | The centre of the sound's spectrum. Higher is brighter |
| PITCH | Whether the note sounds at the pitch of the key |
| LEVEL | Loudness and peaks, after the level was set |

Before an answer reaches the synth, Cnoidal holds it to the rules the factory sounds follow,
plays it silently and measures it, and sets its level to match the factory sounds (a slow
swell in a kind the bank plays in short notes, such as chords, is also played held, and levelled
on the louder of the two, whether an envelope or an LFO makes the swell; a sound that starts late
is heard the same way). One of
those rules is about names: a synth sound is not named, described or filed (Keys, Strings,
Brass) as a real instrument such as a piano, a cello or a horn unless it plays a factory sample
of that instrument ("keys" asks for an organ, "strings" for the string ensemble), and never after
a maker or a model. Nor may a name use tine, mallet, nylon, finger, fanfare, tubular or ensemble.
A name you give yourself in the request ("call it Midnight Piano") is kept as you typed it. No
factory sample counts as a piano (Felt Piano does not sound like one), so
ask for a piano and you get a struck, piano-like sound with a name of its own. A sound
that is silent or breaks a rule goes back to the model with the reason, up to twice ("repaired
once"), and so does one too quiet to be levelled up to the factory sounds even at full volume
(a rimshot that is only a faint tick, say). Anything that is still wrong after that is listed in the conversation under "Still
wrong". A sound that is still silent after that, or cannot be played at all, is not loaded:
the conversation says so and the synth stays as it was.

The model cannot hear, so each answer begins with what the sound should measure as: how fast
it starts, whether it holds or dies away under the key, how long it rings, and whether it
should be brighter or darker than the sound it began from. Cnoidal measures the result against
that. A clear miss (a "short" sound that still rings for three seconds because the reverb
stayed on, a "brighter" that did not get brighter) goes back to the model once, with the
figures, and so does a change too small to hear: brighter or darker by less than a third of
an octave, or a tail meant to be clearly longer or shorter that has gone less than half the
way there. If the second answer still misses, it is kept and the miss is listed under "Off its
aim", so you can see what to ask for next. This catches what can be measured. It does not
judge character: whether a sound is warm, hollow or aggressive enough is still yours to hear.

A new sound keeps whatever the request says nothing about from the factory sound it began as,
so a request that names one quality changes a few settings and one that names several changes
more. Modulation that an answer leaves pointing at something it switched off is removed, and a
macro that only moved that goes back to being unnamed. An answer that turns up the settings of
an effect, a filter or a source that is off, without switching it on, has it switched on, so
"more reverb" is heard on a sound whose reverb was off.

**Keeping and taking back.** Every answer is one undo step, named after the request ("Ask: warm
pad that opens slowly"). UNDO on the page is the undo of the top bar, so it also takes back
changes made by hand. An answer is not saved by itself: the orange dot after its name says so.
SAVE AS... opens the save dialog with the category AI filled in. In a host, the project keeps
the sound like any other unsaved sound. The conversation itself is kept for as long as the
plug-in stays open in the project and is not saved with it.

**What to expect.** The model can set anything a preset holds: every control, the built-in
wavetables and samples, modulation routes, LFO shapes and macro names. It cannot draw a
wavetable, use a sample of yours, or listen to a recording. It reads numbers, not sound, so it
can be wrong about how something sounds: say what is off ("too harsh", "the attack is still
too fast") and it will try again from where the sound is now.

## Automation and MIDI

Almost every control can be automated by the host; the parameters carry the names you see in
the window ("Filter 1 Cutoff", "Osc A Position"). A few settings that cannot change smoothly
while a note sounds are left out: oscillator kind, polyphony, bend range, quality, MPE and the
sample root notes. The ON switches of the oscillators, the sub, the noise and the filters are in:
switched while a note sounds, a source or a filter fades in or out over 5 ms.

Cnoidal responds to:

| MIDI | Effect |
| --- | --- |
| Notes and velocity | Play; velocity is also a modulation source |
| Pitch bend | Bends by the BEND range; also the BEND source |
| Modulation wheel (CC 1) | The WHEEL source |
| Channel and polyphonic aftertouch | The AFTERTOUCH source |
| Sustain pedal (CC 64) | Holds notes; holds the arpeggio. Like the bend and the wheel, it stays where it is through a host's reset or a bypass; Stop lets it go |
| CC 74 | The SLIDE source |
| All notes off, all sound off (CC 123, CC 120) | Stop |

The wheel, aftertouch and slide do nothing until a preset uses them as a modulation source.

### MIDI learn

Any control can follow a knob, fader or button on a MIDI controller:

1. Right-click the control and choose **Learn MIDI controller**. An orange frame appears around
   it.
2. Move the knob or fader on your controller. The frame goes, and a note at the bottom of the
   window says which controller number now moves the control.

Knobs and faders sweep the whole range of the control. A switch goes on in the upper half of
the controller's travel, and a list is spread evenly across it.

- Right-click > **Learn a different MIDI controller** replaces the assignment, and
  **Forget MIDI controller** removes it. The control's tooltip shows the controller it follows.
- `•••` > **MIDI controllers** lists every assignment, and can forget one or all of them.
- Learning gives up by itself after 30 seconds if nothing moves. Right-click > Stop learning
  ends it sooner (as does Esc in the standalone application).

Good to know:

- Assignments describe your controller, not a sound. They stay when you change presets, they
  apply to every Cnoidal in every project, and they are kept in the settings file
  ([Files and folders](#files-and-folders)), not in presets or projects.
- One controller moves one control, and one control follows one controller. Teaching a
  controller something new takes it away from the control it moved before.
- A controller that has been learned does only that: teach the modulation wheel (CC 1) to a
  fader and it is no longer the WHEEL source until you forget it.
- The sustain pedal (CC 64), bank select, data entry and the channel mode messages cannot be
  learned. While MPE is on, CC 74 stays the SLIDE source.
- The host is told about every move, so a host that is recording automation records it, and
  one move of the controller is one step for [undo](#undo-and-redo).
- The plug-in has to receive the controller. In most hosts that means the track is selected or
  armed for recording.

Your host's own controller assignment does the same job per project instead; where the host
offers it, it is under **Host** in a control's right-click menu.

`•••` > Stop all notes silences everything, should a note ever hang.

## The standalone application

Cnoidal.app plays without a host. Click **Options** in its title bar and choose Audio/MIDI
Settings to pick the audio output, the sample rate and buffer size, and to switch on your MIDI
keyboard. The same menu can save and reload the complete state of the application.

The standalone application has no song to follow, so it has a tempo of its own: **TEMPO** on
the Play row, 20 to 300 beats per minute. Click the arrows, drag the number up or down (Shift
for tenths), turn the scroll wheel over it, or double-click it to type one. Tempo-synced LFOs,
step sequencers, the delay and the arpeggiator follow it, and it is saved with the
application's state. In a host, Cnoidal follows the host's tempo and shows no TEMPO.

Cmd-Z and Shift-Cmd-Z undo and redo, as the arrows in the top bar do.

## Keeping the processor load down

The top bar shows the load. What costs most, in order:

1. **Unison times polyphony.** A chord of 6 notes with 16 unison voices on two oscillators is
   192 oscillators. Unison of 5 to 7 is usually as wide as 16.
2. **QUALITY.** 4x costs twice as much as 2x. Use 4x where you can hear the difference.
3. **Long releases and long reverbs** keep voices and tails alive. Lower VOICES to cap it.
4. **Granular** with very high DENSITY and long SIZE.

Effects cost little and only once per instance, however many notes are played.

## If something goes wrong

**Logic, GarageBand or MainStage does not list Cnoidal.** Quit and reopen the host; Audio
Units are scanned at start. If it is still missing, open Logic's Settings > Plug-in Manager,
find Cnoidal under Chieng and press Reset & Rescan Selection. Restarting the Mac clears the
system's Audio Unit cache, which fixes most remaining cases.

**The installer or the application will not open ("cannot be opened", "Apple could not verify
it is free of malware").** That copy was not signed and notarized with an Apple Developer ID.
Double-click it once and close the message. Then open System Settings > Privacy & Security,
scroll down to Security, click **Open Anyway** next to its name and confirm with your password.
It opens normally from then on. (Before macOS 15, right-clicking it and choosing Open also
worked; from macOS 15 on it does not.) If it came in a zip file, do this with the file inside
the zip after unpacking it, before installing anything from it.

**A host other than Logic does not find it.** Check the host scans the standard folders in the
table under [Installing](#installing), and run its plug-in rescan.

**An oscillator is silent and its name is red.** The sample it uses is no longer where it
was. Click the name and load it again from its new place.

**No sound in the standalone application.** Options > Audio/MIDI Settings: check the output
device, and that your keyboard is ticked under MIDI inputs.

**Clicks at the start of notes.** ATTACK at zero starts a wave at full level. Raise it to a
millisecond or two, or set the oscillator's RND PHASE to 0 % and PHASE to 0° so every note
starts at a zero crossing.

**It distorts.** Lower MASTER, or the LEVEL of the oscillators. The orange line in the output meter
shows the limiter working. Limiting a little is harmless; limiting a lot sounds squashed.

**A fader moves by itself, or a MIDI controller moves the wrong control.** The controller has
been taught to it. `•••` > MIDI controllers shows what is assigned; choose Forget there, or
right-click the control.

**A preset sounds different on another computer.** It uses a sample of yours that is missing
there: put the file in that computer's Samples folder, or use **Find** in the oscillator's
list. Presets that use only built-in sounds and imported wavetables are self-contained.

**My presets saved in GarageBand do not show up elsewhere.** GarageBand runs plug-ins in a
restricted environment and may keep their files in its own container instead of your Music
folder. Export the preset from the `•••` menu and import it in the other host.

**ASK says the model is not installed, though it is.** Cnoidal looks for the program
`llama-server` in `/opt/homebrew/bin` and `/usr/local/bin`, which is where Homebrew puts it.

**ASK answers "The model did not answer".** The model's program ran into trouble or was
stopped from somewhere else while it worked. Press STOP, then START, and ask again. What the
program wrote while it ran is in the file `cnoidal-ai-server.log`, in the folder
`~/Library/Application Support/Cnoidal/Run`.

**START does nothing useful in GarageBand.** GarageBand runs plug-ins in a restricted
environment, and the ASK page has not been tried there. A plug-in there may not start other
programs, nor read the key that a model started by Cnoidal asks for, so ASK in GarageBand
cannot use the model. Use Logic, MainStage, another host or the standalone application.

## Files and folders

| What | Where |
| --- | --- |
| Your presets | `~/Music/Cnoidal/Presets`, one folder per category |
| Your wavetables | `~/Music/Cnoidal/Wavetables` |
| Your samples | `~/Music/Cnoidal/Samples` |
| Window size, Night chart, author name and MIDI controller assignments | `~/Library/Application Support/Cnoidal/Settings.json` |
| The language model the ASK page uses (you put it there) | `~/Library/Application Support/Cnoidal/Models` |
| What the model last read of Cnoidal's reference, about 1.2 GB. Only the latest is kept; if you delete it, the next START reads again for about 25 seconds | `~/Library/Application Support/Cnoidal/Run/Reads` |

The folders are made the first time they are needed. Anything you put into them by hand shows
up in the lists: preset files in the browser (a file placed directly in `Presets` appears under
User), audio files in the oscillators' User menus (wavetables saved from the wavetable editor
are put in `Wavetables` for you). `•••` > Open preset folder, and Open
wavetable folder / Open sample folder in an oscillator's list, take you there.

Back these folders up with the rest of your music. Removing or reinstalling Cnoidal does not
touch them.

## Acknowledgements

Cnoidal is free software, released under the GNU Affero General Public License, version 3, and
comes with no warranty. Its source code is at <https://github.com/ajchieng/cnoidal>.

Cnoidal is built with JUCE and uses the IBM Plex typefaces and the VST 3, Audio Unit and CLAP
plug-in SDKs. `•••` > Licences shows the licences of these and of the other third-party
software inside Cnoidal.

VST is a registered trademark of Steinberg Media Technologies GmbH. CLAP is a trademark of
Bitwig GmbH. Audio Units, Logic Pro, GarageBand and MainStage are trademarks of Apple Inc. All
other product names belong to their owners and are mentioned only to say what Cnoidal works
with.

The name Cnoidal and its logo are the project's own trademarks. The licence covers the code,
not the name: a changed version that is given to other people needs a different one
(`TRADEMARKS.md`, with the source).

The factory presets, wavetables and samples are dedicated to the public domain (CC0 1.0). The
music, recordings and presets you make with Cnoidal are yours.
