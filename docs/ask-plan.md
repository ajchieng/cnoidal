# Plan: making ASK better, and when to train a model for it

Status: a plan, written 2026-12-30. Step 1, the bench, is built and its first two-seed run is
scored; see "Step 1 as built" and "The first real run" at the end. It is in `main` with the rest of
1.2.0, and so is the speed work this plan left out (the model's read of the reference saved to
disk, the starting sound loaded at once, shorter replies). Step 2's smallest fixes are made and
measured against `main` (faster, far fewer instrument names, otherwise level); see "Step 2, the
smallest fixes" at the end. The rest of step 2 and steps 3 to 5 are not started, and each needs
its own go-ahead.

## The short version

The thing that would improve ASK most right now is not a dataset. In order:

1. **A scoring harness**, so every later change can be shown to help or not.
2. **Cheap fixes that use the model ASK already has**: better retrieval, more measurements,
   musical units for modulation, several candidates.
3. **Well-described base presets**, which retrieval, the harness and a later dataset all need.
4. **A log of real requests**, kept on this computer.
5. **Last: a dataset made from Cnoidal's own sounds, and a small model fine-tuned on it**, once
   the harness shows the present model's answers are worth copying.

Steps 2 to 4 can overlap; step 1 comes before any of them is judged, and step 5 waits for all four.

## Where ASK stands (30 December 2026)

- A local Qwen3.6-27B (4-bit, 16.8 GB) reads a fixed reference of every setting, then answers
  with a JSON difference that a grammar keeps to real setting names. The sound is rendered on a
  private engine, measured for attack, level as the key is let go, tail and brightness, and sent
  back once if it misses its own stated aim (`docs/history/ai-panel-plan.md`, "Second pass").
- A new sound takes about 21 to 26 seconds and a change 11 to 12.
- Quality has been scored only on 13 requests (`Tests/ai-expectations.txt`). Nobody has listened
  to the results of the latest version. The wording of the reference was tuned while looking at
  those same 13 requests, so their score says little about other requests.
- Requests send a temperature and no seed (`Source/Assist/ModelClient.cpp`), so two runs of the
  same request differ and cannot be repeated.
- On `claude/presets-1000` (not yet merged into `claude/tide-ui-ai`), ASK no longer reads the
  whole bank: for a new sound it is offered the 30 factory sounds that share the most words with
  the request (names, categories, tags, notes), then picks one to start from. It sees their names
  and notes only, not their settings.
- The bank is 158 sounds on `claude/tide-ui-ai` and 416 on `claude/presets-1000`, which is
  growing toward about 1,000 more.
- Two other branches change the parameter set: `claude/fx-rack` (an effects rack and 13 new
  effects) and `claude/quick-wins` (eight macros instead of four). ASK's grammar and reference
  follow the parameter table, but anything recorded against today's settings (scores, examples)
  goes stale when they merge.

## Step 1: the scoring harness

Without it there is no way to tell whether a change helps, and that includes new presets and
training. It has four parts.

**Round trip on the bank.** Each factory sound's own description becomes an ASK request, plus two
rewordings of it. The sound ASK writes is rendered and compared with every sound in the bank on a
vector of measurements. The score is how often the original lands among the five nearest, and the
median rank. Three things this needs that the first sketch left out:

- **Leave the sound out.** ASK's shortlist matches words in the notes, so a request made from a
  sound's notes would find that very sound and copy it. Each round-trip request runs with its own
  sound removed from the shortlist.
- **Strip the macro sentences.** Notes end with what each macro does ("M1 opens the filter, M2
  adds drive"), which nobody would type. The request uses the description part only.
- **A fair vector.** Attack, held level, tail and brightness today, plus the new measurements
  from step 2 as they arrive, and the fingerprint's spectrum (`CnoidalTool fingerprint`). Each
  figure is scaled by its spread across the bank so that no one unit dominates.

Templates (which describe no sound) and the sounds that use the step sequencers (which ASK is not
taught yet) are left out.

**Fixed seeds and repeats.** Send a seed with every request and run each request with two or
three seeds, so a score has a spread and a change can be told from noise.

**About 100 held-out requests.** Written once, before any tuning, and never read while changing
the reference, the prompts or the presets. Mostly in a musician's own words ("something dark and
breathy that swells", "a bass that growls when I hit it hard"), some follow-ups ("less reverb",
"wider"), some vague, some precise. Where a request implies something measurable it carries
expectations in the format of `Tests/ai-expectations.txt`. The rest are judged by ear.

**A blind listening page.** Results of two versions in random order, unlabelled, each rated 1 to
5, saved to a file. The preset audition page (`CnoidalTool audition-page` on `claude/presets-1000`,
with its keep / fix / drop verdicts saved as `verdicts.json`) already does most of this.

**Size.** At about 20 seconds a request on the 27B model, the whole round trip on a bank of 400
sounds with three requests and three seeds would take about 20 hours. The everyday run is a fixed
sample: 60 sounds, three requests, two seeds, about two hours. The full run is for overnight.
(As built: 20 sounds and 57 held-out requests in 2 h 40 min; see the end.)

**Done when** one command gives a score with a spread for the round trip and the held-out list, a
second run without changes lands inside that spread, and the listening page saves ratings.

## Step 2: cheap fixes with the model ASK already has

Days each, not weeks, and every one is still useful after any fine-tuning. Each is kept only if
the harness says it helps. Suggested order, smallest first:

**Musical units for modulation.** A route's amount is now a fraction of the destination's whole
range: "a semitone is 0.0104 and an octave 0.125" (`Source/Assist/SoundSpec.cpp`). Let a reply
write octaves, semitones, cents or percent, and describe existing routes back in the same units.
Old fraction replies keep working. The last miss in the scored run, "warm pad that opens slowly",
came back with a filter that barely opened (296 to 331 Hz), which is the kind of sweep this
affects.

**Measure more.** Nothing checks "evolving", "wobble", "wide" or "add grit" today. Add, on audio
already rendered: movement (how much level and spectrum change over a held note), stereo width
(left and right correlation), and grit (spectral flatness and energy in high harmonics). Let the
aim ask for each in relative steps, "more movement than before", the way brighter and darker
already work. An absolute brightness in Hz failed, so these stay relative too.

**Better retrieval.** The word-match shortlist from `claude/presets-1000` is a start. Three
changes:

- Show the model the settings of the 2 to 4 nearest sounds as worked examples, not only their
  names and notes, so it copies how a pluck or a swell is built here.
- Send only the parts of the reference the request touches, instead of the whole of it, which
  is also most of what makes a cold start slow.
- Match by meaning as well as words: a table of synonyms ("mellow" near "warm", "aggressive" near
  "gritty") or a small local text-embedding model, chosen by the harness.

**Several candidates.** Write 3 or 4 answers, render and measure all of them (cheap), load the
best and offer the rest as variations. With the present model this would multiply the wait by 3 or
4, so it needs either the server's parallel slots (not yet measured on this Mac) or a faster
model, or it starts as a "more like this" button rather than the default.

## Step 3: base presets, by coverage and description first

Count matters less than it seems. Presets pay off three ways: retrieval needs them, the harness
is built from them, and later they are the seeds of the dataset. In order of what matters:

1. **Coverage.** Every kind of sound people will ask for, including the ones the bank is thin on.
   The held-out requests and the request log (step 4) show where those gaps are. Measure it: for
   each held-out request, is there a factory sound the listener would call close?
2. **Descriptions that tell sounds apart.** The first sentence of the notes says what the sound
   is and what sets it apart from the rest of its category, in plain words that are true of it
   ("A dark, closed-vowel choir: a sampled "ooh" doubled by a quieter wavetable choir, swelling
   slowly into a five-second hall"). The rules are in the style guide
   (`docs/preset-style-guide.md`, "The first sentence of the notes"). Sentences written the way a
   person asks for a sound (31 December 2026) piled on the same mood words and uses, and were
   replaced on 2 January 2027.
3. **Count.** The 1,000-preset plan already covers this.

The style guide's rule on real instruments applies to ASK too: a synth sound is not named or filed
as keys, strings or brass unless it is built on a matching sample. What ASK should do when someone
types "piano" is an open question below.

## Step 4: a log of real requests

People's own wording is the hardest thing to generate, and it is where held-out requests should
come from. Keep, on this computer only: the request, whether it was a new sound or a change, the
sound it started from, the settings that came back, and what happened next. Whether the result was
kept, undone or saved is a rating that needs no button; an optional thumbs up or down adds to it.

- Store it in the user's own Cnoidal folder, never in the repository, and never send it anywhere.
  The manual's "Nothing you type is sent anywhere" stays true.
- A setting turns it on or off, with a way to clear it. Whether it is on by default in released
  builds is an open question below.
- Once a request has been read while tuning, it is no longer held out. New log entries can be
  added to the held-out set as a new numbered version, never mixed into the old one.

## Step 5, last: a dataset from Cnoidal's own sounds, and fine-tuning

Only once steps 1 to 4 are in place, the parameter set has settled (`claude/fx-rack` and
`claude/quick-wins` merged), and the harness shows the 27B model's answers are worth copying.
Fine-tuning then buys speed and a smaller download (a 2 to 4 GB model instead of 17 GB), not much
extra quality.

**The arithmetic.** About 1,000 well-described presets with 100 to 200 variations each is 100,000
to 200,000 examples. The preset work already planned is most of the route to that size.

**How variations are made.** Not random settings, which mostly give sounds nobody asks for. Instead:

- Move each preset's macros. They are designed directions with names in the notes ("M1 opens
  the filter"), so the words for the change already exist.
- Apply the changes people ask for as follow-ups: brighter, darker, longer release, more reverb,
  wider, more grit.
- Render each variation, measure it, and keep it only when the measured change is clear and
  points the way its words say.

**Two kinds of example:** a description and the sound it should become (a new sound, written as a
difference from the sound the shortlist would start from), and a change request and the difference
it should make.

**Descriptions** come from the measured change and the macro names, reworded by a locally run
Apache 2.0 model in the style of the real requests from step 4. Not by a hosted model: the
providers' terms restrict using their output to train models. At the present model's speed this
is the slow part, roughly three days of the Mac running for 100,000 descriptions one at a time
(estimate; running several at once should cut it, not measured). Rendering them is hours at most.

**Testing the trained model.** Hold out whole presets, not just examples, so the test does not
contain near-copies of the training data. The small model ships only if the harness scores it close
to the 27B model.

**Rights.** Everything comes from Cnoidal's own engine and presets, so the dataset can be published
with the scripts that make it and a data card. No other company's presets or recordings, per the
legal research.

Each example records the version of the parameter table it was made with.

## Open questions for you

- Build step 1 after `claude/presets-1000` is merged into `claude/tide-ui-ai`, or on a branch cut
  from it now? The harness needs its shortlist and its larger bank.
- When someone asks ASK for a real instrument ("piano", "cello"), should it make a synth sound
  that keeps the instrument's name, give it a name that promises nothing, or say it cannot?
- The request log in released builds: off by default, or on by default with the setting to turn
  it off?
- The two rewordings per factory sound for the round trip: written by the local model, or by
  hand?

## Not in this plan

Speed work that changes no answer: loading the starting sound at once and refining it in place,
saving the model's read of the reference to disk so a start or wake skips it, and showing the
answer as it streams. The local research report (`reports/Cnoidal improvement research.md`, not
in the repository) lists these with estimates. Trying a faster ready-made model is also left out,
though the harness from step 1 is exactly what would judge one.

## Step 1 as built (30 December 2026)

On branch `claude/ask-harness`, cut from `claude/presets-1000` at `9658f0a` so that it has the
word-match shortlist and the 416-sound bank. One command, `CnoidalTool ask-bench`, with `run`,
`report`, `listen`, `tally`, `check` and `pick` (the README has the usage), and two files of
requests in `Tests/ask-bench/`.

What differs from the plan above, or was settled while building:

- **The round trip** covers 62 sounds: four per category (two in Cinematic), picked at random
  from the packs that have been listened to (the first bank and Core II), never a template or a
  sound that uses the step sequencers. Each is asked for in the first sentence of its notes and
  in two rewordings. Claude wrote the rewordings (the open question above); they are in the file
  for anyone to change before the first real run.
- **Leaving the sound out matters more than expected.** Without it, the shortlist would have
  offered the sound itself for 180 of the 186 requests.
- **The measurements for "near"** come from one probe that plays every sound the same way (C3
  held two seconds at velocity 0.8, then three seconds to ring out): attack, level as the key is
  let go, tail, brightness, how brightness moves while held, noisiness (spectral flatness),
  stereo width, and the share of energy in eight bands. Each figure is scaled by its spread
  across the bank, and the bands together count as two figures. Width and noisiness are on the
  bench only; ASK itself still measures what it did (step 2 is still to do). As a check of what
  "near" means: a sound's nearest other sound is of its own category for 47% of the bank, where
  chance would give 9%.
- **A baseline comes free.** Every round trip also records where the factory sound ASK started
  from would have ranked if it had been handed back unchanged, which shows what the model's
  edits add to the shortlist's choice.
- **Seeds repeat exactly.** One request run twice with the same seed gave the same preset, byte
  for byte. Different seeds give different answers.
- **The held-out list** has 112 requests (13 of them changes to the sound before), 44 with
  expectations that can be measured. Claude wrote them too, before any tuning; requests from
  real use (step 4) should replace them.
- **Size.** The whole of both files with two seeds is about 600 requests, about seven hours on
  an M5 Pro: an overnight run. `--limit 60` keeps about 60 lines of each file, in whole groups
  spread through it, so every category stays in: 234 requests, 2 h 40 min with two seeds.
- **The listening page** plays the held-out sounds of the first seed of one or two runs, shuffled,
  under random file names, and keeps which run made which in `key.json` beside it. Ratings stay
  in the browser until "Save ratings" downloads `ratings.json` for `ask-bench tally`.
- **Reasons, counted** (added 31 December, for a larger listening of about 200 requests). Under
  each rating the page offers eight reasons to tick, the kinds of miss the first listening found:
  too subtle / no audible change, wrong setting changed, lacks body or low end, wrong kind of
  sound, fake-sounding real instrument, unwanted artifact, mood or style missed, other. The note
  stays for the rest. `tally` counts each reason at each rating, new sounds and changes (the `>`
  lines) apart. `tally --csv <file>` writes one row per sound: the request, whether it was a
  change and to what, the rating, the reasons (as text and one 0 or 1 column each), the note,
  then what the run's `results.jsonl` holds for it. The figures each expectation was scored on
  get columns of their own (brightness, the opening of a held note, tail and time to speak,
  before and after, with the change in octaves or as a ratio), and every other field of the
  result follows, so a measurement a later run adds becomes a column without a change here.
  A held-out result keeps figures only for the expectations its request has (44 of the 112
  requests have any), so the other rows carry the verdict and the run's counts alone; saving
  every sound's measurements is a change to `ask-bench run`, not made here. `ratings.json` saved
  before the reasons still reads, as ratings with no reason given.
- ASK's own code changed in two places, neither used by the plug-in: a request to the model can
  carry a seed, and the shortlist can be told to leave sounds out.

A first run with the real model, 2 round-trip and 2 held-out requests with two seeds each, worked
from end to end: new sounds took 31 to 35 s on average and changes 10 to 13 s. It is far too
small to score anything, but in all four round trips ASK's answer ranked farther from the sound
it was asked for (101 to 165 of 416) than the factory sound it started from (45 to 53). If a
full run shows the same, the model's edits are moving sounds away from what was asked, and step
2 should look there first.

## The first real run (30 to 31 December 2026)

`CnoidalTool ask-bench run build/ask-bench/2026-12-30-limit60 --seeds 1,2 --limit 60`, against
Qwen3.6-27B Q4_K_M on this Mac: 60 round-trip requests for 20 sounds (one or two per category)
and 57 held-out requests, each with seeds 1 and 2. All 234 requests answered and none failed;
the run took 2 h 40 min. The results, and a blind listening page for the held-out sounds of
seed 1 (`2026-12-30-limit60-listen`), are in `build/ask-bench/`, which is not in git.

- **The round trip.** The sound asked for is ASK's single nearest answer 5% of the time and
  among its five nearest 13%; its median rank is 49 of 416. Chance would give 0.2%, 1.2% and
  208. The answer is filed in the sound's own category 82% of the time.
- **The starting point alone does nearly as well.** Handed back unchanged, the factory sound ASK
  chose to start from would be among the five nearest 12% of the time, at a median rank of 56.
  ASK's edits moved the answer closer in 60 of the 120 round trips and farther in 55 (5 stayed
  put). So the shortlist and the choice of a start do most of the work, and the model's edits
  add little on average. The smoke run's warning, that the edits always moved away, does not
  hold over 120 requests: they move away about as often as closer.
- **It depends on the sound.** Each category here is only one or two sounds, so this says
  where to look, not what is true. The edits helped most for a pad (Phaser Dawn: from a start at
  rank 269 to 59), a pluck (Rubber Pluck: 232 to 48), a bell (Cluster Chime: 183 to 91) and a
  bass (Wobble Bass: 110 to 58). They hurt for the arps (49 to 140), the organ Chapel Pipes (60
  to 137, filed as a Pad 4 times in 6) and the sequences (48 to 84). The effect Downlifter is
  far from everything on this probe (start and answer both near 380), so the probe says little
  about it; ASK started it from Init 4 times in 6.
- **Short requests do worse.** Each sound's second request is its short one (two to six words:
  "tom drum", "choir aah", "hard sync lead"). Those reached a median rank of 74; the sentence from
  the notes and the longer rewording both reached 38.5. The starting points were as good for
  the short ones (median 58), so the difference is in the edits.
- **Held out.** 50 of 54 expectations met: 93% (89% and 96% by seed). "Longer release" after a
  short pluck failed with both seeds: the pluck had died away before the key was let go, so a
  longer release changed nothing anyone could hear. Someone asking that of a pluck wants it to
  ring longer, and ASK should know so (step 2, musical units). The other two misses came with one
  seed only: "airy pad with lots of high end shimmer" came out at 1,342 Hz against 1,500, and
  "long 808 style sub" came out with no tail.
- **Names.** ASK names its answer after a real instrument whenever the request does: "Grand
  Piano", "Intimate Cello", "Big Horn Swell", "Trap 808 Kick", and "Soft Flute", filed under
  Brass with one seed and Vocal with the other. These are synth patches, which the preset style
  guide's "No promised instruments" rule says not to name that way. The reference text ASK reads
  should say the same (step 2).
- **Time.** A new sound took 43 s on average and a change 12 s; 75 of the 234 requests needed a
  repair. The slowest, "tom drum", took 203 s (2,614 tokens of reply). The run's estimate now
  uses 43 s and 12 s, which gives 2 h 40 min for this run, exactly what it took.
- **The seeds agree closely** (median rank 46 and 52; among the nearest five 12% and 15%). That
  is the spread between seeds on one sample of requests. The plan's "done when", a second run
  without changes landing inside the spread of the first, is still to do.

What this suggests for step 2, before anyone listens:

1. **The shortlist and the start matter most.** The start alone ranks 56, and the edits add
   about nothing on average, so better retrieval (step 2's first fix) has the most room. The
   round trip already separates the start from the edits, so each fix can be credited to one or
   the other.
2. **The edits need more to go on.** They help when the request is long and hurt when it is
   short, and they hurt for arps and sequences, whose sound depends on their pattern more than on
   one held note. Measuring more (step 2) and asking the model for less on a short request are
   both worth a run.
3. **Two small fixes in the reference text:** a pluck's "release" is how long it rings, and a
   synth patch is not named or filed as a real instrument.
4. **Bolder changes.** The user's listening (below) found most changes too small to hear.

### What the ears said

While the run was still going, the user listened to its 57 held-out sounds of seed 1, on a
labelled page another session made (`reports/ASK listening.html`, outside git; the verdicts are
in `reports/ASK listening notes 2026-12-30.md`): **26 good, 19 close but off, 12 wrong.**

- **The measured expectations are too easy.** Of the 20 sounds that met all of theirs, the user
  called only 12 good. "Less reverb" passed because the tail went from 5.9 s to 3.7 s, and the
  user heard no difference. "Gets brighter the longer you hold it" passed on a rise from 175 to
  230 Hz, and the user heard none. "Lots of distortion" passed because distortion was on, and the
  user said not enough. A miss did mean a poor sound: all 3 sounds that missed were off or wrong.
  So the 93% above overstates ASK; an expectation needs a size, not just a direction or a
  switch (done next, below).
- **The changes are too timid.** Reverb, release, vibrato, bend and distortion barely moved.
- **Real instruments fail.** Felt piano, grand piano, cello, flute, horns, organ and the 808 kick
  were all off or wrong, which agrees with the naming point above. The user wants Felt Piano
  removed from the bank, and piano sounds either built on samples or dropped.
- **What works:** pads, textures, arps, sequences and mood requests ("something that sounds
  expensive", "an ethereal sound for meditation").

### Sizes for the checks that compare (31 December 2026)

After that listening, a check that compares counts only when the change is big enough to hear:

| Check | Before | Now |
| --- | --- | --- |
| `opens`, `closes` (as a note is held) | 15% brighter or darker | an octave |
| `brighter`, `darker` (against the sound before) | 15% | a third of an octave |
| `longer`, `shorter` (the tail) | 15%, and 0.2 s | twice or half, and 0.3 s |
| `slower`, `faster` (time to speak) | 15%, and 20 ms | half as long again (two thirds as long), and 50 ms |

The numbers in the held-out file (`attack>250`, `tail>2` and the like) are unchanged, and so is
the file. The sizes were set against the listening: a pad that brightened from 175 to 230 Hz
and "less reverb" that cut the tail from 5.9 to 3.7 s now fail, while every one of the 12 good
sounds still passes, including "darker" (615 to 395 Hz) and "brighter" (1,116 to 1,624 Hz).
`ask-bench check` holds the scorer to those cases.

Rescored that way (`ask-bench rescore`, which plays the run's saved presets again, with no
model, into `build/ask-bench/2026-12-30-limit60-scorer2`), the run meets 87% of its
expectations (81% and 93% by seed) where it met 93%. Three results changed: the two above and
seed 2's "less reverb" (3.5 to 2.0 s). Rescoring with the old sizes first gave back the run's own
scores exactly, all 114.

Six sounds still pass that the user called off or wrong, and no size on these measurements
would catch them, because they are about tone: a techno bass "not punchy enough, lacks body", a
pluck "too thin and soft", a church bell "not big at all", a lead "not airy like a flute", horns
that "sound super fake", and "not enough distortion". That last one is ASK's choice, not the
check's: the distortion was on, hard clip at 85% drive, and it raised the 4 to 8 kHz band by
21 dB, yet still sounded like too little on that bass.

Runs scored apart are not compared as if alike: `run.json` now says which version of the scorer
a run used (2; a run without it is 1), and `report` warns when two runs differ. The overnight
chain's 35B run and this run were both scored by version 1, so they compare fairly with each
other. Rescore both before setting either beside a run made from now on.

Not yet done: a full run, and a second run that lands inside the spread of the first. The
bench's own blind page for this run (`build/ask-bench/2026-12-30-limit60-listen`) is not needed
now that the user has listened.

## Step 2, the smallest fixes (31 December 2026)

What changed, on branch `claude/ask-small-fixes` (CHANGELOG, "ASK makes changes you can hear"):
route depths in octaves, semitones and cents where the destination is a pitch, a frequency or a
rate; a section of the reference on changes big enough to hear, with sizes; a pluck's "longer
release" lengthening its decay; a change too small to hear, or a tail that barely moved, sent back
once; and no name, category or notes that promise a real instrument unless a factory sample of it
plays, with the bank's list of refused words (808, Juno, Rhodes).

Measured with the bench against `main` as it was (393f949), on the same 511-sound bank, the same
60-line sample of each list (`--limit 60`), seeds 1 and 2, and one llama-server for both runs
(Qwen3.6-27B Q4_K_M, the options START gives it). The runs took 2 h 31 min and 2 h 47 min.
Runs and report in `reports/ask-bench-runs/2026-12-31-*`.

| | main | small fixes | |
| --- | --- | --- | --- |
| Round trip: the sound itself among the nearest 5 | 7% | 11% | within the spread |
| Round trip: median rank | 87 | 77 | within the spread |
| Round trip: filed in the sound's own category | 79% | 68% | worse; see below |
| Held out: expectations met | 24 of 27, both seeds | 23 of 27, both seeds | one fewer |
| Seconds per new sound | 44 | 40 | better |
| Seconds per change | 13 | 11 | better |
| Requests that failed | 1 of 234 | 1 of 234 | |
| Replies named after an instrument | 44 | 15 | |
| Replies filed as Keys, Strings or Brass | 30 | 14 | |
| Repairs | 88 | 105 | |

- **The category drop is the old bank, not ASK.** Of the round trip's first requests, 18 ask
  for one of three sounds that bank files as Brass or Keys although they are wavetable patches
  that play no sample: Soft Horns, Poly Brass and Chapel Pipes. The new rule refuses those
  categories for such a sound, so the answers went to Pad, Lead or Pluck, and the bench counts a
  miss: 3 of 18 filed as the bank does, where `main` filed 15. Without those three, both runs
  file 78% (80 of 102, 79 of 101). Since then `main` has refiled the bank the same way (only
  Brass Section, Analog Strings, which plays the Analog Strings sample, and the two music boxes
  are left in those categories), so a run on today's bank should not show this.
- **Held out: one expectation fewer** in each seed, out of 27. Too few to call a change either
  way. Which one it is has not been looked at, so the list stays held out.
- **The names rule works as written.** The 15 replies still named after an instrument all play
  a sample of it, on an oscillator that is on: the Organ Hall, Brass Ensemble, Felt Piano and
  Analog Strings samples. Three of them, "Grand Hall Piano" (twice) and "Velvet Keys", pass on
  the Felt Piano sample, which the user said does not sound like a felt piano. Asked, the user
  decided it should not count ("Yes, stop it"): since then the Felt Piano sample makes no name,
  notes or category true, and the reference tells the model that no sample is a piano.
- **Units.** The saved sounds show the model writing round musical depths: cutoff routes of
  1.5, 2 and 3 octaves, and pitch routes of 12 semitones.
- **What is not measured.** Bolder changes show up only in the held-out list's 13 change
  requests, which the 60-line sample covers in part. Nothing measures a bass's weight or body,
  which the listening found thin.
- **The bench's own fault, found on the way and fixed.** `ask-bench run` without `--server` gave
  every run a record folder of its own and a random port, so it never found the model's server
  ("No model server answers at 127.0.0.1:61105"). These two runs named their server with
  `--server`.

Next, if wanted: run the bench again on today's `main` with this branch merged, since the bank
changed underneath both runs, and listen to the change requests.

## Search: synonyms and embeddings

The plan is `reports/ASK synonyms and embeddings plan.md` (outside git). In order, it adds a
retrieval-only bench, a reviewed synonym table scored at half weight, and a small local embedding
model fused with the word ranking. ASK keeps working by words without the embedding model. Built
so far: Part 0 (the bench and its baseline) and Part 1 (the synonym table in the shortlist). The
full bench pair for Part 1 is still to run, and nothing of Part 2 is built.

### The retrieval bench (Part 0, 31 December 2026)

`CnoidalTool ask-bench retrieval <out folder>` scores the shortlist alone, with no model. It
measures the bank the way `ask-bench run` does and uses the same `bank.rank`. So a *start rank* here
means what `startRank` means in a run: where the request's own sound comes when the whole bank is
ranked by nearness to a listed sound (1 is nearest). A listed sound counts itself as nearer, so 2 is
the best any other sound can give.

- **Round trips:** `round-trip.txt` by default, `--all` for the first sentence of every sound's
  notes, and `--limit 60` for the subset the full bench runs. Each request is taken twice: first
  with its own sound left out, then with its near-duplicates left out as well. The bench reports:
  - the start rank of the first listed sound;
  - the best start rank within the first 5, 10, 15 and 30 (the most a perfect pick from that much
    of the list could reach);
  - how often the first 5 include the target's category;
  - how often the words *fell to filler* (fewer than 5 sounds scored above 0).

  For comparison, it also gives the best that any sound it could list would give, and sounds
  picked at random from a fixed seed.
- **Near-duplicates.** A sound's near-duplicates are:
  - sounds whose names share a stem: the same first word in the same category, as Choir Aah and
    Choir Ooh, or one name the start of the other, as Zap and Zap Bass (46 pairs);
  - sounds that `CnoidalTool similar` hears as alike within 2.5 dB (`--alike-db`).

  The 2.5 dB band catches no pair today. `presets-similar` fails the bank on any pair under
  2.5 dB, and the closest pair is 2.84 dB apart. Wider bands would catch 3 pairs under 3 dB, 26
  under 4 dB and 65 under 5 dB.
- **Request files** (`--requests`, which can be given more than once). For the requests that start
  a new sound, the bench reports:
  - how many fell to filler;
  - the first 5 sounds offered for each (`first5.txt`);
  - where a line has expectations, how many of those 5 already meet all of them as they are.
    `scoreExpectations` judges each factory sound, played the way ASK plays one.
- **What each run writes:**
  - `run.json`: the bank hash, the shortlist length and the search used (today "words", with no
    synonyms file, no embedding model and recipe 0);
  - `results.jsonl`: every request, with every listed sound, its score and its start rank;
  - `report.txt`;
  - `first5.txt`, for request files.
- **`CnoidalTool shortlist "<request>" --why`** prints each listed sound's score and where each
  word was found, for example "sub: name +4, category +3, tags +2, notes +1". Synonyms and
  embedding ranks join it when they are built.
- **`ask-bench check`** runs the retrieval twice on a made-up catalog of ten sounds. It holds the
  bench to giving the same figures both times, to never listing a request's own sound, to leaving
  out its near-duplicates in the second pass, and to counting a request whose words no sound uses
  as filler.
- **Options still to come.** `--embed <port>` and `--recipe <n>`, which are in the plan's list of
  options, arrive with Part 2. `--no-synonyms` came with Part 1.

**Time.** On this Mac, with a 27B bench running beside it, round trips take about 3 minutes. Most
of that is measuring the bank's 510 sounds. The two tune files take about 8 minutes, because each
offered sound is played so its expectations can be scored.

### Baseline: words only (`main` bef0f42, bank d08cb5151885)

**Round trips.** `round-trip.txt` has 186 requests for 62 sounds. ASK can start from 476 of the
bank's 510 sounds (the other 34 use the step sequencers).

| | Its sound left out | Near-duplicates left out too |
| --- | --- | --- |
| Start rank of the first listed sound | median 86.5, 5% at 5 or better | 86.5, 5% |
| Best start rank within the first 5 | 29.5, 15% | 30, 16% |
| Best within the first 10 | 12, 25% | 13, 25% |
| Best within the first 15 | 9, 33% | 9, 34% |
| Best within the first 30 | 6, 48% | 6, 48% |
| First 5 include its category | 69% (48% of the 5 sounds) | 68% (47%) |
| Fell to filler | 3% | 3% |
| *For comparison:* best of every sound it could list | 3, 89% | 3, 89% |
| *Chance:* one sound at random | 246, 1% | 246, 1% |
| *Chance:* best of 5 at random | 77, 4% | 76, 4% |
| *Chance:* best of 30 at random | 16, 19% | 16, 20% |

**Other samples** (its sound left out; the near-duplicate pass differs by at most one rank):

| | First listed | Best of 5 | Best of 15 | Best of 30 |
| --- | --- | --- | --- | --- |
| `--limit 60` (60 requests) | 83, 0% | 29, 10% | 12.5, 23% | 6, 40% |
| `--all` (471 requests) | 74, 8% | 19, 26% | 7, 44% | 4, 58% |

**Tune files:**
- `round2-tune-a.txt`: 32 requests start a new sound. 2 fell to filler ("coin pickup sound for a
  game", "something that sounds like 2am"). For the 27 with expectations, 77% of the first 5
  sounds already meet all of them as they are.
- `round2-tune-b.txt`: 33 requests start a new sound. 1 fell to filler ("a sound for a car
  commercial, sleek"). The figure is 84%.

The same runs on `8657d29`'s bank, before 13 sounds changed in `claude/fx-presets`, come within
half a rank of these. All the runs are in `reports/ask-bench-runs/2026-12-31-retrieval-words*`
(outside git).

What the baseline says:

1. **The list holds good starts, but its order does not put them first.**
   - The best of the 30 has a median start rank of 6 (48% at 5 or better). That is near the best
     of the whole catalog (3, 89%).
   - The first listed sound has a median of 86.5, worse than the best of 5 sounds picked at random
     (77).
   - On the full bench (`--limit 60`, on an earlier bank), the sound the model picked had a median
     start rank of 56. It was among the five nearest 14% of the time. Here, on the same 60
     requests, the first listed sound comes at 83 (0%) and the best of the first 5 at 29 (10%). So
     the model picks better than the order alone would, but far from the best the list holds.
2. **Ties decide the order.** Word scores are small whole numbers, so many sounds share one. First
   place is a tie in 58 of the 186 requests, and fifth place ties with sixth in 136. Ties go to
   bank order, which is alphabetical within a category. For example, "dusty lofi chords with
   vinyl crackle" gets five Chords sounds that all score 11, so the first five are simply the
   first five Chords names alphabetically. A synonym hit at half weight, or a rank by meaning,
   would break ties like these.
3. **The words rarely find nothing.** Only 6 of the 186 round-trip requests fell to filler:
   - Pulsing Mallet's "A vibraphone with its motor running." and "jazzy vibes with that wobbling
     motor sound";
   - "crash cymbal";
   - "flying saucer sound effect";
   - "bubbly underwater effect";
   - "chanting monks".

   So did 3 of the 65 tune requests. Every sound's notes now read like a request, so some word
   nearly always matches. The synonym table's main job is therefore to order what the words find,
   more than to rescue requests that find nothing.
4. **Short requests do worse.** Each sound's second request is the short one (two to six words).
   Its best of the first 5 has a median of 37, against 27.5 for the sentence from the notes and
   24.5 for the longer rewording. The best of the 30 is about the same for all three (5 to 6).
5. **Leaving out near-duplicates changes almost nothing.** No figure moves by more than a rank or
   a point. Only 11 of the 62 round-trip sounds have a sibling by name, and none has one by ear
   within 2.5 dB.
6. **A shorter list costs something today.** Within the first 15, the best start rank has a median
   of 9 (33% at 5 or better), against 6 (48%) within 30. The plan's rule for offering 15 sounds is
   that fusion's first 15 must do at least as well as words' first 30. That is a high bar.

### Part 1: the synonym table (31 December 2026)

**What it is.** `Assets/Assist/synonyms.txt` is a plain table that the plug-in and the tool read
alike. It has 229 lines covering 523 things people type, each mapped to words the bank already
uses. Claude wrote it by hand, strongest in hip-hop and R&B, and the user read it before anything
was tuned on it.

On 2 January 2027 the repaired first sentences dropped 49 of the words on its right side from
the bank's vocabulary: mood and genre words such as dusty, retro, soul and moody. 18 of them were
then in no sound at all. They came out of the table, and three lines were left with nothing and
went too ("bounce", "festival, big room", "dustier").

Later that day the repair met the 20 new packs, whose sentences were written before it, and the
lines that had lost a word were pointed at what the bank now says for the same thing. 54 of the
77 changed; the three lines came back. Each was given one of these, and a word only when it
still means what its line means:
- a dropped word that is back in the bank: bed, bouncy, breathy, chop, cold, crisp, heavy, hook,
  huge, intro, night, sparkle, transition, uk and water in at least 3 sounds' first sentences,
  and disco and garage as tags too. Dusty, laser, distant and rave are back in only 3 each, so
  each line that has them also has a word with more uses.
- the word the repaired sentences use for the sounds the old word reached: worn for dusty,
  breath for breathy, detuned and wide for supersaw, tremolo and chorused for the neo-soul
  sounds, riser for build, eerie for thriller and tension.
- a tag no line used: afro for Afrobeats; latin, which the packs added, for dancehall and
  reggaeton, now a line of their own; disco for the 70s.

The other 23 lines already had words that carry their meaning, such as synthwave for retro
and dark for moody, and were left as they are. Space was not put back: the rest of most notes
names M4 space, so it would reach several hundred sounds. The table now has 230 lines covering
523 things people type. The figures below were measured before all of this.

**The code:**
- `Source/Assist/Synonyms.*` reads the table and finds what a request reaches through it.
  `matchWords` moved there.
- `CnoidalTool vocab` lists the bank's words with how many sounds use each.
  `vocab --check <file>` fails on any right-side word that is not one of them.
- `ask-bench retrieval --no-synonyms` scores the shortlist without the table. `run.json` records
  the table's hash in both `retrieval` and `run`.

**How the shortlist scores now:**
- A word of the request counts 8 in a sound's name, 6 in its category, 4 in its tags, 2 in its
  notes and 2 in its pack: the old weights, doubled.
- A word reached through the table counts half that, once per request word or phrase, in the best
  field any of its synonyms reaches.
- A request word that is found as typed in a sound gets nothing more through its synonyms there.
- Phrases are found first, and the words a phrase covers are not looked up again one by one.

**Two departures from the plan**, both needed for the plan's own tests:
- **Category lines count in full.** A line whose right side names only categories ("piano = keys",
  "kick, snare, hat = drums") counts as much as the category's own name, and in the category
  alone. These lines replace the old built-in map (`categoryFor`). At half weight, a sound named
  "Soft …" (+4 in the name through "soft") outranked the whole Keys category (+3), and "piano
  counts as the Keys category" failed.
- **A word the request turns around is not matched as typed either.** This covers a word after
  "no", "not", "without" or "less", allowing up to three of "too", "so", "very", "much", "any",
  "more", "of" and "the" in between. Before, "no" and "not" were simply dropped, so "no reverb"
  matched "reverb" and favoured reverb-heavy sounds.

**Tests** (in `assist-check`, ctest `assist`):
- The built-in table reads with no problems, and every right-side word is the bank's own.
- On a made-up bank and table:
  - a sound only a synonym reaches comes first;
  - a word typed beats the same word through a synonym;
  - a word found as typed gets nothing more through its synonyms;
  - five synonyms of one word count once;
  - "no reverb" does not lift a reverb-tail sound;
  - "not too bright" does not ask for bright;
  - a phrase matches only as a phrase;
  - a category line counts as the category typed;
  - with no table, nothing counts through one.
- The old shortlist tests pass unchanged.

**Retrieval, before and after,** on `main` 34ffd8d's bank (45bff609c710). "Before" is a binary of
the same tree built just before the table was wired in, so it scores as `main` does. Each cell is
the median start rank, then the share at 5 or better.

| `round-trip.txt`, 186 requests | Before | With synonyms |
| --- | --- | --- |
| First listed sound | 87.5, 6% | 81.5, 7% |
| Best within the first 5 | 30.5, 16% | 29.5, 17% |
| Best within the first 15 | 9, 34% | 9, 35% |
| Best within the first 30 | 6, 49% | 5, 51% |
| First 5 include its category | 69% | 74% |
| Fell to filler | 3% | 0% |

- **On the 60 requests the full bench uses** (`--limit 60`), the figures are flat: the first
  listed sound comes at 84 before and 86 after, and the best within 30 at 6 both times.
- **On `--all`** (471 requests, each sound's own description), they barely move: the first listed
  sound goes from 73 to 68, and everything else is within a rank.
- **Request by request**, most round-trip requests are unchanged: their words are mostly the bank's
  own, so the table rarely applies. Where something changed, the best of the first 5 got better for
  16 requests and worse for 7, and the best of the 30 better for 19 and worse for 9 (a sign test
  gives p = 0.09 for each). That is a lean in the right direction, not yet a result.
- **The tune files**, in musicians' words, are where the table works:
  - None of the 65 new-sound requests falls to filler now; 3 did before.
  - For 34 of them the first five changed, and for 12 the first sound did. Examples:
    - "talkbox style lead" now starts with Voice Chop Lead and Talk Lead;
    - "punchy 808 that hits hard on small speakers" gets booms in place of Trailer Hit;
    - "something that sounds like 2am" and "a sound for a car commercial, sleek" find night and
      clean sounds instead of filler.
  - A few exact-name matches slip a place. Underwater drops from first to third for "underwater
    texture", behind two Texture sounds the synonyms reach.
  - The share of the first five that already meet a request's expectations stays flat (77% to 76%,
    and 83% to 82%).
- **These figures are in-sample** (noted 1 January 2027, after the seventh audit's QA4). The table
  was written from these very requests: its own header names the round-trip and round2-tune
  requests among its sources. So the tune-file results above, and to a lesser degree the
  round-trip ones, show that the table covers the words it was written for. They cannot show what
  it does for requests it has not seen. `Tests/ask-bench/unseen.txt` (108 requests for 54 sounds
  not in round-trip.txt, written from the sounds' notes by a writer that had not seen the table)
  measures that: best start rank within the first 10, median 12.5 and 30 % at 5 or better with
  the table, 16 and 24 % without; within the first 30, 51 % against 48 %. Request by request the
  table does better for 18 and worse for 10 in the first 10: a small gain, within chance at 108
  requests, and no harm. Judge the next change to the table on that file, and keep whoever edits
  the table from reading it.

**The full bench, before and after** (1 January 2027, `--seeds 1,2 --limit 60`, run one after the
other on one server). Both runs finished with no failed requests. They are in
`reports/ask-bench-runs/2026-12-31-search-full-words` and `-synonyms`, and the report is
`2026-12-31-search-full-report.txt`.

| | Words only | With synonyms | Report says |
| --- | --- | --- | --- |
| Round trip: the sound itself is nearest | 2% | 2% | within the spread |
| Round trip: among the nearest 5 | 8% | 8% | within the spread |
| Round trip: median rank | 70 (seeds 52 to 88) | 62 (seeds 52 to 73) | within the spread |
| Round trip: filed in its own category | 70% | 70% | within the spread |
| Start alone: among the nearest 5 | 2% | 2% | within the spread |
| Start alone: median rank | 94 | 100 | beyond the spread, worse |
| Held out: expectations met | 81% (78% to 85%) | 81% (78% to 85%) | within the spread |
| Seconds per new sound | 37 s | 38 s | within the spread |

- **The start pick does not depend on the seed.** Both runs chose the same start on both seeds for
  all 60 round-trip and all 57 held-out requests. So the seed spread of the start-alone figures is
  zero, and any change to a single pick shows as "beyond the spread". The rule in the plan cannot
  be met by any change that moves the start at all.
- **Request by request, the start moved for 9 of the 60 round-trip requests.** It got nearer for 4
  and further for 5 (sign test p = 1). The median moved from 94 to 100 because two of the changes
  sit near the middle:
  - Chapel Air: Warm Distance (10) became Init (197);
  - Sync Sweep: Hardstyle Lead (15) became Soft Sync Lead (185).
  Others went the other way, for example Braam Wall: Trailer Hit (355) became Rising Choir (119).
- **Held out is unchanged.** The expectations met are 23 of 27 on seed 1 and 21 of 27 on seed 2
  in both runs, and not one held-out request changed its count. The start moved for 6 of the 57.
- **Init.** Both runs started from Init for 10 round-trip requests. On held out, words only started
  from Init 10 times and with synonyms 12 times.
- **Why so little moves:** these 60 requests are the ones where the shortlist itself hardly changed
  (the retrieval figures for `--limit 60` above are flat). The model picks the same start from a
  list that is mostly the same. The table's gains were on the tune files, in musicians' words,
  which the full bench does not run.

**Verdict.** By the letter of the plan's rule, synonyms fail: the start-alone median rank fell by
more than the (zero) seed spread. On the evidence, the full bench cannot tell them apart from words
only: four starts better, five worse, held out identical. Whether to keep them is for you to decide.
