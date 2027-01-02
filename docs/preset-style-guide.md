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
  Every macro that has a route is named in the notes as M1 to M8. The first sentence has rules
  of its own, in the next section.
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

## The first sentence of the notes

The first sentence is read three ways:
- by ASK's word search, which counts every word of a request found in the notes when it lists
  the 30 or so sounds a new sound may begin from;
- by the model, which is shown that list as `name (category): notes` and picks the closest
  sound. It can tell two pads apart only if their sentences say how they differ;
- by a musician browsing the bank.

So it says what the sound is and what sets it apart from the other sounds of its category, in
plain words, and every word of it is true of the sound.

The 510 shipped sounds were rewritten to these rules on 2 January 2027. Two days before, every
first sentence had been rewritten the way a musician asks for a sound. That version piled on the
same mood words and uses: "warm" was in 88 first sentences, a use in 295. It also lost how many
sounds make their sound, so the sounds of a category read more alike.

- **Shape.** Up to two character words, the kind of sound, what makes it itself, and at most one
  short use: "A dark FM pluck with a rounded attack and a triangle an octave up, lightly
  chorused, for R&B chords and lines."
- **The kind of sound, always:** pad, bass, sub, lead, pluck, chords, stab, arpeggio, sequence,
  bells, choir, drone, texture, riser, hit and so on, matching the category.
- **What makes it itself, always.**
  - Its source: saw, square, sine, triangle, pulse, FM, noise, granular, an octave or fifth
    layer, or a sine sub. A sample is named by what it is: a sampled choir singing "ooh", a
    sampled tape loop. A wavetable is named by how it sounds, not by its factory name.
  - What it does: swells in over about two seconds, the filter opens as it is held, wobbles in
    eighths, glides, rings long, breaks into grains.
  - Above all, what sets it apart from its nearest sounds in the category (`similar`, `survey`).
- **Character words: at most two, each true**, and at most one vague word (warm, soft, lush,
  airy, dreamy, huge, big, epic, moody, cinematic, retro, vintage, smooth, mellow, rich, fat,
  thick, heavy, ...).
  - Never three adjectives before the noun.
  - "Soft" only as "soft attack", or where softness is the difference.
  - The table below says what each measurable word needs.
- **A use, rarely.**
  - At most one "for ..." naming at most two uses, and only when the use sets the sound apart
    from its nearest sounds (a drill slide among plain subs).
  - Genres belong in the tags, which the search reads too. Fewer than one sentence in three in a
    category has a use, and none repeats a use its name already gives.
- **Playing instructions stay** ("Hold a chord: ..."). The sentence does not repeat what the rest
  of the notes says about macros, the mod wheel or velocity.
- **A category's sentences read apart.** At most about one in five of them opens with the same
  word, and no phrase is reused from sound to sound.
- **Form.** One sentence of 10 to 26 words, ending in a full stop, with no ". " inside it (the
  first one ends the sentence). Plain ASCII, in sentence case.
- **Nothing invented, no instrument promised.**
  - No effect, layer, motion or interval the settings do not show: "an octave up" only when an
    oscillator is set an octave up.
  - The name rules above hold for notes too. No instrument unless the sound plays its sample,
    and no kick or snare outside Drums. Never 808, a brand, a model, an artist or a song.

What the measurable words need, against `CnoidalTool survey`. Survey plays one C3 for about two
seconds and lets go. A rank is the sound's place among the rest of its category in the same
survey, from 0 (lowest) to 100.

| Word | Needs |
| --- | --- |
| bright | centre over about 2000 Hz, or rank 70 or more (and not under 600 Hz) |
| dark | centre under about 500 Hz for pads, keys, leads, plucks and bells, or rank 30 or less |
| soft attack, swells, fades in | speaks in 150 ms or more (a slow swell: 500 ms or more) |
| punchy, snappy, percussive | speaks in 15 ms or less, and falls 6 dB or more while held or has a short tail |
| pluck, decays, short | held level 15 dB or more below its start when the key is let go |
| tight, stops dead | a tail of 0.5 s or less |
| sustained, held, drone | held level within 6 dB of its start |
| long tail, rings long | a tail of 3 s or more |
| opens, brightens as held | end brightness over 1.3 times the start, or a filter or position route |
| closes, darkens as held | end brightness under 0.7 times the start, or such a route |
| noisy, breathy, hissy | clear 0.6 or less, or a noise layer |
| clean, pure | clear 0.9 or more, and no drive above 0.3 |
| gritty, dirty, distorted, crunchy | drive 0.3 or more, a bitcrush, downsample, fold or tape saturation |
| wide | unison with width, chorus, ping-pong delay or a stereo widener |
| dry | reverb and delay off, or mixed at 0.1 or less |
| deep | centre rank 30 or less, or a sub |
| warm | centre rank 50 or less, and nothing bright claimed |
| glides, slides | a glide of 0.06 s or more |
| detuned, beating | unison detune, or oscillators a few cents apart |

The bank does not check these rules when it is written. Read a new sound's first sentence
against its survey line and its settings before it goes in.

## A pack, from brief to bank

One pack of about 50 sounds at a time, one session each.

1. **Brief.** 50 one-line ideas, spread over the pack's categories. Check them against the names
   already in the bank and against `CnoidalTool coverage --report` (which parts of the engine no
   sound uses yet).
2. **Write** the sounds in `Tools/Bank/<Pack>.cpp`, as a function that starts with
   `b.pack ("<Pack>")`. Declare it in `Tools/PresetBuilder.h` and call it at the end of
   `buildFactoryPresets()` in `Tools/FactoryPresets.cpp`. CMake picks up every file in
   `Tools/Bank` by itself (configure again after adding one). Each sound's first sentence keeps
   the rules in "The first sentence of the notes".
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
