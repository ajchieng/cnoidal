// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Mirrorball": pack 13 of docs/presets-500-plan.md, for disco, Italo and hi-NRG,
// eurobeat, freestyle, boogie and electro-funk, filter house and nu-disco, city pop and future funk.
// Every sound is held to the plan's solid, polished and novelty checks as well as the style guide.
//
// It leans on the parts of the engine the bank barely uses for this music: the Filter effect (a
// third filter after the voices), the Flanger and the Phaser, the Rotary, the Vowel effect following
// the level (an envelope wah), and the arpeggiator driving a legato voice so its steps glide. No
// name carries a scene word: the scenes are in the tags and the notes.
//
// Full and solid, not washed out: each sound has a body layer (a triangle, sine or sub an octave
// down) under its character, Tape for density, the slow drift of the polish recipe, a mono low end,
// and at most a short room (M4 brings the space). The chords are wide, detuned and held up by that
// octave below, so they sit with the kept Pearl, Porcelain, Ribbon and Sway chords rather than the
// thin ones. Sequences and arps are rhythm on the notes held: roots, octaves and the odd fifth, never
// a tune or a chord change. Macros follow R8: M1 tone, M2 character, M3 time, M4 space (SUB on the
// basses).
//
// The brief, one line per sound (role, then behaviour):
//   Bass      Octave Shuffle (rolling sixteenths between the root and its octave, the off-beat one
//             accented, over a clean sub), Pop Bass (a soft square over a sine an octave down; hard
//             notes set off a filter pop), Wah Bass (a saw and square through the Vowel effect
//             following their own level: an envelope wah), Bubble Bass (a round sine and square
//             with a fast pitch blip at the front)
//   Sequence  Filter Loop (a chord pumping in quarters through the Filter effect, M1 the big sweep),
//             Strobe Steps (sixteenths through the notes held, every third accented, a slow deep
//             flanger), Cosmic Pulse (a pulse stepping through octaves and a fifth over a held
//             sine, a phaser turning every half bar), Ghost Gate (a chord gated in sixteenths with
//             ghost notes between the full hits)
//   Chords    Mirror Stab (a bright detuned stab through a flanger), City Night Chords (glassy FM
//             and a soft saw, chorus, quick), Sample Chop Chords (a chord dulled like a record
//             through the Filter effect and Tape, chopped by Stutter in eighths)
//   Lead      Vocoder Lead (the Vocoder Bands table through a formant filter, its formants
//             wandering), Spinning Lead (a driven sync lead through a fast Rotary), Glitter Lead
//             (a saw and a square an octave apart through a phaser), Space Glide (a sine-saw lead
//             with a long glide and one short echo)
//   Pad       Mirrorball Pad (a saw pad with a Pitch +12 shimmer, a flanger and sparkles of noise),
//             Plush Pad (a wide, ensemble-thick saw and pulse pad turning through a phaser), Satin
//             Pad (a silky FM pad whose index breathes once a bar)
//   Arp       Mirror Arp (up and down in sixteenths, flanger and ping-pong), Gliding Arp (the arp
//             plays a legato voice, so every step glides into the next), Glitter Run (thirty-second
//             notes of FM glints)
//   Pluck     Scratch Pluck (a muted, scratchy pulse and noise for sixteenth rhythm parts), Glint
//             Pluck (a snappy FM pluck with a pitch blip)
//   FX        Mirrorball Spin (a sparkling rise through a phaser and a flanger), Strobe Sweep (a
//             gated noise sweep whose gate speeds up to the drop)
//
// The plan's "Velour Pad" is called Plush Pad here: Soft Focus already has a Velour Pad, and two
// sounds cannot share a name.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // A sidechain-style pump over one beat: full on the downbeat, ducked just after it and back by
    // the end of the beat, so a chord still speaks at once.
    LfoShape pump()
    {
        LfoShape s;
        s.add (0.0f, 1.0f);
        s.add (0.04f, 1.0f);
        s.add (0.13f, 0.0f, 0.3f);
        s.add (1.0f, 1.0f);
        return s;
    }

    // A pulse that holds for a third of its step, then falls to a quarter: punchy without a spike.
    LfoShape pulse()
    {
        LfoShape s;
        s.add (0.0f, 1.0f);
        s.add (0.3f, 1.0f, -0.4f);
        s.add (1.0f, 0.25f);
        return s;
    }

    // One beat in sixteenths, the third (the off-beat eighth) accented: locked to the tempo, it
    // accents the same step of every beat whatever the arpeggiator plays.
    LfoShape offBeat()
    {
        const float levels[4] = { 0.35f, 0.15f, 1.0f, 0.25f };
        return LfoShape::steps (4, levels);
    }

    // A gate with soft edges, open for the first half of each cycle.
    LfoShape softGate()
    {
        LfoShape s;
        s.add (0.0f, 0.0f);
        s.add (0.04f, 1.0f);
        s.add (0.46f, 1.0f);
        s.add (0.54f, 0.0f);
        s.add (1.0f, 0.0f);
        return s;
    }
}

void addMirrorball (Bank& b)
{
    b.pack ("Mirrorball");

    // =========================================================================================
    // Bass: speaks within 10 ms, stops within 0.8 s; a clean, mono sub under every one
    // =========================================================================================
    b.add ("Bass", "Octave Shuffle", "A driving octave bass in rolling sixteenths for hi-NRG and Italo lines: hold one note and it bounces between the root and the octave above, the off-beat sixteenth hitting harder and brighter, over a clean sine sub. Move the root with the chords while the filter opens and closes across two bars by itself; hard notes bite more and aftertouch opens it. M1 tone, M2 accent, M3 length, M4 sub; the mod wheel adds resonance.")
        .wave (A, "Analog Saw", 0.0f, 1.0f)
        .wave (B, "Pulse Width", 0.35f, 0.5f).tune (B, 0, 0, 5.0f)
        .sub (SubShape::Sine, -1, 0.7f, true)
        .filter (0, FT::LadderLP24, 650.0f, 0.3f, 0.3f, 0.5f).gain (0, 4.0f)
        .env (1, 0.0f, 0.09f, 0.0f, 0.06f).mod (M::Env2, cut (0), oct (1.6f))
        .env (0, 0.001f, 0.14f, 0.5f, 0.08f)
        .arp (ArpMode::Up, Sixteenth, 0.55f, 2)
        .lfo (2, offBeat(), Quarter, LfoMode::Free)
        .modUni (M::Lfo3, cut (0), oct (1.0f))
        .amp (0.75f).modUni (M::Lfo3, pid::AmpLevel, 0.25f)
        .lfo (1, LfoShape::triangle(), Bars2, LfoMode::Free).mod (M::Lfo2, cut (0), oct (0.7f))
        .tape (0.0f, 0.01f, 0.4f, 0.0f, 0.15f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, reso (0), 0.35f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "ACCENT").mod (M::Macro2, driveOf (0), 0.3f).modUni (M::Lfo3, reso (0), 0.3f, M::Macro2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "disco", "electro", "punchy", "rhythmic", "analog", "arp", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Bass", "Pop Bass", "A round, bouncy square bass for boogie and electro-funk lines: a soft square over a sine an octave below, with a quick filter pop that only hard notes set off. Play lightly for a warm, rounded line and dig in on the notes that should pop; octave jumps and short notes suit it. M1 tone, M2 pop, M3 length, M4 sub; aftertouch opens it and the mod wheel adds a little growl.")
        .wave (A, "Analog Square", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.7f).tune (B, -1)
        .filter (0, FT::LadderLP24, 420.0f, 0.35f, 0.1f, 0.6f).gain (0, 6.0f)
        .env (1, 0.0f, 0.11f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (3.0f), M::Velocity)
        .env (0, 0.001f, 0.35f, 0.6f, 0.09f)
        .mono (0.0f, false)
        .tape (0.0f, 0.01f, 0.55f, 0.0f, 0.15f)
        .eq (0.0f, -1.5f, 0.0f, 300.0f, 120.0f, 6000.0f, 1.0f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, driveOf (0), 0.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "POP").mod (M::Macro2, reso (0), 0.3f).mod (M::Macro2, envP (1, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.3f)
        .tags ({ "disco", "electro", "warm", "punchy", "mono", "analog", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Bass", "Wah Bass", "A funky electro bass that says \"wow\" on every note: a saw and a square through the Vowel effect, which follows the note's own level, open at the hit and closing as it fades, over a clean sub. Play short, syncopated lines and let longer notes close down; hard notes open the mouth wider. M1 tone, M2 wah, M3 length, M4 sub; aftertouch and the mod wheel open the filter under the wah.")
        .wave (A, "Analog Saw", 0.0f, 1.0f)
        .wave (B, "Analog Square", 0.0f, 0.55f).tune (B, 0, 0, -4.0f)
        .sub (SubShape::Sine, -1, 0.7f, true)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.0f, 0.4f).gain (0, 6.0f)
        .env (0, 0.001f, 0.32f, 0.35f, 0.1f)
        .mono (0.0f, false)
        .vowel (3.6f, 0.45f, 0.0f, 0.5f, 0.0f, -0.85f, 0.7f)
        .tape (0.0f, 0.01f, 0.4f, 0.0f, 0.15f)
        .stereo (1.0f, 150.0f, 0.0f, 2.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Velocity, envP (0, EnvP::Sustain), 0.15f)
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "WAH").mod (M::Macro2, pid::VowelRes, 0.3f).mod (M::Macro2, filterParam (0, FltP::Level), 2.5f / 36.0f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "electro", "disco", "punchy", "hollow", "mono", "analog", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Bass", "Bubble Bass", "A round, bubbly bass for boogie and future-funk grooves: a sine and a resonant square that blip up into every note and bubble down as they settle, a triangle an octave up for body, a clean sine sub an octave down, and a short legato slide between notes that overlap. Play bouncy lines and let the overlaps slide; hard notes blip and open more. M1 tone, M2 blip, M3 length, M4 sub; aftertouch opens it and the mod wheel adds a slow wobble to the filter.")
        .wave (A, "Sine", 0.0f, 0.7f)
        .wave (B, "Analog Square", 0.0f, 0.55f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, 1)
        .sub (SubShape::Sine, -1, 0.4f, true)
        .filter (0, FT::LP12, 500.0f, 0.45f, 0.0f, 0.3f).gain (0, 3.0f)
        .env (2, 0.0f, 0.035f, 0.0f, 0.03f).mod (M::Env3, pitch (A), st (12.0f)).mod (M::Env3, pitch (B), st (12.0f)).mod (M::Env3, pitch (C), st (12.0f))
        .env (1, 0.0f, 0.6f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (2.5f))
        .env (0, 0.001f, 0.4f, 0.65f, 0.1f)
        .mono (0.08f, true)
        .tape (0.0f, 0.01f, 0.4f, 0.0f, 0.15f)
        .stereo (1.0f, 150.0f)
        .lfo (1, LfoShape::sine(), Eighth, LfoMode::Trigger).mod (M::Lfo2, cut (0), oct (0.6f), M::ModWheel)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Velocity, envP (2, EnvP::Decay), 0.05f)
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "BLIP").mod (M::Macro2, envP (2, EnvP::Decay), 0.1f).mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "disco", "r&b", "soft", "warm", "glide", "mono", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Sequence: one chord or note held; speaks within 20 ms, stops within 1.5 s
    // =========================================================================================
    b.add ("Sequence", "Filter Loop", "A lush chord loop that pumps in quarter notes through a resonant filter, for filter-house and nu-disco grooves: hold one chord and it breathes like a sidechained sample while the filter drifts open and shut over four bars. Sweep M1 for the big filter move and keep the chord where it is, since the rhythm comes from the pump and not from new chords. M1 filter, M2 pump, M3 length, M4 space; hard chords are brighter, and aftertouch and the mod wheel open the filter.")
        .wave (A, "Analog Saw", 0.0f, 0.45f).unison (A, 3, 0.12f, 0.7f, 0.7f)
        .wave (B, "Analog Square", 0.0f, 0.2f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.25f).tune (C, -1)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.002f, 1.0f, 0.9f, 0.3f)
        .voices (8)
        .lfo (0, pump(), Quarter, LfoMode::Trigger)
        .amp (0.55f).modUni (M::Lfo1, pid::AmpLevel, 0.45f)
        .fxFilter (FT::LP24, 1500.0f, 0.35f, 1.0f, 0.0f, 0.25f)
        .modUni (M::Lfo1, pid::FxfCutoff, oct (0.5f))
        .lfo (1, LfoShape::triangle(), Bars4, LfoMode::Trigger).mod (M::Lfo2, pid::FxfCutoff, oct (0.8f))
        .tape (0.03f, 0.02f, 0.4f, 0.0f, 0.25f)
        .chorus (0.25f, 0.4f, 0.4f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (0.55f, 250.0f)
        .mod (M::Velocity, pid::FxfCutoff, oct (0.8f))
        .mod (M::Aftertouch, pid::FxfCutoff, oct (0.8f))
        .mod (M::ModWheel, pid::FxfRes, 0.3f)
        .drift (3)
        .macro (0, "FILTER", 0.5f).mod (M::Macro1, pid::FxfCutoff, oct (2.5f)).mod (M::Macro1, pid::AmpLevel, -0.1f)
        .macro (1, "PUMP").mod (M::Macro2, filterParam (0, FltP::Level), -9.0f / 36.0f).modUni (M::Lfo1, filterParam (0, FltP::Level), 9.0f / 36.0f, M::Macro2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "disco", "lush", "rhythmic", "warm", "unison", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Sequence", "Strobe Steps", "Bright, driving sixteenths that step through the notes you hold, for Italo and hi-NRG: a saw and a narrow pulse over a soft triangle an octave below, every third step accented, all of it turning slowly through a deep flanger. Hold a chord, or one note and its octave, and the steps run through them in order while the flanger sweeps over about eight bars. M1 tone, M2 flange, M3 length, M4 space; hard notes are brighter and the mod wheel opens the filter.")
        .wave (A, "Analog Saw", 0.0f, 0.85f)
        .wave (B, "Pulse Width", 0.7f, 0.5f).tune (B, 0, 0, -6.0f)
        .wave (C, "Triangle", 0.0f, 0.55f).tune (C, -1)
        .filter (0, FT::LP24, 1500.0f, 0.25f, 0.1f, 0.5f).gain (0, 1.5f)
        .env (1, 0.0f, 0.12f, 0.15f, 0.08f).mod (M::Env2, cut (0), oct (2.0f))
        .env (0, 0.001f, 0.2f, 0.45f, 0.1f)
        .arp (ArpMode::Up, Sixteenth, 0.6f, 1)
        .seq (0, { 1.0f, -0.6f, -0.6f }, Sixteenth, SeqMode::PerNote).modUni (M::Seq1, cut (0), oct (1.0f))
        .amp (0.8f).modUni (M::Seq1, pid::AmpLevel, 0.2f)
        .lfo (1, LfoShape::triangle(), Bars4, LfoMode::Free).mod (M::Lfo2, cut (0), oct (0.5f))
        .flanger (0.45f, 0.06f, 0.7f, 0.6f, 0.5f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .eq (0.0f, -1.5f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "FLANGE").mod (M::Macro2, pid::FlangerFb, 0.15f).mod (M::Macro2, pid::FlangerDepth, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "synthwave", "bright", "rhythmic", "analog", "arp", "sequencer", "velocity", "mod-wheel" });

    b.add ("Sequence", "Cosmic Pulse", "A spacey pulse in sixteenths for space-disco grooves: a hollow pulse steps between the root, its octave and the fifth above that, over a round sine held an octave below, through a phaser that turns every half bar. Hold one note, or a fifth, and let the pattern run; it is all roots, octaves and one fifth, never a tune. M1 tone, M2 phase, M3 length, M4 space; hard notes are brighter and the mod wheel lengthens the pulses.")
        .wave (A, "Pulse Width", 0.45f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.75f).tune (B, -1)
        .seq (0, { -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.5833f, -1.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .modUni (M::Seq1, pitch (A), st (24.0f))
        .lfo (0, pulse(), Sixteenth, LfoMode::Trigger)
        .amp (0.45f).modUni (M::Lfo1, pid::AmpLevel, 0.55f)
        .filter (0, FT::LP24, 1800.0f, 0.2f, 0.0f, 0.4f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.15f)
        .phaser (0.35f, 0.01f, 0.0f, 1200.0f, 0.35f, 0.6f)
        .lfo (2, LfoShape::triangle(), Half, LfoMode::Trigger).lfoPhase (2, 0.5f).mod (M::Lfo3, pid::PhaserFreq, 0.2f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::AmpLevel, 0.3f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (A), 0.2f)
        .macro (1, "PHASE").mod (M::Macro2, pid::PhaserFb, 0.15f).mod (M::Macro2, pid::PhaserMix, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::AmpLevel, 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "disco", "electro", "hollow", "rhythmic", "analog", "sequencer", "velocity", "mod-wheel" });

    b.add ("Sequence", "Ghost Gate", "A chord cut into a funky sixteenth groove, for boogie and nu-disco: full hits and quiet ghost notes between them, each hit a little brighter than the ghosts, the whole chord wide and warm over a triangle an octave below. Hold one chord through the bar and let the gate make the rhythm; the chord itself never changes. M1 tone, M2 ghosts, M3 length, M4 space; hard chords are brighter and the mod wheel opens the filter.")
        .wave (A, "Tri to Saw", 0.7f, 0.75f).unison (A, 3, 0.04f, 0.7f, 0.7f)
        .wave (B, "Pulse Width", 0.55f, 0.4f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.35f).tune (C, -1)
        .seq (0, {  1.0f, -1.0f, -0.5f, -1.0f,   1.0f, -0.5f, -1.0f, -0.5f,
                    1.0f, -1.0f, -0.5f,  1.0f,  -1.0f, -0.5f,  1.0f, -0.5f }, Sixteenth, SeqMode::Trigger)
        .seqSlidesAll (0, 0.08f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .modUni (M::Seq1, cut (0), oct (1.2f))
        .filter (0, FT::LP12, 1600.0f, 0.15f, 0.0f, 0.4f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.2f)
        .voices (8)
        .phaser (0.3f, 0.15f, 0.35f, 2000.0f, 0.3f, 0.5f)
        .tape (0.02f, 0.02f, 0.55f, 0.0f, 0.2f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (0.55f, 250.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GHOSTS").mod (M::Macro2, pid::AmpLevel, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "r&b", "rhythmic", "warm", "wide", "unison", "sequencer", "velocity", "mod-wheel" });

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s; full, wide, an octave below under each
    // =========================================================================================
    b.add ("Chords", "Mirror Stab", "A bright, full chord stab that flashes through a flanger, for disco and nu-disco hits: five detuned saws and a square an octave up over a triangle an octave below, opening fast and settling into a short, warm hold. Play sevenths and ninths on the off-beats or as hits, and every stab catches the flanger's jet at a different point. M1 tone, M2 flange, M3 length, M4 space; hard notes are brighter, aftertouch opens it and the mod wheel deepens the flange.")
        .wave (A, "Analog Saw", 0.0f, 0.75f).unison (A, 5, 0.14f, 0.7f, 0.5f)
        .wave (B, "Analog Square", 0.0f, 0.35f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.25f).tune (C, -1)
        .filter (0, FT::LP24, 1400.0f, 0.2f, 0.1f, 0.4f).gain (0, 2.0f)
        .env (1, 0.0f, 0.28f, 0.25f, 0.2f).mod (M::Env2, cut (0), oct (2.2f))
        .env (0, 0.001f, 0.6f, 0.55f, 0.28f)
        .voices (10)
        .flanger (0.5f, 0.18f, 0.65f, 0.55f, 0.3f)
        .tape (0.02f, 0.02f, 0.4f, 0.0f, 0.2f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.07f, 1.1f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (0.4f, 250.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .mod (M::ModWheel, pid::FlangerDepth, 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.3f))
        .macro (1, "FLANGE").mod (M::Macro2, pid::FlangerFb, 0.15f).mod (M::Macro2, pid::FlangerMix, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "house", "bright", "punchy", "wide", "unison", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "City Night Chords", "Glassy, warm chords for city pop and future funk: a sine struck by FM at three to one that rings glassy at the front, a soft saw under it and a triangle an octave below, all through a lush chorus. Voice major sevenths, ninths and slash chords; they speak at once and stop a third of a second after you let go. M1 tone, M2 glass, M3 length, M4 space; hard notes strike brighter, aftertouch brings the glass back and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.0f, 0.45f, 0.1f, 0.3f).mod (M::Env2, xmodOf (A), 0.2f)
        .wave (C, "Analog Saw", 0.0f, 0.55f).unison (C, 2, 0.08f, 0.6f, 0.6f)
        .sub (SubShape::Triangle, -1, 0.18f)
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.001f, 1.4f, 0.5f, 0.3f)
        .voices (10)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.35f, 0.45f, 0.5f)
        .eq (0.0f, -1.5f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.07f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (0.6f, 250.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, xmodOf (A), 0.08f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, xmodOf (A), 0.05f)
        .macro (1, "GLASS").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "r&b", "glassy", "lush", "fm", "unison", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Sample Chop Chords", "Warm chords that sound chopped from an old record, for future funk and sample-based hip-hop: a full saw chord dulled through a resonant third filter and worn tape, with Stutter catching an eighth now and then and playing it back. Hold one chord for a bar to hear the chops; the chord is yours and only the rhythm of the cuts changes. M1 tone, M2 chop, M3 length, M4 space; hard notes are brighter and aftertouch opens the filter.")
        .wave (A, "Analog Saw", 0.0f, 0.5f).unison (A, 3, 0.1f, 0.7f, 0.7f)
        .wave (B, "Tri to Saw", 0.4f, 0.35f).tune (B, 0, 0, 6.0f)
        .wave (C, "Sine", 0.0f, 0.2f).tune (C, -1)
        .filter (0, FT::LP12, 3200.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.0f, 0.4f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.2f, 0.6f, 0.3f)
        .voices (8)
        .tape (0.18f, 0.06f, 0.45f, 0.04f, 0.45f)
        .fxFilter (FT::LP12, 1950.0f, 0.3f, 1.0f, 0.0f, 0.2f)
        .stutter (Eighth, 0.35f, 2, 0.15f, 0.0f, 1.0f)
        .chorus (0.2f, 0.4f, 0.4f)
        .eq (0.0f, -1.5f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (0.5f, 250.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pid::FxfCutoff, oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (1.5f))
        .macro (1, "CHOP").mod (M::Macro2, pid::StutChance, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "hip-hop", "warm", "vintage", "rhythmic", "unison", "velocity", "aftertouch" });

    // =========================================================================================
    // Lead: speaks within 20 ms, stops within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Vocoder Lead", "A robotic, singing lead for electro-funk and nu-disco toplines: the Vocoder Bands table through a formant filter, its formants wandering like a voice finding words, over a sine an octave below. Play single lines with a little legato and hold notes to hear the mouth move; hard notes open it, and with MPE, sliding up a key moves the mouth. M1 tone, M2 talk, M3 length, M4 space; the mod wheel makes it talk faster and aftertouch opens the formants.")
        .wave (A, "Vocoder Bands", 0.3f, 1.0f)
        .wave (B, "Analog Saw", 0.0f, 0.5f)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -1)
        .filter (0, FT::Formant, 800.0f, 0.3f, 0.0f, 0.0f).morph (0, 0.4f).gain (0, 4.0f)
        .lfoHz (1, LfoShape::sine(), 3.0f, LfoMode::Trigger).lfoRandom (1, true)
        .mod (M::Lfo2, pos (A), 0.3f).mod (M::Lfo2, morphOf (0), 0.3f)
        .env (1, 0.0f, 0.3f, 0.0f, 0.2f).mod (M::Env2, morphOf (0), 0.2f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.18f)
        .mono (0.04f, true)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, morphOf (0), -0.3f)
        .chorus (0.3f, 0.5f, 0.4f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .delay (EighthD, 0.2f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), 0.15f)
        .mod (M::Aftertouch, pos (A), 0.2f)
        .mod (M::ModWheel, lfoRate (1), rateX2 * 1.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "TALK").mod (M::Macro2, reso (0), 0.3f).mod (M::Lfo2, cut (0), oct (0.6f), M::Macro2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "electro", "disco", "digital", "evolving", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel", "mpe" });

    b.add ("Lead", "Spinning Lead", "A driven, singing lead through a spinning speaker turning fast, for boogie and funk solos: a soft sync saw over a triangle an octave below, pushed into the Rotary's drive so the top spins and growls. Play bluesy single lines and bends; hard notes sync brighter and aftertouch opens it. M1 tone, M2 drive, M3 length, M4 space; the mod wheel deepens the spin.")
        .wave (A, "Sync Saw", 0.25f, 0.95f)
        .wave (B, "Triangle", 0.0f, 0.65f).tune (B, -1)
        .filter (0, FT::LP24, 3500.0f, 0.15f, 0.0f, 0.5f).gain (0, 3.0f)
        .env (1, 0.0f, 0.35f, 0.3f, 0.2f).mod (M::Env2, pos (A), 0.2f)
        .env (0, 0.003f, 0.6f, 0.8f, 0.18f)
        .mono (0.03f, true)
        .bend (2)
        .rotary (RotSpeed::Fast, 0.6f, 0.55f, 0.35f, 1.2f, 1.0f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .eq (0.0f, -1.5f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::RotDepth, 0.35f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (A), 0.15f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::RotDrive, 0.4f).mod (M::Macro2, filterParam (0, FltP::Level), -3.0f / 36.0f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "r&b", "gritty", "vintage", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Lead", "Glitter Lead", "A bright, glittering lead for eurobeat and hi-NRG hooks you write yourself: a detuned saw and a square an octave above it over a sine an octave below, swirling through a phaser. Play fast lines high up; it cuts through a busy mix without turning harsh, and hard notes are brighter. M1 tone, M2 swirl, M3 length, M4 space; the mod wheel adds vibrato and aftertouch opens it.")
        .wave (A, "Analog Saw", 0.0f, 0.8f).unison (A, 3, 0.08f, 0.6f, 0.7f)
        .wave (B, "Analog Square", 0.0f, 0.5f).tune (B, 1)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LP24, 4000.0f, 0.15f, 0.0f, 0.5f).gain (0, 4.0f)
        .env (1, 0.0f, 0.3f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.5f, 0.85f, 0.15f)
        .mono (0.03f, true)
        .phaser (0.45f, 0.5f, 0.6f, 1500.0f, 0.5f, 0.6f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .delay (EighthD, 0.2f, 0.1f).delayTone (300.0f, 5000.0f)
        .eq (0.0f, -1.5f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .wheelVibrato (18.0f, 5.6f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SWIRL").mod (M::Macro2, pid::PhaserFb, 0.15f).mod (M::Macro2, pid::PhaserDepth, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "disco", "synthwave", "bright", "wide", "mono", "unison", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Lead", "Space Glide", "A smooth space-disco lead that slides a long way into every note: a sine and a soft saw over a sine an octave below, with one short echo behind each phrase. Play slow lines and big leaps and let the glide carry them; vibrato fades in on held notes. M1 tone, M2 edge, M3 length, M4 space; hard notes are brighter, the mod wheel adds vibrato and aftertouch opens it.")
        .wave (A, "Sine", 0.0f, 0.85f)
        .wave (B, "Tri to Saw", 0.6f, 0.55f)
        .wave (C, "Sine", 0.0f, 0.4f).tune (C, -1)
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.2f)
        .mono (0.28f, true, false)
        .delayMs (150.0f, 0.0f, 0.15f)
        .delayTone (300.0f, 5000.0f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .autoVibrato (12.0f, 5.2f, 0.4f, 0.5f)
        .wheelVibrato (20.0f, 5.6f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "EDGE").mod (M::Macro2, pos (B), 0.35f).mod (M::Macro2, pid::TapeSat, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayFb, 0.3f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "disco", "synthwave", "smooth", "warm", "glide", "mono", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Pad: speaks within 60 ms, stops within 1.5 s, holds while the key is down
    // =========================================================================================
    b.add ("Pad", "Mirrorball Pad", "A glittering pad for disco and nu-disco breakdowns: a warm saw pad over a triangle an octave below, with a shimmer an octave up from the Pitch effect, a slow flanger and small sparkles of noise. Hold chords; it speaks at once and stops soon after you let go, and M4 opens a room around it. M1 tone, M2 shimmer, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.7f).unison (A, 3, 0.1f, 0.6f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.6f).tune (B, -1)
        .noise (NoiseType::Pink, 0.0f, 0.3f)
        .lfo (1, LfoShape::square(), Sixteenth, LfoMode::Trigger).lfoRandom (1, false)
        .modUni (M::Lfo2, pid::NoiseLevel, 0.06f)
        .filter (0, FT::LP12, 3300.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.008f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .pitchFx (12, 0.2f, 0.0f, 0.5f, 60.0f, 6.0f)
        .flanger (0.35f, 0.12f, 0.5f, 0.45f, 0.7f)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .eq (0.0f, -2.0f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (0.6f, 250.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.3f))
        .macro (1, "SHIMMER").mod (M::Macro2, pid::PitchMix, 0.2f).mod (M::Macro2, pid::FlangerFb, 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "house", "bright", "lush", "wide", "unison", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Plush Pad", "A plush, thick pad in the old ensemble style, for disco and boogie: a detuned saw pair and a slowly pulsing square made wide by a dense chorus over a sine an octave below, turning through a slow phaser. Hold full chords; it speaks at once and stops soon after you let go, and M4 opens a room around it. M1 tone, M2 swirl, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Dual Saw", 0.3f, 0.75f)
        .wave (B, "Pulse Width", 0.5f, 0.5f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Trigger).mod (M::Lfo2, pos (B), 0.2f)
        .filter (0, FT::LP12, 2300.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .hyper (0.25f, 0.25f, 4, 0.5f, 0.3f)
        .chorus (0.35f, 0.55f, 0.5f)
        .phaser (0.3f, 0.18f, 0.35f, 1800.0f, 0.3f, 0.5f)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.05f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (0.55f, 250.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.3f))
        .macro (1, "SWIRL").mod (M::Macro2, pid::PhaserDepth, 0.3f).mod (M::Macro2, pid::PhaserFb, 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "r&b", "lush", "warm", "wide", "vintage", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Satin Pad", "A silky FM pad for city pop and slow R&B: a sine moved by FM at two to one, whose index breathes once a bar, over a triangle an octave below, through a soft chorus. Hold sevenths and ninths; it speaks at once, stays smooth and stops soon after you let go. M1 tone, M2 sheen, M3 time, M4 space; hard notes and aftertouch bring out the sheen, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.07f)
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Trigger).mod (M::Lfo2, xmodOf (A), 0.05f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.01f, 0.8f, 0.85f, 0.4f)
        .voices (8)
        .chorus (0.3f, 0.35f, 0.45f)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.05f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (0.8f, 250.0f)
        .mod (M::Velocity, xmodOf (A), 0.06f)
        .mod (M::Aftertouch, xmodOf (A), 0.06f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, xmodOf (A), 0.04f)
        .macro (1, "SHEEN").mod (M::Macro2, pid::ChorusMix, 0.2f).mod (M::Macro2, pid::ChorusDepth, 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "r&b", "smooth", "soft", "fm", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Arp: one chord held; speaks within 20 ms, stops within 1.5 s
    // =========================================================================================
    b.add ("Arp", "Mirror Arp", "A bright arp running up and down in sixteenths over two octaves, for Italo and nu-disco: a square and a saw over a triangle an octave below, through a flanger, with a quiet ping-pong echo. Hold a chord and let it run; the notes and their order are yours. M1 tone, M2 flange, M3 length, M4 space; hard notes are brighter, and aftertouch and the mod wheel open the filter.")
        .wave (A, "Analog Square", 0.0f, 0.75f)
        .wave (B, "Analog Saw", 0.0f, 0.5f).tune (B, 0, 0, 7.0f)
        .wave (C, "Triangle", 0.0f, 0.55f).tune (C, -1)
        .filter (0, FT::LP24, 1600.0f, 0.25f, 0.1f, 0.5f)
        .env (1, 0.0f, 0.1f, 0.1f, 0.08f).mod (M::Env2, cut (0), oct (2.0f))
        .env (0, 0.001f, 0.18f, 0.35f, 0.1f)
        .arp (ArpMode::UpDown, Sixteenth, 0.55f, 2)
        .lfo (1, LfoShape::triangle(), Bars4, LfoMode::Free).mod (M::Lfo2, cut (0), oct (0.5f))
        .flanger (0.4f, 0.35f, 0.6f, 0.5f, 0.8f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .delay (EighthD, 0.3f, 0.13f).delayTone (300.0f, 5000.0f)
        .reverb (0.04f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "FLANGE").mod (M::Macro2, pid::FlangerFb, 0.15f).mod (M::Macro2, pid::FlangerDepth, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.12f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "disco", "synthwave", "bright", "wide", "analog", "arp", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Arp", "Gliding Arp", "An arp whose every step glides into the next, for freestyle and electro-funk: the arpeggiator plays a legato voice, so a soft saw over a sine an octave below slides through the notes you hold in eighths. Hold a chord or an octave and let it slur up through them; the notes are yours, only the glide joins them. M1 tone, M2 bite, M3 length, M4 space; hard notes are brighter, and aftertouch and the mod wheel open the filter.")
        .wave (A, "Tri to Saw", 0.5f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .filter (0, FT::LP24, 2000.0f, 0.2f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.25f, 0.3f, 0.1f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.002f, 0.4f, 0.8f, 0.15f)
        .mono (0.07f, true, false)
        .arp (ArpMode::Up, Eighth, 1.0f, 2)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .chorus (0.25f, 0.4f, 0.4f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.04f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "BITE").mod (M::Macro2, reso (0), 0.25f).mod (M::Macro2, pos (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.12f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "electro", "disco", "smooth", "warm", "glide", "mono", "arp", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Arp", "Glitter Run", "A shimmering run of FM glints in thirty-second notes over three octaves, for nu-disco and future funk: each note a sine struck at three to one, over a triangle an octave below, with a short echo. Hold a chord for a sparkle that fills the gaps; the notes are yours. M1 tone, M2 glint, M3 length, M4 space; hard notes glint brighter, and aftertouch and the mod wheel open the filter.")
        .wave (A, "Sine", 0.0f, 1.0f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.03f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.04f).mod (M::Env2, xmodOf (A), 0.25f)
        .wave (C, "Triangle", 0.0f, 0.55f).tune (C, -1)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f).gain (0, 2.0f)
        .env (0, 0.001f, 0.09f, 0.25f, 0.06f)
        .arp (ArpMode::Up, ThirtySecond, 0.5f, 3)
        .lfo (1, LfoShape::triangle(), Bars4, LfoMode::Free).mod (M::Lfo2, cut (0), oct (0.6f))
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.4f, 0.35f)
        .delay (Sixteenth, 0.25f, 0.12f).delayTone (300.0f, 6000.0f)
        .reverb (0.04f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GLINT").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.12f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "disco", "pop", "glassy", "bright", "fm", "arp", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Pluck: speaks within 10 ms, stops within 1.2 s
    // =========================================================================================
    b.add ("Pluck", "Scratch Pluck", "A muted, scratchy pluck for sixteenth rhythm parts in disco and boogie: a burst of noise and a narrow pulse through a band-pass, over a short, round sine at the note. Play tight sixteenths and off-beat chops, one note or small chords; hard notes scratch brighter and louder. M1 tone, M2 scratch, M3 length, M4 space; aftertouch opens the band.")
        .noise (NoiseType::Pink, 0.0f, 0.1f)
        .env (2, 0.003f, 0.03f, 0.0f, 0.02f).modUni (M::Env3, pid::NoiseLevel, 0.25f)
        .wave (A, "Pulse Width", 0.8f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.7f).direct (B)
        .filter (0, FT::BP12, 1700.0f, 0.3f, 0.2f, 0.5f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.04f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.0015f, 0.25f, 0.0f, 0.05f).envShape (0, 0.0f, -0.5f, -0.45f)
        .voices (8)
        .dist (DistType::SoftClip, 0.5f, 1.0f, 1.0f, 0.0f)
        .tape (0.0f, 0.01f, 0.4f, 0.0f, 0.2f)
        .eq (0.0f, 0.0f, -2.0f, 1000.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.04f, 0.8f, 0.3f, 0.6f).reverbTone (300.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SCRATCH").mod (M::Macro2, envP (2, EnvP::Decay), 0.08f).mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.15f).mod (M::Macro4, pid::StereoOut, 2.5f / 36.0f)
        .tags ({ "disco", "r&b", "percussive", "short", "rhythmic", "noisy", "velocity", "aftertouch" });

    b.add ("Pluck", "Glint Pluck", "A snappy FM pluck with a quick pitch blip at the front, for city pop and nu-disco riffs: a sine struck at four to one, blipping up a fifth into the note, over a triangle an octave below. Play short riffs and off-beat chords; hard notes strike brighter. M1 tone, M2 glint, M3 length, M4 space; aftertouch brings the glint back.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.2f)
        .env (2, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (7.0f)).mod (M::Env3, pitch (B), st (7.0f))
        .wave (C, "Triangle", 0.0f, 0.7f).tune (C, -1)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.8f, 0.0f, 0.2f)
        .voices (8)
        .dist (DistType::SoftClip, 0.45f, 1.0f, 1.0f, 0.0f)
        .tape (0.0f, 0.01f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.4f, 0.35f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Aftertouch, xmodOf (A), 0.1f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f)).mod (M::Macro1, xmodOf (A), 0.05f)
        .macro (1, "GLINT").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "disco", "plucky", "glassy", "fm", "velocity", "aftertouch" });

    // =========================================================================================
    // FX: no solid limits; a rise is the gesture
    // =========================================================================================
    b.add ("FX", "Mirrorball Spin", "A sparkling rise for the lift before a drop in disco and filter house: noise and a detuned saw climbing two octaves over four seconds, spinning through a phaser and a flanger. Hold one note for four seconds, or let go early to cut it short. M1 tone, M2 spin, M3 length, M4 space; the mod wheel speeds the spin.")
        .noise (NoiseType::White, 0.6f, 0.2f)
        .wave (A, "Analog Saw", 0.0f, 0.8f).unison (A, 4, 0.2f, 0.7f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .filter (0, FT::BP12, 400.0f, 0.35f, 0.0f, 0.0f).gain (0, 6.0f)
        .env (1, 4.0f, 0.5f, 1.0f, 0.8f).mod (M::Env2, cut (0), oct (4.0f))
        .env (2, 4.0f, 0.5f, 1.0f, 0.8f).mod (M::Env3, pitch (A), st (24.0f)).mod (M::Env3, pitch (B), st (24.0f))
        .env (0, 0.3f, 0.1f, 1.0f, 0.6f)
        .phaser (0.55f, 0.8f, 0.7f, 1200.0f, 0.6f, 0.7f)
        .flanger (0.45f, 0.4f, 0.7f, 0.6f, 0.7f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .reverb (0.12f, 1.6f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::ModWheel, pid::PhaserRate, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SPIN").mod (M::Macro2, pid::FlangerFb, 0.15f).mod (M::Macro2, pid::PhaserFb, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (1, EnvP::Attack), 0.15f).mod (M::Macro3, envP (2, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "disco", "house", "bright", "evolving", "noisy", "unison", "mod-wheel" });

    b.add ("FX", "Strobe Sweep", "A gated noise sweep for the build before a drop: noise and a low saw rising through a band-pass while the gate chopping them speeds up from eighths toward thirty-seconds over four seconds. Hold one note through the build and let go on the drop. M1 tone, M2 gate, M3 length, M4 space; the mod wheel opens the filter.")
        .noise (NoiseType::White, 0.8f, 0.1f)
        .wave (A, "Analog Saw", 0.0f, 0.7f).unison (A, 3, 0.15f, 0.7f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::BP12, 500.0f, 0.3f, 0.0f, 0.0f).gain (0, 6.0f)
        .env (1, 4.0f, 0.5f, 1.0f, 0.5f).mod (M::Env2, cut (0), oct (3.5f))
        .lfoHz (0, softGate(), 4.0f, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
        .env (3, 4.0f, 0.5f, 1.0f, 0.5f).mod (M::Env4, lfoRate (0), rateX2 * 2.0f)
        .env (0, 0.002f, 0.1f, 1.0f, 0.3f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .reverb (0.1f, 1.4f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "GATE").mod (M::Macro2, lfoRate (0), rateX2 * 1.0f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (1, EnvP::Attack), 0.15f).mod (M::Macro3, envP (3, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "disco", "noisy", "rhythmic", "evolving", "unison", "mod-wheel" });
}

} // namespace cnoidal::bank
