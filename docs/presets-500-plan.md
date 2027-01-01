# Plan: 500 new factory presets, in 20 packs, in territory the bank does not cover

Written 2026-12-31. A plan, not a build: nothing here is in the code yet.

## What was asked, and what "distinct" means here

The ask: 500 new presets that sound very different from the 510 on `main`. Look at more niche
genres and kinds of sound, cover everything, sort them into packs, and use the research
already done.

The research (`reports/Synth factory preset banks.md` and
`research_notes/Synth factory preset banks/`) already gives the hip-hop and R&B micro-scenes
in depth. It covers trap, drill, plugg, rage, jerk, phonk, Brazilian funk, Jersey club,
Detroit, amapiano and alt-R&B, with their recipes, tempos and voicings. It also shows that
the marketplace under-serves these scenes. It says much less about the rest of the musical
map. This plan uses the research for its six hip-hop-adjacent packs and widens out for the
other fourteen.

A second ask came later the same day: sounds with short attacks and releases, "solid" and
not washed out, especially pads, that still sound interesting and high quality. That is now a
rule for all 500 (see [Solid by default](#solid-by-default-quick-to-speak-quick-to-stop-close-and-still-interesting)).
A third followed: every sound polished, never thin, plasticky or cheap (see
[Polished](#polished-full-finished-never-thin-or-plasticky)).
**"Distinct" is taken to mean three separate things, each checked:**

1. **New territory.** Each sound fills a role in a scene or a kind of sound that no current
   sound covers. Today's 510 cluster in six places: hip-hop and R&B pads and chords, lo-fi
   wear, cinematic and ambient beds, trance, synthwave and supersaw, house, techno, DnB and
   dubstep basses, and bells with arps. Every pack below names what the bank already has
   nearby, so the overlap is visible.
2. **A different part of the engine.** The bank leans hard on a few habits. 444 of 510 sounds
   use a wavetable, 390 use reverb, 212 use LP 12 and 131 use the plain Sine table. Large
   parts of the engine go unheard: 13 of the 24 rack effects are used by no sound on `main`,
   every warp mode is used by 4 sounds or fewer, and AM is used by 1 sound. Key tracking as a
   modulation source is used twice, and parallel filter routing twice. Each new sound leans
   on at least one part of the engine that 5 or fewer current sounds use, or fills a role no
   current sound plays. The "New because" column names which.
3. **Measured distance.** `similar` refuses near-copies under 2.5 dB. That is too loose for
   "very different", so new packs get a stricter gate against the old bank (see
   [How distinctness is checked](#how-distinctness-is-checked)). Where the measure cannot
   hear the difference, the audition page plays the new sound next to its nearest old one,
   and you decide.

## How the plan sits with work already planned

- **The 86-sound top-up** in the research report (Weight, Soft Focus, Worn Edges and five
  templates) is not counted here, and nothing here repeats it. Weight's slide subs and the
  templates fix measured faults: ASK's thin basses, the 30 ms glide habit, and ASK's starting
  points. **Recommendation: build Weight and the five templates first, as planned. Drop Soft
  Focus** (decided 2026-12-31), because it mostly refines territory the bank already has.
  **On 2027-01-01 you brought Soft Focus back** ("start soft focus after weight"), as its own
  pack after Weight, held to the solid, polish and novelty checks. **Fold Worn Edges' new
  parts into these packs**: the Tape, Lo-fi and Grains beds go to packs 1 and 11, the Stutter
  fills to 1 and 5, and the metal ticks for phonk melodies to 2.
- **The step-zero work in the research report** comes before any of this: merge the pending
  name rules, the notes and tags rewrite and the 13 effect reworks (`claude/fx-presets`), and
  add the six approved tags. The distinctness gate has to measure against the bank as it
  will really be.
- **The rules from the research report (R1–R18) all apply**, with two adjustments for genres
  that are not hip-hop:
  - R13 (dry core) holds everywhere, even in Dub Chambers and Wall of Fuzz. There, a short,
    low-feedback echo may stay at the default, but the throws, washes and big rooms come in
    on M2 or M4.
  - R3 (no genre word in a name) is widened to every scene named in this plan. The scenes go
    in notes and tags.
- **The owner's standing rules apply to every pack:**
  - No real-instrument names, notes or categories unless the sound is built on a matching
    sample and sounds like it. So the 500 add no Keys, Strings or Brass sounds.
  - Drums named kick, snare, tom or crash are built on those drum samples (marked "on the
    Kick sample" and so on).
  - No baked-in tunes: arps and sequences are rhythmic gestures over the held notes.
  - Crackle comes from the Crackle noise, never from the Vinyl sample.
  - Nothing is called an "808".
  - **Sounds of a kind you dropped before are marked ⚑.** There are 22: 20 genre stab chords
    or chord loops (you dropped most of these in Club & Heavy and asked to be consulted before
    more were written), and 2 rolling-16ths basses (you dropped Rolling Sixteenths in Low
    End). Approve them, or I turn them into pads and plucks.

## Solid by default: quick to speak, quick to stop, close, and still interesting

Added 2026-12-31, after you asked for sounds that are "more solid" and don't have long attacks
and releases, and said most pad presets are "wayyy too washed out".

**The current bank shows the problem.** Measured on `main` with `survey`, which renders one
held note of each sound. "Speaks" is the time to half its loudest level; "rings" is the time
after the key is let go until it falls 60 dB, reverb and echo included.
- **Pads:** median attack 0.6 s, release 1.7 s, reverb at 35 % with a 4 s decay. Rendered,
  they take a median 0.49 s to speak and ring for 3.5 s.
- **Only 3 of the 80 pads** speak within 60 ms and stop within 1.5 s: Quick Wax Pad, Tremolo
  Wax Pad and Warm Saw Pad, the quick ones you asked for on 2026-12-30.
- **Other categories ring on through their effects:** leads for a median 1.9 s, arps 2.1 s,
  sequences 1.9 s, vocals 3.4 s, textures 5.1 s.

**The rule for all 500.** Each sound is measured at its saved settings, with M3 and M4 at zero,
and must meet these limits:

| Category | Speaks within | Stops within | Also | Bank today |
|---|---|---|---|---|
| Pad, Vocal | 60 ms | 1.5 s | holds while the key is down (last quarter second within 6 dB of the loudest) | 3 of 80; 2 of 17 |
| Chords, Lead, Arp, Sequence | 20 ms | 1.5 s | | 24 of 40, 19 of 60, 9 of 27, 12 of 30 |
| Pluck | 10 ms | 1.2 s | | 41 of 49 |
| Bells | 10 ms | 2.5 s | | 12 of 30 |
| Bass | 10 ms | 0.8 s | | 72 of 74 |
| Texture | 150 ms | 2.5 s | holds while the key is down | 1 of 24 |
| Drums, FX, Cinematic | no limit: a riser or a tail is the gesture | | | |

**How the settings get there** (a guide; the render is what is checked):
- **Attack:** amp attack 15 ms or less on pads and vocals. Any softness at the start comes from
  a filter envelope or a short attack curve, not a slow fade-in.
- **Release:** 0.2–0.5 s on pads and chords, and under 0.3 s on leads.
- **Reverb:** 12 % mix or less, decay 1.8 s or less, pre-delay 20–60 ms, low cut 150 Hz or more.
- **Delay:** 15 % mix or less, feedback 35 % or less.
- **Pads:** mono below 200 Hz (Stereo MONO BELOW), and no detune beating below C3.

**Length and space belong to the player, not the preset.**
- **M3 (TIME)** lengthens attack and release, and **M4 (SPACE)** adds reverb and echo. Both are
  solid at zero.
- A swell, where a sound has one, comes from aftertouch or the mod wheel, so it happens only
  when you push for it.
- R9's macro sweep also checks that the sound stays usable at full M3 and full M4.

**Where the interest comes from, once it isn't a slow fade or a big reverb.** These are the
tools the plan's pads, chords and held sounds use:
1. **A consonant at the start.** A 5–20 ms transient, then a held body: a noise click, a pitch
   blip, an FM index burst, or the Transient effect. The sound speaks like a word, not a fade.
2. **Motion inside the note.** Wavetable position moved by a synced LFO or by S1 and S2,
   moving FM index, PWM, Formant and Vowel movement, comb and phaser filters, and slow beating
   between oscillators above C3.
3. **Density without wash.** Hyper and dimension, chorus at a moderate mix, unison width only
   above 200 Hz, and saturation (Tape, Tube) with Multiband for a forward, finished sound.
4. **Rhythm.** Tremolo, S1 gates and filter steps synced at a quarter note to a bar, so the
   movement sits in the groove instead of smearing it.
5. **The player's hands.** Velocity sets brightness and the attack transient, aftertouch the
   swell, vibrato or filter, and the mod wheel the movement.
6. **Small, early space.** A short room (0.4–0.8 s) with pre-delay, or the Stereo effect's
   width, in place of a hall.

**Quality checks that come with it:**
- QUALITY 2x, with no aliasing in the top octave (checked at C6).
- No click at note-off: release at least 20 ms.
- Even level and tone from C1 to C6.
- Clarity of 0.9 or more in `survey` (pads today run from 0.57 to 1.00).

**What changed in the 500 to meet it.** Forty-eight concepts were rewritten, in 15 of the 20 packs.
Twenty-two were in Dub Chambers and Wall of Fuzz, which leaned most on echo and reverb. The rest
were long rings, long echoes, slow swells and freezes that held on after the key was let go. In Wall
of Fuzz, the wall now comes from density, and its two swells (Backward Swell, Crescendo
Chords) became Reverse Pop (the reverse gesture squeezed into 80 ms) and Push Chords (the
crescendo comes from aftertouch). Fog Bank became Cellar Pad, and Crash Wash became Crash Bed.
Speaker Push lost its 80 ms swell and now pushes with the Transient effect. Every one of the
plan's 51 pads now has to pass the table above. Today, 3 of the bank's 80 do. The shipped
sounds stay as they are (decision 7).

## Polished: full, finished, never thin or plasticky

Added 2026-12-31, after you asked for sounds that are "really polished" and said to steer away
from "thin, plasticy sounds that sound really low quality". It goes with the solid rule. Solid
says when a sound starts and stops, and polished says what it is made of.

**What makes a synth sound thin, plasticky or cheap, and what the plan does instead:**

| Fault | What you hear | Usual cause | What the plan does instead |
|---|---|---|---|
| Thin | Small and nasal, with no weight | One bare oscillator; nothing between 100 and 500 Hz; a filter opened bright with nothing under it | A body layer (a sine, triangle or soft wave at the root or an octave down) under the character layer; filter key tracking, so low notes stay round and high notes don't turn shrill |
| Plasticky | Too perfect, frozen, toy-like | Every voice and every note identical; the tone frozen for the whole note; bare digital waves with no saturation | Per-voice drift (a smooth random LFO, about ±2–4 cents and a little cutoff); a random change of brightness on each note; the tone moving inside the note; light Tape or Tube saturation |
| Cheap | Harsh, fizzy, cheesy | Aliasing; fizz at 3–8 kHz; a resonant quack with nothing around it; a fast, wobbly chorus; a boxy hump at 300–800 Hz; stereo that vanishes in mono | QUALITY 2x; a soft top cut where it fizzes; slow, moderate chorus; a small dip in the boxy band; stereo checked in mono |

**Pure is not thin.** The pure, dry pads you asked for on 2026-12-30 stay pure: sine and
triangle layers at the root, octave and fifth, with gentle tape warmth and drift. They are
pure in tone and full in body.

**Character sits on top of a full sound.** Lo-fi, chip waves, bit-crushing, nasal formants
and cold pulse waves are textures laid over a body, never the whole sound. The crush or the
4-bit stepping goes on the upper layer, and the low end stays clean and round. Console Era, the
coldwave sounds in Concrete & Steel and Grime & Garage's eskibeat sounds were rewritten that
way. Plastic Pop became **Gloss Pop**: hyperpop's bright sheen with weight under it. Seventeen
sounds were rebuilt for this, and five of them renamed: Toy Square (now Candy Square), Tiny
Ping (Candy Ping), Plastic Clap (Tuned Clap), Tinny Stab (Frantic Stab) and Plastic Chords
(Sheen Chords).

**The finishing chain every melodic sound gets,** unless its brief says why not:
1. Per-voice drift, and a random change of brightness on each note.
2. Light saturation (Tape or Tube at low drive) for density.
3. Velocity to brightness and level.
4. A small dip in the boxy band (about 250–400 Hz) where it helps, and a soft top cut.
5. A mono low end, with width only above 200 Hz.

This chain overlaps the polish recipe being trialled on 10 shipped pads and chords (the
preset-polish worktree). When you give your verdict on that trial, the parts you prefer become
the chain's defaults, and the parts you reject come out of it.

**Measured before anyone listens.** The prerequisites session builds these into `check`. Its
thresholds come from the shipped bank and your past keep and drop verdicts, and you see the
numbers before any check is allowed to fail the build. **Decided 2026-12-31:** you approved the
proposed limits, so every check below fails the build for a new sound. Basses skip only "not
identical twice", because a sub should hit the same way every time. Shipped sounds are only
reported.
- **Body:** enough energy at 100–500 Hz in pads, chords, basses and vocals.
- **Moving tone:** the tone changes between the start and the end of a held note. Today 82 of
  the bank's 435 tonal sounds stay within 3 % from start to end (`survey`'s start and end
  centres).
- **Not identical twice:** the same note played twice comes out slightly different.
- **No harsh fizz:** the 3–8 kHz bands do not stand above the 0.5–2 kHz bands.
- **Mono-compatible:** the mono sum loses no more than about 3 dB.
- **No bare single oscillator** unless the brief names it a deliberate pure role.
- **Listening:** the audition page gets a "thin / plastic" verdict next to "too close", and it
  counts as a drop.

## The 20 packs at a glance

| # | Pack (working title) | Scenes and kinds of sound | Leans on |
|---|---|---|---|
| 1 | Slowed Down | chopped & screwed, Memphis haze, cloud rap, vaporwave, mallsoft, witch house, slowed + reverb, lo-fi house, bedroom pop | Pitch, Tape, Spectral, Rotary; granular reverse and stretch |
| 2 | Blown Out | drift phonk, Brazilian funk (mandelão, bruxaria), rage's distorted side, jerk, digicore | Rectify, Sine Fold, Wavefold, Multiband, Transient, Shifter |
| 3 | Knock & Shuffle | amapiano, gqom, afro house, kwaito, kuduro, singeli, Afrobeats, alté | FM index blips, Transient, comb, Notch, Phaser filter, Tremolo |
| 4 | Club Rap & Footwork | Jersey, Baltimore and Philly club, footwork, juke, ghettotech, Miami bass, bounce, crunk, hyphy | Stutter, Transient, Random, Peak, Formant, S1 patterns |
| 5 | Rave Science | breakbeat hardcore, jungle, darkcore, happy hardcore, gabber, frenchcore, breakcore, forest and hi-tech psytrance | PWM warp, Hyper, Pitch, Flanger, Phaser, Stutter, staged drive |
| 6 | Grime & Garage | grime, eskibeat, 2-step, speed garage, bassline, UK funky, wave, future garage, deep 140 | Vowel, Formant, pitch-drop squares, Pitch Bend source, Grains |
| 7 | Concrete & Steel | industrial, EBM, hard techno, schranz, noise, coldwave, darkwave, post-punk | Shifter, Resonator, RM, AM, Notch, Comb −, Blue and Digital noise |
| 8 | Dub Chambers | roots dub, steppers, dub techno, ambient dub, minimal and hypnotic techno | one-key chords, delay as an instrument, Resonator spring, Filter, Stereo |
| 9 | Wall of Fuzz | shoegaze, blackgaze, dream pop, post-rock, slowcore, doom and drone metal, noise pop | density from drive and Hyper, Tremolo, Pitch, Resonator; reverb only on M4 |
| 10 | Tape Workshop | radiophonic workshop, musique concrète, tape music, early computer music, kosmische, Berlin school, space-age library | RM, AM, Shifter, Grains freeze, Key source, Seq 2, Env 3–4 |
| 11 | Microsound | glitch, clicks & cuts, lowercase, IDM, granular microsound, data noise | 5–20 ms grains, Stutter, Lo-fi jitter, Random, Quantize warp, Bitwise |
| 12 | Console Era | 16-bit FM consoles, PC FM cards, handheld wave channel, home-computer chip, trackers, demoscene, early PCM | FM 1-1/2-1/3-1, Quantize warp, 1/64 arps, Lo-fi rate, Sync + RM |
| 13 | Mirrorball | disco, Italo, hi-NRG, eurobeat, freestyle, boogie, electro-funk, filter house, nu-disco, city pop, future funk | Filter effect, Flanger, Phaser, Rotary, Vowel follow, arp + legato |
| 14 | Latin Pulse | reggaeton & dembow, Latin trap, digital dancehall, moombahton, cumbia digital, guaracha, soca | Tremolo, comb squeals, aftertouch to pitch, S1 cross-rhythms |
| 15 | Drone & Ornament | synth roles in desi hip-hop, Bollywood, Arabic pop and mahraganat, raï, Turkish arabesk, Persian pop, Ethio-groove | Resonator, comb buzz, quarter-tone wheel, MPE bends, odd meters |
| 16 | Between the Keys | just intonation, harmonic series, xenharmonic, minimalism, new age, environmental music, spectral music | oscillators tuned in cents (one-key just chords), beating, parallel-filter panning |
| 17 | Resonant Bodies | objects and materials (plates, tubes, glass, springs, wire, clay), sound sculpture | Resonator, Comb +/−, Peak, Morph, impulse and noise excitation |
| 18 | Body & Voice | beatbox, body percussion, throat and overtone roles, ASMR, sound poetry, chant, metal growl and scream roles | Vowel effect, Formant, S1 and Random to vowels, Key source |
| 19 | Gloss Pop | hyperpop, bubblegum bass, glitchcore, nightcore, maximal K-pop, anime-pop | FM pitch-chirp percussion, Pitch up + formant, Shifter, Multiband |
| 20 | Creatures & Machines | birds, frogs, insects, whales, howls; engines you can play, hum, Geiger, telephone and modem tones, interface sounds | AM, Random, wheel as speed, formant glides |

**Categories across the 500:**

| Category | Today on `main` | Added | Then |
|---|---|---|---|
| Lead | 60 | 72 | 132 |
| Bass | 74 | 64 | 138 |
| Drums | 26 | 57 | 83 |
| FX | 26 | 52 | 78 |
| Pad | 80 | 51 | 131 |
| Sequence | 30 | 47 | 77 |
| Pluck | 49 | 45 | 94 |
| Texture | 24 | 42 | 66 |
| Chords | 40 | 29 | 69 |
| Vocal | 17 | 21 | 38 |
| Bells | 30 | 11 | 41 |
| Arp | 27 | 9 | 36 |
| Cinematic | 18 | 0 | 18 |
| Keys, Strings, Brass | 4 | 0 | 4 |
| Templates | 5 | 0 | 5 |
| **All** | **510** | **500** | **1,010** |

No new categories are needed. Drums more than triples, because most of the new scenes are
defined by their percussion. Cinematic gains nothing, because the bank already leans that way.
Bells and Arp gain little, because Struck & Bells and Motion & Arps already fill them.

## The packs

Each table row is one sound: name, category, what it is, and why it is new. The "New
because" column names the part of the engine it leans on that 5 or fewer current sounds use,
or the role the bank lacks. Names follow R1–R4 and were checked against the 510 names on
`main` and against each other. They are working names, to be checked again when each pack's
brief is written.

### 1. Slowed Down (25)

**Scenes:** chopped & screwed, Memphis haze, cloud rap, vaporwave and mallsoft, witch house,
slowed + reverb edits, lo-fi house, bedroom pop.
**Already in the bank nearby:** Dust and the Hip-Hop & R&B wax pads wear a sound out. None of
them drags it, slurs it or smears it. No sound on `main` uses the Pitch, Tape, Spectral or
Rotary effects.
**Split:** Pad 5, Chords 3, Lead 3, Bass 3, Vocal 3, Texture 3, Sequence 2, FX 2, Bells 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Treacle Pad | Pad | Warm chord that speaks at once, then sags: the Pitch effect's long grains drag a copy an octave down beneath it. M1 drag | Pitch effect pitch-down; nothing in the bank is dragged |
| Atrium Pad | Pad | Bright digital pad, close and immediate, its top smeared by Spectral blur; the far-off mall echo is on M4 | Spectral effect; set pre-delay (388 of 390 reverbs keep 10 ms) |
| Rewound Pad | Pad | Warm granular pad whose grains run backwards (reverse 100 %, scan −0.5), while the note itself starts at once and stops clean | granular reverse scan |
| Lounge Fog | Pad | Soft square pad through a slow Rotary, Tape age and chorus | Rotary effect |
| Mirage Pad | Pad | Pad whose top shimmers a fifth up (Pitch +7 at 25 %) smeared by Spectral blur | Pitch shimmer into blur |
| Molasses Chords | Chords | Short 7th-chord comp whose tape slows under each chord (Tape wow, pitch sag) | Tape effect; per-chord pitch sag |
| Fogged Chords | Chords | FM 9th chords smeared by Spectral BLUR on M2, tape age on M3 | Spectral blur on chords |
| Dim Room Chords | Chords | Lo-fi house chord: Morph 24 at band-pass, Lo-fi at 11 kHz with jitter, short release | Lo-fi effect; Morph 24 (1 use) |
| Freeze Line | Lead | Sine lead that freezes into a held spectrum under aftertouch, then thaws | Spectral FREEZE on aftertouch |
| Slow Whine | Lead | Triangle whine that falls in semitone steps while held (Pitch feedback) | Pitch effect feedback stepping |
| Gauze Lead | Lead | Saw-triangle lead trailed by its own grains (Grains, 1/8 sync, spray) | Grains effect |
| Heavy Lid Bass | Bass | Round low saw with a grainy octave-down shadow from the Pitch effect | Pitch effect as a sub-octave |
| Warped Floor | Bass | Mono sub held steady while a saw layer above wanders by a slow random LFO; Tape age | random pitch on one layer only |
| Mud Slide | Bass | Legato bass with 300 ms slides that drag, Tape age bump | slides 10× the bank's 30 ms median |
| Slurred Ooh | Vocal | Choir Ooh sample pitched −12 with the formant dropped further: the slowed-voice role | formant moved against pitch |
| Slow Speech | Vocal | Pitched-down saw through the Vowel effect, S1 stepping vowels: drawn-out syllables | Vowel effect stepped by S1 |
| Swallowed Voice | Vocal | Vocal Mist sample through a closed Formant filter, as if sung under a blanket | Formant filter (4 uses) |
| Hex Drone | Texture | Choir Aah stretched by granular scan 0.05 and ring-shifted 7 Hz: cold, wavering | Shifter effect |
| Stretched Breath | Texture | Breath sample frozen in long grains, −7 semitones, drifting | granular freeze on Breath (2 uses) |
| Atrium Air | Texture | Air sample in a short bright room with Spectral tilt; M4 opens it into the empty hall | Spectral tilt |
| Skip Loop | Sequence | Held chord sliced by Stutter into repeating 1/16 slices; M1 chance, M2 decay | Stutter effect |
| Wobbling Steps | Sequence | S1-gated triangle chord with Tape wow at full: a warped tape loop | Tape + S1 gate |
| Fast Forward | FX | Chipmunk climb: Pitch feedback climbing in steps to silence | Pitch feedback climbing |
| Signal Melt | FX | A held note melts: Spectral SHIFT glides down 12 semitones as BLUR rises | Spectral shift glide |
| Sunken Bell | Bells | Soft bell with a pitched-down copy a 12th below, wobbling on tape | Pitch + Tape on a bell |

### 2. Blown Out (25)

**Scenes:** drift phonk, Memphis-revival phonk, Brazilian funk (mandelão, bruxaria,
automotivo), rage's distorted side, jerk, digicore.
**Already in the bank nearby:** Rage Lead, Rage Chords, Clipped Sub and Crushed Boom. The
bank's drive is mostly Tube, Tape and Soft Clip: Rectify is used once, Sine Fold twice,
Wavefold 3 times and Multiband 3 times. No sound uses Transient or Shifter. The research names
the "harsh camp" (clipped subs, metallic hits, blown-out mixes) as under-served.
**Split:** Lead 5, Bass 4, Pluck 4, Drums 4, Chords 2, FX 3, Vocal 1, Sequence 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Needle Squeal | Lead | Piercing high sine with a fast upward blip, hard clipped: the bruxaria squeal | register above C6; Hard Clip on a blip |
| Fried Lead | Lead | Detuned saw stack wavefolded then bitcrushed; stab tails fall a semitone | Wavefold; per-note pitch fall |
| Flip Lead | Lead | Formant-square lead with a 15 ms pitch flick into each note and no glide: the hard-tuned flip of jerk | pitch flick envelope + Formant |
| Sprayed Lead | Lead | Pulse lead through Grains with heavy spray and Stutter: notes splinter | Grains + Stutter |
| Wail Lead | Lead | Whooping lead: square LFO on pitch ±3 semitones at 1/8, hard clipped (the transition siren, played as a line) | LFO pitch whoop |
| Cone Rattle | Bass | Sub so overdriven the speaker seems to rattle: Rectify on a sine, Transient attack up | Rectify; Transient |
| Hammer Sub | Bass | Very short tuned sub (250 ms) with Transient attack and Sine Fold: the clipped knock of mandelão | Transient; Sine Fold |
| Gravel Bass | Bass | Saw bass through Downsample and Ladder HP24 over a clean DIRECT sub | Ladder HP24 (1 use) |
| Smoke Bass | Bass | Legato drift bass with 120 ms slides, Tape saturation and Multiband | Multiband on a bass |
| Clank Tone | Pluck | Two detuned pulses through BP 24, 90 ms decay, Rectify: the clanging metal tone of phonk melodies | Rectify; BP 24 (3 uses) |
| Rust Tone | Pluck | The same role, darker: ring-modulated squares through Ladder BP12 and Bitcrush | RM; Ladder BP12 (2 uses) |
| Spark Tone | Pluck | Brittle FM blip (7:2) through Shifter +40 Hz: the high melody tone of Brazilian funk | Shifter |
| Bent Can | Pluck | Hollow clanky tone that drops 2 semitones over 60 ms on each hit, bitcrushed | pitch drop per hit |
| Clipped Kick | Drums | Kick sample hard-clipped toward a square, Transient sustain cut | on the Kick sample; Transient |
| Crushed Clap | Drums | Clap sample at 6 bits through Multiband | Multiband on a drum |
| Glass Knock | Drums | Glass Hit sample down 7 semitones with Transient: the bottle-on-door hit of funk carioca | Glass Hit as a drum |
| Burst Hat | Drums | Closed Hat sample through Downsample, a 1/32 Stutter roll on M1 | Closed Hat (1 use); Stutter |
| Shred Chords | Chords | Blown-out minor chord: Hyper 7 voices into Hard Clip into Multiband, short ⚑ | Multiband on chords |
| Static Chords | Chords | Chord with a 4-bit, 6 kHz top over a clean low end, gated by a square Tremolo at 1/16 ⚑ | Tremolo square gating |
| Blackout Drop | FX | Everything dives an octave and crushes to silence over one bar, for the mute before a drop | Pitch + bit ramp |
| Blare Burst | FX | Air-horn role: detuned square stack with a pitch fall, clipped, repeated three times by Stutter | Stutter repeats |
| Engine Rev | FX | Car-culture rev: saw rising with the wheel, Rectify and drive (drift phonk's car samples) | wheel as engine speed |
| Chipmunk Shout | Vocal | Choir Ehh up 12 with formants up, short and hard clipped: the pitched-up chant | Choir Ehh (1 use); formant up |
| Choke Pattern | Sequence | Clank tone in accented 16ths with chokes (S1 levels); the held key sets the pitch | S1 as accents and chokes |
| Crusher Roll | Sequence | Held note rolling in 1/16 triplets that crush harder as they roll (S2 to bits) | Seq 2 (10 uses) to Lo-fi bits |

### 3. Knock & Shuffle (25)

**Scenes:** amapiano and private-school styles, gqom, afro house, kwaito, kuduro, singeli,
Afrobeats and alté (their synth roles; guitars, marimbas and keys need real samples).
**Already in the bank nearby:** no FM knock basses. Weight adds three, and the knocks here
differ from them in register, envelope, glide or drive. There are no tuned tom patterns beyond
Giant Toms and Deep Tom, and no shaker patterns.
**Split:** Bass 6, Pluck 4, Drums 4, Pad 3, Lead 3, Sequence 3, Chords 1, FX 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Ping Knock | Bass | FM bass, modulator two octaves up, index gone in 8 ms, +10 semitone blip: the bright-topped knock | FM index envelope + pitch blip |
| Soft Knock | Bass | The same family in the private-school style: triangle body, rounded blip, 400 ms, unclipped | slow knock |
| Gliding Knock | Bass | Knock in Legato, 60 ms glide on overlaps only, so a line can slur between knocks | a knock that glides |
| Gravel Knock | Bass | Knock with Transient attack up and soft clip: the harder Afro-tech version | Transient |
| Round Thud | Bass | Kwaito's slow, round, dry bass: sine plus square through Ladder LP12 | Ladder LP12 (1 use) |
| Broken Sub | Bass | Sub gated in a broken 3+3+2 by S1, so the bass is the rhythm (gqom) | S1 gating a sub |
| Bright Knock | Pluck | The knock voiced high (C4–C6) as a melodic pluck | knock in the lead register |
| Dry Tick | Pluck | Short woody tick from a noise-excited comb, key tracked, for syncopated top lines | Comb + key track |
| Lilting Pluck | Pluck | Quick pluck with a 10 ms upward scoop and wide chorus, for interlocking top lines | pitch scoop |
| Frantic Stab | Pluck | Singeli's frantic bright synth: a high pulse over a sine an octave down, very short, only the top downsampled | Downsample on a pluck |
| Deep Pitch Tom | Drums | Tom Low sample down 5 semitones with a long pitch drop, for gqom tom patterns | on the Tom Low sample; pitch drop |
| Bent Tom | Drums | Tom High sample whose pitch drop deepens with velocity | velocity to pitch depth |
| Grain Shaker | Drums | Shaker sample in tiny sprayed grains, so every hit shakes differently | granular Shaker (1 use) |
| Room Clap | Drums | Clap sample in a short room (0.4 s, 25 ms pre-delay) with Transient | set pre-delay; Transient |
| Ochre Pad | Pad | Deep warm afro-house pad that speaks at once, a Phaser-type filter turning slowly through it | Phaser filter (1 use) |
| Shimmer Veil | Pad | Airy pad for sus chords: a dry core with Pitch +12 at 15 % on top, no reverb wash | Pitch shimmer |
| Humid Pad | Pad | Dark gqom drone pad, minor and low, a Notch filter drifting slowly | Notch filter (1 use) |
| Nasal Cry | Lead | Bright nasal lead with formant and delayed vibrato, for kuduro call phrases | delayed vibrato (Env to LFO depth) |
| Morphing Call | Lead | MPE lead whose slide moves a Morph 12 from low-pass to band-pass | Morph 12 (1 use) + MPE slide |
| Swing Wail | Lead | Square lead with vibrato synced to 1/8 triplets | triplet-synced vibrato |
| Shaker Pattern | Sequence | Noise through BP 24 gated by S1 in swung 16ths; the held key tunes the band | S1-gated noise |
| Knock Walk | Sequence | A knock stepping root–octave–fifth per note (S1 per-note mode) from the held key | per-note S1 on a knock |
| Comb Talk | Sequence | A drum-like comb tone whose pitch S1 bends each step: a talking pattern | S1 to comb pitch |
| Swaying Chords | Chords | Soft FM 7th chords auto-panning through Tremolo (stereo 100 %) at 1/8 | Tremolo auto-pan |
| Rolling Rise | FX | Tom-like hits rolling faster and rising (S1 ratchets, pitch ramp): the log-roll build | ratchet + pitch ramp |

### 4. Club Rap & Footwork (25)

**Scenes:** Jersey, Baltimore and Philly club, footwork and juke, ghettotech, Miami bass,
New Orleans bounce, crunk, hyphy.
**Already in the bank nearby:** Drums & Lab's kit and Hat Roll. The bank has no single-pitch
kick-bass, no squeak, no vocal-shout hit and no Miami-bass boom.
**Split:** Drums 7, Bass 5, Sequence 4, FX 3, Lead 3, Vocal 2, Chords 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| One Pitch Boom | Bass | Kick-bass played on one pitch: Kick sample plus sine, short pitch drop, 600 ms tail | the single-pitch kick-bass role |
| Trunk Rattler | Bass | Sub that holds as long as the key does, with a slow 2-semitone drop over 1.5 s, for long booms under fast drums; it stops clean on release | long pitch-drop envelope |
| Hop Sub | Bass | Short sub that flicks up an octave on hard hits | velocity to an octave flick |
| Wobbly Slap | Bass | Square bass through a Formant filter wobbling at 1/16: the hyphy slap | Formant filter on a bass |
| Stutter Sub | Bass | Sub retriggered in 1/16 triplets by S1 with chance: footwork's skittering low end | S1 chance |
| Spring Squeak | Drums | Synthesized rubbery squeak (FM chirp up and down through BP 24): the squeak that fills gaps between kicks | a squeak made by synthesis |
| Choppy Kick | Drums | Kick sample cut to 120 ms, Transient up, for fast kick patterns | on the Kick sample; Transient |
| Snap Stack | Drums | Clap sample, a noise burst and a 3 ms doubling, for bounce and crunk | layered snap |
| Skitter Tom | Drums | Tom High sample, very short, its pitch random ±2 per hit | Random source to pitch |
| Crack Clap | Drums | Bright clap with a Peak-filter boost at 2 kHz | Peak filter (1 use) |
| Fast Hat | Drums | Open Hat sample choked at 80 ms, up 3 semitones: ghettotech's hat | Open Hat sample choke |
| Hollow Rim | Drums | Rim sample through a comb tuned to the key: a rim with a pitch | Comb on a rim |
| Skeleton Kick | Sequence | Held note plays a kick-bass (Kick sample plus sine) on the 1st, 5th, 9th, 12th and 15th sixteenths | on the Kick sample; S1 gate pattern |
| Triplet Hats | Sequence | Noise hats in 1/8 triplets with S2 accents | S2 accents |
| Chop Rhythm | Sequence | A formant tone chopped by Stutter in 1/16 with repeats: the chopped-voice rhythm | Stutter + formant |
| Clap Roll | Sequence | Claps rolling from 1/16 to 1/32 as the wheel rises | wheel to ratchet |
| Scratch Cut | FX | Scratch gesture: noise and saw with a fast pitch wobble, short | a synthesized scratch |
| Trill Call | FX | Two-tone whistle trill (square LFO on pitch at 30 Hz) for bounce and hyphy | audio-rate pitch trill |
| Rewind Spin | FX | Spin-back: pitch races up and down, with Tape | two-way pitch ramp |
| Comb Squeal | Lead | Rubbery high lead through a screaming comb filter with pitch-up scoops | comb filter as a lead |
| Bleat Lead | Lead | Nasal, bleating lead (9 Hz amp tremolo plus formant) for footwork's chopped melodic stabs | fast tremolo + formant |
| Chirp Lead | Lead | Each note starts with a −12 semitone chirp in 25 ms: the Miami-bass zap | chirp attack |
| Hey Hit | Vocal | Synthesized shout: noise plus formant 'eh', fast fall; the crowd-shout role with no sample | formant shout |
| Chant Stack | Vocal | Choir Aah sample, short, stacked with Pitch +7 and Hyper: the shouted chant | Pitch effect +7 stack |
| Menace Stab | Chords | Dark minor stab, saw and square, short, falling in pitch on release ⚑ | pitch fall on release |

### 5. Rave Science (25)

**Scenes:** breakbeat hardcore, jungle and darkcore, happy hardcore, gabber, frenchcore,
speedcore, breakcore, forest and dark psytrance, hi-tech psy.
**Already in the bank nearby:** Hardstyle Lead, Screamer, Rave Drive, Reese Engine, Mirror
Reese, Hardcore Stab, Psy Squelch and the acid sounds. PWM warp is used 4 times and Hyper 7.
The bank has no diving PWM stack, no distorted tonal kick and no psy-style twisted lead.
**Split:** Lead 5, Bass 5, Drums 4, FX 4, Sequence 3, Chords 2, Pad 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Vacuum Dive | Lead | Detuned PWM saw stack that dives an octave at note-on and climbs back: the rave dive | PWM warp + pitch dive + Hyper |
| Grinding Sweep | Lead | Detuned pulses whose PWM and filter sweep together on M1: the darkcore grinder | PWM and filter on one macro |
| Glee Lead | Lead | Sugary square-saw lead, fast vibrato, Pitch +12 layered: happy hardcore | Pitch effect octave layer |
| Knotted Lead | Lead | Psy lead that twists: comb pitch stepped by S1, FM feedback | S1 to comb pitch |
| Zip Lead | Lead | 1/32 pitch-zipping lead (S2 steps ±12) for hi-tech psy fills | S2 pitch steps at 1/32 |
| Time Stretch Bass | Bass | Reese through the Pitch effect's short grains: the metallic stretch of jungle | Pitch grain artefacts |
| Sub Dive | Bass | Jungle sub: mono sine that dives an octave as it is let go, gone within half a second | pitch fall on release |
| Rolling Triplet | Bass | Psy rolling bass in 1/16 triplets (S1), tight low-pass | triplet roll |
| Distorted Tail | Bass | A hardcore kick's tail as a playable bass: distorted sine, pitch drop, Rectify and Hard Clip | Rectify on a sub tail |
| Shredded Sub | Bass | Sub cut up by Stutter at 1/32, dropping on repeats | Stutter on a bass |
| Hammer Kick | Drums | Kick sample driven through Tube then Hard Clip, long distorted tail | on the Kick sample; staged drive |
| Screaming Kick | Drums | Kick Punch sample with a resonant Ladder sweep on the tail: the tonal frenchcore kick | on the Kick Punch sample (1 use) |
| Break Snare | Drums | Snare Crack sample up 3 semitones with Transient: the bright jungle snare | on Snare Crack (1 use) |
| Chopped Crash | Drums | Crash sample chopped by Stutter on M1 | on the Crash sample; Stutter |
| Warp Riser | FX | Noise and detuned PWM rising together through a Phaser sweep | Phaser effect sweep |
| Buffer Mash | FX | Breakcore buffer scramble: Grains FREEZE and Stutter | Grains freeze |
| Spiral Zap | FX | A zap that spirals as its LFO speeds up | LFO rate under an envelope |
| Tear Down | FX | Full-spectrum fall with Shifter feedback, for breakdowns | Shifter feedback |
| Choppy Gate | Sequence | Held chord gated by S1 in a two-step break with S2 accents | S1 + S2 |
| Squelch Run | Sequence | Psy 1/16 squelch: Ladder BP12 resonance stepped by S1 | Ladder BP12 (2 uses) |
| Speed Gate | Sequence | 1/32 square Tremolo gate: speedcore texture | Tremolo at 1/32 |
| Shadow Stab | Chords | Dark minor-9 stab, Pitch −12 at 30 %, hard clipped ⚑ | octave-down stab |
| Sugar Rush Chords | Chords | Bright major stab with Pitch +12 layered and a fast filter envelope ⚑ | octave-up stab |
| Afterglow Pad | Pad | Detuned PWM pad that speaks at once, a slow Flanger moving through it: the 90s breakdown pad without the wash | Flanger (7 uses) + PWM |
| FM Fog | Pad | Dark FM-feedback drone pad with a slow sample-and-hold filter | FM self-feedback; S&H |

### 6. Grime & Garage (25)

**Scenes:** grime and eskibeat, sino-grime, UK garage and 2-step, speed garage, bassline,
UK funky, wave, future garage, deep 140.
**Already in the bank nearby:** Garage Donk, the reeses, Wobble Bass, Riddim Square and Square
Snap. Two Step Chord was dropped. The bank has no icy pitch-dropping square, no talking bass
and no pitched chop lead.
**Split:** Bass 7, Pluck 4, Lead 3, Drums 3, Chords 2, Vocal 2, Pad 2, Sequence 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Ice Square Bass | Bass | Square bass over a sine sub, both dropping an octave in 40 ms on each note: eskibeat's low end | pitch-drop square |
| Sub Low | Bass | Pure sine with a one-octave dive from note-on: grime's sub drop as a playable note | sine with an octave dive |
| Talking Low | Bass | Saw bass through the Vowel effect, the vowel moved per note by S1: bassline's talking wobble | Vowel effect on a bass |
| Gargle Bass | Bass | Speed garage's warped bass: detuned saws through a Formant filter swept at 1/8 dotted | Formant filter sweep |
| Skippy Sub | Bass | UK funky's short round sub with swung ghost notes (S1 levels) | S1 swing gate |
| Deep Pressure | Bass | Deep 140: a nearly pure sub with a slow one-bar amp wobble | one-bar amp wobble |
| Whisper Reese | Bass | Soft reese for wave: detuned triangles, slow phase, gentle | triangle reese |
| Ice Click | Pluck | Glassy square pluck with a pitch drop and a 1/16 dotted echo | pitch-drop pluck |
| Lacquer Pluck | Pluck | Bright FM pluck with an upward scoop, for sino-grime lines | scoop-up pluck |
| Bumpy Pluck | Pluck | 2-step pluck with Transient and a 1/8 triplet shuffle echo | Transient |
| Snap Glass | Pluck | Very short, very bright FM tick for grime's melodic rhythm | FM 7-1 (2 uses) |
| Cold Lead | Lead | Square lead with a soft sine body, doubled by Pitch +12 at 20 %, ping-pong | Pitch octave double |
| Pitched Chop Lead | Lead | Future garage's pitched vocal-chop lead, by synthesis: formant tone, Stutter, Pitch smear | formant + Stutter |
| Rubber Lead | Lead | Rubbery square lead with 30 ms glide; the pitch bend also opens the filter | Pitch Bend as a source (1 use) |
| Metal Clank | Drums | Short clank from the Bowed Metal sample's attack plus RM: grime's metal percussion | Bowed Metal as a hit |
| Pitched Snare | Drums | Snare sample up a fourth, short gated room: the 2-step snare | on the Snare sample; set pre-delay |
| Shuffle Hat | Drums | Closed-hat role whose decay opens with velocity, swung | velocity to decay |
| Shuffle Chords | Chords | Short minor-7 stab with a swung 1/8 triplet echo ⚑ | triplet echo |
| Velvet Stab | Chords | Soft 9th stab for UK funky and speed garage, with a Phaser ⚑ | Phaser effect |
| Cut Syllable | Vocal | Synth chop gestures: a formant tone that jumps vowel each note (S1 per note) | per-note vowel jumps |
| Breath Chop | Vocal | Breath sample sliced short and pitched, for future-garage breaths | Breath sample chops |
| Sodium Pad | Pad | Murky streetlight pad: a Morph 24 band-pass sweeping slowly | Morph 24 sweep |
| Drizzle Pad | Pad | Damp pad with a granular drizzle trailing on top (Grains, noise) | Grains effect on a pad |
| Skip Step Gate | Sequence | Held chord gated in a 2-step skip (S1) with S2 accents | S1 + S2 |
| Chance Chop | Sequence | Formant chord chopped by Stutter at 50 % chance, so every bar skips differently | Stutter chance |

### 7. Concrete & Steel (25)

**Scenes:** industrial, EBM, industrial and hard techno, schranz, power electronics and noise,
coldwave, darkwave, post-punk, minimal wave.
**Already in the bank nearby:** Metal Fog, Cold Steel, Shivering Ring and Clang Bass. No sound
uses Shifter or Resonator, RM is used 4 times and AM once. The bank has no noise wall and no
coldwave leads.
**Split:** Drums 5, Bass 4, Texture 4, Lead 4, Pad 3, Sequence 3, FX 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Machine Bass | Bass | EBM bass for 16ths: dry saw through Ladder LP24, accent every 4th step ⚑ (you dropped a rolling-16ths bass before) | S1 accents |
| Steel Sub | Bass | Hard-techno rumble: sub with a short, dark, gated reverb tail (0.6 s, cut below 200 Hz) that stops with the note, distorted | gated rumble; no bass uses reverb (0 of 74) |
| Cold Bass | Bass | Coldwave bass: a pulse over a sine sub, deep chorus above 200 Hz, plucky | chorus on a bass |
| Grinder | Bass | Ring-modulated saw bass, inharmonic grind | RM bass |
| Anvil | Drums | Hammer on an anvil: FM 7-2, Bowed Metal attack, Resonator | Resonator |
| Girder Hit | Drums | Struck girder: Metal Scrape sample into a low Comb −, long ring | Comb − (2 uses) |
| Rumble Kick | Drums | Kick sample feeding a distorted, low-passed reverb rumble | on the Kick sample; rumble chain |
| Clatter | Drums | A pile of metal falling: dense, short granular Metal Scrape | granular metal |
| Piston | Drums | Pneumatic piston: noise burst through a Notch, hiss falling | Notch filter |
| Noise Wall | Texture | Harsh-noise wall: brown and blue noise through Rectify and Multiband, mutating by random LFO | Blue noise (3 uses), Rectify |
| Factory Floor | Texture | Machinery bed: S1-gated metal noises at 1/8 through the Shifter | Shifter |
| Cooling Tower | Texture | Huge resonant hum with slow beating (sines 0.3 Hz apart) and wind | beating sines |
| Wire Feedback | Texture | Controlled feedback squeal: FM self-feedback into the Resonator; the wheel brings the howl | Resonator feedback |
| Frost Line | Lead | Chorused, slightly detuned pulse lead with a body layer and Tape: coldwave and post-punk | chorused pulse lead |
| Sneer Lead | Lead | Distorted square through Ladder HP24: the snarling synth-punk lead | Ladder HP24 |
| Mourning Line | Lead | Dark detuned saw lead through a Flanger: darkwave | Flanger lead |
| Clang Lead | Lead | Lead through Shifter +13 Hz, so its harmonics clang | Shifter shift mode |
| Rust Pad | Pad | Cold darkwave pad with a resonant comb sheen | comb on a pad |
| Bunker | Pad | Low, oppressive pad of brown noise and saw drone, a Notch sweeping | Brown noise (5 uses) |
| Dead Channel | Pad | A pad that is mostly static: digital noise through a Formant filter, minor drone | Digital noise (2 uses) |
| Assembly Line | Sequence | Metal clanks in a 1/16 S1 pattern with S2 pitch scatter: the schranz loop | S1 + S2 on metal |
| Rivet Gun | Sequence | 1/32 metallic ratchet bursts | ratchets |
| Tom March | Sequence | Toms (Tom Low sample, pitch per step by S1) marching in 8ths: the post-punk drum-machine role | on the Tom Low sample; S1 pitch |
| Power Surge | FX | Electrical surge: an AM buzz rising through Rectify, then cut | AM (1 use) |
| Metal Slam | FX | A bunker door slam: Impact sample, Resonator, long dark reverb with 50 ms pre-delay | Resonator on an impact |

### 8. Dub Chambers (25)

**Scenes:** roots dub, steppers, dubwise, dub techno, ambient dub, minimal and hypnotic techno.
**Already in the bank nearby:** Deep House Chord, Deep Stab and Late Night Chords. Delay is in
154 sounds, but none uses its feedback as the instrument. No sound plays a chord from one key.
The Filter effect is used twice and Resonator never. Dub Siren was dropped, so there are no
sirens here. Each sound starts dry or with one short echo; the long throws and runaway
feedback are on M2 and the big spaces on M4, so the dub is played, not baked in.
**Split:** Chords 6, Bass 4, FX 4, Pad 3, Texture 3, Sequence 3, Pluck 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| One Key Minor | Chords | One key plays a minor 7th (oscillators at 0, +3, +7, +10 semitones) through a dark Filter effect and a short echo ⚑ | one-key chord |
| Echo Chord | Chords | One-key minor 9 into a 3/16 delay at 20 % with low feedback; M2 opens the feedback to 95 % for throws ⚑ | delay feedback as the instrument |
| Darkening Stab | Chords | One-key chord with three quick echoes that get darker and wider as they repeat ⚑ | delay tone moved by an envelope |
| Chamber Chord | Chords | One-key chord, dry and immediate, a Filter effect sweep on M1; the plate-like reverb (40 ms pre-delay) is on M4 ⚑ | Filter effect on a chord |
| Spring Chord | Chords | Short chord into a short-decay Resonator: a spring-tank boing on every hit ⚑ | Resonator as a spring |
| Hypnotic Stab | Chords | One-key sus chord, Filter cutoff moved by an LFO three bars long ⚑ | very slow synced LFO |
| Speaker Push | Bass | Near-pure sub that hits at once, then the Transient effect's sustain pushes it forward: the push of a sound system | Transient on a sub |
| Wooden Low | Bass | Woody round bass: triangle, LP 12 at 100 % key track, so every note is equally muffled; Tape age | full key tracking |
| Echo Sub | Bass | Sub with one short dotted-1/16 echo above 300 Hz only | delay on a bass |
| Low Chamber | Bass | Digital dubwise bass, square and sine, through a slow Phaser effect | Phaser effect on a bass |
| Delay Throw | FX | One hit thrown into runaway, filtered feedback: the dub throw | feedback throw |
| Spring Crash | FX | Kicked spring tank: noise burst into a long Resonator and reverb | Resonator crash |
| Tape Echo Dive | FX | A held note whose delay time sweeps, so the echoes dive in pitch | delay time under an envelope |
| Echo Shot | FX | A snap into ping-pong delay with the Shifter after it, so each repeat rises | effect order: delay then Shifter |
| Cellar Pad | Pad | Dub-techno pad that speaks at once; a slow Filter effect does the moving, the echo is on M4 | Filter effect as the motion |
| Smoke Room | Pad | Ambient-dub pad: Tape wow and hiss, chorus, very soft | Tape hiss |
| Basement Air | Pad | Dark minimal pad, mono below 200 Hz and wide above (Stereo effect) | Stereo effect |
| Hiss Bed | Texture | Tape hiss and a quiet hum, the hiss following the playing | Tape hiss bed |
| Drip Echo | Texture | Random-pitched water drips into short 1/8 echoes | Random + delay |
| Echo Breath | Texture | Noise through a very short delay (1/64) at 70 % feedback: a breathing, comb-like bed, gone within a second of release | delay as a texture |
| Offbeat Chop | Sequence | One-key chord on the off-beats only (S1); short, low-feedback echoes fill the gaps | S1 off-beats |
| Stepping Echo | Sequence | A rim-like tick whose delay time S2 steps each bar | S2 to delay time |
| Hypnotic Tick | Sequence | One dry tick whose delay feedback (10–40 %) and filter S1 nudges per step: the minimal loop | S1 to delay feedback |
| Skank Chop | Pluck | Very short, bright, damped chord chop for the off-beat skank role | damped chord as a pluck |
| Ripple Pluck | Pluck | Pluck with two quick 1/16 echoes that each rise a little (Pitch effect after the delay) | effect order: delay then Pitch |

### 9. Wall of Fuzz (25)

**Scenes:** shoegaze, blackgaze, dream pop, post-rock, slowcore, doom and drone metal (their
synth roles), noise pop.
**Already in the bank nearby:** the bank's pads are clean and pure. Only 6 sounds are tagged
dirty and 11 gritty. No sound makes its weight from fuzz and density, shreds with tremolo or
doubles with the Pitch effect. **Here the wall comes from density, not reverb:** every sound
starts at once and stops clean, and the wash these genres are known for sits on M4.
**Split:** Pad 8, Lead 4, Chords 3, Bass 3, Texture 3, FX 2, Sequence 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Fuzz Wall | Pad | Saw pad driven into dark fuzz (Hard Clip) with Hyper doubling: a wall made of density, not reverb; the big reverb is on M4 | density instead of reverb |
| Glide Wall | Pad | Fuzzy chord whose pitch dips and wobbles like a bent tremolo arm (random LFO, Bend source) | random pitch wobble on a chord |
| Tremolo Shred | Pad | Dense fuzz pad under a fast stereo Tremolo (1/16), dry: blackgaze's tremolo-picked shimmer | Tremolo effect |
| Reverse Pop | Pad | The reverse-swell gesture squeezed into 80 ms: each chord pops in backwards, then holds solid | 80 ms reversed onset |
| Octave Grain | Pad | Pitch +12 doubling under grainy fuzz; the shimmer reverb is on M4, off by default | Pitch octave doubling |
| Feedback Halo | Pad | A held chord sets the Resonator ringing, gone within a second of release; the wheel lets it feed back | Resonator |
| Velvet Noise | Pad | Pink noise and a chord through Morph 24, Tape saturation: noise-pop warmth | Morph 24 |
| Monolith | Pad | Massive low drone pad: sub, Sine Fold, an octave down through the Pitch effect | Sine Fold on a pad |
| Endless Line | Lead | Infinite-sustain lead that speaks at once; pressing harder adds the 12th and fuzz (aftertouch to Rectify mix) | aftertouch to fuzz |
| Octave Fuzz | Lead | Octave-up fuzz lead: Rectify, then Tube | Rectify as octave fuzz |
| Howling Line | Lead | A lead that turns into a feedback howl as it is held (envelope to Resonator mix and the 12th); the howl stops when you let go | feedback that grows with the note |
| Dive Lead | Lead | Whammy-dive lead: the wheel bends the pitch down two octaves | wheel as a pitch dive |
| Blown Fifths | Chords | Root-and-fifth power chords in fuzz, short release (no guitar named) | fuzzed fifths |
| Sparkle Chords | Chords | Bright chorused chord with a Phaser: dream-pop sparkle | Phaser effect |
| Push Chords | Chords | The crescendo is yours: chords speak at once, and aftertouch pushes them louder, brighter and fuzzier | aftertouch swell instead of a baked one |
| Fuzz Floor | Bass | Fuzzed saw bass over a clean DIRECT sub, tone dark | fuzz over a clean sub |
| Tar Bass | Bass | Down-tuned drone bass: square sub, Sine Fold, slow vibrato | Sine Fold bass |
| Woolly Bass | Bass | Soft-clip fuzz bass, Tape saturation, low-pass: post-rock low end | soft fuzz |
| Muffled Show | Texture | A band heard from outside the venue: the wall through a closed Morph low-pass | muffled wall bed |
| Crash Bed | Texture | Crash sample stretched by granular into a held cymbal bed that speaks at once | granular Crash |
| Quiet Room | Texture | Quiet room tone that slowly feeds back on held notes | feedback bed |
| Howl Rise | FX | Rising feedback howl to a cut | feedback riser |
| Reverse Wall | FX | A one-bar reverse swell of the whole wall into silence | reversed wall |
| Tremolo Pulse | Sequence | Chord pulsing through a square Tremolo at 1/8 dotted | dotted Tremolo |
| Delay Cascade | Sequence | Single notes multiplied into a tight burst of 1/16 repeats (Grains sync after the delay) | Grains sync + delay |

### 10. Tape Workshop (25)

**Scenes:** radiophonic-workshop sounds, musique concrète, tape music, early computer music,
sine-tone composition, kosmische and Berlin school, space-age library music.
**Already in the bank nearby:** Motion & Arps. AM is used once, RM 4 times, the Key source
twice and Seq 2 by 10 sounds. The bank has no lab-oscillator voices and no tape-loop
instruments.
**Split:** Sequence 5, Lead 4, Texture 4, FX 4, Pad 3, Bass 3, Bells 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Test Tone Lead | Lead | A plain oscillator lead, slight glide, AM wobble on the wheel: the lab-oscillator voice | AM on the wheel |
| Ring Speech | Lead | Formant lead under ring modulation: the robotic workshop voice | RM + formant |
| Oscillator Sweep | Lead | Lead whose pitch Env 4 sweeps over 3 s | slow pitch-sweep envelope |
| Cluster Lead | Lead | Three sines a quarter-tone apart through Tape: a lead that is a small cluster | quarter-tone cluster |
| Highway Pulse | Sequence | Driving 8ths with S1 accents; the filter rises over 32 steps (S2) | S2 long filter drift |
| Fifth Run | Sequence | 16-step octave-and-fifth steps from the held key (S1), slow random filter: Berlin school | S1 pitch steps |
| Phase Loop | Sequence | Sequencers of 12 and 13 steps over one note: the pattern shifts against itself | two sequencer lengths phasing |
| Tape Loop | Sequence | Granular loop of a held chord (scan 1×, 1 s grains) with wow, like a spliced loop | granular loop |
| Punch Card | Sequence | A new random step each note at 1/16: early-computer data music | Random source |
| Splice Room | Texture | Concrète bed: Grains scatter whatever is played; the wheel FREEZEs it | Grains freeze on the wheel |
| Varispeed | Texture | A tape loop slowly speeding up and down (Pitch and Tape wow at extremes) | varispeed |
| Wandering Partials | Texture | Warm oscillator hum whose partials drift one by one | drifting partials |
| Spectral Bed | Texture | A chord smeared by Spectral blur and shifted slowly in semitones; the wheel freezes it | Spectral shift |
| Space Beacon | FX | Satellite beacon beep passing by (Doppler glide) | Doppler glide |
| Reel Snap | FX | Tape snapping off a reel: pitch race and slap | tape snap |
| Oscillator Swoop | FX | Swooping sine under RM: the lab swoop | RM swoop |
| Shortwave Tune | FX | Tuning across shortwave: heterodyne whistles (Shifter sweep and noise) | Shifter sweep |
| Shifted Bell | Bells | Bell through the Shifter, its partials going inharmonic as M1 rises | Shifter on a bell |
| Additive Chime | Bells | Chime from sine partials at non-integer ratios, each layer with its own decay (Env 3, Env 4) | Env 4 (4 uses) |
| Orbit Pad | Pad | Slowly orbiting pad: Stereo PAN moved by an LFO, a Phaser sweep | Stereo pan modulated |
| Valve Pad | Pad | Warm analogue-lab pad with a slow resonant Ladder LP12 sweep | Ladder LP12 |
| Wire Recording | Pad | A full pad as if from a wire recorder: Lo-fi at 6 kHz and Tape wow over an intact low-mid body | Lo-fi |
| Driving Eighths | Bass | Round, short bass for driving 8ths, through a ladder filter | motorik bass role |
| Key Split Bass | Bass | Split instrument: low keys play a bass, high keys a lab-oscillator lead (Key source to levels) | Key source split (2 uses) |
| Spring Bass | Bass | Bass with a short spring boing on the attack (Resonator) | Resonator on a bass |

### 11. Microsound (25)

**Scenes:** glitch, clicks & cuts, lowercase, IDM and braindance, granular microsound, data
noise.
**Already in the bank nearby:** Glitch Burst, Data Stream, Grain Sparks, Bubble Random and
Static Steps. The 24 granular sounds mostly use long grains. No sound uses Stutter or Lo-fi.
**Split:** Drums 5, Texture 4, Pluck 4, Sequence 4, FX 3, Pad 2, Lead 2, Bass 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Click Field | Texture | Sparse 5 ms grains of the Glass Hit sample: a field of tiny clicks | 5 ms grains |
| Hush Detail | Texture | Very quiet, detailed micro-bed of soft clicks and air | the lowercase role |
| Error Bed | Texture | Digital noise and Bitwise-table jitter: data errors as a bed | Bitwise table (1 use) |
| Dropout Bed | Texture | A bed with digital dropouts (Lo-fi jitter, random gaps of silence) | Lo-fi jitter + Random gates |
| Thump Click | Drums | A 30 ms sine thump plus a click: the glitch low hit made from almost nothing | micro thump |
| Sliced Snare | Drums | Snare sample cut to 40 ms and downsampled | on the Snare sample; Downsample |
| Static Hat | Drums | A 3 ms burst of digital noise through a high-pass | Digital noise |
| Bit Pop | Drums | A single pop reduced to steps by Quantize warp | Quantize warp (1 use) |
| Crumb | Drums | Tiny crumbly hit: a granular burst of the Fire sample | Fire sample (1 use) |
| Grain Pluck | Pluck | A pluck made of 15 ms grains, pitched | granular pluck |
| Ping Glitch | Pluck | FM ping with Stutter repeats on M1 | Stutter on a pluck |
| Quantized Drop | Pluck | A water-drop pluck reduced to steps by Quantize warp | Quantize warp |
| Bitwise Pluck | Pluck | Bitwise-table pluck with an envelope on position | Bitwise table |
| Odd Meter | Sequence | 7-step S1 against 16-step S2: clicks and pitched blips | odd sequencer lengths |
| Random Matrix | Sequence | Every step picks a random filter and pitch (Random source, S&H LFO) | Random source |
| Ratchet Glitch | Sequence | Ratchets that speed up and stutter: the IDM roll | ratchet + Stutter |
| Data Burst | Sequence | Bursts of pitched data noise in 1/32 groups | data bursts |
| System Crash | FX | Everything freezes (Grains freeze), then crumbles as the bits fall | Grains freeze + bits |
| Corrupt | FX | File-corruption gesture: Spectral blur with a rising bitcrush | Spectral + Bitcrush |
| Pixel Rain | FX | Falling quantized pitch blips | Quantize warp |
| Fine Grain Pad | Pad | Pad of tiny grains at very high density: smooth but alive | tiny-grain granular |
| Jitter Pad | Pad | Soft pad through Lo-fi JITTER: an unsteady clock makes it shimmer | Lo-fi jitter |
| Stutter Lead | Lead | Notes stutter at their start (Stutter at 1/64, 4 repeats) | Stutter on a lead |
| Fractal Lead | Lead | Fractal-table lead, a random position each note | Random to position |
| Bit Bass | Bass | Bass whose bits fall as you play harder, while its sub stays clean | velocity to Lo-fi bits |

### 12. Console Era (25)

**Scenes:** 16-bit FM consoles, PC FM sound cards, the 8-bit handheld wave channel,
home-computer chip, trackers and the demoscene, early PCM samplers.
**Already in the bank nearby:** 8-Bit Hero, Chip Lead, Bit Pluck, Pixel Pluck, Cartridge Run,
Bleep Lead and Twelve Bit Chords, all square and pulse chip sounds. The FM 1-1, 2-1 and 3-1
tables are used 1 to 5 times. The bank has no tracker techniques and no fast-arp chords.
Every sound here is the console's character finished like a modern record: chip waves layered
over a body, through Tape and a soft top cut, never the raw, thin chip.
**Split:** Lead 5, Bass 4, Arp 4, Drums 4, Pluck 3, FX 3, Bells 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Four Op Lead | Lead | Bright four-operator-style FM lead (FM 3-1 with feedback), delayed vibrato | FM 3-1 (1 use) |
| Tracker Lead | Lead | Square lead with tracker vibrato after 200 ms and a slide up into each note | delayed vibrato + slide-in |
| Wave Channel Lead | Lead | 4-bit custom-wave lead (Quantize warp on a soft table) | Quantize warp |
| Ring Sync Lead | Lead | Pulse with hard sync and ring mod through a resonant filter: home-computer chip | Sync warp + RM |
| Echo Channel Lead | Lead | Lead with a tracker-style echo channel: a quieter, detuned repeat an 1/8 later | echo-channel trick |
| Fast Arp Bass | Bass | Bass trilling root–octave at 1/64 (the tracker arpeggio) | 1/64 arp on a bass |
| Triangle Channel | Bass | Stepped 4-bit triangle bass (Quantize warp on Triangle) over a clean sine | Quantize warp |
| Noise Bass | Bass | Periodic-noise bass: the Noise Wave table pitched | Noise Wave (2 uses) |
| PCM Bass | Bass | Low-rate sampled bass (Lo-fi at 8 kHz) with its sub kept clean | Lo-fi rate |
| Instant Chord | Arp | A chord played as a 1/64 arp: the buzzing tracker chord | arp at 1/64 |
| Triad Trill | Arp | 1/32 up-down arp of a triad, square | 1/32 arp |
| Glass Cycle | Arp | FM bell arp in 1/16 triplets with an echo channel | FM arp |
| Scroll Arp | Arp | Fast arp through a Phaser effect: the demo-intro role | Phaser effect on an arp |
| Noise Crack | Drums | Noise-channel snare role: white noise with a pitch drop | noise-channel drum |
| Pitch Thump | Drums | Square thump with a steep pitch drop: the noise-channel low hit | square thump |
| Noise Tick | Drums | Short periodic-noise tick (digital noise) | Digital noise |
| PCM Clap | Drums | Clap sample at 6 kHz and 8 bits | Lo-fi on a drum |
| Two Op Pluck | Pluck | Clean two-operator FM pluck (2:1) | FM 2-1 |
| Pulse Ping | Pluck | Narrow 12.5 % pulse ping with a pitch blip | narrow PWM |
| Grit Pluck | Pluck | Kalimba sample at a low sample rate: the PCM-sampler pluck | Lo-fi on a sample |
| FM Chime | Bells | Console FM bell (ratio 3.5) with a tracker echo | non-integer FM ratio |
| Pixel Bell | Bells | Bell reduced to steps by Quantize warp | Quantize warp |
| Jump | FX | Rising square sweep: the jump gesture | game gesture |
| Pickup | FX | Bright two-step rising blip | game gesture |
| Hit Flash | FX | Damage hit: noise and a pitch dive | game gesture |

### 13. Mirrorball (25)

**Scenes:** disco, Italo disco, hi-NRG, eurobeat, freestyle, boogie, electro-funk, French filter
house, nu-disco, city pop and future funk.
**Already in the bank nearby:** Octave Push, Octave Runner, Funk Quack and Supersaw Stab. Filter
Disco was dropped. The Filter effect is used twice, Flanger 7 times and Phaser 10. This pack
is the most dance-leaning in the plan and the most at risk at audition, so it is placed last
but one.
**Split:** Bass 4, Sequence 4, Lead 4, Chords 3, Pad 3, Arp 3, Pluck 2, FX 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Octave Shuffle | Bass | 1/16 octave bass with off-beat accents: the hi-NRG engine ⚑ (rolling 16ths) | arp octave bass with accents |
| Pop Bass | Bass | Boogie square bass with a quick filter pop on hard notes | velocity to filter envelope |
| Wah Bass | Bass | Electro-funk bass through the Vowel effect following its own level (envelope wah) | Vowel FOLLOW |
| Bubble Bass | Bass | Round, bubbly sine-square bass with a fast pitch blip | pitch-blip bass |
| Filter Loop | Sequence | Chord loop pumping through a third filter (Filter effect) swept on M1: the filter-house role ⚑ | Filter effect |
| Strobe Steps | Sequence | Italo 1/16 steps through the held notes (S1 per note), slow Flanger | Flanger |
| Cosmic Pulse | Sequence | Space-disco fifths and octaves (S1) through a half-bar Phaser | Phaser effect |
| Ghost Gate | Sequence | Chord gated in a 16th pattern with ghost notes (S1 levels) | S1 levels |
| Mirror Stab | Chords | Bright 7th stab through a Flanger ⚑ | Flanger on a stab |
| City Night Chords | Chords | City-pop chord: glassy FM and soft saw, chorus, quick ⚑ | FM + saw blend |
| Sample Chop Chords | Chords | Chords that sound chopped from a record: Filter effect, Tape, Stutter at 1/8 ⚑ | Stutter + Filter effect |
| Vocoder Lead | Lead | Vocoder-band lead with moving formants | Vocoder Bands (1 use) |
| Spinning Lead | Lead | Lead through a fast Rotary: the spinning-speaker lead | Rotary |
| Glitter Lead | Lead | Bright saw and square an octave apart through a Phaser: eurobeat | Phaser lead |
| Space Glide | Lead | Space-disco sine-saw lead with a long glide and one short echo | long-glide lead |
| Mirrorball Pad | Pad | Glittering pad: Pitch +12 shimmer, Flanger, sparkle noise | Pitch + Flanger |
| Velour Pad | Pad | Plush disco pad (the string-machine role, no strings named) with a Phaser | Phaser effect |
| Satin Pad | Pad | Silky city-pop FM pad | FM pad |
| Mirror Arp | Arp | Up-down 1/16 arp with Flanger and ping-pong | Flanger on an arp |
| Gliding Arp | Arp | Arp that glides between its steps (Legato with the arpeggiator) | arp + legato glide |
| Glitter Run | Arp | Fast 1/32 arp of FM glints | 1/32 FM arp |
| Scratch Pluck | Pluck | Muted scratchy pluck (noise and a short pulse) for 16th rhythm parts | the muted-scratch role |
| Glint Pluck | Pluck | Snappy FM pluck with a pitch blip | FM pluck |
| Mirrorball Spin | FX | Sparkling rising sweep through Phaser and Flanger | Phaser + Flanger |
| Strobe Sweep | FX | Gated noise sweep, its gate speeding up to the drop | accelerating gate |

### 14. Latin Pulse (25)

**Scenes:** reggaeton and dembow, Latin trap, digital dancehall, moombahton, cumbia digital,
guaracha, soca.
**Already in the bank nearby:** nothing is tagged or described for these scenes. The bank has
no digital square riddim bass, no squealing moombahton lead and no 3+3+2 patterns.
**Split:** Bass 5, Pluck 4, Lead 4, Drums 4, Sequence 3, FX 2, Pad 2, Chords 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Digital Square Bass | Bass | Hollow digital square bass with a short decay: the one-key riddim bass of digital dancehall | the digital-riddim role |
| Pocket Boom | Bass | Short tuned sub-kick bass for the 3+3+2 dembow pattern | dembow low end |
| Rubbery Drop | Bass | Moombahton bass with a downward scoop on each note | pitch scoop down |
| Scoop Bass | Bass | Round bass scooping up 2 semitones into each note: the cumbia bass role | pitch scoop up |
| Bending Sub | Bass | Sub whose pitch dips under aftertouch | aftertouch to pitch |
| Sunny Pluck | Pluck | Bright, short reggaeton pluck with a pitch flick and one dotted-1/8 echo | flick + dotted echo |
| Squeak Pluck | Pluck | Rubbery squeaky pluck: comb and a pitch wobble (moombahton) | comb + pitch wobble |
| Nasal Pluck | Pluck | Nasal formant pluck for cumbia-digital riffs | formant pluck |
| Ringing Drop | Pluck | Round metallic drop with ringing partials, for soca's bright riffs | ringing partials |
| Carnival Lead | Lead | Bright detuned square lead, fast vibrato on the wheel: carnival riffs | the soca lead role |
| Flutter Lead | Lead | Lead fluttering through a 1/32 Tremolo: guaracha | Tremolo at 1/32 on a lead |
| Soft Square Lead | Lead | Soft square lead with chorus and slow vibrato: the cumbia-digital top line | the cumbia lead role |
| Talking Square | Lead | Square lead whose formant follows the mod wheel | wheel to formant |
| Tight Rim | Drums | Rim sample, tight, a little higher: for 3+3+2 | on the Rim sample |
| Crisp Clap | Drums | Clap sample with a short bright noise tail | layered clap |
| Metal Shell | Drums | Metallic shell hit (Tom High sample with RM) for soca and guaracha percussion | RM on a tom sample |
| Scraper | Drums | Scraping rasp: noise gated by a fast LFO through a band-pass (the scraper role) | the scraper role |
| Tresillo Pulse | Sequence | Held note pulsing 3+3+2 (S1) | S1 tresillo |
| Cross Rhythm | Sequence | Chord gated in a 3-2 cross-rhythm by S1 | S1 cross-rhythm |
| Shuffle Ticks | Sequence | Fast swung ticks (S1) for guaracha | swung ticks |
| Party Riser | FX | Bright noise riser through an accelerating Tremolo | accelerating Tremolo |
| Whoosh Stop | FX | Whoosh into a dead stop (Stutter) | Stutter stop |
| Sultry Pad | Pad | Warm, humid pad auto-panning slowly through Tremolo | Tremolo auto-pan |
| Night Plaza | Pad | Dark Latin-trap pad, filter on the wheel, Grains behind it | Grains effect |
| Romance Chords | Chords | Soft comping chord with a swung echo, for romantic reggaeton ⚑ | swung echo |

### 15. Drone & Ornament (25)

**Scenes:** the synth roles in desi hip-hop and Bollywood, Arabic pop and mahraganat, raï
electro, Turkish arabesk and psych, Persian pop, Ethio-groove, North African chaabi electro.
**How these are named:** by what they sound like, never by a culture or an instrument, with no
"exotic" words. The tradition goes in the notes.
**Already in the bank nearby:** drone textures exist. The bank has no buzzing jawari-style
drone, no sympathetic resonance, no quarter-tone inflection and no ornamented leads.
**Works today, without preset tuning:**
- The mod wheel lowers the pitch a quarter-tone (−50 cents), the way Arabic keyboards'
  quarter-tone switch does.
- MPE gives per-note bends.
- S1 gives odd meters.
- Presets will carry a tuning (decision 2), so six of these gain full scales.
**Split:** Lead 7, Texture 4, Pluck 4, Pad 3, Bass 2, Sequence 2, Drums 2, Vocal 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Quarter Wheel Lead | Lead | The wheel lowers the pitch a quarter-tone for maqam inflections; vibrato on aftertouch | wheel to −50 cents |
| Ornament Lead | Lead | Each note scoops in from a semitone below in 20 ms; delayed vibrato | grace-note scoop |
| Long Bend Lead | Lead | MPE lead with ±12 semitone per-note bend, for long slow slides | MPE bend of 12 |
| Shaking Lead | Lead | Wide, fast oscillating ornament under aftertouch (pitch LFO depth up to 2 semitones) | aftertouch to vibrato depth |
| Pinched Lead | Lead | Nasal, pinched lead (narrow PWM, formant 'e') for the shrill festive lead role | narrow PWM + formant |
| Wobble Tone Lead | Lead | Electric-keyboard-role lead, wide vibrato, slight drive, for Ethio-groove lines | the Ethio-groove role |
| Auto Wail | Lead | Bright, hard-tuned wailing lead, quarter-tone wheel, fast vibrato: the street-wedding lead | the mahraganat role |
| Buzzing Drone | Texture | Root and fifth with the bright buzz of a jawari bridge: noise-excited comb on a held fifth | comb buzz |
| Fifth Drone | Texture | Clean, steady root-and-fifth drone, brightness drifting slowly | one-key fifth |
| Tidal Drone | Texture | A drone that rises and falls within 4 dB, like breath (slow amp LFO, noise) | breathing drone |
| Heat Shimmer | Texture | Air with high partials wavering (Spectral) | Spectral on air |
| Snapping Twang | Pluck | Very bright, nasal, short pluck with a pitch flick, for one-note bhangra-style riffs | the bhangra riff role |
| Buzz Pluck | Pluck | A pluck with a buzzing comb edge | comb buzz pluck |
| Wooden Pluck | Pluck | Dark, woody, short pluck for maqam lines, with the quarter-tone wheel | wheel to −50 cents |
| Hammered Halo | Pluck | Bright hammered tone ringing a bank of sympathetic resonances (Resonator) that die within a second | Resonator |
| Sympathetic Ring | Pad | Whatever you play rings a bank of tuned resonances that die within a second of release (Resonator follows the keys) | Resonator following keys |
| Fourth Pad | Pad | Pad voiced in fourths, slow beating, modal | fourths voicing |
| Modal Pad | Pad | Pad with the quarter-tone wheel, for modal colour on chords | wheel to −50 cents on a pad |
| Drone Bass | Bass | Bass with a sustained fifth above it (oscillator 2 at +7) | one-key fifth bass |
| Quarter Bass | Bass | Bass with the quarter-tone wheel and short slides, for Arabic trap | wheel to −50 cents |
| Seven Beat | Sequence | Held note pulsing in 7/8 (2+2+3) from a 7-step S1 | 7-step sequencer |
| Nine Beat | Sequence | 9/8 (2+2+2+3) pulse | 9-step sequencer |
| Low Knock | Drums | Tom Low sample, short and round: the low hand-drum stroke role | on the Tom Low sample |
| Bright Tak | Drums | Rim sample, short and ringing: the high stroke role | on the Rim sample |
| Chant Drone | Vocal | Choir Ohh sample held as a drone, the vowel shifting slowly (Vowel effect) | Vowel effect on a drone |

### 16. Between the Keys (25)

**Scenes:** just intonation and the harmonic series, xenharmonic tunings (Bohlen-Pierce, 19
and 31 equal), minimalism, new age, environmental music, spectral music.
**Already in the bank nearby:** Pure Fifths, Prime Air and the Prime and Partial Scatter
tables. No sound tunes its oscillators to just ratios or plays a just chord from one key.
**Works today:** 20 of these 25 need no engine change. Oscillators tuned in cents give just
intervals inside one key (a 5:4 third is 386 cents, a 7:4 seventh 969). S1 can step pitch by
any number of cents. The five marked **(T)** need presets that carry a tuning.
**Split:** Pad 6, Texture 3, Bells 3, Lead 3, Chords 3, Pluck 3, Sequence 2, Arp 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Harmonic Stack | Pad | One key plays partials 4:5:6:7 (+386, +702, +969 cents): a pure just 7th chord | one-key just chord |
| Undertone Pad | Pad | A stack of undertones below the key: dark and hollow | undertone stack |
| Crystal Air | Pad | Breathy digital pad with sparkle that speaks at once and stays close: the new-age role without the wash | the new-age role |
| Comma Drift | Pad | Pad that drifts by a comma (22 cents) and back over 30 s (Env 4 to fine tune) | comma drift |
| Tritave Pad | Pad | (T) Bohlen-Pierce pad on odd harmonics (Odd Bloom table), 13 notes to the 3:1 | Bohlen-Pierce tuning |
| Seven Tone Pad | Pad | (T) Pad in 7 equal steps to the octave | 7-equal tuning |
| Septimal Drone | Texture | Root, 7:4 and 3:2: a beatless septimal drone | septimal drone |
| Beat Frequency | Texture | Two near-unison sines; the wheel sets the beat rate (0.5–8 Hz); parallel filters pan them apart | parallel-filter panning (2 uses) |
| Harmonic Wind | Texture | Noise through a Resonator set to a just chord: wind sounding a pure chord | Resonator chord |
| Partial Bell | Bells | Bell from harmonics 8–16, each fading in its own time (Env 3, Env 4) | Env 4 |
| Courtyard Tone | Bells | Soft, sparse, glassy FM tone with a short room: the environmental-music role | the environmental-music role |
| Spectral Chime | Bells | Chime on scattered partials (Partial Scatter, 1 use) that fade in order | Partial Scatter |
| Harmonized Breath | Lead | Breathy lead harmonised by Pitch +7 and −5 at low mix: the processed-horn role without the horn | Pitch harmoniser |
| Harmonic Leap | Lead | The wheel moves the lead up through its harmonics (Sine Octaves and Overtones positions) | harmonic leaps |
| Nineteen Lead | Lead | (T) Lead in 19 equal steps | 19-equal tuning |
| Just Major Chords | Chords | One key plays a pure 4:5:6 major triad: beatless, glassy | one-key just triad |
| Just Minor Chords | Chords | One key plays a pure 10:12:15 minor triad | one-key just triad |
| Neutral Third Chords | Chords | One key plays root, +350 and +702 cents: neither major nor minor | neutral third |
| Uneven Pluck | Pluck | (T) Bright metallic pluck in an uneven 7-note tuning | uneven 7-note tuning |
| Five Step Pluck | Pluck | (T) Pluck in 5 near-equal steps to the octave | 5-step tuning |
| Pure Pluck | Pluck | One key plays a pure 3:2 dyad, for drone figures | one-key just dyad |
| Drifting Pulse | Sequence | Two LFO-gated pulses, one synced and one free at 0.5 % off: they drift in and out of phase | free against synced LFO |
| Microstep Pattern | Sequence | S1 moves the pitch in 39-cent steps (31-equal) over a held note | S1 in cents |
| Overtone Climb | Arp | Arp climbing the held note's harmonic series (+1200, +1902, +2400, +2786 cents) | per-note harmonic steps |
| Spectral Arp | Arp | 1/16 arp through stepped Spectral SHIFT | Spectral shift steps |

### 17. Resonant Bodies (25)

**Scenes:** physical-modelling-style objects and materials (plates, tubes, glass, springs,
wire, clay, cardboard; never instruments), sound sculpture, installation sound.
**Already in the bank nearby:** Struck & Bells, Metal Tick, Wood Knock and Water Drop. Comb is
used by 6 sounds and Resonator by none. Peak, Notch, Morph and Phaser filters are used once
each.
**Split:** Pluck 6, Drums 4, Texture 4, Bells 3, Pad 3, Lead 2, FX 2, Bass 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Glass Rod | Pluck | Struck glass rod: high-Q comb, very pure | high-Q comb |
| Spring Coil | Pluck | Plucked spring: a comb whose pitch falls fast (the boing) | dispersive comb |
| Tense Wire | Pluck | Plucked fence wire: a bright comb ring with metallic beating, damped when the key is let go | long comb ring |
| Hollow Tube | Pluck | Struck hollow tube: fast-decaying, key-tracked comb | key-tracked comb |
| Ceramic Pluck | Pluck | Plucked ceramic tab: high and very short | ceramic tone |
| Ruler Twang | Pluck | A ruler twanged over a desk edge: the pitch rises as it shortens | rising pitch envelope |
| Clay Pot | Drums | Hollow ceramic pot: low Comb − and a short body | Comb − |
| Cardboard Box | Drums | Dull box thump: noise through a Peak filter at 180 Hz | Peak filter |
| Taut Membrane | Drums | Stretched skin: noise through a Morph filter sweeping down | Morph filter |
| Metal Bin | Drums | Struck rubbish bin: Bowed Metal attack into the Resonator | Resonator |
| Steel Plate | Bells | Large thin plate: impulse into the Resonator (fifth chord, about 2 s of ring) and a Peak filter | Resonator + Peak |
| Water Glass | Bells | A struck water glass: near-sine with slow beating between its partials | struck-glass role |
| Brake Drum | Bells | Struck car brake drum: Ring Metal table into the Resonator | Resonator on Ring Metal |
| Rain on Tin | Texture | Random drops on a tin roof: random-pitched impulses into the Resonator | Random + Resonator |
| Creaking Door | Texture | Slow creak: a comb swept by an LFO, with friction noise | swept comb |
| Aeolian Wire | Texture | Wind on a wire: noise into a high-Q comb, harmonics jumping | aeolian harmonics |
| Simmer | Texture | Bubbling liquid: granular Bubbles sample into the Resonator | Bubbles sample (1 use) |
| Resonant Room | Pad | Noise exciting a room of resonances tuned to the chord | Resonator chord pad |
| Rubbed Rim | Pad | Continuous rubbing of a metal rim: friction noise into a high-Q comb, wavering | friction excitation |
| Pulsing Plate | Pad | Plate resonances pulsing within a few dB under slow noise, speaking at once | plate pad |
| Bottle Blow | Lead | Blowing across a bottle: noise through a band-pass plus a sine, breathy | blown-bottle role |
| Whirled Tube | Lead | A spinning corrugated tube: the wheel's speed jumps the pitch up through harmonics | wheel to harmonics |
| Snapping Cable | FX | A cable snapping: impulse and long metallic dispersion | dispersion |
| Dropped Tray | FX | A metal tray dropped and spinning to rest (Resonator hits speeding up) | accelerating hits |
| Tank Bass | Bass | Bass with a water tank's short low ring: sine and a low comb, gone a quarter second after the note | comb on a bass |

### 18. Body & Voice (25)

**Scenes:** beatbox and vocal percussion, body percussion, throat and overtone singing roles,
whispering and ASMR, sound poetry, chant, the growl and scream roles of metal vocals, yodel.
**Already in the bank nearby:** Choir Aah and Ooh, Monks, Overtone Whistle, Robot Voice, Vowel
Morph and Formant Pad. No sound uses the Vowel effect, and the Formant filter is used 4 times.
**Split:** Vocal 10, Drums 5, Lead 3, Pad 3, Texture 2, FX 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Babble | Vocal | A random vowel each note (Vowel effect, Random): nonsense speech | Random to vowel |
| Syllable Chant | Vocal | S1 steps the vowels in rhythm over a held note | S1 to vowel |
| Growl Voice | Vocal | Death-growl role: formant 'o', noise, Rectify, low | growl role |
| Scream Voice | Vocal | Black-metal shriek role: formant 'e', noise, Hard Clip, high | scream role |
| Close Whisper | Vocal | Whisper sample very close and dry, ASMR-like, lightly following the key | Whisper (2 uses), dry |
| Nasal Hum | Vocal | Closed-mouth hum: a low nasal formant | nasal formant |
| Rasp Drone | Vocal | Kargyraa-like rasp: an undertone (sub −12 under AM) and formant | AM undertone |
| Yodel Flip | Vocal | The formant jumps as the pitch rises past a point (Key source to formant) | Key source |
| Talking Chords | Vocal | Chords that speak vowels (Vowel effect stepped by S1) | S1 to Vowel |
| Breath Rise | Vocal | A quick 'hah' breath that bends up through its formant | formant glide |
| Boom Lip | Drums | Beatbox 'b' low hit: lip-burst noise and a sine thump | beatbox role |
| Pff Snap | Drums | Beatbox 'pf': noise burst through a formant | beatbox role |
| Tss Hat | Drums | Beatbox 'ts': noise through a high-pass and a formant 's' | beatbox role |
| Click Tongue | Drums | Tongue click: a short comb ping | comb ping |
| Thigh Slap | Drums | Body-percussion slap: Clap sample pitched down and low-passed | body percussion |
| Crooned Line | Lead | Formant lead whose vibrato grows under aftertouch: a singer's line with no voice sample | aftertouch to vibrato |
| Falsetto Lead | Lead | High breathy formant lead with small random pitch cracks | Random cracks |
| Mouth Twang | Lead | The jaw-harp role: a formant sweeping over a buzzing drone | formant sweep |
| Humming Room | Pad | Many soft hums layered and detuned | layered hums |
| Vowel Tide | Pad | A pad travelling slowly through all the vowels (Vowel RATE slow) | Vowel effect |
| Whisper Cloud | Pad | Granular whispers as a pad | granular Whisper |
| Gasps | Texture | Scattered small gasps and breaths (random-triggered grains) | Random grains |
| Mouth Sounds | Texture | Soft, sparse ASMR-style mouth clicks and taps | ASMR role |
| Scream Rise | FX | A rising scream gesture | scream riser |
| Sigh | FX | A falling, sighing breath with a formant fall | formant fall |

### 19. Gloss Pop (25)

**Scenes:** hyperpop and bubblegum bass, glitchcore, digicore's soft side, nightcore, maximal
K-pop, anime-pop.
**Already in the bank nearby:** Hyper Glow and the supersaws. The bank has no rubbery
synthesized percussion, no pitched-up voices and no bright square plucks. Everything here is
glossy and bright, with weight under the sheen.
**Split:** Drums 5, Pluck 5, Lead 5, Bass 3, FX 3, Chords 2, Vocal 2.

| Name | Category | The sound | New because |
|---|---|---|---|
| Latex Snap | Drums | Rubber-glove snap: FM pitch-drop chirp and noise, wet and rubbery, with a low thump under it | FM chirp percussion |
| Bubble Pop | Drums | A popping bubble: sine with a fast upward chirp | upward chirp |
| Tuned Clap | Drums | Clap sample through a tuned comb, with a short room for body | comb on a clap |
| Metal Splash | Drums | Liquid metal splash: Shifter and a noise burst | Shifter on a hit |
| Rubber Thud | Drums | Bouncy rubber thud, pitch up then down | up-down pitch |
| Candy Square | Pluck | Bright square pluck with body: two detuned squares and a sine an octave down, through Tape, played high | the bright square role, finished |
| Candy Pluck | Pluck | Sugary bright FM pluck with Pitch +12 | Pitch octave on a pluck |
| Liquid Pluck | Pluck | Liquid metallic pluck bending down | bent metallic pluck |
| Gummy Pluck | Pluck | Rubbery pluck: a Formant filter snapping open | Formant snap |
| Candy Ping | Pluck | Bright ping with a sine body under it, wide above 300 Hz | wide ping |
| Stacked Saw Lead | Lead | Unison saw, saw an octave up and square two octaves up, with portamento | three-octave stack |
| Squeaky Lead | Lead | Pitched-up formant lead: nightcore | formant up |
| Glitch Lead | Lead | Random chance of stutter and pitch glitches each note (Random to Stutter chance) | Random to Stutter |
| Wobble Pop Lead | Lead | Exaggerated vibrato and bend | exaggerated vibrato |
| Shiny Line | Lead | Clean, bright sine-square with a tight glide | bright tight-glide lead |
| Elastic Bass | Bass | Bass that dips springily in pitch on each note | springy pitch dip |
| Crunch Sub | Bass | Sub with an octave-up crunch from Sine Fold: the hyperpop kick-bass | Sine Fold sub |
| Squishy Bass | Bass | Squishy formant bass | formant bass |
| Glossy Chords | Chords | Maximal bright chords with octave layers and Multiband ⚑ | Multiband on chords |
| Sheen Chords | Chords | Full chords with a metallic Shifter sheen on the top layer only ⚑ | Shifter on chords |
| Helium Voice | Vocal | Pitched-up formant voice role | pitched-up formant |
| Doll Voice | Vocal | Tiny robotic 'ah' (Vowel effect, Quantize warp) | Vowel + Quantize |
| Confetti Burst | FX | Glittery burst | glitter burst |
| Glitch Flip | FX | Glitchy reverse flip | glitch flip |
| Zip Up | FX | A zipper-like rise | zip riser |

### 20. Creatures & Machines (25)

**Scenes:** synthesized animals (birds, frogs, insects, whales, howls, purring), and machines:
engines you can play, servos, hum, Geiger counters, telephone and modem tones, interface
sounds.
**Already in the bank nearby:** Cricket Field, the Night Insects sample, UFO, Laser Zap,
Teleport, Sonar Ping, Alarm, Clock Tick and Data Stream. The only animal is a cricket, and
none of the machines can be played.
**Split:** FX 10, Texture 8, Lead 3, Sequence 3, Drums 1.

| Name | Category | The sound | New because |
|---|---|---|---|
| Songbird | FX | FM chirps with a random pitch contour each note | random chirp contours |
| Bullfrog | FX | Deep croak: formant 'o' under AM | AM croak |
| Bat Clicks | FX | High FM clicks sweeping down | sweeping clicks |
| Hoot | FX | A soft two-tone hoot | hoot |
| Gull Cry | FX | A gull's cry: formant glide with a crack | formant glide |
| Servo | FX | A robot servo whining as it moves | servo whine |
| Modem | FX | Handshake screech: FM and noise bursts in sequence | handshake |
| Soft Notify | FX | A short, soft interface tone | interface sound |
| Error Buzz | FX | Interface error buzz: low square under AM | AM buzz |
| Turbine Spool | FX | A turbine spooling up | spool-up |
| Dawn Chorus | Texture | Many birds at random (random-triggered grains of chirps) | random flock |
| Tree Frogs | Texture | Pulsing croaks: AM-gated buzz at random rates | AM at random rates |
| Cicada Swell | Texture | Cicada buzz that swells under the mod wheel (AM at 300 Hz, band-pass sweep) | audio-rate AM |
| Insect Swarm | Texture | A granular buzzing swarm moving across the stereo field | moving swarm |
| Purring | Texture | Low purr: AM at 25 Hz on noise and a sine | AM purr |
| Mains Hum | Texture | Mains hum with its harmonics; the key sets the base | hum |
| CRT Whine | Texture | A tube television's high whine and static | whine bed |
| Server Room | Texture | Fans and drive whir, steady | server-room bed |
| Whale Call | Lead | Gliding sine-formant call with a long glide, MPE | glide + MPE |
| Wolf Howl | Lead | Formant 'oo' gliding up and falling away | howl |
| Engine Drone | Lead | An engine you can play: the key is the gear, the wheel the speed (saw, AM, noise) | wheel as engine speed |
| Geiger Clicks | Sequence | Random clicks whose density follows the wheel | Random + wheel density |
| Dial Tones | Sequence | Telephone dual tones stepped by S1 | dual-tone steps |
| Dot Matrix | Sequence | Printer-head rhythm: noise bursts in an irregular S1 pattern, pitch scattered | irregular S1 |
| Confirm Click | Drums | Interface confirm: a short tick and a tiny tone | interface click |

## How distinctness is checked

These checks run on every pack, on top of the current ones (rules, levelling, `similar`,
`coverage`, `check`, `repeat`, `state`).

1. **At the brief.** Each line names its role, its scene, and the rarely used part of the
   engine it leans on, as the tables above do. A brief line whose "New because" names nothing
   used by 5 or fewer current sounds, and no role the bank lacks, is rewritten before any
   sound is written.
2. **A new command, `novelty "<Pack>"`.** It lists each pack sound's nearest sound among those
   that predate this plan, by `similar`'s ear and by its settings.
   - **It fails under 4.0 dB.** That is well above `similar`'s 2.5 dB near-copy line, and
     above the 3.8 dB of the closest pair among the first 158 sounds, which were each designed
     on their own.
   - A sound may pass closer only if its brief names a behaviour the measure cannot hear:
     rhythm, pitch movement, tuning or stereo movement.
3. **Give `similar` ears for movement.** Today it hears a held chord's spectrum and one note's
   onset and tail. It cannot hear slides, patterns, wobble or panning, so two subs that glide
   differently measure the same. Add four measures: spectral change over 4 s, pitch movement,
   stereo width and its movement, and rhythmic periodicity. `novelty` and `similar` both use
   them.
4. **The audition page plays each new sound beside its nearest old one,** with a fourth
   verdict, "too close". Sounds marked too close count as drops toward the 20 % stop rule.
5. **The solid check.** `check` gains the limits in
   [Solid by default](#solid-by-default-quick-to-speak-quick-to-stop-close-and-still-interesting),
   measured with M3 and M4 at zero. A pack sound that breaks them fails the build, like a
   level miss does today.
6. **The polish check.** `check` gains the measures in
   [Polished](#polished-full-finished-never-thin-or-plasticky): body, moving tone, not
   identical twice, no harsh fizz and mono-compatible. The audition page also gets a "thin /
   plastic" verdict, which counts as a drop.
7. **Coverage aims for the parts of the engine the bank skips.** These are checked by
   `coverage` once all 20 packs are in:

| Part | On `main` | Aim after the 500 |
|---|---|---|
| Each of the 13 newer rack effects (Pitch, Tape, Spectral, Grains, Stutter, Lo-fi, Vowel, Resonator, Shifter, Rotary, Tremolo, Transient, Stereo) | 0 each (1 each once `claude/fx-presets` merges) | 8 or more each |
| Each filter type | Peak, Notch, Phaser, Morph 12/24, Ladder LP12/HP24 used once each | 6 or more each |
| Each warp mode | 1 to 4 each | 4 or more each |
| Each distortion type | Rectify 1, Sine Fold 2, Wavefold 3 | 6 or more each |
| AM / RM | 1 / 4 | 10 / 15 |
| Key source, Random source, Pitch Bend source | 2, 10, 1 | 10, 30, 5 |
| Seq 2, Env 4 | 10, 4 | 30, 15 |
| Parallel or in-between filter routing | 3 | 15 |
| Blue, Digital, Brown noise | 3, 2, 5 | 8 each |
| One-key chords (oscillators tuned to intervals) | 0 | 15 |

## What is not covered, and why

"Cover everything" runs into the instrument rule wherever a genre is defined by a real
instrument: jazz, bossa nova, salsa, country and bluegrass, classical and orchestral,
gospel's organ, the real keys at the heart of neo-soul and R&B, Afrobeats' guitars, and
Celtic, Andean or East Asian folk. Synthesis cannot honestly supply those, and you dropped
the attempts. The plan covers their synthetic roles instead: bass, pads, percussion, drones,
ornament leads. Real coverage would need recorded instrument samples, which is a separate
decision about content and licensing, outside this plan.

Two kinds of music the bank already serves well get nothing new here: cinematic scoring and
mainstream EDM (big-room, festival trance, mainstream dubstep). The research found both
over-served.

## Prerequisites and tools to build first

**Status on 2027-01-01:**
- Items 1–4 are on `main` (commit 42766f7 and the merges before it).
- Item 5, presets that carry a tuning, is on `main` (d27a4be, 2027-01-01).
- Item 6 is designed in `docs/design-new-material.md`. Each sample is built just before the
  pack that first needs it. Tape Loop, which pack 1 needs, is on `main` (875ab46), with a
  `material` check that keeps each new sample at least 4 dB from the others.
- The approved polish recipe (`drift()` and `tape()` in `Tools/PresetBuilder.h`) is on `main`
  (fd840f5). Every new sound's finishing chain uses those helpers.

Done once, before pack 1:

1. **The research report's step zero:**
   - merge the pending name rules, the notes and tags rewrite, and the 13 effect reworks;
   - add the approved tags `r&b`, `trap`, `drill`, `glide`, `mono` and `dry`;
   - put the instrument-word and genre-word name checks in code for the bank.
2. **`novelty`, movement in `similar`, the solid and polish checks and the paired audition page,** as
   described above.
3. **The genre-word list for R3** covers every scene named in this plan (phonk, grime,
   garage, dub, disco, psy and the rest), so a scene word in a new name fails the build.
4. **New tags:** the 8 genre families and `microtonal` (decision 4).
5. **Presets that carry a tuning** (decision 2).
6. **About 10 new generated wavetables and 10 samples** (decision 5). A rubber squeak, a
   spring, a mains hum, bird chirps, a periodic-noise table, a 4-bit wave set and an
   undertone table would widen the raw material. They would be made in code, with no
   recordings, as Phase B was.

The infrastructure was built for 1,160 presets, so 1,010 (or 1,096 with the 86-sound top-up)
fits:
- The compressed bank is 327 KB for 510 sounds, so about 0.7 MB at 1,100, against a 2 MB
  limit.
- The level and repeat tests are sharded. Re-shard `presets-level` from 4 to 6 if a full run
  passes 5 minutes.
- ASK still shortlists 30 sounds. Run `ask-batch` after each pack, because more sounds can
  push a good starting sound out of the top 30.

## Order and pacing

One pack per session, one after another. No parallel fan-out: one used up the five-hour limit
before. Each pack follows the style guide's seven steps, plus `novelty` and the paired
audition. You hear every pack, and above 20 % drops (counting "too close") the work stops and
the approach is revised.

Before the 20 packs: **Weight and the 5 templates**, then **Soft Focus** (brought back on
2027-01-01). Both come from the research report and are held to the same checks.

Suggested order for the 20 packs: the owner's direction first, the newest engine regions next,
the dance-leaning packs last.

1. Slowed Down (pilot for the distinctness gate)
2. Blown Out
3. Club Rap & Footwork
4. Knock & Shuffle
5. Latin Pulse
6. Grime & Garage
7. Body & Voice
8. Resonant Bodies
9. Dub Chambers
10. Wall of Fuzz
11. Between the Keys
12. Drone & Ornament
13. Concrete & Steel
14. Microsound
15. Tape Workshop
16. Console Era
17. Gloss Pop
18. Creatures & Machines
19. Mirrorball
20. Rave Science

Listening load: about 20 sittings of 10 minutes, plus re-listens of fixed sounds. The about
250 sounds already shipped without a verdict are a separate backlog. You decide whether to
hear them first.

## Decisions

| # | Decision | Decided 2026-12-31 |
|---|---|---|
| 1 | The 86-sound top-up: keep, fold in, or drop | **As recommended.** Build Weight and the 5 templates first. Drop Soft Focus. Fold Worn Edges' new parts into packs 1, 2 and 11. **Changed 2027-01-01:** Soft Focus comes back, after Weight |
| 2 | Let a preset carry a tuning (a scale and keyboard map, applied on load, with a "keep my tuning" lock) | **As recommended: yes.** It is a small engine change. It turns 5 sounds in pack 16 from impossible into possible and gives 6 in pack 15 real scales. Without it, pack 16 loses its 5 (T) sounds and pack 15 keeps the quarter-tone wheel |
| 3 | The 22 sounds marked ⚑ (20 stab chords or chord loops, 2 rolling-16ths basses) | **As recommended.** Approve per pack at the brief, not all now. Approving none turns them into pads, plucks and plain basses |
| 4 | New genre tags | **As recommended.** Add 8 durable families: `dub`, `industrial`, `garage`, `breakbeat`, `disco`, `latin`, `afro`, `game`. Add one character tag, `microtonal`. Micro-scenes stay in notes, as the research advises |
| 5 | New generated wavetables and samples | **As recommended: yes,** about 10 tables and 10 samples, each tied to a pack, measured for distinctness as in Phase B |
| 6 | The order above | **As recommended:** as listed; packs can still swap |
| 7 | The bank's existing 77 washed-out pads (and the long vocals and textures) | **Only the new 500.** The shipped sounds stay as they are; the solid limits apply to the plan's 500 and to sounds made after it |
