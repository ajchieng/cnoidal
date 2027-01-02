# Factory preset style guide

How a factory sound is written, checked and listened to. The first 157 sounds (listed as the
**Core** pack) came before this guide. Every sound added in a pack keeps all of it, and the parts
that can be checked are checked: `CnoidalTool presets` refuses to write a bank that breaks a rule
(`factoryRuleProblems` in `Tools/FactoryPresets.cpp`), and the tests run the rest.

## The sound

- **Name.** One or two words, three at most and 24 letters at most, unique in the bank. Say what
  it is or how it feels ("Glass Rain", "Tube Organ"), never what it copies: no makers, models,
  instruments sold under a name, artists or songs. `Tools/PresetTags.h` holds the words that are
  refused, in names and notes alike (Juno, 303, DX7, Rhodes, ...).
- **No promised instruments.** A synth patch that tries to sound like a real instrument (a cello,
  a horn, an electric piano, a clav, a kick drum) is usually the weakest sound in a pack: in the
  Core II listening, most of the drops and renames were exactly these. Name or describe a sound
  as a real instrument only when it is built on a factory sample of that instrument (Brass
  Ensemble, Marimba, Kalimba, the drum samples, ...) and sounds like it. No sample makes a sound
  a piano: Felt Piano, listened to, did not sound like one (31 December 2026), so a sound built on
  it names and promises no piano, and the bank refuses one that does. The same holds for
  the categories Keys, Strings and Brass, and for those words in a name: "Synth Brass" still
  promises brass. A sound that is not the instrument goes in the category of what it does, with
  a name that names no instrument: in Core II the cello patch became the Lead "Lone Lament", the
  synth brass the Chords "Sync Swell", the electric piano patch the Pluck "Barking Bend".
  Some words are refused in a name whatever the sound is made from, because they hint at an
  instrument: tine, mallet, nylon, finger, fanfare, tubular and ensemble (plurals too). The bank
  refuses a name that uses one; notes may use them where they promise no instrument.
- **Notes.** What the sound is and how to play it, in a sentence or two, then what each macro
  does: "Hollow pulse bass that growls when played hard. M1 opens the filter, M2 adds drive."
  Every macro that has a route is named in the notes as M1 to M8.
- **Macros.** Each one changes the sound itself: a filter, a wave position, a detune, an envelope.
  At most one macro may do nothing but turn an effect's mix up.
- **Tags.** At least two, from `docs/preset-tags.md`. A tag about expression or the engine
  (`velocity`, `granular`, `warp` ...) has to be true of the sound; the bank checks it.
- **Velocity.** Always answers velocity through a route (brightness, attack, a layer), beyond
  the plain loudness every sound has. Not required of FX, Texture and Cinematic.
- **Mod wheel.** A route from the mod wheel on every Lead, Pad, Bass, Keys, Strings and Brass
  sound, doing something musical (vibrato, filter, a second layer, more movement).
- **Low end.** A Bass is mono below about 150 Hz: keep unison, noise width and chorus off its
  lowest layer, and put stereo on a layer above. (Measured by ear and by `survey`, not checked.)
- **Defaults.** QUALITY 2x and the limiter on (checked).
- **CPU.** No heavier than the heaviest sound of the first bank, Granular Voices, at QUALITY 2x.
  `check` fails a pack sound that takes more than half again as much of a core as Granular
  Voices takes in the same run.
- **Level.** Automatic: `presets` sets each sound's master volume by playing it the way its
  category is played. Never set it by hand. An FX or Cinematic sound meant to be played as a
  chord says so in its notes and is marked `.playedAsChord()`, so it is levelled on a chord, not
  one note; the bank refuses one whose notes speak of a chord unless it is marked.

## A pack, from brief to bank

One pack of about 50 sounds at a time, one session each.

1. **Brief.** 50 one-line ideas, spread over the pack's categories. Check them against the names
   already in the bank and against `CnoidalTool coverage --report` (which parts of the engine no
   sound uses yet).
2. **Write** the sounds in `Tools/Bank/<Pack>.cpp`, as a function that starts with
   `b.pack ("<Pack>")`. Declare it in `Tools/PresetBuilder.h` and call it at the end of
   `buildFactoryPresets()` in `Tools/FactoryPresets.cpp`. CMake picks up every file in
   `Tools/Bank` by itself (configure again after adding one).
3. **Generate:** `CnoidalTool presets Assets/Presets --pack "<Pack>"` levels the pack's sounds,
   keeps every other sound's level, and writes the review files and `Assets/Bank/factory.cnobank`.
   The rules, the levelling and the names all have to pass. Build again afterwards: the tool
   measures the bank built into it, not the file.
4. **Measure:** `CnoidalTool check`, `similar` (no near-copies, by ear or by settings),
   `coverage --report` and `survey`. Fix anything out of line before anyone listens. Then let the
   tests know the pack: `coverage --write-allowed Tests/reference/coverage-gaps.txt` takes the
   gaps it filled off the list (`presets-coverage` fails until then), and `fingerprint --write`
   records its sounds for `presets-reference` (check that it only adds to the file).
5. **Listen:** `CnoidalTool audition-page "<Pack>"` writes `build/audition/<Pack>/index.html`,
   with underscores for spaces in the folder's name, with every sound played the way its
   category is played. Open it in your own browser (nothing opens by itself), mark each sound
   keep, fix or drop, and save `verdicts.json`.
6. **Act on the verdicts:** fix what was marked fix, take out what was marked drop, and play
   only the changed sounds again: `audition-page "<Pack>" --only "<Sound>, <Sound>"` writes
   `build/audition/<Pack>_again/`, whose page saves `verdicts-again.json`. Write the gaps and
   fingerprints again after any change.
7. **Commit** the pack when asked to.

## Sounds made after the 500-sound plan

`docs/presets-500-plan.md` holds every sound made after it to more than the rules above. A sound
counts as new when its name is not in `Tests/reference/pre-plan-sounds.txt` (the 510 sounds of
the bank when the plan was made, written once by `CnoidalTool pre-plan --write`; the
`presets-pre-plan` test fails if one of them leaves the bank, or if the list no longer holds 510
names). The shipped sounds keep their names and settings.

- **Names.** No genre, scene or culture word (`genreWords()` in `Source/Plugin/NameRules.h`,
  rule R3), and no real instrument unless the sound plays that instrument's sample (the rule
  ASK's sounds keep). The bank refuses the sound when it is written.
- **Solid.** `check` plays each new sound at its saved settings, with M3 and M4 at zero, and fails
  it when it speaks, stops or holds outside its category's limits (the plan's "Solid by default"
  table; `quality::solidLimits` in `Tools/BankQuality.cpp`). A template stands for a role, so it
  is judged as the category its line in `Tests/reference/new-sound-allowances.txt` names
  ("Basic Slide Sub: role: Bass"); a new sound in a category with no row, a template without a
  role included, fails.
- **Polished.** `check` also measures body (100–500 Hz) for Pad, Chords, Bass and Vocal, a tone
  that moves inside a held note (its first half second against its last; a sound that is over
  within a second, the first half of it against the second), three takes of a note that do not
  sound the same, no fizz at
  3–8 kHz above 0.5–2 kHz, the mono sum and the low end below 200 Hz, and no single bare
  oscillator, at the limits in `quality::Thresholds` (`Tools/BankQuality.h`). A miss fails the
  build, as a solid miss does. Drums, FX and Cinematic are held only to the mono check, Bells are
  not held to fizz, and a Bass is not held to "not identical twice" (a sub hits the same way every
  time).
- **Novel.** `CnoidalTool novelty "<Pack>"` lists each new sound's nearest older sound by ear
  and by settings, and fails one under 4.0 dB from an older sound that also moves alike (the
  same spread of pitch, repeat in the level, width and pan, and change in its spectrum).
  `similar` holds every new sound to the same gate, so the `presets-similar` test fails it too.
  `novelty "<Pack>" --as-new` tries the gate on a shipped pack.
- **Allowed exceptions** go in `Tests/reference/new-sound-allowances.txt`, one a line, with the
  reason the brief gives: a deliberate pure role for `bare`, a tuning the measures cannot hear
  for `novelty`.
- **Measure the whole bank** with `CnoidalTool quality` (`--csv <file>` for every number,
  `--files <folder>` for preset files outside the bank). It only reports.
- **Listen in pairs.** `audition-page "<Pack>"` plays each new sound and then its nearest older
  sound, and adds two verdicts, "too close" and "thin / plastic". Both count as drops toward the
  plan's 20 % stop rule. `--paired` does the same for a shipped pack.

## How each category is played on the audition page

| Category | Played as |
| --- | --- |
| Bass, Lead | a line of eight notes, accents on every other one |
| Pad, Strings, Texture, Vocal, Brass | two held chords |
| Keys, Pluck, Bells, Chords, Templates | four chords |
| Arp, Sequence | one chord held for four seconds |
| Drums | four hits, from soft to hard |
| FX, Cinematic | one long note, or a long chord for a sound marked `.playedAsChord()` |

A sound with a mod wheel route then holds a last note or chord, as it was played, while the wheel
goes from 0 to full.
