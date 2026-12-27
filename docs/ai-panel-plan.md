# Plan: the ASK page, text to sound inside the synth window

Status: approved and built on 2026-12-26; not committed. The plan below is as it was approved.
What was built, where it differs and what was measured is in [Result](#result) at the end.
Branch: `claude/tide-ui-ai` (the Tide chart interface and the text-to-sound prototype, merged).

## Goal

Type a description in the Cnoidal window and the sound in the synth changes, so you can play it
on the keyboard at once, then keep typing ("brighter", "less reverb"). Today that only works in
Terminal and writes files; nobody has listened to a result yet. The page is also the easiest
way to finally judge the sounds by ear.

Decided on 2026-12-26: the chat is a **fourth page, ASK**, beside VOICE, EFFECTS and ROUTING,
and the synth gets a **START button** for the language model.

## What you will see

```
≋ cnoidal   VOICE  EFFECTS  ROUTING  ASK      ‹ Nº 021  Name ›  SAVE ↶ ↷ •••     MASTER
───────────────────────────────────────────────────────────────────────────────────────
01 LOG                              02 CHANGES             03 SOUND
> warm pad that opens slowly        FILTER 1 CUTOFF        Slow Harbour        PAD
  Began from Solina. Opened the       820 Hz → 2.4 kHz     ∿∿∿∿∿∿∿∿∿∿∿∿
  filter and slowed the attack.     ENV 1 ATTACK           notes ...
  9 changes · 48 s                    12 ms → 1.8 s        SPEAKS   620 ms
> brighter                          + E2 → FILTER 1 CUTOFF RINGS    3.1 s
  Writing the sound · 14 s  CANCEL  REVERB MIX             CENTRE   1.4 kHz
                                      18 % → 31 %
[ describe a sound ...           ]                         MODEL ● ready    STOP
NEW · CHANGE                 SEND   UNDO   SAVE AS ...     Qwen3.6-27B · 17 GB
───────────────────────────────────────────────────────────────────────────────────────
04 PLAY   keyboard, as on every page
```

- **01 Log**: the conversation. Each reply shows where it started from, the model's own
  sentence on what it did, how many settings changed and how long it took. While it works:
  the stage (choosing a starting point, writing, repairing), seconds so far, and CANCEL.
- **NEW · CHANGE**: NEW lets the model pick a factory sound to start from and replaces what is
  loaded. CHANGE works on the sound that is in the synth right now, including anything you
  moved by hand since. It switches to CHANGE after the first reply.
- **02 Changes**: what the last reply changed, with the same names and units as the faders.
  UNDO is the synth's own undo (one request is one step, named "Ask: brighter"), so the arrows
  in the top bar take it back too. SAVE AS opens the usual save dialog with the category AI.
- **03 Sound**: name, category, notes, the first oscillator's wave, and the measurements the
  prototype already takes. Below it the model: its state, START or STOP, and what it costs in
  memory.
- **Model states**: not installed (says how to install it), no model file (says where it is
  looked for), stopped, loading, reading the reference (once per start, about 40 s), ready,
  asleep (wakes on the next request), failed (with the reason).
- Both the light chart and the Night chart, since it is drawn with the existing palette.

## How it works

1. **The conversation belongs to the synth, not the window.** A request takes 20 to 50 s, so it
   runs on a background thread owned by the plug-in instance. Closing the window or changing
   page does not cancel it; the log is still there when you come back.
2. **Results are auditioned in the background on a second, private engine**, never on the one
   you are playing. That is how the prototype levels a sound and catches a silent one. The
   live synth is only touched once, at the end, when the finished sound is loaded as one
   undo step.
3. **The model stays a separate program.** START launches the `llama-server` already installed
   on this Mac with the model file already downloaded, bound to this computer only
   (`127.0.0.1:8090`). It is shared: a second Cnoidal window, the standalone app and
   `scripts/ai-chat.sh` all find the same one. It unloads the model after 15 idle minutes
   (`--sleep-idle-seconds`, which the installed version has) and STOP ends it. Nothing is
   loaded into Logic's own memory.
4. **Hosts.** Checked on this Mac: Logic Pro and MainStage do not sandbox plug-ins, so both the
   connection and START can work there. GarageBand is sandboxed; it allows the connection, but
   START may be refused. If so the page says to start the model from Terminal.

## What gets built

New files:

| File | What it does |
|---|---|
| `Source/Assist/Audition.h/.cpp` | The listening code, moved out of `Tools/CnoidalTool.cpp` (`audition`, `measureNote`, `hear`, `slowStart`), written against a small "player". Two players: the tool's existing one, and a new engine-only one that is safe on a background thread |
| `Source/Assist/ModelServer.h/.cpp` | Finds `llama-server` and the model file, starts and stops the server, reports its state. The same options and the same pid file as `scripts/ai-server.sh`, so script and synth agree |
| `Source/Assist/Session.h/.cpp` | One conversation: the background thread, the log, progress, cancel. Wraps the existing `SoundDesigner` |
| `Source/UI/AskPage.h/.cpp` | The page |

Changes to existing files:

- `Source/Plugin/PluginProcessor.h/.cpp`: owns the `Session` (created on first use, so an
  instance that never opens ASK pays nothing); a way to load a finished sound as a named undo
  step; `uiTab` allows 0 to 3. `resolveResources` and `pruneUserTables` become free functions
  in `Source/Plugin/Library` so the engine-only player can use them.
- `Source/UI/PluginEditor.cpp`, `Header.h/.cpp`: the fourth tab, the page, the Play row's
  number. `styleBox` and `PresetBrowser::drawShape` become shared helpers.
- `Source/Assist/ModelClient.*`: a way to cancel a reply mid-stream. `SoundSpec.*`: the list of
  changes also as data (setting, before, after), so the page can use the faders' own names.
  `SoundDesigner.*`: continue from the synth's current sound without forgetting the
  conversation.
- `cmake/Sources.cmake`, `CMakeLists.txt`: the Assist sources join the plug-in behind an option
  `CNOIDAL_ASSIST` (on by default on this branch). With it off there is no ASK tab and no
  Assist code in the plug-in, so a release can be built without it.
- `Tools/CnoidalTool.cpp`: uses the moved listening code; `snapshot --tab 3` with a scripted
  conversation; new checks (below).
- `docs/MANUAL.md` (then `scripts/make-manual.py`), `README.md`, `CHANGELOG.md`.

Reused as it is: `SoundDesigner`, `SoundSpec`, `SoundCheck`, `LocalServerClient`,
`ScriptedClient` (for tests), the chart widgets and text styles in `Source/UI/Theme.h` and
`Widgets.h`, the preset browser's list, `SaveDialog`, the toast, the processor's undo.

## Order of work

1. Move the listening code and add the engine-only player. Proof: `CnoidalTool survey` and the
   files from `CnoidalTool presets <scratch folder>` are identical before and after, and both
   players produce the same audio for a set of factory sounds.
2. `Session` with cancel, driven by prepared replies; the processor hooks.
3. `ModelServer`; check what the server reports while loading and asleep.
4. The ASK page and the fourth tab.
5. Tests, then pictures of the page in each state (light and Night chart) for you to look at.
6. One end-to-end run against the real model, then stop it.
7. Manual, README, changelog.

## Verification

- All 13 existing test groups still pass; no new compiler warnings.
- New in `assist-check` (no model needed): both players agree; the server command line matches
  the script's; cancel leaves the synth untouched.
- New in the `ui` test (no model, nothing on screen): with prepared replies, typing a request
  and pressing Return changes the synth's sound, the log and the change list fill in, one undo
  restores the sound exactly, CHANGE starts from a hand-moved fader, and with no server the
  page shows "stopped" rather than hanging.
- Pictures rendered offscreen at 1x and 2x, light and Night chart: empty, working, a reply,
  an error, each model state.
- End to end with the real model, without a window: START from the code path the button uses,
  one new sound and one follow-up, the sleep and wake, STOP. I report the timings.
- **Yours to do**: open the standalone app (or Logic) and try it, and listen. I cannot hear,
  and I will not open the app or touch the installed Audio Unit unless you say so.

## What approving this plan allows

- New and changed code as listed, on `claude/tide-ui-ai`, in this folder. No commit or push
  until you ask.
- Building all targets under `nice`, and running the tests. Nothing appears on screen.
- Starting the language model for step 6 (17 to 20 GB for a few minutes) and stopping it after.
- No downloads. No change to the Audio Unit installed in `~/Library`. No audio through the
  speakers. `main`, `claude/tide-ui` and `claude/ai-prototype` stay as they are.

## Risks and unknowns

- **Waiting.** A new sound takes about 50 s and a follow-up 20 to 35 s on this Mac. The page
  shows progress and can cancel, but it does not make the model faster.
- **The model next to a project.** The model uses the graphics processor and a lot of memory
  while it writes. Whether Logic's audio stutters during a request is unknown until you try it
  with a project playing.
- **Asleep and waking.** After 15 idle minutes the next request pays the load again (about a
  minute). How the server reports that state is checked in step 3; if it cannot be told apart
  from "loading", the page shows one state for both.
- **Sound quality** is still unjudged.

## Not in this step

- Shipping to other people: bundling a model runner or a model, a download flow, a hosted
  model for Macs with less memory, Windows and Linux (there the START button is hidden and the
  page only connects).
- Answering questions about the synth in words. The model only writes sounds.
- The prototype's open list (removing a route when its destination is switched off, telling
  the model what a follow-up measured, level make-up inside the sound). The first of these
  would cut most repair rounds of 20 to 40 s and is the natural next step.

## Result

Built on 2026-12-26 as planned, with these differences:

- Section 01 is called **Conversation**, not Log: the ROUTING page already has a Log (the
  preset's author and notes). The model has a section of its own, **04 Model**, under 03 Sound,
  and the Play row is 05 on this page.
- START writes the idle time it started the model with into the process file, so the page only
  promises "lets go after 15 minutes" for a model whose record says so. (At first this was a
  second file, `cnoidal-ai-server.idle`, and the script started the model without the option;
  now the script passes it and writes the same record.)
- With the page compiled in, the bundles' `Info.plist` declares `NSAllowsLocalNetworking`,
  because the model is reached over plain HTTP on this computer.
- A load made by the ASK page joins the undo history as a step of its own. Loads from the
  preset browser still join into one step, as before.
- Windows: START is not offered; the page connects to a `llama-server` that is already
  running. Linux: START goes through the shell. Neither has been built or run.
- `CnoidalTool assist-live` was added for the end-to-end run.

Found by the end-to-end run and fixed:

- While a request woke a sleeping model, 04 Model went on saying Asleep until the request was
  over. It now says Reading while the model loads and reads the reference again, then Ready.
- A route that the model repeated with its depth rounded (0.0401372 written back as 0.04014)
  was listed as a change. A depth that still reads the same is no longer one.

Checked:

- `ctest`: 13 of 13 groups pass. `assist-check` has 75 checks (both players level and measure
  17 factory sounds the same and render a note sample for sample the same; the model program's
  command line, states, start and stop with a stand-in; the conversation on prepared replies).
  The `ui` group works the page with a scripted mouse and keyboard in a window that is not on
  screen: ask, undo and redo, CHANGE after a hand-moved fader, one undo step per request,
  CANCEL, a failed request, the conversation surviving a page change and a new window.
- The refactor: `CnoidalTool survey` and all 152 files from `CnoidalTool presets` are identical
  before and after the listening code moved.
- `-DCNOIDAL_ASSIST=OFF` builds, and that binary contains none of the page's text.
- Pictures of every state, light and Night chart, at 1x and 2x.
- The real model, twice, with no window (`assist-live`), M5 Pro with 64 GB, model file already
  in the file cache:

  | | Run 1 | Run 2 |
  |---|---|---|
  | START until ready (loading, then reading the reference) | 35.6 s | 34.7 s |
  | A new sound | 32.7 s ("warm pad that opens slowly", from Warm Analog) | 27.1 s ("plucky bass, short and dry", from Rubber Band) |
  | A change | 29.7 s | 14.1 s |
  | Asleep after the idle time (set to 40 s for the run) | yes | yes |
  | A change that first woke the model | 65.0 s (33 s of it waking) | 53.0 s (33 s) |
  | STOP | process gone | process gone |

  None of the six answers needed a repair. Loaded, the model's process had 18 GB resident and
  free memory fell from 94 % to 67 %; asleep it had 0.7 GB and free memory was back at 94 %.
  Activity Monitor's own figure for the process is about 2.6 GB, since the model is a file kept
  in memory.

Not checked:

- The page in a host or in the standalone application: whether the connection and START work
  from inside Logic, and whether Logic's audio stutters while the model writes. Only the code
  path was run, from the development tool.
- GarageBand, pluginval and auval with the page, an Intel Mac, Windows and Linux.
- A cold load of the model file (it was in the file cache both times).
- What the sounds are like. Nobody has listened to one.

## Second pass: answers that did not match the request

On 2026-12-26 the page was tried in the standalone application for the first time. START and
three answers worked, and the verdict was that what comes back does not really match what was
asked for. Thirteen requests were then run through the model without a window and each sound
was held to what a listener would expect of it (`Tests/ai-expectations.txt`).

What that showed about the first version:

- Nothing compared the result with the request. "Much shorter release" shortened the amp
  envelope and left the reverb, so the sound still rang for 2.8 seconds. "Fade in over two
  seconds" came out faster to half level than before (920 ms, was 1455).
- "Glassy bell with a long shimmering tail" came back as a sound that holds and swells, not one
  that is struck and rings out.
- The reference listed every setting but said nothing about how a pluck, an organ or a kick is
  built from them.
- The brightness figure was weighted by power, so the lowest partial decided it: "darker" on a
  bass moved it from 66 to 59 Hz.
- A starting sound that already was what was asked for got rewritten anyway (a church organ
  from Cathedral Organ: 16 changes; a laser zap from Laser Zap: 22).
- A change of one setting came back as about 450 tokens, because the model copied the whole
  sound into its reply: every route, macro name and wavetable. That copying was most of the
  30 seconds a small change took.

What changed:

- A reply begins with its aim (attack in ms, level as the key is let go, tail in seconds, and
  brighter or darker than the sound it began from). The measured sound is compared with it and
  a clear miss goes back once with the figures and the settings behind them. What still misses
  is shown under the answer as "Off its aim".
- New measurements: whether a note holds under the key, and brightness as the centre of the
  spectrum weighted by level, for the whole note and for its start and end.
- The reference gained a section on how sounds are built in these settings (about 1,800 tokens
  more: reading it takes about 40 seconds, was 34).
- A new sound keeps what the request says nothing about; the request's own words are to be
  made unmistakable.
- A change to a sound may leave out its name, category and notes, the request tells the model
  not to copy the current sound, and the reference shows a one-setting reply as an example.
- Routes that a change leaves pointing at a module it switched off are removed in code. A
  macro that only moved such a route is unnamed again and taken out of the notes.

Tried and taken back: a brightness aim in Hz (the model has no sense of the figure: it aimed a
"warm pad" at 2500 Hz); a starting-point question that asked for "the same kind of sound" (it
picked a bass preset for a kick drum); an instruction to change everything that does not fit
(46 changes to a lead that was already close); checks for a sound getting brighter than meant
or brighter unasked (distortion and noise do that as a side effect of what was asked).

Results, the same thirteen requests, M5 Pro:

| | First version | With the aim (two runs) |
|---|---|---|
| Expectations met, of 35 | 32 | 35 and 34 |
| A new sound, average | 42.0 s | 26.3 s and 21.2 s |
| A change to a sound, average | 31.8 s | 11.8 s and 10.7 s |
| Longest answer | 71 s | 48 s and 28 s |
| Tokens written for all thirteen | 6,294 | 2,837 and 2,560 |
| Settings and routes changed per new sound | 0 to 45 | 2 to 20 and 0 to 15 |

The three the first version missed are met in both later runs. The one miss in the last run is
"warm pad that opens slowly", which that time came back with a slower attack but a filter that
barely opens (296 to 331 Hz); the run before, it opened from 310 to 545 Hz. Answers vary from
run to run. After the last run the "holds where it was meant to die away" check was loosened
(a bell 6 dB down after a second is dying away); that change is covered by `assist-check` and
was not run against the model again.

Not checked:

- By ear. The expectations cover how a note starts, holds and ends, whether it got brighter or
  darker and whether a switch is on. Whether a sound has the character that was asked for is
  not measured, and nobody has listened to the sounds of this version.
- Movement ("evolving", "wobble") and stereo width: nothing measures them.
- The new version in the standalone application or a host. It was run from the tool.

