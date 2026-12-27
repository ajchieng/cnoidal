# Changelog

## Unreleased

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

Fixes for crashes, hangs and stuck notes, found by reading the whole code and by tests that
feed the synth damaged and hostile input. No factory preset sounds different (each one is now
compared with a recorded fingerprint on every test run).

- A value that is not a number, from a damaged preset or project, a typed "nan", a host's
  clock or a reply from the model, no longer silences the synth until it is reloaded. On Intel
  Macs the same values could hang or crash the audio thread.
- A preset file or project state made of thousands of nested brackets no longer crashes the
  host, and one that unpacks to gigabytes is refused. Presets over 32 MB and states over 64 MB
  are not loaded.
- A sound file whose header claims more audio than the file holds, or an impossible sample
  rate, no longer makes the synth reserve gigabytes of memory. Sample rates from 1 kHz to
  768 kHz are accepted, and a floating-point file with enormous sample values is brought
  within 18 dB over full scale.
- Changing VOICE MODE with a key held no longer leaves the note sounding after the key comes
  up.
- In MONO and LEGATO, a key pressed in the last instant of the previous note's release is no
  longer silent.
- With the arpeggiator on and the pedal down, the arpeggiator's notes keep their length. They
  used to pile up until the pedal came up.
- A LOOP END moved behind the play position (by an LFO, automation or a shorter sample) no
  longer makes a loud click.
- Bypassing the plug-in clears delay and reverb tails. An old tail used to play when the
  bypass ended.
- The window opens at the size it was saved at. It used to open small and overwrite the saved
  size.
- The preset list no longer reads memory that is not set up yet while the browser is built.
- ASK: STOP could end an unrelated program if the model's server had crashed and its process
  number had been given to something else; the page then also showed "loading" for good. The
  server is now known by its process number and the moment it began, and anything else is
  left alone. The file that records this, and the server's log, moved from the shared
  temporary folder to `~/Library/Application Support/Cnoidal/Run`, which only you can read.
  A server started by an earlier version shows as running but has to be stopped where it was
  started.
- ASK: an answer that still plays as silence after two corrections is not loaded.
- ASK: an answer that arrives after you changed the sound in the synth is not loaded over
  your changes. The page offers LOAD IT and KEEP MINE.
- `scripts/ai-server.sh` unloads the model after 15 minutes without a request, as START does,
  says "ready" only for the server it started, and keeps its record of a server that did not
  stop.

ASK: how the plug-in talks to the model's server.

- START runs the model on port 8090, or on a free port of its own when something else holds
  8090, with a key made for each launch; requests carry it, and what answers is taken for the
  model only if it accepts the key and holds the model that was started. Anything else on port
  8090 is shown as "Not started here" and sent nothing until you press the new USE IT button.
- Requests go to 127.0.0.1 and nowhere else, follow no redirect and no proxy, and are held to
  limits: an answer of endless length, one that trickles out or one that never comes no longer
  hangs or fills the page. A reply counts only when the server says it has finished; a broken
  connection or a server that went quiet is reported as such, and a request has ten minutes in
  all. A server that hangs up while a request is being sent no longer ends the host.
- START runs `llama-server` only if it, and the folder it is in, belong to you or the system and
  nobody else can change them, and gives it an environment of its own. It refuses a llama.cpp
  older than the 1.2.0 it was tried with. The page shows which program START runs.
- Every Cnoidal using the model holds a lease on it: STOP warns when another is using it (STOP
  FOR ALL stops it anyway), the last one to close stops a model that START loaded, and a model
  left asleep after a crash is stopped by the next ASK page that looks.
- CANCEL takes back a request still waiting behind START at once, and stops one being played
  and measured; STOP reaches the reading of the reference after START. A long conversation
  about one sound no longer outgrows what the model can read.
- The manual and README say where to get the model file, its size and checksum, and which
  llama.cpp was tried. Help texts suit each system and no longer name developer scripts.

The plug-in and its saved state.

- Samples of your own are kept in your Samples folder: one loaded from anywhere else is copied
  there, and a sound names it by its name in that folder. A preset can no longer make Cnoidal
  open a file elsewhere on the computer; such a sample shows as missing, and **Find** in the
  oscillator's list picks the file and copies it in.
- A learned MIDI controller moved by recorded data while the song plays no longer fills the undo
  history, marks the sound as edited, or opens gestures a host could record. Host automation no
  longer marks the sound as edited.
- Presets, the settings file and wavetables are written whole or not at all: a full disk no
  longer cuts a preset short or empties the settings. A preset save that fails no longer renames
  the sound.
- Preset names and categories can no longer lead outside the preset folder (`~`, `..`).
- MIDI assignments made in the standalone application and a host at the same time are kept.
- A note-off sent in a block of no samples is no longer lost; a controller's value no longer
  holds off automation in an offline render; the on-screen keyboard no longer makes the audio
  thread wait.
- A project saved by a newer Cnoidal keeps its sound here and is saved back unchanged until you
  change something; the window says so. Loading a preset tells the host the sound changed.
- A host that saves while a preset loads, or that lets go of the plug-in on another thread, no
  longer catches it half-way.
- Instances no longer read the whole preset folder when they are made, and presets loaded from
  the browser read their samples without stopping the window.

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
