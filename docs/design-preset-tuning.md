# Design note: presets that carry a tuning

Written 2026-12-31 for decision 2 of `docs/presets-500-plan.md` ("presets carry a tuning"), and
built the same day at the owner's "build the tuning design", as described below. The open choice
went as recommended: a preset's tuning loads without asking, and the lock is how to keep yours.

## Before this change

Tuning is session state. `CnoidalProcessor` keeps a Scala scale and keyboard map
(`tuningFiles`, `Source/Plugin/PluginProcessor.cpp`). The project saves them under `session`,
and loading a preset leaves them alone. The TUNING button on the keyboard strip offers 12 equal
steps, seven built-in scales (just 5-limit, Pythagorean, meantone, 19, 24 and 31 equal steps,
Bohlen-Pierce) and Scala files.

So a preset cannot ask for a tuning. Pack 16 (Between the Keys) has 5 sounds marked (T) that
need one, and pack 15 (Drone & Ornament) has 6 that would gain real scales from one.

## What changes

1. **A preset may hold a tuning.** A new optional key `tuning` in the preset file has the same
   fields the session uses: `scale`, `scaleName`, `map`, `mapName`. A sound without the key is
   written exactly as it is today. An older Cnoidal plays the sound in 12 equal steps and, as
   it does for any key it doesn't know (`Patch::unknownParts`), says the file holds a part it
   cannot use. No format bump is needed: the sound is playable there, only not in its tuning.
2. **Loading a preset applies its tuning**, through the same `useTuning` call the menu uses.
   A preset with no `tuning` key puts the keyboard back to 12 equal steps. Otherwise the next
   sound would keep the last one's 19-step scale, which is what people would hear as a bug.
3. **"Keep my tuning" lock.** A new item at the top of the TUNING menu, and a settings flag
   stored with the app's other settings, not with the project. When it is on, loading a preset
   never changes the tuning: the player's own scale wins. The button shows a small lock while
   it is on. The default is **off**, so a tuned preset sounds as designed on first load.
4. **Saving.** Saving a user preset stores the tuning that is set when it isn't 12 equal steps.
   The save dialog says "with its tuning (19 equal steps)" so this isn't a surprise.
5. **A/B and undo.** A and B each keep their own tuning, as each keeps its sound. Loading a
   preset is one undo step today, and its tuning change joins that same step. Choosing a scale
   from the menu stays outside undo, as it is today.
6. **Factory bank.** `PresetBuilder.h` gains `.tuning (builtInScaleName)` and
   `.tuningScl (text, name)`. The `microtonal` tag is checked in code: a sound tagged with it
   carries a tuning, or tunes its oscillators off the 12 steps. `CnoidalTool bank` fails a
   tuning that does not parse.
7. **ASK** keeps the tuning that is set. Its sounds carry none, unless a later change asks
   for that.

## The one open choice: how loud the change is

When a tuned preset loads while you have your own scale set (and the lock is off), the plan is
to load the preset's tuning and show a one-line message: "Tuning: 19 equal steps (from the
preset). Lock your tuning in the TUNING menu." The alternative is to ask first. Asking
interrupts browsing, so the recommendation is the message.

## Tests

- A tuned preset round-trips: save, load, and the same tuning comes back.
- Loading an untuned preset after a tuned one restores 12 equal steps.
- With the lock on, loading changes nothing.
- An older file without the key loads unchanged.
- The engine's existing check (ENG3, on `claude/engine-low-fixes`) already ends held notes on
  keys a new tuning leaves out, so a tuning that changes on load cannot leave a note hanging.
- The factory bank's tuned sounds pass `check`, `similar` and `novelty`. The novelty gate
  cannot hear a tuning on one note, so a tuned sound's brief may claim the `novelty` allowance
  in `Tests/reference/new-sound-allowances.txt`.

## Where it is

`SoundTuning` and `Patch::tuning` in `Source/Plugin/Patch.h`; `TuningOnLoad`, `setSoundTuning`
and `syncTuning` in the processor, and the one-line message, a load notice from `applySound`
that the window shows at its foot (built after the 2027-01-01 afternoon audit, QP3: it comes
whenever a preset or Init changes a tuning other than twelve equal steps, one with no tuning of
its own included); the menu item and padlock in `KeyboardStrip`
(`Source/UI/SynthPanels.cpp`); the save dialog's note in `Source/UI/Header.cpp`; `keepTuning` in
`Source/Plugin/Settings.h`; `.tuning` and `.tuningScl` in `Tools/PresetBuilder.h`. The checks are
in `CnoidalTool edits` (the "tuning:" lines), `ui` (tuning-button, tuning-from-preset) and `bank`
(the factory rules).
One thing differs from the plan above: choosing a tuning in the menu marks the sound as changed,
since saving it now keeps the tuning.
