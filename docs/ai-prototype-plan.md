# Plan: text-to-sound prototype with a local Qwen model

Status: approved on 2026-12-25 and built on 2026-12-26 on the branch `claude/ai-prototype`.
What was built differs from this plan in four small ways, listed at the end.

## Goal

Find out whether a free model running on this Mac can turn a typed description into a good
Cnoidal sound, and how long it takes, before any work goes into a chat panel in the synth window.

The prototype is a chat in Terminal. You type "warm pad that opens slowly", it writes a preset
and an audio file, and you keep typing follow-ups such as "brighter" or "less reverb". The
plug-in itself is not changed, so nothing here can affect Logic or the installed synth.

## What approving this plan allows

- **Two downloads** (both free, no account or key):
  - llama.cpp 1.2.0 from Homebrew (MIT licence), with its two dependencies `ggml` and `openssl@4`.
  - Qwen3.6-27B at 4-bit (`Q4_K_M`, Apache 2.0, about 16.5 GB) from the `ggml-org` page on
    Hugging Face (the llama.cpp maintainers' own conversions), or from `unsloth` if that size is
    not offered there. I state the exact file and size before the download starts.
- **New code** in `Source/Assist/`, new commands in the development tool `CnoidalTool`, one
  script and one test group. Two small refactors of existing tool code (listed below).
- **Building only `CnoidalTool`**, under `nice`, after checking that no other chat has
  uncommitted work in this folder.

It does not allow: changes to the plug-in targets or the window code, opening any window, playing
audio through your speakers, replacing the Audio Unit in `~/Library`, or any commit or push.

## How one request works

1. **Pick a starting point** (new sounds only). The model sees the factory presets by name,
   category and description and picks one, or `Init`. The reply is a few words, so it is fast.
2. **Write the changes.** The model sees the current sound as a short list (only the settings
   that differ from the defaults: a factory preset differs in 6 to 39 settings, about 22 in a typical one)
   and your request. It replies with a one-paragraph plan, then the settings to change.
3. **The reply cannot be malformed.** A grammar generated from the parameter table restricts
   the model to real parameter ids, real choice names, real modulation sources and real
   wavetable and sample names. Out-of-range numbers are clamped by the existing preset loader.
4. **Check it.** The factory bank's own rules run on the result (every used macro has a name,
   no modulation into a switched-off module). The sound is then rendered offline and measured:
   level, how fast it speaks, how long it rings, where its energy sits, whether it is in tune.
5. **Set its loudness** the same way the factory bank does (about -17 dB, peaks under -3 dB).
6. **Repair if broken.** A silent, clipping or rule-breaking sound goes back to the model with
   the reasons, at most twice.
7. **Save** the preset and the audio file, and print the plan, what changed, the measurements
   and the time taken. The measurements stay in the conversation, so "brighter" has a number
   to work from.

## What gets built

| New file | What it does |
|---|---|
| `Source/Assist/SoundSpec.h/.cpp` | Builds the model's reference text and the grammar from `cno::paramTable()`; turns a sound into the short list; applies a reply on top of a sound |
| `Source/Assist/SoundCheck.h/.cpp` | The bank's rules as a function that returns a list of problems |
| `Source/Assist/ModelClient.h/.cpp` | One small interface (text in, reply out). `LocalServerClient` talks to the model server on `127.0.0.1`; `ScriptedClient` returns canned replies for tests. A hosted model can be added behind the same interface later |
| `Source/Assist/SoundDesigner.h/.cpp` | The conversation: steps 1 to 7 above, with undo |
| `scripts/ai-server.sh` | `start`, `stop`, `status` for the model server, bound to this Mac only |
| `Tests/ai-descriptions.txt` | 30 descriptions across all 14 categories, including vague ones and follow-up chains |

New `CnoidalTool` commands (in `Tools/CnoidalTool.cpp`, beside the existing ones):

- `ask "<description>" [--from "<preset>"] [--out <folder>]`: one sound.
- `chat [--out <folder>]`: the conversation. Typed commands: `/new`, `/undo`, `/show`,
  `/play` (plays the last audio file), `/save` (files the sound in your presets under "AI",
  so it appears in the synth's browser), `/quit`.
- `ask-batch <descriptions file> <out folder>`: runs every description and writes the presets,
  the audio, a timing table and an `index.html` with a player per sound for listening through.
- `assist-check`: self-test that needs no model (see Verification).

Changes to existing files:

- `cmake/Sources.cmake`: a `CNOIDAL_ASSIST_SOURCES` list. `cmake/Tests.cmake`: add it to
  `CnoidalTool` and register the `assist` test. The plug-in targets do not get these sources.
- `Tools/FactoryPresets.cpp`: `validate()` calls the shared rules in `SoundCheck` instead of
  holding its own copy.
- `Tools/CnoidalTool.cpp`: the measuring part of `survey()` becomes a function that `survey`
  and the new commands both call. Its printed output must not change.
- `CHANGELOG.md` and `README.md`: a short "development only" note on how to run it.

Existing code this reuses instead of rewriting:

- `Patch::toVar` / `Patch::fromVar` in `Source/Plugin/Patch.cpp`: a reply is merged into the
  current sound's JSON and loaded through `fromVar`, which already clamps, snaps and skips
  unknown names.
- `cno::paramTable()`, `ParamInfo::format`, `modSourceId`, `fxId`, `factoryTableInfo`,
  `factorySampleInfo` in `Source/Engine/`: the single source for every name the model may use.
- `Host`, `audition()`, `measure()`, `writeWav()` and the loudness targets in
  `Tools/CnoidalTool.cpp`: offline playing, levelling and audio files.
- `PresetManager::presets()` and `load()` for the starting-point list;
  `CnoidalProcessor::saveUserPreset` for `/save`.
- The unit conversions in `Tools/PresetBuilder.h` (`oct`, `st`, `ct`): modulation depths are
  fractions of the destination's range, and the reference text has to explain that.

## Order of work

1. Install llama.cpp, read `llama-server --help` (flag names differ between versions), download
   the model, start the server, confirm it answers and that Qwen's "thinking" mode is off.
2. `SoundSpec` and `SoundCheck` with the two refactors, plus `assist-check`.
3. `ModelClient` and `SoundDesigner`; the `ask` command; first real sound.
4. `chat` and `ask-batch`.
5. Run the 30 descriptions, tune the reference text where the results show a misunderstanding,
   run them again.
6. Report: timings measured on this Mac, what passed and failed, and the folder to listen to.

## Verification

- **No model needed** (`assist-check`, also the new `assist` ctest group):
  - the grammar names every one of the 323 parameters;
  - every factory preset, turned into the short list and applied to `Init`, comes back
    identical, which proves the short list loses nothing;
  - canned replies (good, out of range, unknown name, modulation into a switched-off filter)
    give the expected sound or the expected repair request.
- **Refactors changed nothing:** `CnoidalTool survey` output and the files from
  `CnoidalTool presets <scratch folder>` are identical before and after. All existing ctest
  groups still pass.
- **With the model:** every one of the 30 results loads, is not silent, sits at the level
  target and passes the rules. For follow-up pairs the measurement moves the right way
  ("brighter" raises the energy centre, "slower attack" raises the speak time).
- **Speed:** the timing table gives seconds per new sound and per follow-up on this Mac.
- **Sound quality is yours to judge.** I cannot hear; I report measurements and leave the
  `index.html` and the audio files for you.
- Afterwards the server is stopped, which frees the 17 to 20 GB of memory it holds.

## Risks and unknowns

- **Quality may disappoint.** That is the question the prototype answers. Next options if so:
  let the model think before writing (slower), or compare Gemma 4 31B and gpt-oss-20b, each
  another download I would ask about.
- **The grammar is large** (323 alternatives). If the server is slow or refuses it, the
  fallback is a simpler JSON shape with the same checks done in code.
- **Speed is unmeasured here.** Other people's tests suggest about a minute per new sound;
  llama.cpp may be slower than Apple's MLX runner, which would be a later swap behind
  `ModelClient`.
- **Other chats share this folder.** I build one target only and commit nothing unless asked.

## Not in this prototype

- A chat panel in the synth window. It waits for the visual design you are choosing in the
  "Cnoidal UI design" chat, and for the prototype to show the sounds are worth it.
- Running the model from inside the plug-in, or shipping a model to customers.
- A hosted model for customers with less memory.


## What changed while building

- **The model file** came from `unsloth` (16.82 GB), because the 4-bit file on the `ggml-org`
  page is 19.4 GB. It lives in `~/Library/Application Support/Cnoidal/Models/`.
- **Homebrew's llama.cpp** brought `ggml` and `libomp` with it (not `openssl@4`, which was
  already installed).
- **Two more commands**: `assist-show` prints what the model is given, and
  `scripts/ai-chat.sh` starts the model and opens the conversation in one step.
- **Ten settings are kept from the model**: the master volume and tuning, the limiter, the
  quality setting, the two MPE settings and the four macro knob positions. The level is set by
  measurement, and the others describe the player's setup, not the sound. The model is offered
  the other 313.

## Results (2026-12-26)

Two runs of the 30 descriptions on this Mac (M5 Pro, 64 GB), 21 and 24 minutes long. Audio and
presets are in `build/ai-results/run-1` and `run-2` (`index.html` to listen). Nobody has
listened yet: everything below is measured.

| | Run 1 | Run 2 (after tuning) |
|---|---|---|
| Requests that produced a valid, non-silent sound | 30 of 30 | 30 of 30 |
| Left with a broken rule at the end | 0 | 0 |
| Sent back for repair | 4 (6 rounds) | 5 (5 rounds) |
| Reply parts dropped as unusable | 0 | 0 |
| New sound, average (range) | 48 s (24 to 131) | 52 s (20 to 86) |
| Follow-up, average (range) | 21 s (11 to 37) | 35 s (19 to 52) |
| Writing speed | 11.4 tokens/s | 9.8 tokens/s |

- **Speed.** Loading the model takes 16.5 s and reading the reference about 38 s, once per
  server start. Writing starts near 13 tokens a second and settles near 10 after some minutes
  of continuous use; run 2 began on a machine that was already warm, which is the likeliest
  reason for its slower figures (its reference is only about 115 tokens longer). A follow-up
  that changes one setting still writes 150 to 400 tokens, because the model restates the name,
  notes and often routes that stay as they are.
- **Starting points** were apt in both runs (Acid Line, Reese Engine, Super Lead, Glass Bells,
  Solina, Choir Aah, Arp Classic, Rain Room, Riser, Laser Zap, Kick Punch, Snare Tight).
- **Level.** Sustained sounds sit at -17 dB. Plucks, zaps and drums sit at -22 to -29 dB with
  peaks at -3 dB, the same as the factory bank's own (Classic Pluck -21, Laser Zap -23, Snare
  Tight -25), because the peak limit decides for short sounds. Two sounds in each run (the
  choir and the rain texture) were so quiet that the master volume reached its +12 dB top:
  they ended 0.2 to 5.5 dB under the target.
- **Follow-ups, checked on the audio files.** "Brighter" raised the share of energy above 1 kHz
  by 3 to 6 dB. "Darker and shorter" shortened the first note's fall from 50 to 30 ms and
  lowered the file's energy centre by 2 and 11 percent. "Less reverb" shortened the tail from 3.3 to 2.9 s.
  "Mono with glide" set the three right settings; these measurements cannot show it.
  **"Add some grit" barely changed the sound in either run** (see below).
- **Four of run 2's five repairs were the same slip**: a modulation route left pointing at an
  oscillator, filter or effect that is switched off (the fifth: a macro with a name and no
  route). Run 1 did not record its reasons; what its repairs changed points the same way. The
  repair round fixed each.

Tuned between the runs:

- **Slow sounds are levelled on a longer note.** Run 1's riser had an eight second attack, the
  bank's phrase holds a note for four, so its level was set from half the rise and came out
  about 2.5 dB too loud, into the limiter. A sound whose envelopes need more than 3.5 s is now
  levelled, and its audio file played, on a note long enough. A new check in `assist-check`
  holds such a riser to its top: -16.6 dB, peaks -4.6 dB.
- **Distortion drive is explained** in the reference (Hard Clip and Wavefold do nothing to one
  quiet note below about half drive; measured). Run 2's "add some grit" then went the right
  way, but by 2 dB of overtones only: still not grit.
- **The rule about routes into switched-off modules is spelled out.** It did not help: run 2
  broke it as often as run 1.
- The reasons for each repair are now printed and written to the results table.

Open, in order of what the runs suggest would help most:

1. Tell the model what a follow-up did: measure overtones as well, and send a follow-up back
   when nothing measurable changed.
2. Remove a route in code when the reply switches its destination off, instead of spending a
   repair round of 20 to 40 s on it.
3. Make up the level inside the sound when the master volume runs out of range.
4. Sound quality, which only listening can judge.
