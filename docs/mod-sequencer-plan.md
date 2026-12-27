# Plan: step sequencer modulators (S1, S2)

Status: built 2026-12-27 on `claude/tide-ui-ai` (uncommitted), as planned with these changes:
DIRECTION is labelled ORDER (DIRECTION did not fit its column); Shift in the step editor snaps to
the grid, as it does in the LFO editor; notes that start in the same control tick share a seed and
a Per Note step, so a chord moves as one; factory presets that use a sequencer are left out of
ASK's starting points; six new presets in Sequence (158 in all). What is below is the plan as it
was written.

## What it is

Two step sequencers that work like modulation sources, with the codes **S1** and **S2**. Each
plays up to 32 steps of values and can be dragged onto any fader, the same way the LFOs are.
They cover what a drawn "stairs" LFO cannot do: a step count that does not fit the grid,
per-step chance, slides on chosen steps, swing, playback direction, and moving one step per note
played. Pigments has this kind of modulator, and Omnisphere's trance gate is a smaller version
of it.

## Main decision: separate sources, not a fifth LFO type

The cheaper route would be a new LFO TYPE, "Steps". It would reuse LFO 1-4's parameters, panel
and sources, but a patch that uses a sequencer would then have one LFO fewer. Every synth this is
compared with keeps the two apart. **I recommend separate sources**: two new modulation sources,
a new parameter block and two more tabs in the LFO panel (L1 L2 L3 L4 | S1 S2). Nearly all of
the engine code is the same either way, so the extra cost is mainly the new source codes.

## Controls

The parameters can be automated and modulated, like any other fader. The row has eight controls,
the same as the LFO row, so the panel layout does not change.

| Control | Values | Notes |
| --- | --- | --- |
| STEPS | 1 to 32 | Length of the pattern |
| SYNC | on / off | As for LFOs |
| RATE | 0.01 to 50 Hz, or a note length (8 bars to 1/64, D/T) | One step's length. RATE when SYNC is off, the division when it is on |
| MODE | Free / Trigger / One Shot / Per Note | The first three work as they do for LFOs. **Per Note** moves one step each time a note starts, shared by all voices (good for chords that change colour) |
| DIRECTION | Forward / Backward / Ping Pong / Random | Random is reproducible: the same seed gives the same render (see the engine section) |
| GLIDE | 0 to 100 % of a step | Time to slide into a step that has its slide flag on |
| SWING | 0 to 75 % | Lengthens even steps and shortens odd ones |
| START | step 1 to 32 | Where Trigger and One Shot begin. It sets the offset in Free mode too |

Data kept for each step. This is pattern data, like an LFO shape, not a host parameter:

- **value**, -1 to +1. The output is bipolar like an LFO's, so `modSourceIsBipolar` covers it.
- **chance**, 0 to 100 %. A step that does not fire keeps the value of the step before it.
- **slide**, on / off.

## Engine (`Source/Engine`)

1. **`Modulation.h`:**
   - Add `SeqPattern`, plain data that a Mailbox can copy between threads, the way `LfoShape`
     is: `kMaxSeqSteps = 32` values, chances and slide flags.
   - Add `SeqState`: current step, phase within the step, output value, the glide start, and an
     `Rng`.
   - `advance (pattern, params, dt)` returns the output value.
2. **Sources:**
   - Add `ModSrc::Seq1, Seq2` at the end, after `Slide`. Presets store sources by string id
     (`seq1`, `seq2`), so the enum's numbers never reach a file.
   - Fill in `modSourceName`, `modSourceId` and `modSourceIsBipolar`.
3. **Parameters:**
   - Add `SeqP { Steps, Sync, Rate, Div, Mode, Dir, Glide, Swing, Start, Count }` and
     `pid::SeqBase` after `LfoBase` (the block goes at the end, so no id moves). Add the
     `seqParam()` helper.
   - Add `kNumSeqs = 2` in `Common.h`.
   - Add the choice enums `SeqMode` and `SeqDir`.
   - Each host sees parameters by their string id (JUCE `ParameterID`, version 1), so
     automation that already exists stays bound.
4. **Engine:**
   - Add `SeqPatterns` alongside `LfoShapes`, either in the same mailbox or one of its own
     (`setSeqPatterns`).
   - Run free-running sequencers in `Engine.cpp` next to the free LFOs. When the host's
     transport runs, a synced sequencer takes its step from the song position:
     `step = floor(ppq / beatsPerStep)`, with swing and direction applied. Random direction and
     chance are drawn from a hash of (step number, seed), not from a running Rng. That way a
     sequencer locked to song position lands on the same step and the same chance outcome
     whatever the block size or the point playback starts from (the engine already tests
     block-size independence).
   - Keep the counter for Per Note mode in the engine and move it on in `noteOn`.
   - Fill the display atomics `seqStep[kNumSeqs]` and `seqValue[kNumSeqs]` for the playhead.
5. **Voice:**
   - `Voice.cpp`: trigger and advance the sequencers in `control()` next to the LFOs, and write
     `ModSrc::Seq1 + s`.
   - `Engine.cpp`: when no voice is playing, the fallback that fills `globalSrc` must set the
     sequencer sources too.
6. **Cost:** a few operations per voice per control tick. Nothing measurable next to the
   oscillators.

## Presets and state (`Source/Plugin`)

- `Patch` gets `seqs` (SeqPatterns). The preset format gets a `"seq"` list (values, chances and
  slides per sequencer). A preset without one loads the default pattern, so `kFormatVersion`
  stays 1 and all 152 factory presets load unchanged.
- `Patch.cpp`'s equality and merge helpers (the `same` / copy-if-changed functions used by undo
  and preset browsing) must cover `seqs`. Otherwise undo will miss edits to a pattern.
- The default pattern is 16 steps rising from -1 to +1, all chances 100 %, no slides. It does
  nothing until it is routed somewhere.

## Interface (`Source/UI`)

- **`LfoPanel`:** two more `ModChip` tabs, S1 and S2, after a small gap. When one is selected,
  the 84 px editor area shows a new **`StepEditor`** (in `Displays.cpp`) in place of the LFO
  shape editor, and the eight faders above are shown.
- **`StepEditor`:**
  - Bars drawn as hairlines in ink from a centre line. The playing step is in orange, which
    follows the Tide chart's rule that orange is for what moves.
  - Drag across bars to draw. Shift gives fine steps. Double-click sets a bar to 0.
  - A VALUE / CHANCE switch at the top right makes the same bars set chance.
  - Click the small mark under a bar to turn its slide on or off.
  - Steps past STEPS are greyed out.
  - **PATTERNS** menu, in the place of the LFO's SHAPES: ramp up, ramp down, triangle, random,
    random (smooth), alternate, octave-style steps (0, ±1/2, ±1), clear, and "randomise
    values".
  - Every drag and menu choice is one undo step.
- **`Theme.cpp`:** codes `"S1" "S2"` and short names `"SEQ 1" "SEQ 2"`. The code bar, the
  ROUTING page's route map and MIDI learn should pick them up because they loop over
  `ModSrc::Count`. Check each one.
- **`SynthPanels.cpp:1105`:** clicking a source on the ROUTING page selects its tab. Add the S1
  and S2 case.

## ASK (text to sound)

- **Phase 1:** the model must not see the sequencer.
  - Leave the `seq*` parameters out of the form generated for the model.
  - Have `SoundSpec` reject routes from `seq1` and `seq2`.
  - Check that a sound loaded with a sequencer route still describes itself without errors.
- **Phase 2, later:** teach it.
  - Name the patterns (as `lfoShapeNames()` does for shapes).
  - Add the `Change::Kind::SeqPattern` change kind.
  - Add reference lines on how "gated", "stepping" and "trance pad" come out.
  - Add expectations to `Tests/ai-expectations.txt`.

## Tests

`Tests/EngineTests.cpp`:
- The output is exactly the step value inside a step, and glide reaches the target by the end
  of GLIDE.
- Synced Free mode follows `ppq`: two renders that start at different song positions agree once
  they overlap.
- Block-size independence with chance and Random direction switched on (this already runs over
  random patches; add sequencer routes to its patch generator).
- One Shot holds the last step. Per Note moves exactly one step per note-on.
- Preset round trip with patterns. An old preset with no `"seq"` gets the default pattern.
- Undo and redo of a pattern edit.
- Parameter table count and string ids are unique.

`CnoidalTool ui`:
- Draw in the step editor with the scripted mouse and switch tabs, with nothing on screen.

Then `scripts/validate.sh`: pluginval and auval, because the parameter count changes.

## Documentation and content

- `docs/MANUAL.md`: a "Step sequencers" section after LFOs, then rebuild
  `Assets/Manual/Cnoidal Manual.html` with `scripts/make-manual.py`.
- `CHANGELOG.md` "Unreleased" entry. Update the README's feature list (19 sources becomes 21).
- 6 to 10 new factory presets that show it off: a trance gate pad, a stepped acid filter, a
  per-note colour chord, a random-chance pluck and a rhythmic FX send. Build them with
  `Tools/PresetBuilder.h`, then re-level them with the bank checks.

## Order of work

1. Engine and parameters, plus engine tests. Testable without the interface.
2. Patch, preset format and undo, plus their tests.
3. LFO panel tabs and `StepEditor`, plus the `CnoidalTool ui` test.
4. Fence it off from ASK.
5. Manual, changelog, presets, then `validate.sh`.

Steps 1 and 2 are about a day's work. The step editor takes the most care to look right in the
Tide style.

## Questions for you

1. Separate S1/S2 sources (recommended) or an LFO type?
2. Is 2 sequencers with 32 steps enough? Pigments-style 64 steps would double the pattern data
   but changes nothing else.
3. Should Per Note mode and per-step chance be in the first version, or added later?
