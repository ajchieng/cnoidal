# Design note: about 10 new wavetables and 10 new samples, made in code

Written 2026-12-31 for decision 5 of `docs/presets-500-plan.md`, which the owner approved. Each
table and sample is built just before the pack that first needs it.

**Built so far:** Tape Loop (2027-01-01, for pack 1); Mains Hum (2027-01-02, for pack 7: 192,000
frames, 196 cycles of 49 Hz, on G1, the key nearest 50 Hz mains). The check is `CnoidalTool material`
**Built so far:** Tape Loop (2027-01-01, for pack 1); Undertones, Tube Air, Body Hits and Breath
Chant (2027-01-02, for pack 18, Body & Voice). The check is `CnoidalTool material`
**Built so far:** Tape Loop (2027-01-01, for pack 1); Bird Chirps, Frog and Insect and Engine (2027-01-02, for pack 20, on its branch). The check is `CnoidalTool material`
(test `material-apart`): every sample not listed in `Tests/reference/pre-plan-material.txt`
keeps 4 dB from every other factory sample, and every sample made to loop is a multiple of 32
frames long, so each reduced copy the oscillator plays high halves it evenly (Tape Loop is
93,952 frames, 256 cycles 0.3 cents under C3). Tables are held to it too: each table not listed
keeps 4 dB from every other table, heard as its frames' harmonics at C3 (one patch, carried alike
by every pack that builds a table). Rubber and Rubber Squeak (2027-01-02, for pack 4): Rubber is
4.81 dB from Soliton Train, its nearest; Rubber Squeak, 0.5 s on E5, is 13.2 dB from Choir Aah.
**Built so far:** Tape Loop (2027-01-01, for pack 1) and Just Stack (2027-01-02, for pack 8). The check is `CnoidalTool material`
(test `material-apart`): every sample not listed in `Tests/reference/pre-plan-material.txt`
keeps 4 dB from every other factory sample, and every sample made to loop is a multiple of 32
frames long, so each reduced copy the oscillator plays high halves it evenly (Tape Loop is
93,952 frames, 256 cycles 0.3 cents under C3). Tables are measured too: every table not listed
there keeps 4 dB from every other factory table, each heard as its frames' harmonics at C3.
93,952 frames, 256 cycles 0.3 cents under C3). Fuzz Stack (2027-01-02, for pack 9) is the
first new table built; with it `material` measures tables too: each is heard as its frames'
harmonics at C3, summed over the whole table, in the same 24 bands, and a new table keeps 4 dB
from every other table. As built, Fuzz Stack is 4.97 dB from Soliton Train, its nearest.
**Built so far:** Tape Loop (2027-01-01, for pack 1); Periodic Noise and Modem (2027-01-02, for
pack 11). The check is `CnoidalTool material`
(test `material-apart`): every sample not listed in `Tests/reference/pre-plan-material.txt`
keeps 4 dB from every other factory sample, and every sample made to loop is a multiple of 32
frames long, so each reduced copy the oscillator plays high halves it evenly (Tape Loop is
93,952 frames, 256 cycles 0.3 cents under C3). Tables are held to the same 4 dB from every
other table, each heard as its frames' harmonics at C3 in the same 24 bands.
**Built so far:** Tape Loop (2027-01-01, for pack 1); Soft 4-bit (2027-01-02, for pack 12, in the
Chip category: 48 frames, 7.8 dB from its nearest table, Phase Distortion). The check is
`CnoidalTool material` (test `material-apart`): every sample not listed in
`Tests/reference/pre-plan-material.txt` keeps 4 dB from every other factory sample, and every
sample made to loop is a multiple of 32 frames long, so each reduced copy the oscillator plays
high halves it evenly (Tape Loop is 93,952 frames, 256 cycles 0.3 cents under C3). Every table not
listed there keeps 4 dB from every other table, each heard as its frames' harmonics at C3 summed
in the same 24 bands.

**Jawari Buzz** (2027-01-02, for pack 15) is a table of 64 frames in the Spectral group: a root
and octave that stay full under a band of upper partials that blooms from a nearly plain tone at
the start to a full buzz at the end, its centre climbing from the 8th harmonic to about the 20th,
with moving notches from the point of contact, partials shared between neighbouring harmonics as a
stiff wire's run sharp, the 3rd to 6th harmonics kept low, and a roll-off above the 26th harmonic
so it does not fizz. `material`, with the table half the table-building packs share, puts it
4.80 dB from its nearest factory table, Neuro, and 5.71 dB from Wobble.
**Built so far:** Tape Loop (2027-01-01, for pack 1); Plate Modes and Spring Tank (2027-01-02, for
pack 17, Resonant Bodies). The check is `CnoidalTool material`
(test `material-apart`): every sample not listed in `Tests/reference/pre-plan-material.txt`
keeps 4 dB from every other factory sample, and every sample made to loop is a multiple of 32
frames long, so each reduced copy the oscillator plays high halves it evenly (Tape Loop is
93,952 frames, 256 cycles 0.3 cents under C3). It measures tables too: every table not listed
there keeps 4 dB from every other factory table, each heard as its frames' harmonics at C3 in the
same bands (one change, carried alike by every pack that builds a table).
93,952 frames, 256 cycles 0.3 cents under C3). Tables are measured too (2027-01-02): every table
not in the list keeps 4 dB from every other table, heard as its frames' harmonics at C3 summed into
the same 24 bands. Gloss Saw (2027-01-02, for pack 19) is 5.4 dB from its nearest, Strings.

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
| Plate Modes (built) | Inharmonic modes of a struck plate (ratios from a square plate's modes) over a soft fundamental. As built: Spectral, 48 frames; harmonic 1 a plain body, the modes (m, n) on harmonics m² + n² (2, 5, 8, 10, 13 ...) up to 160, the lowest never under about two thirds of the body; along the table the strike moves from the centre (only the modes odd both ways) to near a corner (all of them) and the plate brightens; 14.4 dB from the nearest table (Even Bloom) | 17 Resonant Bodies; 7 |
| Tube Air | Odd harmonics of a closed tube with breath noise in the upper partials | 17; 18 |
| Plate Modes | Inharmonic modes of a struck plate (ratios from a square plate's modes) over a soft fundamental | 17 Resonant Bodies; 7 |
| Tube Air (built) | Odd harmonics of a closed tube with breath noise in the upper partials. As built: a firm root, the 2nd at about −11 dB for body, odd harmonics that climb along the table as it is blown harder, and from the 9th harmonic up a bed of every harmonic at a level and phase drawn afresh for each frame, peaking near the 22nd, so a moving position shifts like air. 48 frames, 10.0 dB from the nearest table (Analog Square) | 17; 18 |
| Jawari Buzz | A string-and-bridge buzz: rich, slightly inharmonic upper partials that bloom across frames over a full root | 15 Buzzing Drone, Hex Drone |
| Just Stack (built) | Root, 5:4, 3:2 and 7:4 in one cycle, frames adding 9:8 and 11:8: a just chord on one key. As built: 48 frames (Spectral); the played note and its octave as the root, no third harmonic, then the chord two octaves up as harmonics 4 to 7, each a soft tone with partials of its own; 9 comes in over the first half of the table and 11 over the second, and the partials brighten a little. 10.9 dB from the nearest older table (Gauss Pulse) | 16 one-key just chords; 8 one-key dub chords |
| Fuzz Stack | Hard-clipped saw and square blends with a smooth low end: density for a wall | 9 Wall of Fuzz |
| Just Stack | Root, 5:4, 3:2 and 7:4 in one cycle, frames adding 9:8 and 11:8: a just chord on one key | 16 one-key just chords; 8 one-key dub chords |
| Fuzz Stack (built) | Hard-clipped saw and square blends with a smooth low end: density for a wall. As built: 64 frames in Analog, a saw leaning into a square with a saw an octave up stacked on it, clipped 1.3 to 13 times over along the table; a clean root and octave added after the clipper; the clipped partials lifted towards the middle and falling away steeply above the 26th | 9 Wall of Fuzz |
| Gloss Saw | A saw whose top is softened and lifted in alternating bands, bright without fizz at 3–8 kHz | 19 Gloss Pop; 13 Mirrorball |
| Gloss Saw (built) | A saw whose top is softened and lifted in alternating bands, bright without fizz at 3–8 kHz. As built: 48 frames; a gentle slope from the 12th harmonic (the 24th by the last frame), and octave-wide bands lifted on the root's octaves and dipped between them (the 3rd harmonic about 25 dB under the root), moving a tenth of an octave up along the table; root and octave whole | 19 Gloss Pop; 13 Mirrorball |

## Samples (10)

| Sample | What it is | For |
|---|---|---|
| Spring Tank | A spring reverb's boing and drip, from a dispersive all-pass chain struck by a click | 8 Spring Chord, Spring Crash, Spring Bass; 17 Spring Coil |
| Mains Hum (built) | 50 Hz hum and its harmonics with slow drift, buzz and a little crackle (loops; the key sets the base). As built: G1 (49 Hz, the key nearest 50 Hz), 4.0 s, a transformer's drone at the line and twice it, a rectifier's buzz 8 dB down whose level and brightness move with the load, the line wandering about 3 cents, six crackles a loop | 20 Mains Hum; 7 Factory Floor, Power Surge |
| Spring Tank (built) | A spring reverb's boing and drip, from a dispersive all-pass chain struck by a click. As built: Cinematic, one-shot on C4, 2.5 s; two springs (one to each ear), each 84 stretched all-passes (K 6, a −0.62) in a loop of 37 or 43.5 ms that sways a little; drips fall from about 3 kHz to the bass over some 40 ms and lengthen each pass; 100 Hz to 4.5 kHz; 20 dB down in a third of a second, 60 dB in about 1.4 s; 11.0 dB from the nearest sample (Deep Drone) | 8 Spring Chord, Spring Crash, Spring Bass; 17 Spring Coil |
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
