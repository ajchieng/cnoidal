# Plan: protect the work, freeze the contracts, make failures visible

Status: superseded. Proposed on 2026-12-27, never approved, and not carried out as written.
Its licence step ("All rights reserved", JUCE's Starter tier) was replaced the same day by
the decision to keep Cnoidal free and open source: the licence is the GNU AGPL, version 3,
and JUCE is used under its AGPLv3 option (see `LICENSE` and `NOTICE.md`). Some of its other
steps have since been done in other forms (see `CHANGELOG.md`). Do not use it as a to-do
list; it is kept as a record.
Source: stages 1 to 3 of the improvement research (`reports/Cnoidal improvement research.md`,
kept out of git). Every code reference below was re-read for this plan.
Branch today: `claude/tide-ui-ai`, 3 commits ahead of the pushed `main`, with 26 changed and 10
new files not committed.

## Goal

Three things, in this order, before any new feature:

1. **Protect.** The ASK page and the Tide chart merge exist only on this Mac. Get them into
   git, onto GitHub, under a licence, with 1.1.0 tagged.
2. **Freeze.** Four parts of the file and host format cannot be repaired once a copy has left
   this Mac. Nothing has shipped yet, so fixing them now costs no compatibility work.
3. **Measure.** The engine hides its own failures from the tests, CI cannot run, and the
   two-processor build that would ship has never been compiled since the rename.

Done means: all of it pushed, every test group passing on Apple silicon and on Intel, and CI
running on every push.

## Decisions I need from you

Each has a recommendation, so "use the recommendations" is a complete answer.

| # | Decision | Recommendation | The alternative |
| --- | --- | --- | --- |
| 1 | Licence for Cnoidal's own source | "All rights reserved", with JUCE under its commercial licence at the free Starter tier. You accept JUCE's terms yourself at juce.com; I cannot accept an agreement for you | AGPLv3: the source is open and any buyer may rebuild and redistribute it |
| 2 | Name on the copyright line | Keep "Chieng", which the bundles already carry (`CMakeLists.txt:14,18`) | Your legal name, or a company name if you plan to form one |
| 3 | Repository visibility | Stay public for now: CI is free on all three systems for a public repository, and the history up to the rename is already public | Make it private first (you change that in GitHub's settings). CI then draws on a monthly allowance that macOS minutes use up fastest |
| 4 | Product identity | Confirm as final: `Chieng`, `Chng`, `Cnoi`, `com.chieng.cnoidal` (`CMakeLists.txt:13-17`) | Change them now. After a release they can never change |
| 5 | How option lists grow | A fixed size for every list that may gain entries (step 9) | Declare the lists closed and add a new parameter for each new family of modes |
| 6 | Importing a sample from outside Cnoidal's folder | Copy it into `~/Music/Cnoidal/Samples/Imported` and refer to the copy (step 10) | Refer to it where it is and warn when a preset is saved |

Decisions 1 and 2 are a practical reading of the research, not legal advice.

## What gets built

### Protect

**Step 1. Commit, ignore, license, tag, push.**

- Scan the uncommitted files for home-folder paths and anything secret before they go to a
  public repository.
- Commit the ASK page work on `claude/tide-ui-ai` as it stands.
- `.gitignore`: add `/research_notes/`, `/reports/` and `/.claude/`.
- Add `LICENSE` per decisions 1 and 2. Update the licence section of `README.md` (line 299
  says there is none) and the JUCE row of `THIRD-PARTY.md`.
- Tag `391081a` ("Soliton 1.1.0") as `v1.1.0`. There are no tags today, so no version names a
  commit.
- Push `claude/tide-ui-ai` and the tag to `origin`. That one branch contains every commit of
  the four other local branches, so nothing else needs pushing. `main` stays where it is.

### Measure, part one (before the freeze work, so that work is checked as it lands)

**Step 2. Repair CI and switch it on** (`.github/workflows/build.yml`).

- Runners: replace `macos-14`, which the research found GitHub has retired, with `macos-15`
  (universal build, tests) and add `macos-15-intel` (tests on a real Intel processor). Keep
  Linux and Windows.
- Move `actions/checkout` and `actions/upload-artifact` to their current versions.
- Run on every push and pull request, not only by hand. Cancel superseded runs, set a time
  limit, give the token read-only rights, use Ninja.
- Windows: `Tests/ClapSmokeTest.cpp:6` includes `<dlfcn.h>`, which Windows does not have. Skip
  that one test there. If Windows then needs more than small fixes, the job is marked as
  allowed to fail and I list what it reported: the Windows port is a later stage.
- The runner names and action versions come from the research. I check them against GitHub's
  documentation when I do this.

**Step 3. Make the engine's guard visible** (`Source/Engine/Engine.cpp:646-665`,
`Source/Engine/Engine.h:48`, `Tests/EngineTests.cpp:668-711`).

Today the engine replaces any block holding a broken number, or a sample of 64 or more, with
silence and resets itself. The 250-patch random test only checks that the output is finite
and inside full scale, so an internal failure passes as silence.

- Count: add two counters to `EngineDisplay`, one for broken numbers and one for too loud.
  Every render in the engine tests asserts both are zero. Run the suite as it is and see
  whether anything trips.
- Split: a broken number still resets the engine. A finite but too-loud sample is clamped
  instead, with no reset. Today, with the limiter off, a loud patch cuts every note.
- Widen the random test: QUALITY at 1x, 2x and 4x (4x is never drawn today), the limiter on
  and off (never off today), and 44.1, 48, 96 and 192 kHz (two rates today). A failure prints
  its seed so it can be replayed.
- What it finds: I fix what is small. Anything larger I list with its seed for you to decide.

**Step 4. Build what would ship and test both processors.**

- A universal build (`scripts/build.sh --universal`) into `build-release/`, which still holds
  a Soliton tree from before the rename.
- Check that every bundle holds both processor types, run the test groups natively, then run
  them again as Intel code under Rosetta.
- No x86_64 build of the Tide chart, the engine fixes or the ASK page has ever been compiled,
  so compile errors here are possible.

### Freeze

**Step 5. Files from 1.1.0 as fixtures** (`Tests/fixtures/1.1.0/`).

The changelog says older files load unchanged, but the only "old" files in the tests are made
by today's code and relabelled (`Tools/CnoidalTool.cpp:1106-1133`).

- Build the 1.1.0 tool from `391081a` in a temporary folder outside the repository, with a
  small uncommitted addition that writes a saved project and a list of every parameter value.
- Keep about a dozen sounds: the preset file, the saved project, and the values.
- New test group `fixtures`: today's build loads each one and every value must match.
- If a value differs, that is a compatibility break already made. I report it before going on.

**Step 6. A version on every parameter** (`Source/Engine/Params.h`,
`Source/Plugin/PluginProcessor.cpp:25`).

Every host parameter is created with version hint 1 and the table has no field for "added in
version". Logic and GarageBand address Audio Unit parameters by position, and JUCE orders them
by this hint, so a parameter added later with the same hint can scramble saved automation.

- Add `since` to `ParamInfo` and pass it as the hint. All 323 parameters keep 1, which is
  correct because nothing has shipped. The change is the mechanism.
- `Tests/param-manifest.txt`: one frozen line per parameter (id, since, type, range, size of
  its option list). A test fails if an existing line changes, or if a new parameter does not
  carry a higher `since`. (This file was never made; `parameterOrder` in
  `Tests/EngineTests.cpp` checks the order and the `since` of the parameters instead.)
- Correct the comment in `createLayout` that says the order may change freely.

**Step 7. Read the session version and keep what cannot be read**
(`Source/Plugin/PluginProcessor.cpp:805-841`, `Source/Plugin/Patch.cpp:175-188`).

The session version is written and then skipped on load. A session that cannot be read
(newer version, damaged data) loads as nothing, with no message, and the next project save
overwrites it.

- Read the version number and branch on it.
- When a session cannot be read: keep its bytes untouched, leave the sound as it is, and show
  a notice in the header that stays until dismissed. Saving the project hands the same bytes
  back. They are dropped only when you change the sound yourself or load a preset. Host
  automation does not count as a change.
- Record which Cnoidal version wrote each preset and session (`"madeWith"`).
- Add `Patch::migrate`, empty today, called before every load, and a per-parameter "value
  when a file does not mention it", so a later parameter with a non-neutral default cannot
  change how existing presets sound.
- Tests: a newer-version session, cut-off data and random bytes each leave the sound alone,
  report a problem and come back byte for byte on save.

**Step 8. Settle identity.** If decision 4 confirms the names and codes, no code changes: I
record in `README.md` that they are final.

**Step 9. Option lists that can grow** (`Source/Engine/Params.cpp`,
`Source/Plugin/PluginProcessor.cpp:56-62`), if decision 5 is the recommendation.

There are 39 option-list parameters of 19 kinds. Presets store the chosen name, so presets are
safe. Host automation is not: a host that stores the 0-to-1 position (VST3 hosts in
particular) would land on a different entry once a list gains one. This is standard JUCE
behaviour according to the audit; it has not been tested here.

- Each list that may grow gets a fixed size that never changes: 64 for filter types and note
  divisions, 32 for warp modes, distortion types and the other open lists.
- Closed lists stay as they are (Poly / Mono / Legato, loop mode, and the like), under a
  written rule that they never gain entries.
- QUALITY and oscillator type are not automatable, so they are unaffected.
- The cost: a host's own parameter list shows the unused positions as blanks. Cnoidal's
  window does not.
- The sizes go into the manifest of step 6, so the test guards them.

**Step 10. Sample references that survive a move** (`Source/Plugin/PluginProcessor.cpp:686-692`,
`Source/Plugin/Library.cpp:217-261`, `Source/Plugin/Patch.cpp:134-142`).

An imported sample is stored as `file:` plus its full path. On another Mac the sample is
gone, and a shared preset carries your account name in the path.

- A file inside Cnoidal's folder is stored relative to it (`user:Samples/...`), with its name,
  size and a short fingerprint.
- A file outside it is copied in first (decision 6).
- Loading looks in this order: the stored place, the Samples folder by path, the Samples
  folder by file name, then beside the preset file. Old `file:` references still load.
- A missing sample keeps its reference through a save, as today, and its red name gains a
  "Locate…" action that repairs every oscillator using that file.
- Tests in the `presets-user` group: move the folder and the sound still loads; a missing
  file survives a save and load; a 1.1.0 reference still loads.

**Step 11. Write it down.** `CHANGELOG.md`, the manual (the notice, Locate, where imported
samples go), and a Result section at the end of this plan.

## Order of work

| Step | What | Size |
| --- | --- | --- |
| 1 | Commit, ignore, license, tag, push | Small |
| 2 | CI repaired and on | Small, plus waiting on runs |
| 3 | Guard counters, split, wider random test | Small, plus whatever it finds |
| 4 | Universal build, Intel tests | Small, mostly build time |
| 5 | 1.1.0 fixtures | Small |
| 6 | Parameter versions and manifest | Small |
| 7 | Session version, kept state, notice, migration hook | Medium |
| 8 | Identity recorded | None if confirmed |
| 9 | Option-list sizes | Medium |
| 10 | Sample references, copy on import, Locate | Largest |
| 11 | Changelog, manual, result | Small |

Step 1 happens on `claude/tide-ui-ai`, where the uncommitted work is. Steps 2 to 11 go on a
new branch, `claude/foundations`, cut from it in its own worktree with its own build folder.
Other sessions share this folder and its `build/`, and this keeps them apart. One commit per
step, pushed, with CI passing before the next.

## Verification

- Every test group passes on Apple silicon and as Intel code under Rosetta: the 13 existing
  groups plus `fixtures` and the manifest check.
- CI passes on macOS Apple silicon, macOS Intel and Linux. The Windows result is reported
  either way.
- The wider random test ends with zero broken-number trips, or with a list of seeds.
- The header notice and the "Locate…" action are checked from window-less snapshots. You
  look at them in the app when it suits you.

Not verified by this plan:

- That Logic keeps a real project's automation after a parameter is added. That needs Logic
  open with a throwaway build, which I will ask about separately.
- pluginval and auval. Both open windows or touch the installed Audio Unit.
- How anything sounds. Nothing here is listened to.

## What approving this plan allows

- Commits on `claude/tide-ui-ai` and on a new branch `claude/foundations`, and the tag
  `v1.1.0`.
- Pushing those two branches and the tag to `origin` on GitHub, which is public, as often as
  the CI fixes need. No force-push. `main` is not pushed, merged or changed.
- The edits and new files listed above, in a worktree under `.claude/worktrees/`.
- Builds under `nice` in the worktree's own folder, in `build-release/` (replacing its stale
  Soliton contents), and a temporary 1.1.0 build outside the repository.
- Nothing appears on screen. No audio. No model server. No downloads or installs on this Mac.
  No change to the Audio Unit installed in `~/Library`.
- Not included: accepting JUCE's licence for you, changing the repository's visibility or
  settings, opening Logic or the app.

## Risks and unknowns

- The CI facts (retired runner, current action versions) come from research I have not yet
  checked against GitHub myself. The interface test group may not run on a headless runner;
  if so it is left out of CI with a note.
- The wider random test may find real engine defects. That is its purpose, but it makes
  step 3 open-ended, which is why larger finds come back to you.
- Pushing publishes the ASK page source and the two AI plan documents. Step 1 scans them
  first.
- The parameter-version mechanism follows JUCE's source. Without Logic it is reasoning, not
  proof.
- Copy on import duplicates files and uses disk space.
- The notice is new interface and needs your eyes.

## Not in this step

From the same stage of the research, left for a next plan: sanitizer builds, pluginval / auval
/ clap-validator as test groups, a benchmark, golden-audio references, a test that QUALITY and
sample rate do not change a patch, debug symbols kept per release, the JUCE security update (a
download, so it needs your OK), a first listening pass and host sessions.

Also not here: any change to how the engine sounds (limiter, QUALITY), copyright headers in
source files, exporting a preset together with its samples, merging into `main`, signing and
notarization, the Windows port.
