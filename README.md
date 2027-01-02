# Cnoidal

A hybrid wavetable, sample and granular synthesizer plug-in.

| Format | Hosts that support the format |
| --- | --- |
| Audio Unit | Logic Pro, GarageBand, MainStage |
| VST3 | Ableton Live, Cubase, FL Studio, Studio One, Reaper, Bitwig Studio and others |
| CLAP | Bitwig Studio, Reaper, Studio One, FL Studio and others |
| Standalone | runs on its own, with any audio and MIDI device |

Built for macOS 10.15 or later, Apple silicon and Intel; tested on macOS 15 and 26. So far it
has been used in a host only as an Audio Unit in Logic Pro; the VST3 and CLAP builds have been
checked by pluginval and a CLAP test host, not yet in a DAW. ASK, the page that writes sounds
with a language model, also needs llama.cpp from Homebrew (which supports macOS 14 and later)
and a Mac with 32 GB of memory or more. The code is portable, and the GitHub Actions workflow
(`.github/workflows/build.yml`) also builds and tests for Windows and Linux on every pull
request, but there is no Windows or Linux release yet.

The user manual is in [docs/MANUAL.md](docs/MANUAL.md). It is also built into the plug-in:
`•••` > User manual opens it in the browser.

## What is in it

- **Three oscillators**, each one a wavetable, sample or granular source.
  - Wavetable: 122 built-in tables, import of your own (including Serum-format files), a
    wavetable editor (draw frames, set harmonics, morph between frames, save as a file), ten
    warp modes, up to 16 unison voices, FM / AM / ring modulation between oscillators.
  - Sample: 65 built-in multi-second textures and one-shots, import of WAV, AIFF, FLAC and Ogg
    Vorbis files (on a Mac also CAF, AAC and MP3), loop with cross-fade, ping-pong loop, reverse,
    unison.
  - Granular: position, size, density, spray, pitch scatter, scan, reverse, grain shape.
- **Sub oscillator and noise** (six noise colours), each routable past the filters.
- **Two filters**, 18 types each (state-variable, ladder, comb, formant, phaser), in series,
  in parallel or anything between; per-source filter balance.
- **Four envelopes** with adjustable curves and **four LFOs** with drawable shapes, tempo sync,
  free / trigger / one-shot modes and two random types.
- **Two step sequencers** of up to 32 steps, with a chance and a slide on every step, swing,
  four playing orders and a per-note mode that moves on one step with every note.
- **Modulation matrix**: drag a source's code onto any fader. 25 sources, up to 64 routes, each
  with a depth, a polarity and a second "via" source, drawn as a route map. Eight macros.
- **Arpeggiator** with seven modes, swing, gate and hold.
- **A rack of up to eight effects** in any order, from 24: distortion (9 types), filter,
  hyper / dimension, chorus, flanger, phaser, delay, reverb, EQ, compressor, multiband
  compressor, stereo, tremolo, rotary, tape, lo-fi, transient, frequency shifter, pitch shifter,
  vowel, grains, stutter, resonator and spectral. Master limiter.
- **MPE**, poly aftertouch, mono and legato modes with glide, 1x / 2x / 4x oversampling.
- **1052 factory presets** in 17 categories and 35 packs, tagged, with a browser that searches
  names, tags and notes.
- **Microtuning** from Scala scales and keyboard mappings, with seven scales built in.
- **A/B compare** of two sounds, and **copy and paste** of any oscillator, filter, envelope,
  LFO, sequencer or effect, between instances too.
- **Undo and redo** for everything done to a sound, including loading a preset by accident.
- **MIDI learn**: right-click any control and move a knob on your controller.
- **ASK**: type a description ("warm pad that opens slowly") and a language model running on
  this computer writes the sound into the synth; follow-ups such as "brighter" change it. It
  needs llama.cpp and a model file, which are not included: see [Text to sound](#text-to-sound).
- **The Tide chart interface**: ink on paper with one orange for what moves, hairline faders,
  short codes for the modulation sources (E1, L1, M1, Vel ...), IBM Plex type, and a Night
  chart for dark rooms. Resizable, 70 % to 200 % (the menu offers 75 % to 200 %); the size you
  choose is remembered.

## Building

You need macOS with the Xcode Command Line Tools, CMake 3.22 or later and (recommended) Ninja:

```bash
xcode-select --install
```

```bash
brew install cmake ninja
```

Then:

```bash
scripts/bootstrap.sh
```

```bash
scripts/build.sh
```

`bootstrap.sh` downloads JUCE 8.0.18-security and clap-juce-extensions into the project folder (both are
git-ignored), each at a pinned commit. Run again, it checks that both are still exactly those
commits, with their submodules and no local changes, and stops if not (`--check` only checks). `build.sh` builds all four formats into
`build/Cnoidal_artefacts/Release` and runs the tests.

To use the plug-ins in a host, install them for your user account:

```bash
scripts/install-local.sh
```

That copies them into `~/Library/Audio/Plug-Ins` (no administrator password needed). Each is
checked with `codesign --verify --strict` beside the copy it replaces, and only then swapped in;
a bundle that fails leaves the one installed as it was, and the script ends with status 1. Remove
them again with `scripts/uninstall-macos.sh`; with `sudo` in front it also removes what the
installer put in `/Library` and `/Applications`. It says what it could not remove (and then
ends with status 1) and where your sounds and settings are, which it leaves alone. The scripts
take the product's name and codes from the build folder (`build/cnoidal-identity.sh`, which
CMake writes from the block at the top of `CMakeLists.txt`).

`build.sh` builds for the processor of the Mac it runs on. macOS remembers which processors an
Audio Unit supports from the moment it first sees it, so if you later install a universal build
over a single-architecture one (`scripts/install-local.sh build-release`), Intel hosts running
under Rosetta will not list it. Run `scripts/uninstall-macos.sh`, wait a few seconds and install
again; that registers it afresh.

## Testing

```bash
scripts/validate.sh
```

runs, in order:

1. `ctest`: the engine tests (parameter table, factory content, tuning at three sample rates,
   silence and tails, independence from the host's block size, voice limit, several hundred
   random patches), the factory-bank checks (level, repeatable renders, that the preset files are
   the bank the code describes, and that a saved state brings back every setting and the same
   sound, along with sessions and presets saved by 1.1.0 in `Tests/fixtures`), the
   user's side of things (saving, listing, stepping through, importing and restoring presets,
   loading your own samples and wavetables, the settings file), undo and redo, MIDI learn and
   the wavetable editor (first what is behind them, then the editor window itself, worked with
   a scripted mouse and keyboard without anything appearing on screen), text to sound on
   prepared replies (the reply format and the rules a sound is held to, starting and stopping
   the model's program with a stand-in for it, the conversation behind the ASK page, and the
   page itself in the editor window), and a CLAP host that loads the built plug-in, plays it and
   carries a setting to a second instance through the saved state. A check that cannot run
   (no Python for the manual page, no way to start the model's program) says SKIP.
2. [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 on the VST3 and the
   Audio Unit, if it is installed (`brew install --cask pluginval`).
3. Apple's `auval` on the build's Audio Unit, which is the test Logic runs before it accepts
   a plug-in.

The Audio Unit checks need the build's Audio Unit to be the installed one, so the script first
copies it to `~/Library/Audio/Plug-Ins/Components`, replacing what is there. It does not while
Logic Pro, GarageBand or MainStage is running, or while a copy in `/Library` could be found
instead, and skips those checks. The last line names anything that was skipped; the exit status
is 0 when everything ran and passed, 1 when something failed and 2 when something was skipped.

pluginval starts up as an application and opens the plug-in's window for some of its tests.
If you are working at the machine and would rather not have that, `scripts/validate.sh
--no-windows` leaves it out; everything else shows nothing on screen.

Two more programs sit in `ctest` beside the engine tests. `CnoidalEngineStress` plays random
patches from 8 to 384 kHz in blocks of 1 to 8192 samples, with values far outside their ranges
and with wavetables and samples missing, and then runs one case for each fault that has been
found and fixed. `CnoidalTool processor` hands the plug-in damaged saved states and presets,
audio files whose headers lie and a host clock that is not a number. Both take `--long` for a
much bigger run. On an Apple-silicon Mac the engine programs also run as Intel code through
Rosetta (`engine-intel`, `engine-stress-intel`), because some faults only show there. To run
every test as Intel code, configure a universal build with `-DCNOIDAL_UNIVERSAL=ON
-DCNOIDAL_TEST_AS_INTEL=ON`; the `as-intel` test then checks that Rosetta really is in use.

`presets-reference` plays every factory preset and compares its level, peak, attack, tail and
spectrum in eight bands with the figures kept in `Tests/reference/presets.json`, so a change to
the engine cannot alter existing sounds unnoticed. After a change that is meant to be heard,
or after the presets themselves change, record the bank afresh with
`CnoidalTool fingerprint --write` and say in the changelog which sounds moved and why.

```bash
scripts/sanitize.sh address    # memory errors and undefined behaviour, in ./build-asan
scripts/sanitize.sh thread     # data races, in ./build-tsan
```

build everything with a sanitizer in a build folder of its own, run the same tests there and
fail if any report comes from Cnoidal's own code. The tools need no window and read and write
only a scratch folder: every `CnoidalTool` command leaves the real `~/Music/Cnoidal` and its
settings alone unless it is given `--real-user-folder` or a `CNOIDAL_USER_DIR`, except `ask`
and `chat` (text to sound, below), which keep the sounds they make there. The tests, which save
and delete presets, samples and settings, go further: under ctest they ignore a
`CNOIDAL_USER_DIR` exported in your shell, and run by hand they refuse `--real-user-folder` and
any `CNOIDAL_USER_DIR` that is not an empty folder.

## Text to sound

Type a description and an AI language model running on this computer writes a Cnoidal sound.
Nothing is sent anywhere, and there is no account or key.

It needs [llama.cpp](https://github.com/ggml-org/llama.cpp) (`brew install llama.cpp`) and a
model file, neither of which is part of Cnoidal or downloaded by it. It was tried with
llama.cpp 1.2.0 (build 13368); START refuses an older build, which may not know the options it
is given. Cnoidal expects Qwen3.6-27B at 4-bit (Apache 2.0 licence): the file
`Qwen3.6-27B-Q4_K_M.gguf` from [unsloth/Qwen3.6-27B-GGUF](https://huggingface.co/unsloth/Qwen3.6-27B-GGUF)
on Hugging Face, 16,817,244,384 bytes, SHA-256
`5ed60d0af4650a854b1755bd392f9aef4872643dc25a254bc68043fa638392a0`
(`shasum -a 256` on the file prints it), in
`~/Library/Application Support/Cnoidal/Models/`. A Mac with 32 GB of memory or more is a
sensible minimum for that model.

**In the plug-in: the ASK page.** The fourth page of the window holds the conversation, the
list of what the last answer changed, the sound that is loaded with its measurements, and the
model's state with START and STOP. An answer is loaded into the synth as one undo step, so it
can be played at once. The manual describes the page under
[Asking for a sound](docs/MANUAL.md#asking-for-a-sound).

START runs `llama-server` as a process of its own, listening on this computer only
(127.0.0.1, port 8090, or a free port of its own when something else holds 8090), with
`--sleep-idle-seconds 900`: after 15 minutes without a request
the model unloads itself and the next request loads it again. The process outlives the window;
STOP, or `scripts/ai-server.sh stop`, ends it. Every Cnoidal that uses it holds a shared lock
on a file beside the process file (the system lets go of it even when a program crashes): STOP
warns when someone else holds one, the last one to close stops a server that START began, and
an asleep server that START began and nobody holds is stopped by the next ASK page that looks.
A server the script began is left to whoever ran it. Which process that is, is written
to a small file in `~/Library/Application Support/Cnoidal/Run`, a folder only you can read: the
process number and the moment the process began. STOP and the script signal a process only if
it has both, so a number left on file after a crash, which the system may since have given to
another program, is never acted on. The file also gives the port, and beside it is a key that
START makes for each launch and passes to the server with `--api-key-file`: the server refuses
requests without it, and the plug-in takes what answers on that port for the model only if it
accepts the key and holds the model that was started. Anything else answering on port 8090 is
shown as "Not started here" and sent nothing unless you press USE IT. Requests go to
127.0.0.1 alone and follow no redirect. The server's log is in the same folder. A request runs on a thread of its
own with an engine of its own for listening, and touches the synth being played once, when the
finished sound is handed over. These environment variables change where things are (the
scripts read all but the first as well):

| Variable | What it sets | Default |
| --- | --- | --- |
| `CNOIDAL_AI_SERVER` | the `llama-server` program (debug builds and the tools only) | looked for in `/opt/homebrew/bin` and `/usr/local/bin` on macOS; `/usr/local/bin`, `/usr/bin` and `~/.local/bin` on Linux |
| `CNOIDAL_AI_MODEL` | the model file (debug builds and the tools only) | the path above |
| `CNOIDAL_AI_PORT` | the port tried first | 8090 |
| `CNOIDAL_AI_CONTEXT` | how many tokens the model holds at once (debug builds and the tools only) | 24576 |
| `CNOIDAL_AI_IDLE_SECONDS` | idle time before the model unloads (0: never) | 900 |
| `CNOIDAL_AI_RUN_DIR` | the folder for the process file and the log | `~/Library/Application Support/Cnoidal/Run` |

The page is compiled in by default. `cmake -DCNOIDAL_ASSIST=OFF` builds the plug-in without it:
no ASK tab, none of the code in `Source/Assist`, and no entry in the bundles' `Info.plist`
(with the page, the Audio Unit, VST3 and standalone bundles declare `NSAllowsLocalNetworking`,
since the model is reached over plain HTTP on this computer; the CLAP bundle's `Info.plist`
comes from clap-juce-extensions and has neither that nor the lowest macOS version). The
built-in manual is the same either way and still describes the page.

**In Terminal.**

```bash
scripts/ai-chat.sh
```

starts the model if it is not running and opens the same conversation in the terminal. Each
reply is written as a preset and a short audio file in `~/Music/Cnoidal/AI Sessions`, in a
folder named for the date and time (`--out <folder>` names another). `/play` plays the last
one, `/save` files it in your own presets under AI, `/undo` takes back the last change, `/new`
starts another sound. A model started this way lets go of its memory after 15 minutes without
a request, as one started with START does, and `scripts/ai-server.sh stop` ends it at once.

**How it works.** The model never produces audio. It picks a factory sound to start from and
replies with the settings to change, in a form generated from the parameter table, so it can
only name settings, choices, wavetables and samples that exist. The result is held to the
factory bank's rules, played offline, measured and set to the bank's level; a sound that is
silent or breaks a rule goes back to the model with the reason.

A reply begins with its aim: what the finished sound should measure as (how fast it starts,
whether it holds under the key, how long it rings, brighter or darker than the sound it began
from). The measured result is compared with that, and a clear miss goes back to the model
once, with the figures and the settings behind them (`aimMisses` in
`Source/Assist/SoundDesigner.cpp`). The reference the model reads also says how the usual
words (plucky, dry, warm, a bell, an organ) come out in Cnoidal's settings. Routes that a
change leaves pointing at a module it switched off are removed in code, not by asking again.

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-batch Tests/ai-expectations.txt <folder>
```

runs thirteen requests that each carry what a listener would expect of them (a plucky bass
starts within 30 ms and has died away after a second; "brighter" comes out brighter) and
prints how many of those expectations the sounds meet. `ask-score` holds the sounds of an
earlier run to the same list without the model. The expectations cover what can be measured;
they cannot say whether a sound has the right character. Two runs on an M5 Pro met 35 and 34
of the 35 expectations, with a new sound taking 21 to 26 seconds on average and a change 11
to 12; `docs/history/ai-panel-plan.md` has the comparison with the version before the aim.

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-batch Tests/ai-descriptions.txt <folder>
```

runs thirty descriptions and writes the presets, the audio, a table of timings and
measurements, and an `index.html` to listen from. `CnoidalTool assist-show reference` prints
what the model is told about the synth. `docs/history/ai-prototype-plan.md` has the results
of that run.

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-bench run <new folder>
```

is the bench to judge any change to ASK by (`docs/ask-plan.md`, step 1). Round trip: 62
factory sounds are each asked for in their own words and in two rewordings
(`Tests/ask-bench/round-trip.txt`), with that sound left out of ASK's starting points, and the
whole bank is ranked by how near each sound measures to the answer: the score is how often the
sound the request came from lands nearest, or among the nearest five. Held out: 112 requests
written before any tuning (`Tests/ask-bench/held-out.txt`), scored on what can be measured. Each
request runs once per seed (`--seeds 1,2` by default; `--limit`, `--only` and `--all` for a
shorter or a whole-bank run), and results are written as they come, so a run that is stopped
keeps what it did. Then:

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-bench report <run> [<another run>]
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-bench listen <new folder> <run> [<another run>]
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-bench tally <listening folder> <ratings.json> [--csv <table.csv>]
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-bench rescore <run> <new folder>
```

`report` gives a run's scores, or two runs side by side with whether they differ by more than
their own seeds do. `listen` writes a page that plays the held-out sounds of one or two runs in
a shuffled order with nothing to say which run made which, each rated 1 to 5, with reasons to
tick when a sound falls short (too subtle, wrong setting changed, lacks body, wrong kind of sound
and others) and a note. `tally` reads the ratings it saves and counts the reasons at each rating,
new sounds and changes apart; `--csv` also writes a row per sound with its verdict beside what
the run measured of it. A change asked for ("brighter", "less reverb", a pad that opens) counts
only when it is big enough to hear: a third of an octave in brightness, twice or half the tail,
an octave as a held note opens. When the scoring changes, `rescore` plays an older run's saved
sounds again and scores them as it now would, into a new folder, so that the two runs can be
compared; `report` warns when two runs were scored differently. The held-out file must not be
read while changing ASK, or it stops being held out. `ctest` checks the bench without a model (`ask-bench check`).

```bash
CNOIDAL_USER_DIR=<empty folder> CNOIDAL_AI_IDLE_SECONDS=40 ./build/CnoidalTool_artefacts/Release/CnoidalTool assist-live
```

drives the ASK page's own path against the real model with no window: START, a new sound, a
change, the model going to sleep and waking for one more change, STOP. It loads the model, so
it is not part of `ctest`. Two runs of the page's first version on an M5 Pro with 64 GB, with
the model file already in the system's file cache: START to ready 35 and 36 seconds (2 to 3 loading, the rest reading
the reference), a new sound 27 and 33 seconds, a change 14 and 30, and a change that first had
to wake the model 53 and 65 (waking took 33). Loaded, the model's process had 18 GB resident
and the Mac's free memory went from 94 % to 67 %; asleep, 0.7 GB and back to 94 %. The current
page answers faster: thirteen test requests, run twice, averaged 26 and 21 seconds for a new
sound and 12 and 11 for a change, the longest 48 seconds.

The code is in `Source/Assist`. Its tests (`CnoidalTool assist-check` and the ASK page's part
of `CnoidalTool ui`, both in `ctest`) run on prepared replies and need no model.

## Making a release

```bash
scripts/package-macos.sh
```

builds a universal binary, runs the tests on it and writes `dist/Cnoidal-<version>-macOS.pkg`,
an installer that offers the Audio Unit, VST3, CLAP and standalone application and always adds
the uninstaller (`/Library/Application Support/Cnoidal/Uninstall Cnoidal.command`). It packages
only a clean working tree whose commit is tagged `v<version>`, built from JUCE and
clap-juce-extensions exactly as `bootstrap.sh` pins them, with all four formats built and every
test passing; the names, codes and minimum macOS are read afresh from `CMakeLists.txt` each
time. `--not-a-release` packages whatever is there, as `Cnoidal-<version>-unreleased-macOS.pkg`,
for trying the installer out. Either way the installer is taken apart and checked once it is
written (`Tests/package-test.sh`: where each format goes, the signatures, the licence texts it
installs beside the uninstaller and inside each bundle, and the uninstaller it carries), and CI
makes and checks one on every pull request.

A release also gets `dist/Cnoidal-<version>-macOS.pkg.sha256` and
`dist/Cnoidal-<version>-source.tar.gz`: the repository at the tag with JUCE and
clap-juce-extensions as pinned, the whole source of what the installer holds, so that it does
not depend on those two repositories staying where they are (`--with-source` makes both for a
`--not-a-release` too). The steps, in order:

1. Commit, then tag and push: `git tag v<version>` and `git push origin v<version>`.
2. `scripts/package-macos.sh`, with the three signing settings below for a public release.
3. `scripts/validate.sh build-release` (pluginval and auval), and install the result on a Mac
   other than the one that built it.
4. `gh release create v<version>` with the installer, the source archive and the checksum file,
   and notes that give the commit, what it needs (macOS, and for ASK llama.cpp, the model and
   memory), what is known not to work yet and how to uninstall. The script prints the command
   for the files; it publishes nothing itself.

Without further settings the result is signed ad hoc, which is fine on your own machines. On
anyone else's Mac, macOS 15 and later refuse to open it until it is allowed in System Settings >
Privacy & Security (Open Anyway), and quarantined plug-ins may fail a host's scan. To give it to
other people it has to be signed with an Apple Developer ID and notarized; the script does both
when you set `SIGN_APP`, `SIGN_INSTALLER` and `NOTARY_PROFILE` (see the comments at its top),
then checks the installer as Gatekeeper on another Mac would and removes it if that fails. It
refuses to run with some of the three set and not all.

Before the first public release, read [Licensing](#licensing).

## Layout

```
Source/Engine    the synthesizer: plain C++20, no dependencies, no JUCE
Source/Plugin    the plug-in: parameters, state, presets, settings, sample and wavetable library
Source/UI        the interface (AskPage is the text-to-sound page)
Source/Assist    text to sound: the reply format, the rules, listening, the model's program, the conversation
Assets           fonts, icon, the factory bank (Bank, embedded into the binary) and its presets as files to review (Presets)
Tools            CnoidalTool, the development helper, and the source of the factory bank
Tests            engine, processor and ASK server tests, the CLAP host test, the installer and
                 uninstaller tests, files saved by earlier releases and reference data
scripts          bootstrap, build, install, validate, package
docs             the user manual; docs/history, plans and notes from its development
```

One table (`Source/Engine/Params.cpp`) defines every parameter; the engine, the host
automation list, the interface and the preset format are all generated from it.

The factory presets are written as code in `Tools/Presets*.cpp` and, for the packs added since,
`Tools/Bank/*.cpp`. After changing them:

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool presets Assets/Presets
```

plays every sound to match their levels, writes a `.cnopreset` file per sound into
`Assets/Presets` for review, and packs them all into `Assets/Bank/factory.cnobank`, which the
next build embeds. When a sound has been renamed or removed, add `--replace`: without it a
folder holding presets the bank does not name is left alone. `--pack <name>` levels one pack
and keeps the others' levels. Before a new sound joins the bank it has to keep the rules in
[docs/preset-style-guide.md](docs/preset-style-guide.md), which also describes how a pack goes
from a brief to the bank. Several commands help with that: `coverage` counts the sounds that use
each part of the engine, `similar` finds sounds that are near-copies by ear or by their
settings, and `audition-page <pack>` writes a page to listen to a pack on and mark each sound
keep, fix or drop (`--only "<sound>, <sound>"` for just those, to hear fixes again). Sounds made
after `docs/presets-500-plan.md` are held to more: `novelty <pack>` finds each one's nearest
older sound, `quality` measures how solid and polished every sound is, and the audition page
plays each new sound beside its nearest older one.
`shortlist "<request>"` prints the factory sounds ASK would offer the model for a request.

After changing `docs/MANUAL.md`:

```bash
scripts/make-manual.py
```

rewrites the page that is built into the plug-in (`Assets/Manual`). The tests fail if the two
have drifted apart. The script needs Python 3, which comes with the Command Line Tools.
`CnoidalTool survey` prints measured attack time, tail length, balance, brightness and pitch
for every preset, which helps when you cannot listen to all of them.

Cnoidal keeps the user's presets, wavetables and samples in `~/Music/Cnoidal` and its settings
(window size, Night chart, author name and MIDI controller assignments) in
`~/Library/Application Support/Cnoidal/Settings.json`. Setting the environment variable
`CNOIDAL_USER_DIR` to the full path of another folder moves both there (a path that is not a
full path is ignored); the tests use that to stay out of your real folders, and never use a
folder of yours that you set it to.

The product name, manufacturer name, copyright line, bundle id and the two four-character
plug-in codes are set at the top of `CMakeLists.txt`. Do not change the codes or the bundle id
after a release: hosts use them to find the plug-in in saved projects.

## Licensing

Cnoidal is free software: you can redistribute it and/or modify it under the terms of the GNU
Affero General Public License, version 3, as published by the Free Software Foundation. It is
distributed in the hope that it will be useful, but without any warranty; without even the
implied warranty of merchantability or fitness for a particular purpose. The full text is in
[LICENSE](LICENSE).

Copyright (c) 2026 Alexander Jin Sing Chieng (the copyright holder in `CMakeLists.txt`).
Cnoidal's code, factory sounds, interface and documentation were written with an AI coding
assistant under the developer's direction and review. [NOTICE.md](NOTICE.md) has the notices
in full.

**The name.** The licence covers the code, not the name. Cnoidal™ and its logo are the
project's trademarks, and a changed version that you give to other people needs a different
name. [TRADEMARKS.md](TRADEMARKS.md) says what is fine without asking.

**The sounds, and what you make.** The factory presets, wavetables and samples are dedicated
to the public domain (CC0 1.0). The music, recordings and presets you make with Cnoidal are
yours, and so are the presets the ASK page writes for you. See
[CONTENT-LICENSE.md](CONTENT-LICENSE.md).

**Taking part.** Bug reports and ideas are welcome. Code and sounds from others are not being
taken for now: [CONTRIBUTING.md](CONTRIBUTING.md) says why. Security reports go through
[SECURITY.md](SECURITY.md).

The parts it is built from:

- **JUCE** is dual-licensed: AGPLv3 or a commercial licence from Raw Material Software.
  Cnoidal uses it under the AGPLv3, so anyone who gives away a build of Cnoidal, changed or
  not, has to offer its complete source under the same licence. The terms are at
  <https://juce.com/get-juce>.
- **IBM Plex** Sans Condensed and Mono (the interface fonts) are under the SIL Open Font License;
  its licence file is in `Assets/Fonts`. "Plex" is a Reserved Font Name: ship the files unmodified.
- **CLAP** and **clap-juce-extensions** are MIT-licensed.
- The **VST3** format is built with the VST 3.8 SDK bundled in JUCE, which Steinberg publishes
  under the MIT licence.
- The licence texts of these and of the smaller libraries inside JUCE, with Cnoidal's own, are
  collected at build time (`cmake/Licences.cmake`) into a file that is built into the plug-in
  and shown by `•••` > Licences, so every copy you give away carries them. A build stops if
  one of the texts cannot be found, unless it is a Debug build made with Ninja or Make (Xcode
  and Visual Studio choose Debug or Release only when building, so with them it always stops).
- An **AAX** (Pro Tools) build is not included. It needs Avid's SDK and signing tools.

See [THIRD-PARTY.md](THIRD-PARTY.md) for the full list. The wavetables, samples and presets
are all generated by this project's own code; no third-party audio is included.
