# Design note: about 10 new wavetables and 10 new samples, made in code

Written 2026-12-31 for decision 5 of `docs/presets-500-plan.md`, which the owner approved. Each
table and sample is built just before the pack that first needs it.

**Built so far:** Tape Loop (2027-01-01, for pack 1); Undertones, Tube Air, Body Hits and Breath
Chant (2027-01-02, for pack 18, Body & Voice). The check is `CnoidalTool material`
(test `material-apart`): every sample not listed in `Tests/reference/pre-plan-material.txt`
keeps 4 dB from every other factory sample, and every sample made to loop is a multiple of 32
frames long, so each reduced copy the oscillator plays high halves it evenly (Tape Loop is
93,952 frames, 256 cycles 0.3 cents under C3). Tables are not measured by it yet; the first new
table (Rubber, pack 4) brings their half of the check.

## Rules for the material

- **Made in code, as Phase B's were.** Tables go in `Source/Engine/WavetableFactory.cpp` and
  samples in `Source/Engine/TextureFactory.cpp`: no recordings, no downloads, nothing to license.
- **Body and grain over bare digital waves** (the "Polished" section of the plan). A table
  keeps a strong fundamental and second harmonic under whatever character it has. A sample has
  a little movement (drift, noise, a slow spectral change) so it is not frozen. No table is a
  plain stepped or aliased wave with nothing under it.
- **No instrument names.** Each is named for what it is (a spring, a hum, a chirp). The rule in
  `SoundCheck.cpp` holds the sounds built on them to that.
- **Measured for distinctness, as in Phase B.** A new table or sample has to measure apart from
  every factory one, by the same spectral distance `similar` uses. Each also gets a
  `coverage` entry, so a table no sound uses shows up as a gap.
- **Each is tied to a pack.** None is made on spec.

## Wavetables (10)

| Table | What it is | For |
|---|---|---|
| Undertones (built) | Frames add the subharmonic series under the root (1/2, 1/3 ... 1/8): dark and hollow, with the root always present. As built: one cycle cannot hold a tone below its own pitch, so the cycle is 24 of the root's periods and the key plays the deepest undertone. The root is the 24th harmonic, faint and always there; 1/2, 1/3, 1/4, 1/6 and 1/8 fall on the 12th, 8th, 6th, 4th and 3rd harmonics and come in along the table, 1/2 first; 1/24 and 1/12 (the key and its octave) are the body. 1/5 and 1/7 would need a cycle 840 roots long and are left out. Every member a pure tone, the harmonics between them empty. 48 frames, 10.5 dB from the nearest table (Pipe Organ) | 16 Undertone Pad; 18 Rasp Drone |
| Periodic Noise | One cycle of seeded noise, low-passed and with a fundamental mixed in, frames from pitched buzz to hiss | 12 Noise Bass, Noise Tick; 11 |
| Soft 4-bit | Sine, triangle and soft pulse quantised to 16 levels on the upper frames only; the first frame stays smooth | 12 Wave Channel Lead, Triangle Channel |
| Rubber | A stretched, bending wave (two partials whose ratio slides from 1:2 to 1:2.4 across frames), for squeaks and bounces | 4 Spring Squeak; 14 Squeak Pluck; 19 |
| Plate Modes | Inharmonic modes of a struck plate (ratios from a square plate's modes) over a soft fundamental | 17 Resonant Bodies; 7 |
| Tube Air (built) | Odd harmonics of a closed tube with breath noise in the upper partials. As built: a firm root, the 2nd at about −11 dB for body, odd harmonics that climb along the table as it is blown harder, and from the 9th harmonic up a bed of every harmonic at a level and phase drawn afresh for each frame, peaking near the 22nd, so a moving position shifts like air. 48 frames, 10.0 dB from the nearest table (Analog Square) | 17; 18 |
| Jawari Buzz | A string-and-bridge buzz: rich, slightly inharmonic upper partials that bloom across frames over a full root | 15 Buzzing Drone, Hex Drone |
| Just Stack | Root, 5:4, 3:2 and 7:4 in one cycle, frames adding 9:8 and 11:8: a just chord on one key | 16 one-key just chords; 8 one-key dub chords |
| Fuzz Stack | Hard-clipped saw and square blends with a smooth low end: density for a wall | 9 Wall of Fuzz |
| Gloss Saw | A saw whose top is softened and lifted in alternating bands, bright without fizz at 3–8 kHz | 19 Gloss Pop; 13 Mirrorball |

## Samples (10)

| Sample | What it is | For |
|---|---|---|
| Spring Tank | A spring reverb's boing and drip, from a dispersive all-pass chain struck by a click | 8 Spring Chord, Spring Crash, Spring Bass; 17 Spring Coil |
| Mains Hum | 50 Hz hum and its harmonics with slow drift, buzz and a little crackle (loops; the key sets the base) | 20 Mains Hum; 7 |
| Bird Chirps | Several FM chirp calls with random contours, one-shot set, cut for grains | 20 Songbird, Dawn Chorus |
| Frog and Insect | A croak (pulsed formant) and a stridulating click train | 20 Creatures |
| Rubber Squeak | A squeak made by a stick-slip model (bowed friction at a slow pressure sweep) | 4; 14; 19 Latex Snap |
| Tape Loop (built) | Two seconds of drifting, saturated tone with wow, a splice click and hiss, made to loop. As built: C3 (Pads), 1.96 s, wow and flutter about ±12 cents, hiss 24 dB down, the splice at 62 % of the loop | 1 Slowed Down; 10 Tape Workshop |
| Engine | A playable engine: firing pulses at a rate the key sets, through a resonant exhaust | 20 machines |
| Modem | Telephone and modem tones, handshake chirps and a data hiss, one-shots | 20; 11 Microsound |
| Body Hits (built) | Chest and thigh slaps and a snap, from filtered noise bursts over a low thump. As built: three one-shots half a second apart on C4 (Drums), picked by the start: the chest at 0 (a driven thump falling to 68 Hz under a dull slap), the thigh at 1/3 (a thump at about 105 Hz under a smack of two contacts 4.5 ms apart) and the snap at 2/3 (two narrow cracks at 2.25 and 3.35 kHz over a small knock). Each ends before 0.42 s. 1.5 s, 8.2 dB from the nearest sample (Impact) | 18 Body & Voice drums |
| Breath Chant (built) | A sung "oo" and "ah" on one pitch from a glottal pulse through moving formants, with breath. As built: one voice on C3 (Voices), 512 cycles in 3.91 s, made to loop: the buzz's harmonics falling 9 dB an octave through four formants that move from "oo" to "ah" and back once a loop, resting on each; a vibrato of about 5 Hz and ±11 to ±16 cents, a slow wander and a little shimmer; softly driven; breath through the same formants, kept under 3.6 kHz, 17 dB down. 6.3 dB from the nearest sample (Analog Strings) | 18 Babble, Syllable Chant and others |

## What it costs

About 20 generator functions. Most tables are 30–60 lines each, and the samples are longer,
like Phase B's. Samples are built when first used (`buildFactorySample`, tens of milliseconds
each, away from the audio thread) and cached, so the plug-in file barely grows. One new check:
each table and sample measures apart from every existing one, as Phase B was checked.

## Order

Build them before the pack that first needs each, not all at once. Pack 1 needs Tape Loop.
Pack 4 needs Rubber and Rubber Squeak. The rest wait for their packs.
