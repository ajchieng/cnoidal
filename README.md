# Cnoidal

A hybrid wavetable, sample and granular synthesizer plug-in.

| Format | Hosts |
| --- | --- |
| Audio Unit | Logic Pro, GarageBand, MainStage |
| VST3 | Ableton Live, Cubase, FL Studio, Studio One, Reaper, Bitwig Studio and others |
| CLAP | Bitwig Studio, Reaper, Studio One, FL Studio and others |
| Standalone | runs on its own, with any audio and MIDI device |

macOS 10.15 or later, Apple silicon and Intel. The code is portable and a Windows / Linux build
is set up as a GitHub Actions workflow (started by hand), but only the macOS build has been run
and tested so far.

The user manual is in [docs/MANUAL.md](docs/MANUAL.md). It is also built into the plug-in:
`•••` > User manual opens it in the browser.

## What is in it

- **Three oscillators**, each one a wavetable, sample or granular source.
  - Wavetable: 66 built-in tables, import of your own (including Serum-format files), a
    wavetable editor (draw frames, set harmonics, morph between frames, save as a file), ten
    warp modes, up to 16 unison voices, FM / AM / ring modulation between oscillators.
  - Sample: 24 built-in multi-second textures and one-shots, import of WAV, AIFF, FLAC and Ogg
    Vorbis files (on a Mac also CAF, AAC and MP3), loop with cross-fade, ping-pong loop, reverse,
    unison.
  - Granular: position, size, density, spray, pitch scatter, scan, reverse, grain shape.
- **Sub oscillator and noise** (six noise colours), each routable past the filters.
- **Two filters**, 18 types each (state-variable, ladder, comb, formant, phaser), in series,
  in parallel or anything between; per-source filter balance.
- **Four envelopes** with adjustable curves and **four LFOs** with drawable shapes, tempo sync,
  free / trigger / one-shot modes and two random types.
- **Modulation matrix**: drag a source's code onto any fader. 19 sources, up to 64 routes, each
  with a depth, a polarity and a second "via" source, drawn as a route map. Four macros.
- **Arpeggiator** with seven modes, swing, gate and hold.
- **Eleven effects** in any order: distortion (9 types), filter, hyper / dimension, chorus,
  flanger, phaser, delay, reverb, EQ, compressor, multiband compressor. Master limiter.
- **MPE**, poly aftertouch, mono and legato modes with glide, 1x / 2x / 4x oversampling.
- **152 factory presets** in 15 categories, with a searchable browser.
- **Undo and redo** for everything done to a sound, including loading a preset by accident.
- **MIDI learn**: right-click any control and move a knob on your controller.
- **The Tide chart interface**: ink on paper with one orange for what moves, hairline faders,
  short codes for the modulation sources (E1, L1, M1, Vel ...), IBM Plex type, and a Night
  chart for dark rooms. Resizable, 75 % to 200 %; the size you choose is remembered.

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

`bootstrap.sh` downloads JUCE 8.0.13 and clap-juce-extensions into the project folder (both are
git-ignored). `build.sh` builds all four formats into `build/Cnoidal_artefacts/Release` and
runs the tests.

To use the plug-ins in a host, install them for your user account:

```bash
scripts/install-local.sh
```

That copies them into `~/Library/Audio/Plug-Ins` (no administrator password needed). Remove
them again with `scripts/uninstall-macos.sh`.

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
   random patches), the factory-bank checks (level, state round trip, repeatable renders), the
   user's side of things (saving, listing, stepping through, importing and restoring presets,
   loading your own samples and wavetables, the settings file), undo and redo, MIDI learn and
   the wavetable editor (first what is behind them, then the editor window itself, worked with
   a scripted mouse and keyboard without anything appearing on screen), the text-to-sound
   prototype on prepared replies, and a CLAP host that loads the built plug-in.
2. [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 on the VST3 and the
   Audio Unit, if it is installed (`brew install --cask pluginval`).
3. Apple's `auval` on the installed Audio Unit, which is the test Logic runs before it accepts
   a plug-in.

pluginval starts up as an application and opens the plug-in's window for some of its tests.
If you are working at the machine and would rather not have that, `scripts/validate.sh
--no-windows` leaves it out; everything else shows nothing on screen.

## Text to sound (prototype)

A development experiment, not part of the plug-in: type a description and a language model
running on this computer writes a Cnoidal preset. Nothing is sent anywhere, and there is no
account or key.

It needs [llama.cpp](https://github.com/ggml-org/llama.cpp) (`brew install llama.cpp`) and a
model file. The scripts expect Qwen3.6-27B at 4-bit (about 17 GB, Apache 2.0 licence) in
`~/Library/Application Support/Cnoidal/Models/Qwen3.6-27B-Q4_K_M.gguf`; set `CNOIDAL_AI_MODEL`
to use another. A Mac with 32 GB of memory or more is a sensible minimum for that model.

```bash
scripts/ai-chat.sh
```

starts the model if it is not running and opens a conversation in the terminal: describe a
sound, then change it with follow-ups such as "brighter" or "less reverb". Each reply is
written as a preset and a short audio file. `/play` plays the last one, `/save` files it in
your own presets under AI, `/undo` takes back the last change, `/new` starts another sound.
The model keeps 17 to 20 GB of memory until `scripts/ai-server.sh stop`.

The model never produces audio. It picks a factory sound to start from and replies with the
settings to change, in a form generated from the parameter table, so it can only name settings,
choices, wavetables and samples that exist. The result is held to the factory bank's rules,
played offline, measured and set to the bank's level; a sound that is silent or breaks a rule
goes back to the model with the reason.

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool ask-batch Tests/ai-descriptions.txt <folder>
```

runs thirty descriptions and writes the presets, the audio, a table of timings and
measurements, and an `index.html` to listen from. `CnoidalTool assist-show reference` prints
what the model is told about the synth. On an M5 Pro with 64 GB a new sound took about 50
seconds and a follow-up 20 to 35; `docs/ai-prototype-plan.md` has the results.

The code is in `Source/Assist` and is built into `CnoidalTool` only. Its test
(`CnoidalTool assist-check`, part of `ctest`) runs on prepared replies and needs no model.

## Making a release

```bash
scripts/package-macos.sh
```

builds a universal binary and writes `dist/Cnoidal-<version>-macOS.pkg`, an installer that
offers the Audio Unit, VST3, CLAP and standalone application.

Without further settings the result is signed ad hoc, which is fine on your own machines. To
give it to other people it has to be signed with an Apple Developer ID and notarized, or
Gatekeeper will warn them; the script does both when you set `SIGN_APP`, `SIGN_INSTALLER` and
`NOTARY_PROFILE` (see the comments at its top).

Before the first public release, read [Licensing](#licensing).

## Layout

```
Source/Engine    the synthesizer: plain C++20, no dependencies, no JUCE
Source/Plugin    the plug-in: parameters, state, presets, settings, sample and wavetable library
Source/UI        the interface
Source/Assist    text to sound, a development prototype (in CnoidalTool only, not in the plug-in)
Assets           fonts, icon and the factory presets (embedded into the binary)
Tools            CnoidalTool, the development helper, and the source of the factory bank
Tests            engine tests and the CLAP host test
scripts          bootstrap, build, install, validate, package
docs             the user manual
```

One table (`Source/Engine/Params.cpp`) defines every parameter; the engine, the host
automation list, the interface and the preset format are all generated from it.

The factory presets are written as code in `Tools/Presets*.cpp`. After changing them:

```bash
./build/CnoidalTool_artefacts/Release/CnoidalTool presets Assets/Presets
```

regenerates the preset files and matches their levels; the next build embeds them.

After changing `docs/MANUAL.md`:

```bash
scripts/make-manual.py
```

rewrites the page that is built into the plug-in (`Assets/Manual`). The tests fail if the two
have drifted apart. The script needs Python 3, which comes with the Command Line Tools.
`CnoidalTool survey` prints measured attack time, tail length, balance, brightness and pitch
for every preset, which helps when you cannot listen to all of them.

Cnoidal keeps the user's presets, wavetables and samples in `~/Music/Cnoidal` and two settings
in `~/Library/Application Support/Cnoidal`. Setting the environment variable
`CNOIDAL_USER_DIR` to another folder moves both there; the tests use that to stay out of your
real folders.

The product name, manufacturer name, copyright line, bundle id and the two four-character
plug-in codes are set at the top of `CMakeLists.txt`. Do not change the codes or the bundle id
after a release: hosts use them to find the plug-in in saved projects.

## Licensing

This needs a decision before you distribute anything:

- **JUCE** is dual-licensed: AGPLv3 or a commercial licence from Raw Material Software. If you
  ship under the AGPL, Cnoidal's own source has to be offered under AGPL-compatible terms too.
  Check the current terms at <https://juce.com/get-juce>.
- **IBM Plex** Sans Condensed and Mono (the interface fonts) are under the SIL Open Font License;
  its licence file is in `Assets/Fonts`. "Plex" is a Reserved Font Name: ship the files unmodified.
- **CLAP** and **clap-juce-extensions** are MIT-licensed.
- The **VST3** format is built with the VST 3.8 SDK bundled in JUCE, which Steinberg publishes
  under the MIT licence.
- The licence texts of these and of the smaller libraries inside JUCE are collected at build
  time (`cmake/Licences.cmake`) into a file that is built into the plug-in and shown by
  `•••` > Licences, so every copy you give away carries them.
- An **AAX** (Pro Tools) build is not included. It needs Avid's SDK and signing tools.

See [THIRD-PARTY.md](THIRD-PARTY.md) for the full list. The wavetables, samples and presets
are all generated by this project's own code; no third-party audio is included.

Cnoidal's own source has no licence file yet. That choice is yours to make.
