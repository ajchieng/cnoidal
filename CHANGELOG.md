# Changelog

## 1.2.0 (unreleased)

Cnoidal is now free software under the GNU Affero General Public License, version 3. The full
text is in `LICENSE`. `•••` > Licences in the plug-in now starts with Cnoidal's copyright line,
the no-warranty notice, where the source is, and the AGPL itself, before the third-party
licences. JUCE is used under its AGPLv3 option.

The repository now says what the licence leaves open. `NOTICE.md` has the notices and two
terms added under the licence's section 7; `TRADEMARKS.md` says the name and logo are the
project's and a changed version needs another name; `CONTENT-LICENSE.md` dedicates the factory
presets, wavetables and samples to the public domain (CC0 1.0) and says that what you make with
Cnoidal is yours; `CONTRIBUTING.md` and `SECURITY.md` say how to take part and how to report a
vulnerability. The ASK page and the manual call the model an AI language model, the About box
says there is no warranty, and `•••` > Licences carries the added terms and the dedication.

Eight macros, A/B compare, copy and paste of modules, microtuning and a tempo for the standalone
app.

- **Eight macros.** M5 to M8 join M1 to M4: in the code bar, in every source menu and as host
  parameters. MACROS shows four at a time, with tabs 1–4 and 5–8; a click on M5 to M8 in the
  code bar turns to them. The new parameters come after every earlier one in the list Audio
  Unit hosts go by, so automation saved with 1.1 lands where it did. ASK leaves macros 5 to 8
  alone, and so do the factory sounds: they are the player's. Every factory preset gains the
  four new macros at 0 and their default names; no sound changes.
- **A/B compare.** A and B beside SAVE. The first click on B makes it a copy of A; from then on a
  click switches between the two sounds, each kept whole, modified mark and all. Every switch
  is a step of undo. Right-click A or B, or open •••, to copy the sound playing onto the other
  side. A preset loads into the side that is playing. The project saves both sides and which
  one was playing.
- **Copy and paste of modules.** Right-click an oscillator, a filter, the envelopes, the LFOs or
  sequencers, or an effect: Copy, and Paste of a module that fits there. A copy goes on the
  system clipboard as text, so it can be pasted into another instance or project. An oscillator
  brings its wavetable or sample, an LFO its shape, a sequencer its pattern; an effect goes only
  into the same effect. A drawn or imported wavetable that meets a different one of the same
  name is pasted under a name of its own. Routes stay where they were. Each paste is one step of
  undo.
- **Microtuning.** TUNING on the PLAY line chooses a scale: twelve equal steps, seven built in
  (5-limit just intonation, Pythagorean, quarter-comma meantone, 19, 24 and 31 equal steps,
  Bohlen-Pierce), or any Scala scale (.scl), with or without a Scala keyboard mapping (.kbm).
  Without a mapping, middle C plays the scale's first note at its usual pitch; keys a mapping
  leaves out play nothing. The tuning is part of the sound: a preset can carry one and puts it
  in place when it loads (one without puts twelve equal steps back), a saved preset keeps it and
  the save dialog says so, each side of A/B keeps its own, the project saves it, and a sound from
  ASK plays in the tuning that is set. **Keep my tuning when a preset loads**, at the top of the
  menu, leaves it as it is while browsing; TUNING then shows a small padlock. It is the player's
  setting, kept with the window size. Choosing a tuning marks the sound changed and is not a step
  of undo; undoing a preset load puts the tuning before it back. A project saved before sounds
  carried a tuning keeps its own. Older versions play a tuned preset in twelve equal steps and
  say it holds a part they do not know. Factory sounds can carry one (`.tuning (...)` in the
  bank's builder), and the bank refuses one that cannot be played, and a sound tagged
  `microtonal` that neither carries a tuning nor tunes an oscillator 10 cents or more off the
  key. TUNING is lit while the tuning is not twelve equal steps. MTS-ESP is not supported.
- **Tempo in the standalone app.** TEMPO on the PLAY line, 20 to 300 beats a minute: the arrows,
  a drag, the wheel, or a double-click to type one. Synced LFOs, sequencers, the arpeggiator
  and the delay follow it, and it is saved with the session. A plug-in still follows its host,
  and shows no TEMPO.
- Checked by the tests: engine tests for reading Scala files (cents, ratios, comments, Windows
  line ends, what is refused), the pitch of every key, keys a mapping leaves silent and the
  pitch a tuned key plays at; processor tests for A/B (switching, undo and redo across sides,
  presets, projects), copy and paste (every kind of module, undo, refusals, another instance,
  wavetables of the same name, projects) and tuning (files, presets, projects); interface tests
  with a scripted mouse for TEMPO, A and B, the macro tabs, TUNING and what the module menus
  offer. Files saved by 1.1.0 still load with every setting they hold. None of it has been tried
  in a host or listened to, and the right-click menus were checked as menus, not opened on
  screen.

Two step sequencers, S1 and S2, in the LFO panel: a row of up to 32 steps that can be dragged
onto any fader like an LFO.

- Each step has a value, a chance of firing (a step that does not fire holds the one before)
  and a slide. Draw the steps with the mouse; CHANCE switches the bars to chances; PATTERNS
  has ready-made ones.
- STEPS, SYNC / RATE, MODE (Free, Trigger, One Shot, Per Note), ORDER (Forward, Backward,
  Ping Pong, Random), GLIDE, SWING and START. RATE, GLIDE and SWING can be modulated.
- A synced sequencer in Free mode follows the host's song position, and random order and
  chance are worked out from the step number, so a passage plays the same every time it is
  played, from wherever playback starts. Notes that start together share a step.
- Presets keep the patterns only when they differ from the default, so existing presets and
  saved projects load and save unchanged. Every edit is one undo step.
- The sources appear after the LFOs in the code bar and in every source menu. ASK does not use
  them yet: the model is not offered their settings or routes.
- Six new factory presets in Sequence play them: Broken Gate, Chord Colours, Ping Pong Pluck,
  Random Garden, Slide Line and Wave Walk (158 presets in all).
- Checked by engine tests (order, swing, glide, chance, One Shot, Per Note, song position, host
  block size) and the interface test with a scripted mouse. Not listened to, not tried in a host.

46 more wavetables (112 in all) and 31 more samples (55 in all), all still worked out from
maths in code, with no recorded audio.

- Wavetables: a new **Cnoidal** family, the shape of the waves the synth is named after. Cnoidal
  sweeps from a sine to a train of sharp crests as the elliptic parameter goes to 1, from the
  exact Fourier series of cn². Cnoidal Pair, Cnoidal Lean and Cnoidal Fold double, lean and fold
  the crest; Soliton Collision is two solitons of the KdV equation passing through each other,
  and Soliton Train a hump breaking up into four. A new **Chip** group has 8-bit pulses at three
  widths, a stepped triangle and saw, and 4-bit waves. The rest add to the existing groups:
  an octave saw, a power-chord stack, a rectifier (octave fuzz), triangle sync, FM ratios and
  cascades, a resonance window, random steps, a folded saw, a chirp inside every cycle,
  bytebeat, a clipped sine, prime and Fibonacci partials, odd and even blooms, scattered
  partials, metal clusters, the buzz of the vocal folds, one vowel shifted from low to high, an
  overtone singer, a hum opening into "ah", ten instruments (clavinet, harpsichord, clarinet,
  double reeds, a harmon-muted horn, a cello from sul tasto to sul ponticello, steel pan, pipe
  organ, and a mallet and a tine from strike to ring) and three basses.
- Each new table was measured against every other one (the levels of its harmonics at nine
  points along it): none is closer to another than the closest pair among the tables that were
  already there, and each changes clearly from its first frame to its last.
- Samples: a new **Drums** group (two kicks, a tuned sub kick on C2, two snares, clap, closed
  and open hats, crash, two toms, rim, shaker, cowbell) and a new **Cinematic** group (impact,
  sub drop, riser, reverse swell, metal scrape, a braam on C2, and a looping tension bed). Voices
  gain the vowels ee, eh and oh, a bass choir, breaths and a whisper; Atmospheres gain fire,
  wind gusts, bubbles and night insects.
- Tables and samples are built the first time they are chosen; the slowest of the new ones
  takes about 50 ms. Existing tables and samples are unchanged, and presets find them by name,
  so nothing that uses them sounds different. ASK's lists of tables and samples include the new
  ones.
- Checked by the engine tests (every table and sample builds, is finite, audible, not clipped
  and centred) and by measuring each one's spectrum. The tables as they are now have not been
  listened to yet.

Ready for a factory bank of over a thousand sounds. No sound changes, and every preset and
saved project loads as before.

- The preset browser's search finds sounds by every word typed, in any order, across name,
  category, pack, tags, notes and author ("warm pad" finds "Pad Warm"). Before, the whole text
  had to appear in a name, category or author.
- The browser's index lists the factory packs under the categories; the sounds so far form the
  pack Core. A preset can carry a pack and tags; neither is written when empty, so existing
  presets and projects are unchanged byte for byte.
- The plug-in carries the factory bank as one compressed file of about 300 KB, read when the
  preset list is first needed, in place of a file per preset (5.9 MB for the 510 sounds). The browser's drawings
  of each sound's wave come with it, so nothing has to be worked out when the browser opens.
- ASK no longer reads the whole factory bank in the fixed part of every request. For a new
  sound it is offered the 30 factory sounds that share the most words with the request, plus
  Init. A word a musician uses for a category counts for it: "piano" and "organ" for Keys,
  "violin" for Strings, "kick" for Drums, "mallet" for Bells, "stab" for Chords (until
  2026-12-31 these words matched no category, though they were meant to). The fixed part it reads once after START is about 4,000 tokens shorter, and no longer
  grows with the bank (it would have reached about 30,000). A new sound no longer keeps the pack
  and tags of the factory sound it began as, and can be filed under the new categories Chords
  and Cinematic.
- For whoever writes presets: `docs/preset-style-guide.md`, `docs/preset-tags.md`, rules that
  refuse a sound in a pack without tags, velocity, a mod wheel route where one belongs, notes
  for its macros, QUALITY 2x and the limiter (and any sound named after a maker or model); and
  the `coverage`, `similar`, `audition-page` and `shortlist` commands. `presets` levels on
  several threads (8 s for the bank where it took about a minute), and the long bank tests run
  in parts that `ctest -j` runs side by side.
- Checked by the tests: the bank, the review files and the code agree; the rules catch what
  they are for; the browser's packs and search with a scripted mouse; ASK's shortlist with
  scripted replies. ASK has not been tried with the real model since.

353 new factory sounds, 510 in all, in twelve new packs: Core II, Low End, Club & Heavy,
Euphoria & Neon, Dust, Struck & Bells, Ambient, Cinema, Motion & Arps, Hip-Hop & R&B, Leads &
Expressive and Drums & Lab. Of the 158 sounds before them, 157 form the pack Core. The Keys
sound Felt Piano is gone: listened to, it did not sound like a felt piano. The Felt Piano sample
stays, and so do the sounds made from it. The manual's Presets section says what each pack
holds.

22 more factory sounds, 532 in all, the first made after `docs/presets-500-plan.md` and held to
its solid, polished and novelty checks. **Weight** has 17 basses, a sub boom and 4 bass
patterns for trap, drill, plugg, rage, R&B and amapiano: slides that glide 85 to 140 ms in
Legato and only between overlapping notes, a long ring under the key, clean subs split from a
driven layer, a kick-bass on one pitch, round R&B basses, three FM knocks, a folded sub boom on
the Sub Boom sample, and half-time patterns of roots, octaves and slides. Every bass stops
within 0.8 s of the key, uses no reverb and keeps M4 for SUB or KNOCK. For the four requests
ASK's listening notes said it got wrong (a long sub with a little distortion, a trap sub kick,
a rubbery bass, a punchy short bass), its shortlist now has Long Drive Sub, Rubbery Sub and
Short Thump in its top three, and the kick-bass Kick Sub fourth for the sub kick.

20 more, 552 in all, in **Soft Focus**: the soft side of R&B, pluggnb and lo-fi hip-hop, held to
the same solid, polished and novelty checks. Four chord sounds (two bell-like FM chords, a warm
poly chord with a closed vowel in it and one that sways in dotted eighths, all voicing ninths and
slash chords cleanly), six pads (three pure, dry ones with wear on M2 and three lusher ones with
chorus and a quiet dotted-eighth echo), four glassy or dark bells that are soft by their tone and
velocity rather than a slow start, four leads (a sine glide lead, a breathy one on the Breath
sample, a soft one that glides into every note, a hollow one) and two vowel pads on the voice
samples. Each keeps at least 4.3 dB from every sound older than the plan. None is named, filed or
built as keys or an electric piano. Seven more were built and dropped after listening, among them
both quick comping chords and the lo-fi chords. ASK's shortlist now has Pale Bell first for a soft
pluggnb bell, Breathy Line first for a breathy pluggnb lead, Candle Pad second for a lush R&B pad
and Porcelain Chords third for bell-like FM chords.

500 more factory sounds in twenty packs, 1052 in all: the rest of `docs/presets-500-plan.md`,
every sound held to the same solid, polished and novelty checks, every pack listened to before it
went in, and no name with a genre word in it. Ten new wavetables (122 in all) and nine new
samples (65 in all) are made in code for them, and `material` now holds tables apart as it holds
samples. No sound from before changes.

**Slowed Down** is for chopped and screwed, cloud rap, vaporwave, witch house, slowed + reverb
edits, lo-fi house and bedroom pop. Where the bank's lo-fi sounds wear a sound out, these drag,
slur and smear it, with parts of the engine no shipped sound used: the Pitch effect (a copy an
octave down under a pad and a bass, a twelfth under a bell, a fifth over a pad, a loop that steps
down or climbs), the Tape effect's wow, the Spectral effect's blur, tilt and gliding shift, the
Rotary, the Grains, Stutter, Vowel and Shifter effects, and granular scan run slow, frozen or
backwards: 5 pads, 3 chords, 3 leads, 3 basses, 3 voices, 3 textures, 2 sequences, 2 effects and
a bell. Rewound Pad and Wobbling Steps play the Tape Loop sample.

**Blown Out** is the harsh camp of rap and club music: drift and Memphis-revival phonk, Brazilian
funk, rage's distorted side, jerk and digicore. It has 5 leads (a clipped squeal that whips up
into each note, a folded and crushed saw stack whose tails sag a semitone, a formant square that
flicks into each note, a pulse that splinters into grains and stutters, a siren that whoops three
semitones every eighth note), 4 basses (a rectified sub that rattles, a quarter-second folded
knock, a downsampled ladder high-pass over a clean sub, a legato slide bass through tape and
Multiband), 4 metal tones for melodies, 4 drums on the factory samples (a kick clipped toward a
square, a six-bit clap, a glass knock, a downsampled hat that rolls on M1), 2 blown-out chords, 3
effects (a one-bar dive into silence, a blast fired three times, an engine revved with the mod
wheel), a pitched-up shout and 2 patterns on the held key. It leans on the drives the bank had
barely used (Rectify, Sine Fold, Wavefold, Multiband, Transient and the Shifter) and keeps a
clean sine or triangle under every driven layer so the low end stays whole. Needle Squeal and
Smoke Bass switch MPE on.

**Knock & Shuffle** carries the synth roles of amapiano, gqom, afro house, kwaito, kuduro,
singeli, Afrobeats and alte: four FM knock basses at ratios and envelopes of their own (a 6:1
ping over a sub, a soft triangle knock, a 1:1 knock in Legato that slurs between knocks, a
growling knock struck from an octave below), a slow round bass through the ladder LP12, a sub the
step sequencer gates in 3+3+2, the knock voiced high as a pluck, a comb tick, a scooped pluck and
a frantic stab downsampled only on top, tuned toms with long and velocity-deep pitch drops, the
Shaker sample in sprayed grains, a clap in a short room with pre-delay, three pads that speak at
once (a Phaser filter, a pitch shimmer, a Notch filter), a formant cry with a vibrato an envelope
brings in, an MPE lead whose slide morphs its filter, a square with triplet vibrato, three
one-key patterns of rhythm, roots, octaves and fifths, soft FM chords auto-panned in eighths, and
a rolling build.

**Club Rap & Footwork** is for Jersey, Baltimore and Philly club, footwork, ghettotech, Miami
bass, bounce, crunk and hyphy: a kick-bass for one key, a long sinking boom, a sub that flicks up
on hard hits, a formant slap and a stuttering sub; a rubbery squeak, a short stacked kick,
layered claps and snaps, a skittering tom, a choked hat and a rim tuned by a comb; a kick
pattern, triplet hats, a chopped-voice rhythm and a clap roll on the wheel; a scratch, a whistle
trill and a spin-back; three leads (a comb squeal, a bleat, a chirp); a shouted "hey" and a
chant; and a dark chord stab that falls as it is let go. Every kick and bass carries a sub and
drive, and the drums are layered and clipped to hit full. Its new material: the **Rubber**
wavetable (Digital), a firm fundamental under a second partial that bends from 1:2 to 1:2.4
across the table with fainter stretched partials above, and the **Rubber Squeak** sample (Drums,
on E5), half a second of a stick-slip model: a block of rubber dragged while the pressure on it
swells and eases, so it squeals, bends down three semitones and back.

**Rave Science** has 5 leads, 5 basses, 4 drums, 4 effects, 3 patterns, 2 chords and 2 pads for
breakbeat hardcore, jungle and darkcore, happy hardcore, hard dance and psytrance, on parts of
the engine the bank had barely used: PWM warp, Hyper, the Pitch effect, the Flanger, the Phaser,
Stutter and drive in stages. A pulse-width stack that dives an octave into each note, a grinder
whose pulse width and filter sweep on one macro, a reese through the Pitch effect's short grains,
a sub that dives as it is let go, a rolling triplet bass, a hard kick's tail as a bass, kicks
driven in stages on the Kick and Kick Punch samples, a riser, a buffer mash and a fall, patterns
gated in a break, at 1/16 and at 1/32, a dark stab an octave down and a bright one an octave up.
Every tonal sound has a body layer under it and a mono low end, and its length and space come in
on M3 and M4.

**Grime & Garage** is for grime and eskibeat, sino-grime, UK garage and 2-step, speed garage,
bassline, UK funky, wave, future garage and deep 140: seven basses (a square and a sine that drop
an octave into each note, a sub that dives into the note, a saw that says a new vowel on every
note, a gargling formant bass, a sub that swings ghost notes, a sub that leans once a bar, a soft
triangle reese), four plucks, three leads (one opens its filter with the pitch bend, note by note
with MPE), three drums on the Bowed Metal, Snare and Closed Hat samples, two stab chords, two
vocal chops, two pads and two gated chord patterns. Each small signature sound of the scene, a
bare square, a stab, a tick, sits on a body an octave down with Tube or Tape saturation. Basses
stop within 0.8 s of the key and use no reverb.

**Concrete & Steel** is the hard, cold and metallic end: industrial and its rhythmic,
hard-techno, noise, cold and dark offshoots, post-punk and minimal synth, and the rap that
borrows from them. Four basses (a saw that rolls in sixteenths with an accent every fourth step,
a distorted sub whose dark reverb is cut the moment the note ends, a pulse with a deep chorus
above 200 Hz, a ring-modulated grinder), five drums with weight under the metal (an anvil ringing
through the Resonator, a girder into a low Comb -, a kick feeding a driven reverb rumble, a
granular pile of falling metal, a piston's hiss falling through a Notch), four beds (a noise wall
through Rectify and Multiband, a factory of shifted metal over the mains, a cooling tower's
beating sines, a wire's feedback squeal), four cold leads (chorused pulse, a square through
Ladder HP24, a flanged saw, a lead shifted 13 Hz), three dark pads, three loops of metal and toms
that play rhythm and octaves but no tune, an electrical surge and a bunker door. The Shifter and
the Resonator appear in the bank for the first time. A new sample, **Mains Hum** (Atmospheres, on
G1), is made for it: four seconds of a transformer's hum at 49 Hz and twice it, under a
rectifier's buzz whose level and brightness come and go with the load. The line wanders a few
cents and an arc crackles now and then. It loops with no seam, and Factory Floor and Power Surge
play it.

**Dub Chambers** is for dub, dub techno and minimal: echoes and rooms played as instruments, and
whole chords from one key. Six mono chords each play a minor seventh, a minor ninth, a sus chord
or a just seventh from a single key, so a run of keys is a run of chords; with them come four
basses (a sub pushed by the Transient effect, a woody bass whose filter follows the key all the
way, a sub with one echo above 300 Hz, a square in a slow phaser), four effects (a runaway echo
throw, a spring crash, an echo whose time dives and one whose repeats climb through the Shifter),
three pads, three beds (tape hiss, random drips, a breathing comb), three sequences and two
plucks. Every sound starts dry or with one short echo and stops within its category's limits: the
long throws are on M3 and the rooms on M4. A new wavetable, **Just Stack** (Spectral), plays a
just chord from one key: the played note and its octave under harmonics 4 to 7 (the root, 5:4,
3:2 and 7:4), with 9:8 and 11:8 coming in along the table.

**Wall of Fuzz** has the synth roles of shoegaze, dream pop, post-rock, slowcore, doom and noise
pop, and of the hip-hop and R&B that borrow their walls. The wall comes from density, not from a
tail: drive, Hyper, the Tremolo, the Pitch effect and the Resonator, with every sound quick to
speak and quick to stop and the reverb at zero until M4 brings it in. Eight pads, four leads,
three chords, three basses, three textures, two effects and two sequences. They use a new
wavetable, **Fuzz Stack** (Analog): a saw leaning into a square, with a saw an octave up stacked
on it, hard-clipped harder along the table, with a clean root and octave added after the clipper
and the top falling away as through a speaker, so each voice is fuzzed on its own and a chord
keeps its notes.

**Tape Workshop** is the old electronic studios, built on full bodies with Tape or Tube warmth
rather than bare test tones. Four leads (a lab sine with AM on the wheel, a ring-modulated vowel
voice, a lead that Env 4 sweeps up an octave over three seconds, three sines a quarter-tone
apart), five sequences (driving eighths whose filter rises over 32 steps of the second sequencer,
root-fifth-octave runs, a 12-step rhythm against a 13-step one, the Tape Loop material as a
spliced loop, random steps like early computer music), four textures (Grains scattering what is
played, a varispeed tape loop, a hum whose partials drift one by one, a chord smeared and shifted
by Spectral), four effects (a passing beacon, a tape snapping off its reel, a ring-modulated
swoop, shortwave tuning with the Shifter), two bells (an FM bell the Shifter makes inharmonic, an
additive chime on Env 3 and Env 4), three pads (one orbiting on the Stereo effect's PAN, a Ladder
LP12 sweep, a wire recording) and three basses (driving eighths, a bass and lab lead split by the
Key source, a bass with a spring boing). FREEZE is a switch no route can move, so where the plan
asked for it on the wheel, the wheel holds the sound by turning the Grains feedback or the
Spectral blur up instead.

**Microsound** is sounds made of very small things, for the clicks and cuts end of electronic
music and for beats that want a digital edge: four beds (five millisecond grains of a struck
glass, a quiet bed of soft clicks and air, data errors, a warm bed that drops out), five hits (a
sine thump and click, a snare cut to 40 ms and downsampled, a hat of static, a pop in steps, a
crumb of fire crackle), four plucks (15 ms grains, an FM ping that stutters, a water drop in
steps, a bitwise pluck), four patterns (a seven-step line against a sixteen-step one, a random
matrix, ratchets that roll and stutter, bursts of data noise), three effects (a freeze that
crumbles, a modem line corrupting, falling stepped blips), two pads (8 ms grains at nearly 200 a
second, a pad through an unsteady lo-fi clock), two leads (one that stutters into each note, one
on a random place in the Fractal table) and a bass whose bits fall as you play harder. Every
click sits on a body (a low thump, a sine an octave down, a warm triangle, tape or a tube), and
no sequence carries a tune. Two pieces of new material come with it: the **Periodic Noise**
wavetable (Digital; one cycle of seeded noise over its root and octave, frames from a pitched
buzz to a hiss) and the **Modem** sample (Machines, on C4; a dial tone, key tones, an answer
tone, a handshake and data hiss, through a telephone line's band).

**Console Era** is the sound chips and early samplers of old game consoles and home computers,
each finished like a modern record rather than played as the raw chip. Five leads (four-operator
FM with feedback and a late vibrato, a square that slides up into each note, a 4-bit wave-channel
lead, a synced and ring-modulated pulse, and a lead answered by a detuned copy an eighth later),
four basses whose chip layer sits over a clean mono sine (a root-and-octave trill in
sixty-fourths, a stepped triangle, pitched noise, a bass at 8 kHz and 8 bits), four arps that are
rhythm over the held notes (a chord arpeggiated in sixty-fourths until it buzzes, a triad trill,
FM pings in sixteenth triplets, a pulse arp through the Phaser), four drums from the noise
channel and the sampler (a crack, a thump, a digital tick, the Clap sample at 6 kHz and 8 bits),
three plucks, two bells and three game gestures (a jump, a pickup, a hit). Four Op Lead plays MPE
(bend each note, slide to open it, press for more bite). A new wavetable, **Soft 4-bit** (Chip):
a sine that becomes a triangle and then a rounded pulse, reduced to a 4-bit wave channel's 16
levels on every frame but the first, over a smooth fundamental and second harmonic, with a soft
top.

**Mirrorball** is for disco, Italo and hi-NRG, boogie and electro-funk, filter house and
nu-disco, city pop and future funk: an octave bass in rolling sixteenths, a square bass whose
filter pops only on hard notes, an envelope-wah bass on the Vowel effect following its own level,
a bubbling sine-square bass; a chord loop pumping through the Filter effect, sixteenth steps
through a slow flanger, a space pulse of octaves and a fifth, and a gated chord with ghost notes;
a flanged stab, glassy FM city-pop chords and chords chopped by Stutter as if from a record;
vocoder-band, spinning-speaker (the Rotary), phased and long-gliding leads; a glittering, a plush
and a silky FM pad; arps with flanger and ping-pong, with every step gliding (the arpeggiator
driving a legato voice) and in thirty-second FM glints; a muted scratch and an FM glint pluck;
and two risers. Every sound has a body layer an octave down, Tape and a mono low end, and no more
than a short room until M4; the loops and arps play rhythm on the chord or note you hold, never a
chord change or a tune. The plan's Velour Pad is called Plush Pad, since Soft Focus has a Velour
Pad.

**Latin Pulse** has the synth roles of reggaeton and dembow, Latin trap, digital dancehall,
moombahton, cumbia digital, guaracha and soca, which nothing in the bank was made for. Five
basses (a hollow one-key riddim bass, a kick-bass on the Kick sample that drops into each note, a
bass that dives and one that scoops up two semitones, a sub that dips under aftertouch), four
plucks (a flick with one dotted-eighth echo, a comb that squeals, a formant, a ringing FM drop),
four leads (detuned squares, a 1/32 Tremolo flutter, a soft square, a formant on the mod wheel),
three drums on the Rim, Clap and Tom High samples and a noise scraper, three S1 patterns (3+3+2,
the 3-2 clave, swung ticks), a riser through a Tremolo that speeds up, a whoosh cut off by the
Stutter, an auto-panning pad, a dark pad with the Grains effect behind it, and soft comping
chords with an echo on the swung eighth. Every sound has a body layer under its character and
stops within its category's limit; the basses keep a mono sub and no reverb. The sub that dips
under aftertouch is an MPE sound.

**Drone & Ornament** plays the synth roles of desi hip-hop and Bollywood, Arabic pop and
mahraganat, rai electro, Turkish arabesk, Persian pop and Ethio-groove, each named for what it
does: 7 leads that bend, scoop into a note, shake under aftertouch, pinch through a formant or
wail with a fast vibrato; 4 drones that hold full and stop within 2.5 s of the key; 4 plucks,
among them one that rings tuned resonances; 3 pads; 2 basses; 2 pulses of one held note in 7/8
and 9/8 from S1; and a low and a high drum stroke on the Tom Low and Rim samples. The mod wheel
lowers the quarter-tone sounds 50 cents, and six sounds carry a tuning, Rast on C (E and B a
quarter-tone flat). A new wavetable, **Jawari Buzz** (Spectral), the buzz of a wide bridge: a
full root under a band of upper partials that blooms across the table.

**Between the Keys** plays between the twelve notes: one key sounds a pure chord (a 4:5:6:7
harmonic seventh, 4:5:6 major, 10:12:15 minor, an 11:9 neutral third, a 3:2 dyad), its undertones
or a septimal drone, tuned in cents so nothing beats; a pad drifts up a comma and back over
thirty seconds; two sines beat across the stereo field at a rate set by the mod wheel; noise
sounds a pure chord through a comb and the Resonator; bells and chimes are built from high
harmonics and scattered partials; leads are harmonised in pure fifths and fourths or leap through
their own harmonics; an arp climbs the harmonic series and another steps the Spectral shift
through pure intervals. Five carry their own tuning: Bohlen-Pierce, 19 equal steps, seven equal
steps and the overtone scale on the white keys, and a five-step scale from septimal ratios on C,
D, E, G and A. Each is tagged `microtonal` where it plays off the twelve steps.

**Resonant Bodies** is objects and materials struck, plucked, rubbed and blown. Six plucks (a
glass rod on a high-Q comb, a spring that boings into the note, a fence wire whose two combs beat
and choke on release, a hollow tube on a key-tracked Comb −, a ceramic tab, a ruler twanged over
a desk), four drums (a clay pot, a cardboard box, a stretched skin, a metal bin into the
Resonator), three bells (a steel plate, a water glass, a brake drum), four textures (rain on a
tin roof, a creaking door, wind on a wire, a simmering pot), three pads (a room ringing the chord
back, a rubbed metal rim, pulsing plate resonances), two leads (a blown bottle, and a whirled
tube whose pitch the mod wheel, or an MPE slide, jumps up its harmonics), two effects (a snapping
cable, a dropped tray spinning to rest) and a bass with a water tank's short ring. They play the
engine's resonant parts, which the bank had hardly used: the Resonator, Comb + and Comb −, Peak
and Morph. Each object has a body under its ring (a low mode, a thump or a fuller strike), so
none is a tinny ping. Two new pieces of material are made for it: the **Plate Modes** wavetable
(Spectral), a square plate's modes over a soft body, its frames moving the strike from the centre
to near a corner; and the **Spring Tank** sample (Cinematic, one-shot, on C4), a spring tank
struck once, whose drips fall from about 3 kHz to the bass and grow longer with every pass along
the springs.

**Body & Voice** is voices and the body as instruments. Ten voices (a random vowel each note, a
chant whose syllables the step sequencer steps, a growl, a scream, a close whisper, a nasal hum,
a throat's rasp over an undertone, a voice that flips into a head tone as it climbs past middle
C, chords that talk, a breathed "hah"), five hits of the mouth and body (a lip boom with a real
sub under it, a "pf", a "ts", a tongue click, a thigh slap), three leads (a croon whose vibrato
grows under aftertouch, a falsetto that cracks, a mouth twang), three pads (a room of hums, a
slow tide through every vowel, pitched whispers), two textures (scattered gasps, mouth clicks)
and two effects (a rising scream, a sigh). They are the first factory sounds to use the Vowel
effect, with a random vowel each note, S1 stepping it and its own slow motion. Four new pieces of
material are made in code for them: the **Undertones** table (the undertone series of a root,
filling in from the top down), the **Tube Air** table (a closed tube's odd harmonics with breath
in the upper partials), the **Body Hits** sample (a chest thump, a thigh slap and a snap, picked
by the start) and the **Breath Chant** sample (one voice singing "oo" and "ah" on a breath, made
to loop).

**Gloss Pop** is the bright, maximal sheen of hyperpop and bubblegum bass, glitchcore's stutters
and the pitched-up voices of nightcore and anime pop, with weight under the shine. Every sound
has a body layer under what sparkles and a soft top that keeps 3–8 kHz from fizzing. Five drums
(Latex Snap, Bubble Pop, Tuned Clap, Metal Splash, Rubber Thud), five plucks, five leads (among
them Glitch Lead, whose notes each draw their own chance of stuttering), three basses, two chords
(Glossy Chords through the Multiband effect, Sheen Chords with the Shifter), two voices and three
effects. A new wavetable, **Gloss Saw** (Analog, 48 frames): a saw whose top is softened and
lifted in octave-wide bands, bright without fizz, with its root and octave whole. Gloss Pop's
leads and chords use it.

**Creatures & Machines** has animals and machines you can play: a songbird whose chirp is new
every note, a bullfrog's croak, bat clicks, a hoot and a gull's cry; a dawn chorus, tree frogs, a
cicada's swell, an insect swarm and a purr as held beds; a whale and a wolf as gliding formant
leads; an engine whose key is the gear and whose mod wheel is the throttle; a servo, a turbine
spooling up, mains hum, a television's whine and a server room; Geiger clicks, dial tones and a
dot-matrix printer as patterns with no tune; and interface sounds (a soft notification, an error
buzz, a confirm click). Each has a layer for body under its character, so it sits in a track
rather than only as a novelty. Three new samples, made in code, carry them: **Bird Chirps**
(fourteen FM bird calls with contours of their own, one every half second), **Frog and Insect**
(five croaks, pulsed formants, then three kinds of stridulation) and **Engine** (a four-cylinder
engine on C2, firing through a resonant exhaust, made to loop).

Forty sounds, 36 of them in Core, no longer promise a real instrument they are not made
from. Each was a synth patch, or made from a sample that does not sound like the instrument,
named, described or filed as a piano, organ, harpsichord, clav, strings, brass, horns,
vibraphone, flute, clarinet, guitar, celesta, gamelan, steel pan or theremin. They have new names, notes and macro labels, and most have a new
category, so Keys, Strings and Brass now hold only sounds made from a sample of their
instrument (Music Box, Tape Music Box, Analog Strings, Brass Section). They play as before.
Eight were levelled again, because a sound is levelled by how its category is played: Singing
Line 1.4 dB, Regal Chords 0.6, Poly Punch 0.5, Funk Quack and Stadium Saws 0.2 dB louder, Power Stab
and Quick Pick 0.5 and Brittle Pluck 1.1 dB quieter. A project or preset saved with one of them
loads unchanged and keeps the name it was saved under. Eight more lose a word that hints at an
instrument, whatever they are made from: no factory name uses tine, mallet, nylon, finger,
fanfare, tubular or ensemble, and the bank refuses one that does.

- Keys to Chords: Tine Piano is now Barking Chords, FM Tines Glassy FM, Reed Keys Driven
  Tremolo, Digital Keys Digital Glint, Drawbar Organ Spinning Chords, House Organ House Knock,
  Chapel Pipes Chapel Air and Dream Keys Dream Chords. Keys to Pluck: Funk Clav is Funk Quack
  and Harpsichord Brittle Pluck.
- Brass to Chords: Poly Brass is Poly Punch and Big 80s Brass Stadium Saws; Power Stab keeps its
  name and Fanfare is Regal Chords. Brass to Pad: Swell Brass is Growing Wall and Soft Horns Warm
  Distance.
- Strings to Pad: Ensemble Strings is Seventies Pad, Slow Bow Late Vibrato, Tremolo Strings
  Nervous Tremolo, Cinema Strings Scoring Stage and Silk Strings Silk Drift. Pizzicato is the
  Pluck Quick Pick and Solo Bow the Lead Singing Line.
- In their own categories: Cathedral Organ is Stone Nave, Wood Wind Pale Breeze, Vibes Lounge
  Pulse, Reed Lead Woody Lead, Frozen Piano Frozen Moment, Karplus String Comb Pluck, String
  Theory Fading Partials, Celesta Lullaby Bell, Gamelan Bronze Clang, Steel Pan Tropic Ping and
  Theremin Sci-Fi Glide. Rain Room, Basic Sampler, Dream Sequence, Garage Donk, Old Radio and
  Shredder keep their names; their notes no longer speak of a piano, an organ or a guitar.
- For a word in the name: Finger Bass is Soul Pluck Bass, Mallet Roll Rolling Wood, Wood
  Mallets Wood Bars, Tubular Tower Bell, Soft Mallet Soft Wood Pluck, Nylon Bossa Pluck, Dusk
  Ensemble Dusk Wash and PWM Ensemble PWM Drift. Their notes and the macros of Wood Bars and
  Seventies Pad no longer speak of mallets, nylon or an ensemble where that hints at an instrument.

Ten pads and chords are polished: Silk Pad, Worn Sine Pad, Chorus Glow Pad, Glassy Haze Chords
and Scoop Chords in Hip-Hop & R&B, Tape Chords, Late Night Chords, Seasick Pad and Wilting Pad
in Dust, and Prime Air in Core II. Their reverb leaves out what is below 300 Hz and above 5.5 to
7 kHz and starts 25 ms after the note; seven have less of it and four a shorter tail. Every
voice drifts on its own by about 2 cents; in the nine with a filter, the filter drifts a little
too and sits a little higher or lower on every note. Seven more run through the Tape effect
(gentle saturation and wear, with a touch of wow and flutter in five), and eight have 2 dB less
around 320 Hz. They were listened to against the old sounds at the same loudness before the
change, except Tape Chords, which takes the polish on top of its new Tape effect: that pair has
not been listened to together. Their master volumes are set again, so they play as loud as the
rest of the bank.

Four sounds meant to be played as chords are levelled on a chord. Effects and cinematic sounds
are levelled on one note, so Reversed Chord and Tape Stop Drop (Hip-Hop & R&B) and Rising Choir
and Slow Motion (Cinema), whose notes say to play a chord, came out 5 to 7 dB over the rest of
the bank when played that way. They are now 6.6, 6.0, 6.2 and 5.9 dB quieter: a chord sits at
the bank's level, and one note is that much under it. `playedAsChord()` marks such a sound in
the bank's code, and the bank refuses an effect or cinematic sound whose notes speak of a chord
unless it is marked. The audition page plays the four as chords, and holds one note, not a
chord, for the mod wheel sweep of every other effect and cinematic sound. Measured, not yet
listened to.

- Every sound's notes now begin with what it is and what sets it apart from the rest of its
  category: its source, what it does, and at most two character words, each checked against a
  measurement of the sound. Genres are left mostly to the tags. Every sound but the five
  templates is tagged, Core included, and the bank checks that each engine and expression tag is
  true of its sound. Six tags join the list: the genres `r&b`, `trap` and `drill`, `dry` (little
  or no reverb or delay), `glide` (a glide of 60 ms or more) and `mono`. The browser's search and
  ASK go by these words.
- Every new sound is tagged and answers velocity (effects, textures and cinematic sounds aside)
  and the mod wheel where it belongs. 151 sounds answer aftertouch, where one did before, and 26
  are made for MPE, where none were.
- Every wavetable, sample, filter type, warp mode, effect, modulation source and voice mode is
  now used by at least one sound. Before, no sound used a warp mode, parallel filters or MPE,
  and 22 of the 66 wavetables went unused. The thirteen effects that came with the rack are
  each used by at least one sound (see the effects below); Tape by eight.
- Two new categories, Chords and Cinematic, and a hip-hop and R&B pack of pure, nearly dry pads
  with vinyl wear, drill and pluggnb sounds and comping chords.
- The compressed bank inside the plug-in is about 300 KB.
- Checked by the tests: every sound is levelled like the rest, no two are near-copies by ear or
  by their settings, and `coverage` finds no unused part of the engine and every expression
  aim met (velocity 65 %, mod wheel 55 %, aftertouch 20 %, MPE 5 % of the bank; the first two
  were 90 % and 70 % when a bank of over a thousand was planned). Core II and the next seven
  packs were listened to sound by sound: 22 were dropped and others renamed or reworked. The
  first 21 Hip-Hop & R&B sounds were heard too; the other 92 new sounds have not been listened
  to yet. Not tried in a host.
- ASK's thirteen scored requests met 33 of 35 expectations with the larger bank, against 35 and
  34 in the two runs before (one run, and runs differ). One miss started from a new sound: a
  "glassy bell" begun from Golden Chime came out holding its level instead of fading. In the
  other, "fade in over two seconds", the model planned a slower attack and changed nothing.

Seventeen sounds had a control that did nothing, or that faded the sound away. Each now does
what its notes say. Until it is touched, each sound plays as before; Singing Wind is the one
exception, and gains the octave band its notes promise. Measured, not yet listened to.

- Gated Strobe, Stutter Pluck, Choir Gate, Euclid Bass, Ghost Notes, Loose Pulse and Talking
  Steps: the macro that turns up the sequencer's glide did nothing, and so did the mod wheel in
  the first two. The sequencer glides only into steps marked to slide, and these patterns marked
  none. Every step now slides, at a glide of 0, so the pattern plays as before and the macro or
  wheel softens it. `seqSlidesAll` in the bank's builder does this.
- Humming Ring, Rubbed Glass and Vaulted Voices: aftertouch raised the amp level, which was
  already at full. The level now starts at 75 %, 80 % and 80 %, so full pressure brings it up
  about 5, 4 and 4 dB. Levelled again, they are as loud as before at rest. Held Breath had the
  same dead route beside the one that opens it under pressure; that route is gone.
- Whisper Run: M2 BREATH raised a noise level that was already at full. The noise now starts at
  half, and BREATH is saved at full, so the sound is as before at rest; turned to 0, it is 7.6 dB
  quieter with less breath.
- Sleeping Giant and Singing Wind: velocity raised a level already at full. That level now starts
  at 80 %, so hard notes are louder than soft ones by 6.6 and 7.8 dB, where both were 5.5.
- Singing Wind: its second band, an octave up, got no signal, so M3 UPPER and the part of M1 and
  of aftertouch that tunes that band did nothing. A tenth of the wind now goes to it (the wind is
  about 14 dB louder up there), which adds the octave over the note's own band. Levelled again,
  it sits at the bank's level.
- Grain Sparks: M1 SPARKS also raised a level already at full. That part is gone, and SPARKS
  turns the sine under the grains further down, to 0.1 of its level instead of 0.3.
- Backward Steps: M2 SWELL and the mod wheel stretched each note's swell past the note itself,
  so the arpeggio faded out: 15 dB down at a quarter turn, 41 dB at full. SWELL now runs from a
  20 ms attack to the 0.2 s swell the sound had, and is saved at full, so the sound is as
  before; turned down, it plays plainer steps. The wheel stretches the swell a little further:
  6.5 dB softer at full, at 120 bpm.
- Frozen Moment: M1 POSITION slid the grains into the faded end of the sample, 33 dB down at
  full. It now moves them a fifth as far and raises their level as it goes: 5.4 dB down at full.

For whoever writes presets: the checks that come before the 500 new sounds of
`docs/presets-500-plan.md`. They hold only sounds made after the plan. The 510 shipped sounds,
listed in `Tests/reference/pre-plan-sounds.txt`, are measured and reported, never changed.

- `check` holds a new sound to its category's solid limits at its saved settings, with M3 and M4
  at zero: how soon it speaks, how soon it stops, and for pads, vocals and textures whether it
  holds under the key. It also measures polish: body at 100–500 Hz, a tone that moves within a
  held note, three takes of a note that do not sound the same, no fizz at 3–8 kHz, the mono sum
  and a mono low end, and no single bare oscillator (a bass is not held to the three takes).
  A miss of either fails the build. The thresholds were set from the shipped bank and the 18
  dropped sounds still in git, and agreed by the owner on 2026-12-31.
- `similar` hears how a held note moves as well as its spectrum: the change of its spectrum,
  the spread of its pitch, its width and pan, and how strongly its level repeats. Two sounds
  that move apart are no longer near-copies. It also fails a new sound within 4.0 dB of an
  older one that moves alike, and `novelty "<Pack>"` lists each new sound's nearest older sound
  by ear and by settings.
- `audition-page` plays each new sound beside its nearest older one, with two more verdicts,
  "too close" and "thin / plastic".
- A new sound's name has no genre, scene or culture word (`genreWords()` in
  `Source/Plugin/NameRules.h`, every scene the plan names) and promises no instrument it does not
  play, by the rule ASK's sounds keep.
- `quality` reports all of this for the whole bank, or for preset files outside it. `pre-plan`
  writes and checks the list of shipped sounds.
- A new sample, **Tape Loop** (Pads, on C3; 56 samples in all), the first of the plan's new
  material: a held note on just under two seconds of worn tape. It wows and flutters by about
  12 cents, saturates, loses its top to the head and sits on hiss 24 dB down, and once a loop the
  splice dips the level and ticks. It loops with no seam. Slowed Down's Rewound Pad and Wobbling
  Steps play it.
- `material` holds every factory sample made after the plan 4 dB apart from every other sample,
  and every table made after it 4 dB apart from every other table (heard as its frames' harmonics
  at C3), by the bands `similar` hears sounds by. The samples and tables from before it are
  listed in `Tests/reference/pre-plan-material.txt` and only reported (test `material-apart`).
- Checked by the tests `presets-quality` (each check catches a sound built to miss it and passes
  one built to meet it) and `presets-pre-plan`. Two design notes wait for the owner:
  `docs/design-preset-tuning.md` and `docs/design-new-material.md`.

The effects are now a rack of up to eight, chosen from a pool of 24: the eleven there were and
thirteen new ones.

- Click a row to select its slot; the pool under the rack swaps the slot's effect for another,
  or fills an empty slot. REMOVE empties it. Rows still drag to change the order, and the two
  arrows beside REMOVE move the selected effect a slot up or down. Swapping, adding, removing
  and moving are each one undo step, and a swap cross-fades, so it does not click.
- The rack can be used from the keyboard and with a screen reader. Each slot, the empty slot
  and each of the 24 effects in the pool can be reached, with Tab or a screen reader's keys, and
  is outlined in orange while it has the keyboard. A screen reader reads them as buttons: a slot
  as its number and effect (and whether that is switched off or selected), an effect of the pool
  as whether it is in the rack and where, and what pressing it would do. Return or Space presses
  one; Up and Down go from slot to slot, and the arrow keys about the pool; Option-Up and
  Option-Down move an effect a slot, and Delete takes it out. A screen reader is told what each
  change did, and a slot's menu (copy and paste) can be opened from it. So every effect's
  controls can be reached: put it in the rack. The rest of the window still cannot be moved
  through with the keyboard.
- New: **Stereo** (width, mono below a frequency, pan, output), **Tremolo** (free or synced,
  shape, stereo phase up to auto-pan), **Rotary** (a spinning speaker with slow and fast speeds
  and its own inertia), **Tape** (wow, flutter, saturation, hiss, age), **Lo-fi** (sample rate,
  bits, jitter, crackle, tone), **Transient** (attack and sustain), **Shifter** (frequency
  shifter or ring modulator), **Pitch** (pitch shifter with feedback), **Vowel** (three formant
  filters with their own LFO and envelope follower), **Grains** (granular delay with freeze),
  **Stutter** (repeats slices in time with the song, by chance), **Resonator** (four tuned
  strings on the key held or a fixed note, in a chord) and **Spectral** (blur, freeze, tilt and
  shift of the spectrum; its wet signal is 43 ms late).
- Each effect keeps its own settings, so automation, presets and modulation routes mean what
  they did. The new settings come after all earlier ones, so no parameter index moves. An effect
  that automation or a learned controller switches on joins the rack where it usually goes, in
  place of one that is off if the rack is full, so a project that switches effects on keeps
  them (up to eight on at once). Routes to an effect not in the rack are shown dimmed on the
  ROUTING page.
- Presets and projects saved before the rack load with the effects that are on (and the ones
  whose settings were changed) in the order they had, up to eight: every factory preset sounds
  as before. Files now also save `"rack"`, and still save the old `"fx"` order.
- Thirteen factory sounds now use one new effect each, where it does the sound's job better
  than what it had, or adds what it lacked. In place of what they had: Tape Chords runs through
  **Tape** (wow on M1, hiss on M2, flutter on the mod wheel) instead of two LFOs, a noise layer
  and a saturator; Lo-Fi Snare through **Lo-fi** instead of the Downsample distortion; Barking
  Chords' tremolo is the **Tremolo** effect instead of an LFO on the pan; Spinning Chords plays
  through **Rotary** instead of a chorus (M1 is now SWIRL, the rotor's depth, since a macro
  cannot switch its speed: SPEED on the effect does); Formant Pad sings through **Vowel**
  instead of the formant filter. Added: **Transient** sharpens Hard Kick's click after the
  clipper (M2 also lengthens its body), **Stereo** spreads Reese Engine above 140 Hz and keeps
  it mono below, **Shifter** adds a slow spiral to Cold Steel, **Pitch** stacks octaves into
  Shimmer Rise's hall, **Grains** scatters Glass Pluck's tail an octave up, **Stutter** catches
  Glitch Burst repeating a sixteenth now and then (on a new M4), **Resonator** rings at Ghost
  Tape's note and its octave, and **Spectral** smears Glacier into its reverb. Each was levelled
  again; no other sound changed. Ghost Tape, Cold Steel and Glacier were listened to and kept;
  the other ten have not been heard yet.
- Checked by engine tests (each new effect does what it says, stays finite with any setting,
  passes silence as silence, does not depend on the host's block size, and a swap does not
  click), processor tests (loading, saving, undo) and pictures of the page drawn off-screen.
  The keyboard and screen reader use of the rack is checked with a scripted keyboard and the
  screen reader's own actions, off-screen (`CnoidalTool ui --only fx-rack-keys`), down to every
  effect's controls being reachable from the pool; it has not been tried with VoiceOver itself.
  Listened to only as measurements so far; not tried in a host.

A bench for ASK (`CnoidalTool ask-bench`, `docs/ask-plan.md`), so that a change to the model,
its instructions or the factory bank can be shown to help or not. Nothing in the plug-in changes.

- Round trip: 62 factory sounds, each asked for in its own words and in two rewordings
  (`Tests/ask-bench/round-trip.txt`), with that sound left out of ASK's starting points. The
  answer is played, and the whole bank is ranked by how near each sound measures to it; the
  score is where the sound the request came from lands. Without leaving it out, the shortlist
  would have offered the sound itself for 180 of the 186 requests.
- Held out: 112 requests written before any tuning (`Tests/ask-bench/held-out.txt`), scored on
  what can be measured, with sounds for a blind listening page that rates them 1 to 5.
- The listening page asks why a sound falls short. Under each rating, tick any of: too subtle /
  no audible change, wrong setting changed, lacks body or low end, wrong kind of sound (a hat
  when a kick was asked for), fake-sounding real instrument, unwanted artifact (extra stacked
  notes, ringing), mood or style missed, other; the note stays. `ratings.json` keeps the
  reasons, and one saved before them still reads, as ratings with no reason. `ask-bench tally`
  counts each reason at each rating, new sounds and changes to the sound before apart, and
  `--csv <file>` writes a row per sound: the request, whether it was a change, the rating, the
  reasons, the note, and what the run measured of it (brightness, tail and time to speak before
  and after, with the change in octaves or as a ratio, then every field of its result), so that
  how big a change must be to be heard can be read off the verdicts. The test `ask-bench` checks
  the page's reasons, their round trip through `ratings.json`, the counts and the table's
  columns. The page's script was run outside a browser, against a stand-in page; it has not
  been opened in one.
- Every request runs once per seed, and `ask-bench report` sets two runs side by side against
  the spread of their seeds.
- A change asked for counts only when it is big enough to hear: a third of an octave brighter or
  darker, twice or half the tail, an octave as a held note opens or closes. Smaller ones went
  unheard when the first run was listened to. `ask-bench rescore` scores an older run's saved
  sounds again, into a new folder, and `report` warns when two runs were scored differently.
- Requests to the model can carry a seed, and ASK can be told to leave factory sounds out of its
  starting points; the plug-in uses neither.
- `ask-bench run` uses the model's server that START or `scripts/ai-server.sh` began, with its
  key, as `ask` does. It had been given a record folder of its own, like the commands that never
  ask the model, and looked for the server on a port nothing listened on; any command that asks
  the model and is given such a folder now says so.
- Checked without a model by the test `ask-bench`.

ASK offers three more starting points beside the one the model picks.

- The model still picks the factory sound a new sound begins from, out of the shortlist of word
  matches, and that sound still goes into the synth as soon as it is picked.
- 3 MORE: the three best word matches besides the model's pick wait in a row under the
  conversation. A click plays one at once as it is and has the model write the request into
  it; one made already comes back at once, with no model; choosing another while one is being
  written gives that one up. The row stays until the next request. On the bench the nearest of
  the first four word matches had a median rank of 49 (186 requests) where the model's single
  answer had 81 (479 answers).
- ASK's sound search: besides your words, ASK finds factory sounds by how they sound. Every
  factory sound was heard ahead of time by LAION-CLAP (laion/clap-htsat-unfused, Apache 2.0),
  and the result, with a small adapter trained on the bank's own names, notes and tags, is built
  in (`Assets/Assist/clap-bank.bin`, 4.0 MB). At a request, CLAP's text half runs on a second
  llama-server that START starts beside the model when `clap-htsat-unfused-text-f16.gguf` is
  there; the nearest sounds are blended with the word matches (words decide the type when the
  request names one; reciprocal rank fusion inside it), for the 30 the model chooses from and
  for 3 MORE, which is kept apart by sound. Without the file, or for a factory sound changed
  since the map was made, ASK goes by words alone. `scripts/clap/` rebuilds the map and the
  model file; `CnoidalTool shortlist --clap-port`, `ask-bench retrieval --clap-port` and
  `clap-live` try it. Measured in `reports/ask-clap-hybrid` (a branch of its own): on the round
  trips the best of the four was 1.4 times nearer the sound asked for; in a blind listening test
  of 20 requests on the prototype, the word match was preferred 9 to 6, with 5 the same.
- `ask-bench` records each new sound's candidates and, for the round trip, the rank of the
  nearest of them as they are ("Best of its candidates, unedited").
- Checked by `assist-check` with scripted replies (the model's pick and the candidates beside
  it, trying another with no call to pick, going back to one made, switching while one is
  written, CANCEL during a switch, a change ending them) and by the `ui` test.

ASK gets to a sound sooner.

- What the model read of Cnoidal's reference after START is saved on disk (about 1.2 GB, in
  `~/Library/Application Support/Cnoidal/Run/Reads`; only the latest is kept). START and a
  request that wakes the model from sleep put it back in under a second, where reading it again
  took about 25 seconds. A different model file, llama.cpp or reference reads afresh. A model
  that neither Cnoidal nor its script started (USE IT) is not asked to save or restore anything.
  `scripts/ai-server.sh` gives the model the same folder.
- For a new sound, the factory sound the model begins from goes into the synth as soon as it is
  chosen, and the page says "playing" and its name. The finished sound replaces it as part of the
  same undo step. After CANCEL or a failed answer the starting sound stays, and the note says
  so; if you change it by hand meanwhile, the answer waits for LOAD IT or KEEP MINE as before.
- The model is asked for a plan of at most 15 words and notes of one short sentence plus what
  each macro does, and its numbers have at most four decimals, so there is less to write.
- Checked by the tests with a scripted model server and scripted replies (saving, restoring, a
  read saved under another name, waking, the early sound and undo, CANCEL and a hand edit after
  the early sound), and by `assist-live` against the real model on an M5 Pro, with nothing else
  using the model: the first START took 25.9 s, the next 1.8 s; waking for a request took 1.2 and
  1.8 s; the starting sound went in 7.6 and 6.5 s into a new sound, which took 28.6 and 50.6 s in
  all. `assist-live` shows the starting sound as it goes in.
- The shorter replies, on the 30 requests of `Tests/ai-descriptions.txt` with the old wording and
  the new: plans of 12 words on average where they were 24, notes of 14 where they were 19,
  replies about 8 % shorter. The time per request did not measurably change (35.4 s a new sound
  both times; the runs differ more by how many repairs they needed than by the wording), and
  neither did the aims missed (1 and 2) or the repairs (9 and 10). Thirty unseeded requests cannot
  show a small difference either way: the scoring harness is the place for that.

ASK makes changes you can hear, writes modulation in musical units, and no longer names a synth
sound after a real instrument (`docs/ask-plan.md`, step 2, the smallest fixes, after the bench's
first run was listened to).

- A route's depth is written in octaves into a cutoff, a frequency or a rate ("2 oct" takes
  400 Hz to 1600), in semitones or octaves into a pitch ("0.3 st", "-2 oct") and in cents into
  a fine tuning, instead of a fraction of the setting's whole range that the model had to work
  out ("a semitone is 0.0104"). The grammar asks for the unit each destination takes, the
  current sound's routes are shown to the model the same way, and a route repeated as it was
  shown keeps its exact depth. Every other destination keeps the fraction, and a reply written
  with fractions still reads as before.
- A sound too quiet to be levelled up to the others, even with the overall level as high as it
  goes, is sent back to the model to be made louder at its source: listening round 2 heard a
  rimshot ASK made "way too soft", a 50 ms tick through a narrow band-pass. The reference says
  how a rimshot, a clap or a snare is built. The ASK bench's clip for a sound that glides plays
  its notes overlapping, so the slide is heard; played apart, as before, it never slid.
- The reference has a section on changes that are heard: more or less reverb, delay, release,
  vibrato, movement and distortion at least double or halve what makes them, with sizes for each.
  A pluck's "longer release" lengthens its decay, since the note has died before the key is let
  go. An aim for a longer or shorter tail is at least twice or half the one before.
- A change too small to hear goes back to the model once, like any other miss: brighter or darker
  by less than a third of an octave (two thirds for "much"), the sizes the bench holds results to,
  or a tail meant to be clearly longer or shorter that went less than half the way.
- A name, category or notes that promise a real instrument (piano, cello, horn, kick, the
  categories Keys, Strings and Brass) go back to the model unless an oscillator plays a factory
  sample of that instrument, by the preset style guide's rule (the Felt Piano sample does not
  count: it does not sound like a piano); so do a maker's or a model's name
  (808, Juno, Rhodes), from the same list the factory bank is held to, which now lives in
  `Source/Plugin/NameRules.h`. A change to a sound is held only to the name it gives, not to the
  one it already had.
- A change that moves the settings of a module that is off (an effect, a filter, an oscillator,
  the sub or the noise) and leaves it off switches it on, when every number it moved went up: in
  the second listening round, "more reverb" twice doubled the decay and mix of a reverb that was
  off, and the sound did not change. A change that turned any of them down ("less reverb" on a
  sound with none) leaves the module off, since off is already least, and an effect with no room
  in the rack stays off.
- Checked by `assist-check`: the unit each destination's grammar takes, each unit's depth, the
  units refused, the octaves the model is shown and a route repeated in them, the names, and the
  modules a change switches on.
- On the bench against 1.2.0's own bank (60 lines of each list, two seeds), new sounds came 4 s
  sooner (40 s) and changes 2 s sooner (11 s); replies named after an instrument went from 44 to
  15, each of those 15 on a sample of it; the round trip ranked the right sound a little nearer
  (median 77 against 87, within the spread); held-out expectations met went from 24 to 23 of 27
  in each seed. Fewer round-trip answers were filed in the bank's own category (68% against
  79%), all of it from three wavetable sounds that bank still filed as Brass or Keys, which the
  bank has since been refiled to match.

ASK finds a starting sound from the words a musician uses, not only the bank's own words
(`docs/ask-plan.md`, "Search: synonyms and embeddings", Part 1).

- A table of synonyms (`Assets/Assist/synonyms.txt`, 230 lines) maps what people type to the
  words the factory sounds are described and tagged with: "rage" to trap and detuned, "uk drill"
  to drill, slide and glide, "2am" to night, "talkbox" to voice and formant, "sub" and "808" to
  the Bass category. When ASK lists the 30 sounds the model may start from, a word reached
  through the table counts half as much as the word typed, once for each word or phrase asked,
  and not at all when the word itself was found. A line whose every word is a category
  ("electric piano" = Keys) counts as the category typed. A word after "no", "not", "without"
  or "less" ("no reverb", "not too bright") is not counted, as typed or through the table.
- `CnoidalTool ask-bench retrieval` scores the shortlist alone, without the model: where a
  request's own sound would come in the list, with sounds named or heard alike as it left out.
  `CnoidalTool shortlist --why` shows what each listed sound scored, and on which words;
  `CnoidalTool vocab --check` holds a synonym table to the bank's own words.
- On the round-trip requests the list leans better (the best of the first 5 nearer for 16
  requests, further for 7); no request in musicians' words falls back to filler, where 3% did.
  On the full bench (60 lines of each list, two seeds) nothing measured moved beyond chance: the
  model began from another sound for 9 of 60 round trips, 4 nearer and 5 further, and held-out
  expectations met stayed at 23 and 21 of 27.
- Checked by `assist-check` (the table reads with nothing left unread, and a made-up bank for
  each rule above) and by `ask-bench check` (the retrieval figures on a made-up bank).

ASK catches two more changes that cannot be heard (found by ear in round 2, part B: "more reverb"
on a music box had no reverb at all).

- A change that moves the settings of a module it leaves switched off, and that ASK does not
  switch on itself (above: some of those settings went down, or an effect had no room in the
  rack), is sent back to the model, which switches the module on or leaves its settings alone.
  Before either fix, 10 of 303 changes in earlier bench runs left a module off like this, every
  one of them a reverb or delay.
- A note that has died away under the key, such as a pluck, a bell or a music box, has no tail
  after the key to measure, so ASK's own listen let a longer or shorter tail on one through
  unchecked. How long it rings from the strike is now compared instead, and a change too small
  to hear is sent back, as it already was for held notes.
- Checked by `assist-check`. Not yet run with the model or listened to.

A fourth page, ASK: type what you want to hear and a language model running on this computer
writes the sound into the synth, so it can be played at once; follow-ups such as "brighter"
change the sound that is loaded. Nothing is sent anywhere.

- It needs llama.cpp (`brew install llama.cpp`) and a model file of about 17 GB. Cnoidal
  installs and downloads neither; the manual says where the file goes.
- START on the page loads the model, which takes under a minute and about 17 GB of memory.
  After 15 minutes without a request the model unloads itself; STOP ends it at once. It keeps
  running when the window or the host is closed, until STOP.
- NEW begins from the factory sound closest to the description. CHANGE works on whatever is
  loaded, including a preset of your own and anything moved by hand.
- Every answer is one undo step, lists what it changed with old and new values, and shows what
  the sound measured as. SAVE AS... files it in your presets.
- The model cannot hear, so each answer first states what the sound should measure as (how
  fast it starts, whether it holds under the key, how long it rings, brighter or darker than
  before). The result is measured against that; a clear miss goes back to the model once, and
  anything still off is listed under the answer as "Off its aim".
- A new sound takes about 20 to 30 seconds on an M5 Pro and a change to one about 10; longer
  on a Mac busy with other work.
- Checked with prepared replies and, without a window, against the real model, including
  thirteen requests scored against what a listener would expect of each (34 and 35 of 35
  expectations met in two runs). START and three answers were tried once in the standalone
  application. Not tried in a host yet, and nobody has judged the current sounds by ear: the
  scoring covers how a note starts, holds and ends and whether it got brighter, not character.

A new interface, the Tide chart: the window is drawn like a nautical chart, in ink on paper with
one orange for whatever moves or is on. Only the interface changes: presets, saved projects,
automation and MIDI assignments work as before.

- Hairline faders replace the knobs. Modulation shows as a shaded band along the fader and a
  short code tag after its label (E1, L1, M1, Vel ...); drag the tag to set the depth,
  double-click it to remove the route. The code bar replaces the row of modulator chips.
- The pages are now VOICE, EFFECTS and ROUTING (they were SYNTH, EFFECTS and MATRIX), each
  divided into numbered sections.
- The oscillators open one row at a time: a row shows its six main controls, and opening it
  shows all of them, with the other two rows folded to a line.
- The keyboard is larger and stays in view under the preset browser and the wavetable editor.
- OCTAVE < > in the Play row moves the on-screen keyboard's four octaves (C1 to C5 at 0) up or
  down by an octave, from -3 (C-2 to C2) to +3 (C5 to C9), so the keys reach MIDI notes 0 to 120.
  The octave is saved with the project.
- The preset browser covers the page, numbers every preset (Nº 021; your own are U 001 ...),
  and draws each one's first wave.
- The ROUTING page draws every route as a map from sources to destinations.
- `•••` > Night chart switches to light ink on a dark chart, for every Cnoidal window.
- The application icon matches: the header's three crests in ink on a paper tile, over a fader
  with its orange cap (it was the old single crest in blue on a dark tile).
- The typefaces are IBM Plex Sans Condensed and IBM Plex Mono (SIL Open Font License); Inter is
  no longer used.

The synth is now called Cnoidal. It was called Soliton before.

- Presets end in `.cnopreset` and your own sounds are kept in `~/Music/Cnoidal`. A preset saved
  under the old name still loads: import it, or drop the `.solpreset` file on the window. To
  keep your own sounds, wavetables and samples, rename the folder `~/Music/Soliton` to
  `~/Music/Cnoidal` and change the ending of the files in `Presets` to `.cnopreset`.
- A host sees Cnoidal as a new plug-in, so a project that used Soliton does not pick it up by
  itself.

Five factory presets have new names, so that none is named after another company's
instrument: Solina is now Seventies Pad, Clavinet is Funk Quack, 808 Long is Boom Bass, Kick
808 is Kick Boom and Hoover Drive is Rave Drive. They sound as before. A project or preset
saved with one of them loads unchanged and keeps the name it was saved under.

For developers: `scripts/ai-chat.sh` opens the same conversation in the terminal and writes
each reply as a preset and an audio file. `cmake -DCNOIDAL_ASSIST=OFF` builds the plug-in
without the ASK page (see the README).

Fixes for crashes, hangs and stuck notes, found by reading the whole code and by tests that
feed the synth damaged and hostile input. These fixes change no factory preset (each one is
now compared with a recorded fingerprint on every test run); the sounds changes below do.

- A value that is not a number, from a damaged preset or project, a typed "nan", a host's
  clock or a reply from the model, no longer silences the synth until it is reloaded. On Intel
  Macs the same values could hang or crash the audio thread. This covers S1 / S2 steps too: a
  step value or chance that is not a number loads as the step's default.
- A preset file or project state made of thousands of nested brackets no longer crashes the
  host, and one that unpacks to gigabytes is refused. Presets over 8 MB and states over 16 MB
  are not loaded.
- A sound file whose header claims more audio than the file holds, or an impossible sample
  rate, no longer makes the synth reserve gigabytes of memory. Sample rates from 1 kHz to
  768 kHz are accepted, and a floating-point file with enormous sample values is brought
  within 18 dB over full scale.
- Changing VOICE MODE with a key held no longer leaves the note sounding after the key comes
  up.
- In MONO and LEGATO, a key pressed in the last instant of the previous note's release is no
  longer silent.
- With the arpeggiator on and the pedal down, the arpeggiator's notes keep their length. They
  used to pile up until the pedal came up.
- A LOOP END moved behind the play position (by an LFO, automation or a shorter sample) no
  longer makes a loud click.
- Bypassing the plug-in clears delay and reverb tails. An old tail used to play when the
  bypass ended.
- The window opens at the size it was saved at. It used to open small and overwrite the saved
  size.
- The preset list no longer reads memory that is not set up yet while the browser is built.
- ASK: STOP could end an unrelated program if the model's server had crashed and its process
  number had been given to something else; the page then also showed "loading" for good. The
  server is now known by its process number and the moment it began, and anything else is
  left alone. The file that records this, and the server's log, moved from the shared
  temporary folder to `~/Library/Application Support/Cnoidal/Run`, which only you can read.
  A server started by an earlier version shows as running but has to be stopped where it was
  started.
- ASK: an answer that still plays as silence after two corrections is not loaded.
- ASK: an answer that arrives after you changed the sound in the synth is not loaded over
  your changes. The page offers LOAD IT and KEEP MINE.
- `scripts/ai-server.sh` unloads the model after 15 minutes without a request, as START does,
  says "ready" only for the server it started, and keeps its record of a server that did not
  stop.

ASK: how the plug-in talks to the model's server.

- START runs the model on port 8090, or on a free port of its own when something else holds
  8090, with a key made for each launch; requests carry it, and what answers is taken for the
  model only if it accepts the key and holds the model that was started. Anything else on port
  8090 is shown as "Not started here" and sent nothing until you press the new USE IT button.
- Requests go to 127.0.0.1 and nowhere else, follow no redirect and no proxy, and are held to
  limits: an answer of endless length, one that trickles out or one that never comes no longer
  hangs or fills the page. A reply counts only when the server says it has finished; a broken
  connection or a server that went quiet is reported as such, and a request has ten minutes in
  all. A server that hangs up while a request is being sent no longer ends the host.
- START runs `llama-server` only if it, and the folder it is in, belong to you or the system and
  nobody else can change them, and gives it an environment of its own. It refuses a llama.cpp
  older than the 1.2.0 it was tried with. The page shows which program START runs.
- Every Cnoidal using the model holds a lease on it: STOP warns when another is using it (STOP
  FOR ALL stops it anyway), the last one to close stops a model that START loaded, and a model
  left asleep after a crash is stopped by the next ASK page that looks.
- CANCEL takes back a request still waiting behind START at once, and stops one being played
  and measured; STOP reaches the reading of the reference after START. A long conversation
  about one sound no longer outgrows what the model can read.
- The manual and README say where to get the model file, its size and checksum, and which
  llama.cpp was tried. Help texts suit each system and no longer name developer scripts.

The plug-in and its saved state.

- Samples of your own are kept in your Samples folder: one loaded from anywhere else is copied
  there, and a sound names it by its name in that folder. A preset can no longer make Cnoidal
  open a file elsewhere on the computer; such a sample shows as missing, and **Find** in the
  oscillator's list picks the file and copies it in.
- A learned MIDI controller moved by recorded data while the song plays no longer fills the undo
  history, marks the sound as edited, or opens gestures a host could record. Host automation no
  longer marks the sound as edited.
- Presets, the settings file and wavetables are written whole or not at all: a full disk no
  longer cuts a preset short or empties the settings. A preset save that fails no longer renames
  the sound.
- Preset names and categories can no longer lead outside the preset folder (`~`, `..`).
- MIDI assignments made in the standalone application and a host at the same time are kept.
- A note-off sent in a block of no samples is no longer lost; a controller's value no longer
  holds off automation in an offline render; the on-screen keyboard no longer makes the audio
  thread wait.
- A project saved by a newer Cnoidal keeps its sound here and is saved back unchanged until you
  change something; the window says so. Loading a preset tells the host the sound changed.
- A project from a newer Cnoidal that this version can read only in part (it holds controls,
  choices, routes, effects or more macros that this one does not have) plays what this version
  knows, the window says some of its settings are not used, and it is saved back as it came
  until you change something, so opening it here and saving does not take those parts away. A
  preset like that loads with the same note. A newer version can mark what it saves as needing
  a newer reader, and then this one keeps it unread.
- A host that saves while a preset loads, or that lets go of the plug-in on another thread, no
  longer catches it half-way.
- Instances no longer read the whole preset folder when they are made, and presets loaded from
  the browser read their samples without stopping the window.

Sound engine fixes that change how some sounds play. Saved projects load the same settings, but
twelve factory presets sound different: the nine named under noise, Dotted Motion, Laser Zap and
Acid Arp. Some thirty others measure a little differently, by at most 0.35 dB in level and 0.8 dB
in any part of the spectrum that matters.

- Noise sounds the same at every QUALITY setting. It used to get quieter and change colour at 2x
  and 4x (white noise 3 dB quieter at 2x and 6 dB at 4x, brown noise's corner moving from
  164 Hz up to 609 Hz), so changing QUALITY or the project's sample rate changed the balance of
  any sound with noise in it. Each type keeps the level it had at 2x, the default, and pink,
  brown, blue and crackle get back the colour they were designed with. Comb Pluck, Clap,
  Snare Tight, Hat Closed, Hat Open, Radio Static, Noise Sweep, Downlifter and Impact change.
- An envelope or LFO on a wavetable's POSITION now sweeps smoothly through the frames; it used to
  move in steps, with a jump at each new frame. Moving AM or RM depth no longer makes zipper
  noise. Dotted Motion loses some grit above 6.4 kHz, and the first 4 ms of Laser Zap are about
  3 dB quieter.
- A sample, or a wavetable with no warp or FM, fades between its band-limited copies as the
  pitch moves instead of switching at once. A bend, glide, vibrato or unison detune across a
  switch point used to make the top of the sound appear and vanish. At QUALITY 1x a sample
  played above its root still loses some of its top end.
- The factory's looping samples no longer skip a frame each time round a loop over the whole
  sample, and their copies for higher notes are made round the loop. X-FADE now works when the
  loop begins at the very start of the sample (LOOP START at 0, the default): it used to do
  nothing there, and the loop clicked. When the loop also runs to the very end (LOOP END at
  100 %, also the default) of a sample of your own, the loop starts later by the length of the
  fade, so that there is something to fade from.
- Granular: grains near the end of the sample are no longer cut short, and backward grains there
  no longer vanish. At the default POSITION half the grains were affected, about 3 dB quieter.
- Sample unison voices start up to 5 ms apart, so UNISON with little detune no longer makes a
  sample up to 11 dB louder than one voice.
- The sub oscillator's triangle no longer aliases on high notes (the loudest unwanted tone was
  33 dB below the loudest harmonic; it is now 48 dB below).
- Routes from a macro, the mod wheel or any other source to a free-running LFO's RATE or SMOOTH
  now work. They showed on the panel and changed nothing.
- A key sent twice and let go once no longer leaves Glide Legato Only gliding on every note
  after it, and a note-off for a key that was not down no longer restarts a legato note.
- The arpeggiator, synced LFOs and the synced delay follow tempos down to 1 BPM. Below 20 BPM
  they used to run out of time with the song.
- The reverb at sample rates above about 90 kHz, and the chorus at very low ones, have the room
  their modulation needs: at full settings they could read the wrong end of their delay lines.
- Changing QUALITY or switching the delay off no longer does a large amount of work in one audio
  block, which could cause a dropout at small buffer sizes, and the first granular note no
  longer builds a table on the audio thread.
- The factory presets these changes moved are levelled again, as the whole bank is: Acid Arp
  is 1.3 dB louder (the steps in its wavetable sweep made peaks that held it down), Hat Closed
  1.5 dB, Hat Open 1.1, Comb Pluck 0.9 and Radio Static 0.6 dB louder, Clap 1.9 dB and Snare
  Tight 0.8 dB quieter, and Gamelan, Riser, Laser Zap and Noise Sweep move by 0.3 dB or less.
- Sounds with noise, and samples and wavetables near a switch point, need a little more
  processing: the whole factory bank takes about 2% longer to render.

The window.

- A click on ROUTING no longer sends typing into the Author box, where a press of the space
  bar meant for the host used to end up. Author and Notes are saved as they are typed and when
  the window closes, and a burst of typing is one step for undo.
- Night chart repaints the open windows in place, so the wavetable editor and a half-typed name
  stay as they were. The selected tab's underline and the browser's scroll bar no longer keep
  the day chart's look.
- The browser draws each sound's wave from one frame of its table, without building whole
  wavetables or holding up a preset that is loading: the pictures are ready in a fraction of
  the time.
- A drag that the window closing, the mouse wheel or a second pointer cuts short always tells
  the host the change has ended, so touch and latch automation no longer stay engaged. A window
  closed with the mouse button down no longer joins later changes into one undo step.
- A sound saved while the browser is open appears in its list straight away, under the chosen
  category. The oscillator's picture can no longer show the waveform of a sample loaded
  earlier.
- Fonts are made and labels measured once rather than at every repaint, and a mouse move over
  the wavetable editor's wave redraws only the pen, which lightens the work of an open window.
- The About box closes on a click anywhere, its card included, as it says.
- Screen readers (VoiceOver) can read and set every control: its name, what kind of control it
  is and its value. Buttons that show an icon have names. Moving through the controls with the
  keyboard is not supported yet, and the messages at the foot of the window, the ASK
  conversation and the faders' right-click menus are not read out yet.

Fixes to the sound engine. Presets and saved projects load unchanged. Sounds that use Sync, Flip
or FM on a wavetable come out cleaner than before, and FM on a bright wavetable darker.

- Sync and Flip no longer add tones that do not belong to the note (aliasing). At 2x and 4x
  QUALITY such tones are now below -80 dB up to F5, from about -20 to -45 dB before, while the
  harmonics of the sound itself stay within 0.1 dB. (C3 is middle C.) Without oversampling
  there is less room to work in: at 1x Flip is as clean up to C5, Sync up to F3, and from C5 up
  Sync is no better than it was. Sync Smooth, which was cleaner to begin with, is treated the
  same way at 2x and 4x and left alone at 1x.
- FM of a wavetable with many harmonics, by a sine or another plain wave, no longer aliases.
  The oscillator now plays as many of the wavetable's harmonics as the modulation leaves room
  for, so deep FM on a bright wavetable sounds darker than it did. At 2x a saw wave modulated
  by a sine measures around -90 dB at most settings, from -30 to -55 dB. FM on a sine wave
  sounds as before. So does what the modulation adds by itself, whatever is modulated: a bright
  modulator such as a saw wave, and very deep FM on high notes at 1x, alias as they did.
- FM from an oscillator, sub or noise source that is switched off no longer dulls the sound.
- Loading or editing a wavetable or sample while notes sound no longer cuts a gap of up to 15
  samples into every note.
- Granular: asking for more than 48 grains at once (SIZE times DENSITY) no longer makes the
  sound quieter, by up to 5 dB. Past 44 grains at once DENSITY now has no further effect.
- An oscillator that uses Sync, Flip or FM needs somewhat more processing than before, most of
  all on high notes and with FM on a bright wavetable. Other oscillators cost what they did.
- The manual gave the number of built-in wavetables as 63. There are 66.

The factory presets are levelled by how loud they sound rather than by a plain meter, and some
were fixed. Your own presets and saved projects are not changed.

- Each preset's master volume is now set with a K-weighted meter (ITU-R BS.1770), which counts
  deep bass less and the upper range a little more, as a listener does. The plain RMS meter used
  before let bright sounds play up to 6 dB louder than they measured and deep ones about 3 dB
  quieter. Most presets moved by half a dB or less. The largest moves: Noise Sweep 4 dB,
  Crash 3.6 dB and Ice Bells 3.3 dB quieter; Kick Boom 3.8 dB and Fat Mini 2.1 dB louder. Crash
  used to sound about 9 dB louder than Kick Boom, and now about 2 dB. Sounds made on the ASK
  page are levelled the same way.
- Comb Pluck plays one string instead of two: its pluck is the same burst of noise on both
  sides. It sounded hollow in mono, because the two strings partly cancelled.
- Dirt Saw, Reese Engine and Wobble Bass keep their unison narrower, so their low end holds up
  in mono. The octave-down layers of Rave Drive, Stadium Saws, Dark Matter, Evolving Tables,
  Scoring Stage, Late Vibrato, Wind Tunnel and Monks are narrower for the same reason, as is Dark
  Matter's brown noise.
- Fat Mini, Rubber Band, Hollow Body, Soul Pluck Bass, Neuro Stab, Growl Machine, FM Bass, Glassy FM
  and Driven Tremolo start every note at the same point of the wave, so each note hits the same way.
  Before, their oscillators started at random points and the attack changed from note to note.
  The other basses already worked this way.

The reverb is rebuilt. Presets and saved projects that use it will sound somewhat different.

- A centred sound's reverb no longer leans to one side. Before, it leaned by up to 12 dB one
  way or the other depending on the note, because the two sides of the tail rang at different
  pitches. Now both sides ring at the same pitches and differ only in phase, and a centred sine's
  reverb stays within half a dB of centre on every note. Played as held notes and chords, ten
  factory presets leaned more than 2 dB on some note; two still do, because a sound and its
  reverb add up differently at each pitch.
- A sound panned hard to one side gives a tail that leans 6 dB its way. Before, it leaned
  between 1 and 6 dB, depending on the settings.
- Below 150 Hz the tail is mono, so its bass no longer partly cancels when the mix is heard in
  mono.
- The tail is denser (sixteen delay lines a side instead of eight for both), and MOD moves it
  twice as far, so a held note's reverb changes less from one note to the next. At high MOD
  settings the tail wavers in pitch more than it did.
- Decay time and overall level are as before, within a fraction of a dB; the tail is nearly as
  wide as before; and a wide sound gets as much reverb as a centred one.
- The reverb needs about four times the processing it did, still under 1 % of one core.
- The factory presets that use the reverb were levelled again. 97 moved, 83 of them by a dB or
  less; the largest moves are Granular Cloud 2.2 dB louder and Whistler 1.9 dB quieter.

Fixes from a third read of the whole code (2026-12-29). Five factory presets were levelled again:
Digi Pluck 0.7 dB quieter, Laser Zap 0.5 dB louder, Liquid 0.2 dB louder, Barking Chords and Acid
Arp 0.1 dB quieter. Broken Gate's M1 now smooths the gate; it did nothing. Other factory sounds
measure as before, within 0.2 dB.

- The arpeggiator no longer falls silent, or drops steps, when the host loops a region two arp
  steps long or less.
- Effects are on from the first sample after the host prepares or resets the plug-in; they used
  to fade in over 15 ms, so the first note of a bounce sounded different. Effect and master
  modulation now move in the same steps whatever the host's block size.
- A POSITION sweep is smooth in both directions, and the moments where a frame is crossed no
  longer bunch the other changes of that moment together (zipper noise).
- Raising UNISON on a Sample oscillator during a note no longer makes it about 12 dB louder.
- Notes that start within 30 ms of each other (a strummed chord) share a sequencer step. Routes
  to RATE of a tempo-synced Free LFO or sequencer work. A step that has not fired for two times
  round the pattern rests at 0, as the manual says.
- Sample loops: X-FADE now works with REVERSE on, and with LOOP START just above the start of
  the sample, where it used to shrink to nothing. A whole sample looped backwards no longer skips
  a frame each time round, and Ping Pong no longer jumps outside the loop when LOOP END is moved
  behind the play position.
- Imported wavetables whose frames are not 2,048 samples long are resampled without stray
  harmonics, and one broken sample no longer silences a whole frame.
- Changing a DIRECT route, or AM or RM depth on a sample or grain oscillator, no longer clicks.
  At high sample rates the reverb's bass for a centred sound is as at 48 kHz, and the flanger's
  slowest sweep no longer stops. A reset with the delay on no longer clears megabytes in one
  block.
- A wavetable drawing that has not been applied is kept when the window closes, a preset is
  loaded or stepped, a file is dropped or an ASK answer arrives, and is there again when the
  window opens. APPLY asks before it changes a table another oscillator plays, and a factory
  table opens for editing under a name of its own.
- The notice that a project was saved by a newer Cnoidal is shown; it was hidden. Such a
  project is also kept and saved back unchanged when this version cannot read it at all.
- A user preset that fails to load says so, and the arrows go on to the next one; they used to
  stop there for good. Presets chosen quickly one after another load the last one chosen.
- The preset browser notices presets added, changed or removed outside Cnoidal, and saving into
  a category typed in another case ("pads") files the sound under the existing folder.
- Audio Unit hosts are told when a wavetable, step pattern, sample or name changes, so they can
  offer to save. Not yet tried in Logic. Hosts show a preset's name as it loads and after SAVE.
- A key clicked on the on-screen keyboard is let go when the window closes, a host note on the
  same key no longer leaves it hanging, and clicks made while the host is not playing are not
  played late in a burst.
- Moving a fader while a MIDI controller moves it no longer leaves the host's automation gesture
  open, and values from presets, projects and the host come back exactly as they were set.
- Typed values take a decimal comma ("2,5k" is 2500) and refuse what is not a value ("440
  bananas"). Shift with a mouse wheel gives fine steps on macOS. Right-click on WAVE, SAMPLE or
  GRAIN opens the usual menu. Notes and author typed on the ROUTING page are in the sound at once.
- Screen readers are told the names of the page tabs, the oscillator type, the code tags and
  the rows of the preset browser.
- Samples: 12- and 20-bit files are refused instead of playing noise; an audio file over 32 MB is
  kept only as far as the sound uses it; a linked file, or one with ":" in its name, is kept
  correctly; and a damaged compressed file can no longer claim billions of frames. Clicking an
  oscillator's name no longer reads a huge folder at length.
- A settings file that cannot be read is kept beside the new one as `Settings.damaged.json`;
  it used to be overwritten, losing MIDI assignments and the default author. (In the Windows
  build, not released yet, two programs no longer overwrite each other's settings.)
- A saved project far larger than any real one is refused at once; it could take gigabytes.
  A plug-in closed from another thread no longer waits without limit for the window's thread.
- ASK: a reply that never ends is cut off at 64 MB; START runs the program it checked; two
  STARTs at once (two windows, or a window and the script) begin one server; a server stopped
  from elsewhere does not linger as a finished process in the host; closing the window while
  STOP waits no longer holds up the host; CANCEL reaches a long request the server has stopped
  reading; USE IT stays with the server that was chosen, and stops if another takes its port;
  a reply cannot change the limiter, tuning, MPE, oversampling or macro knobs; and a listen cut
  short by CANCEL is not taken for a measurement.
- ASK on Linux (a build not released yet): START works where `/bin/sh` is dash, and a server
  is not lost when the clock is set. `scripts/ai-server.sh` works in any language setting, uses
  the plug-in's folders, and takes turns with START.
- Development: CI checks each pull request once; the build without the ASK page is loaded and
  validated; the installer is built and checked in CI; a release checks that JUCE and the CLAP
  extensions are the published ones and that its tag is at the source address; the tests' time
  limits stretch for the sanitizers and Rosetta; the preset fingerprint also covers stereo and
  tuning to a few cents; `CnoidalTool presets` swaps the whole folder at once and leaves a
  folder of someone's own presets alone without `--replace`.

Fixes from a fourth read of the whole code (2026-12-30).

- A preset, sample, wavetable or settings file that is really a pipe or a device (one made with
  `mkfifo`, or a link to `/dev/zero`) is no longer read. The preset browser leaves it out,
  loading or dropping it is refused, and a settings file like that reads as no settings. Before,
  Cnoidal waited on it without end, or read it without end, and the window stopped responding.
- A host that closes the plug-in from another thread while the window is loading a sample,
  wavetable, preset or project no longer crashes. The plug-in waits for that load to finish,
  and refuses loads asked for while it closes.
- ASK: when a server that START began stops, ASK shows the last line of its log. A log that
  ended in something other than text, or partway through a character, crashed the plug-in at
  that point.
- Development: the tests never touch your own Cnoidal folder. Under ctest they ignore an
  exported `CNOIDAL_USER_DIR`, `CNOIDAL_AI_RUN_DIR` and `CNOIDAL_AI_PORT`. Run by hand, they
  refuse `--real-user-folder` and a `CNOIDAL_USER_DIR` that is not an empty folder, and every
  `CnoidalTool` command refuses a `CNOIDAL_USER_DIR` that is not a full path.

Fixes from a fifth read of the whole code (2026-12-31). Two change factory sounds on purpose: the
Chorus no longer cuts a notch into the bass, so the 76 sounds that use it play their bass as it
is, and Hyper's level no longer climbs as DETUNE comes down. The sounds that use either were
levelled again, most by 0.4 dB or less: Singing Bell is 1.7 dB quieter, Velvet Pluck 1.5, Neon
Pluck 1.1 and Barking Chords 0.8 (their peaks had gone past the target), and Velvet Square and
Crest Pluck 0.5 dB louder. Acid Arp is 0.1 dB quieter, from the fix to note timing. Soliton Lead
and Jangle Pluck have BLEND 70 % instead of 60 %, so the new meaning of BLEND at UNISON 2 leaves
them as they were. No other factory sound changes. A project or preset of your own that uses
the Chorus, Hyper, or BLEND at UNISON 2 away from 70 % will sound somewhat different.

Sound:

- Turning resonance down no longer makes a spike. Turned down fast (by an envelope, an LFO or
  automation), the resonance already ringing in a filter was heard at once with the new
  weighting, up to 14 dB over the filter held at either end: RES on the voice filters and the
  FX Filter (BP, Notch, Peak, Morph, Formant), Q on the EQ's mid band (up to 27 dB) and RES on
  Vowel. It now carries on at the level it had and dies away. The comb filters too (6 dB).
- Changing a filter's type while a note sounds crossfades over 5 ms. The filter started the new
  type from silence, a step five times the sound's own, even from LP24 to LP12.
- The ON switches of the oscillators, the sub, the noise and the filters fade over 5 ms while a
  note sounds, and a voice that makes room for a new note fades out over 4 ms. Both stepped
  within a sample and clicked.
- Chorus: it works above 150 Hz, and the bass passes as it is. Low down its three taps cancelled
  into one still copy that cut a notch against the dry sound, 23 dB deep at 62.5 Hz at the
  default DELAY (the fundamental of B1 to C2).
- Hyper: its level stays about the same whatever the DETUNE. At DETUNE 0 it came out 7 to 9 dB
  too loud, and its bass 5.5 dB too loud at the default DETUNE.
- FREEZE on Grains and Spectral works after a reset, a bounce, or when switched on with the
  effect. A sound saved with FREEZE on played silence for good, or with Spectral a quiet,
  mistuned frame.
- Grains: SIZE turned down no longer makes a burst 10 to 12 dB louder for some 300 ms.
- No more zipper from automating Hyper DETUNE and RATE, Flanger DEPTH and STEREO, Tape WOW and
  FLUTTER, or Rotary DEPTH.
- Delay: a long time changed by a little lands where it is set. From 2000 to 1990 ms it stopped
  15 samples short.
- A host's reset or bypass leaves the sustain pedal, the bend and the wheel where the player has
  them; Stop still lets the pedal go. The notes after a reset were neither sustained nor bent
  until the pedal or the wheel moved again, and a pedal let go during a bypass stayed down.
- Mono restarts the envelopes on a key still held that it goes back to; with a plucked envelope,
  that key was silent. Legato still slides back.
- BLEND at UNISON 2, where it did nothing, sets how far apart the two copies sit: at 70 %, the
  default, as before; less draws them in towards the note; more spreads them a little further.
- A note keeps its timing wherever in the engine's control step it starts. Its envelopes and
  LFOs started up to a step ahead, and its onset sharper or softer, by where it fell.
- LFOs and sequencers start over at a reset, so a render after one plays as in a fresh plug-in.
- In a song that loops, the first note of each pass takes the dice (chance, random order) of its
  place in the song. It took those of the note before the loop point.

The plug-in:

- A preset, project or pasted text stuffed with made-up names is refused at once. One of 2.6 MB
  took 26 seconds to read, with the host stopped.
- A wavetable whose file is read only after the sound has changed (another preset, A/B, New
  sound, another table for that oscillator, the host) is no longer put into the new sound; a
  message says so and the copy stays under Source > User. A file dropped on an oscillator is
  read in the background as Import does, refused over 32 MB, and kept under Source > User.
- A learned MIDI controller no longer jumps back to its previous value for up to 33 ms while it
  is moved.
- Saving over a preset or the settings file when it is a link writes to the file the link points
  to. The link was replaced by a file, and the file it pointed to kept the old text.
- A category or name typed or pasted with accents keeps the browser's place.
- Where the host has made the decimal mark a comma, values are shown and read with a point:
  "2,50 kHz" read back as 20 Hz. Scala scales' cents too.
- A damaged project state that is not text, or JSON with a minus sign that starts no number, is
  refused before JUCE reads it.

The window:

- A right-click or Control-click never acts as a click. On a module's picture or buttons it opens
  that module's Copy and Paste menu; on tabs, the effect pool, the browser's list and the
  wavetable editor's drawing it does nothing. It removed routes and rack effects, flipped
  bipolar, drew, put an effect into a slot, and loaded the sound under it in the browser,
  dropping unsaved changes.
- The browser's pictures of your own sounds that carry wavetables unpack only the frame they
  draw. Every table was built, 600 to 800 ms each, in the background.
- About says the rack holds 24 effects. It said eleven.
- The wavetable editor takes the keyboard only once it is on the screen.

ASK:

- A slow swell in a kind the bank plays in short notes (chords, for one) is also played held, and
  levelled on the louder of the two. Held, such a chord swell came out 12 dB over the level the
  page showed, its peaks over 0 dBFS.
- The name check reads words. In notes, the keyboard's keys ("the higher keys"), a vibrato that
  kicks in, the resonator's tuned strings and a drum named by a sound that is not a drum no
  longer count as instruments. "808s", "Moogy" and "TR808" are caught. "Keys" needs an organ
  sample and "strings" the string ensemble, and an oscillator turned below 5 % vouches for
  nothing.
- An aim for a tail under 0.3 s counts as 0.3 s, so a short tail aimed at 0 is no longer a miss.
- A route written with an amount of 0 is removed, a depth that is not one plain number is refused
  with a reason, and CHANGES shows route depths in octaves, semitones or cents, leaving out one
  that reads the same.
- The plug-in no longer reads `CNOIDAL_AI_MODEL` or `CNOIDAL_AI_CONTEXT`; debug builds and the
  tools still do.

Development:

- `CnoidalTool ask` and `chat` keep what they make in the real user folder (`AI Sessions`, and
  `/save` into Presets). They saved into a scratch folder that was deleted when they ended.
- JUCE's assertions are logged in the test tool and the sanitizer builds, and
  `scripts/sanitize.sh` counts them as reports.
- CI: the thread sanitizer runs the tests where threads meet (with the whole suite it was
  stopped at 180 minutes); a pull request's runs are keyed on its number.
- Tests freeze the order VST3 hosts get the parameters in; the model server tests' waits scale
  with `CNOIDAL_TEST_TIME_SCALE`.
- `.gitignore` covers the private folders and the worktrees' links; every source file names its
  licence and points to `NOTICE.md`; three stale lines in the development docs.

Fixes from a sixth read of the whole code (2027-01-01). Three change factory sounds on purpose.
Spinning Chords, the one sound with the Rotary, has 1.6 dB less between 0.8 and 1.6 kHz and 0.2 dB
more below 400 Hz, now that the Rotary's two bands add back flat. Ghost Tape, the one sound with the
Resonator, moves by 0.06 dB at most. Metal Fog, the one sound that scans a sample backwards, speaks
after 0.69 s (it was 0.81 s) and moves by up to 0.7 dB in a band; the 16 other sounds that scan move
by rounding only (peaks within 0.15 dB). No other factory sound changes. A sound of your own that
uses the Rotary, the Resonator in FOLLOW Keys, a slow granular SCAN, or FREEZE saved switched on
will sound somewhat different.

Sound:

- A crash that could follow new wavetables or samples: when the host sent a block of no samples
  with notes in it straight after the swap, a note that took a sounding voice over read that
  voice's fade from the table or sample just let go. Voices now let go of the old ones the moment
  the new ones arrive.
- Resonator, FOLLOW Keys: a melody no longer leaves the output off centre. Each new key retunes
  the ringing strings, which left an offset for as long as DECAY: 6 dB under the sound at the
  defaults, close to full scale at DECAY 10 s. The strings' sum now passes a high-pass on its way
  out (20 Hz, lower for strings under 40 Hz).
- FREEZE saved switched on (Spectral and Grains): a sound with a slow attack, reopened or bounced,
  froze the quiet foot of its first note, 13 to 42 dB under what had been frozen. For a second
  after it takes hold, a clearly louder moment now takes its place, so it ends up holding the
  sound at its full level.
- Rotary: horn and drum are read at the same delay, so the two bands add back flat. With DEPTH at
  0 the sound was 10 dB down at 800 Hz; now it passes as it is.
- Hyper: changing VOICES while sound plays no longer jumps in level (up to 6 dB over either
  setting held). Each voice's share now glides.
- A filter's TYPE changed again within 5 ms of the last change (swept across several types) no
  longer clicks, up to 15 dB over either type held. The new type waits until the fade under way
  has ended.
- MODE changed while keys are held: the keys play on. From Poly to Mono or Legato the newest key
  goes on and the others wait behind it; from Mono or Legato to Poly every held key sounds;
  between Mono and Legato nothing is heard. (Every note was let go and the held keys stayed
  silent until pressed again.)
- Granular SCAN at slow speeds through long samples stood still (a minute of audio at 0.005x) or
  ran up to 30 % off. It now moves as the speed says.
- Arpeggiator with the song playing: a step no longer falls a sample earlier or later with the
  host's block size (at tempos that put the grid on whole samples, such as 120 bpm at 48 kHz).
  QUALITY changed while notes sound: the held notes start again on the same sample whatever the
  block size.
- 19, 24 and 31 equal steps and Bohlen-Pierce were refused when the host had set a locale with a
  decimal comma (German, French and many more). A PHASE typed back the way it is shown ("90°") was
  refused when the host had set a UTF-8 locale.

The plug-in:

- The host could freeze when it restored the plug-in's state on a thread of its own at the moment
  a knob was let go, A/B was clicked or a learned controller came to rest. (The step for undo was
  recorded under a lock that the restoring thread held while it set that very parameter.)
- Saving a preset, or a wavetable from the editor, over a link in the user folder no longer
  writes through the link unless it points to a preset (or WAV file) that is already there. A
  link to anywhere else is refused with a message, and the Save dialog says so beforehand.
- A project or preset with very long text in its name, category, author or notes could stop the
  window for seconds; such text is now cut to what the boxes take (64 characters; notes 2,000).
- "Find <missing sample>..." no longer resets the sound's ROOT and loop settings.
- A project state that cannot be read (damaged, cut short, or over a limit) is no longer dropped
  without a word and then overwritten by the host's next save: it is kept, saved back unchanged
  until something is edited, and the window says so.
- An emoji typed into the notes, the author, a macro's name or a preset's name on Windows could
  make the project open on Init the next time.
- MIDI learn takes the first controller that moves, and learns a 14-bit controller by its coarse
  half.
- "Reset all controllers" (CC 121) sent while the plug-in is bypassed lets the sustain pedal go.
- Host automation no longer takes a lock of Cnoidal's own on the audio thread for every value.
- A sample or wavetable file whose name starts with "~" is imported (its copy is named with "-"
  in that place). A sound begun in a new instance is saved with the effect order versions 1.0 to
  1.2 play it in. A preset with a number where a text belongs is read with the usual text, and a
  whole number of 19 digits or more in a preset, project or reply is refused instead of being
  read as some other number.

The window:

- On the standalone app's TEMPO a right-click (or Control-click) no longer changes the tempo when
  dragged, nor opens the box to type one in; a double right-click on a macro's name no longer
  opens its rename box.
- Browser: the first click on the sound an arrow key chose loads it again (it took two). A long
  name of one of your own sounds is cut short before its USER tag instead of being drawn through
  it, and a sound with a lot in it no longer runs down over the three buttons of ENTRY. When the
  presets folder holds more than 5,000 of your own sounds, the browser says so once as it opens.
- Every box that text is typed into has a name for screen readers.

ASK:

- A name the model gives a sound may not use tine, mallet, nylon, finger, fanfare, tubular or
  ensemble, as the bank's names may not. The model is told, and an answer that uses one goes back
  for another name. A name you give in the request ("call it Midnight Piano") is kept as typed.
- A sound in a kind played in short notes (Chords, Lead, Pluck, Bass, Keys, Bells) that starts
  late is no longer taken for silent and refused; it is levelled on held notes. So is a swell made
  by an LFO on a level or a cutoff, which used to come out 10 to 13 dB too loud.
- A change that takes away the sample that made a name, notes or category true (Hall Organ
  switched to a plain wave) is sent back for them.
- Name rules: genre words with an accent (mandelão, alté, musique concrète, raï) are found with
  or without it, and "Alt Bass", "Ra Pad" and "Sun Ra Drone" are no longer refused. A maker's or
  an instrument's name is found behind a typographic apostrophe or dash, an underscore, an accent,
  a capital in mid-word (MoogBass) or a number run into it (Juno60). Notes may say "held keys",
  "minor keys" or "a string of notes".
- A setting the model gives as null, a list, text that is no number or a number past every range
  stays as it was instead of going to its default; a route whose depth is of the wrong kind is
  kept; macros 5 to 8 are not renamed; a name is one line.
- Closing Cnoidal while ASK reads the factory sounds stops the reading at once, and the session
  always waits for its thread to end.

Development:

- A failed JUCE check (a "JUCE Assertion failure" line) fails the CnoidalTool run it happens in, in
  every build, not only under `scripts/sanitize.sh`. The four accented genre words that tripped
  one are written as UTF-8.
- `scripts/sanitize.sh` lets through the JUCE checks that the CLAP wrapper fails on purpose at its
  FIXME notes, as it lets through reports inside the third-party code JUCE carries. Its note on
  bypass failed one each time `clap-smoke` ran, so the address sanitizer job failed with every
  test passing. A check on any other line of the wrapper still counts.
- Tests that failed only on a busy machine: the engine's "no big clears" check judges each block
  by its quickest of four takes; the scripted ASK tests and the window test's ASK part wait for
  as long as the work is still being done instead of a fixed time.
- The engine tests gain a plain check for each of fourteen ordinary faults that the whole suite
  let through (master volume at its lowest, the output ceiling, Stereo PAN, Lo-Fi BITS, the sub's
  shapes, a stolen voice's fade, master TUNE, the compressor's knee, VIA, a release's start, an
  LFO's DELAY, the arpeggiator's Up/Down and SWING), and a stress case that swaps in tables and
  samples nobody else holds.
- Bank checks: "moving tone" no longer fails every short sound; `presets-quality` proves every
  category's limits and every check's reach; `presets-pre-plan` fails if the list of sounds from
  before the plan grows or shrinks. `fingerprint --write` lists exactly the sounds whose entry
  changes. `presets` clears what an earlier run left when it was stopped part-way.
- Bench: a held-out request that fails counts as missing its expectations; an unknown quantity
  before < or > is refused. Scorer version 3, so earlier runs need a rescore.
- `--hold-lease` lets only assist-server's own helper off the rule that a test never runs in a
  user folder that holds anything; `clap-smoke` runs in a scratch user folder; the uninstaller and
  installer tests no longer delete the folder they are given.
- `bootstrap.sh` and `package-macos.sh` say what is wrong when JUCE or the working tree has
  thousands of changed files. The Linux CI job prints each effect's cost.

The Spectral effect takes a third to a half of the processing it did. Its two sides share one
FFT each way, the FFT's twiddles come from a table, and while nothing moves the phases (SHIFT at
0, FREEZE off) each bin is scaled to its new size instead of being built again from cos and sin
of its phase, with no pow per bin for TILT. On a Mac, with Glacier's settings, it took 1.0 % of
a core and takes 0.29 %; with SHIFT or FREEZE, 0.9 % and 0.42 to 0.46 %. Pad / Glacier, the one
factory sound with the effect, took more than half again as much as Granular Voices on the Linux
CI machine, over the bank's CPU rule there. With SHIFT at 0 and FREEZE off the sound is the same
to within 135 dB. With SHIFT or FREEZE on, each bin's phase runs on and rounding grows into a
drift, as it already did between two builds of the old effect (they parted by 44 to 46 dB over 3
seconds of noise); the new one stays nearer the exact result than the old did. An engine test
holds the effect to the old one computed with exact FFTs, with one side silent and with a shift
switched on halfway, and fails when a sign in the split of the two sides is wrong. On the Linux
CI machine the effect now takes 1.0 % of a core and Glacier is within the CPU rule.

Fixes from an eighth read of the whole code (2027-01-02, of bdd20ca and main). No factory sound
changes. Each has a test that fails without it.

Saved work:

- The Save dialog and the save work out where a preset goes the same way. A category of spaces
  or dots looked to the dialog like the top folder while the save went into User and wrote over
  a preset there without the warning; "user" with another folder "User" could name another file
  than the one written. The save replaces only the preset the dialog said it would: one saved
  there from another window after the dialog looked is left alone, and the dialog says it is
  there, so SAVE again replaces it knowingly.
- A project saved by a newer Cnoidal is kept whole until you change something, A/B's other side
  and the rack included: a new control or key on the other side, another side only a newer
  version can read, and a new effect in the rack alone were dropped by the next save without a
  word. A preset with a new effect in its rack says, as it loads, that saving over it would lose
  it.
- A scale or keyboard mapping chosen (or reset) in such a project is saved with it; the project
  used to be handed back as it came, without the tuning, though the sound showed as changed.
- `CnoidalTool presets` checks its command before it touches anything, runs one at a time for a
  folder, and writes down the exact folder and bank file it builds and the names it moves the
  old ones to. A stopped run is undone or finished from that record alone. It used to delete
  anything beside the folder named like Presets.previous-* or Presets.building-* first, and a
  run that then refused its folder had deleted a folder of someone's own; and it deleted the old
  review folder before the new bank was in place, so a failure there left the two apart.

Host and editing:

- A learned controller's move that had not been passed on yet no longer wins over automation
  that came after it: a saved state held the older value, and the next tick put it back.
- A control held and moved while ASK works counts as a change from its first move: the answer
  (and a new sound's starting sound) waits for LOAD IT or KEEP MINE instead of replacing the move,
  and the move is one step of undo when the mouse is let go. A press that moves nothing holds
  nothing back.
- The browser's row, SHOW FILE and DELETE follow where the sound came from, not its name: a
  preset imported from elsewhere, a sound from ASK, or a preset whose file has gone, no longer
  point at one of your presets with the same name (DELETE could move that one to the Trash).
- Copying A to B tells the host the project has changed.
- After CANCEL, a new sound's starting sound never goes into the synth; one already playing
  stays, as before.

Playing:

- With the arpeggiator on, the pedal latches keys from the sample it moves at, so a key let go
  just after the pedal goes down is held at every host buffer size (at 256 samples it was
  dropped, at 100 kept). So does the pedal let go, and Reset All Controllers.
- MPE: the same pitch held on two channels is two keys in Mono, Legato and Arp, as in Poly;
  letting go of one no longer stops the other hand's note. Without MPE nothing changes.
- A block of more than 4096 MIDI events no longer loses note-offs: they are played in batches,
  so no note is left sounding. A flood of other events is still cut off at the same limit.

Settings, building and installing:

- A setting is written only holding the settings lock, waited for five seconds at most; without
  it nothing is written (a lock that could not be opened was written through, and the wait had
  no end).
- `scripts/install-local.sh` copies each bundle beside where it goes, checks that it is whole,
  signs it if its signature does not pass `codesign --verify --strict`, checks it strictly, and
  only then swaps it in, putting the old one back if the swap fails. It used to delete the
  installed copy first and say "installed" for a bundle that no host could load.
- Every macOS bundle is signed whole once built (with `CNOIDAL_SIGN_IDENTITY`, ad hoc by default),
  so the Audio Unit, CLAP and standalone app pass the strict check as well as the VST3, as built
  and as CI packs them; CI checks the bundles it uploads.
- `scripts/build.sh` and `scripts/sanitize.sh` switch the tests on in the build folder and fail
  when ctest finds none to run (a folder configured without them, a name that matches none), as
  CI's ctest steps now do too.

Fixes from a seventh read of the whole code (2027-01-01, afternoon). No factory sound changes.

Sound:

- The Tape Loop sample is 93,952 frames long, 16 more than before, a length each of its five
  reduced copies can halve evenly. At 93,936, played some 50 semitones above its root, the
  smallest copy met the loop's start half a frame early once a pass. Its note is 0.3 cents
  lower. No factory sound plays it yet. `CnoidalTool material` now fails a seamless sample whose
  length is not a multiple of 32.

The plug-in:

- A project saved before sounds carried a tuning, with A/B, plays both sides in its tuning; the
  side that was not playing came back in twelve equal steps.
- A preset whose file or category folder has a name of more than 64 characters is listed under
  the first 64, the name the sound then has, so a project saved with it opens as that preset
  again (the browser no longer marked it, and the arrows started from the top of the list).
- A preset that changes a tuning you have set says so at the foot of the window: "Tuning: 12
  equal steps (from the preset). Lock your tuning in the TUNING menu." Browsing from a scale to
  a sound without one put twelve equal steps back without a word.
- A tuning chosen after a save keeps the sound marked changed through undo and redo (an undo and
  a redo of an earlier step showed it unchanged), and so does a control let go after an undo made
  while it was held.

ASK:

- The sounds ASK offers the model to start from no longer look for a word the request turns
  around with "a" between ("not a bass"), after "don't", "isn't" or "never", or before "-free"
  ("reverb-free"). "A soft pluck, not a bass" was offered 17 Bass sounds out of 30.
- ASK reads a request's words the same in every host: a letter with an accent or a full-width
  letter is the plain letter, as in the name rules. In most hosts "cálido" was read as "c" and
  "lido", and "ｐａｄ" as nothing.
- A name counts as yours, and skips the name rules, only when the request gives that whole name.
  "Don't call it Juno", "do not name it", "the name ... is" and a question no longer count, and
  "call it Juno Dreams" no longer lets a sound be named "Juno".
- Name rules: a soft hyphen or a zero-width space or joiner inside a word no longer hides it
  (Moog Bass with one after "Mo" passed).

The checks for new sounds:

- A new template is judged as the category its line in `Tests/reference/new-sound-allowances.txt`
  names ("Basic Slide Sub: role: Bass"), and a new sound in a category the plan's table has no
  row for (a template without one, a misspelt category) is not solid. Templates were held to no
  limit, though the plan said they were.
- The style guide no longer says a sound built on the Felt Piano sample may be called a piano,
  which the name rule has refused since 31 December.

Development:

- The interface test deletes the five presets it saves instead of moving them to the Trash. On
  macOS a file anywhere on the start-up disk goes to the owner's own Trash, so every run of the
  test put five there.
- The CI workflow's header says what the last complete run showed: Windows and Linux pass every
  test.
- `Tests/ask-bench/unseen.txt`: 108 requests for the shortlist bench, written without seeing the
  synonym table, to judge the table on wording it was not written from.

Before release.

- Built with JUCE 8.0.18-security (was 8.0.13), which hardens reading VST3 state, JSON, text,
  Base64 and audio files, and clap-juce-extensions b37119e4, which fixes a CLAP window drawn at
  twice its size on Windows and Linux HiDPI screens.
- Messages at the foot of the window stay up long enough to read (up to 12 seconds for a long
  one), wrap onto up to four lines instead of being cut off, and are read out by VoiceOver.
- ASK: "No model file" says which file to get, how large it is and how much memory it needs;
  START also refuses an old llama.cpp that gives its version in the form used before 1.0.
- Only the code chips that show something when pressed (envelopes, LFOs, sequencers) tell a
  screen reader they are buttons.
- Import wavetable... checks the file before keeping a copy of it in the Wavetables folder, and
  does both away from the window's thread. It used to copy any file first, whole and on that
  thread: a file of gigabytes stopped the host while it copied, a pipe with an audio file's name
  stopped it for good, and a file that was then refused stayed in the folder, listed and failing
  each time it was chosen. Now a folder, a pipe or a device, a file over 32 MB and one that does
  not read as a wavetable are refused with a message and leave nothing behind, and only a file
  that was taken is kept. Checked by the processor test `wavetable-import`.
- A preset from a newer Cnoidal that cannot be loaded says to update; the message when all 64
  routes are in use names the ROUTING page.
- The installer puts the licence texts in `/Library/Application Support/Cnoidal/Licences`, and
  each plug-in and the application carry them too. Its first page names the version of the
  source and the trademarks it mentions. Hosts are given the project's web address.
- Copy on Env 4, LFO 4 or an effect from Chorus on no longer takes the host down while a drawn or
  imported wavetable is in the sound. It looked up an oscillator's table for every kind of module
  and read past the end of the list. Checked by the edits test, which copies every module while a
  drawn table plays.
- A/B: a switch keeps the undo history and is instant, drawn and imported wavetables and all.
  Each switch used to read the other side's tables in again, which took up to half a second and
  let earlier steps of undo go (with three such tables, five steps became one).
- Vowel and the EQ no longer run away when moved quickly. SHIFT on a fast square LFO could drive
  Vowel up to the output guard, which then silenced the held note, and the EQ's mid band swept
  the same way could blow up at 22.05 kHz. Both now use state-variable filters; held still they
  sound as before.
- Development: the processor test writes the files it imports in a temporary folder of its own,
  so copies running at the same time (ctest in another build folder or checkout) no longer
  overwrite or delete each other's files.
- `scripts/ai-server.sh` makes the server's log before it writes the process file, so a running
  server never shows without its log. (The processor test found one so on a busy CI runner.)
- Development: the level check's comparison of CPU load holds on a busy machine. A pack sound
  that seems to take too much of a core is played four times more, turn about with Granular
  Voices, and the quickest take of each is compared, instead of one take of Granular Voices
  from minutes before. It is skipped in a thread-sanitizer build, where the figures swing as
  far as the limit.

## 1.1.0

- Wavetable editor: draw the frames of a wavetable, set their harmonics, add, remove and
  reorder frames, morph between them, and hear the oscillator play the result while you work.
  Tables can be applied to the sound and saved as files for other sounds.
- Undo and redo (the last 100 steps) for everything done to a sound on the panel: controls,
  modulation, LFO shapes, effect order, names, wavetables, samples, and loading presets.
- MIDI learn: any control can follow a knob, fader or button on a MIDI controller. The
  assignments are shared by every instance and kept with the other settings.
- Presets and saved projects from 1.0.0 load unchanged.

## 1.0.0

First release.

- Three oscillators (wavetable, sample, granular), sub oscillator, noise.
- Two multimode filters with 18 types, series / parallel routing.
- Four envelopes, four drawable LFOs, 64-route modulation matrix, four macros.
- Arpeggiator, MPE, mono / legato with glide.
- Eleven effects in any order, master limiter.
- 66 wavetables, 24 samples and 152 presets built in; import of your own wavetables and samples.
- Preset browser with search; your own presets are kept as files in `~/Music/Soliton/Presets`.
- Resizable window, 75 % to 200 %.
- User manual and the licence texts of the third-party software built into the plug-in.
- Audio Unit, VST3, CLAP and standalone application for macOS 10.15 and later (Apple silicon and Intel).
